# Project Description (for AI agents)

**Name:** DATN_KS  **MCU:** STM32F411CEU6 (Black Pill)  **Stack:** C, STM32 HAL, FreeRTOS, GNU Arm toolchain, Makefile.

## Goal
Base firmware template: HAL + FreeRTOS running two demo tasks (LED blink PC13, UART log).

## Architecture
- `Core/Src/main.c`: clocks (100 MHz), GPIO, UART1, tasks, scheduler start.
- `Core/Src/stm32f4xx_hal_timebase_tim.c`: HAL tick on TIM11.
- `Core/Inc/FreeRTOSConfig.h`: kernel config; handlers mapped to SVC/PendSV/SysTick.
- `Makefile`: HAL modules listed in `HAL_MODS`; add a module there AND enable it in `stm32f4xx_hal_conf.h`.

## Conventions
- Do not edit `Drivers/` or `Middlewares/` (vendor code).
- Use `scripts/*.sh` for all build/flash actions; never call st-flash directly.
- Any ISR calling FreeRTOS `...FromISR` APIs needs priority numerically >= 5.

## Rules for agents
1. Read `agent/CHANGELOG.md` and latest log in `agent/logs/` before working.
2. After each task, append an entry to `agent/CHANGELOG.md` (date, change, result).
3. Save build/flash logs to `agent/logs/` (`scripts/flash_build_log.sh` does it).
