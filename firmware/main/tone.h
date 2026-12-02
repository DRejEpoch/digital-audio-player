#pragma once
#include <stddef.h>
#include <stdint.h>

typedef struct {
    float phase;
    float step;
} tone_t;

void tone_set(tone_t *t, float freq_hz, uint32_t sample_rate);
// Fill n_frames of interleaved stereo int16 at the given amplitude (0..32767).
void tone_fill(tone_t *t, int16_t *frames, size_t n_frames, int16_t amplitude);
