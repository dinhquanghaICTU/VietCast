#ifndef __MAIN_H
#define __MAIN_H

#include "stm32f4xx.h"

/* Black Pill STM32F411CEU6 */
#define LED_PORT GPIOC
#define LED_PIN GPIO_Pin_13 /* active LOW */
#define LED_RCC_CLK RCC_AHB1Periph_GPIOC

#define KEY_PORT GPIOA
#define KEY_PIN GPIO_Pin_0 /* user button K0, active LOW */
#define KEY_RCC_CLK RCC_AHB1Periph_GPIOA

#define UART_DEBUG_PORT GPIOA
#define UART_DEBUG_TX_PIN GPIO_Pin_9
#define UART_DEBUG_RX_PIN GPIO_Pin_10
#define UART_RCC_CLK RCC_AHB1Periph_GPIOA

#endif /* __MAIN_H */
