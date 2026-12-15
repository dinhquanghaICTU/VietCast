#!/usr/bin/env bash
# Clean build + flash, everything logged to agent/logs/<timestamp>_flash_build.log
source "$(dirname "$0")/common.sh"
LOG="$LOG_DIR/$(date +%Y%m%d_%H%M%S)_flash_build.log"
{
  echo "=== $(date -Is) | git: $(git -C "$ROOT" rev-parse --short HEAD 2>/dev/null || echo n/a) | PROBE=$PROBE ==="
  "$ROOT/scripts/clean.sh" && "$ROOT/scripts/build.sh" && "$ROOT/scripts/flash.sh"
  rc=$?
  echo "=== exit code: $rc ==="
  exit $rc
} 2>&1 | tee "$LOG"
rc=${PIPESTATUS[0]}
ln -sf "$(basename "$LOG")" "$LOG_DIR/latest.log"
exit $rc
