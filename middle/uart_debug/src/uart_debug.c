#include "uart_debug.h"
#include "main.h"
#include "stm32f4xx.h"

GPIO_InitTypeDef gpio;
USART_InitTypeDef uart_1;

void uart_debug_init()
{
    RCC_AHB1PeriphClockCmd(UART_RCC_CLK, ENABLE);

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);

    gpio.GPIO_Pin = UART_DEBUG_TX_PIN | UART_DEBUG_RX_PIN;
    gpio.GPIO_OType = GPIO_OType_PP;
    gpio.GPIO_Mode = GPIO_Mode_AF;
    gpio.GPIO_PuPd = GPIO_PuPd_UP;
    gpio.GPIO_Speed = GPIO_Fast_Speed;
    GPIO_PinAFConfig(UART_DEBUG_PORT, GPIO_PinSource9, GPIO_AF_USART1);
    GPIO_PinAFConfig(UART_DEBUG_PORT, GPIO_PinSource10, GPIO_AF_USART1);
    GPIO_Init(UART_DEBUG_PORT, &gpio);

    uart_1.USART_BaudRate = 115200;
    uart_1.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    uart_1.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    uart_1.USART_WordLength = USART_WordLength_8b;
    uart_1.USART_StopBits = USART_StopBits_1;
    uart_1.USART_Parity = USART_Parity_No;
    USART_Init(USART1, &uart_1);
    USART_Cmd(USART1, ENABLE);
}
void uart_debug_sendchar(char c)
{
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET)
    {
    }
    USART_SendData(USART1, c);
}
void uart_debug_sendstring(const char *str)
{
    if (!str)
        return;
    while (*str)
    {
        uart_debug_sendchar(*str++);
    }
}