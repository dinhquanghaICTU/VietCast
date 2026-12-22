#include <inttypes.h>
#include <stdint.h>

#include "INMP441.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "MIC_TEST";

void app_main(void)
{
    ESP_ERROR_CHECK(inmp441_init());
    ESP_LOGI(TAG, "Noi vao mic INMP441: avg/peak se tang theo am thanh.");
    ESP_LOGI(TAG, "VDD=3V3, GND=GND, SCK=GPIO%d, WS=GPIO%d, SD=GPIO%d, L/R=GND",
             INMP441_SCK_PIN, INMP441_WS_PIN, INMP441_SD_PIN);

    int16_t pcm[256];
    uint64_t amplitude_sum = 0;
    uint32_t sample_count = 0;
    uint32_t peak = 0;
    uint32_t clipped = 0;

    while (1) {
        int n = inmp441_read(pcm, sizeof(pcm) / sizeof(pcm[0]));
        if (n <= 0) {
            ESP_LOGW(TAG, "Khong doc duoc mau tu mic");
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        uint32_t block_avg, block_peak;
        inmp441_calc_level(pcm, (size_t)n, &block_avg, &block_peak);
        amplitude_sum += (uint64_t)block_avg * (uint32_t)n;
        sample_count += (uint32_t)n;
        if (block_peak > peak) {
            peak = block_peak;
        }
        for (int i = 0; i < n; ++i) {
            if (pcm[i] == INT16_MAX || pcm[i] == INT16_MIN) {
                ++clipped;
            }
        }

        /* Doc lien tuc, chi in thong ke moi khoang 500 ms. */
        if (sample_count >= INMP441_SAMPLE_RATE / 2) {
            ESP_LOGI(TAG, "avg=%" PRIu32 " | peak=%" PRIu32 " | clipped=%" PRIu32 "/%" PRIu32,
                     (uint32_t)(amplitude_sum / sample_count), peak, clipped, sample_count);
            amplitude_sum = 0;
            sample_count = 0;
            peak = 0;
            clipped = 0;
        }
    }
}
