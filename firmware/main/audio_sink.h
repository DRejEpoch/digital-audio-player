// Audio sink abstraction: the player always produces interleaved stereo int16 PCM,
// and a sink delivers it to hardware. Today: ESP32 built-in DAC. Later: I2S DAC,
// and on the ESP32-S3, USB Audio Class 2 to the Cayin RU3.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

typedef struct audio_sink audio_sink_t;

struct audio_sink {
    const char *name;
    esp_err_t (*open)(audio_sink_t *s, uint32_t sample_rate);
    // Blocks until all frames are queued. frames = interleaved L,R int16.
    esp_err_t (*write)(audio_sink_t *s, const int16_t *frames, size_t n_frames);
    void (*close)(audio_sink_t *s);
    uint8_t volume;  // 0..100, applied in software by the sink
    void *ctx;
};

audio_sink_t *audio_sink_dac_get(void);
