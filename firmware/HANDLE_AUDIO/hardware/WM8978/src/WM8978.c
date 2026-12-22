#include "WM8978.h"

#include "delay.h"
#include "stm32f4xx_gpio.h"
#include "stm32f4xx_i2c.h"
#include "stm32f4xx_rcc.h"
#include "stm32f4xx_spi.h"

#define WM8978_I2C_TIMEOUT_US   10000U

static uint8_t s_hp_vol = 45U;
static bool s_is_muted = true;
static bool s_mic_boost_20db = true;
static uint8_t s_linein_level = 0U; /* 0 = tat, 1..7 = -12dB..+6dB */



static bool i2c_wait_event(uint32_t event)
{
    uint32_t start = TIM2->CNT;
    while (I2C_CheckEvent(I2C1, event) == ERROR) {
        if ((I2C1->SR1 & (I2C_SR1_AF | I2C_SR1_BERR | I2C_SR1_ARLO | I2C_SR1_OVR)) != 0U ||
            (uint32_t)(TIM2->CNT - start) >= WM8978_I2C_TIMEOUT_US) {
            return false;
        }
    }
    return true;
}

static void wm8978_i2c_init(void)
{
    GPIO_InitTypeDef gpio;
    I2C_InitTypeDef i2c;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);

    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin   = GPIO_Pin_6 | GPIO_Pin_7;
    gpio.GPIO_Mode  = GPIO_Mode_AF;
    gpio.GPIO_OType = GPIO_OType_OD;
    gpio.GPIO_PuPd  = GPIO_PuPd_UP;
    gpio.GPIO_Speed = GPIO_Speed_25MHz;
    GPIO_Init(GPIOB, &gpio);

    GPIO_PinAFConfig(GPIOB, GPIO_PinSource6, GPIO_AF_I2C1);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource7, GPIO_AF_I2C1);

    I2C_DeInit(I2C1);
    I2C_StructInit(&i2c);
    i2c.I2C_ClockSpeed = 100000U;
    I2C_Init(I2C1, &i2c);
    I2C_Cmd(I2C1, ENABLE);
}

bool wm8978_write_reg(uint8_t reg, uint16_t val)
{
    uint32_t start = TIM2->CNT;
    while (I2C_GetFlagStatus(I2C1, I2C_FLAG_BUSY) == SET) {
        if ((uint32_t)(TIM2->CNT - start) >= WM8978_I2C_TIMEOUT_US) {
            return false;
        }
    }

    I2C_GenerateSTART(I2C1, ENABLE);
    if (!i2c_wait_event(I2C_EVENT_MASTER_MODE_SELECT)) goto err;

    I2C_Send7bitAddress(I2C1, WM8978_I2C_ADDR_WRITE, I2C_Direction_Transmitter);
    if (!i2c_wait_event(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED)) goto err;

    /* Khung 16-bit cua WM8978: 7-bit dia chi thanh ghi + 9-bit du lieu */
    I2C_SendData(I2C1, (uint8_t)((reg << 1) | ((val >> 8) & 0x01U)));
    if (!i2c_wait_event(I2C_EVENT_MASTER_BYTE_TRANSMITTED)) goto err;

    I2C_SendData(I2C1, (uint8_t)(val & 0xFFU));
    if (!i2c_wait_event(I2C_EVENT_MASTER_BYTE_TRANSMITTED)) goto err;

    I2C_GenerateSTOP(I2C1, ENABLE);
    return true;

err:
    I2C_GenerateSTOP(I2C1, ENABLE);
    I2C_ClearFlag(I2C1, I2C_FLAG_AF | I2C_FLAG_BERR | I2C_FLAG_ARLO | I2C_FLAG_OVR);
    return false;
}



static void wm8978_i2s3_init(uint32_t sample_rate)
{
    GPIO_InitTypeDef gpio;
    I2S_InitTypeDef i2s;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI3, ENABLE);

    GPIO_StructInit(&gpio);
    gpio.GPIO_Mode  = GPIO_Mode_AF;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;

    /* PA4 = I2S3_WS (FSA) */
    gpio.GPIO_Pin = GPIO_Pin_4;
    GPIO_Init(GPIOA, &gpio);

    /* PB3 = SCK, PB4 = I2S3ext_SD (ADCDAT), PB5 = SD (DACDAT), PB10 = MCK */
    gpio.GPIO_Pin = GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_10;
    GPIO_Init(GPIOB, &gpio);

    GPIO_PinAFConfig(GPIOA, GPIO_PinSource4,  GPIO_AF_SPI3);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource3,  GPIO_AF_SPI3);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource4,  GPIO_AF7_SPI3); /* RX la AF7! */
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource5,  GPIO_AF_SPI3);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource10, GPIO_AF_SPI3);

    SPI_I2S_DeInit(SPI3);
    I2S_StructInit(&i2s);
    i2s.I2S_Mode       = I2S_Mode_MasterTx;
    i2s.I2S_Standard   = I2S_Standard_Phillips;
    i2s.I2S_DataFormat = I2S_DataFormat_16b;
    i2s.I2S_MCLKOutput = I2S_MCLKOutput_Enable;
    i2s.I2S_AudioFreq  = sample_rate;
    i2s.I2S_CPOL       = I2S_CPOL_Low;

    I2S_Init(SPI3, &i2s);
    I2S_FullDuplexConfig(I2S3ext, &i2s);
}



bool wm8978_init(uint32_t sample_rate)
{
    wm8978_i2c_init();
    delay_ms(50);

    /* Software Reset + kiem tra ACK tren I2C */
    if (!wm8978_write_reg(0, 0x000)) {
        return false;
    }

    /* Mute tai nghe + DAC truoc khi cap nguon de chong tieng bup */
    s_is_muted = true;
    if (!wm8978_write_reg(52, 0x140)) return false;
    if (!wm8978_write_reg(53, 0x140)) return false;
    if (!wm8978_write_reg(10, 0x048)) return false; /* DAC soft mute + 128x OSR */

    /* Khoi dong nguon mem cho tu VMID on dinh */
    if (!wm8978_write_reg(3, 0x00F))  return false; /* DAC L/R + Output Mixers */
    if (!wm8978_write_reg(1, 0x007))  return false; /* BUFIOEN + VMID 5k fast charge */
    delay_ms(250);
    if (!wm8978_write_reg(1, 0x11D))  return false; /* BUFDCOPEN + MICBIAS + BIAS + VMID 75k */
    if (!wm8978_write_reg(2, 0x1BF))  return false; /* HP L/R + Boost L/R + PGA L/R + ADC L/R */

    /* Cau hinh giao tiep I2S 16-bit Philips, Slave (nhan MCLK 256*Fs tu STM32) */
    if (!wm8978_write_reg(4, 0x010))  return false;
    if (!wm8978_write_reg(5, 0x000))  return false;
    if (!wm8978_write_reg(6, 0x000))  return false;

    /* R7: He so loc noi theo tan so lay mau (0x000 = 48kHz, 0x006 = 16kHz) */
    uint16_t r7_sr = (sample_rate <= 16000U) ? 0x006U : 0x000U;
    if (!wm8978_write_reg(7, r7_sr))  return false;

    /* Digital Volume 0 dB + ADC High-Pass Filter + 128x OSR */
    if (!wm8978_write_reg(11, 0x1FF)) return false;
    if (!wm8978_write_reg(12, 0x1FF)) return false;
    if (!wm8978_write_reg(14, 0x108)) return false;
    if (!wm8978_write_reg(15, 0x1FF)) return false;
    if (!wm8978_write_reg(16, 0x1FF)) return false;

    /* Tat ALC & Noise Gate phan cung (de DSP STM32 chu dong xu ly) */
    if (!wm8978_write_reg(32, 0x000)) return false;
    if (!wm8978_write_reg(35, 0x000)) return false;

    /* MICBIAS = 0.9*AVDD (~2.97V max) + noi ca LIP/LIN va RIP/RIN vao PGA */
    if (!wm8978_write_reg(44, 0x133)) return false;

    /* Mac dinh Mic PGA = 50/63, Boost +20 dB */
    if (!wm8978_set_mic_gain(50U, true)) return false;

    /* Output Control + Route DAC ra Output Mixer (khong bypass analog) */
    if (!wm8978_write_reg(49, 0x002)) return false;
    if (!wm8978_write_reg(50, 0x001)) return false;
    if (!wm8978_write_reg(51, 0x001)) return false;

    /* Khoi tao I2S3 Full-Duplex tren STM32 */
    wm8978_i2s3_init(sample_rate);
    return true;
}

void wm8978_audio_start(void)
{
    /* Bat RX (I2S3ext) truoc khi Master TX (SPI3) bat dau phat xung clock */
    I2S_Cmd(I2S3ext, ENABLE);
    I2S_Cmd(SPI3, ENABLE);
}

void wm8978_audio_stop(void)
{
    I2S_Cmd(SPI3, DISABLE);
    I2S_Cmd(I2S3ext, DISABLE);
}

static bool wm8978_update_boost_regs(void)
{
    uint16_t boost_val = (s_mic_boost_20db ? 0x100U : 0x000U) |
                         ((uint16_t)(s_linein_level & 0x07U) << 4);
    if (!wm8978_write_reg(47, boost_val)) return false;
    if (!wm8978_write_reg(48, boost_val)) return false;
    return true;
}

bool wm8978_set_mic_gain(uint8_t gain_0_63, bool boost_20db)
{
    if (gain_0_63 > WM8978_MIC_PGA_MAX) {
        gain_0_63 = WM8978_MIC_PGA_MAX;
    }
    s_mic_boost_20db = boost_20db;
    uint16_t pga_val = (uint16_t)(0x100U | gain_0_63);

    if (!wm8978_write_reg(45, pga_val)) return false;
    if (!wm8978_write_reg(46, pga_val)) return false;
    return wm8978_update_boost_regs();
}

bool wm8978_set_linein(bool enable, uint8_t level_0_7)
{
    if (!enable) {
        s_linein_level = 0U;
    } else {
        if (level_0_7 < 1U) level_0_7 = 1U;
        if (level_0_7 > 7U) level_0_7 = 7U;
        s_linein_level = level_0_7;
    }
    return wm8978_update_boost_regs();
}

bool wm8978_set_hp_volume(uint8_t vol_0_63)
{
    if (vol_0_63 > WM8978_HP_VOL_MAX) {
        vol_0_63 = WM8978_HP_VOL_MAX;
    }
    s_hp_vol = vol_0_63;
    if (s_is_muted) {
        return true; /* Luu muc vol, se ap dung khi goi wm8978_set_mute(false) */
    }
    uint16_t reg_val = (uint16_t)(0x100U | s_hp_vol);
    if (!wm8978_write_reg(52, reg_val)) return false;
    if (!wm8978_write_reg(53, reg_val)) return false;
    return true;
}

bool wm8978_set_mute(bool mute)
{
    s_is_muted = mute;
    if (mute) {
        if (!wm8978_write_reg(10, 0x048)) return false; /* DAC soft mute */
        if (!wm8978_write_reg(52, 0x140)) return false; /* HP L mute */
        if (!wm8978_write_reg(53, 0x140)) return false; /* HP R mute */
    } else {
        uint16_t reg_val = (uint16_t)(0x100U | s_hp_vol);
        if (!wm8978_write_reg(52, reg_val)) return false;
        if (!wm8978_write_reg(53, reg_val)) return false;
        if (!wm8978_write_reg(10, 0x008))   return false; /* Bo DAC soft mute */
    }
    return true;
}

bool wm8978_set_aux_mix(bool enable, uint8_t level_0_7)
{
    if (level_0_7 > 7U) {
        level_0_7 = 7U;
    }
    /* R50/R51: bit 0 = DAC->Mix, bit 5 = AUX->Mix, bit 8..6 = AUX vol (0..7) */
    uint16_t reg_val = 0x001U;
    if (enable) {
        reg_val |= (uint16_t)(0x020U | ((uint16_t)level_0_7 << 6));
    }
    if (!wm8978_write_reg(50, reg_val)) return false;
    if (!wm8978_write_reg(51, reg_val)) return false;
    return true;
}
