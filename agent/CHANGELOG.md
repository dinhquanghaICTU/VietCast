# Changelog / Work Log

## 2026-12-15 – Initial setup
- Imported STM32F4 HAL, CMSIS (device + core), FreeRTOS kernel (latest main).
- Added Makefile, linker script, startup, demo app (LED + UART log tasks).
- Added scripts: compile, build, clean, flash, flash_build_log, erase.
- Build OK: text 19560 / data 128 / bss 51344 bytes. Not yet flashed on hardware.
