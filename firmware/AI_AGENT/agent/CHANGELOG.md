# Changelog — VietCast AI Agent (ESP32-S3)

## 2026-12-17 – Initial ESP-IDF v5.3.5 setup
- Created ESP32-S3 base project (`CMakeLists.txt`, `sdkconfig.defaults` for N16R8 16MB Flash + 8MB Octal PSRAM, `main/main.c`).
- Added modular folders `components/{voice_ai,oled_ui,uart_proto}`, `agent/logs/`, `document/`.
- Added `scripts/run.sh` (interactive menu + CLI: build, rebuild, clean, flash, monitor, all, log, erase, menuconfig, size, fix-usb).
- Verified on real ESP32-S3 N16R8 hardware (`/dev/ttyACM0`): booted cleanly with 8 MB PSRAM detected (`free_psram=8385720 B`).

## 2026-12-17 – Modules: BLE (NimBLE), INMP441 I2S Mic, UART Control & Tools
- Added `EXTRA_COMPONENT_DIRS "middle" "hardware"` in `CMakeLists.txt` and gitignored symlink `document/esp_idf_components -> ~/esp/esp-idf/components`.
- Updated root `.vscode/c_cpp_properties.json` with separate `ESP32-S3 (AI_AGENT)` and `STM32F411CEU6 (HANDLE_AUDIO)` IntelliSense configs (`xtensa-esp32s3-elf-gcc` vs `arm-none-eabi-gcc`).
- Implemented `middle/ble/` (NimBLE enabled in `sdkconfig.defaults`): advertises `VietCast_AI`, Service `0xFF00`, 2 WRITE characteristics `0xFF01` (username) & `0xFF02` (password) with `ble_register_cred_cb()`.
- Implemented `hardware/INMP441/` (I2S0 Master, 16 kHz, 32-bit Mono Left, GPIO4/5/6, `>> 15` scaling to avoid clipping). Verified on real hardware (idle `avg ~126`, speech `avg ~4700-6500`).
- Added `scripts/record_mic.py` (auto-resets ESP32-S3, captures 5s Base64 PCM from PSRAM over `/dev/ttyACM0`, filters ANSI log lines, outputs `test_mic.wav` and plays via `paplay`).

## 2026-12-18 – Status RGB LED (`hardware/led_status`)
- Added `espressif/led_strip^2.5.0` dependency (`main/idf_component.yml`, downloaded to `managed_components/espressif__led_strip`) and added `managed_components/**` to `.vscode/c_cpp_properties.json`.
- Completed `hardware/led_status/` (`led_status_init`, `led_status_set`, `led_set_status_state`, `led_get_status_state`) on GPIO48 with `m_led_t` states (`ONLINE`, `MQTT_ERR`, `BLE_DIS`, `WIFI_CONNETING`, `default` off).
- Verified clean build (`vietcast_ai_agent.bin` 0x3e040 bytes, 76% app partition free, 0 errors).

## 2026-12-21 – Button test entry point
- Replaced the local WM8978 test entry point with a standalone button test using existing button_init, button_register_cb, and button_start_task APIs; hardware/button is unchanged.
- Logs short presses on release and long presses after the configured 3000 ms on GPIO0.
- Build passed via ./scripts/run.sh build; no hardware flash performed. Build log: /tmp/DATN_KS_button_test_build.log.
- Previous local WM8978 main saved at /tmp/DATN_KS_main_wm8978_before_button_test.c.

## 2026-12-22 – INMP441 microphone test
- main/main.c now uses the existing INMP441 driver to continuously capture PCM and report average absolute amplitude, peak, and saturated sample count about every 500 ms.
- Prints configured wiring at boot; no changes to the microphone driver.
- Verified ./scripts/run.sh build passed; not flashed or tested on hardware. Build log: /tmp/DATN_KS_inmp441_test_build.log.
