/* HAL timebase on TIM11 (1 kHz). SysTick is reserved for FreeRTOS. */
#include "main.h"

TIM_HandleTypeDef htim11;

HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority)
{
    RCC_ClkInitTypeDef clk; uint32_t flash, pclk2, presc;
    HAL_NVIC_SetPriority(TIM1_TRG_COM_TIM11_IRQn, TickPriority, 0);
    HAL_NVIC_EnableIRQ(TIM1_TRG_COM_TIM11_IRQn);
    HAL_RCC_GetClockConfig(&clk, &flash);
    pclk2 = HAL_RCC_GetPCLK2Freq();
    if (clk.APB2CLKDivider != RCC_HCLK_DIV1) pclk2 *= 2;   /* timer clock = 2x PCLK when prescaler != 1 */
    presc = (pclk2 / 1000000U) - 1U;
    __HAL_RCC_TIM11_CLK_ENABLE();
    htim11.Instance = TIM11;
    htim11.Init.Period = 1000U - 1U;
    htim11.Init.Prescaler = presc;
    htim11.Init.ClockDivision = 0;
    htim11.Init.CounterMode = TIM_COUNTERMODE_UP;
    if (HAL_TIM_Base_Init(&htim11) == HAL_OK) return HAL_TIM_Base_Start_IT(&htim11);
    return HAL_ERROR;
}
void HAL_SuspendTick(void) { __HAL_TIM_DISABLE_IT(&htim11, TIM_IT_UPDATE); }
void HAL_ResumeTick(void)  { __HAL_TIM_ENABLE_IT(&htim11, TIM_IT_UPDATE); }
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) { if (htim->Instance == TIM11) HAL_IncTick(); }
