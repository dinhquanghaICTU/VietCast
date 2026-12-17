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

## Product Spec (VietCast AI)
- Full system spec: `document/notes/t_i_li_u_ng_c_nh_d_n_cho_ai_coding_agent.md`
- Role of STM32F411CEU6: Hard Real-Time Audio Core (USB Audio Class 2-way, I2S DMA double-buffer 48 kHz, DSP Mixer/EQ/Echo/Noise Gate/Limiter, ADC potentiometers + buttons, UART binary protocol `[0xAA][CMD][PARAM][VAL_2B][CRC8][0x55]` + ACK/NACK with ESP32-S3).
- Hard rules: Never call printf/blocking/delay inside I2S/USB audio ISRs; clamp 16-bit PCM to `[-32768, 32767]`; linear-ramp gain changes; 200–300 ms anti-pop mute on boot.
- Clock note: When enabling USB Audio, switch PLL to `M=25, N=192, P=2, Q=4` (SYSCLK 96 MHz, exact 48 MHz USB) and use PLLI2S for 48 kHz I2S.
