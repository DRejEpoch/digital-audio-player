// Sink for the original ESP32's built-in 8-bit DAC (GPIO25 = CH1, GPIO26 = CH2).
// Low quality: for prototyping the pipeline only. Wire GPIO25 -> 10 uF cap ->
// powered speaker / amp input (NOT directly into headphones), GND -> GND.
#include "audio_sink.h"
#include "driver/dac_continuous.h"
#include "esp_log.h"

static const char *TAG = "sink_dac";
#define CHUNK_FRAMES 256

static dac_continuous_handle_t s_dac;
static uint8_t s_buf[CHUNK_FRAMES];

static esp_err_t dac_open(audio_sink_t *s, uint32_t sample_rate)
{
    dac_continuous_config_t cfg = {
        .chan_mask = DAC_CHANNEL_MASK_ALL,
        .desc_num = 8,
        .buf_size = 1024,
        .freq_hz = sample_rate,
        .offset = 0,
        .clk_src = DAC_DIGI_CLK_SRC_APLL,  // APLL gives accurate audio rates
        .chan_mode = DAC_CHANNEL_MODE_SIMUL,  // same mono sample on both pins
    };
    esp_err_t err = dac_continuous_new_channels(&cfg, &s_dac);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "new_channels failed: %s", esp_err_to_name(err));
        return err;
    }
    err = dac_continuous_enable(s_dac);
    ESP_LOGI(TAG, "opened at %lu Hz", (unsigned long)sample_rate);
    return err;
}

static esp_err_t dac_write(audio_sink_t *s, const int16_t *frames, size_t n_frames)
{
    const int32_t vol = s->volume;
    while (n_frames) {
        size_t n = n_frames < CHUNK_FRAMES ? n_frames : CHUNK_FRAMES;
        for (size_t i = 0; i < n; i++) {
            int32_t mono = ((int32_t)frames[2 * i] + frames[2 * i + 1]) / 2;
            mono = mono * vol / 100;
            s_buf[i] = (uint8_t)((mono >> 8) + 128);  // int16 -> unsigned 8-bit
        }
        esp_err_t err = dac_continuous_write(s_dac, s_buf, n, NULL, -1);
        if (err != ESP_OK) return err;
        frames += 2 * n;
        n_frames -= n;
    }
    return ESP_OK;
}

static void dac_close(audio_sink_t *s)
{
    if (!s_dac) return;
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

audio_sink_t *audio_sink_dac_get(void) { return &s_sink; }
