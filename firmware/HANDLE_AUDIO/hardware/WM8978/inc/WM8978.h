#ifndef __WM8978_H__
#define __WM8978_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif



#define WM8978_I2C_ADDR_7BIT    0x1AU
#define WM8978_I2C_ADDR_WRITE   (WM8978_I2C_ADDR_7BIT << 1)

#define WM8978_SAMPLE_RATE_16K  16000U
#define WM8978_SAMPLE_RATE_48K  48000U

#define WM8978_MIC_PGA_MAX      63U     /* 0..63: -12 dB .. +35.25 dB */
#define WM8978_HP_VOL_MAX       63U     /* 0..63: -57 dB .. +6 dB */

/**
 * @brief Khoi tao I2C1 + cau hinh thanh ghi WM8978 + khoi tao I2S3 Full-Duplex.
 *        Luu y: Goi SystemClock_Init() va delay_init() truoc khi goi ham nay.
 *        Tai nghe duoc mute san khi khoi tao xong; goi wm8978_set_mute(false)
 *        sau khi da bat DMA + wm8978_audio_start() de chong tieng bup.
 *
 * @param sample_rate Tan so lay mau (WM8978_SAMPLE_RATE_48K hoac WM8978_SAMPLE_RATE_16K)
 * @return true neu WM8978 phan hoi I2C ACK va khoi tao thanh cong.
 */
bool wm8978_init(uint32_t sample_rate);

/**
 * @brief Bat I2S3ext (RX) va SPI3 (TX) de bat dau phat xung clock & truyen am thanh.
 *        (Goi dma_audio_start() truoc khi goi ham nay!)
 */
void wm8978_audio_start(void);

/**
 * @brief Dung I2S3ext va SPI3.
 */
void wm8978_audio_stop(void);

/**
 * @brief Ghi truc tiep 1 thanh ghi 9-bit cua WM8978 qua I2C1.
 * @param reg Dia chi thanh ghi (0..57)
 * @param val Gia tri 9-bit (0x000..0x1FF)
 */
bool wm8978_write_reg(uint8_t reg, uint16_t val);

/**
 * @brief Chinh do nhay Micro (PGA 0..63 + Boost +20 dB) theo thoi gian thuc.
 */
bool wm8978_set_mic_gain(uint8_t gain_0_63, bool boost_20db);

/**
 * @brief Chinh am luong tai nghe LOUT1/ROUT1 (0..63) theo thoi gian thuc.
 */
bool wm8978_set_hp_volume(uint8_t vol_0_63);

/**
 * @brief Bat/tat soft-mute DAC va tai nghe (dung de chong tieng bup khi boot/tat).
 */
bool wm8978_set_mute(bool mute);

/**
 * @brief Bat/tat tron nhac nen truc tiep tu cong AUX (AUXL/AUXR) vao tai nghe.
 * @param enable    true = tron nhac AUX vao output mixer, false = tat
 * @param level_0_7 Muc am luong AUX (0 = -15 dB .. 5 = 0 dB .. 7 = +6 dB)
 */
bool wm8978_set_aux_mix(bool enable, uint8_t level_0_7);

/**
 * @brief Bat/tat ngo vao Line-In (L2/R2 - cong "音频输入" tren nhieu module WM8978).
 * @param enable    true = bat L2/R2 vao Boost/ADC, false = tat
 * @param level_0_7 Muc am luong Line-In (1 = -12 dB .. 5 = 0 dB .. 7 = +6 dB)
 */
bool wm8978_set_linein(bool enable, uint8_t level_0_7);

#ifdef __cplusplus
}
#endif

#endif /* __WM8978_H__ */
