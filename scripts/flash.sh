#!/usr/bin/env bash
# Flash build/firmware (no build). PROBE=stlink (st-flash) | openocd | dfu (USB, hold BOOT0 + reset)
source "$(dirname "$0")/common.sh"
[ -f "$BIN" ] || die "no firmware, run scripts/build.sh first"
case "$PROBE" in
  stlink)  need st-flash; st-flash --reset write "$BIN" $FLASH_ADDR ;;
  openocd) need openocd; openocd "${OPENOCD_CFG[@]}" -c "program $ELF verify reset exit" ;;
  dfu)     need dfu-util; dfu-util -a 0 -s ${FLASH_ADDR}:leave -D "$BIN" ;;
  *) die "unknown PROBE=$PROBE" ;;
esac
