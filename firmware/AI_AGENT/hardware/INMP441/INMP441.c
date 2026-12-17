#include "INMP441.h"

#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "driver/i2s_std.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "INMP441";
static i2s_chan_handle_t s_rx_chan = NULL;

esp_err_t inmp441_init(void)
{
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    esp_err_t ret = i2s_new_channel(&chan_cfg, NULL, &s_rx_chan);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "i2s_new_channel failed: %s", esp_err_to_name(ret));
        return ret;
    }

    i2s_std_config_t std_cfg = {
        .clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(INMP441_SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = (gpio_num_t)INMP441_SCK_PIN,
            .ws   = (gpio_num_t)INMP441_WS_PIN,
            .dout = I2S_GPIO_UNUSED,
            .din  = (gpio_num_t)INMP441_SD_PIN,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv   = false,
            },
        },
    };
    /* L/R pin noi GND -> kenh Left */
    std_cfg.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;

    ret = i2s_channel_init_std_mode(s_rx_chan, &std_cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "i2s_channel_init_std_mode failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = i2s_channel_enable(s_rx_chan);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "i2s_channel_enable failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "INMP441 ready (%d Hz, SCK=GPIO%d, WS=GPIO%d, SD=GPIO%d, L/R=GND)",
             INMP441_SAMPLE_RATE, INMP441_SCK_PIN, INMP441_WS_PIN, INMP441_SD_PIN);
    return ESP_OK;
}

int inmp441_read(int16_t *out_pcm16, size_t sample_count)
{
    if (!s_rx_chan || !out_pcm16 || sample_count == 0) {
        return -1;
    }

    int32_t raw[256];
    if (sample_count > 256) {
        sample_count = 256;
    }

    size_t bytes_read = 0;
    esp_err_t ret = i2s_channel_read(s_rx_chan, raw, sample_count * sizeof(int32_t),
                                     &bytes_read, portMAX_DELAY);
    if (ret != ESP_OK) {
        return -1;
    }

    size_t n = bytes_read / sizeof(int32_t);
    for (size_t i = 0; i < n; i++) {
        int32_t v = raw[i] >> 15; /* 24-bit left-aligned in 32-bit -> 16-bit PCM (tranh clip) */
        if (v > 32767)  v = 32767;
        if (v < -32768) v = -32768;
        out_pcm16[i] = (int16_t)v;
    }
    return (int)n;
}

void inmp441_calc_level(const int16_t *pcm16, size_t count, uint32_t *out_avg, uint32_t *out_peak)
{
    uint64_t sum = 0;
    uint32_t peak = 0;
    for (size_t i = 0; i < count; i++) {
        uint32_t a = (uint32_t)abs((int)pcm16[i]);
        sum += a;
        if (a > peak) peak = a;
    }
    if (out_avg)  *out_avg  = count ? (uint32_t)(sum / count) : 0;
    if (out_peak) *out_peak = peak;
}
