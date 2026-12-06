/**
 * @file tone.h
 * @brief Sine-wave generator, for testing audio sinks without a decoder.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

/** @brief Oscillator state. Zero-initialise, then call tone_set(). */
typedef struct {
    float phase; /**< Current phase in radians, 0..2*pi. */
    float step;  /**< Phase increment per sample. */
} tone_t;

/**
 * @brief Set the frequency. Phase is kept, so changing notes doesn't click.
 * @param t           Oscillator.
 * @param freq_hz     Tone frequency.
 * @param sample_rate Output sample rate the tone will be played at.
 */
void tone_set(tone_t *t, float freq_hz, uint32_t sample_rate);

/**
 * @brief Generate the next block of the tone, identical on both channels.
 * @param t         Oscillator.
 * @param frames    Output, interleaved stereo; room for @p n_frames frames.
 * @param n_frames  Frames to generate.
 * @param amplitude Peak level, 0..32767.
 */
void tone_fill(tone_t *t, int16_t *frames, size_t n_frames, int16_t amplitude);
