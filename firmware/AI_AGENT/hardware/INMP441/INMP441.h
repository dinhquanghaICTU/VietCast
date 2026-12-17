#ifndef __INMP441_H__
#define __INMP441_H__

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#define INMP441_SAMPLE_RATE     16000
#define INMP441_SCK_PIN         4   /* BCLK */
#define INMP441_WS_PIN          5   /* LRCK */
#define INMP441_SD_PIN          6   /* DOUT -> ESP32 DIN */

esp_err_t inmp441_init(void);
int inmp441_read(int16_t *out_pcm16, size_t sample_count);
void inmp441_calc_level(const int16_t *pcm16, size_t count, uint32_t *out_avg, uint32_t *out_peak);

#endif /* __INMP441_H__ */
