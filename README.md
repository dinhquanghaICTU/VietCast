# DATN_KS – STM32F411CEU6 Black Pill (StdPeriph + FreeRTOS)

Board: Black Pill, STM32F411CEU6 (Cortex-M4F @ 100 MHz, 512 KB Flash, 128 KB RAM, HSE 25 MHz).
Pins: LED PC13 (active low), KEY PA0, USART1 PA9/PA10 (115200) – `printf` is retargeted to it.

## Layout
| Path | Content |
|---|---|
| `Core/` | Application code, `FreeRTOSConfig.h`, `stm32f4xx_conf.h`, `system_stm32f4xx.c` |
| `Config/` | Startup file (`startup_stm32f411xe.s`) + linker script |
| `Drivers/` | `STM32F4xx_StdPeriph_Driver` (v1.9.0) + `CMSIS` (Core + Device F4) |
| `third_party/RTOS` | FreeRTOS kernel (port ARM_CM4F, heap_4) |
| `scripts/` | Build / flash tooling (`run.sh`, `fix_usb_permission.sh`) |
| `agent/` | AI-agent context, project description, logs |
| `document/` | Datasheets, RM0383 reference manual, notes |

## Scripts
Single entry point: `scripts/run.sh` (interactive menu, or CLI command).
| Command | Action |
|---|---|
| `compile` | Compile sources only |
| `build` / `rebuild` | Compile + link → `build/firmware.{elf,hex,bin}` / clean first |
| `clean` | Remove `build/` |
| `flash` | Flash existing binary |
| `erase` | Erase whole chip flash |
| `log` | Rebuild + flash, log saved to `agent/logs/` |
| `all` | Build + flash + serial monitor |
| `monitor` / `size` / `fix-usb` | Serial monitor / memory usage / udev permissions |

Probe: `PROBE=stlink` (default) · `openocd` · `dfu`. Example: `PROBE=dfu ./scripts/run.sh flash`.

## Notes
- Clock configured in `Core/Src/system_stm32f4xx.c`: HSE 25 MHz → PLL (M=25, N=200, P=2, Q=5) → SYSCLK 100 MHz, APB1 50 MHz, APB2 100 MHz, Flash 3 WS.
- SysTick belongs exclusively to FreeRTOS (`NVIC_PriorityGroup_4`).
- FreeRTOS heap: 48 KB (`heap_4`). Max syscall IRQ priority = 5.
- Toolchain: `arm-none-eabi-gcc`, `make`, `st-flash`/`openocd`/`dfu-util`.
# VietCast
