#include "main.h"
#include "FreeRTOS.h"
#include "task.h"

extern TIM_HandleTypeDef htim11;

/* SVC_Handler, PendSV_Handler, SysTick_Handler are provided by FreeRTOS port (see FreeRTOSConfig.h) */

void NMI_Handler(void)        { while (1) {} }
void HardFault_Handler(void)  { while (1) {} }
void MemManage_Handler(void)  { while (1) {} }
void BusFault_Handler(void)   { while (1) {} }
void UsageFault_Handler(void) { while (1) {} }
void DebugMon_Handler(void)   {}

/* HAL timebase (TIM11) so SysTick is dedicated to FreeRTOS */
void TIM1_TRG_COM_TIM11_IRQHandler(void) { HAL_TIM_IRQHandler(&htim11); }
