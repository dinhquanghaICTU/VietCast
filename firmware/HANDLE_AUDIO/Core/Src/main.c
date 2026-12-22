#include "main.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "delay.h"
#include "led.h"
#include "uart_debug.h"
#include "misc.h"
#include "stm32f4xx_flash.h"
#include "stm32f4xx_pwr.h"
#include "stm32f4xx_rcc.h"

/**
 * @brief Cau hinh Clock chuan cho VietCast AI (STM32F411CEU6 Black Pill, HSE 25 MHz):
 *   - Main PLL : M=25, N=192, P=2, Q=4
 *       + SYSCLK = 96 MHz  (HCLK = 96 MHz, APB1 = 48 MHz, APB2 = 96 MHz)
 *       + USB    = 48 MHz  (chuan tuyet doi cho USB Audio Class)
 *       + Flash  = 3 Wait States + Prefetch + I-Cache + D-Cache
 *   - PLLI2S   : M=25, N=258, R=3 -> PLLI2SCLK = 86.0 MHz
 *       + I2S 48 kHz (MCLK ON, 16-bit): 47,991 Hz (sai so 0.018% - chuan RM0383)
 *       + I2S 16 kHz (MCLK ON, 16-bit): 15,997 Hz (sai so 0.018%)
 * @return true neu khoi tao HSE + PLL + PLLI2S thanh cong, false neu loi thach anh.
 */
static bool SystemClock_Init(void)
{

    RCC_HSICmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_HSIRDY) == RESET)
    {
    }
    RCC_SYSCLKConfig(RCC_SYSCLKSource_HSI);
    while (RCC_GetSYSCLKSource() != 0x00)
    {
    }

    RCC_PLLCmd(DISABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == SET)
    {
    }
    RCC_PLLI2SCmd(DISABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLI2SRDY) == SET)
    {
    }

    RCC_HSEConfig(RCC_HSE_ON);
    if (RCC_WaitForHSEStartUp() != SUCCESS)
    {
        return false;
    }

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
    PWR_MainRegulatorModeConfig(PWR_Regulator_Voltage_Scale1);

    FLASH_PrefetchBufferCmd(ENABLE);
    FLASH_InstructionCacheCmd(ENABLE);
    FLASH_DataCacheCmd(ENABLE);
    FLASH_SetLatency(FLASH_Latency_3);

    RCC_HCLKConfig(RCC_SYSCLK_Div1);
    RCC_PCLK1Config(RCC_HCLK_Div2);
    RCC_PCLK2Config(RCC_HCLK_Div1);

    RCC_PLLConfig(RCC_PLLSource_HSE, 25, 192, 2, 4);
    RCC_PLLCmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET)
    {
    }

    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
    while (RCC_GetSYSCLKSource() != 0x08)
    {
    }

    RCC_PLLI2SConfig(258, 3, 25);
    RCC_I2SCLKConfig(RCC_I2S2CLKSource_PLLI2S);
    RCC_PLLI2SCmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLI2SRDY) == RESET)
    {
    }

    SystemCoreClockUpdate();
    return true;
}

int main(void)
{

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    if (!SystemClock_Init())
    {

        led_board_init();
        while (1)
        {
            led_on();
            for (volatile uint32_t i = 0; i < 500000; ++i)
            {
            }
            led_off();
            for (volatile uint32_t i = 0; i < 500000; ++i)
            {
            }
        }
    }

    led_board_init();
    delay_init();
    uart_debug_init();

    while (1)
    {
        // led_on();
        // delay_ms(500);
        // led_off();
        // delay_ms(500);
    }
}
