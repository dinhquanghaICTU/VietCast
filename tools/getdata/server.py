#!/usr/bin/env python3
"""
VietCast AI — Voice Dataset Collector Server (Zero-dependency Python 3.8+ stdlib)
- SQLite DB: data/recordings.db
- WAV storage: data/wav/<label>/<filename>.wav (16 kHz, 16-bit, Mono PCM)
- Responsive Web UI: static/index.html
- Native HTTPS support via --cert and --key
"""

import argparse
import csv
import datetime
import io
import json
import mimetypes
import os
import re
import sqlite3
import ssl
import struct
import unicodedata
import urllib.parse
import zipfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
STATIC_DIR = os.path.join(BASE_DIR, "static")
DATA_DIR = os.path.join(BASE_DIR, "data")
WAV_DIR = os.path.join(DATA_DIR, "wav")
DB_PATH = os.path.join(DATA_DIR, "recordings.db")

ALLOWED_LABELS = {"hey_vietcast", "unknown", "noise"}
MAX_UPLOAD_BYTES = 15 * 1024 * 1024  # 15 MB max per clip


def init_storage():
    os.makedirs(WAV_DIR, exist_ok=True)
    for lbl in ALLOWED_LABELS:
        os.makedirs(os.path.join(WAV_DIR, lbl), exist_ok=True)

    conn = sqlite3.connect(DB_PATH)
    conn.execute(
        """
        CREATE TABLE IF NOT EXISTS recordings (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            speaker_name TEXT NOT NULL,
            gender TEXT DEFAULT '',
            region TEXT DEFAULT '',
            label TEXT NOT NULL,
            scenario TEXT DEFAULT '',
            filename TEXT NOT NULL,
            duration_sec REAL DEFAULT 0,
            sample_rate INTEGER DEFAULT 16000,
            file_size INTEGER DEFAULT 0,
            user_agent TEXT DEFAULT '',
            created_at TEXT NOT NULL
        )
        """
    )
    conn.commit()
    conn.close()


def slugify(text: str, default: str = "user") -> str:
    text = text.replace("đ", "d").replace("Đ", "D")
    text = unicodedata.normalize("NFKD", text).encode("ascii", "ignore").decode("ascii")
    text = re.sub(r"[^a-zA-Z0-9]+", "_", text).strip("_").lower()
    return (text[:24] or default)


def parse_wav_info(raw: bytes):
    if len(raw) < 44 or raw[0:4] != b"RIFF" or raw[8:12] != b"WAVE":
        return None
    sample_rate = struct.unpack_from("<I", raw, 24)[0]
    byte_rate = struct.unpack_from("<I", raw, 28)[0]
    data_size = len(raw) - 44
    duration = round(data_size / byte_rate, 2) if byte_rate > 0 else 0.0
    return sample_rate, duration


class CollectorHandler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, fmt, *args):
        ts = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        print(f"[{ts}] {self.address_string()} - {fmt % args}", flush=True)

    def send_json(self, obj, status=200):
        body = json.dumps(obj, ensure_ascii=False).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def send_file(self, path, content_type=None, download_name=None):
        if not os.path.isfile(path):
            self.send_json({"error": "Not found"}, 404)
            return
        with open(path, "rb") as f:
            data = f.read()
        ctype = content_type or mimetypes.guess_type(path)[0] or "application/octet-stream"
        self.send_response(200)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Accept-Ranges", "bytes")
        if download_name:
            self.send_header("Content-Disposition", f'attachment; filename="{download_name}"')
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        parsed = urllib.parse.urlparse(self.path)
        path = parsed.path

        if path == "/" or path == "/index.html":
            return self.send_file(os.path.join(STATIC_DIR, "index.html"), "text/html; charset=utf-8")

        if path.startswith("/static/"):
            rel = os.path.normpath(path[len("/static/"):]).lstrip("/")
            if ".." in rel:
                return self.send_json({"error": "Forbidden"}, 403)
            return self.send_file(os.path.join(STATIC_DIR, rel))

        if path == "/api/stats":
            return self.handle_stats()

        if path == "/api/recordings":
            return self.handle_list_recordings()

        if path.startswith("/api/wav/"):
            parts = path[len("/api/wav/"):].split("/")
            if len(parts) == 2 and parts[0] in ALLOWED_LABELS:
                safe_name = os.path.basename(parts[1])
                return self.send_file(os.path.join(WAV_DIR, parts[0], safe_name), "audio/wav")
            return self.send_json({"error": "Invalid wav path"}, 400)

        if path == "/api/export.zip":
            return self.handle_export_zip()

        self.send_json({"error": "Not found"}, 404)

    def do_POST(self):
        parsed = urllib.parse.urlparse(self.path)
        if parsed.path == "/api/upload":
            return self.handle_upload(urllib.parse.parse_qs(parsed.query))
        self.send_json({"error": "Not found"}, 404)

    def do_DELETE(self):
        parsed = urllib.parse.urlparse(self.path)
        if parsed.path.startswith("/api/recordings/"):
            rec_id = parsed.path[len("/api/recordings/"):]
            if rec_id.isdigit():
                return self.handle_delete_recording(int(rec_id))
        self.send_json({"error": "Invalid ID"}, 400)

    def handle_upload(self, qs):
        try:
            length = int(self.headers.get("Content-Length", "0"))
        except ValueError:
            return self.send_json({"error": "Invalid Content-Length"}, 400)

        if length <= 44 or length > MAX_UPLOAD_BYTES:
            return self.send_json({"error": "File size invalid (44B - 15MB)"}, 400)

        raw = self.rfile.read(length)
        wav_info = parse_wav_info(raw)
        if not wav_info:
            return self.send_json({"error": "Invalid WAV header"}, 400)
        sample_rate, duration_sec = wav_info

        label = (qs.get("label", [""])[0]).strip().lower()
        if label not in ALLOWED_LABELS:
            return self.send_json({"error": f"Invalid label: {label}"}, 400)

        speaker = (qs.get("speaker", ["anonymous"])[0]).strip()[:60] or "anonymous"
        gender = (qs.get("gender", [""])[0]).strip()[:16]
        region = (qs.get("region", [""])[0]).strip()[:24]
        scenario = (qs.get("scenario", ["clip"])[0]).strip()[:32]

        ts = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
        fname = f"{label}_{slugify(speaker)}_{slugify(scenario, 'clip')}_{ts}.wav"
        dest = os.path.join(WAV_DIR, label, fname)

        with open(dest, "wb") as f:
            f.write(raw)

        now_iso = datetime.datetime.now().isoformat(timespec="seconds")
        ua = (self.headers.get("User-Agent", "") or "")[:180]

        conn = sqlite3.connect(DB_PATH)
        cur = conn.cursor()
        cur.execute(
            """
            INSERT INTO recordings
            (speaker_name, gender, region, label, scenario, filename, duration_sec, sample_rate, file_size, user_agent, created_at)
            VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
            """,
            (speaker, gender, region, label, scenario, fname, duration_sec, sample_rate, len(raw), ua, now_iso),
        )
        rec_id = cur.lastrowid
        conn.commit()
        conn.close()

        self.send_json(
            {
                "ok": True,
                "id": rec_id,
                "label": label,
                "filename": fname,
                "duration_sec": duration_sec,
                "sample_rate": sample_rate,
                "file_size": len(raw),
            },
            201,
        )

    def handle_stats(self):
        conn = sqlite3.connect(DB_PATH)
        cur = conn.cursor()
        counts = {lbl: 0 for lbl in ALLOWED_LABELS}
        durations = {lbl: 0.0 for lbl in ALLOWED_LABELS}
        for lbl, cnt, dur in cur.execute(
            "SELECT label, COUNT(*), COALESCE(SUM(duration_sec), 0) FROM recordings GROUP BY label"
        ):
            if lbl in counts:
                counts[lbl] = cnt
                durations[lbl] = round(dur, 1)

        speakers = cur.execute("SELECT COUNT(DISTINCT LOWER(speaker_name)) FROM recordings").fetchone()[0]
        total = sum(counts.values())
        conn.close()

        self.send_json(
            {
                "total_files": total,
                "unique_speakers": speakers,
                "counts": counts,
                "durations": durations,
                "targets": {"hey_vietcast": 40, "unknown": 20, "noise": 10},
            }
        )

    def handle_list_recordings(self):
        conn = sqlite3.connect(DB_PATH)
        conn.row_factory = sqlite3.Row
        rows = [
            dict(r)
            for r in conn.execute(
                "SELECT id, speaker_name, gender, region, label, scenario, filename, duration_sec, sample_rate, file_size, created_at "
                "FROM recordings ORDER BY id DESC LIMIT 300"
            )
        ]
        conn.close()
        self.send_json({"recordings": rows})

    def handle_delete_recording(self, rec_id: int):
        conn = sqlite3.connect(DB_PATH)
        row = conn.execute("SELECT label, filename FROM recordings WHERE id = ?", (rec_id,)).fetchone()
        if not row:
            conn.close()
            return self.send_json({"error": "Not found"}, 404)
        lbl, fname = row
        conn.execute("DELETE FROM recordings WHERE id = ?", (rec_id,))
        conn.commit()
        conn.close()

        fpath = os.path.join(WAV_DIR, lbl, os.path.basename(fname))
        if os.path.isfile(fpath):
            os.remove(fpath)
        self.send_json({"ok": True, "deleted_id": rec_id})

    def handle_export_zip(self):
        conn = sqlite3.connect(DB_PATH)
        conn.row_factory = sqlite3.Row
        rows = [dict(r) for r in conn.execute("SELECT * FROM recordings ORDER BY id ASC")]
        conn.close()

        buf = io.BytesIO()
        with zipfile.ZipFile(buf, "w", zipfile.ZIP_DEFLATED) as zf:
            csv_io = io.StringIO()
            writer = csv.writer(csv_io)
            writer.writerow(
                ["id", "speaker_name", "gender", "region", "label", "scenario", "path", "duration_sec", "sample_rate", "created_at"]
            )
            for r in rows:
                rel_path = f"{r['label']}/{r['filename']}"
                fpath = os.path.join(WAV_DIR, r["label"], r["filename"])
                if os.path.isfile(fpath):
                    zf.write(fpath, arcname=rel_path)
                    writer.writerow(
                        [
                            r["id"], r["speaker_name"], r["gender"], r["region"],
                            r["label"], r["scenario"], rel_path, r["duration_sec"],
                            r["sample_rate"], r["created_at"],
                        ]
                    )
            zf.writestr("manifest.csv", csv_io.getvalue().encode("utf-8-sig"))

        data = buf.getvalue()
        ts = datetime.datetime.now().strftime("%Y%m%d_%H%M")
        self.send_response(200)
        self.send_header("Content-Type", "application/zip")
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Content-Disposition", f'attachment; filename="vietcast_dataset_{ts}.zip"')
        self.end_headers()
        self.wfile.write(data)


class SSLThreadingHTTPServer(ThreadingHTTPServer):
    request_queue_size = 64
    daemon_threads = True
    allow_reuse_address = True

    def __init__(self, server_address, handler_class, ssl_ctx=None):
        self.ssl_ctx = ssl_ctx
        super().__init__(server_address, handler_class)

    def process_request_thread(self, request, client_address):
        try:
            request.settimeout(15.0)
            if self.ssl_ctx is not None:
                request = self.ssl_ctx.wrap_socket(request, server_side=True)
                request.settimeout(30.0)
            self.finish_request(request, client_address)
        except (ssl.SSLError, OSError):
            pass
        except Exception:
            self.handle_error(request, client_address)
        finally:
            self.shutdown_request(request)


def main():
    parser = argparse.ArgumentParser(description="VietCast AI Voice Dataset Collector")
    parser.add_argument("--host", default="0.0.0.0")
    parser.add_argument("--port", type=int, default=8090)
    parser.add_argument("--cert", default="", help="TLS certificate (fullchain.pem)")
    parser.add_argument("--key", default="", help="TLS private key (privkey.pem)")
    args = parser.parse_args()

    init_storage()
    ssl_ctx = None
    proto = "http"
    if args.cert and args.key:
        ssl_ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        ssl_ctx.load_cert_chain(certfile=args.cert, keyfile=args.key)
        proto = "https"

    httpd = SSLThreadingHTTPServer((args.host, args.port), CollectorHandler, ssl_ctx=ssl_ctx)
    print(f">>> VietCast AI Collector running at {proto}://{args.host}:{args.port}", flush=True)
    httpd.serve_forever()


if __name__ == "__main__":
    main()
