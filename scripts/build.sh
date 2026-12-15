#!/usr/bin/env bash
# Compile + link -> build/firmware.{elf,hex,bin}. Usage: build.sh [OPT=-O2]
source "$(dirname "$0")/common.sh"; need arm-none-eabi-gcc
make -C "$ROOT" -j"$JOBS" all "$@"
