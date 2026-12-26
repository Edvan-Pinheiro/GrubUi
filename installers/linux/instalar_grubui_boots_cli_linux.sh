#!/usr/bin/env bash
# ==============================================================================
# GrubUi-Boots — Portable Linux Installer (Any USB Size | Fresh or Update)
# ==============================================================================
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [ -d "$SCRIPT_DIR/payload" ]; then
  BASE_DIR="$SCRIPT_DIR"
elif [ -d "$SCRIPT_DIR/../../portable_installer/payload" ]; then
  BASE_DIR="$(cd "$SCRIPT_DIR/../../portable_installer" && pwd)"
else
  echo "ERROR: Could not locate payload/ directory." >&2
  exit 1
fi

PAYLOAD_EFI="$BASE_DIR/payload/efi"
PAYLOAD_VENTOY="$BASE_DIR/payload/ventoy"
VENTOY_DIR="$BASE_DIR/tools/ventoy-linux"

if [ "$EUID" -ne 0 ]; then
  echo "Elevating privileges with sudo..."
  exec sudo bash "$0" "$@"
fi

CLI_DEV=""
CLI_MODE=""
CLI_PART="gpt"
CLI_FS="exfat"
CLI_YES="0"
CLI_CUSTOM_DIR=""
ALLOW_LOOP="0"

while [ $# -gt 0 ]; do
  case "$1" in
    --device) CLI_DEV="$2"; shift 2 ;;
    --mode) CLI_MODE="$2"; shift 2 ;;
    --part) CLI_PART="$2"; shift 2 ;;
    --fs) CLI_FS="$2"; shift 2 ;;
    --custom-dir) CLI_CUSTOM_DIR="$2"; shift 2 ;;
    --yes) CLI_YES="1"; shift ;;
    --allow-loop) ALLOW_LOOP="1"; shift ;;
    *) echo "Unknown argument: $1" >&2; exit 1 ;;
  esac
done

ROOT_SRC="$(findmnt -no SOURCE / 2>/dev/null || true)"
ROOT_PK="$(lsblk -no PKNAME "$ROOT_SRC" 2>/dev/null || true)"

is_blocked_disk() {
  local dev="$1"
  local real_dev
  real_dev="$(readlink -f "$dev")"
  case "$real_dev" in
    /dev/nvme*) return 0 ;;
  esac
  if [ -n "$ROOT_PK" ] && [ "$real_dev" = "/dev/$ROOT_PK" ]; then
    return 0
  fi
  if [ "$ALLOW_LOOP" = "1" ] && [[ "$real_dev" == /dev/loop* ]]; then
    return 1
  fi
  local tran
  tran="$(lsblk -dno TRAN "$real_dev" 2>/dev/null || true)"
  [ "$tran" != "usb" ]
}

select_usb_device() {
  echo "============================================================"
  echo "  GrubUi-Boots — Portable Linux USB Installer"
  echo "============================================================"
  echo ""
  echo "Scanning USB storage devices..."
  mapfile -t USB_LIST < <(lsblk -d -p -n -o NAME,SIZE,MODEL,SERIAL,TRAN | awk '$NF=="usb"')
  if [ "${#USB_LIST[@]}" -eq 0 ]; then
    echo "ERROR: No USB storage devices detected." >&2
    exit 1
  fi

  local idx=1
  for line in "${USB_LIST[@]}"; do
    echo "  [$idx] $line"
    idx=$((idx + 1))
  done
  echo ""
  read -r -p "Select USB device number [1-${#USB_LIST[@]}]: " choice
  if ! [[ "$choice" =~ ^[0-9]+$ ]] || [ "$choice" -lt 1 ] || [ "$choice" -gt "${#USB_LIST[@]}" ]; then
    echo "ABORT: Invalid selection." >&2
    exit 1
  fi
  TARGET_DEV="$(echo "${USB_LIST[$((choice - 1))]}" | awk '{print $1}')"
}

if [ -n "$CLI_DEV" ]; then
  TARGET_DEV="$CLI_DEV"
else
  select_usb_device
fi

TARGET_DEV="$(readlink -f "$TARGET_DEV")"
if [ ! -b "$TARGET_DEV" ]; then
  echo "ABORT: Not a block device: $TARGET_DEV" >&2
  exit 1
fi
if is_blocked_disk "$TARGET_DEV"; then
  echo "ABORT: Safety lock blocked non-USB or protected disk: $TARGET_DEV" >&2
  exit 1
fi

echo ""
echo "Selected device: $TARGET_DEV"
lsblk -d -o NAME,MODEL,SERIAL,SIZE,TRAN "$TARGET_DEV"
echo ""

if [ -z "$CLI_MODE" ]; then
  echo "Select installation mode:"
  echo "  [1] Fresh Install (FORMATS USB — any size, installs Ventoy + GrubUi-Boots)"
  echo "  [2] Update Bootloader & Theme Only (Non-destructive — keeps existing ISOs)"
  read -r -p "Mode [1/2]: " mchoice
  case "$mchoice" in
    1) CLI_MODE="fresh" ;;
    2) CLI_MODE="update" ;;
    *) echo "ABORT: Invalid mode." >&2; exit 1 ;;
  esac
fi

if [ "$CLI_MODE" = "fresh" ]; then
  if [ "$CLI_YES" != "1" ]; then
    echo ""
    echo "Partition table:"
    echo "  [1] GPT (UEFI recommended)"
    echo "  [2] MBR (Maximum Legacy BIOS compatibility)"
    read -r -p "Choice [1]: " pchoice
    [ "${pchoice:-1}" = "2" ] && CLI_PART="mbr" || CLI_PART="gpt"

    echo ""
    echo "Data partition filesystem:"
    echo "  [1] exFAT (Recommended for any USB size and OS)"
    echo "  [2] NTFS"
    read -r -p "Choice [1]: " fchoice
    [ "${fchoice:-1}" = "2" ] && CLI_FS="ntfs" || CLI_FS="exfat"

    echo ""
    echo "WARNING: ALL DATA ON $TARGET_DEV WILL BE ERASED!"
    read -r -p "Type YES to confirm: " confirm
    if [ "$confirm" != "YES" ]; then
      echo "ABORT: Cancelled by user."
      exit 1
    fi
  fi

  # Unmount any mounted partitions on target
  for p in $(lsblk -ln -o NAME "$TARGET_DEV" | tail -n +2); do
    if mountpoint -q "/dev/$p" 2>/dev/null || grep -q "^/dev/$p " /proc/mounts; then
      umount "/dev/$p" || true
    fi
  done

  if [ ! -f "$VENTOY_DIR/Ventoy2Disk.sh" ]; then
    echo "ERROR: Ventoy Linux tool not found in $VENTOY_DIR" >&2
    exit 1
  fi

  VTOY_ARGS=("-I" "-s")
  [ "$CLI_PART" = "gpt" ] && VTOY_ARGS+=("-g")
  VTOY_ARGS+=("$TARGET_DEV")

  echo "Installing Ventoy 1.1.19 (${CLI_PART^^}, Secure Boot enabled)..."
  (cd "$VENTOY_DIR" && printf 'y\ny\n' | bash ./Ventoy2Disk.sh "${VTOY_ARGS[@]}")
  partprobe "$TARGET_DEV" || true
  sleep 2
fi

# Resolve partition 1 (Data) and partition 2 (VTOYEFI)
PART1="${TARGET_DEV}1"
PART2="${TARGET_DEV}2"
if [ ! -b "$PART1" ]; then
  PART1="${TARGET_DEV}p1"
  PART2="${TARGET_DEV}p2"
fi
if [ ! -b "$PART1" ] || [ ! -b "$PART2" ]; then
  echo "ERROR: Expected partitions $PART1 and $PART2 not found." >&2
  exit 1
fi

if [ "$CLI_MODE" = "fresh" ]; then
  if [ "$CLI_FS" = "ntfs" ]; then
    echo "Formatting data partition as NTFS..."
    mkfs.ntfs -f -L "GrubUiBoots" "$PART1"
  else
    if command -v exfatlabel >/dev/null 2>&1; then
      exfatlabel "$PART1" "GrubUiBoots" || true
    fi
  fi
fi

MNT1="$(mktemp -d /tmp/grubui_p1_XXXXXX)"
MNT2="$(mktemp -d /tmp/grubui_p2_XXXXXX)"
cleanup() {
  sync || true
  umount "$MNT1" 2>/dev/null || true
  umount "$MNT2" 2>/dev/null || true
  rmdir "$MNT1" "$MNT2" 2>/dev/null || true
}
trap cleanup EXIT

# Update Partition 2 (VTOYEFI)
mount -o rw "$PART2" "$MNT2"
mkdir -p "$MNT2/EFI/BOOT"
cp -f "$PAYLOAD_EFI/grubx64_real.efi" "$MNT2/EFI/BOOT/grubx64_real.efi"
cp -f "$PAYLOAD_EFI/ENROLL_THIS_KEY_IN_MOKMANAGER.cer" "$MNT2/ENROLL_THIS_KEY_IN_MOKMANAGER.cer"

SHA_EFI_SRC="$(sha256sum "$PAYLOAD_EFI/grubx64_real.efi" | awk '{print $1}')"
SHA_EFI_DST="$(sha256sum "$MNT2/EFI/BOOT/grubx64_real.efi" | awk '{print $1}')"
if [ "$SHA_EFI_SRC" != "$SHA_EFI_DST" ]; then
  echo "ERROR: SHA-256 mismatch on grubx64_real.efi!" >&2
  exit 1
fi
echo "VTOYEFI_SHA256_MATCH_OK: $SHA_EFI_DST"
umount "$MNT2"

# Update Partition 1 (Data)
if lsblk -no FSTYPE "$PART1" | grep -qi ntfs && command -v ntfs-3g >/dev/null 2>&1; then
  mount -t ntfs-3g -o rw,big_writes "$PART1" "$MNT1"
else
  mount -o rw "$PART1" "$MNT1"
fi

mkdir -p "$MNT1/ventoy/theme/grubui_boots"
rsync -rlt --no-o --no-g --no-p --delete "$PAYLOAD_VENTOY/theme/grubui_boots/" "$MNT1/ventoy/theme/grubui_boots/"
cp -f "$PAYLOAD_VENTOY/ventoy.json" "$MNT1/ventoy/ventoy.json"
VJSON_SRC="$PAYLOAD_VENTOY/ventoy.json"
if [ -n "$CLI_CUSTOM_DIR" ] && [ -d "$CLI_CUSTOM_DIR" ]; then
  if [ -f "$CLI_CUSTOM_DIR/ventoy.json" ]; then
    cp -f "$CLI_CUSTOM_DIR/ventoy.json" "$MNT1/ventoy/ventoy.json"
    VJSON_SRC="$CLI_CUSTOM_DIR/ventoy.json"
  fi
  if [ -f "$CLI_CUSTOM_DIR/ventoyignore_hide.txt" ]; then
    while IFS= read -r relp; do
      [ -n "$relp" ] || continue
      mkdir -p "$MNT1/${relp#/}"
      touch "$MNT1/${relp#/}/.ventoyignore"
    done < "$CLI_CUSTOM_DIR/ventoyignore_hide.txt"
  fi
  if [ -f "$CLI_CUSTOM_DIR/ventoyignore_unhide.txt" ]; then
    while IFS= read -r relp; do
      [ -n "$relp" ] || continue
      rm -f "$MNT1/${relp#/}/.ventoyignore"
    done < "$CLI_CUSTOM_DIR/ventoyignore_unhide.txt"
  fi
  rsync -rlt --no-o --no-g --no-p --exclude="ventoy.json" --exclude="ventoyignore_*.txt" "$CLI_CUSTOM_DIR/" "$MNT1/ventoy/theme/grubui_boots/"
fi
cp -f "$PAYLOAD_VENTOY/ventoy_wimboot.img" "$MNT1/ventoy/ventoy_wimboot.img"
cp -f "$PAYLOAD_VENTOY/ventoy_vhdboot.img" "$MNT1/ventoy/ventoy_vhdboot.img"
cp -f "$BASE_DIR/payload/autorun.ico" "$MNT1/autorun.ico"
cp -f "$BASE_DIR/payload/autorun.inf" "$MNT1/autorun.inf"

mkdir -p "$MNT1/OSimages/"{Linux,Windows,WinPE_Rescue,Boot_Tools}
if [ ! -f "$MNT1/OSimages/DROP_YOUR_ISOS_HERE.txt" ]; then
  cat > "$MNT1/OSimages/DROP_YOUR_ISOS_HERE.txt" <<'EOF'
GrubUi-Boots — Place your bootable images in the folders below:
- /OSimages/Linux/         (Linux ISOs: Ubuntu, Mint, Debian, Fedora, Arch, etc.)
- /OSimages/Windows/       (Windows 10/11 installers)
- /OSimages/WinPE_Rescue/  (WinPE rescue environments)
- /OSimages/Boot_Tools/    (GParted, Clonezilla, Rescuezilla, MemTest86+, etc.)
EOF
fi

SHA_JSON_SRC="$(sha256sum "$VJSON_SRC" | awk '{print $1}')"
SHA_JSON_DST="$(sha256sum "$MNT1/ventoy/ventoy.json" | awk '{print $1}')"
if [ "$SHA_JSON_SRC" != "$SHA_JSON_DST" ]; then
  echo "ERROR: SHA-256 mismatch on ventoy.json!" >&2
  exit 1
fi
echo "VENTOY_JSON_SHA256_MATCH_OK: $SHA_JSON_DST"

sync
umount "$MNT1"
echo ""
echo "DONE: GrubUi-Boots installed/updated safely on $TARGET_DEV (UMOUNT_OK)."
