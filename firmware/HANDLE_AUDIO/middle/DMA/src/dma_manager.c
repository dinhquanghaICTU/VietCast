#include "dma_manager.h"

#include <stddef.h>
#include "misc.h"
#include "stm32f4xx_adc.h"
#include "stm32f4xx_dma.h"
#include "stm32f4xx_rcc.h"
#include "stm32f4xx_spi.h"

/* ==================== TRANG THAI NOI BO AUDIO DMA ==================== */
static int16_t *s_rx_buf = NULL;
static int16_t *s_tx_buf = NULL;
static uint32_t s_half_samples = 0U;
static dma_audio_half_cb_t s_audio_cb = NULL;
static volatile uint32_t s_audio_fault = DMA_AUDIO_FAULT_NONE;



bool dma_audio_init(int16_t *rx_buf, int16_t *tx_buf,
                    uint32_t total_samples, dma_audio_half_cb_t cb)
{
    if (!rx_buf || !tx_buf || total_samples < 4U || (total_samples & 1U) != 0U) {
        return false;
    }

    s_rx_buf = rx_buf;
    s_tx_buf = tx_buf;
    s_half_samples = total_samples / 2U;
    s_audio_cb = cb;
    s_audio_fault = DMA_AUDIO_FAULT_NONE;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1, ENABLE);

    /* --- DMA1 Stream0 Channel 3: I2S3_EXT_RX (WM8978 ADC -> RAM) --- */
    DMA_DeInit(DMA1_Stream0);
    while (DMA_GetCmdStatus(DMA1_Stream0) != DISABLE) {}

    DMA_InitTypeDef dma;
    DMA_StructInit(&dma);
    dma.DMA_Channel            = DMA_Channel_3;
    dma.DMA_PeripheralBaseAddr = (uint32_t)&I2S3ext->DR;
    dma.DMA_Memory0BaseAddr    = (uint32_t)rx_buf;
    dma.DMA_DIR                = DMA_DIR_PeripheralToMemory;
    dma.DMA_BufferSize         = total_samples;
    dma.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
    dma.DMA_MemoryInc          = DMA_MemoryInc_Enable;
    dma.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    dma.DMA_MemoryDataSize     = DMA_MemoryDataSize_HalfWord;
    dma.DMA_Mode               = DMA_Mode_Circular;
    dma.DMA_Priority           = DMA_Priority_VeryHigh;
    dma.DMA_FIFOMode           = DMA_FIFOMode_Disable;
    DMA_Init(DMA1_Stream0, &dma);

    /* --- DMA1 Stream7 Channel 0: SPI3_TX (RAM -> WM8978 DAC) --- */
    DMA_DeInit(DMA1_Stream7);
    while (DMA_GetCmdStatus(DMA1_Stream7) != DISABLE) {}

    dma.DMA_Channel            = DMA_Channel_0;
    dma.DMA_PeripheralBaseAddr = (uint32_t)&SPI3->DR;
    dma.DMA_Memory0BaseAddr    = (uint32_t)tx_buf;
    dma.DMA_DIR                = DMA_DIR_MemoryToPeripheral;
    DMA_Init(DMA1_Stream7, &dma);

    /* Bat ngat Half-Transfer, Transfer-Complete va bao loi tren RX Stream0 */
    DMA_ClearFlag(DMA1_Stream0, DMA_FLAG_HTIF0 | DMA_FLAG_TCIF0 |
                                DMA_FLAG_TEIF0 | DMA_FLAG_DMEIF0 | DMA_FLAG_FEIF0);
    DMA_ClearFlag(DMA1_Stream7, DMA_FLAG_HTIF7 | DMA_FLAG_TCIF7 |
                                DMA_FLAG_TEIF7 | DMA_FLAG_DMEIF7 | DMA_FLAG_FEIF7);
    DMA_ITConfig(DMA1_Stream0, DMA_IT_HT | DMA_IT_TC | DMA_IT_TE | DMA_IT_DME, ENABLE);

    /* Priority = 4 (cao hon FreeRTOS MAX_SYSCALL = 5 -> am thanh khong bao gio bi tre) */
    NVIC_InitTypeDef irq;
    irq.NVIC_IRQChannel                   = DMA1_Stream0_IRQn;
    irq.NVIC_IRQChannelPreemptionPriority = 4;
    irq.NVIC_IRQChannelSubPriority        = 0;
    irq.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&irq);

    return true;
}

void dma_audio_start(void)
{
    s_audio_fault = DMA_AUDIO_FAULT_NONE;
    DMA_Cmd(DMA1_Stream0, ENABLE);
    DMA_Cmd(DMA1_Stream7, ENABLE);
    SPI_I2S_DMACmd(I2S3ext, SPI_I2S_DMAReq_Rx, ENABLE);
    SPI_I2S_DMACmd(SPI3, SPI_I2S_DMAReq_Tx, ENABLE);
}

void dma_audio_stop(void)
{
    SPI_I2S_DMACmd(SPI3, SPI_I2S_DMAReq_Tx, DISABLE);
    SPI_I2S_DMACmd(I2S3ext, SPI_I2S_DMAReq_Rx, DISABLE);
    NVIC_DisableIRQ(DMA1_Stream0_IRQn);
    DMA_Cmd(DMA1_Stream0, DISABLE);
    DMA_Cmd(DMA1_Stream7, DISABLE);
}

uint32_t dma_audio_get_fault(void)
{
    if (DMA_GetFlagStatus(DMA1_Stream7, DMA_FLAG_TEIF7) != RESET ||
        DMA_GetFlagStatus(DMA1_Stream7, DMA_FLAG_DMEIF7) != RESET ||
        DMA_GetFlagStatus(DMA1_Stream7, DMA_FLAG_FEIF7) != RESET) {
        s_audio_fault |= DMA_AUDIO_FAULT_TX_ERR;
        DMA_ClearFlag(DMA1_Stream7, DMA_FLAG_TEIF7 | DMA_FLAG_DMEIF7 | DMA_FLAG_FEIF7);
    }
    return s_audio_fault;
}

void dma_audio_clear_fault(void)
{
    s_audio_fault = DMA_AUDIO_FAULT_NONE;
}

/* Trinh phuc vu ngat DMA1 Stream0 (Double-Buffer Half/Full) */
void DMA1_Stream0_IRQHandler(void)
{
    if (DMA_GetFlagStatus(DMA1_Stream0, DMA_FLAG_TEIF0) != RESET ||
        DMA_GetFlagStatus(DMA1_Stream0, DMA_FLAG_DMEIF0) != RESET ||
        DMA_GetFlagStatus(DMA1_Stream0, DMA_FLAG_FEIF0) != RESET) {
        s_audio_fault |= DMA_AUDIO_FAULT_RX_ERR;
        DMA_ClearFlag(DMA1_Stream0, DMA_FLAG_TEIF0 | DMA_FLAG_DMEIF0 | DMA_FLAG_FEIF0);
    }

    bool half = (DMA_GetITStatus(DMA1_Stream0, DMA_IT_HTIF0) != RESET);
    bool full = (DMA_GetITStatus(DMA1_Stream0, DMA_IT_TCIF0) != RESET);

    if (half && full) {
        s_audio_fault |= DMA_AUDIO_FAULT_DEADLINE;
    }

    if (half) {
        DMA_ClearITPendingBit(DMA1_Stream0, DMA_IT_HTIF0);
        if (s_audio_fault == DMA_AUDIO_FAULT_NONE && s_audio_cb) {
            s_audio_cb(&s_rx_buf[0], &s_tx_buf[0], s_half_samples);
        }
    }

    if (full) {
        DMA_ClearITPendingBit(DMA1_Stream0, DMA_IT_TCIF0);
        if (s_audio_fault == DMA_AUDIO_FAULT_NONE && s_audio_cb) {
            s_audio_cb(&s_rx_buf[s_half_samples], &s_tx_buf[s_half_samples], s_half_samples);
        }
    }

    if (s_audio_fault != DMA_AUDIO_FAULT_NONE) {
        SPI_I2S_DMACmd(SPI3, SPI_I2S_DMAReq_Tx, DISABLE);
        SPI_I2S_DMACmd(I2S3ext, SPI_I2S_DMAReq_Rx, DISABLE);
    }
}



bool dma_adc_init(uint16_t *adc_buf, uint32_t channel_count)
{
    if (!adc_buf || channel_count == 0U) {
        return false;
    }

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);

    DMA_DeInit(DMA2_Stream0);
    while (DMA_GetCmdStatus(DMA2_Stream0) != DISABLE) {}

    DMA_InitTypeDef dma;
    DMA_StructInit(&dma);
    dma.DMA_Channel            = DMA_Channel_0;             /* RM0383: ADC1 -> DMA2 S0 C0 */
    dma.DMA_PeripheralBaseAddr = (uint32_t)&ADC1->DR;
    dma.DMA_Memory0BaseAddr    = (uint32_t)adc_buf;
    dma.DMA_DIR                = DMA_DIR_PeripheralToMemory;
    dma.DMA_BufferSize         = channel_count;
    dma.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
    dma.DMA_MemoryInc          = DMA_MemoryInc_Enable;
    dma.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    dma.DMA_MemoryDataSize     = DMA_MemoryDataSize_HalfWord;
    dma.DMA_Mode               = DMA_Mode_Circular;
    dma.DMA_Priority           = DMA_Priority_Medium;
    dma.DMA_FIFOMode           = DMA_FIFOMode_Disable;
    DMA_Init(DMA2_Stream0, &dma);

    return true;
}

void dma_adc_start(void)
{
    DMA_Cmd(DMA2_Stream0, ENABLE);
}

void dma_adc_stop(void)
{
    DMA_Cmd(DMA2_Stream0, DISABLE);
}
