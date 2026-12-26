#!/usr/bin/env bash
# GrubUi-Boots — Generate MOK key pair and sign grubx64_real.efi
set -euo pipefail

KEY_DIR="${1:-./mok_keys}"
UNSIGNED_EFI="${2:-./build/grubx64_real.efi.unsigned}"
SIGNED_EFI="${3:-./build/grubx64_real.efi}"

mkdir -p "$KEY_DIR"
if [ ! -f "$KEY_DIR/grubui_mok.key" ]; then
  openssl req -new -x509 -newkey rsa:2048 \
    -keyout "$KEY_DIR/grubui_mok.key" \
    -out "$KEY_DIR/grubui_mok.crt" \
    -nodes -days 3650 \
    -subj "/CN=GrubUi-Boots Secure Boot MOK/"
  openssl x509 -in "$KEY_DIR/grubui_mok.crt" -outform DER -out "$KEY_DIR/ENROLL_THIS_KEY_IN_MOKMANAGER.cer"
  chmod 600 "$KEY_DIR/grubui_mok.key"
fi

if [ -f "$UNSIGNED_EFI" ]; then
  sbsign --key "$KEY_DIR/grubui_mok.key" --cert "$KEY_DIR/grubui_mok.crt" --output "$SIGNED_EFI" "$UNSIGNED_EFI"
  sbverify --cert "$KEY_DIR/grubui_mok.crt" "$SIGNED_EFI"
  echo "SIGNED_OK: $SIGNED_EFI"
fi
