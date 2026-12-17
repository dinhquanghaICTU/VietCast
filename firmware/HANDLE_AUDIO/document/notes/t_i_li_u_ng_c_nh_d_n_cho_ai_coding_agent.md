# PROJECT CONTEXT: VietCast AI — Smart USB Sound Card (STM32F4 + ESP32-S3)

> **Tài liệu này dùng làm System Prompt / Context đầu vào cho AI Coding Agent (Cursor, Windsurf, Copilot, Cline, Claude Code...).**
> Mục tiêu: Giúp Agent hiểu chính xác kiến trúc hệ thống, phần cứng, phân chia nhiệm vụ giữa 2 vi điều khiển, luồng dữ liệu thời gian thực và quy tắc lập trình firmware của đồ án.

---

## 1. Tổng Quan Dự Án (Project Overview)
* **Tên thiết bị (Product/USB Descriptor):** `VietCast AI` (hoặc `VietCast-F4S3`)
* **Tên đề tài kỹ thuật:** Thiết kế và chế tạo bộ giao tiếp âm thanh số (USB Sound Card) tích hợp điều khiển thông minh bằng giọng nói sử dụng vi điều khiển **STM32F4** và **ESP32-S3**.
* **Kịch bản ứng dụng chính:** Hỗ trợ **Livestream** và **Họp Online** (trộn nhạc nền + giọng micro 2 chiều, hiệu ứng DSP thời gian thực, chỉnh tham số bằng cả núm vặn cơ học lẫn ra lệnh giọng nói AI tiếng Việt).
* **Giai đoạn triển khai hiện tại:** Lắp ráp, đấu nối và phát triển firmware trên **hệ thống các module phần cứng rời** (testboard/breadboard) trước khi tối ưu sang mạch in PCB hoàn chỉnh.

---

## 2. Kiến Trúc Phần Cứng & Phân Chia Nhiệm Vụ (Hardware Architecture)

Hệ thống sử dụng kiến trúc **Dual-MCU** nhằm tách biệt hoàn toàn **luồng xử lý âm thanh thời gian thực cứng (Hard Real-time Audio)** khỏi **luồng xử lý AI / kết nối mạng / giao diện người dùng**:

### A. Khối Xử Lý Âm Thanh Thời Gian Thực — `STM32F4` (VD: STM32F411CEU6 Black Pill)
* **Vai trò:** Bộ não xử lý tín hiệu âm thanh (DSP) & giao tiếp USB Audio.
* **Nhiệm vụ chính:**
  1. **USB Audio Class (UAC 1.0/2.0) 2 chiều:** Giao tiếp với PC/Laptop qua cổng USB (nhận luồng nhạc phát ra *USB Speaker* và gửi luồng âm thanh đã trộn ngược lên PC qua *USB Microphone*).
  2. **Giao tiếp I2S + DMA (Double Buffer / Circular):** Truyền nhận mẫu âm thanh (48 kHz, 16-bit/24-bit) với khối Audio Codec/DAC/ADC.
  3. **Xử lý DSP thời gian thực (Digital Mixer & Effects):**
     * Trộn (Mix) 3 nguồn âm thanh: Nhạc từ USB PC (`USB_IN`), Nhạc từ điện thoại/AUX (`LINE_IN`), và Giọng nói từ Micro chính (`MIC_IN`).
     * Chạy các bộ lọc số: Equalizer (Bass, Treble), Echo/Reverb, Noise Gate, Auto-Gain/Limiter (chống vỡ tiếng/clipping).
     * Hỗ trợ **Digital Loopback** cho livestream và họp online.
  4. **Đọc điều khiển vật lý:** Quét ADC cho dàn biến trở 10kΩ (chỉnh Gain Mic, Volume Nhạc PC, Volume Nhạc AUX, Volume Tổng/Tai nghe, Echo, Bass, Treble) và đọc nút nhấn (Mute Mic, đổi Preset).
  5. **Giao tiếp nội bộ:** Nhận gói lệnh điều khiển tham số từ `ESP32-S3` qua **UART** (có Checksum & phản hồi ACK) và gửi đồng bộ trạng thái ngược lại.

### B. Khối AI Giọng Nói & Giao Diện — `ESP32-S3` (VD: ESP32-S3-DevKitC-1 N16R8 có PSRAM)
* **Vai trò:** Trợ lý giọng nói thông minh (Edge AI / Cloud AI) & Quản lý hiển thị.
* **Nhiệm vụ chính:**
  1. **Thu âm lệnh giọng nói độc lập:** Đọc dữ liệu từ **Micro MEMS số `INMP441`** qua bus **I2S riêng** (tách biệt hoàn toàn với micro thu âm chính của STM32F4 để AI không bị nhiễu bởi nhạc nền livestream).
  2. **Nhận diện giọng nói & Ý định (Wake Word + Voice Command / Intent Parsing):**
     * Nghe từ khóa đánh thức và nhận diện các câu lệnh tự nhiên tiếng Việt (VD: *"Tăng bass lên"*, *"Bật chế độ livestream"*, *"Chuyển sang họp online"*, *"Giảm nhạc nền xuống 30%"*, *"Tắt mic"*).
     * Ánh xạ câu lệnh sang tham số hợp lệ và gửi gói tin **UART** xuống `STM32F4`.
  3. **Hiển thị & Lưu trữ bền vững:**
     * Điều khiển màn hình **OLED 0.96" (SSD1306)** qua **I2C** (hiển thị tên thiết bị `VietCast AI`, chế độ Preset hiện tại, mức âm lượng Mic/Nhạc, trạng thái lắng nghe AI).
     * Lưu cấu hình/preset cuối cùng vào bộ nhớ **NVS (Non-Volatile Storage)**.

### C. Khối Chuyển Đổi Âm Thanh & Ngoại Vi (Audio Codec & Peripherals)
* **Audio Codec / DAC + ADC (nối với STM32F4):**
  * *Phương án A:* Module **WM8978** (tích hợp DAC, ADC, Mic Preamp, Line-In stereo, Headphone Amp; cấu hình thanh ghi qua `I2C`, truyền audio qua `I2S`).
  * *Phương án B:* Cặp module rời **PCM5102A** (I2S DAC) + **PCM1808** (I2S ADC) kèm mạch tiền khuếch đại mic (`MAX9814` / `NE5532` + nguồn bias cho mic condenser như BM-800).
* **Hệ thống cổng I/O âm thanh:**
  * *Ngõ vào (3 nguồn):* USB Audio từ PC (`USB_IN`), Jack 3.5mm TRS lấy nhạc từ điện thoại Android/iPhone (`AUX_IN`), Jack Micro (`MIC_IN`).
  * *Ngõ ra:* Tai nghe kiểm âm (`HP_OUT`), Cổng xuất livestream cho điện thoại Android/iPhone (`LIVE_OUT`), và đường thu âm qua USB về PC (`USB_MIC_OUT`).
* **Nguồn nuôi:** Dùng module ổn áp tuyến tính **AMS1117-3.3V** rời cấp nguồn 3.3V sạch riêng cho khối âm thanh & biến trở để tránh sụt áp và nhiễu Wi-Fi từ ESP32-S3.

---

## 3. Sơ Đồ Luồng Dữ Liệu Tổng Thể (System Data Flow)

```text
[PC / Laptop] <==== USB Audio Class (UAC 2-way) ====> [STM32F411 (DSP & Audio Core)]
                                                          ▲       ▲          │
[Điện thoại AUX] ──(Analog)──> [ADC / Codec] ──(I2S DMA)──┘       │          ▼ (I2S DMA)
[Micro Chính]    ──(Preamp)──> [ADC / Codec] ─────────────────────┘      [DAC / Amp] ──> Tai nghe & Cổng Live
                                                                  ▲
[Biến trở 10kΩ & Nút nhấn] ─────────(ADC / GPIO)──────────────────┘
                                                                  ▲
                                                      UART (Frame + CRC + ACK)
                                                                  │
[Micro INMP441] ──(I2S riêng)──> [ESP32-S3 (AI Voice & UI)] ──────┴──(I2C)──> [Màn hình OLED 0.96"]
```

---

## 4. Kiến Trúc Firmware Bắt Buộc (Hybrid Architecture)

AI Coding Agent **BẮT BUỘC** tuân thủ kiến trúc lai (**Hybrid: Hard Real-Time DMA + Event-Driven State Machine**):

1. **Tầng Real-Time Streaming (STM32F4 — Tuyệt đối không dùng Queue/Blocking):**
   * Chạy trong ngắt **I2S DMA** (`Half-Transfer` và `Transfer-Complete` với Double Buffer) và ngắt **USB Audio**.
   * Thực hiện trộn mẫu (Mixer), nhân hệ số âm lượng, chạy bộ lọc Biquad IIR (EQ) và Echo/Reverb trực tiếp trên buffer mẫu.
   * **Quy tắc vàng:** Tuyệt đối **KHÔNG** gọi `printf`, không parse chuỗi JSON/UART, không vẽ màn hình OLED, không dùng `HAL_Delay()` bên trong ngắt Audio DMA. Mọi tham số DSP chỉ được đọc từ một struct cấu hình dùng chung (`volatile` / double-buffered parameter struct) với cơ chế làm mượt (parameter smoothing / ramping) để tránh tiếng nổ "bụp" (pop/click) khi đổi giá trị đột ngột.

2. **Tầng Event-Driven & State Machine (Cả STM32F4 & ESP32-S3):**
   * Mọi tác động rời rạc đều được đẩy vào **Event Queue** và xử lý bởi **Event Dispatcher / State Machine**:
     * `EVT_POT_CHANGED`: Timer quét ADC biến trở định kỳ (VD: 20ms), có bộ lọc trung bình + vùng chết (deadband) để chống nhiễu ADC; chỉ phát sự kiện khi người dùng thực sự xoay núm.
     * `EVT_BTN_PRESSED`: Nhấn nút vật lý (chống dội phím / debounce).
     * `EVT_WAKE_WORD` / `EVT_VOICE_CMD`: ESP32-S3 bắt được từ khóa và phân tích xong câu lệnh giọng nói.
     * `EVT_UART_RX_FRAME`: STM32F4 nhận đủ gói lệnh hợp lệ từ ESP32-S3.
   * **Giải quyết xung đột điều khiển (Last-Action-Wins):** Cả biến trở vật lý và lệnh giọng nói AI đều cập nhật vào cùng một `AudioState` trung tâm thông qua Event Dispatcher. Ai tác động sau cùng sẽ cập nhật giá trị mới nhất và đồng bộ trạng thái hiển thị lên OLED.

---

## 5. Giao Thức Giao Tiếp Nội Bộ UART (ESP32-S3 <-> STM32F4)

* **Cấu hình vật lý:** UART (VD: `115200 bps`, 8N1), sử dụng ngắt **UART RX DMA + Idle Line Detection** trên STM32F4 để nhận trọn vẹn gói tin mà không chặn CPU.
* **Cấu trúc khung truyền (Binary Frame khuyến nghị — gọn, nhanh, ít overhead hơn JSON):**
  ```text
  [SOF: 0xAA] [CMD_ID: 1 byte] [PARAM_ID: 1 byte] [VALUE: 2 bytes (int16)] [CRC8: 1 byte] [EOF: 0x55]
  ```
* **Các nhóm lệnh cơ bản (`CMD_ID` / `PARAM_ID`):**
  * `SET_VOL_PC` (0–100%), `SET_VOL_AUX` (0–100%), `SET_GAIN_MIC` (0–100%), `SET_VOL_MASTER` (0–100%)
  * `SET_EQ_BASS` (-12dB đến +12dB), `SET_EQ_TREBLE` (-12dB đến +12dB)
  * `SET_EFFECT_ECHO` (0–100%)
  * `SET_PRESET`: `0 = DEFAULT`, `1 = LIVESTREAM` (tăng vang nhẹ, làm ấm giọng, auto-ducking nhạc nền), `2 = MEETING` (tắt echo, bật lọc nhiễu/high-pass filter, giọng rõ nét), `3 = GAMING`
  * `SET_MUTE_MIC`: `0 = UNMUTE`, `1 = MUTE`
  * `SYNC_STATE`: Đồng bộ trạng thái ngược từ STM32F4 lên ESP32-S3 khi người dùng xoay biến trở/bấm nút cứng.
* **Cơ chế tin cậy & an toàn:**
  * STM32F4 kiểm tra `CRC8` và giới hạn ngưỡng an toàn (Clamping giá trị Gain/Volume tối đa để bảo vệ tai nghe/loa) trước khi áp dụng, sau đó gửi byte `ACK (0x06)` hoặc `NACK (0x15)`.
  * Khi khởi động nguồn, STM32F4 giữ trạng thái **Mute trong 200–300ms** đầu tiên (Anti-pop) cho đến khi xung clock I2S/DMA ổn định.

---

## 6. Nguyên Tắc Dành Cho AI Coding Agent Khi Sinh Code

1. **Môi trường phát triển:**
   * **STM32F4:** C/C++ sử dụng **STM32CubeHAL / LL** (STM32CubeIDE hoặc PlatformIO) kết hợp thư viện **CMSIS-DSP** (`arm_math.h`) cho các phép tính bộ lọc Biquad IIR và xử lý buffer nhanh.
   * **ESP32-S3:** C/C++ trên **ESP-IDF** hoặc **PlatformIO (Arduino/ESP-IDF framework)** sử dụng FreeRTOS tasks, queues và thư viện nhận diện giọng nói / wake-word.
2. **Chất lượng code âm thanh:**
   * Luôn xử lý chống tràn số (Saturation / Clamping về khoảng `[-32768, 32767]` cho 16-bit PCM) khi cộng trộn nhiều kênh âm thanh.
   * Mọi thay đổi hệ số Gain/Volume phải có bước nội suy tuyến tính mượt (linear ramp) qua từng sample trong buffer để triệt tiêu tiếng lách tách (zipper noise).
3. **Tính mô-đun hóa (Modularity):**
   * Tách rõ các module trong mã nguồn: `audio_usb`, `audio_i2s_dma`, `audio_dsp_mixer`, `codec_driver`, `uart_protocol`, `input_adc_btn`, `event_dispatcher`, `voice_ai_engine`, `oled_ui`.
   * Luôn viết code sạch, có comment giải thích rõ ràng luồng dữ liệu và mục đích từng hàm để phục vụ việc kiểm thử (Logic Analyzer / Audio Analyzer) và viết báo cáo đồ án kỹ sư.