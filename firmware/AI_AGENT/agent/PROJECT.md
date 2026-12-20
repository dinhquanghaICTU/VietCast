# Project Description — VietCast AI Agent (ESP32-S3)

**MCU:** ESP32-S3 (DevKitC-1 N16R8, 240 MHz Dual-Core, 16 MB Flash, 8 MB Octal PSRAM)  
**Framework:** ESP-IDF v5.3.5 (`~/esp/esp-idf`)

## Role
Voice AI assistant + OLED 0.96" UI + RGB status LED + BLE Wi-Fi provisioning + NVS preset storage, communicating with `firmware/HANDLE_AUDIO` (STM32F411CEU6) over UART using binary frame `[0xAA][CMD][PARAM][VAL_2B][CRC8][0x55]` + ACK/NACK.

## Full Spec
See `../HANDLE_AUDIO/document/notes/t_i_li_u_ng_c_nh_d_n_cho_ai_coding_agent.md`.

## Module Layout (`EXTRA_COMPONENT_DIRS = "middle" "hardware"`)
- `main/main.c` — App entry point (`app_main`)
- `hardware/INMP441/` — I2S0 Master 16 kHz Mono Left MEMS mic driver (`inmp441_init`, `inmp441_read`, `inmp441_calc_level`)
- `hardware/led_status/` — Onboard WS2812B RGB status LED via `espressif/led_strip` (`led_status_init`, `led_status_set`, `led_set_status_state`, `led_get_status_state`)
- `hardware/button/` — Physical button input (planned)
- `middle/ble/` — NimBLE GATT Server (`VietCast_AI`, Service `0xFF00`, WRITE chars `0xFF01` username & `0xFF02` password)
- `middle/uart_control_stm/` — UART1 bridge to STM32F411 (`uart_control_init`, `uart_control_send_comamd`)
- `middle/wifi/` — Wi-Fi STA manager (planned)
- `scripts/run.sh` — Build/flash/monitor/erase/menuconfig/log CLI & menu
- `scripts/record_mic.py` — 5s PSRAM mic recorder over USB Serial -> `test_mic.wav` (+ `.mp3` if `ffmpeg` installed)
- `document/esp_idf_components` — Symlink (gitignored) to `~/esp/esp-idf/components` for quick reference

## Pinout (ESP32-S3 N16R8 — avoid GPIO26–37 used by Flash/Octal PSRAM)
| Peripheral | Signal | GPIO | Notes |
|---|---|---|---|
| INMP441 (I2S0) | SCK / WS / SD | GPIO4 / GPIO5 / GPIO6 | `VDD=3.3V`, `L/R=GND` (Left channel) |
| Status LED (WS2812B) | DATA | GPIO48 | RMT via `espressif/led_strip` (GPIO38 on v1.1 boards) |
| UART1 (to STM32) | TX / RX | GPIO17 / GPIO18 | 115200 8N1, cross-wired to STM32 RX/TX + common GND |
| USB Serial/JTAG | D- / D+ | GPIO19 / GPIO20 | `/dev/ttyACM0` flash & monitor (secondary console) |

## Conventions
- Always use `./scripts/run.sh` for build, flash, monitor, erase, and logged builds.
- Keep `sdkconfig.defaults` as source of truth (`CONFIG_BT_ENABLED=y`, `CONFIG_BT_NIMBLE_ENABLED=y`, 16MB Flash, 8MB Octal PSRAM).
- Append every meaningful change to `agent/CHANGELOG.md`.
