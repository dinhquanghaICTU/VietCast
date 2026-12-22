#!/usr/bin/env python3
"""Live WM8978 PCM -> computer speakers. Reset STM32 before each connection."""
import argparse
import shutil
import subprocess
import time
import serial

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('port', nargs='?', default='/dev/ttyUSB0')
args = parser.parse_args()
if shutil.which('paplay'):
    command = ['paplay', '--raw', '--format=s16le', '--rate=16000', '--channels=1', '--latency-msec=50']
elif shutil.which('aplay'):
    command = ['aplay', '-t', 'raw', '-f', 'S16_LE', '-r', '16000', '-c', '1']
else:
    raise SystemExit('Can paplay hoac aplay de phat am thanh.')
player = None
try:
    with serial.Serial(args.port, 115200, timeout=0.2, write_timeout=2, exclusive=True) as port:
        port.reset_input_buffer()
        port.write(b'S')
        port.flush()
        deadline = time.monotonic() + 8
        while time.monotonic() < deadline:
            if port.readline().strip() == b'WM_STREAM_START 16000 1 2 460800':
                break
        else:
            raise RuntimeError('Khong nhan duoc phan hoi. Nap firmware moi, RESET STM32, kiem tra PA10 <- TX adapter.')
        port.baudrate = 460800
        player = subprocess.Popen(command, stdin=subprocess.PIPE)
        print('Dang phat mic WM8978 ra loa may tinh. Ctrl+C de dung. RESET STM32 truoc lan chay tiep.', flush=True)
        last_data = time.monotonic()
        while True:
            pcm = port.read(512)
            if pcm:
                player.stdin.write(pcm)
                player.stdin.flush()
                last_data = time.monotonic()
            elif time.monotonic() - last_data > 3:
                raise RuntimeError('Mat du lieu am thanh tu STM32.')
except KeyboardInterrupt:
    print('\nDa dung. RESET STM32 de tro ve UART 115200.')
except (OSError, RuntimeError, serial.SerialException) as error:
    raise SystemExit(str(error))
finally:
    if player:
        player.stdin.close()
        try:
            player.wait(timeout=2)
        except subprocess.TimeoutExpired:
            player.terminate()
            player.wait()
