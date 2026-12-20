# Hướng Dẫn Thu Dữ Liệu Giọng Nói Cho TinyML Wake Word (`Hey VietCast`)

Tài liệu dùng để hướng dẫn trực tiếp người tham gia thu mẫu âm thanh huấn luyện mô hình **Keyword Spotting (Edge Impulse)** chạy offline trên **ESP32-S3 + Micro INMP441**.

- **Từ khóa đánh thức:** **`"Hey VietCast"`** *(3 âm tiết, đọc tự nhiên: **"Hây – Việt – Cát"**)*

---

## 1. Thông số kỹ thuật file âm thanh
- **Định dạng:** `.wav` (PCM 16-bit, Mono)
- **Tần số lấy mẫu (Sample Rate):** `16000 Hz` (16 kHz)
- **Thiết bị thu ưu tiên:** Thu trực tiếp qua chính micro **`INMP441` + ESP32-S3** (giữ đúng đặc tính phần cứng thật khi chạy thực tế).
- **Quy ước đặt tên file:**
  ```text
  <nhan>_<ten_nguoi>_<boi_canh>.wav
  ```
  Ví dụ: `hey_vietcast_hai_gan.wav`, `hey_vietcast_hai_vua.wav`, `unknown_hai_01.wav`, `noise_nhac_01.wav`.

---

## 2. Danh sách 3 nhãn cần thu & chỉ tiêu số lượng

| Nhãn (Label) | Nội dung | Chỉ tiêu tối thiểu (test 1 mình) | Chỉ tiêu chuẩn (bảo vệ đồ án) |
|---|---|---|---|
| **`hey_vietcast`** | Cụm đánh thức `"Hey VietCast"` | ~40–50 mẫu (1 người) | **150–200 mẫu** (5–8 người, cả nam & nữ) |
| **`unknown`** | Các câu/từ tiếng Việt khác (KHÔNG phải `"Hey VietCast"`) | ~60 mẫu (1 người) | **150–200 mẫu** (3–5 người) |
| **`noise`** | Tiếng ồn nền môi trường & nhạc nền | ~60 mẫu (~1.5–2 phút) | **100–150 mẫu** (~2–3 phút nhiều hoàn cảnh) |

---

## 3. Hướng dẫn cho người đọc mẫu (tách 4 file ngắn ~15 giây / file)

### A. Thu nhãn `hey_vietcast` — 4 file ngắn / người (mỗi file đọc 5 lần, tổng 20 lần)
Trong mỗi file (~15 giây), người đọc nói **`"Hey VietCast"` 5 lần**, **giữa mỗi lần nghỉ 1.5 – 2 giây** để Edge Impulse tự cắt (`Split sample`) sạch sẽ:

1. **File 1 (`..._gan.wav` — Gần mic, 20–30 cm):** đọc rõ ràng, tốc độ bình thường (5 lần).
2. **File 2 (`..._vua.wav` — Tự nhiên, 50–80 cm):** xen kẽ hơi nhanh, hơi chậm, ngữ điệu tự nhiên như gọi trợ lý ảo (5 lần).
3. **File 3 (`..._xa.wav` — Hơi xa, 1 – 1.5 m):** nói to và rõ hơn một chút (5 lần).
4. **File 4 (`..._nhac.wav` — Có nhạc nền nhẹ):** bật sẵn nhạc nền âm lượng nhỏ ở điện thoại/loa gần đó rồi đọc `"Hey VietCast"` tự nhiên (5 lần).

### B. Thu nhãn `unknown` — 2 đến 3 file (~30–45 giây / file)
Đọc ngẫu nhiên các từ và câu ngắn tiếng Việt (mỗi cụm nghỉ ~1 giây), **tuyệt đối KHÔNG đọc đủ cụm `"Hey VietCast"`**.

> **Rất quan trọng:** Cố tình đọc thêm **từ đứng lẻ** (`"VietCast"`, `"Hey ơi"`) và các từ **gần âm** để mô hình chỉ chịu thức dậy khi nghe đúng trọn vẹn `"Hey VietCast"`.

**Gợi ý danh sách đọc cho nhãn `unknown`:**
- *Nhóm tách lẻ & gần âm:* `"VietCast"`, `"Hey bạn"`, `"Hey ơi"`, `"Việt Nam"`, `"viết tắt"`, `"biết cách"`, `"cắt nhạc"`, `"hát tiếp"`, `"bật lên"`, `"tắt đi"`, `"cát trắng"`.
- *Nhóm hội thoại & lệnh thường:* `"alo một hai ba bốn"`, `"hôm nay trời đẹp"`, `"mở nhạc vàng đi"`, `"tăng âm lượng lên"`, `"giảm tiếng vang"`, `"xin chào mọi người"`, `"nghe rõ không"`, `"thử mic nào"`, `"chuyển sang họp online"`.

### C. Thu nhãn `noise` — 3 file (~30–45 giây / file)
Không ai gọi từ khóa, chỉ để micro `INMP441` tự thu môi trường thực tế:
- **File 1 (`noise_yen_tinh.wav`):** phòng yên tĩnh bình thường (tiếng quạt / điều hòa).
- **File 2 (`noise_nhac_nen.wav`):** mở nhạc vàng / nhạc nền ở mức nhỏ và vừa.
- **File 3 (`noise_sinh_hoat.wav`):** tiếng gõ bàn phím, click chuột, kéo ghế, tiếng động sinh hoạt nhẹ.

---

## 4. Lưu ý tránh lỗi hỏng dữ liệu
- **Không chạm tay vào bo INMP441 hoặc dây USB** lúc đang ghi (tránh tiếng "lụp bụp" hoặc ngắt cổng USB).
- **Không ghé sát miệng dưới 15 cm** (dễ bị gió thổi vào màng mic gây vỡ tiếng).
- **Luôn nghỉ tối thiểu 1.5 giây giữa 2 lần đọc** để mỗi cụm `"Hey VietCast"` (~1 giây) nằm gọn trong 1 cửa sổ `1500 ms`.

---

## 5. Các bước train nhanh trên Edge Impulse
1. Tạo project mới trên [edgeimpulse.com](https://edgeimpulse.com) → **Data acquisition → Upload data**.
2. Upload các file `.wav`, điền đúng 3 nhãn (`hey_vietcast`, `unknown`, `noise`), chọn **Automatically split between training and testing** (80/20).
3. Với mỗi file dài 15–45 giây, bấm dấu `...` → **Split sample** với độ dài **`1500 ms`** để cắt thành từng mẫu độc lập.
4. Vào **Impulse design**:
   - **Window size:** `1500 ms` | **Window increase:** `500 ms` | **Frequency:** `16000 Hz`
   - **Processing block:** `Audio (MFE)` (hoặc `Audio (MFCC)`)
   - **Learning block:** `Classification` (mặc định 1D CNN cho Audio, bật **Data Augmentation** trộn thêm nhiễu)
5. Train xong → kiểm tra **Model testing** (mục tiêu độ chính xác **> 90%**, báo nhầm ở `unknown`/`noise` **< 5%**).
6. Vào **Deployment** → chọn **C++ library (Quantized int8)** → tải về giải nén vào `firmware/AI_AGENT/components/` để tích hợp vào ESP32-S3.
