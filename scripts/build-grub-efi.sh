#!/usr/bin/env bash
# GrubUi-Boots — Build patched grubx64_real.efi from Ventoy 1.1.19 GRUB2 source
set -euo pipefail

VENTOY_GRUB_DIR="${1:-./ventoy_src/GRUB2}"
PATCH_FILE="$(cd "$(dirname "$0")/.." && pwd)/patches/grubui-boots-ventoy-1.1.19.patch"
OUT_DIR="$(cd "$(dirname "$0")/.." && pwd)/build"

if [ ! -f "$VENTOY_GRUB_DIR/grub-2.04.tar.xz" ]; then
  echo "ERROR: Provide path to Ventoy GRUB2 directory containing grub-2.04.tar.xz" >&2
  exit 1
fi

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

mkdir -p "$WORK/SRC" "$WORK/bin" "$OUT_DIR"
ln -sf "$(command -v python3)" "$WORK/bin/python"
export PATH="$WORK/bin:$PATH"

tar -xf "$VENTOY_GRUB_DIR/grub-2.04.tar.xz" -C "$WORK/SRC/"
cp -a "$VENTOY_GRUB_DIR/MOD_SRC/grub-2.04" "$WORK/SRC/"

cd "$WORK/SRC/grub-2.04"
patch -p1 < "$PATCH_FILE"

./autogen.sh
./configure --disable-werror --with-platform=efi --prefix="$WORK/INSTALL"
make -j"$(nproc)"
make install

ALL_MODULES_UEFI="file setkey blocklist ventoy test true regexp newc search at_keyboard usb_keyboard gcry_md5 hashsum gzio xzio lzopio ext2 xfs read halt sleep serial terminfo png password_pbkdf2 gcry_sha512 pbkdf2 part_gpt part_msdos ls tar squash4 loopback part_apple minicmd diskfilter linux relocator jpeg iso9660 udf hfsplus halt acpi mmap gfxmenu video_colors trig bitmap_scale gfxterm bitmap font fat exfat ntfs fshelp efifwsetup reboot echo configfile normal terminal gettext chain priority_queue bufio datetime cat extcmd crypto gzio boot all_video efi_gop efi_uga video_bochs video_cirrus video video_fb gfxterm_background gfxterm_menu mouse fwload smbios zfs"

"$WORK/INSTALL/bin/grub-mkimage" -v \
  --directory "$WORK/INSTALL/lib/grub/x86_64-efi" \
  --prefix '(,2)/grub' \
  --output "$OUT_DIR/grubx64_real.efi.unsigned" \
  --format 'x86_64-efi' \
  --compression 'auto' \
  $ALL_MODULES_UEFI

echo "BUILD_OK: $OUT_DIR/grubx64_real.efi.unsigned"
