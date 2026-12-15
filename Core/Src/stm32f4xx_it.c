#include "stm32f4xx_it.h"

/* SVC_Handler, PendSV_Handler, SysTick_Handler are provided by FreeRTOS port (see FreeRTOSConfig.h) */

void NMI_Handler(void)        { while (1) {} }
void HardFault_Handler(void)  { while (1) {} }
void MemManage_Handler(void)  { while (1) {} }
void BusFault_Handler(void)   { while (1) {} }
void UsageFault_Handler(void) { while (1) {} }
void DebugMon_Handler(void)   {}
