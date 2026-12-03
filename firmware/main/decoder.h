// Decoder abstraction: each audio format implements this interface, and the
// player picks one by sniffing the file's first bytes. Output is always
// interleaved stereo int16, which is what every audio_sink_t accepts.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

// Every decoder can return at least this many frames per read() call, so the
// player's buffer is sized to it (one MP3 frame = 1152 samples per channel).
#define DECODER_MAX_FRAMES 1152

typedef struct {
    const char *codec;      // "MP3", "FLAC"
    uint32_t sample_rate;
    uint8_t channels;       // channels in the file (output is always stereo)
    uint8_t bits;           // source bit depth (MP3 reports 16)
    int bitrate_kbps;       // MP3: from first frame header; FLAC: 0 (variable)
} track_info_t;

typedef struct {
    const char *name;
    // Cheap check of the file header: does this decoder handle the data?
    bool (*probe)(const uint8_t *data, size_t len);
    // Parse headers and fill *info. Decoders keep one stream open at a time.
    esp_err_t (*open)(const uint8_t *data, size_t len, track_info_t *info);
    // Decode up to max_frames stereo frames into out. Returns frames written,
    // 0 at end of stream, negative on error.
    int (*read)(int16_t *out, size_t max_frames);
    void (*close)(void);
} decoder_t;

extern const decoder_t decoder_mp3;
extern const decoder_t decoder_flac;

// Returns the decoder that recognises the data, or NULL if none does.
const decoder_t *decoder_find(const uint8_t *data, size_t len);
