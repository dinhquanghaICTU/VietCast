#ifndef __DMA_MANAGER_H__
#define __DMA_MANAGER_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 *  VIETCAST AI (STM32F411CEU6) - QUAN LY DMA TAP TRUNG (RM0383 Chuong 9)
 *
 *  Phan bo Stream/Channel (khong trung lap):
 *   - Audio I2S3 RX (WM8978 -> RAM) : DMA1_Stream0 / Channel 3 (I2S3_EXT_RX)
 *   - Audio I2S3 TX (RAM -> WM8978) : DMA1_Stream7 / Channel 0 (SPI3_TX)
 *   - ADC1 Bien tro (ADC -> RAM)    : DMA2_Stream0 / Channel 0 (ADC1)
 * ============================================================================ */

#define DMA_AUDIO_FAULT_NONE        0x00U
#define DMA_AUDIO_FAULT_RX_ERR      0x01U   /* Loi truyen DMA RX (TE/DME/FE) */
#define DMA_AUDIO_FAULT_DEADLINE    0x02U   /* CPU xu ly tre (HT & TC cung bat) */
#define DMA_AUDIO_FAULT_TX_ERR      0x04U   /* Loi truyen DMA TX (TE/DME/FE) */

/**
 * @brief Callback goi moi khi DMA do day 1 nua bo dem kep (Double Buffer).
 *        Chay trong ngu canh ngat DMA1_Stream0 (Priority 4):
 *        KHONG goi printf, delay, malloc hoac ham FreeRTOS trong callback nay!
 *
 * @param rx_half      Con tro toi nua buffer RX vua thu xong tu WM8978
 * @param tx_half      Con tro toi nua buffer TX can ghi de phat ra WM8978
 * @param sample_count So luong int16_t trong 1 nua buffer (= total_samples / 2)
 */
typedef void (*dma_audio_half_cb_t)(int16_t *rx_half, int16_t *tx_half, uint32_t sample_count);



/**
 * @brief Khoi tao DMA1 Stream0 (RX) & Stream7 (TX) che do Circular Double-Buffer.
 * @param rx_buf        Mang int16_t thu am (kich thuoc total_samples)
 * @param tx_buf        Mang int16_t phat am (kich thuoc total_samples)
 * @param total_samples Tong so phan tu int16_t (phai la so chan, vd: 256)
 * @param cb            Ham callback DSP xu ly moi nua buffer
 * @return true neu tham so hop le va khoi tao xong.
 */
bool dma_audio_init(int16_t *rx_buf, int16_t *tx_buf,
                    uint32_t total_samples, dma_audio_half_cb_t cb);

/**
 * @brief Bat DMA1 Stream0/Stream7 va cho phep yeu cau DMA cua I2S3/I2S3ext.
 *        (Goi truoc khi I2S_Cmd(I2S3ext, ENABLE) va I2S_Cmd(SPI3, ENABLE))
 */
void dma_audio_start(void);

/**
 * @brief Dung DMA Audio va tat ngat DMA1_Stream0.
 */
void dma_audio_stop(void);

/**
 * @brief Doc co loi DMA Audio (0 = binh thuong, != 0 = co loi).
 */
uint32_t dma_audio_get_fault(void);

/**
 * @brief Xoa co loi DMA Audio.
 */
void dma_audio_clear_fault(void);



/**
 * @brief Khoi tao DMA2 Stream0 Channel 0 quet vong tron cac kenh ADC1 (num van).
 * @param adc_buf       Mang uint16_t luu gia tri ADC (0..4095)
 * @param channel_count So luong kenh ADC (so num bien tro)
 * @return true neu tham so hop le.
 */
bool dma_adc_init(uint16_t *adc_buf, uint32_t channel_count);

/**
 * @brief Bat DMA2 Stream0 (khong dung ngat, tu dong cap nhat mang adc_buf).
 */
void dma_adc_start(void);

/**
 * @brief Dung DMA2 Stream0.
 */
void dma_adc_stop(void);

#ifdef __cplusplus
}
#endif

#endif /* __DMA_MANAGER_H__ */
