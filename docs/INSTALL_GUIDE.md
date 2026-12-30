# GrubUi-Boots Installation Guide

## Requirements

- **USB Drive:** Any capacity (4 GB, 16 GB, 64 GB, 256 GB, 1 TB+).
- **Linux:** `bash`, `lsblk`, `parted`, `rsync`, `python3-gi` (GTK3 GUI), `pkexec` or `sudo`.
- **Windows:** Windows 10 or 11 (PowerShell 5.1+ / WPF + Administrator UAC).

## Option A — Portable GUI Installer (Recommended)

### Windows 10 / 11
Double-click `installers/windows/Install-GrubUi-Boots.bat` (auto-elevates UAC and opens the dark cyber-blue WPF installer).

### Linux
Run `./installers/linux/Install-GrubUi-Boots-GUI.sh` (or double-click `GrubUi-Boots.desktop`). Pass `--cli` or run `sudo ./installers/linux/instalar_grubui_boots_cli_linux.sh` for terminal mode.

Both installers:
1. **Filter strictly to USB drives** (internal NVMe/SATA system disks are blocked).
2. Offer two modes:
   - **Install Now (Format USB):** Uses smart defaults (GPT, exFAT, Secure Boot) with an optional Advanced Options expander for MBR/NTFS.
   - **Update Theme Only (Keep ISOs):** Updates `VTOYEFI` and `/ventoy/` non-destructively.

## Option B — Secure Boot (MOK Enrollment)

On systems with UEFI Secure Boot enabled:
1. On first boot, **MokManager** appears automatically.
2. Select **Enroll key from disk** and choose `ENROLL_THIS_KEY_IN_MOKMANAGER.cer` from `VTOYEFI`.
3. Confirm enrollment and reboot.

## Adding Bootable Images (Plug-and-Drop)

Drop `.iso`, `.wim`, `.vhd`, or `.img` files anywhere on the USB drive (root or any folder). `/OSimages/{Linux,Windows,WinPE_Rescue,Boot_Tools}` are created as a friendly optional structure.
