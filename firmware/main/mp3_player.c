// MP3 playback: decodes an in-memory MP3 one frame at a time with minimp3 and
// streams the PCM to an audio_sink_t. Decoding happens in the caller's task;
// the sink's blocking write() is what keeps playback running at real-time speed.
#include "mp3_player.h"
#include <string.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "minimp3.h"

static const char *TAG = "mp3";

// Large decoder state lives in static RAM, not on the task stack.
static mp3dec_t s_dec;
static int16_t s_pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
static int16_t s_stereo[MINIMP3_MAX_SAMPLES_PER_FRAME];  // mono expanded to stereo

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

esp_err_t mp3_play_buffer(const uint8_t *data, size_t len, audio_sink_t *sink,
                          volatile bool *paused, mp3_stats_t *stats)
{
    memset(stats, 0, sizeof(*stats));
    mp3dec_init(&s_dec);
    size_t pos = id3v2_size(data, len);  // byte offset of the next frame to decode
    // The sink is opened lazily, once the first frame tells us the sample rate.
    bool sink_open = false;

    while (pos < len) {
        // Paused: keep feeding silence rather than stopping the sink, so the
        // output stays clocked and resuming has no click or restart delay.
        if (*paused) {
            if (sink_open) {  // write() blocks on DMA, pacing this loop
                memset(s_stereo, 0, 256 * 2 * sizeof(int16_t));
                sink->write(sink, s_stereo, 256);
            } else {
                vTaskDelay(pdMS_TO_TICKS(20));  // nothing paces us yet: don't busy-spin
            }
            continue;
        }

        // Decode exactly one frame (1152 samples per channel for MPEG-1 Layer III)
        // and time it, so we can report decode cost as a share of real time.
        mp3dec_frame_info_t info;
        int64_t t0 = esp_timer_get_time();
        int samples = mp3dec_decode_frame(&s_dec, data + pos, len - pos, s_pcm, &info);
        int64_t dt = esp_timer_get_time() - t0;

        if (info.frame_bytes == 0) break;  // no more frames found
        pos += info.frame_bytes;
        if (samples == 0) continue;        // skipped junk / decoder priming

        if (!sink_open) {
            stats->sample_rate = info.hz;
            stats->channels = info.channels;
            stats->bitrate_kbps = info.bitrate_kbps;
            ESP_LOGI(TAG, "stream: %d Hz, %d ch, %d kbps", info.hz, info.channels,
                     info.bitrate_kbps);
            esp_err_t err = sink->open(sink, info.hz);
            if (err != ESP_OK) return err;
            sink_open = true;
        }

        // Sinks always take interleaved stereo; duplicate mono samples to L and R.
        const int16_t *out = s_pcm;
        if (info.channels == 1) {
            for (int i = 0; i < samples; i++) {
                s_stereo[2 * i] = s_stereo[2 * i + 1] = s_pcm[i];
            }
            out = s_stereo;
        }

        // Note: 'samples' is per channel, so this is the frame's playback duration.
        stats->frames_decoded++;
        stats->decode_us += dt;
        stats->audio_us += (uint64_t)samples * 1000000ULL / info.hz;

        esp_err_t err = sink->write(sink, out, samples);
        if (err != ESP_OK) return err;
    }

    // Close at end of file so the next file can reopen it at its own sample rate.
    if (sink_open) sink->close(sink);
    return ESP_OK;
}
