/**
 * @file decoder.h
 * @brief Audio decoder interface and format detection.
 *
 * Each audio format implements decoder_t. The player picks one with decoder_find(), which
 * checks the file's first bytes. Every decoder outputs interleaved stereo int16 (mono is
 * duplicated), the format every audio_sink_t accepts.
 *
 * Decoders hold their state in static storage: one stream per decoder can be open at a time.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

/**
 * Minimum frame capacity a read() buffer must have. Every decoder fits a read into this,
 * so callers size their buffer to it (one MP3 frame = 1152 samples per channel).
 */
#define DECODER_MAX_FRAMES 1152

/** @brief Stream properties, reported by decoder_t::open(). */
typedef struct {
    const char *codec;    /**< "MP3" or "FLAC". */
    uint32_t sample_rate; /**< Frames per second. */
    uint8_t channels;     /**< Channels in the file (output is always stereo). */
    uint8_t bits;         /**< Source bit depth; MP3 always reports 16. */
    int bitrate_kbps;     /**< MP3: from the first frame header. FLAC: 0 (variable). */
} track_info_t;

/** @brief A format decoder. Instances are the `decoder_*` constants below. */
typedef struct {
    const char *name; /**< Short identifier for logs, e.g. "flac". */

    /**
     * @brief Cheap check of the file header.
     * @return true if this decoder recognises the data.
     */
    bool (*probe)(const uint8_t *data, size_t len);

    /**
     * @brief Parse the stream headers and prepare to decode.
     * @param data Whole file in memory; must stay valid until close().
     * @param len  Size of @p data in bytes.
     * @param info Filled with the stream's properties on success.
     * @return ESP_OK; ESP_ERR_INVALID_ARG if the data isn't decodable;
     *         ESP_ERR_NOT_SUPPORTED for valid but unsupported streams.
     */
    esp_err_t (*open)(const uint8_t *data, size_t len, track_info_t *info);

    /**
     * @brief Decode the next block of audio.
     * @param out        Interleaved stereo output.
     * @param max_frames Capacity of @p out in frames (>= DECODER_MAX_FRAMES).
     * @return Frames written; 0 at end of stream; negative on a decode error.
     */
    int (*read)(int16_t *out, size_t max_frames);

    /** @brief Release the stream. */
    void (*close)(void);
} decoder_t;

extern const decoder_t decoder_mp3;  /**< MP3 via minimp3 (dec_mp3.c). */
extern const decoder_t decoder_flac; /**< FLAC via dr_flac (dec_flac.c). */

/**
 * @brief Find the decoder for a file by its leading bytes.
 * @param data Start of the file.
 * @param len  Bytes available at @p data.
 * @return The matching decoder, or NULL if the format isn't recognised.
 */
const decoder_t *decoder_find(const uint8_t *data, size_t len);
