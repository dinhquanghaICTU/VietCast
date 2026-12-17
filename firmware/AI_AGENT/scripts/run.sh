#!/usr/bin/env bash
# ==============================================================================
# Quản lý biên dịch / nạp firmware ESP32-S3 (VietCast AI Agent — ESP-IDF)
# Dùng: ./scripts/run.sh [lệnh] [cổng]   (không tham số = menu tương tác)
# ==============================================================================
RED='\033[0;31m'; GREEN='\033[0;32m'; YELLOW='\033[1;33m'; CYAN='\033[0;36m'; BOLD='\033[1m'; NC='\033[0m'

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$PROJECT_DIR" || exit 1

IDF_TARGET="esp32s3"
IDF_EXPORT="${IDF_EXPORT:-$HOME/esp/esp-idf/export.sh}"
LOG_DIR="$PROJECT_DIR/agent/logs"
DEFAULT_BAUD="${BAUD:-460800}"
mkdir -p "$LOG_DIR"

load_idf() {
    if ! command -v idf.py >/dev/null 2>&1; then
        [ -f "$IDF_EXPORT" ] || { echo -e "${RED}[LỖI] Không tìm thấy ESP-IDF tại $IDF_EXPORT${NC}"; return 1; }
        # shellcheck disable=SC1090
        source "$IDF_EXPORT" >/dev/null 2>&1 || { echo -e "${RED}[LỖI] Không load được ESP-IDF!${NC}"; return 1; }
    fi
}

find_serial_port() {
    ls /dev/ttyACM* /dev/ttyUSB* 2>/dev/null | head -n1
}

resolve_port() {
    local p="${1:-${PORT:-$(find_serial_port)}}"
    if [ -z "$p" ] || [ ! -e "$p" ]; then
        echo -e "${RED}[LỖI] Không tìm thấy cổng USB/UART (/dev/ttyACM* hoặc /dev/ttyUSB*). Hãy cắm ESP32-S3!${NC}" >&2
        return 1
    fi
    if [ ! -r "$p" ] || [ ! -w "$p" ]; then
        echo -e "${YELLOW}Cấp quyền đọc/ghi cho $p...${NC}" >&2
        sudo chmod 666 "$p" 2>/dev/null || true
    fi
    echo "$p"
}

ensure_target() {
    if [ ! -f "$PROJECT_DIR/sdkconfig" ] || ! grep -q "CONFIG_IDF_TARGET=\"$IDF_TARGET\"" "$PROJECT_DIR/sdkconfig" 2>/dev/null; then
        echo -e "${CYAN}${BOLD}>>> THIẾT LẬP TARGET $IDF_TARGET...${NC}"
        idf.py set-target "$IDF_TARGET" || return 1
    fi
}

do_build() {
    load_idf || return 1
    ensure_target || return 1
    echo -e "${CYAN}${BOLD}>>> BUILD FIRMWARE ESP32-S3 (idf.py build)...${NC}"
    idf.py build || { echo -e "${RED}${BOLD}[LỖI] Build thất bại!${NC}"; return 1; }
    [ -f "$PROJECT_DIR/build/compile_commands.json" ] && ln -sf "build/compile_commands.json" "$PROJECT_DIR/compile_commands.json"
    echo -e "${GREEN}${BOLD}✓ Build ESP32-S3 thành công!${NC}"
}

do_clean() {
    load_idf || return 1
    echo -e "${YELLOW}${BOLD}>>> DỌN DẸP (idf.py fullclean)...${NC}"
    idf.py fullclean && rm -rf "$PROJECT_DIR/build"
    echo -e "${GREEN}✓ Đã xóa thư mục build!${NC}"
}

do_rebuild() {
    do_clean || return 1
    do_build
}

do_flash() {
    load_idf || return 1
    local port; port=$(resolve_port "$1") || return 1
    echo -e "${CYAN}${BOLD}>>> NẠP FIRMWARE ESP32-S3 (cổng $port, baud $DEFAULT_BAUD)...${NC}"
    idf.py -p "$port" -b "$DEFAULT_BAUD" flash || {
        echo -e "${RED}${BOLD}[LỖI] Nạp thất bại! Thử giữ nút BOOT, bấm RST rồi nhả BOOT để vào download mode.${NC}"
        return 1
    }
    echo -e "${GREEN}${BOLD}✓ NẠP THÀNH CÔNG!${NC}"
}

do_monitor() {
    load_idf || return 1
    local port; port=$(resolve_port "$1") || return 1
    echo -e "${CYAN}${BOLD}>>> MỞ MONITOR ($port) — Thoát bằng: Ctrl + ]${NC}"
    idf.py -p "$port" monitor
}

do_all() {
    load_idf || return 1
    ensure_target || return 1
    local port; port=$(resolve_port "$1") || return 1
    echo -e "${CYAN}${BOLD}>>> BUILD + FLASH + MONITOR ($port)...${NC}"
    idf.py -p "$port" -b "$DEFAULT_BAUD" flash monitor
}

do_erase() {
    load_idf || return 1
    local port; port=$(resolve_port "$1") || return 1
    echo -e "${YELLOW}${BOLD}>>> XÓA TOÀN BỘ FLASH ESP32-S3 ($port)...${NC}"
    idf.py -p "$port" erase-flash && echo -e "${GREEN}${BOLD}✓ Đã xóa sạch Flash ESP32-S3!${NC}"
}

do_log() {
    local log="$LOG_DIR/$(date +%Y%m%d_%H%M%S)_flash_build.log" rc
    {
        echo "=== $(date -Is) | target=$IDF_TARGET | git: $(git rev-parse --short HEAD 2>/dev/null || echo n/a) ==="
        do_rebuild && do_flash "$1"
        rc=$?
        echo "=== exit code: $rc ==="
        exit $rc
    } 2>&1 | sed 's/\x1b\[[0-9;]*m//g' | tee "$log"
    rc=${PIPESTATUS[0]}
    ln -sf "$(basename "$log")" "$LOG_DIR/latest.log"
    echo -e "${CYAN}Log: $log${NC}"
    return $rc
}

do_menuconfig() { load_idf && ensure_target && idf.py menuconfig; }
do_size()       { load_idf && idf.py size; }

show_help() {
    cat <<H
Cách dùng: ./scripts/run.sh [lệnh] [cổng]
  (trống)          Menu tương tác
  build            Biên dịch firmware (idf.py build)
  rebuild          Fullclean + build
  clean            Xóa thư mục build (idf.py fullclean)
  flash [cổng]     Nạp firmware xuống ESP32-S3
  monitor [cổng]   Mở Serial Monitor (thoát: Ctrl + ])
  all [cổng]       Combo: Build + Flash + Monitor
  log [cổng]       Rebuild + Flash và lưu log vào agent/logs/
  erase [cổng]     Xóa toàn bộ bộ nhớ Flash ESP32-S3
  menuconfig       Mở giao diện cấu hình ESP-IDF (sdkconfig)
  size             Phân tích dung lượng Flash / RAM
  fix-usb          Cấp quyền udev USB-Serial trên Linux

Biến môi trường tùy chọn: PORT=/dev/ttyACM0  BAUD=460800
H
}

show_menu() {
    while true; do
        clear
        echo -e "${CYAN}${BOLD}========================================================${NC}"
        echo -e "${CYAN}${BOLD}    ESP32-S3 TOOL CONTROLLER (VietCast AI Agent)        ${NC}"
        echo -e "${CYAN}${BOLD}========================================================${NC}"
        local p; p=$(find_serial_port)
        echo -e " Cổng tự nhận: ${p:-${RED}chưa cắm ESP32-S3${NC}} | Target: $IDF_TARGET | Baud: $DEFAULT_BAUD"
        echo -e "${CYAN}--------------------------------------------------------${NC}"
        echo "  1) Build            - Biên dịch firmware (idf.py build)"
        echo "  2) Rebuild          - Fullclean + build"
        echo "  3) Flash            - Nạp firmware xuống ESP32-S3"
        echo "  4) Build + Flash    - Biên dịch và nạp luôn"
        echo "  5) Monitor          - Xem log Serial (Ctrl + ] để thoát)"
        echo "  6) Build+Flash+Mon  - Combo: Build + Nạp + Mở Monitor"
        echo "  7) Build+Flash+Log  - Rebuild + Nạp, lưu log vào agent/logs"
        echo "  8) Erase Flash      - Xóa toàn bộ bộ nhớ Flash"
        echo "  9) Menuconfig       - Cấu hình ESP-IDF (sdkconfig)"
        echo " 10) Size             - Xem phân tích Flash / RAM"
        echo " 11) Fix USB Perm     - Cấp quyền USB-Serial"
        echo " 12) Clean            - Xóa thư mục build"
        echo "  0) Thoát"
        echo -e "${CYAN}========================================================${NC}"
        read -rp "Chọn [0-12]: " c
        case "$c" in
            1) do_build;; 2) do_rebuild;; 3) do_flash;; 4) do_build && do_flash;;
            5) do_monitor;; 6) do_all;; 7) do_log;; 8) do_erase;;
            9) do_menuconfig;; 10) do_size;; 11) "$PROJECT_DIR/scripts/fix_usb_permission.sh";;
            12) do_clean;; 0|q|Q) exit 0;; *) echo -e "${RED}Không hợp lệ${NC}"; sleep 1; continue;;
        esac
        read -rp "Nhấn [Enter] để tiếp tục..."
    done
}

cmd="$1"; [ $# -gt 0 ] && shift
case "$cmd" in
    build) do_build;;
    rebuild) do_rebuild;;
    clean) do_clean;;
    flash) do_flash "$1";;
    monitor|serial) do_monitor "$1";;
    all|bfm) do_all "$1";;
    log|flash-build-log) do_log "$1";;
    erase) do_erase "$1";;
    menuconfig|config) do_menuconfig;;
    size) do_size;;
    fix|fix-usb) "$PROJECT_DIR/scripts/fix_usb_permission.sh";;
    help|--help|-h) show_help;;
    "") show_menu;;
    *) echo -e "${RED}Lệnh '$cmd' không tồn tại.${NC}"; show_help; exit 1;;
esac
