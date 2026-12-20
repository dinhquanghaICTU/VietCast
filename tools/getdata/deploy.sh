#!/usr/bin/env bash
# Deploy tools/getdata len VPS /opt/vietcast-getdata va restart service (khong dong vao project khac)
set -e
DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
HOST="${VPS_HOST:-root@180.93.113.40}"
rsync -avz --exclude='data/' --exclude='__pycache__/' "$DIR/" "$HOST:/opt/vietcast-getdata/"
ssh "$HOST" "systemctl restart vietcast-getdata.service && systemctl is-active vietcast-getdata.service"
echo "✓ Deployed -> https://180-93-113-40.sslip.io"
