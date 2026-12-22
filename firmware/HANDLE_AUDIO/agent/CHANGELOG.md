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

## 2026-12-22 – Standalone WM8978 test in main.c
- Added I2C1 control on PB6/PB7 (0x1A, bounded waits, checked ACKs) and I2S3 full-duplex audio: MCK PB10, BCLK PB3, WS PA4, DACDAT PB5, ADCDAT PB4 (AF7).
- Uses PLLI2S (N=213, R=2, M=25), approximately 16000.6 Hz stereo PCM16, DMA1 RX stream0/channel3 and TX stream5/channel0. RX half/full IRQ processes only the completed half; no logging or blocking in the audio ISR.
- Default mode averages ADC L/R and plays mono to both headphone outputs, with 300 ms startup silence and a gradual fade. Moderate mic PGA/headphone levels; optional WM_TEST_TONE=1 generates a ~1 kHz DAC test tone.
- UART1 PA9/PA10 at 115200 reports input avg/peak, saturated sample count, and frame count each second. PC13 heartbeat indicates normal progress; rapid blink indicates I2C/clock/audio failure. USB CDC/audio is not part of this test.
- Build passed via ./scripts/run.sh build with no compiler warnings: Flash 13200 B, static SRAM 6088 B. Verified strong DMA RX IRQ symbol and clock/PCM edge arithmetic; hardware operation is not yet verified and no flash performed.
- Build log: agent/logs/20261222_wm8978_test_build.log. Previous main saved at /tmp/DATN_KS_stm32_main_before_wm8978.c.

## 2026-12-22 – Record WM8978 audio to WAV over UART
- USART1 command R captures 3 seconds of raw ADC mono PCM16 at 16 kHz into a static 96 KB SRAM buffer after startup warmup. The audio ISR only captures samples; main sends a bounded-length binary payload with byte-sum checksum and end marker while DMA loopback continues.
- Added scripts/record_wm8978.py: sends R over a 115200 USB-UART adapter (PA9->RX, PA10<-TX, shared GND), validates header, length, checksum and trailer, saves WAV, and optionally plays it. --gain saves a separate amplified copy while preserving raw WAV; --no-play skips playback. Close serial monitor before capture.
- Build passed: Flash 13656 B, static SRAM 102096 B (77.89%); log agent/logs/20261222_wm8978_record_build.log. No hardware flash performed.
- Host validation passed using a pseudo-terminal and fragmented binary data: exact PCM/WAV round trip (48000 samples), amplified copy, saturation limits, checksum rejection without writing a corrupt WAV, and timeout handling. Physical microphone/adapter capture still requires hardware verification.

## 2026-12-22 – Strong echo for WM8978 listening test
- Added a 220 ms mono delay, 100% wet level alongside dry audio, and 85% feedback with PCM16 saturation in the DMA audio path. Echo RAM adds 7040 bytes; feedback remains below unity so repeats decay.
- Recorded WAV now contains the processed headphone signal with echo, after startup fade. Raw input avg/peak/clip diagnostics remain, with a separate fxclip counter for echo mix saturation. Codec PGA and headphone gains are unchanged.
- Build passed via ./scripts/run.sh build: Flash 13884 B, static SRAM 109144 B (83.27%). Log: agent/logs/20261222_wm8978_echo_build.log. Not flashed.
- Host-tested actual C echo functions with address/undefined-behavior sanitizers: impulse spacing, repeat amplitudes (1000, 1000, 850, 722), and sustained full-scale positive/negative saturation passed. Hardware listening remains to be verified.

## 2026-12-22 – Inspect quiet WM8978 recording
- Measured echo.wav peak 659 (-33.9 dBFS), RMS 133; echo_gain20.wav peak 13180 (-7.9 dBFS), RMS 2660.9, no saturated samples. Default computer audio sink was at 100% and unmuted; settings were not changed.
- Created echo_loud.wav from echo.wav with peak normalization to 90% full scale (44.75x gain), preserving the original recording, 48000 frames and PCM16 format. Firmware gain settings are unchanged.

## 2026-12-22 – Maximum microphone gain and live UART playback
- Set microphone PGA to 63 (+35.25 dB) and enabled +20 dB input boost on both channels. Existing echo and PCM saturation remain.
- Added S command: handshake at 115200 then switch USART1 to 460800 and stream processed mono PCM16/16 kHz through a 4096-sample SPSC ring; audio ISR does not transmit UART. Text statistics are suppressed in streaming mode. Reset board to return to 115200 after playback.
- Added scripts/stream_wm8978.py for live computer playback via paplay/aplay, timeout detection and Ctrl+C cleanup. RX ring overflow increments stream_dropped (inspect with debugger).
- Firmware build and Python syntax checks passed; live physical playback not verified. Build log /tmp/wm_stream_build.log.

## 2026-12-22 – Software Noise Gate + Echo Low-Pass Damping
- Added smooth software Noise Gate (`apply_noise_gate`) before `apply_echo` in `Core/Src/main.c`: envelope follower, hysteresis (`open=650`, `close=350`), `150 ms` hold, smooth attack/release gain ramping down to `-34 dB` floor (`0.02f`) when silent.
- Added first-order Low-Pass damping filter (`ECHO_LPF_K = 0.55f`, ~3.2 kHz @ 16 kHz) inside `apply_echo` to warm up echo repeats and suppress recurring hiss.
- Build passed via `./scripts/run.sh build` (0 warnings): Flash 14656 B (2.80%), SRAM 117372 B (89.55%).

## 2026-12-22 – Clean `main.c` base with production `SystemClock_Init()`
- Cleaned out temporary WM8978 test code from `Core/Src/main.c` for modular rebuild (`hardware/WM8978`).
- Added `SystemClock_Init()` (HSE 25 MHz -> Main PLL M=25/N=192/P=2/Q=4: SYSCLK 96 MHz, APB1 48 MHz, APB2 96 MHz, exact USB 48 MHz; PLLI2S M=25/N=258/R=3 = 86 MHz for accurate 48 kHz & 16 kHz I2S, 0.018% error).
- Build passed via `./scripts/run.sh build` (0 warnings): Flash 8020 B (1.53%), SRAM 1944 B (1.48%).

## 2026-12-22 – Modular `middle/DMA` (`dma_manager`)
- Created `middle/DMA/inc/dma_manager.h` and `middle/DMA/src/dma_manager.c` covering I2S3 Full-Duplex Double-Buffer (`DMA1_Stream0 Ch3` RX IRQ prio 4 + `DMA1_Stream7 Ch0` TX, callback-based) and `ADC1` potentiometer circular scan (`DMA2_Stream0 Ch0`).
- Build passed via `./scripts/run.sh build` (0 warnings): Flash 4624 B (0.88%), SRAM 1848 B (1.41%).

## 2026-12-23 – Modular `hardware/WM8978` codec driver
- Created `hardware/WM8978/inc/WM8978.h` and `hardware/WM8978/src/WM8978.c` (I2C1 PB6/PB7 @ 0x1A with TIM2 bounded timeouts, I2S3 Full-Duplex PB10/PB3/PA4/PB5/PB4-AF7, supports 48 kHz & 16 kHz).
- Exposed clean runtime control APIs: `wm8978_init`, `wm8978_audio_start/stop`, `wm8978_set_mic_gain`, `wm8978_set_hp_volume`, `wm8978_set_mute`, `wm8978_set_aux_mix`.
- Build passed via `./scripts/run.sh build` (0 warnings): Flash 4624 B (0.88%), SRAM 1848 B (1.41%).

## 2026-12-23 – Studio Vocal Clarity DSP (`application/dsp`) @ 48 kHz
- Created `application/dsp/inc/vocal_dsp.h` and `application/dsp/src/vocal_dsp.c` (Cortex-M4F float32 Biquad Audio EQ Cookbook chain): HPF 100 Hz, Smooth Noise Gate, De-Mud 300 Hz (-2.5 dB), Bass/Presence 3.2 kHz (+3.5 dB)/Air 8 kHz (+2.0 dB), Hiss LPF 13.5 kHz, Soft Compressor + Limiter, and subtle room echo (12% wet, 18% feedback, 140 ms).
- Wired into `Core/Src/main.c` at 48 kHz (`256` samples = 1.33 ms/half); built (0 warnings: Flash 24724 B / 4.72%, SRAM 16704 B / 12.74%) and flashed cleanly via `./scripts/run.sh`.

## 2026-12-23 – Bolero / Nhạc Vàng Karaoke DSP (Echo 215ms + Freeverb Reverb) & Line-In
- Added `wm8978_set_linein()` in `hardware/WM8978` and enabled AUX + Line-In music mixing in `Core/Src/main.c`.
- Added 4-Comb + 2-AllPass Schroeder/Freeverb Reverb + 215 ms warm LPF Echo + preset switcher (`VOCAL_PRESET_BOLERO` / `VOCAL_PRESET_CLEAR`) in `application/dsp/src/vocal_dsp.c`.
- Built (0 warnings: Flash 26548 B / 5.06%, SRAM 39728 B / 30.31%) and flashed cleanly via `./scripts/run.sh`.

## 2026-12-23 – Refactored `HANDLE_AUDIO` to State Machine (`application/app`)
- Created `application/app/inc/audio_app.h` and `application/app/src/audio_app.c` with states: `INIT -> WARMUP -> KARAOKE / MEETING / MUTE / ERROR` (auto-recovery after 3s on fault, PA0 KEY button cycles `KARAOKE -> MEETING -> MUTE`).
- Simplified `Core/Src/main.c` to clock/peripherals init + `audio_app_init()` / `audio_app_process()`.
- Built (0 warnings: Flash 27060 B / 5.16%, SRAM 39768 B / 30.34%) and flashed cleanly via `./scripts/run.sh`.

## 2026-12-23 – Integrated FreeRTOS Multi-Task Architecture (`HANDLE_AUDIO`)
- Tuned `configTOTAL_HEAP_SIZE` to `20 KB` in `Core/Inc/FreeRTOSConfig.h`.
- Upgraded `application/app` (`audio_app.h/.c`) to 3 FreeRTOS tasks communicating via `QueueHandle_t s_cmd_queue` (`audio_cmd_t`):
  - `audio_sm` (Prio 4, 2 KB stack): State Machine + sole owner of WM8978 I2C & DSP parameter updates.
  - `control` (Prio 3, 1.5 KB stack): debounced `PA0` KEY button + hook for future ADC knobs / ESP32 UART commands.
  - `monitor` (Prio 1, 2 KB stack): DMA fault watchdog, 1s telemetry (`avg/peak/fps/free_heap`), LED status heartbeat.
  - Audio DSP remains in `DMA1_Stream0_IRQHandler` (IRQ Priority 4 > `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY = 5`) for zero-jitter real-time audio.
- Updated `Core/Src/main.c` to launch tasks via `audio_app_start_tasks()` and `vTaskStartScheduler()`.
- Built (0 warnings: Flash 33984 B / 6.48%, SRAM 60520 B / 46.17%) and flashed cleanly via `./scripts/run.sh`.

## 2026-12-23 – 8 XOX K10-Style Vocal Reverb/Echo Modes in `middle/dsp`
- Updated `middle/dsp/inc/vocal_dsp.h` and `middle/dsp/src/vocal_dsp.c` with 8 selectable modes (`DRY`, `STUDIO`, `POP`, `BOLERO`, `KTV`, `HALL`, `ECHO+`, `MC LIVE`) + `vocal_dsp_set_mode`, `vocal_dsp_next_mode`, `vocal_dsp_get_mode_name`.
- Wired `PA0` KEY button in `application/app/src/audio_app.c` to cycle through all 8 modes live via `AUDIO_CMD_CYCLE_MODE` and added `AUDIO_CMD_SET_DSP_MODE` for ESP32-S3 control.
- Clean rebuild (0 warnings: Flash 34620 B / 6.60%, SRAM 60536 B / 46.19%) and flashed cleanly via `./scripts/run.sh`.
