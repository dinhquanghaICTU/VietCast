#!/usr/bin/env bash
# ==============================================================================
# Quản lý biên dịch / nạp firmware STM32F411CEU6 Black Pill (StdPeriph + FreeRTOS)
# Dùng: ./scripts/run.sh [lệnh]   (không tham số = menu tương tác)
# ==============================================================================
RED='\033[0;31m'; GREEN='\033[0;32m'; YELLOW='\033[1;33m'; CYAN='\033[0;36m'; BOLD='\033[1m'; NC='\033[0m'

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$PROJECT_DIR" || exit 1

TARGET="firmware"
ELF_FILE="build/${TARGET}.elf"
BIN_FILE="build/${TARGET}.bin"
FLASH_ADDR=0x08000000
DEFAULT_BAUD=115200
LOG_DIR="$PROJECT_DIR/agent/logs"
FLASH_KB=512; RAM_KB=128
OPENOCD_CFG=(-f interface/stlink.cfg -f target/stm32f4x.cfg)
mkdir -p "$LOG_DIR"

find_serial_port() { ls /dev/ttyUSB* /dev/ttyACM* 2>/dev/null | head -n1; }

show_memory_usage() {
    [ -f "$ELF_FILE" ] || { echo -e "${RED}❌ Chưa có $ELF_FILE. Hãy build trước!${NC}"; return 1; }
    echo -e "${CYAN}${BOLD}📊 [BỘ NHỚ] STM32F411CEU6:${NC}"
    arm-none-eabi-size "$ELF_FILE"
    read -r text data bss _ < <(arm-none-eabi-size "$ELF_FILE" | tail -n1)
    local fu=$((text + data)) ru=$((data + bss)) ft=$((FLASH_KB*1024)) rt=$((RAM_KB*1024))
    echo -e "  🔹 ${BOLD}Flash:${NC} $fu / $ft bytes ($(awk "BEGIN{printf \"%.2f\",$fu*100/$ft}")%)"
    echo -e "  🔹 ${BOLD}SRAM: ${NC} $ru / $rt bytes ($(awk "BEGIN{printf \"%.2f\",$ru*100/$rt}")%)  (đã gồm heap FreeRTOS nếu dùng)"
}

update_compile_commands() {
    python3 - <<'PY' 2>/dev/null || true
import json, subprocess, os, shlex, shutil
cwd = os.getcwd()
cc_full = shutil.which('arm-none-eabi-gcc') or '/usr/bin/arm-none-eabi-gcc'
out = subprocess.run(['make', '-n', '-B'], capture_output=True, text=True).stdout
e = []
for l in out.splitlines():
    l = l.strip()
    if 'arm-none-eabi-gcc' in l and ' -c ' in l:
        parts = shlex.split(l)
        if parts and parts[0] == 'arm-none-eabi-gcc':
            parts[0] = cc_full
        f = [p for p in parts if p.endswith(('.c', '.s'))]
        if f:
            e.append({'directory': cwd, 'command': ' '.join(shlex.quote(p) for p in parts), 'file': os.path.abspath(f[0])})
if e:
    with open('compile_commands.json', 'w') as fp:
        json.dump(e, fp, indent=2)
PY
}

do_compile() {
    echo -e "${CYAN}${BOLD}>>> BIÊN DỊCH (chỉ compile, không link)...${NC}"
    make -j"$(nproc)" objs "$@" || { echo -e "${RED}${BOLD}[LỖI] Compile thất bại!${NC}"; return 1; }
    echo -e "${GREEN}${BOLD}✓ Compile OK${NC}"
}

do_build() {
    echo -e "${CYAN}${BOLD}>>> BUILD FIRMWARE (make)...${NC}"
    make -j"$(nproc)" "$@" || { echo -e "${RED}${BOLD}[LỖI] Build thất bại!${NC}"; return 1; }
    update_compile_commands
    echo -e "${GREEN}${BOLD}✓ Build thành công: $BIN_FILE${NC}"
    show_memory_usage
}

do_clean()   { make clean && echo -e "${GREEN}Đã xóa thư mục build!${NC}"; }
do_rebuild() { echo -e "${YELLOW}${BOLD}>>> CLEAN + BUILD...${NC}"; make clean; do_build "$@"; }

# Chạy lệnh, tự thử lại bằng sudo nếu lỗi quyền USB
run_probe() { "$@" && return 0; echo -e "${YELLOW}[CẢNH BÁO] Thử lại với sudo...${NC}"; sudo "$@"; }

do_flash() {
    [ -f "$BIN_FILE" ] || { echo -e "${YELLOW}Chưa có file build, build trước...${NC}"; do_build || return 1; }
    echo -e "${CYAN}${BOLD}>>> NẠP FIRMWARE (PROBE=${PROBE:-stlink})...${NC}"
    local ok=1
    case "${PROBE:-stlink}" in
        dfu)
            command -v dfu-util >/dev/null || { echo -e "${RED}Thiếu dfu-util${NC}"; return 1; }
            echo "Giữ BOOT0, nhấn reset rồi cắm USB (DFU mode)."
            run_probe dfu-util -a 0 -s ${FLASH_ADDR}:leave -D "$BIN_FILE" && ok=0 ;;
        *)
            if ! lsusb | grep -qi "0483:"; then
                echo -e "${RED}${BOLD}[LỖI] Không thấy ST-Link trên USB!${NC}"; return 1
            fi
            # 1) st-flash thường, 2) connect-under-reset (cần dây NRST/R), 3) OpenOCD (thường / srst)
            if command -v st-flash >/dev/null && st-flash --reset write "$BIN_FILE" $FLASH_ADDR; then ok=0
            elif command -v st-flash >/dev/null && echo -e "${YELLOW}Thử connect-under-reset...${NC}" \
                 && st-flash --connect-under-reset --reset write "$BIN_FILE" $FLASH_ADDR; then ok=0
            elif command -v openocd >/dev/null && openocd "${OPENOCD_CFG[@]}" -c "program $ELF_FILE verify reset exit"; then ok=0
            elif command -v openocd >/dev/null && openocd "${OPENOCD_CFG[@]}" -c "reset_config srst_only srst_nogate connect_assert_srst" \
                 -c "program $ELF_FILE verify reset exit"; then ok=0
            fi
            ;;
    esac
    if [ $ok -ne 0 ]; then
        echo -e "${RED}${BOLD}[LỖI] NẠP THẤT BẠI! ST-Link thấy nhưng KHÔNG kết nối được chip.${NC}"
        echo -e "${YELLOW} 1. Dây: ST-Link SWDIO→PA13, SWCLK→PA14, GND→GND, 3V3→3V3 (không đảo SWDIO/SWCLK)."
        echo -e " 2. Black Pill cần được cấp nguồn; thử nối thêm NRST (R) của ST-Link vào chân R/NRST."
        echo -e " 3. Giữ nút NRST trên board, bấm flash rồi nhả ra (connect under reset)."
        echo -e " 4. Chip cũ có thể đã tắt SWD: vào DFU (giữ BOOT0 + reset) rồi PROBE=dfu ./scripts/run.sh flash.${NC}"; return 1
    fi
    echo -e "${GREEN}${BOLD}✓ NẠP THÀNH CÔNG!${NC}"
}

do_erase() {
    echo -e "${YELLOW}${BOLD}>>> XÓA TOÀN BỘ FLASH (mass erase)...${NC}"
    if command -v st-flash >/dev/null; then run_probe st-flash erase
    else run_probe openocd "${OPENOCD_CFG[@]}" -c "init; reset halt; stm32f4x mass_erase 0; reset run; exit"; fi \
        && echo -e "${GREEN}${BOLD}✓ Đã xóa Flash!${NC}"
}

do_monitor() {
    local port="${1:-$(find_serial_port)}" baud="${2:-$DEFAULT_BAUD}"
    if [ -z "$port" ] || [ ! -e "$port" ]; then
        echo -e "${RED}Không thấy cổng Serial. Cắm USB-UART (PA9=TX, PA10=RX) rồi thử lại.${NC}"; return 1
    fi
    [ -r "$port" ] && [ -w "$port" ] || sudo chmod 666 "$port" 2>/dev/null
    echo -e "Cổng: ${GREEN}${BOLD}$port${NC} | Baud: ${GREEN}${BOLD}$baud${NC} | Thoát minicom: Ctrl+A rồi X"
    if command -v minicom >/dev/null; then minicom -D "$port" -b "$baud" -o -w -c on
    elif python3 -m serial.tools.miniterm --help >/dev/null 2>&1; then python3 -m serial.tools.miniterm "$port" "$baud"
    else echo -e "${RED}Cài minicom hoặc pyserial: sudo apt install minicom${NC}"; fi
}

# Build + Flash + Serial
do_all() {
    if do_build && do_flash; then sleep 1; do_monitor "$@"; fi
}

# Rebuild + Flash, toàn bộ output lưu vào agent/logs/
do_log() {
    local log="$LOG_DIR/$(date +%Y%m%d_%H%M%S)_flash_build.log" rc
    {
        echo "=== $(date -Is) | git: $(git rev-parse --short HEAD 2>/dev/null || echo n/a) | PROBE=${PROBE:-stlink} ==="
        do_rebuild && do_flash
        rc=$?
        echo "=== exit code: $rc ==="
        exit $rc
    } 2>&1 | sed 's/\x1b\[[0-9;]*m//g' | tee "$log"
    rc=${PIPESTATUS[0]}
    ln -sf "$(basename "$log")" "$LOG_DIR/latest.log"
    echo -e "${CYAN}Log: $log${NC}"
    return $rc
}

show_help() {
    cat <<H
Cách dùng: ./scripts/run.sh [lệnh]
  (trống)            Menu tương tác
  compile            Chỉ biên dịch các file nguồn
  build              Compile + link -> build/firmware.{elf,hex,bin}
  rebuild            Clean + build
  clean              Xóa thư mục build
  flash              Nạp firmware (ST-Link; PROBE=openocd|dfu để đổi)
  erase              Xóa toàn bộ Flash chip
  log                Clean + build + flash, lưu log vào agent/logs/
  all [cổng] [baud]  Build + flash + mở serial monitor
  monitor [cổng] [baud]  Mở serial monitor (mặc định $DEFAULT_BAUD)
  size               Xem dung lượng Flash/RAM
  fix-usb            Cấp quyền udev cho ST-Link / USB-UART
H
}

show_menu() {
    while true; do
        clear
        echo -e "${CYAN}${BOLD}========================================================${NC}"
        echo -e "${CYAN}${BOLD}   STM32F411CEU6 BLACK PILL TOOL (StdPeriph + FreeRTOS) ${NC}"
        echo -e "${CYAN}${BOLD}========================================================${NC}"
        local p; p=$(find_serial_port)
        echo -e " Serial: ${p:-${RED}chưa cắm USB-UART${NC}} | Baud: $DEFAULT_BAUD | Probe: ${PROBE:-stlink}"
        echo -e "${CYAN}--------------------------------------------------------${NC}"
        echo "  1) Compile          - Chỉ biên dịch"
        echo "  2) Build            - Compile + link"
        echo "  3) Rebuild          - Clean + build"
        echo "  4) Flash            - Nạp firmware"
        echo "  5) Build + Flash"
        echo "  6) Erase Chip       - Xóa toàn bộ Flash"
        echo "  7) Build+Flash+Log  - Rebuild + nạp, lưu log vào agent/logs"
        echo "  8) Build+Flash+Serial"
        echo "  9) Serial Monitor"
        echo " 10) Phân tích bộ nhớ"
        echo " 11) Fix USB Permission"
        echo " 12) Clean"
        echo "  0) Thoát"
        echo -e "${CYAN}========================================================${NC}"
        read -rp "Chọn [0-12]: " c
        case "$c" in
            1) do_compile;; 2) do_build;; 3) do_rebuild;; 4) do_flash;;
            5) do_build && do_flash;; 6) do_erase;; 7) do_log;; 8) do_all;;
            9) do_monitor;; 10) show_memory_usage;; 11) "$PROJECT_DIR/scripts/fix_usb_permission.sh";;
            12) do_clean;; 0|q|Q) exit 0;; *) echo -e "${RED}Không hợp lệ${NC}"; sleep 1; continue;;
        esac
        read -rp "Nhấn [Enter] để tiếp tục..."
    done
}

cmd="$1"; [ $# -gt 0 ] && shift
case "$cmd" in
    compile) do_compile "$@";;
    build) do_build "$@";;
    rebuild) do_rebuild "$@";;
    clean) do_clean;;
    flash) do_flash;;
    erase) do_erase;;
    log|flash-build-log) do_log;;
    all|bfm) do_all "$@";;
    monitor|serial|minicom) do_monitor "$@";;
    size) show_memory_usage;;
    fix|fix-usb) "$PROJECT_DIR/scripts/fix_usb_permission.sh";;
    help|--help|-h) show_help;;
    "") show_menu;;
    *) echo -e "${RED}Lệnh '$cmd' không tồn tại.${NC}"; show_help; exit 1;;
esac
