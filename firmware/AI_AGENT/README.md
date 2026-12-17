# VietCast AI Agent — ESP32-S3 (ESP-IDF v5.3)

MCU: **ESP32-S3** (DevKitC-1 N16R8: 240 MHz Dual-Core, 16 MB Flash, 8 MB Octal PSRAM).
Vai trò trong hệ thống `VietCast AI`: thu micro `INMP441` (I2S riêng), nhận diện giọng nói / wake word, hiển thị `OLED 0.96" SSD1306` (I2C), lưu preset vào NVS, và gửi gói lệnh điều khiển qua UART sang `STM32F411` (`HANDLE_AUDIO`).

## Cấu trúc thư mục
| Thư mục | Nội dung |
|---|---|
| `main/` | Entry point (`main.c`) |
| `components/voice_ai/` | Micro INMP441 + Wake Word / Voice Command |
| `components/oled_ui/` | Giao diện màn hình OLED 0.96" I2C |
| `components/uart_proto/` | Giao thức khung binary `[0xAA][CMD][PARAM][VAL][CRC8][0x55]` với STM32 |
| `scripts/` | `run.sh` (menu + CLI nạp/build/monitor/erase/log) + `fix_usb_permission.sh` |
| `agent/` | Mô tả dự án & log build/flash |
| `document/` | Tài liệu riêng cho ESP32-S3 |

## Cách dùng `scripts/run.sh`
Chạy `./scripts/run.sh` để mở menu, hoặc gọi lệnh trực tiếp:
- `./scripts/run.sh build` / `rebuild` / `clean`
- `./scripts/run.sh flash [/dev/ttyACM0]`
- `./scripts/run.sh monitor` (thoát: `Ctrl + ]`)
- `./scripts/run.sh all` (Build + Flash + Monitor)
- `./scripts/run.sh log` (Rebuild + Flash + lưu log vào `agent/logs/`)
- `./scripts/run.sh erase` (xóa sạch Flash)
- `./scripts/run.sh menuconfig` / `size` / `fix-usb`
