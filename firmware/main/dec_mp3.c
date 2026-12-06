/**
 * @file dec_mp3.c
 * @brief MP3 decoder (decoder_t) backed by minimp3.
 *
 * Decodes from an in-memory buffer, one MPEG frame (up to 1152 samples per channel) per
 * read() call.
 *
 * @warning mp3dec_decode_frame() uses ~16 KB of stack scratch. The calling task needs a large
 *          stack (the player task has 24 KB; see main.c).
 */
#include <stdint.h>
#include <string.h>

#include "decoder.h"
#include "minimp3.h"

// Large decoder state lives in static RAM, not on the task stack.
static mp3dec_t s_dec;
static int16_t
    s_pcm[MINIMP3_MAX_SAMPLES_PER_FRAME]; /**< One decoded frame, as minimp3 outputs it. */
static const uint8_t *s_data;             /**< File being decoded (NULL when closed). */
static size_t s_len;                      /**< Size of s_data in bytes. */
static size_t s_pos;                      /**< Offset of the next frame to decode. */

// open() decodes the first frame to learn the stream format. Those samples are kept here and
// returned by the first read(), so no audio is lost.
static int s_pending;    /**< Samples per channel waiting in s_pcm (0 = none). */
static int s_pending_ch; /**< Channel count of the pending frame. */

/**
 * @brief Size of a leading ID3v2 tag, so it can be skipped. Tags can contain bytes that look
 *        like an MP3 frame sync and would confuse the decoder.
 * @return Tag size in bytes including header and optional footer (clamped to @p len); 0 if
 *         there is no tag.
 */
static size_t id3v2_size(const uint8_t *d, size_t len)
{
    if (len < 10 || memcmp(d, "ID3", 3) != 0) {
        return 0;
    }
    // Bytes 6..9: tag size as a "syncsafe" integer (7 bits per byte).
    size_t sz =
        ((d[6] & 0x7f) << 21) | ((d[7] & 0x7f) << 14) | ((d[8] & 0x7f) << 7) | (d[9] & 0x7f);
    sz += 10 + ((d[5] & 0x10) ? 10 : 0);  // + header, + footer if the flag says so
    return sz <= len ? sz : len;
}

static bool mp3_probe(const uint8_t *d, size_t len)
{
    if (len >= 3 && memcmp(d, "ID3", 3) == 0) {
        return true;
    }
    return len >= 2 && d[0] == 0xFF && (d[1] & 0xE0) == 0xE0;  // 11-bit frame sync
}

/**
 * @brief Decode frames until one yields audio, skipping junk and decoder priming frames.
 * @param info Filled with the decoded frame's properties.
 * @return Samples per channel in s_pcm; 0 at end of data.
 */
static int decode_next(mp3dec_frame_info_t *info)
{
    while (s_pos < s_len) {
        // minimp3 takes an int length; clamp so huge inputs can't wrap negative.
        size_t remaining = s_len - s_pos;
        int avail = remaining > INT32_MAX ? INT32_MAX : (int)remaining;
        int n = mp3dec_decode_frame(&s_dec, s_data + s_pos, avail, s_pcm, info);
        if (info->frame_bytes == 0) {
            return 0;  // no more frames found
        }
        s_pos += info->frame_bytes;
        if (n > 0) {
            return n;
        }
    }
    return 0;
}

static esp_err_t mp3_open(const uint8_t *data, size_t len, track_info_t *info)
{
    mp3dec_init(&s_dec);
    s_data = data;
    s_len = len;
    s_pos = id3v2_size(data, len);

    mp3dec_frame_info_t fi;
    s_pending = decode_next(&fi);
    if (s_pending == 0) {
        return ESP_ERR_INVALID_ARG;  // no decodable frame
    }
    s_pending_ch = fi.channels;

    info->codec = "MP3";
    info->sample_rate = fi.hz;
    info->channels = fi.channels;
    info->bits = 16;
    info->bitrate_kbps = fi.bitrate_kbps;
    return ESP_OK;
}

/**
 * @brief Copy one decoded frame from s_pcm to @p out as interleaved stereo.
 * @param n        Samples per channel.
 * @param channels 1 (duplicated to L and R) or 2 (copied as-is).
 */
static void to_stereo(int16_t *out, int n, int channels)
{
    if (channels == 2) {
        memcpy(out, s_pcm, (size_t)n * 2 * sizeof(int16_t));
    } else {
        for (int i = 0; i < n; i++) {
            out[2 * i] = out[2 * i + 1] = s_pcm[i];
        }
    }
}

static int mp3_read(int16_t *out, size_t max_frames)
{
    (void)max_frames;  // a frame is never larger than DECODER_MAX_FRAMES
    if (s_pending) {
        int n = s_pending;
        s_pending = 0;
        to_stereo(out, n, s_pending_ch);
        return n;
    }
    mp3dec_frame_info_t fi;
    int n = decode_next(&fi);
    if (n > 0) {
        to_stereo(out, n, fi.channels);
    }
    return n;
}

static void mp3_close(void)
{
    s_data = NULL;
    s_pending = 0;
}

const decoder_t decoder_mp3 = {
    .name = "mp3",
    .probe = mp3_probe,
    .open = mp3_open,
    .read = mp3_read,
    .close = mp3_close,
};
