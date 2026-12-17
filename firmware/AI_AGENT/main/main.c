#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "uart_control.h"
#include "ble.h"
#include "INMP441.h"

static const char *TAG = "VIETCAST_AI";

#define REC_SECONDS         5
#define REC_TOTAL_SAMPLES   (INMP441_SAMPLE_RATE * REC_SECONDS)
#define REC_TOTAL_BYTES     (REC_TOTAL_SAMPLES * sizeof(int16_t))

static void on_ble_credentials(const char *user, const char *pass)
{
    ESP_LOGI(TAG, "Credentials ready -> user='%s', pass='%s'", user, pass);
}

static void stream_base64(const uint8_t *data, size_t len)
{
    static const char tbl[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    char line[77];
    size_t pos = 0;

    printf("\nWAV_B64_START %u\n", (unsigned)len);
    for (size_t i = 0; i < len; i += 3) {
        uint32_t v = ((uint32_t)data[i]) << 16;
        if (i + 1 < len) v |= ((uint32_t)data[i + 1]) << 8;
        if (i + 2 < len) v |= (uint32_t)data[i + 2];

        line[pos++] = tbl[(v >> 18) & 0x3F];
        line[pos++] = tbl[(v >> 12) & 0x3F];
        line[pos++] = (i + 1 < len) ? tbl[(v >> 6) & 0x3F] : '=';
        line[pos++] = (i + 2 < len) ? tbl[v & 0x3F] : '=';

        if (pos == 76) {
            line[pos] = '\0';
            puts(line);
            pos = 0;
            /* Yield nhe de tranh watchdog va giu USB buffer on dinh */
            if ((i % 4608) == 0) {
                vTaskDelay(pdMS_TO_TICKS(1));
            }
        }
    }
    if (pos > 0) {
        line[pos] = '\0';
        puts(line);
    }
    printf("WAV_B64_END\n");
    fflush(stdout);
}

static void record_and_send_once(int16_t *buf)
{
    printf("\nREC_START %d\n", REC_SECONDS);
    fflush(stdout);

    size_t collected = 0;
    while (collected < REC_TOTAL_SAMPLES) {
        size_t chunk = REC_TOTAL_SAMPLES - collected;
        if (chunk > 256) chunk = 256;
        int n = inmp441_read(buf + collected, chunk);
        if (n > 0) {
            collected += (size_t)n;
        }
    }

    printf("REC_DONE\n");
    fflush(stdout);
    stream_base64((const uint8_t *)buf, REC_TOTAL_BYTES);
}

static void mic_recorder_task(void *arg)
{
    (void)arg;
    int16_t *pcm_buf = (int16_t *)heap_caps_malloc(REC_TOTAL_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!pcm_buf) {
        pcm_buf = (int16_t *)malloc(REC_TOTAL_BYTES);
    }
    if (!pcm_buf) {
        ESP_LOGE(TAG, "Khong cap phat duoc %u bytes RAM!", (unsigned)REC_TOTAL_BYTES);
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "Chuan bi ghi am %ds (%u KB PSRAM) sau 2 giay...",
             REC_SECONDS, (unsigned)(REC_TOTAL_BYTES / 1024));
    vTaskDelay(pdMS_TO_TICKS(2000));

    /* Tu dong ghi am ngay sau khi khoi dong/RST (hoat dong tren ca UART0 lan USB /dev/ttyACM0) */
    record_and_send_once(pcm_buf);
    ESP_LOGI(TAG, "Hoan tat! Bam nut RST tren board (hoac chay lai record_mic.py) de ghi am lan nua.");

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void app_main(void)
{
    uart_control_init();
    ble_register_cred_cb(on_ble_credentials);
    ESP_ERROR_CHECK(ble_init());
    ESP_ERROR_CHECK(inmp441_init());

    xTaskCreatePinnedToCore(mic_recorder_task, "mic_rec", 6144, NULL, 4, NULL, 1);
}
