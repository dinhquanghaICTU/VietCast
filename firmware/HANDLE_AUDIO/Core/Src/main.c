#include "main.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "delay.h"
#include "led.h"
#include "uart_debug.h"
#include "misc.h"
#include "stm32f4xx_dma.h"
#include "stm32f4xx_gpio.h"
#include "stm32f4xx_i2c.h"
#include "stm32f4xx_rcc.h"
#include "stm32f4xx_spi.h"

/* WM8978 test, Black Pill F411CE with HSE 25 MHz.
 * I2C1: SCL=PB6, SDA=PB7; add pull-ups to 3V3 if absent on module.
 * I2S3: MCK=PB10, SCK=PB3, FSA/WS=PA4, DACDAT=PB5, ADCDAT=PB4.
 * DAT/SDB labels vary: DACDAT is codec input, ADCDAT is codec output.
 * Mic plugs into codec MIC input; headphones into LOUT1/ROUT1 output.
 * UART log: PA9 TX, 115200 8N1, common GND. USB CDC is not implemented.
 * References: RM0383 chapters 9/20 and WM8978 datasheet register map.
 */
#define WM_ADDRESS          (0x1AU << 1)
#define WM_MIC_PGA          63U     /* 0..63: -12 .. +35.25 dB; 63 = +35.25 dB */
#define WM_HEADPHONE_VOL    40U     /* 0..63: -57 .. +6 dB; 40 = -17 dB */
#define WM_TEST_TONE        0       /* 1: ~1 kHz tone instead of mic loopback */
#define AUDIO_RATE          16000U
#define AUDIO_SAMPLES       1024U   /* Interleaved stereo halfwords */
#define HALF_SAMPLES        (AUDIO_SAMPLES / 2U)
#define I2C_TIMEOUT_US      10000U
#define RECORD_SECONDS      3U
#define RECORD_SAMPLES      (AUDIO_RATE * RECORD_SECONDS)
#define ECHO_DELAY_MS        220U
#define ECHO_WET_PERCENT     100U   /* Full delayed signal mixed with dry voice. */
#define ECHO_FEEDBACK_PERCENT 85U   /* Long tail; stays below endless feedback. */
#define ECHO_SAMPLES         (AUDIO_RATE * ECHO_DELAY_MS / 1000U)

_Static_assert(ECHO_FEEDBACK_PERCENT < 100U, "Echo feedback must decay");
_Static_assert(ECHO_WET_PERCENT <= 100U, "Echo wet level exceeds 100 percent");

static int16_t echo_pcm[ECHO_SAMPLES];
static uint32_t echo_index;
static volatile uint32_t echo_clipped;

static volatile int16_t rx_pcm[AUDIO_SAMPLES];
static volatile int16_t tx_pcm[AUDIO_SAMPLES];
static volatile uint64_t sum_left, sum_right;
static volatile uint32_t peak_left, peak_right, stat_frames, clipped;
static volatile uint32_t dma_fault;
static uint32_t warmup_frames;
static int32_t gain_q15;
static bool audio_started;
static volatile bool streaming;
static volatile uint32_t stream_head, stream_tail;
static volatile uint32_t stream_dropped;
static int16_t stream_pcm[4096];
/* 96 KB fits the F411's 128 KB SRAM alongside DMA buffers and stack.
 * Only the audio ISR writes PCM; main sends it after capture is complete.
 */
static volatile int16_t record_pcm[RECORD_SAMPLES];
static volatile uint32_t record_count;
static volatile bool record_active;

static void record_send(void)
{
    const volatile uint8_t *bytes = (const volatile uint8_t *)record_pcm;
    const uint32_t length = sizeof(record_pcm);
    uint32_t checksum = 0;
    char header[96];
    for (uint32_t i = 0; i < length; ++i) checksum += bytes[i];
    snprintf(header, sizeof(header), "\r\nWM_REC_START %lu %lu 1 2 %lu\r\n",
             (unsigned long)length, (unsigned long)AUDIO_RATE, (unsigned long)checksum);
    uart_debug_sendstring(header);
    /* Raw PCM16 little-endian; no text logs inside the binary payload.
     * UART output stays in main; audio DMA IRQ continues servicing loopback.
     */
    for (uint32_t i = 0; i < length; ++i) uart_debug_sendchar((char)bytes[i]);
    uart_debug_sendstring("\r\nWM_REC_END\r\n");
}

static void fail(const char *message)
{
    /* Main context only. Stop audio before displaying a persistent error. */
    if (audio_started) {
        I2S_Cmd(SPI3, DISABLE);
        I2S_Cmd(I2S3ext, DISABLE);
        SPI_I2S_DMACmd(SPI3, SPI_I2S_DMAReq_Tx, DISABLE);
        SPI_I2S_DMACmd(I2S3ext, SPI_I2S_DMAReq_Rx, DISABLE);
        NVIC_DisableIRQ(DMA1_Stream0_IRQn);
    }
    uart_debug_sendstring(message);
    uart_debug_sendstring("\r\n");
    while (1) {
        led_on();
        delay_ms(150);
        led_off();
        delay_ms(150);
    }
}

static bool i2c_wait_event(uint32_t event)
{
    uint32_t start = TIM2->CNT;
    while (I2C_CheckEvent(I2C1, event) == ERROR) {
        if ((I2C1->SR1 & (I2C_SR1_AF | I2C_SR1_BERR | I2C_SR1_ARLO |
                          I2C_SR1_OVR)) != 0U ||
            (uint32_t)(TIM2->CNT - start) >= I2C_TIMEOUT_US) {
            return false;
        }
    }
    return true;
}

static bool wm_write(uint8_t reg, uint16_t value)
{
    uint32_t start = TIM2->CNT;
    while (I2C_GetFlagStatus(I2C1, I2C_FLAG_BUSY) == SET) {
        if ((uint32_t)(TIM2->CNT - start) >= I2C_TIMEOUT_US) return false;
    }
    I2C_GenerateSTART(I2C1, ENABLE);
    if (!i2c_wait_event(I2C_EVENT_MASTER_MODE_SELECT)) goto error;
    I2C_Send7bitAddress(I2C1, WM_ADDRESS, I2C_Direction_Transmitter);
    if (!i2c_wait_event(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED)) goto error;
    /* WM8978 control word: 7-bit register address plus 9-bit register value. */
    I2C_SendData(I2C1, (uint8_t)((reg << 1) | ((value >> 8) & 1U)));
    if (!i2c_wait_event(I2C_EVENT_MASTER_BYTE_TRANSMITTED)) goto error;
    I2C_SendData(I2C1, (uint8_t)value);
    if (!i2c_wait_event(I2C_EVENT_MASTER_BYTE_TRANSMITTED)) goto error;
    I2C_GenerateSTOP(I2C1, ENABLE);
    return true;
error:
    I2C_GenerateSTOP(I2C1, ENABLE);
    I2C_ClearFlag(I2C1, I2C_FLAG_AF | I2C_FLAG_BERR | I2C_FLAG_ARLO | I2C_FLAG_OVR);
    return false;
}

static void wm_set(uint8_t reg, uint16_t value)
{
    if (!wm_write(reg, value)) {
        char message[96];
        snprintf(message, sizeof(message),
                 "WM8978: I2C loi tai R%u. Kiem tra PB6/PB7, 3V3, GND va pull-up.", reg);
        fail(message);
    }
}

static void codec_i2c_init(void)
{
    GPIO_InitTypeDef gpio;
    I2C_InitTypeDef i2c;
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);
    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
    gpio.GPIO_Mode = GPIO_Mode_AF;
    gpio.GPIO_OType = GPIO_OType_OD;
    gpio.GPIO_PuPd = GPIO_PuPd_UP;
    gpio.GPIO_Speed = GPIO_Speed_25MHz;
    GPIO_Init(GPIOB, &gpio);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource6, GPIO_AF_I2C1);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource7, GPIO_AF_I2C1);
    I2C_DeInit(I2C1);
    I2C_StructInit(&i2c);
    i2c.I2C_ClockSpeed = 100000;
    I2C_Init(I2C1, &i2c);
    I2C_Cmd(I2C1, ENABLE);
}

static void codec_init(void)
{
    delay_ms(50);
    wm_set(0, 0);               /* Reset; ACK checks bus, not device identity. */
    uart_debug_sendstring("WM8978: I2C ACK tai 0x1A\r\n");
    wm_set(52, 0x140);          /* Mute both headphone outputs, paired update. */
    wm_set(53, 0x140);
    wm_set(10, 0x048);          /* DAC soft mute + 128x oversampling. */
    wm_set(3, 0x00F);           /* DAC L/R + output mixers, speaker disabled. */
    wm_set(1, 0x007);           /* BUFIOEN + VMID 5k for startup. */
    delay_ms(250);              /* Let module VMID capacitor settle. */
    wm_set(1, 0x01D);           /* MICBIAS, BIAS, BUFIOEN, VMID 75k. */
    wm_set(2, 0x1BF);           /* Headphones, mic PGAs, boost stages, ADCs. */
    wm_set(4, 0x010);           /* Philips I2S, 16-bit. */
    wm_set(5, 0x000);           /* No internal loopback or companding. */
    wm_set(6, 0x000);           /* Slave, SYSCLK=MCLK=256*Fs, internal PLL off. */
    wm_set(7, 0x006);           /* Filter coefficients for 16 kHz. */
    wm_set(11, 0x1FF);          /* DAC digital gain 0 dB. */
    wm_set(12, 0x1FF);
    wm_set(14, 0x108);          /* ADC high-pass filter + 128x oversampling. */
    wm_set(15, 0x1FF);          /* ADC digital gain 0 dB. */
    wm_set(16, 0x1FF);
    wm_set(32, 0x000);          /* ALC off for input level test. */
    wm_set(35, 0x000);          /* Noise gate off. */
    wm_set(44, 0x133);          /* Differential mic inputs; bias=0.65*AVDD. */
    wm_set(45, 0x100 | WM_MIC_PGA);
    wm_set(46, 0x100 | WM_MIC_PGA);
    wm_set(47, 0x100);          /* +20 dB PGA boost; AUX/L2 disconnected. */
    wm_set(48, 0x100);
    wm_set(49, 0x002);          /* Thermal protection, output boost off. */
    wm_set(50, 0x001);          /* DAC only -> left mixer, analogue bypass off. */
    wm_set(51, 0x001);          /* DAC only -> right mixer. */
}

static void audio_i2s_init(void)
{
    GPIO_InitTypeDef gpio;
    I2S_InitTypeDef i2s;
    uint32_t start;
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOB, ENABLE);
    GPIO_StructInit(&gpio);
    gpio.GPIO_Mode = GPIO_Mode_AF;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Pin = GPIO_Pin_4;
    GPIO_Init(GPIOA, &gpio);
    gpio.GPIO_Pin = GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_10;
    GPIO_Init(GPIOB, &gpio);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource4, GPIO_AF_SPI3);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource3, GPIO_AF_SPI3);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource4, GPIO_AF7_SPI3); /* RX is AF7. */
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource5, GPIO_AF_SPI3);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource10, GPIO_AF_SPI3);

    /* F411 SPL takes (N, R, M). Use M=25 as in the main PLL so I2S_Init
     * computes its divider correctly: HSE/25*213/2 = 106.5 MHz.
     * I2SDIV=13, ODD=0 -> Fs=16000.6 Hz, MCLK=4.09615 MHz, BCLK=512.019 kHz.
     */
    RCC_PLLI2SCmd(DISABLE);
    start = TIM2->CNT;
    while (RCC_GetFlagStatus(RCC_FLAG_PLLI2SRDY) == SET) {
        if ((uint32_t)(TIM2->CNT - start) > 100000U) fail("PLLI2S stop timeout");
    }
    RCC_PLLI2SConfig(213, 2, 25);
    RCC_I2SCLKConfig(RCC_I2S2CLKSource_PLLI2S);
    RCC_PLLI2SCmd(ENABLE);
    start = TIM2->CNT;
    while (RCC_GetFlagStatus(RCC_FLAG_PLLI2SRDY) == RESET) {
        if ((uint32_t)(TIM2->CNT - start) > 100000U) fail("PLLI2S lock timeout");
    }
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI3, ENABLE);
    SPI_I2S_DeInit(SPI3);
    I2S_StructInit(&i2s);
    i2s.I2S_Mode = I2S_Mode_MasterTx;
    i2s.I2S_Standard = I2S_Standard_Phillips;
    i2s.I2S_DataFormat = I2S_DataFormat_16b;
    i2s.I2S_MCLKOutput = I2S_MCLKOutput_Enable;
    i2s.I2S_AudioFreq = AUDIO_RATE;
    i2s.I2S_CPOL = I2S_CPOL_Low;
    I2S_Init(SPI3, &i2s);
    I2S_FullDuplexConfig(I2S3ext, &i2s);
}

static int16_t clamp_pcm(int32_t value)
{
    if (value > INT16_MAX) return INT16_MAX;
    if (value < INT16_MIN) return INT16_MIN;
    return (int16_t)value;
}

static int16_t apply_echo(int16_t dry)
{
    int32_t delayed = echo_pcm[echo_index];
    int32_t mixed = (int32_t)dry + delayed * (int32_t)ECHO_WET_PERCENT / 100;
    /* Separate feedback and output gains: repeated echoes decay by 15% each lap. */
    echo_pcm[echo_index] = clamp_pcm((int32_t)dry +
                                   delayed * (int32_t)ECHO_FEEDBACK_PERCENT / 100);
    if (++echo_index == ECHO_SAMPLES) echo_index = 0;
    if (mixed > INT16_MAX || mixed < INT16_MIN) ++echo_clipped;
    return clamp_pcm(mixed);
}

static void audio_process_half(uint32_t offset)
{
#if WM_TEST_TONE
    static const int16_t tone[16] = {
        0, 383, 707, 924, 1000, 924, 707, 383,
        0, -383, -707, -924, -1000, -924, -707, -383
    };
    static uint32_t tone_index;
#endif
    uint64_t left_sum = 0, right_sum = 0;
    uint32_t left_peak = 0, right_peak = 0, clip_count = 0;
    for (uint32_t i = offset; i < offset + HALF_SAMPLES; i += 2U) {
        int32_t left = rx_pcm[i];
        int32_t right = rx_pcm[i + 1U];
        uint32_t al = (uint32_t)(left < 0 ? -left : left);
        uint32_t ar = (uint32_t)(right < 0 ? -right : right);
        left_sum += al;
        right_sum += ar;
        if (al > left_peak) left_peak = al;
        if (ar > right_peak) right_peak = ar;
        if (left == INT16_MIN || left == INT16_MAX) ++clip_count;
        if (right == INT16_MIN || right == INT16_MAX) ++clip_count;
        int32_t sample = (left + right) / 2; /* Mono to both ears, no gain boost. */
#if WM_TEST_TONE
        sample = tone[tone_index++ & 15U];
#endif
        if (warmup_frames < AUDIO_RATE * 300U / 1000U) {
            ++warmup_frames;
            sample = 0;
        } else {
            sample = apply_echo((int16_t)sample);
            if (gain_q15 < 32768) gain_q15 += 32; /* Fade in ~64 ms. */
            sample = (sample * gain_q15) / 32768;
        }
        tx_pcm[i] = clamp_pcm(sample);
        tx_pcm[i + 1U] = tx_pcm[i];
        if (streaming) {
            uint32_t next = (stream_head + 1U) & 4095U;
            if (next != stream_tail) {
                stream_pcm[stream_head] = tx_pcm[i];
                __DMB();
                stream_head = next;
            } else ++stream_dropped;
        }
        /* Capture the processed sound, including echo, as heard in headphones. */
        if (record_active && gain_q15 == 32768) {
            uint32_t index = record_count;
            record_pcm[index] = tx_pcm[i];
            __DMB();
            record_count = index + 1U;
            if (record_count == RECORD_SAMPLES) {
                __DMB();
                record_active = false;
            }
        }
    }
    sum_left += left_sum;
    sum_right += right_sum;
    if (left_peak > peak_left) peak_left = left_peak;
    if (right_peak > peak_right) peak_right = right_peak;
    clipped += clip_count;
    stat_frames += HALF_SAMPLES / 2U;
    __DMB();
}

/* Overrides startup's weak IRQ handler; no UART, I2C or delay in audio ISR. */
void DMA1_Stream0_IRQHandler(void)
{
    if (DMA_GetFlagStatus(DMA1_Stream0, DMA_FLAG_TEIF0) != RESET ||
        DMA_GetFlagStatus(DMA1_Stream0, DMA_FLAG_DMEIF0) != RESET ||
        DMA_GetFlagStatus(DMA1_Stream0, DMA_FLAG_FEIF0) != RESET) {
        dma_fault |= 1U;
        DMA_ClearFlag(DMA1_Stream0, DMA_FLAG_TEIF0 | DMA_FLAG_DMEIF0 | DMA_FLAG_FEIF0);
    }
    bool half = DMA_GetITStatus(DMA1_Stream0, DMA_IT_HTIF0) != RESET;
    bool full = DMA_GetITStatus(DMA1_Stream0, DMA_IT_TCIF0) != RESET;
    if (half && full) dma_fault |= 2U; /* Missed a whole half-buffer deadline. */
    if (half) {
        DMA_ClearITPendingBit(DMA1_Stream0, DMA_IT_HTIF0);
        if (dma_fault == 0U) audio_process_half(0);
    }
    if (full) {
        DMA_ClearITPendingBit(DMA1_Stream0, DMA_IT_TCIF0);
        if (dma_fault == 0U) audio_process_half(HALF_SAMPLES);
    }
    if (dma_fault != 0U) {
        SPI_I2S_DMACmd(SPI3, SPI_I2S_DMAReq_Tx, DISABLE);
        SPI_I2S_DMACmd(I2S3ext, SPI_I2S_DMAReq_Rx, DISABLE);
    }
}

static void audio_dma_start(void)
{
    DMA_InitTypeDef dma;
    NVIC_InitTypeDef irq;
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1, ENABLE);
    DMA_DeInit(DMA1_Stream0);
    DMA_DeInit(DMA1_Stream5);
    DMA_StructInit(&dma);
    dma.DMA_Channel = DMA_Channel_3; /* RM0383: I2S3_EXT_RX -> DMA1 S0 C3. */
    dma.DMA_PeripheralBaseAddr = (uint32_t)&I2S3ext->DR;
    dma.DMA_Memory0BaseAddr = (uint32_t)rx_pcm;
    dma.DMA_DIR = DMA_DIR_PeripheralToMemory;
    dma.DMA_BufferSize = AUDIO_SAMPLES;
    dma.DMA_MemoryInc = DMA_MemoryInc_Enable;
    dma.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    dma.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    dma.DMA_Mode = DMA_Mode_Circular;
    dma.DMA_Priority = DMA_Priority_High;
    dma.DMA_FIFOMode = DMA_FIFOMode_Disable;
    DMA_Init(DMA1_Stream0, &dma);
    dma.DMA_Channel = DMA_Channel_0; /* SPI3_TX -> DMA1 S5 C0. */
    dma.DMA_PeripheralBaseAddr = (uint32_t)&SPI3->DR;
    dma.DMA_Memory0BaseAddr = (uint32_t)tx_pcm;
    dma.DMA_DIR = DMA_DIR_MemoryToPeripheral;
    DMA_Init(DMA1_Stream5, &dma);
    DMA_ITConfig(DMA1_Stream0, DMA_IT_HT | DMA_IT_TC | DMA_IT_TE | DMA_IT_DME, ENABLE);
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
    irq.NVIC_IRQChannel = DMA1_Stream0_IRQn;
    irq.NVIC_IRQChannelPreemptionPriority = 5;
    irq.NVIC_IRQChannelSubPriority = 0;
    irq.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&irq);
    DMA_Cmd(DMA1_Stream0, ENABLE);
    DMA_Cmd(DMA1_Stream5, ENABLE);
    SPI_I2S_DMACmd(I2S3ext, SPI_I2S_DMAReq_Rx, ENABLE);
    SPI_I2S_DMACmd(SPI3, SPI_I2S_DMAReq_Tx, ENABLE);
    I2S_Cmd(I2S3ext, ENABLE);   /* Arm RX before master starts shared clocks. */
    I2S_Cmd(SPI3, ENABLE);
    audio_started = true;
}

int main(void)
{
    /* SystemInit already sets HSE 25 MHz -> SYSCLK 100 MHz, APB1 50 MHz. */
    SystemCoreClockUpdate();
    led_board_init();
    delay_init();
    uart_debug_init();
    uart_debug_sendstring("\r\nWM8978 TEST: I2S3 16kHz stereo 16-bit + I2C1\r\n");
    if (SystemCoreClock != 100000000U || RCC_GetSYSCLKSource() != 0x08) {
        fail("Clock loi: can HSE 25MHz, SYSCLK 100MHz. Kiem tra thach anh.");
    }
    codec_i2c_init();
    codec_init();
    audio_i2s_init();
    audio_dma_start();         /* TX starts silent, then 300 ms warmup + fade. */
    wm_set(52, 0x100 | WM_HEADPHONE_VOL);
    wm_set(53, 0x100 | WM_HEADPHONE_VOL);
    wm_set(10, 0x008);         /* Remove soft mute once clocks are running. */
    uart_debug_sendstring(WM_TEST_TONE ? "Mode: TONE ~1kHz\r\n" : "Mode: MIC -> HEADPHONE\r\n");
    uart_debug_sendstring("ECHO: delay=220ms, wet=100%, feedback=85%; WAV gom ca tieng vang\r\n");
    uart_debug_sendstring("SCL B6 | SDA B7 | MCK B10 | SCK B3 | WS A4 | DAC B5 | ADC B4\r\n");
    uart_debug_sendstring("Gui R qua UART PA10 de ghi 3 giay; dung scripts/record_wm8978.py\r\n");

    uint32_t last_report = TIM2->CNT;
    bool record_pending = false;
    while (1) {
        if (DMA_GetFlagStatus(DMA1_Stream5, DMA_FLAG_TEIF5) != RESET ||
            DMA_GetFlagStatus(DMA1_Stream5, DMA_FLAG_DMEIF5) != RESET ||
            DMA_GetFlagStatus(DMA1_Stream5, DMA_FLAG_FEIF5) != RESET ||
            SPI_I2S_GetFlagStatus(I2S3ext, SPI_I2S_FLAG_OVR) != RESET || dma_fault != 0U) {
            wm_write(10, 0x048);
            wm_write(52, 0x140);
            wm_write(53, 0x140);
            fail("Audio DMA/overrun error. Kiem tra clock va khoi dong lai.");
        }
        if (USART_GetFlagStatus(USART1, USART_FLAG_RXNE) != RESET) {
            uint8_t command = (uint8_t)USART_ReceiveData(USART1);
            if (command == 'S' && !record_pending) {
                uart_debug_sendstring("WM_STREAM_START 16000 1 2 460800\r\n");
                while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET) {}
                USART_Cmd(USART1, DISABLE);
                USART_InitTypeDef cfg;
                USART_StructInit(&cfg);
                cfg.USART_BaudRate = 460800;
                USART_Init(USART1, &cfg);
                USART_Cmd(USART1, ENABLE);
                delay_ms(150);
                streaming = true;
            }
            if ((command == 'R' || command == 'r') && !record_pending) {
                uint32_t primask = __get_PRIMASK();
                __disable_irq();
                record_count = 0;
                record_active = true;
                __set_PRIMASK(primask);
                record_pending = true;
                uart_debug_sendstring("WM_REC_ARMED 3\r\n");
            }
        }
        if (streaming) {
            if (stream_tail != stream_head) {
                __DMB();
                uint16_t sample = (uint16_t)stream_pcm[stream_tail];
                uart_debug_sendchar((char)(sample & 255U));
                uart_debug_sendchar((char)(sample >> 8));
                __DMB();
                stream_tail = (stream_tail + 1U) & 4095U;
            }
            continue; /* Binary PCM only while streaming, no text logs. */
        }
        if (record_pending && !record_active) {
            __DMB();
            record_send();
            record_pending = false;
        }
        if ((uint32_t)(TIM2->CNT - last_report) >= 1000000U) {
            uint64_t sl, sr;
            uint32_t frames, pl, pr, clips, fxclips;
            /* Snapshot only: audio ISR keeps running during UART output. */
            uint32_t primask = __get_PRIMASK();
            __disable_irq();
            sl = sum_left; sr = sum_right; frames = stat_frames;
            pl = peak_left; pr = peak_right; clips = clipped;
            fxclips = echo_clipped;
            sum_left = sum_right = 0;
            peak_left = peak_right = stat_frames = clipped = 0;
            echo_clipped = 0;
            __set_PRIMASK(primask);
            if (frames == 0U) fail("Khong co frame DMA: kiem tra I2S3/PLLI2S.");
            char message[128];
            snprintf(message, sizeof(message),
                     "L avg=%lu peak=%lu | R avg=%lu peak=%lu | clip=%lu fxclip=%lu | frames=%lu\r\n",
                     (unsigned long)(sl / frames), (unsigned long)pl,
                     (unsigned long)(sr / frames), (unsigned long)pr,
                     (unsigned long)clips, (unsigned long)fxclips, (unsigned long)frames);
            uart_debug_sendstring(message);
            if (led_is_on()) led_off(); else led_on();
            last_report = TIM2->CNT;
        }
    }
}
