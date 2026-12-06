/**
 * @file player.h
 * @brief Format-independent playback of one file to an audio sink.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "audio_sink.h"
#include "decoder.h"

/**
 * @brief Playback statistics, filled in by player_play().
 *
 * decode_us / audio_us is the share of one CPU core spent decoding: the headroom figure for
 * USB audio, the UI and other work.
 */
typedef struct {
    track_info_t info;  /**< Stream properties reported by the decoder. */
    uint32_t reads;     /**< Decoder read() calls that produced audio. */
    uint64_t audio_us;  /**< Duration of the audio produced. */
    uint64_t decode_us; /**< CPU time spent decoding it. */
} play_stats_t;

/**
 * @brief Play one in-memory file to the end.
 *
 * Picks a decoder by the file's header, opens the sink at the file's sample rate (so the
 * output follows rate changes between tracks), and streams decoded audio to it. While
 * @p paused is true, silence is written instead, so the output stays clocked and resuming is
 * instant. Blocks until the end of the file; the sink's write() sets the pace.
 *
 * @param data   Whole file in memory.
 * @param len    Size of @p data in bytes.
 * @param sink   Output; opened and closed by this function.
 * @param paused Polled between decoder reads; may be changed by another task.
 * @param stats  Filled with the stream properties and timing.
 * @return ESP_OK at end of file; ESP_ERR_NOT_SUPPORTED if no decoder recognises the file;
 *         ESP_FAIL on a decode error; otherwise the decoder's or sink's error code.
 */
esp_err_t player_play(const uint8_t *data, size_t len, audio_sink_t *sink,
                      const volatile bool *paused, play_stats_t *stats);
