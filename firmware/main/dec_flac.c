/**
 * @file dec_flac.c
 * @brief FLAC decoder (decoder_t) backed by dr_flac.
 *
 * Handles mono and stereo FLAC at 8/16/24/32-bit; dr_flac converts samples to int16.
 *
 * @todo For the RU3, read 24/32-bit samples directly so hi-res files keep their full depth.
 * @todo Downmix files with more than two channels (currently rejected).
 */
#include <string.h>

#include "esp_log.h"

#include "decoder.h"
#include "dr_flac.h"

static const char *TAG = "flac";

static drflac *s_flac; /**< Open stream; NULL when closed. */

static bool flac_probe(const uint8_t *d, size_t len)
{
    return len >= 4 && memcmp(d, "fLaC", 4) == 0;
}

static esp_err_t flac_open(const uint8_t *data, size_t len, track_info_t *info)
{
    // Allocates the decoder state (~10 KB plus a per-channel block buffer) on the heap;
    // drflac_close() frees it.
    s_flac = drflac_open_memory(data, len, NULL);
    if (!s_flac) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_flac->channels > 2) {
        ESP_LOGE(TAG, "%u-channel FLAC not supported", s_flac->channels);
        drflac_close(s_flac);
        s_flac = NULL;
        return ESP_ERR_NOT_SUPPORTED;
    }
    info->codec = "FLAC";
    info->sample_rate = s_flac->sampleRate;
    info->channels = s_flac->channels;
    info->bits = s_flac->bitsPerSample;
    info->bitrate_kbps = 0;
    return ESP_OK;
}

static int flac_read(int16_t *out, size_t max_frames)
{
    // dr_flac writes channels x frames interleaved samples. For stereo that's already our
    // output format, so it decodes straight into 'out'.
    drflac_uint64 n = drflac_read_pcm_frames_s16(s_flac, max_frames, out);
    if (s_flac->channels == 1) {
        // Expand mono to stereo in place, back to front so no sample is overwritten early.
        for (int i = (int)n - 1; i >= 0; i--) {
            out[2 * i] = out[2 * i + 1] = out[i];
        }
    }
    return (int)n;
}

static void flac_close(void)
{
    drflac_close(s_flac);
    s_flac = NULL;
}

const decoder_t decoder_flac = {
    .name = "flac",
    .probe = flac_probe,
    .open = flac_open,
    .read = flac_read,
    .close = flac_close,
};
