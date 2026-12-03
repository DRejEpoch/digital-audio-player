// Format-independent playback: picks a decoder for the file, opens the sink at
// the file's sample rate, and streams decoded audio to it with pause support.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "audio_sink.h"
#include "decoder.h"

// Filled in by player_play(). decode_us / audio_us is the share of one CPU
// core spent decoding: the headroom figure for USB audio, the UI, etc.
typedef struct {
    track_info_t info;
    uint32_t reads;      // decoder read() calls
    uint64_t audio_us;   // duration of audio produced
    uint64_t decode_us;  // CPU time spent decoding it
} play_stats_t;

// Play one in-memory file to the end. Blocks; *paused is polled between reads
// (silence is written while paused, so the output stays clocked).
esp_err_t player_play(const uint8_t *data, size_t len, audio_sink_t *sink,
                      volatile bool *paused, play_stats_t *stats);
