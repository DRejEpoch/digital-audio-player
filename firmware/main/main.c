/**
 * @file main.c
 * @brief DAP firmware entry point. Stage 3: original ESP32 prototype.
 *
 * Plays a playlist of MP3 and FLAC clips embedded in flash, in a loop, through the built-in
 * DAC sink, and logs decode load and memory after each track. The BOOT button (GPIO0)
 * toggles play/pause.
 *
 * Tasks:
 *  - player  (core 1, priority 10, 24 KB stack): decodes and outputs audio;
 *  - buttons (core 0, priority 5): polls the BOOT button.
 */
#include <stdbool.h>

#include "driver/gpio.h"
#include "esp_chip_info.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "audio_sink.h"
#include "player.h"

static const char *TAG = "dap";

#define BTN_PLAY GPIO_NUM_0 /**< BOOT button on the DevKit (active low). */

/**
 * Declare the start/end symbols of a file linked in with EMBED_FILES (main/CMakeLists.txt).
 * The build system names them after the file, e.g. test.mp3 -> _binary_test_mp3_start.
 * Temporary: the clips will be replaced by files on the SD card.
 */
#define EMBEDDED(sym)                                                                              \
    extern const uint8_t sym##_start[] asm("_binary_" #sym "_start");                              \
    extern const uint8_t sym##_end[] asm("_binary_" #sym "_end");
EMBEDDED(test_mp3)
EMBEDDED(test16_44k_flac)
EMBEDDED(test24_48k_flac)

/** @brief A playlist entry: a file held in flash. */
typedef struct {
    const char *name;     /**< File name, for logs. */
    const uint8_t *start; /**< First byte of the file. */
    const uint8_t *end;   /**< One past the last byte. */
} track_t;

static const track_t s_playlist[] = {
    {"test.mp3", test_mp3_start, test_mp3_end},
    {"test16_44k.flac", test16_44k_flac_start, test16_44k_flac_end},
    {"test24_48k.flac", test24_48k_flac_start, test24_48k_flac_end},
};
#define N_TRACKS (sizeof(s_playlist) / sizeof(s_playlist[0]))

/**
 * Pause flag: written by button_task, read by the player between decodes. A single bool
 * write is atomic on Xtensa, so volatile is enough here, without a mutex.
 */
static volatile bool s_paused = false;

/**
 * @brief Toggle s_paused on each BOOT-button press.
 *
 * Polls every 30 ms, which also debounces: contact bounce settles well within one period.
 */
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
        if (last == 1 && now == 0) {  // falling edge = press (active low)
            s_paused = !s_paused;
            ESP_LOGI(TAG, "%s", s_paused ? "PAUSE" : "PLAY");
        }
        last = now;
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}

/**
 * @brief Play the playlist forever, logging performance after each track.
 * @param arg The audio_sink_t to play through.
 */
static void player_task(void *arg)
{
    audio_sink_t *sink = arg;
    for (int pass = 1;; pass++) {
        for (size_t i = 0; i < N_TRACKS; i++) {
            const track_t *t = &s_playlist[i];
            size_t len = t->end - t->start;
            ESP_LOGI(TAG, "[pass %d] track %u/%u: %s (%u bytes)", pass, (unsigned)i + 1,
                     (unsigned)N_TRACKS, t->name, (unsigned)len);

            play_stats_t st;
            esp_err_t err = player_play(t->start, len, sink, &s_paused, &st);
            if (err != ESP_OK) {
                ESP_LOGE(TAG, "%s failed: %s", t->name, esp_err_to_name(err));
                vTaskDelay(pdMS_TO_TICKS(1000));
                continue;
            }
            ESP_LOGI(TAG, "%s done: %.1f s audio, decode %.1f ms = %.1f%% of one core",
                     st.info.codec, st.audio_us / 1e6, st.decode_us / 1e3,
                     st.audio_us ? 100.0 * st.decode_us / st.audio_us : 0.0);
            // Heap that stays flat across passes means no leak. Stack headroom
            // tells us how much margin the 24 KB player stack still has.
            ESP_LOGI(TAG, "free heap %lu, player stack headroom %u bytes",
                     (unsigned long)esp_get_free_heap_size(),
                     (unsigned)uxTaskGetStackHighWaterMark(NULL));
        }
    }
}

/** @brief ESP-IDF entry point: logs chip info and starts the player and button tasks. */
void app_main(void)  // NOLINT(misc-use-internal-linkage): called by ESP-IDF by name
{
    esp_chip_info_t info;
    esp_chip_info(&info);
    ESP_LOGI(TAG, "DAP prototype: chip model %d, %d cores, rev %d", info.model, info.cores,
             info.revision);

    audio_sink_t *sink = audio_sink_dac_get();
    ESP_LOGI(TAG, "audio sink: %s (GPIO25/26)", sink->name);

    // Player: core 1, high priority, so audio isn't starved by other work. Its stack
    // is 24 KB because minimp3 puts ~16 KB of scratch on the stack in every
    // decode call: the original 8 KB overflowed and crashed the board.
    xTaskCreatePinnedToCore(player_task, "player", 24576, sink, 10, NULL, 1);
    // Buttons: core 0, lower priority. Polling every 30 ms is plenty for buttons.
    xTaskCreatePinnedToCore(button_task, "buttons", 2048, NULL, 5, NULL, 0);
}
