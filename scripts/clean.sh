#!/usr/bin/env bash
# Remove build artifacts.
source "$(dirname "$0")/common.sh"
make -C "$ROOT" clean && echo "cleaned $BUILD_DIR"
