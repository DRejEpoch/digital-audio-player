// MP3 decoder backed by minimp3. Decodes from an in-memory buffer, one MPEG
// frame (up to 1152 samples per channel) per read() call.
#include <string.h>
#include "decoder.h"
#include "minimp3.h"

// Large decoder state lives in static RAM, not on the task stack. minimp3 still
// uses ~16 KB of stack scratch inside mp3dec_decode_frame(): the caller's task
// needs a big stack (see main.c).
static mp3dec_t s_dec;
static int16_t s_pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
static const uint8_t *s_data;
static size_t s_len, s_pos;
// open() decodes the first frame to learn the stream format; those samples are
// held here and handed out by the first read() so nothing is lost.
static int s_pending;
static int s_pending_ch;

// ID3v2 tags sit before the audio and can contain bytes that look like an MP3
// frame sync, so skip them explicitly.
static size_t id3v2_size(const uint8_t *d, size_t len)
{
    if (len < 10 || memcmp(d, "ID3", 3) != 0) return 0;
    size_t sz = ((d[6] & 0x7f) << 21) | ((d[7] & 0x7f) << 14) |
                ((d[8] & 0x7f) << 7) | (d[9] & 0x7f);
    sz += 10 + ((d[5] & 0x10) ? 10 : 0);  // header + optional footer
    return sz <= len ? sz : len;
}

static bool mp3_probe(const uint8_t *d, size_t len)
{
    if (len >= 3 && memcmp(d, "ID3", 3) == 0) return true;
    return len >= 2 && d[0] == 0xFF && (d[1] & 0xE0) == 0xE0;  // frame sync
}

// Decode the next frame that yields audio. Returns samples per channel (0 = end).
static int decode_next(mp3dec_frame_info_t *info)
{
    while (s_pos < s_len) {
        int n = mp3dec_decode_frame(&s_dec, s_data + s_pos, s_len - s_pos, s_pcm, info);
        if (info->frame_bytes == 0) return 0;  // no more frames found
        s_pos += info->frame_bytes;
        if (n > 0) return n;                   // else: skipped junk / priming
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
    if (s_pending == 0) return ESP_ERR_INVALID_ARG;  // no decodable frame
    s_pending_ch = fi.channels;

    info->codec = "MP3";
    info->sample_rate = fi.hz;
    info->channels = fi.channels;
    info->bits = 16;
    info->bitrate_kbps = fi.bitrate_kbps;
    return ESP_OK;
}

// Copy n samples per channel from s_pcm to out as stereo (mono is duplicated).
static void to_stereo(int16_t *out, int n, int channels)
{
    if (channels == 2) {
        memcpy(out, s_pcm, (size_t)n * 2 * sizeof(int16_t));
    } else {
        for (int i = 0; i < n; i++) out[2 * i] = out[2 * i + 1] = s_pcm[i];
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
    if (n > 0) to_stereo(out, n, fi.channels);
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
