#ifndef __INMP441_H__
#define __INMP441_H__

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "config.h"

esp_err_t inmp441_init(void);
int inmp441_read(int16_t *out_pcm16, size_t sample_count);
void inmp441_calc_level(const int16_t *pcm16, size_t count, uint32_t *out_avg, uint32_t *out_peak);

#endif /* __INMP441_H__ */
