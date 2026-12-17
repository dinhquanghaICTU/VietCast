# Changelog — VietCast AI Agent (ESP32-S3)

## 2026-12-17 – Initial ESP-IDF v5.3.5 setup
- Created ESP32-S3 base project (`CMakeLists.txt`, `sdkconfig.defaults` for N16R8 16MB Flash + 8MB Octal PSRAM, `main/main.c`).
- Added modular folders `components/{voice_ai,oled_ui,uart_proto}`, `agent/logs/`, `document/`.
- Added `scripts/run.sh` (interactive menu + CLI: build, rebuild, clean, flash, monitor, all, log, erase, menuconfig, size, fix-usb).
