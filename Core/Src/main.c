#include "main.h"
#include <stdio.h>
#include <stm32f4xx_rcc.h>
#include "led.h"
#include "delay.h"
#include "uart_debug.h"

static void sysInit()
{
    RCC_DeInit();

    RCC_HSEConfig(RCC_HSE_ON);
    if (RCC_WaitForHSEStartUp() == SUCCESS)
    {
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
        PWR_MainRegulatorModeConfig(PWR_Regulator_Voltage_Scale1);

        RCC_HCLKConfig(RCC_SYSCLK_Div1);
        RCC_PCLK2Config(RCC_HCLK_Div1);
        RCC_PCLK1Config(RCC_HCLK_Div2);

        RCC_PLLConfig(RCC_PLLSource_HSE, 25, 200, 2, 5);
        RCC_PLLCmd(ENABLE);
        while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET)
        {
        }

        FLASH_SetLatency(FLASH_Latency_3);
        FLASH_PrefetchBufferCmd(ENABLE);
        FLASH_InstructionCacheCmd(ENABLE);
        FLASH_DataCacheCmd(ENABLE);

        RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
        while (RCC_GetSYSCLKSource() != 0x08)
        {
        }

        SystemCoreClockUpdate();
    }
}

int main(void)
{
    sysInit();
    led_board_init();
    delay_init();
    uart_debug_init();
    while (1)
    {
        uart_debug_sendstring("hello viet nam\r\n");
        delay_ms(1000);
    }
}
