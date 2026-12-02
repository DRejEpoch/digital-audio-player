// DAP firmware, stage 1 (original ESP32 prototype):
// plays a looping C-major scale through the active audio sink.
// BOOT button (GPIO0) toggles play/pause.
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_chip_info.h"
#include "audio_sink.h"
#include "tone.h"

static const char *TAG = "dap";

#define SAMPLE_RATE   44100
#define BLOCK_FRAMES  256
#define BTN_PLAY      GPIO_NUM_0   // BOOT button on the DevKit
#define NOTE_MS       400

static volatile bool s_playing = true;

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
            s_playing = !s_playing;
            ESP_LOGI(TAG, "%s", s_playing ? "PLAY" : "PAUSE");
        }
        last = now;
        vTaskDelay(pdMS_TO_TICKS(30));  // poll period doubles as debounce
    }
}

static void audio_task(void *arg)
{
    static const float scale[] = {261.63f, 293.66f, 329.63f, 349.23f,
                                  392.00f, 440.00f, 493.88f, 523.25f};
    static int16_t block[BLOCK_FRAMES * 2];
    audio_sink_t *sink = arg;
    tone_t tone = {0};
    size_t note = 0, frames_in_note = 0;
    const size_t note_frames = SAMPLE_RATE * NOTE_MS / 1000;

    ESP_ERROR_CHECK(sink->open(sink, SAMPLE_RATE));
    tone_set(&tone, scale[0], SAMPLE_RATE);

    for (;;) {
        if (s_playing) {
            tone_fill(&tone, block, BLOCK_FRAMES, 12000);
            frames_in_note += BLOCK_FRAMES;
            if (frames_in_note >= note_frames) {
                frames_in_note = 0;
                note = (note + 1) % (sizeof(scale) / sizeof(scale[0]));
                tone_set(&tone, scale[note], SAMPLE_RATE);
                ESP_LOGI(TAG, "note %u: %.2f Hz", (unsigned)note, scale[note]);
            }
        } else {
            for (size_t i = 0; i < BLOCK_FRAMES * 2; i++) block[i] = 0;
        }
        // write() blocks on the DMA queue, which paces this loop in real time
        ESP_ERROR_CHECK(sink->write(sink, block, BLOCK_FRAMES));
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

    xTaskCreatePinnedToCore(audio_task, "audio", 4096, sink, 10, NULL, 1);
    xTaskCreatePinnedToCore(button_task, "buttons", 2048, NULL, 5, NULL, 0);
}
