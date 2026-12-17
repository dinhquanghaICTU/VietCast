# Project Description — VietCast AI Agent (ESP32-S3)

**MCU:** ESP32-S3 (N16R8, 16MB Flash, 8MB Octal PSRAM)  **Framework:** ESP-IDF v5.3.5 (`~/esp/esp-idf`)

## Role
Voice AI assistant + OLED 0.96" UI + NVS preset storage, communicating with `firmware/HANDLE_AUDIO` (STM32F411CEU6) over UART using binary frame `[0xAA][CMD][PARAM][VAL_2B][CRC8][0x55]` + ACK/NACK.

## Full Spec
See `../HANDLE_AUDIO/document/notes/t_i_li_u_ng_c_nh_d_n_cho_ai_coding_agent.md`.

## Conventions
- Always use `./scripts/run.sh` for build, flash, monitor, erase, and logged builds.
- Keep modular components under `components/` (`voice_ai`, `oled_ui`, `uart_proto`).
- Log changes in `agent/CHANGELOG.md`.
