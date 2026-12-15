# Hướng Dẫn Debug STM32F411CEU6 Trên VS Code (Cortex-Debug)

## 1. Yêu cầu đã cài sẵn
- **Công cụ hệ thống:** `arm-none-eabi-gcc`, `gdb-multiarch`, `openocd`.
- **Extension VS Code:** `Cortex-Debug` (`marus25.cortex-debug`).
- **File cấu hình trong dự án:**
  - `.vscode/launch.json`: cấu hình kết nối OpenOCD + ST-Link.
  - `.vscode/tasks.json`: tự build trước khi debug (`./scripts/run.sh build`).
  - `Config/STM32F411.svd`: mô tả thanh ghi để soi trực tiếp từng bit ngoại vi.

## 2. Kết nối phần cứng (ST-Link V2 → Black Pill)
| ST-Link V2 (cụm SWD) | Black Pill STM32F411 |
|---|---|
| `3.3V` | `3V3` |
| `GND` | `GND` |
| `SWDIO` | `DIO` (`PA13`) |
| `SWCLK` | `CLK` (`PA14`) |
| `NRST` (khuyên nối) | `R` (`NRST`) |

## 3. Cách bắt đầu Debug
1. Mở tab **Run and Debug** bên trái (`Ctrl + Shift + D`), chọn cấu hình ở menu trên cùng:
   - **`Debug STM32F411 (ST-Link)`**: dùng khi chạy code thuần (không bật FreeRTOS).
   - **`Debug STM32F411 (ST-Link + FreeRTOS)`**: dùng khi chạy FreeRTOS (hiển thị danh sách các task trong Call Stack).
2. Click vào lề trái số dòng code để đặt **Breakpoint** (chấm đỏ).
3. Bấm **`F5`** — VS Code sẽ tự build, nạp firmware qua ST-Link và dừng ngay đầu hàm `main()`.

## 4. Phím tắt hay dùng
| Phím | Chức năng |
|---|---|
| `F5` | Bắt đầu debug / Continue (chạy tiếp tới breakpoint kế tiếp) |
| `F10` | **Step Over** — chạy qua 1 dòng (không nhảy vào trong hàm) |
| `F11` | **Step Into** — nhảy vào bên trong hàm để xem chi tiết |
| `Shift + F11` | **Step Out** — thoát ra khỏi hàm hiện tại |
| `Ctrl + Shift + F5` | **Restart** — reset chip chạy lại từ đầu `main()` |
| `Shift + F5` | **Stop** — dừng phiên debug |
| `Ctrl + Shift + B` | Build nhanh firmware (không debug) |

## 5. Các cửa sổ hữu ích khi dừng ở Breakpoint
- **Variables / Watch:** xem giá trị biến cục bộ, biến toàn cục (ví dụ thêm `SystemCoreClock` vào Watch để kiểm tra clock).
- **Cortex Peripherals (sidebar trái):** mở mục `RCC`, `GPIOC`, `USART1`... để xem và kiểm tra từng bit thanh ghi (`RCC_CR`, `RCC_PLLCFGR`, `GPIOC_ODR`...) thay đổi theo từng dòng code.
- **Cortex Registers:** xem thanh ghi lõi CPU (`R0–R12`, `SP`, `LR`, `PC`, `xPSR`).

## 6. Lỗi thường gặp
- **`unable to connect to the target`:** kiểm tra lại 4 dây SWD (đặc biệt dây `GND` và cắm đúng cụm `SWD` chứ không phải `SWIM`), thử bấm giữ nút `NRST` trên board lúc bấm `F5` rồi nhả ra.
- **`LIBUSB_ERROR_ACCESS` (lỗi quyền USB):** chạy `./scripts/run.sh fix-usb` một lần, sau đó rút ST-Link cắm lại.
- **Số breakpoint giới hạn:** Cortex-M4 chỉ hỗ trợ tối đa **6 hardware breakpoint** cùng lúc — xóa bớt chấm đỏ nếu báo hết breakpoint.
