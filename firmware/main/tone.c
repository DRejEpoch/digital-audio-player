/**
 * @file tone.c
 * @brief Sine-wave generator implementation.
 */
#include "tone.h"

#include <math.h>

#define TWO_PI 6.28318530718f

void tone_set(tone_t *t, float freq_hz, uint32_t sample_rate)
{
    t->step = TWO_PI * freq_hz / (float)sample_rate;
}

void tone_fill(tone_t *t, int16_t *frames, size_t n_frames, int16_t amplitude)
{
    const float amp = (float)amplitude;
    for (size_t i = 0; i < n_frames; i++) {
        int16_t v = (int16_t)(sinf(t->phase) * amp);
        frames[2 * i] = v;
        frames[2 * i + 1] = v;
        t->phase += t->step;
        if (t->phase >= TWO_PI) {
            t->phase -= TWO_PI;  // wrap to keep float precision over long runs
        }
    }
}
