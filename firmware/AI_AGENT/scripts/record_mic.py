#!/usr/bin/env python3
"""
Ghi am 5 giay tu INMP441 tren ESP32-S3 qua USB Serial -> luu test_mic.wav (va .mp3 neu co ffmpeg).
Cach dung:
  python3 scripts/record_mic.py [/dev/ttyACM0] [ten_file.wav]
"""
import base64
import glob
import os
import re
import shutil
import subprocess
import sys
import time
import wave
import serial

B64_LINE_RE = re.compile(r"^[A-Za-z0-9+/=]{1,76}$")

SAMPLE_RATE = 16000
CHANNELS = 1
SAMPLE_WIDTH = 2  # 16-bit


def find_port():
    ports = sorted(glob.glob("/dev/ttyACM*") + glob.glob("/dev/ttyUSB*"))
    return ports[0] if ports else None


def main():
    port = sys.argv[1] if len(sys.argv) > 1 else find_port()
    out_wav = sys.argv[2] if len(sys.argv) > 2 else "test_mic.wav"

    if not port or not os.path.exists(port):
        print("[LOI] Khong tim thay cong /dev/ttyACM* hoac /dev/ttyUSB*! Hay cam ESP32-S3.")
        sys.exit(1)

    print(f">>> Ket noi {port} (115200)...")
    ser = serial.Serial(port, 115200, timeout=0.5)

    # Tu dong reset ESP32-S3 de bat dau ghi am (hoat dong tren ca /dev/ttyACM0 lan /dev/ttyUSB0)
    ser.dtr = False
    ser.rts = True
    time.sleep(0.1)
    ser.rts = False
    ser.reset_input_buffer()
    print(">>> Da reset ESP32-S3, dang cho bat dau ghi am (~2s)...")
    print("    (Neu khong tu chay, bam nut RST tren board ESP32-S3)")

    b64_chunks = []
    collecting = False
    expected_bytes = 0
    t0 = time.time()

    while True:
        raw = ser.readline()
        if not raw:
            if time.time() - t0 > 25:
                print("[LOI] Timeout cho du lieu tu ESP32-S3! (Nho tat monitor truoc khi chay script nay)")
                ser.close()
                sys.exit(1)
            continue

        line = raw.decode("utf-8", errors="ignore").strip()
        if line.startswith("REC_START"):
            print(">>> DANG GHI AM 5 GIAY... Hay noi vao mic INMP441 ngay bay gio!")
        elif line == "REC_DONE":
            print(">>> Ghi am xong! Dang tai du lieu am thanh ve may tinh...")
        elif line.startswith("WAV_B64_START"):
            parts = line.split()
            expected_bytes = int(parts[1]) if len(parts) > 1 else 0
            collecting = True
            b64_chunks.clear()
        elif line == "WAV_B64_END":
            break
        elif collecting:
            # Chi lay dung cac dong Base64 thuan (loai bo moi dong ESP_LOG co ma mau ANSI)
            if B64_LINE_RE.match(line):
                b64_chunks.append(line)

    ser.close()

    b64_str = "".join(b64_chunks)
    # Cat cho chia het cho 4 (neu thieu/du byte do mat goi USB)
    rem = len(b64_str) % 4
    if rem:
        b64_str = b64_str[:-rem]
    pcm_data = base64.b64decode(b64_str)
    if len(pcm_data) % 2:
        pcm_data = pcm_data[:-1]
    print(f">>> Da nhan {len(pcm_data)} bytes PCM (ky vong {expected_bytes} bytes).")

    with wave.open(out_wav, "wb") as wf:
        wf.setnchannels(CHANNELS)
        wf.setsampwidth(SAMPLE_WIDTH)
        wf.setframerate(SAMPLE_RATE)
        wf.writeframes(pcm_data)

    abs_wav = os.path.abspath(out_wav)
    print(f"✓ Da luu file WAV: {abs_wav}")

    if shutil.which("ffmpeg"):
        out_mp3 = os.path.splitext(abs_wav)[0] + ".mp3"
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", abs_wav, "-b:a", "128k", out_mp3], check=False)
        if os.path.exists(out_mp3):
            print(f"✓ Da chuyen sang MP3: {out_mp3}")
    else:
        print("  (Muon xuat them .mp3: cai `sudo apt install ffmpeg`, hoac nghe truc tiep file .wav)")

    if shutil.which("paplay"):
        print(">>> Dang phat lai file ghi am bang paplay...")
        subprocess.run(["paplay", abs_wav], check=False)


if __name__ == "__main__":
    main()
