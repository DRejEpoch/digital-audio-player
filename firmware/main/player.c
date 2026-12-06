/**
 * @file player.c
 * @brief Playback loop: decoder -> sink, with pause support and decode timing.
 */
#include "player.h"

#include <string.h>

#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "player";

/** Frames of silence written per loop pass while paused. */
#define PAUSE_CHUNK_FRAMES 256

/** Decode buffer: interleaved stereo, sized for the largest decoder read. */
static int16_t s_buf[DECODER_MAX_FRAMES * 2];

esp_err_t player_play(const uint8_t *data, size_t len, audio_sink_t *sink,
                      const volatile bool *paused, play_stats_t *stats)
{
    memset(stats, 0, sizeof(*stats));

    const decoder_t *dec = decoder_find(data, len);
    if (!dec) {
        ESP_LOGE(TAG, "unrecognised file format");
        return ESP_ERR_NOT_SUPPORTED;
    }
    esp_err_t err = dec->open(data, len, &stats->info);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: open failed: %s", dec->name, esp_err_to_name(err));
        return err;
    }
    const track_info_t *ti = &stats->info;
    ESP_LOGI(TAG, "%s: %lu Hz, %u-bit, %u ch%s", ti->codec, (unsigned long)ti->sample_rate,
             ti->bits, ti->channels, ti->bitrate_kbps ? "" : " (VBR/lossless)");

    // Opened per track, so a file at a new sample rate reconfigures the output.
    err = sink->open(sink, ti->sample_rate);
    if (err != ESP_OK) {
        dec->close();
        return err;
    }

    for (;;) {
        // Paused: keep feeding silence rather than stopping the sink, so the output stays
        // clocked and resuming has no click or restart delay. write() blocks on the output
        // buffer, which also paces this loop.
        if (*paused) {
            memset(s_buf, 0, PAUSE_CHUNK_FRAMES * 2 * sizeof(int16_t));
            err = sink->write(sink, s_buf, PAUSE_CHUNK_FRAMES);
            if (err != ESP_OK) {
                break;
            }
            continue;
        }

        int64_t t0 = esp_timer_get_time();
        int n = dec->read(s_buf, DECODER_MAX_FRAMES);
        stats->decode_us += esp_timer_get_time() - t0;

        if (n < 0) {
            ESP_LOGE(TAG, "%s: decode error", dec->name);
            err = ESP_FAIL;
            break;
        }
        if (n == 0) {
            break;  // end of stream
        }

        stats->reads++;
        stats->audio_us += (uint64_t)n * 1000000ULL / ti->sample_rate;

        err = sink->write(sink, s_buf, n);
        if (err != ESP_OK) {
            break;
        }
    }

    sink->close(sink);
    dec->close();
    return err;
}
