# Contributing to GrubUi-Boots

Thank you for your interest in contributing to **GrubUi-Boots**!

## Guidelines

1. **Zero Personal Data:** Never commit private keys (`*.key`), personal names, payment links, or local `/home/<user>` paths.
2. **GRUB2 C Code Constraints:**
   - Keep `grub_gfxmenu` code free of floating-point / SSE instructions (use integer or Q16.16 fixed-point arithmetic).
   - Clear `grub_errno = GRUB_ERR_NONE` after optional asset loads (`grub_video_bitmap_load`).
   - Test navigation in QEMU UEFI (`scripts/test-qemu-uefi.sh`) to verify `black_frames = 0`.
3. **Theme Files:**
   - Never use decimal numbers in `theme.txt` (`grub_gfxmenu` parser requires integers).
   - Save wallpapers as baseline JPEGs (`progressive=False`) so GRUB2's `jpeg.c` decodes them reliably.
4. **Pull Requests:**
   - Update `patches/grubui-boots-ventoy-1.1.19.patch` if C files changed.
   - Verify shell scripts with `bash -n` and Python scripts with `python3 -m py_compile`.
