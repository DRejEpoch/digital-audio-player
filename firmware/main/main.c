// DAP firmware, stage 2 (original ESP32 prototype):
// decodes an MP3 embedded in flash and plays it in a loop through the audio sink.
// BOOT button (GPIO0) toggles play/pause.
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_chip_info.h"
#include "audio_sink.h"
#include "mp3_player.h"

static const char *TAG = "dap";

#define BTN_PLAY GPIO_NUM_0  // BOOT button on the DevKit

// test.mp3 is linked into the firmware by EMBED_FILES (see main/CMakeLists.txt).
// The build system creates these start/end symbols from the file name.
extern const uint8_t test_mp3_start[] asm("_binary_test_mp3_start");
extern const uint8_t test_mp3_end[] asm("_binary_test_mp3_end");

// Written by button_task, read by the player between frames. A single bool
// write is atomic on Xtensa, so volatile is enough here, without a mutex.
static volatile bool s_paused = false;

static void button_task(void *arg)
{
    gpio_config_t io = {
        .pin_bit_mask = 1ULL << BTN_PLAY,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    gpio_config(&io);
    int last = 1;
    for (;;) {
        int now = gpio_get_level(BTN_PLAY);
        if (last == 1 && now == 0) {  // falling edge = press
            s_paused = !s_paused;
            ESP_LOGI(TAG, "%s", s_paused ? "PAUSE" : "PLAY");
        }
        last = now;
        vTaskDelay(pdMS_TO_TICKS(30));  // poll period doubles as debounce
    }
}

// Loops the embedded clip forever and logs performance stats after each pass.
static void player_task(void *arg)
{
    audio_sink_t *sink = arg;
    const size_t len = test_mp3_end - test_mp3_start;
    for (int loop = 1;; loop++) {
        ESP_LOGI(TAG, "playing test.mp3 (%u bytes), pass %d", (unsigned)len, loop);
        mp3_stats_t st;
        esp_err_t err = mp3_play_buffer(test_mp3_start, len, sink, &s_paused, &st);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "playback failed: %s", esp_err_to_name(err));
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }
        ESP_LOGI(TAG, "done: %lu frames, %.1f s audio, decode %.1f ms total = %.1f%% of one core",
                 (unsigned long)st.frames_decoded, st.audio_us / 1e6, st.decode_us / 1e3,
                 st.audio_us ? 100.0 * st.decode_us / st.audio_us : 0.0);
        // Heap that stays flat across passes means no leak. Stack headroom tells
        // us how much margin the 24 KB player stack still has.
        ESP_LOGI(TAG, "free heap %lu, player stack headroom %u bytes",
                 (unsigned long)esp_get_free_heap_size(),
                 (unsigned)uxTaskGetStackHighWaterMark(NULL));
    }
}

void app_main(void)
{
    esp_chip_info_t info;
    esp_chip_info(&info);
    ESP_LOGI(TAG, "DAP prototype: chip model %d, %d cores, rev %d",
             info.model, info.cores, info.revision);

    audio_sink_t *sink = audio_sink_dac_get();
    ESP_LOGI(TAG, "audio sink: %s (GPIO25/26)", sink->name);

    // Player: core 1, high priority, so audio isn't starved by other work. Its stack
    // is 24 KB because minimp3 puts ~16 KB of scratch on the stack in every
    // decode call: the original 8 KB overflowed and crashed the board.
    xTaskCreatePinnedToCore(player_task, "player", 24576, sink, 10, NULL, 1);
    // Buttons: core 0, lower priority. Polling every 30 ms is plenty for buttons.
    xTaskCreatePinnedToCore(button_task, "buttons", 2048, NULL, 5, NULL, 0);
}
