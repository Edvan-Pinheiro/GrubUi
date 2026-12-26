<p align="center">
  <img src="docs/assets/promo_hero.png" alt="GrubUi-Boots Hero Banner" width="100%"/>
</p>

<p align="center">
  <img src="docs/assets/grubui_boots_icon.png" alt="GrubUi-Boots Icon" width="96"/>
</p>

# GrubUi (Boots Multiboot Edition)

**GrubUi** is the open-source, zero-flicker, 60 FPS procedural GRUB2 / Ventoy bootloader UI engine. **GrubUi Boots** (or simply **Boots**) is the ready-to-use multiboot USB product built on top of GrubUi, featuring dynamic diagonal system wallpapers, a native C translucent 128x128 HUD preview card, live `grubui.conf` customization, and visual GUI installers for Linux (GTK3) and Windows (WPF).

---

<p align="center">
  <img src="docs/assets/promo_features.png" alt="GrubUi-Boots Features" width="100%"/>
</p>

## Key Features

| Feature | Description |
| :--- | :--- |
| **Zero-Flicker Navigation** | Static RAM wallpaper cache (`s_cached_bg_bitmap`), dirty-rect updates, and `grub_cls()` suppression (`black_frames = 0`). |
| **Native C Preview Card** | Translucent `248x216` rounded HUD card rendered natively in C (`grubui.conf` configurable) with mathematically centered 128x128 icon and aligned title. |
| **Live `grubui.conf` Engine** | Zero-recompilation runtime configuration (`grubui_config.h`) for colors, card opacity, diagonal panel, and Stick Man colors/speed. |
| **Visual Customization Studio** | Built-in **Customize** and **Icons, Wallpapers and Folders** tabs in both Linux GTK3 and Windows WPF installers: wallpaper auto-conversion (`1920x1080`), 6 presets, live color pickers, 1-click icon (`64x64` + `128x128`) and diagonal wallpaper (`864x1080` baseline JPEG) replacement, folder alias/caption editor, **+ Add System / Folder**, and **Hidden Folders (`.ventoyignore`)** manager. |
| **Diagonal Dynamic Wallpapers** | Pure-integer C renderer (`view.c`) cuts any `wallpapers/<class>.jpg` along a 3px anti-aliased `#38BDF8` diagonal with a 6-slot LRU RAM cache. |
| **60 FPS Procedural Stick Man** | Pure C Q16.16 fixed-point animation engine (`grubui_stickman.h`) in **96 KiB RAM** with zero floats and zero PNG frames. |
| **35+ OS Ready** | HD icons (64px + 128px) and baseline JPEG wallpapers (`864x1080`) ready for Windows XP..11, Ubuntu, Mint, Debian, Fedora, Arch, CachyOS, Kali, NixOS, Proxmox, FreeBSD, WinPE, and diagnostic tools. |
| **Plug-and-Drop Ventoy** | Drop any `.iso`, `.wim`, `.img`, or `.vhd` anywhere on the USB (root or any folder) — automatically matched by filename. |
| **GUI + CLI Installers** | Modern dark cyber-blue **Windows WPF** and **Linux GTK3** one-screen installers (plus CLI mode) for any USB drive size. |

## Real QEMU UEFI Preview (1920x1080)

![GrubUi-Boots QEMU UEFI Preview](docs/preview_qemu_uefi.png)

## Quick Start

### Portable GUI Installer (Recommended)

- **Windows 10 / 11:** Double-click `Instalar_GrubUi-Boots_Windows.bat` (auto-elevates UAC and opens the WPF GUI).
- **Linux:** Run `./Instalar_GrubUi-Boots_Linux.sh` (opens the GTK3 GUI, or pass `--cli` for terminal mode).

### CLI Shortcuts

- **Windows:** `Instalar_GrubUi-Boots_CLI_Windows.bat`
- **Linux:** `sudo ./instalar_grubui_boots_cli_linux.sh`

See [docs/INSTALL_GUIDE.md](docs/INSTALL_GUIDE.md), [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), and [docs/CUSTOMIZATION.md](docs/CUSTOMIZATION.md) for full technical details.

---

## Versão em Português (Resumo)

**GrubUi-Boots** é uma interface moderna open-source para **GRUB2 / Ventoy 1.1.19** com navegação sem piscadas (`black_frames = 0`), painel diagonal dinâmico em C que exibe o wallpaper de cada sistema selecionado, quadrado HUD acoplado ao menu com ícone 128x128, animação procedural a **60 FPS** (96 KiB RAM), suporte pronto para **35+ sistemas operacionais e ferramentas** no padrão plug-and-drop do Ventoy, e instaladores visuais modernos para **Linux (GTK3)** e **Windows (WPF)** compatíveis com qualquer tamanho de USB.

## Credits and License

- Built on [GNU GRUB 2.04](https://www.gnu.org/software/grub/) and [Ventoy 1.1.19](https://www.ventoy.net/).
- Licensed under **GNU General Public License v3.0** (`LICENSE`).
