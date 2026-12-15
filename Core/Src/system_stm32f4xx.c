/**
  * @file    system_stm32f4xx.c
  * @brief   CMSIS Cortex-M4 Device Peripheral Access Layer System Source File
  *          Configured for STM32F411CEU6 Black Pill:
  *            HSE = 25 MHz -> PLL (M=25, N=200, P=2, Q=5) -> SYSCLK = 100 MHz
  *            HCLK = 100 MHz, APB1 = 50 MHz, APB2 = 100 MHz, Flash = 3 WS
  */

#include "stm32f4xx.h"

#if !defined (HSE_VALUE)
  #define HSE_VALUE    ((uint32_t)25000000)
#endif

#if !defined (HSI_VALUE)
  #define HSI_VALUE    ((uint32_t)16000000)
#endif

#define VECT_TAB_OFFSET  0x00

/* PLL_VCO = (HSE_VALUE / PLL_M) * PLL_N = (25 MHz / 25) * 200 = 200 MHz */
/* SYSCLK  = PLL_VCO / PLL_P = 200 MHz / 2 = 100 MHz */
#define PLL_M      25
#define PLL_N      200
#define PLL_P      2
#define PLL_Q      5

uint32_t SystemCoreClock = 100000000;
__I uint8_t AHBPrescTable[16] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 6, 7, 8, 9};

static void SetSysClock(void);

void SystemInit(void)
{
    /* Enable FPU (CP10 and CP11 Full Access) */
#if (__FPU_PRESENT == 1) && (__FPU_USED == 1)
    SCB->CPACR |= ((3UL << 10 * 2) | (3UL << 11 * 2));
#endif

    /* Reset RCC clock configuration to default reset state */
    RCC->CR |= (uint32_t)0x00000001;   /* HSION */
    RCC->CFGR = 0x00000000;
    RCC->CR &= (uint32_t)0xFEF6FFFF;   /* Reset HSEON, CSSON, PLLON */
    RCC->PLLCFGR = 0x24003010;         /* Reset PLLCFGR */
    RCC->CR &= (uint32_t)0xFFFBFFFF;   /* Reset HSEBYP */
    RCC->CIR = 0x00000000;             /* Disable all interrupts */

    /* Configure System clock = 100 MHz from 25 MHz HSE */
    SetSysClock();

    /* Vector table in internal Flash */
    SCB->VTOR = FLASH_BASE | VECT_TAB_OFFSET;
}

void SystemCoreClockUpdate(void)
{
    uint32_t tmp = 0, pllvco = 0, pllp = 2, pllsource = 0, pllm = 2;

    tmp = RCC->CFGR & RCC_CFGR_SWS;

    switch (tmp) {
    case 0x00: /* HSI */
        SystemCoreClock = HSI_VALUE;
        break;
    case 0x04: /* HSE */
        SystemCoreClock = HSE_VALUE;
        break;
    case 0x08: /* PLL */
        pllsource = (RCC->PLLCFGR & RCC_PLLCFGR_PLLSRC) >> 22;
        pllm = RCC->PLLCFGR & RCC_PLLCFGR_PLLM;
        if (pllsource != 0) {
            pllvco = (HSE_VALUE / pllm) * ((RCC->PLLCFGR & RCC_PLLCFGR_PLLN) >> 6);
        } else {
            pllvco = (HSI_VALUE / pllm) * ((RCC->PLLCFGR & RCC_PLLCFGR_PLLN) >> 6);
        }
        pllp = (((RCC->PLLCFGR & RCC_PLLCFGR_PLLP) >> 16) + 1) * 2;
        SystemCoreClock = pllvco / pllp;
        break;
    default:
        SystemCoreClock = HSI_VALUE;
        break;
    }

    tmp = AHBPrescTable[((RCC->CFGR & RCC_CFGR_HPRE) >> 4)];
    SystemCoreClock >>= tmp;
}

static void SetSysClock(void)
{
    __IO uint32_t StartUpCounter = 0, HSEStatus = 0;

    /* Enable HSE (25 MHz external crystal) */
    RCC->CR |= ((uint32_t)RCC_CR_HSEON);

    do {
        HSEStatus = RCC->CR & RCC_CR_HSERDY;
        StartUpCounter++;
    } while ((HSEStatus == 0) && (StartUpCounter != HSE_STARTUP_TIMEOUT));

    if ((RCC->CR & RCC_CR_HSERDY) != RESET) {
        HSEStatus = 0x01;
    } else {
        HSEStatus = 0x00;
    }

    if (HSEStatus == 0x01) {
        /* Enable PWR clock and select Voltage Regulator Scale 1 (for 100 MHz) */
        RCC->APB1ENR |= RCC_APB1ENR_PWREN;
        PWR->CR |= PWR_CR_VOS;

        /* HCLK = SYSCLK / 1 (100 MHz) */
        RCC->CFGR |= RCC_CFGR_HPRE_DIV1;
        /* PCLK2 = HCLK / 1 (100 MHz) */
        RCC->CFGR |= RCC_CFGR_PPRE2_DIV1;
        /* PCLK1 = HCLK / 2 (50 MHz, max for APB1) */
        RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;

        /* Configure main PLL */
        RCC->PLLCFGR = PLL_M
                     | (PLL_N << 6)
                     | (((PLL_P >> 1) - 1) << 16)
                     | RCC_PLLCFGR_PLLSRC_HSE
                     | (PLL_Q << 24);

        /* Enable main PLL and wait until ready */
        RCC->CR |= RCC_CR_PLLON;
        while ((RCC->CR & RCC_CR_PLLRDY) == 0) {}

        /* Flash prefetch, I-Cache, D-Cache, 3 Wait States (90-100 MHz @ 3.3V) */
        FLASH->ACR = FLASH_ACR_PRFTEN
                   | FLASH_ACR_ICEN
                   | FLASH_ACR_DCEN
                   | FLASH_ACR_LATENCY_3WS;

        /* Switch SYSCLK to PLL */
        RCC->CFGR &= (uint32_t)~RCC_CFGR_SW;
        RCC->CFGR |= RCC_CFGR_SW_PLL;
        while ((RCC->CFGR & (uint32_t)RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {}
    }
}
