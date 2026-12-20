# Changelog / Work Log

## 2026-12-15 – Initial setup
- Imported STM32F4 HAL, CMSIS (device + core), FreeRTOS kernel (latest main).
- Added Makefile, linker script, startup, demo app (LED + UART log tasks).
- Added scripts/run.sh (menu + CLI) and fix_usb_permission.sh.
- Build OK: text 19560 / data 128 / bss 51344 bytes. Not yet flashed on hardware.

## 2026-12-15 – Move RTOS
- FreeRTOS moved to `third_party/RTOS` (removed `Middlewares/`); pruned unused ports/examples (kept GCC/ARM_CM4F, MemMang).
- Added RM0383 reference manual (markdown) to document/reference; indexed in agent/PROJECT.md.

## 2026-12-15 – Replace HAL with STM32F4xx StdPeriph v1.9.0
- Removed `Drivers/STM32F4xx_HAL_Driver`, `Drivers/CMSIS_Core`, `Drivers/CMSIS_Device_F4`, `stm32f4xx_hal_conf.h`, and `stm32f4xx_hal_timebase_tim.c`.
- Installed `Drivers/STM32F4xx_StdPeriph_Driver` (v1.9.0) and `Drivers/CMSIS` (Core + Device F4) with `Config/startup_stm32f411xe.s`.
- Configured `Core/Src/system_stm32f4xx.c` for Black Pill 25 MHz HSE → 100 MHz SYSCLK (3 WS) and ported `Core/Src/main.c` + `Makefile` to StdPeriph + FreeRTOS.
- Rebuild OK (0 warnings): Flash 15820 bytes (3.02%), SRAM 51344 bytes (39.17%).

## 2026-12-15 – Migrate Makefile to CMake (+ Ninja)
- Replaced `Makefile` with `CMakeLists.txt` (auto-discovers `Core/Src`, `hardware/`, `middle/`, `application/` + `*/inc`, exports `compile_commands.json`, outputs `build/firmware.{elf,hex,bin,map}`).
- Updated `scripts/run.sh` to build via CMake (+ Ninja when available).
- Fixed variable/function name clash (`s_led_is_on`) and active-LOW polarity in `hardware/led_board/src/led.c`.
- Verified clean rebuild: 35/35 targets, 0 warnings (Flash 2652 B, SRAM 1776 B).

## 2026-12-15 – Switch back to Makefile (with auto-discovery)
- Replaced `CMakeLists.txt` with `Makefile` (auto-discovers `.c` and `inc/` under `Core/Src`, `hardware/`, `middle/`, `application/`).
- Restored `scripts/run.sh` to build via `make` and regenerate `compile_commands.json`.
- Added missing `#include <stdint.h>` to `middle/delay/inc/delay.h`.

## 2026-12-17 – Relocate project to `firmware/HANDLE_AUDIO`
- Moved STM32F411 project one level down into `firmware/HANDLE_AUDIO/` alongside `firmware/AI_AGENT/` (ESP32-S3).
- Synced root `.vscode/` (`c_cpp_properties.json`, `tasks.json`, `launch.json`, `settings.json`) to support both `HANDLE_AUDIO` (STM32F411 + OpenOCD debug) and `AI_AGENT` (ESP32-S3) from workspace root.
- Verified clean rebuild (`./scripts/run.sh rebuild`): Flash 4004 bytes (0.76%), SRAM 1824 bytes (1.39%), 0 warnings.
