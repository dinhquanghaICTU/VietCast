# Project Description (for AI agents)

**Name:** DATN_KS  **MCU:** STM32F411CEU6 (Black Pill)  **Stack:** C, STM32F4xx Standard Peripheral Library (StdPeriph v1.9.0), FreeRTOS, GNU Arm toolchain, Makefile.

## Goal
Base firmware template: STM32F4xx StdPeriph + FreeRTOS running two demo tasks (LED blink PC13, USART1 log).

## Architecture
- `Core/Src/system_stm32f4xx.c`: HSE 25 MHz → 100 MHz SYSCLK (APB1 50 MHz, APB2 100 MHz, Flash 3 WS), FPU enable.
- `Core/Src/main.c`: `NVIC_PriorityGroup_4`, GPIO (PC13/PA0), USART1 (PA9/PA10, 115200), tasks, scheduler start.
- `Core/Inc/stm32f4xx_conf.h`: StdPeriph header includes and assert macro.
- `Core/Inc/FreeRTOSConfig.h`: kernel config; handlers mapped to SVC/PendSV/SysTick.
- `Makefile`: StdPeriph modules listed in `SPL_MODS` (`-DUSE_STDPERIPH_DRIVER -DSTM32F411xE -DHSE_VALUE=25000000`).

## Conventions
- Do not edit `Drivers/` or `third_party/` (vendor code).
- Use `scripts/run.sh` for all build/flash actions; never call st-flash directly.
- Any ISR calling FreeRTOS `...FromISR` APIs needs priority numerically >= 5.

## Rules for agents
1. Read `agent/CHANGELOG.md` and latest log in `agent/logs/` before working.
2. After each task, append an entry to `agent/CHANGELOG.md` (date, change, result).
3. Save build/flash logs to `agent/logs/` (`scripts/run.sh log` does it).

## Reference docs
`document/reference/` holds RM0383 (STM32F411xC/E Reference Manual) as Markdown, one file per chapter
(`RM0383_<n>_<name>.md`, index in `index.md`; the .zip is the original). Chapters are large (0.2–0.7 MB):
use `grep -n` to find the register/section, then read only that range. Prefer these docs over memory for
register, clock-tree, DMA-mapping, and peripheral-bus questions.
