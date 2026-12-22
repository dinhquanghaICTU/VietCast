#!/usr/bin/env python3
"""Record 3 s of WM8978 test output (including echo) via USART1 (115200 8N1).

Wiring: STM32 PA9 -> USB-UART RX, PA10 <- USB-UART TX, GND shared.
Usage: python3 scripts/record_wm8978.py /dev/ttyACM0 test.wav [--gain 10]
Close any serial monitor first. The script sends R; manual reset is unnecessary.
"""
import argparse
import array
import math
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time
import wave

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    raise SystemExit("Thieu pyserial. Cai bang: python3 -m pip install pyserial")

HEADER = re.compile(rb"WM_REC_START (\d+) (\d+) (\d+) (\d+) (\d+)")
TRAILER = b"\r\nWM_REC_END\r\n"


def read_exact(port, length, deadline):
    data = bytearray()
    while len(data) < length:
        if time.monotonic() >= deadline:
            raise RuntimeError(f"Timeout: chi nhan {len(data)}/{length} byte; khong luu WAV hong.")
        data.extend(port.read(min(4096, length - len(data))))
    return bytes(data)


def receive_recording(port):
    port.reset_input_buffer()
    port.write(b"R")
    port.flush()
    deadline = time.monotonic() + 15
    print("Da gui R. Noi vao mic WM8978 trong 3 giay...", flush=True)
    while time.monotonic() < deadline:
        line = port.read_until(b"\n", 256).strip()
        if line.startswith(b"WM_REC_ARMED"):
            print("STM32 dang ghi am...", flush=True)
        match = HEADER.fullmatch(line)
        if match:
            length, rate, channels, width, checksum = map(int, match.groups())
            if (rate, channels, width) != (16000, 1, 2) or length != 96000:
                raise RuntimeError(f"Header khong hop le: {line!r}")
            print("Ghi xong, dang nhan 96000 byte (~9 giay)...", flush=True)
            deadline = time.monotonic() + 25
            pcm = read_exact(port, length, deadline)
            if read_exact(port, len(TRAILER), deadline) != TRAILER:
                raise RuntimeError("Sai dau ket thuc; dong du lieu UART bi loi.")
            if sum(pcm) & 0xFFFFFFFF != checksum:
                raise RuntimeError("Checksum sai; khong luu WAV hong. Thu lai va kiem tra day UART.")
            return pcm, rate
        if b"loi" in line.lower() or b"error" in line.lower():
            raise RuntimeError(line.decode("ascii", errors="replace"))
    raise RuntimeError("Khong thay header ghi am. Kiem tra firmware moi, PA10 <- TX adapter va tat monitor.")


def write_wav(path, pcm, rate):
    with wave.open(str(path), "wb") as out:
        out.setnchannels(1)
        out.setsampwidth(2)
        out.setframerate(rate)
        out.writeframes(pcm)


def pcm_samples(pcm):
    samples = array.array("h")
    samples.frombytes(pcm)
    if sys.byteorder != "little":
        samples.byteswap()
    return samples


def apply_gain(pcm, gain):
    samples = pcm_samples(pcm)
    for i, value in enumerate(samples):
        samples[i] = max(-32768, min(32767, round(value * gain)))
    if sys.byteorder != "little":
        samples.byteswap()
    return samples.tobytes()


def play_wav(path):
    for player, args in [("paplay", []), ("aplay", []),
                         ("ffplay", ["-nodisp", "-autoexit", "-loglevel", "error"])]:
        executable = shutil.which(player)
        if executable:
            print(f"Phat lai: {path}", flush=True)
            result = subprocess.run([executable, *args, str(path)], check=False)
            if result.returncode:
                print("Khong phat duoc tu dong; mo file WAV bang ung dung nghe nhac.")
            return
    print("Mo file WAV bang ung dung nghe nhac de nghe lai.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", nargs="?", help="Cong USB-UART, vi du /dev/ttyACM0")
    parser.add_argument("output", nargs="?", default="wm8978_test.wav")
    parser.add_argument("--gain", type=float, default=1,
                        help="Luu them ban tang am luong (vi du --gain 10); giu nguyen WAV goc")
    parser.add_argument("--no-play", action="store_true")
    args = parser.parse_args()
    if not math.isfinite(args.gain) or not 0 < args.gain <= 1000:
        parser.error("--gain phai lon hon 0 va khong qua 1000")
    if not args.port:
        ports = [p.device for p in list_ports.comports()
                 if "ttyACM" in p.device or "ttyUSB" in p.device]
        if len(ports) != 1:
            parser.error("Chi ro cong USB-UART. Cac cong tim thay: " + (", ".join(ports) or "khong co"))
        args.port = ports[0]
    try:
        print(f"Ket noi {args.port}, 115200 baud...", flush=True)
        with serial.Serial(args.port, 115200, timeout=0.2, write_timeout=2,
                           exclusive=True) as port:
            pcm, rate = receive_recording(port)
        output = Path(args.output).resolve()
        write_wav(output, pcm, rate)
        samples = pcm_samples(pcm)
        peak = max(abs(value) for value in samples)
        avg = sum(abs(value) for value in samples) / len(samples)
        print(f"Da luu WAV goc: {output} (3 s, 16 kHz, mono PCM16)")
        print(f"Tin hieu goc: avg={avg:.1f}, peak={peak}/32768")
        playback = output
        if args.gain != 1:
            playback = output.with_name(f"{output.stem}_gain{args.gain:g}.wav")
            write_wav(playback, apply_gain(pcm, args.gain), rate)
            print(f"Da luu ban nhan {args.gain:g} am luong: {playback}")
        if not args.no_play:
            play_wav(playback)
    except (serial.SerialException, OSError, RuntimeError) as error:
        print(f"LOI: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
