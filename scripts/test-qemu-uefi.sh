#!/usr/bin/env bash
# GrubUi-Boots — Test a USB block device or disk image in QEMU UEFI (read-only snapshot)
set -euo pipefail

TARGET="${1:-}"
OVMF_CODE="${OVMF_CODE:-/usr/share/OVMF/OVMF_CODE_4M.fd}"
[ -f "$OVMF_CODE" ] || OVMF_CODE="/usr/share/OVMF/OVMF_CODE.fd"

if [ -z "$TARGET" ] || [ ! -e "$TARGET" ]; then
  echo "Usage: $0 </dev/sdX_or_disk.img>" >&2
  exit 1
fi

qemu-system-x86_64 \
  -enable-kvm -cpu host -m 2048 \
  -drive if=pflash,format=raw,readonly=on,file="$OVMF_CODE" \
  -drive file="$TARGET",format=raw,snapshot=on \
  -vga std -display gtk
