#!/usr/bin/env bash
# Erase (delete) the whole chip flash.
source "$(dirname "$0")/common.sh"
case "$PROBE" in
  stlink)  need st-flash; st-flash erase ;;
  openocd) need openocd; openocd "${OPENOCD_CFG[@]}" -c "init; reset halt; stm32f4x mass_erase 0; exit" ;;
  dfu)     die "mass erase not supported via dfu; use PROBE=stlink|openocd" ;;
  *) die "unknown PROBE=$PROBE" ;;
esac
