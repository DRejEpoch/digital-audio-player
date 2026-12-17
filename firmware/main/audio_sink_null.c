/**
 * @file audio_sink_null.c
 * @brief Audio sink that discards PCM but paces playback in real time and measures it.
 *
 * For boards with no analog output (the ESP32-S3 has no DAC) until the RU3 USB sink exists.
 * write() sleeps until the audio written so far would have finished playing, so the player
 * behaves as it does with real hardware and the decode-load figures stay meaningful. close()
 * logs the peak level and RMS of the track, proof that real audio was decoded, not silence.
 */
#include <math.h>
#include <stdlib.h>

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "audio_sink.h"

static const char *TAG = "sink_null";

static uint32_t s_rate;    /**< Sample rate of the open stream; 0 while closed. */
static int64_t s_start_us; /**< esp_timer time when the stream opened. */
static uint64_t s_frames;  /**< Frames written since open. */
static int32_t s_peak;     /**< Largest absolute sample seen. */
static uint64_t s_sum_sq;  /**< Sum of squared samples, for the RMS (int: no FPU for double). */

static esp_err_t null_open(audio_sink_t *s, uint32_t sample_rate)
{
    s_rate = sample_rate;
    s_start_us = esp_timer_get_time();
    s_frames = 0;
    s_peak = 0;
    s_sum_sq = 0;
    ESP_LOGI(TAG, "opened at %lu Hz", (unsigned long)sample_rate);
    return ESP_OK;
}

static esp_err_t null_write(audio_sink_t *s, const int16_t *frames, size_t n_frames)
{
    for (size_t i = 0; i < 2 * n_frames; i++) {
        int32_t v = frames[i];
        int32_t mag = abs(v);
        if (mag > s_peak) {
            s_peak = mag;
        }
        s_sum_sq += (uint64_t)(v * v);
    }
    s_frames += n_frames;

    // Sleep until this audio would have finished playing at the stream's rate.
    int64_t due_us = s_start_us + (int64_t)(s_frames * 1000000ULL / s_rate);
    int64_t ahead_us = due_us - esp_timer_get_time();
    if (ahead_us >= 1000) {
        vTaskDelay(pdMS_TO_TICKS(ahead_us / 1000));
    }
    return ESP_OK;
}

static void null_close(audio_sink_t *s)
{
    if (!s_rate) {
        return;
    }
    if (s_frames) {
        // dBFS relative to int16 full scale; -inf (printed as such) means pure silence.
        double rms = sqrt((double)s_sum_sq / (2.0 * (double)s_frames));
        ESP_LOGI(TAG, "closed: %.1f s, peak %.1f dBFS, rms %.1f dBFS", (double)s_frames / s_rate,
                 20.0 * log10(s_peak / 32768.0), 20.0 * log10(rms / 32768.0));
    }
    s_rate = 0;
}

static audio_sink_t s_sink = {
    .name = "null",
    .open = null_open,
    .write = null_write,
    .close = null_close,
    .volume = 100,
};

audio_sink_t *audio_sink_null_get(void)
{
    return &s_sink;
}
