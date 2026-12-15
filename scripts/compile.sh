#!/usr/bin/env bash
# Compile only (objects, no link). Usage: compile.sh [OPT=-O2]
source "$(dirname "$0")/common.sh"; need arm-none-eabi-gcc
make -C "$ROOT" -j"$JOBS" objs "$@"
