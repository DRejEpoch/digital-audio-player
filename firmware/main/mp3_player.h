#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "audio_sink.h"

// Filled in by mp3_play_buffer(). decode_us / audio_us is the share of one
// CPU core spent decoding: the headroom figure for USB audio, the UI, etc.
typedef struct {
    uint32_t sample_rate;
    uint8_t channels;
    int bitrate_kbps;
    uint32_t frames_decoded;
    uint64_t audio_us;   // duration of audio produced
    uint64_t decode_us;  // CPU time spent decoding it
} mp3_stats_t;

// Decode an MP3 held in memory and stream it to the sink. Blocks until the end of
// the file. *paused is polled between frames (silence is written while paused, so
// the DAC stays clocked).
esp_err_t mp3_play_buffer(const uint8_t *data, size_t len, audio_sink_t *sink,
                          volatile bool *paused, mp3_stats_t *stats);
