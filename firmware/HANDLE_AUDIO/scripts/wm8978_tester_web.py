#!/usr/bin/env python3
"""
VietCast AI - WM8978 Unlimited Audio Recorder & Analyzer Web App (Localhost)
Ghi am khong gioi han thoi gian (bam Bat dau -> noi/hat -> bam Dung & Luu WAV).

Cach chay:
  python3 scripts/wm8978_tester_web.py
Mo trinh duyet: http://127.0.0.1:8765
"""
import array
from datetime import datetime
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import math
import os
from pathlib import Path
import re
import sys
import threading
import time
import urllib.parse
import wave
import webbrowser

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    raise SystemExit("Thieu pyserial. Cai bang: python3 -m pip install pyserial")

HOST = "127.0.0.1"
PORT = 8765
SAMPLE_RATE = 16000
BASE_DIR = Path(__file__).resolve().parent
REC_DIR = BASE_DIR / "recordings"
REC_DIR.mkdir(parents=True, exist_ok=True)

SERIAL_LOCK = threading.Lock()

STREAM_REC = {
    "recording": False,
    "stop_flag": threading.Event(),
    "thread": None,
    "pcm": bytearray(),
    "start_time": 0.0,
    "duration_s": 0.0,
    "live_level": 0.0,     # 0.0 .. 1.0 cho thanh VU live
    "label": "",
    "device": "",
    "error": None,
    "last_file": None,
    "message": "San sang ghi am khong gioi han thoi gian.",
}


def list_serial_ports():
    ports = []
    for p in list_ports.comports():
        if "ttyUSB" in p.device or "ttyACM" in p.device:
            ports.append({"device": p.device, "desc": p.description or p.device})
    ports.sort(key=lambda x: x["device"])
    return ports


def analyze_pcm(pcm: bytes, rate: int):
    if len(pcm) % 2:
        pcm = pcm[:-1]
    samples = array.array("h")
    samples.frombytes(pcm)
    if sys.byteorder != "little":
        samples.byteswap()
    n = len(samples)
    if n == 0:
        return {"peak": 0, "peak_dbfs": -96.0, "noise_dbfs": -96.0, "voice_dbfs": -96.0,
                "snr_db": 0.0, "clips": 0, "duration_s": 0.0, "rate": rate, "waveform": []}

    peak = max(abs(x) for x in samples)
    clips = sum(1 for x in samples if x >= 32767 or x <= -32768)

    win = max(1, rate // 4)
    rms_vals = []
    for i in range(0, max(1, n - win + 1), win):
        seg = samples[i:i + win]
        if seg:
            rms_vals.append(math.sqrt(sum(x * x for x in seg) / len(seg)))
    rms_vals.sort()
    noise_rms = rms_vals[0] if rms_vals else 1.0
    voice_rms = rms_vals[-1] if rms_vals else 1.0

    def to_dbfs(v):
        return round(20.0 * math.log10(max(v, 1.0) / 32768.0), 1)

    bins = 320
    step = max(1, n // bins)
    waveform = []
    for b in range(bins):
        start = b * step
        end = min(n, start + step)
        if start >= n:
            break
        chunk = samples[start:end]
        waveform.append([round(min(chunk) / 32768.0, 3), round(max(chunk) / 32768.0, 3)])

    return {
        "peak": int(peak),
        "peak_dbfs": to_dbfs(peak),
        "noise_dbfs": to_dbfs(noise_rms),
        "voice_dbfs": to_dbfs(voice_rms),
        "snr_db": round(to_dbfs(voice_rms) - to_dbfs(noise_rms), 1),
        "clips": int(clips),
        "duration_s": round(n / float(rate), 2),
        "rate": rate,
        "waveform": waveform,
    }


def list_recordings():
    items = []
    for p in sorted(REC_DIR.glob("*.wav"), key=lambda f: f.stat().st_mtime, reverse=True):
        meta_path = p.with_suffix(".json")
        meta = {}
        if meta_path.exists():
            try:
                meta = json.loads(meta_path.read_text(encoding="utf-8"))
            except Exception:
                meta = {}
        items.append({
            "name": p.name,
            "size": p.stat().st_size,
            "mtime": datetime.fromtimestamp(p.stat().st_mtime).strftime("%H:%M:%S %d/%m"),
            "meta": meta,
        })
    return items


def _stream_worker(device: str):
    ser = None
    try:
        # 1. Thu ket noi o 115200 va gui lenh 'S' de bat dau stream 460800
        ser = serial.Serial(device, 115200, timeout=0.2, write_timeout=2, exclusive=True)
        ser.reset_input_buffer()
        ser.write(b"S")
        ser.flush()

        started = False
        deadline = time.monotonic() + 3.0
        while time.monotonic() < deadline and not STREAM_REC["stop_flag"].is_set():
            line = ser.readline().strip()
            if b"WM_STREAM_START" in line:
                started = True
                break

        # Chuyen sang 460800 (ke ca truong hop STM32 da o san che do stream tu truoc)
        ser.baudrate = 460800
        ser.reset_input_buffer()
        if not started:
            # Thu gui 'Q' de dong bo lai neu bi kẹt, hoac doc xem co du lieu 460800 khong
            probe = ser.read(256)
            if not probe:
                raise RuntimeError("Khong nhan duoc du lieu tu STM32. Kiem tra day UART PA9/PA10 hoac bam RESET.")

        STREAM_REC["start_time"] = time.monotonic()
        STREAM_REC["message"] = "Dang ghi am truc tiep tu STM32 + WM8978... Bam DUNG khi xong!"
        last_data = time.monotonic()

        while not STREAM_REC["stop_flag"].is_set():
            chunk = ser.read(512)
            if chunk:
                STREAM_REC["pcm"].extend(chunk)
                last_data = time.monotonic()
                STREAM_REC["duration_s"] = round(len(STREAM_REC["pcm"]) / (2.0 * SAMPLE_RATE), 2)

                # Tinh muc VU live de hien thi tren web
                usable = len(chunk) - (len(chunk) % 2)
                if usable >= 2:
                    s = array.array("h")
                    s.frombytes(chunk[:usable])
                    if sys.byteorder != "little":
                        s.byteswap()
                    pk = max(abs(v) for v in s)
                    STREAM_REC["live_level"] = round(min(1.0, pk / 32768.0), 3)
            elif time.monotonic() - last_data > 3.0:
                raise RuntimeError("Mat du lieu tu STM32 giua chung!")

        # Gui 'Q' o 460800 de STM32 thoat stream va tu quay ve 115200 (khong can bam RESET!)
        try:
            ser.write(b"Q")
            ser.flush()
            time.sleep(0.08)
        except Exception:
            pass

    except Exception as e:
        STREAM_REC["error"] = str(e)
        STREAM_REC["message"] = f"LOI: {e}"
    finally:
        if ser:
            try:
                ser.close()
            except Exception:
                pass
        STREAM_REC["live_level"] = 0.0
        STREAM_REC["recording"] = False
        SERIAL_LOCK.release()


def start_unlimited_record(device: str, label: str):
    if not SERIAL_LOCK.acquire(blocking=False):
        raise RuntimeError("Dang ghi am roi!")
    STREAM_REC["pcm"] = bytearray()
    STREAM_REC["stop_flag"].clear()
    STREAM_REC["recording"] = True
    STREAM_REC["duration_s"] = 0.0
    STREAM_REC["live_level"] = 0.0
    STREAM_REC["label"] = label
    STREAM_REC["device"] = device
    STREAM_REC["error"] = None
    STREAM_REC["message"] = f"Dang ket noi {device}..."

    t = threading.Thread(target=_stream_worker, args=(device,), daemon=True)
    STREAM_REC["thread"] = t
    t.start()


def stop_and_save_record():
    if not STREAM_REC["recording"] and not STREAM_REC["pcm"]:
        raise RuntimeError("Chua bat dau ghi am.")

    STREAM_REC["stop_flag"].set()
    t = STREAM_REC.get("thread")
    if t and t.is_alive():
        t.join(timeout=4.0)

    if STREAM_REC["error"] and len(STREAM_REC["pcm"]) < 3200:
        raise RuntimeError(STREAM_REC["error"])

    pcm = bytes(STREAM_REC["pcm"])
    if len(pcm) % 2:
        pcm = pcm[:-1]
    if len(pcm) < 320:
        raise RuntimeError("Khong thu duoc du lieu am thanh nao (0 byte).")

    ts = datetime.now().strftime("%Y%m%d_%H%M%S")
    safe_label = re.sub(r"[^a-zA-Z0-9_-]+", "_", STREAM_REC["label"].strip())[:24]
    fname = f"rec_{ts}_{safe_label}.wav" if safe_label else f"rec_{ts}.wav"
    wav_path = REC_DIR / fname

    with wave.open(str(wav_path), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        wf.writeframes(pcm)

    stats = analyze_pcm(pcm, SAMPLE_RATE)
    stats["label"] = STREAM_REC["label"].strip()
    wav_path.with_suffix(".json").write_text(json.dumps(stats, ensure_ascii=False), encoding="utf-8")

    STREAM_REC["last_file"] = fname
    STREAM_REC["message"] = (
        f"Da luu {fname} ({stats['duration_s']}s | Noise: {stats['noise_dbfs']} dBFS | "
        f"Peak: {stats['peak_dbfs']} dBFS | SNR: {stats['snr_db']} dB)"
    )
    return {"file": fname, "stats": stats, "message": STREAM_REC["message"]}


def read_serial_sample(device: str, seconds: float = 1.5):
    if not SERIAL_LOCK.acquire(blocking=False):
        return ["(Dang ban ghi am...)"]
    lines = []
    try:
        with serial.Serial(device, 115200, timeout=0.3, exclusive=True) as ser:
            t0 = time.monotonic()
            while time.monotonic() - t0 < seconds:
                raw = ser.readline()
                if raw:
                    txt = raw.decode("utf-8", errors="replace").strip()
                    if txt:
                        lines.append(txt)
    except Exception as e:
        lines.append(f"[LOI] {e}")
    finally:
        SERIAL_LOCK.release()
    return lines


HTML_PAGE = r"""<!DOCTYPE html>
<html lang="vi">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>VietCast AI — WM8978 Audio Recorder</title>
<style>
  :root {
    --bg: #0f172a; --card: #1e293b; --border: #334155;
    --text: #f1f5f9; --muted: #94a3b8;
    --accent: #38bdf8; --red: #ef4444; --green: #22c55e; --amber: #f59e0b;
  }
  * { box-sizing: border-box; font-family: system-ui, -apple-system, sans-serif; }
  body { margin: 0; background: var(--bg); color: var(--text); padding: 20px; }
  .wrap { max-width: 920px; margin: 0 auto; display: flex; flex-direction: column; gap: 16px; }
  header { display: flex; justify-content: space-between; align-items: center; flex-wrap: wrap; gap: 10px; }
  h1 { margin: 0; font-size: 1.35rem; display: flex; align-items: center; gap: 8px; }
  .badge { background: #0284c7; font-size: 0.75rem; padding: 3px 8px; border-radius: 999px; }
  .card { background: var(--card); border: 1px solid var(--border); border-radius: 12px; padding: 16px; }
  .row { display: flex; gap: 10px; flex-wrap: wrap; align-items: center; }
  select, input[type=text] {
    background: #0f172a; color: var(--text); border: 1px solid var(--border);
    border-radius: 8px; padding: 9px 12px; font-size: 0.92rem;
  }
  button {
    border: none; border-radius: 8px; padding: 10px 16px; font-weight: 600;
    cursor: pointer; font-size: 0.92rem; transition: 0.15s;
  }
  button:disabled { opacity: 0.45; cursor: not-allowed; }
  .btn-rec { background: var(--red); color: #fff; font-size: 1rem; padding: 11px 22px; }
  .btn-rec:hover:not(:disabled) { background: #dc2626; }
  .btn-stop { background: var(--amber); color: #0f172a; font-size: 1rem; padding: 11px 22px; }
  .btn-stop:hover:not(:disabled) { background: #d97706; }
  .btn-sec { background: #334155; color: var(--text); }
  .btn-sec:hover:not(:disabled) { background: #475569; }
  .btn-del { background: transparent; color: #f87171; padding: 5px 8px; font-size: 0.85rem; }
  .live-bar {
    display: flex; align-items: center; gap: 14px; margin-top: 12px;
    background: #0b1220; border: 1px solid var(--border); border-radius: 8px; padding: 10px 14px;
  }
  .timer { font-family: monospace; font-size: 1.35rem; font-weight: 700; color: var(--red); min-width: 82px; }
  .vu-wrap { flex: 1; height: 14px; background: #1e293b; border-radius: 999px; overflow: hidden; }
  .vu-fill { height: 100%; width: 0%; background: linear-gradient(90deg, var(--green), var(--amber), var(--red)); transition: width 0.08s; }
  .status { margin-top: 10px; font-size: 0.9rem; color: var(--muted); }
  .status.ok { color: var(--green); }
  .status.err { color: #f87171; }
  canvas { width: 100%; height: 140px; background: #0b1220; border-radius: 8px; border: 1px solid var(--border); display: block; }
  .metrics { display: grid; grid-template-columns: repeat(auto-fit, minmax(140px, 1fr)); gap: 10px; margin: 12px 0; }
  .metric { background: #0f172a; border: 1px solid var(--border); border-radius: 8px; padding: 10px; }
  .metric .k { font-size: 0.75rem; color: var(--muted); }
  .metric .v { font-size: 1.15rem; font-weight: 700; margin-top: 2px; }
  audio { width: 100%; margin-top: 8px; }
  .gain-row { display: flex; align-items: center; gap: 12px; margin-top: 10px; font-size: 0.9rem; }
  .list { display: flex; flex-direction: column; gap: 8px; max-height: 280px; overflow-y: auto; }
  .item {
    display: flex; justify-content: space-between; align-items: center; gap: 10px;
    background: #0f172a; border: 1px solid var(--border); border-radius: 8px; padding: 10px 12px;
    cursor: pointer;
  }
  .item.active { border-color: var(--accent); background: #16243d; }
  .item .meta { font-size: 0.8rem; color: var(--muted); margin-top: 2px; }
  pre { background: #0b1220; border: 1px solid var(--border); border-radius: 8px; padding: 10px;
        font-size: 0.82rem; color: #86efac; max-height: 120px; overflow-y: auto; margin: 8px 0 0; }
</style>
</head>
<body>
<div class="wrap">
  <header>
    <h1>🎙️ VietCast AI — WM8978 Audio Recorder <span class="badge">Ghi không giới hạn</span></h1>
    <div class="row">
      <select id="portSelect"></select>
      <button class="btn-sec" onclick="loadPorts()">↻ Quét cổng</button>
      <button class="btn-sec" onclick="readLog()">📡 Log STM32</button>
    </div>
  </header>

  <div class="card">
    <div class="row">
      <input id="labelInput" type="text" placeholder="Nhãn ghi chú (vd: hat_thu_1, noisegate...)" style="flex:1; min-width:200px;">
      <button id="recBtn" class="btn-rec" onclick="startRecord()">🔴 Bắt đầu ghi</button>
      <button id="stopBtn" class="btn-stop" onclick="stopRecord()" style="display:none;">⏹ Dừng & Lưu WAV</button>
    </div>
    <div id="liveBar" class="live-bar" style="display:none;">
      <div id="timerText" class="timer">00:00.0</div>
      <div class="vu-wrap"><div id="vuFill" class="vu-fill"></div></div>
      <span style="font-size:0.82rem; color:var(--muted);">LIVE MIC</span>
    </div>
    <div id="statusText" class="status">Sẵn sàng. Bấm "🔴 Bắt đầu ghi", hát/nói bao lâu tùy thích rồi bấm "⏹ Dừng & Lưu WAV".</div>
    <pre id="logBox" style="display:none;"></pre>
  </div>

  <div class="card" id="playerCard" style="display:none;">
    <div class="row" style="justify-content:space-between; margin-bottom:8px;">
      <strong id="curTitle">—</strong>
      <a id="dlLink" href="#" download style="color:var(--accent); font-size:0.88rem;">⬇ Tải file .WAV</a>
    </div>
    <canvas id="waveCanvas" width="880" height="140"></canvas>
    <div class="metrics">
      <div class="metric"><div class="k">Thời lượng</div><div class="v" id="mDur">—</div></div>
      <div class="metric"><div class="k">Nhiễu nền (Noise)</div><div class="v" id="mNoise">—</div></div>
      <div class="metric"><div class="k">Giọng nói (Voice)</div><div class="v" id="mVoice">—</div></div>
      <div class="metric"><div class="k">Đỉnh (Peak)</div><div class="v" id="mPeak">—</div></div>
      <div class="metric"><div class="k">Tỷ số SNR</div><div class="v" id="mSnr">—</div></div>
      <div class="metric"><div class="k">Mẫu vỡ (Clip)</div><div class="v" id="mClip">—</div></div>
    </div>
    <audio id="audioEl" controls crossorigin="anonymous"></audio>
    <div class="gain-row">
      <span>🔊 Kích âm lượng nghe thử:</span>
      <input id="gainSlider" type="range" min="1" max="8" step="0.5" value="1" oninput="updateGain()">
      <strong id="gainVal">1.0×</strong>
    </div>
  </div>

  <div class="card">
    <div class="row" style="justify-content:space-between; margin-bottom:10px;">
      <strong>📂 Lịch sử các lần ghi âm (bấm để nghe & so sánh)</strong>
      <span id="countText" style="color:var(--muted); font-size:0.85rem;">0 file</span>
    </div>
    <div id="recList" class="list"></div>
  </div>
</div>

<script>
let recordings = [];
let activeName = null;
let poller = null;
let audioCtx = null, gainNode = null, srcNode = null;

function initWebAudio() {
  if (audioCtx) return;
  const el = document.getElementById('audioEl');
  audioCtx = new (window.AudioContext || window.webkitAudioContext)();
  srcNode = audioCtx.createMediaElementSource(el);
  gainNode = audioCtx.createGain();
  gainNode.gain.value = parseFloat(document.getElementById('gainSlider').value);
  srcNode.connect(gainNode);
  gainNode.connect(audioCtx.destination);
}

function updateGain() {
  const v = parseFloat(document.getElementById('gainSlider').value);
  document.getElementById('gainVal').textContent = v.toFixed(1) + '×';
  if (gainNode) gainNode.gain.value = v;
}

document.getElementById('audioEl').addEventListener('play', () => {
  initWebAudio();
  if (audioCtx && audioCtx.state === 'suspended') audioCtx.resume();
});

function fmtTime(sec) {
  const m = Math.floor(sec / 60);
  const s = (sec % 60).toFixed(1).padStart(4, '0');
  return String(m).padStart(2, '0') + ':' + s;
}

async function loadPorts() {
  const res = await fetch('/api/ports');
  const data = await res.json();
  const sel = document.getElementById('portSelect');
  sel.innerHTML = '';
  if (!data.ports.length) {
    sel.innerHTML = '<option value="">(Không tìm thấy USB-UART)</option>';
    return;
  }
  for (const p of data.ports) {
    const opt = document.createElement('option');
    opt.value = p.device;
    opt.textContent = `${p.device} (${p.desc})`;
    sel.appendChild(opt);
  }
}

async function loadRecordings(selectName = null) {
  const res = await fetch('/api/recordings');
  const data = await res.json();
  recordings = data.items || [];
  document.getElementById('countText').textContent = `${recordings.length} file`;
  const list = document.getElementById('recList');
  list.innerHTML = '';
  if (!recordings.length) {
    list.innerHTML = '<div style="color:var(--muted); font-size:0.9rem;">Chưa có bản ghi nào. Bấm "🔴 Bắt đầu ghi" để test!</div>';
    return;
  }
  for (const it of recordings) {
    const div = document.createElement('div');
    div.className = 'item' + (it.name === (selectName || activeName) ? ' active' : '');
    const m = it.meta || {};
    const stats = m.snr_db !== undefined
      ? `${m.duration_s}s · Noise: ${m.noise_dbfs} dBFS · Peak: ${m.peak_dbfs} dBFS · SNR: ${m.snr_db} dB`
      : `${(it.size/1024).toFixed(1)} KB`;
    div.innerHTML = `
      <div>
        <div><strong>${it.name}</strong></div>
        <div class="meta">${it.mtime} · ${stats}</div>
      </div>
      <button class="btn-del" onclick="delRec(event, '${it.name}')">✕ Xóa</button>
    `;
    div.onclick = () => selectRecording(it.name, false);
    list.appendChild(div);
  }
  if (selectName) selectRecording(selectName, true);
}

function drawWaveform(wf) {
  const c = document.getElementById('waveCanvas');
  const ctx = c.getContext('2d');
  const W = c.width, H = c.height, mid = H / 2;
  ctx.clearRect(0, 0, W, H);
  ctx.strokeStyle = '#1e293b';
  ctx.beginPath(); ctx.moveTo(0, mid); ctx.lineTo(W, mid); ctx.stroke();
  if (!wf || !wf.length) return;
  const barW = W / wf.length;
  for (let i = 0; i < wf.length; i++) {
    const [mn, mx] = wf[i];
    const y1 = mid - mx * (H * 0.46);
    const y2 = mid - mn * (H * 0.46);
    const amp = Math.max(Math.abs(mn), Math.abs(mx));
    ctx.fillStyle = amp > 0.95 ? '#ef4444' : (amp > 0.05 ? '#38bdf8' : '#475569');
    ctx.fillRect(i * barW, y1, Math.max(1.5, barW - 0.5), Math.max(2, y2 - y1));
  }
}

function selectRecording(name, autoPlay) {
  const it = recordings.find(x => x.name === name);
  if (!it) return;
  activeName = name;
  document.getElementById('playerCard').style.display = 'block';
  document.getElementById('curTitle').textContent = it.name;
  const url = '/recordings/' + encodeURIComponent(it.name) + '?t=' + Date.now();
  document.getElementById('dlLink').href = url;
  const el = document.getElementById('audioEl');
  el.src = url;
  const m = it.meta || {};
  document.getElementById('mDur').textContent = m.duration_s !== undefined ? m.duration_s + ' s' : '—';
  document.getElementById('mNoise').textContent = m.noise_dbfs !== undefined ? m.noise_dbfs + ' dBFS' : '—';
  document.getElementById('mVoice').textContent = m.voice_dbfs !== undefined ? m.voice_dbfs + ' dBFS' : '—';
  document.getElementById('mPeak').textContent = m.peak_dbfs !== undefined ? m.peak_dbfs + ' dBFS' : '—';
  document.getElementById('mSnr').textContent = m.snr_db !== undefined ? m.snr_db + ' dB' : '—';
  document.getElementById('mClip').textContent = m.clips !== undefined ? m.clips : '—';
  drawWaveform(m.waveform || []);
  document.querySelectorAll('.item').forEach(elItem => {
    elItem.classList.toggle('active', elItem.querySelector('strong').textContent === name);
  });
  if (autoPlay) el.play().catch(() => {});
}

async function startRecord() {
  const port = document.getElementById('portSelect').value;
  if (!port) { alert('Chưa có cổng USB-UART!'); return; }
  const label = document.getElementById('labelInput').value;
  const st = document.getElementById('statusText');
  st.className = 'status';
  st.textContent = 'Đang kết nối STM32...';

  const res = await fetch('/api/record/start', {
    method: 'POST',
    headers: {'Content-Type': 'application/json'},
    body: JSON.stringify({port, label})
  });
  const data = await res.json();
  if (!res.ok) {
    st.className = 'status err';
    st.textContent = '❌ ' + (data.error || 'Không bắt đầu được');
    return;
  }

  document.getElementById('recBtn').style.display = 'none';
  document.getElementById('stopBtn').style.display = 'inline-block';
  document.getElementById('liveBar').style.display = 'flex';
  document.getElementById('timerText').textContent = '00:00.0';
  document.getElementById('vuFill').style.width = '0%';

  poller = setInterval(async () => {
    try {
      const r = await fetch('/api/status');
      const s = await r.json();
      document.getElementById('timerText').textContent = fmtTime(s.duration_s || 0);
      document.getElementById('vuFill').style.width = Math.round((s.live_level || 0) * 100) + '%';
      st.textContent = s.message;
      if (s.error && !s.recording) {
        clearInterval(poller);
        document.getElementById('recBtn').style.display = 'inline-block';
        document.getElementById('stopBtn').style.display = 'none';
        document.getElementById('liveBar').style.display = 'none';
        st.className = 'status err';
        st.textContent = '❌ ' + s.error;
      }
    } catch (_) {}
  }, 150);
}

async function stopRecord() {
  if (poller) { clearInterval(poller); poller = null; }
  const stopBtn = document.getElementById('stopBtn');
  stopBtn.disabled = true;
  const st = document.getElementById('statusText');
  st.textContent = 'Đang dừng và lưu file WAV...';

  try {
    const res = await fetch('/api/record/stop', {method: 'POST'});
    const data = await res.json();
    if (!res.ok) {
      st.className = 'status err';
      st.textContent = '❌ ' + (data.error || 'Lỗi lưu file');
    } else {
      st.className = 'status ok';
      st.textContent = '✅ ' + data.message;
      await loadRecordings(data.file);
    }
  } finally {
    stopBtn.disabled = false;
    stopBtn.style.display = 'none';
    document.getElementById('recBtn').style.display = 'inline-block';
    document.getElementById('liveBar').style.display = 'none';
  }
}

async function delRec(ev, name) {
  ev.stopPropagation();
  await fetch('/api/recordings/' + encodeURIComponent(name), {method: 'DELETE'});
  if (activeName === name) {
    activeName = null;
    document.getElementById('playerCard').style.display = 'none';
  }
  await loadRecordings();
}

async function readLog() {
  const port = document.getElementById('portSelect').value;
  if (!port) return;
  const box = document.getElementById('logBox');
  box.style.display = 'block';
  box.textContent = 'Đang đọc 1.5 giây log từ STM32...';
  const res = await fetch('/api/log?port=' + encodeURIComponent(port));
  const data = await res.json();
  box.textContent = (data.lines && data.lines.length) ? data.lines.join('\n') : '(Không nhận được log ở 115200)';
}

loadPorts();
loadRecordings();
</script>
</body>
</html>
"""


class Handler(BaseHTTPRequestHandler):
    def log_message(self, fmt, *args):
        pass

    def send_json(self, code, obj):
        body = json.dumps(obj, ensure_ascii=False).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        parsed = urllib.parse.urlparse(self.path)
        if parsed.path == "/":
            body = HTML_PAGE.encode("utf-8")
            self.send_response(HTTPStatus.OK)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        elif parsed.path == "/api/ports":
            self.send_json(HTTPStatus.OK, {"ports": list_serial_ports()})
        elif parsed.path == "/api/status":
            self.send_json(HTTPStatus.OK, {
                "recording": STREAM_REC["recording"],
                "duration_s": STREAM_REC["duration_s"],
                "live_level": STREAM_REC["live_level"],
                "error": STREAM_REC["error"],
                "message": STREAM_REC["message"],
            })
        elif parsed.path == "/api/recordings":
            self.send_json(HTTPStatus.OK, {"items": list_recordings()})
        elif parsed.path == "/api/log":
            qs = urllib.parse.parse_qs(parsed.query)
            dev = (qs.get("port") or [""])[0]
            self.send_json(HTTPStatus.OK, {"lines": read_serial_sample(dev)})
        elif parsed.path.startswith("/recordings/"):
            fname = os.path.basename(urllib.parse.unquote(parsed.path[len("/recordings/"):]))
            fpath = REC_DIR / fname
            if not fpath.exists() or fpath.suffix != ".wav":
                self.send_error(HTTPStatus.NOT_FOUND)
                return
            data = fpath.read_bytes()
            self.send_response(HTTPStatus.OK)
            self.send_header("Content-Type", "audio/wav")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)
        else:
            self.send_error(HTTPStatus.NOT_FOUND)

    def do_POST(self):
        length = int(self.headers.get("Content-Length", "0"))
        raw = self.rfile.read(length) if length > 0 else b"{}"
        if self.path == "/api/record/start":
            try:
                body = json.loads(raw.decode("utf-8"))
                port = body.get("port", "")
                label = body.get("label", "")
                if not port:
                    raise RuntimeError("Chua chon cong USB-UART.")
                start_unlimited_record(port, label)
                self.send_json(HTTPStatus.OK, {"status": "started"})
            except Exception as e:
                self.send_json(HTTPStatus.BAD_REQUEST, {"error": str(e)})
        elif self.path == "/api/record/stop":
            try:
                res = stop_and_save_record()
                self.send_json(HTTPStatus.OK, res)
            except Exception as e:
                self.send_json(HTTPStatus.BAD_REQUEST, {"error": str(e)})
        else:
            self.send_error(HTTPStatus.NOT_FOUND)

    def do_DELETE(self):
        if self.path.startswith("/api/recordings/"):
            fname = os.path.basename(urllib.parse.unquote(self.path[len("/api/recordings/"):]))
            fpath = REC_DIR / fname
            if fpath.exists():
                fpath.unlink()
            mpath = fpath.with_suffix(".json")
            if mpath.exists():
                mpath.unlink()
            self.send_json(HTTPStatus.OK, {"deleted": fname})
        else:
            self.send_error(HTTPStatus.NOT_FOUND)


def main():
    server = ThreadingHTTPServer((HOST, PORT), Handler)
    url = f"http://{HOST}:{PORT}"
    print("========================================================", flush=True)
    print("  VietCast AI - WM8978 Unlimited Audio Recorder", flush=True)
    print(f"  Mo trinh duyet tai: {url}", flush=True)
    print(f"  Thu muc luu WAV:    {REC_DIR}", flush=True)
    print("========================================================", flush=True)
    if "--no-browser" not in sys.argv:
        threading.Timer(0.6, lambda: webbrowser.open(url)).start()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nDa dung server.")


if __name__ == "__main__":
    main()
