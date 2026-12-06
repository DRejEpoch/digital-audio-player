/**
 * @file audio_sink_dac.c
 * @brief Audio sink for the original ESP32's built-in 8-bit DAC (GPIO25 = CH1, GPIO26 = CH2).
 *
 * Prototyping only: 8-bit output is low quality. Stereo is mixed to mono and the same sample
 * is driven on both pins. To listen, wire GPIO25 -> 10 uF capacitor -> a powered speaker or
 * amp input, and GND -> GND. Do not connect headphones directly: the pin can't drive them.
 */
#include "driver/dac_continuous.h"
#include "esp_log.h"

#include "audio_sink.h"

static const char *TAG = "sink_dac";

/** Frames converted per DMA write; also the size of the 8-bit conversion buffer. */
#define CHUNK_FRAMES 256

static dac_continuous_handle_t s_dac; /**< NULL while closed. */
static uint8_t s_buf[CHUNK_FRAMES];   /**< int16 stereo -> uint8 mono conversion buffer. */

static esp_err_t dac_open(audio_sink_t *s, uint32_t sample_rate)
{
    dac_continuous_config_t cfg = {
        .chan_mask = DAC_CHANNEL_MASK_ALL,
        .desc_num = 8,  // 8 DMA descriptors x 1 KB: ~185 ms of buffering at 44.1 kHz
        .buf_size = 1024,
        .freq_hz = sample_rate,
        .offset = 0,
        .clk_src = DAC_DIGI_CLK_SRC_APLL,     // APLL gives accurate audio rates
        .chan_mode = DAC_CHANNEL_MODE_SIMUL,  // same mono sample on both pins
    };
    esp_err_t err = dac_continuous_new_channels(&cfg, &s_dac);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "new_channels failed: %s", esp_err_to_name(err));
        return err;
    }
    err = dac_continuous_enable(s_dac);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "enable failed: %s", esp_err_to_name(err));
        dac_continuous_del_channels(s_dac);  // don't leak the channels we just created
        s_dac = NULL;
        return err;
    }
    ESP_LOGI(TAG, "opened at %lu Hz", (unsigned long)sample_rate);
    return ESP_OK;
}

static esp_err_t dac_write(audio_sink_t *s, const int16_t *frames, size_t n_frames)
{
    const int32_t vol = s->volume;
    while (n_frames) {
        size_t n = n_frames < CHUNK_FRAMES ? n_frames : CHUNK_FRAMES;
        for (size_t i = 0; i < n; i++) {
            int32_t mono = ((int32_t)frames[2 * i] + frames[2 * i + 1]) / 2;
            mono = mono * vol / 100;
            s_buf[i] = (uint8_t)((mono >> 8) + 128);  // signed 16-bit -> unsigned 8-bit
        }
        // Timeout -1 = wait for free DMA space: this is what paces playback in real time.
        esp_err_t err = dac_continuous_write(s_dac, s_buf, n, NULL, -1);
        if (err != ESP_OK) {
            return err;
        }
        frames += 2 * n;
        n_frames -= n;
    }
    return ESP_OK;
}

static void dac_close(audio_sink_t *s)
{
    if (!s_dac) {
        return;
    }
    dac_continuous_disable(s_dac);
    dac_continuous_del_channels(s_dac);
    s_dac = NULL;
}

static audio_sink_t s_sink = {
    .name = "esp32-dac",
    .open = dac_open,
    .write = dac_write,
    .close = dac_close,
    .volume = 60,
};

audio_sink_t *audio_sink_dac_get(void)
{
    return &s_sink;
}
