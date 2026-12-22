#include "main.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#include "audio_app.h"
#include "delay.h"
#include "led.h"
#include "misc.h"
#include "stm32f4xx_flash.h"
#include "stm32f4xx_pwr.h"
#include "stm32f4xx_rcc.h"
#include "uart_debug.h"

static bool SystemClock_Init(void)
{
    RCC_HSICmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_HSIRDY) == RESET) {}
    RCC_SYSCLKConfig(RCC_SYSCLKSource_HSI);
    while (RCC_GetSYSCLKSource() != 0x00) {}

    RCC_PLLCmd(DISABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == SET) {}
    RCC_PLLI2SCmd(DISABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLI2SRDY) == SET) {}

    RCC_HSEConfig(RCC_HSE_ON);
    if (RCC_WaitForHSEStartUp() != SUCCESS) {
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
    while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET) {}

    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
    while (RCC_GetSYSCLKSource() != 0x08) {}

   
    RCC_PLLI2SConfig(258, 3, 25);
    RCC_I2SCLKConfig(RCC_I2S2CLKSource_PLLI2S);
    RCC_PLLI2SCmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLI2SRDY) == RESET) {}

    SystemCoreClockUpdate();
    return true;
}

int main(void)
{
   
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    if (!SystemClock_Init()) {
        led_board_init();
        while (1) {
            led_on();
            for (volatile uint32_t i = 0; i < 400000; ++i) {}
            led_off();
            for (volatile uint32_t i = 0; i < 400000; ++i) {}
        }
    }

    led_board_init();
    delay_init();
    uart_debug_init();

    // char msg[96];
    // snprintf(msg, sizeof(msg),
    //          "\r\n[VIETCAST AUDIO] SYSCLK=%lu MHz | FreeRTOS + Bolero DSP\r\n",
    //          (unsigned long)(SystemCoreClock / 1000000U));
    // uart_debug_sendstring(msg);

    if (!audio_app_start_tasks()) {
        uart_debug_sendstring("[LOI] Khong du Heap tao FreeRTOS Tasks!\r\n");
        while (1) {}
    }

    
    vTaskStartScheduler();

    while (1) {}
}
