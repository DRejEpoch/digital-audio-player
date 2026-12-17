/**
 * @file audio_sink.h
 * @brief Audio output abstraction.
 *
 * The player always produces interleaved stereo int16 PCM; a sink delivers it to hardware.
 * Swapping the sink is how the same player runs on different outputs:
 *  - the original ESP32's built-in 8-bit DAC (audio_sink_dac.c), for prototyping;
 *  - a null sink that only paces and measures (audio_sink_null.c), for boards without a DAC;
 *  - next: USB Audio Class to the Cayin RU3 on the ESP32-S3.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

typedef struct audio_sink audio_sink_t;

/**
 * @brief An audio output. Instances are singletons obtained from a getter such as
 *        audio_sink_dac_get(); call open() before write() and close() when done.
 */
struct audio_sink {
    const char *name; /**< Short identifier for logs, e.g. "esp32-dac". */

    /**
     * @brief Start the output at the given sample rate.
     * @param s           This sink.
     * @param sample_rate Frames per second, e.g. 44100.
     * @return ESP_OK, or the driver's error code.
     */
    esp_err_t (*open)(audio_sink_t *s, uint32_t sample_rate);

    /**
     * @brief Queue audio for playback. Blocks until every frame is queued, so it also paces
     *        the caller at real-time speed.
     * @param s        This sink (must be open).
     * @param frames   Interleaved stereo samples: L0, R0, L1, R1, ...
     * @param n_frames Number of frames (one frame = one L/R pair).
     * @return ESP_OK, or the driver's error code.
     */
    esp_err_t (*write)(audio_sink_t *s, const int16_t *frames, size_t n_frames);

    /** @brief Stop the output and release its driver. Safe to call when not open. */
    void (*close)(audio_sink_t *s);

    uint8_t volume; /**< 0..100, applied in software by the sink. */
    void *ctx;      /**< Sink-private state, if the implementation needs any. */
};

/**
 * @brief Get the built-in DAC sink (original ESP32 only: GPIO25/GPIO26).
 * @return The sink singleton; never NULL.
 */
audio_sink_t *audio_sink_dac_get(void);

/**
 * @brief Get the null sink: discards audio at real-time pace and logs its level per track.
 *        Works on any target.
 * @return The sink singleton; never NULL.
 */
audio_sink_t *audio_sink_null_get(void);
