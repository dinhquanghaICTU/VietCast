#ifndef MAIN_H
#define MAIN_H
#include "stm32f4xx_hal.h"

/* Black Pill STM32F411CEU6 */
#define LED_PORT   GPIOC
#define LED_PIN    GPIO_PIN_13   /* active LOW */
#define KEY_PORT   GPIOA
#define KEY_PIN    GPIO_PIN_0    /* user button K0, active LOW */

void Error_Handler(void);
void SystemClock_Config(void);
#endif
