#!/usr/bin/env bash
# Shared config. Override via env: PROBE=openocd|stlink|dfu  JOBS=n
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT/build"
ELF="$BUILD_DIR/firmware.elf"
BIN="$BUILD_DIR/firmware.bin"
LOG_DIR="$ROOT/agent/logs"
FLASH_ADDR=0x08000000
PROBE="${PROBE:-stlink}"
JOBS="${JOBS:-$(nproc)}"
OPENOCD_CFG=(-f interface/stlink.cfg -f target/stm32f4x.cfg)
mkdir -p "$LOG_DIR"
die() { echo "ERROR: $*" >&2; exit 1; }
need() { command -v "$1" >/dev/null || die "missing tool: $1"; }
