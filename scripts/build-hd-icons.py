#!/usr/bin/env python3
"""Render 100% of active GrubUi-Boots icons directly from SVG or >=192px PNG sources
into crisp 128x128 (icons_big/) and 64x64 (icons/) RGBA PNGs, plus qa_all_used_128px.png."""
import json
import os
import re
import shutil
import subprocess
import tempfile
from PIL import Image, ImageDraw, ImageFont

MASTER = "."
SRC = f"{MASTER}/icons_official_src"
DL = f"{SRC}/real_dl"
HD = f"{MASTER}/icons_hd_src"
PAPIRUS_DARK = "/usr/share/icons/Papirus-Dark/64x64"
PAPIRUS = "/usr/share/icons/Papirus/64x64"

THEME_BIG = f"{MASTER}/theme/grubui_boots/icons_big"
THEME_SM = f"{MASTER}/theme/grubui_boots/icons"
CORP_BIG = f"{MASTER}/theme/grubui_boots/icons_big"
CORP_SM = f"{MASTER}/theme/grubui_boots/icons"

def pick(*paths):
    for p in paths:
        if p and os.path.exists(p):
            return p
    raise FileNotFoundError(f"None of these sources exist: {paths}")

ICON_MAP = {
    # Linux / Distros (19)
    "debian": pick(f"{PAPIRUS}/apps/distributor-logo-debian.svg"),
    "ubuntu": pick(f"{PAPIRUS}/apps/distributor-logo-ubuntu.svg"),
    "ubuntuserver": pick(f"{PAPIRUS_DARK}/devices/network-server.svg"),
    "fedora": pick(f"{PAPIRUS}/apps/distributor-logo-fedora.svg"),
    "linuxmint": pick(f"{PAPIRUS}/apps/distributor-logo-linux-mint.svg"),
    "kali": pick(f"{PAPIRUS}/apps/distributor-logo-kali-linux.svg"),
    "cachyos": pick(f"{SRC}/cachyos.svg"),
    "popos": pick(f"{SRC}/popos.svg"),
    "zorin": pick(f"{SRC}/zorin.svg"),
    "linuxlite": pick(f"{SRC}/linuxlite.svg"),
    "puppy": pick(f"{SRC}/puppy.svg"),
    "alpine": pick(f"{SRC}/alpine.svg"),
    "omarchy": pick(f"{SRC}/omarchy.png"),
    "minios": pick(f"{HD}/minios_hd.svg"),
    "tails": pick(f"{HD}/tails_rounded.svg"),
    "fydeos": pick(f"{HD}/fydeos_circle.svg"),
    "phoenixos": pick(f"{HD}/phoenixos_nobg.png"),
    "truenas": pick(f"{SRC}/truenas.png"),
    "bazzite": pick(f"{DL}/bazzite_wiki.svg"),

    # Windows (6 + aliases)
    "windows11": pick(f"{SRC}/windows11.svg"),
    "windows_11": pick(f"{SRC}/windows11.svg"),
    "windows10": pick(f"{SRC}/windows10.svg"),
    "windows_10": pick(f"{SRC}/windows10.svg"),
    "windows8": pick(f"{SRC}/windows10.svg"),
    "windows_8": pick(f"{SRC}/windows10.svg"),
    "windows7": pick(f"{DL}/win7_start_orb.svg"),
    "windows_7": pick(f"{DL}/win7_start_orb.svg"),
    "windowsvista": pick(f"{HD}/windowsvista.png"),
    "windowsxp": pick(f"{DL}/win_classic_flag.svg"),
    "windows_xp": pick(f"{DL}/win_classic_flag.svg"),
    "windows": pick(f"{PAPIRUS}/apps/distributor-logo-windows.svg"),

    # Ferramentas & WinPE
    "clonezilla": pick(f"{SRC}/clonezilla.svg"),
    "gparted": pick(f"{PAPIRUS_DARK}/apps/gparted.svg"),
    "rescuezilla": pick(f"{SRC}/rescuezilla.png"),
    "systemrescue": pick(f"{HD}/systemrescue_hd.svg"),
    "memtest86+": pick(f"{PAPIRUS_DARK}/devices/media-memory.svg"),
    "memtest86": pick(f"{PAPIRUS_DARK}/devices/media-memory.svg"),
    "grml": pick(f"{HD}/grml_hd.svg"),
    "active": pick(f"{DL}/lsoft_logo192.png"),
    "strelec": pick(f"{PAPIRUS_DARK}/apps/deepin-repair-tools.svg"),
    "supergrub2": pick(f"{SRC}/supergrub2.svg"),

    # Pastas da raiz & submenus
    "osimages": pick(f"{PAPIRUS_DARK}/places/folder-blue-cd.svg"),
    "antivirus": pick(f"{PAPIRUS_DARK}/apps/security-high.svg"),
    "backup": pick(f"{PAPIRUS_DARK}/places/folder-blue-backup.svg"),
    "bootrepair": pick(f"{PAPIRUS_DARK}/apps/mx-boot-repair.svg"),
    "diagnostics": pick(f"{PAPIRUS_DARK}/apps/cpu-x.svg"),
    "partitions": pick(f"{PAPIRUS_DARK}/apps/gnome-disks.svg"),
    "passwords": pick(f"{PAPIRUS_DARK}/apps/passwords.svg"),
    "recovery": pick(f"{PAPIRUS_DARK}/apps/mintbackup.svg"),
    "ferramentas_boot": pick(f"{PAPIRUS_DARK}/apps/applications-utilities.svg"),
    "linux": pick(f"{PAPIRUS_DARK}/places/folder-linux.svg"),
    "winpe_resgate": pick(f"{PAPIRUS_DARK}/apps/system-software-install.svg"),
    "vtoydir": pick(f"{PAPIRUS_DARK}/places/folder.svg"),

    # Ferramentas internas do MediCat (100% SVG HD, zero caixa branca, alto contraste)
    "malwarebytes": pick(f"{HD}/malwarebytes_hd.svg"),
    "acronisbackup": pick(f"{HD}/acronis_hd.svg"),
    "acronistrueimage": pick(f"{HD}/acronis_hd.svg"),
    "acronisdiskdirector": pick(f"{PAPIRUS_DARK}/apps/disk-utility.svg"),
    "aomeibackupper": pick(f"{PAPIRUS_DARK}/apps/timeshift.svg"),
    "aomeipartitionassistant": pick(f"{PAPIRUS_DARK}/apps/deepin-diskmanager.svg"),
    "bootitbaremetal": pick(f"{PAPIRUS_DARK}/apps/grub-customizer.svg"),
    "bootrepairdisk": pick(f"{PAPIRUS_DARK}/apps/mx-boot-repair.svg"),
    "diskgenius": pick(f"{PAPIRUS_DARK}/apps/disk-manager.svg"),
    "easeusdatarecovery": pick(f"{PAPIRUS_DARK}/apps/kbackup.svg"),
    "easeuspartitionmaster": pick(f"{PAPIRUS_DARK}/apps/gparted.svg"),
    "easeustodobackup": pick(f"{PAPIRUS_DARK}/apps/deja-dup.svg"),
    "easyuefi": pick(f"{PAPIRUS_DARK}/apps/preferences-system.svg"),
    "elcomsoft": pick(f"{PAPIRUS_DARK}/apps/1password.svg"),
    "ghost": pick(f"{PAPIRUS_DARK}/apps/grsync.svg"),
    "hdat2": pick(f"{PAPIRUS_DARK}/apps/diskmonitor.svg"),
    "lockpick": pick(f"{PAPIRUS_DARK}/apps/password-manager.svg"),
    "macriumreflect": pick(f"{PAPIRUS_DARK}/apps/mintbackup.svg"),
    "minitoolpartitionwizard": pick(f"{PAPIRUS_DARK}/apps/gnome-disks.svg"),
    "minitoolpowerdatarecovery": pick(f"{PAPIRUS_DARK}/apps/kdisknav.svg"),
    "minitoolshadowmaker": pick(f"{PAPIRUS_DARK}/apps/com.synology.CloudStationBackup.svg"),
    "niubi": pick(f"{PAPIRUS_DARK}/apps/kdiskfree.svg"),
    "OO": pick(f"{PAPIRUS_DARK}/apps/system-save-session.svg"),
    "paragonharddiskmanager": pick(f"{PAPIRUS_DARK}/devices/drive-harddisk.svg"),
    "partedmagic": pick(f"{PAPIRUS_DARK}/apps/gparted.svg"),
    "rescatux": pick(f"{PAPIRUS_DARK}/apps/deepin-repair-tools.svg"),
    "shredos": pick(f"{PAPIRUS_DARK}/apps/bleachbit.svg"),
    "spinrite": pick(f"{PAPIRUS_DARK}/apps/kdiskmark.svg"),
    "ubcd": pick(f"{PAPIRUS_DARK}/apps/utilities-system-monitor.svg"),

    # Submenus & botoes Ventoy
    "vtoy_normal": pick(f"{PAPIRUS_DARK}/apps/appimagekit-Play.svg"),
    "vtoy_grub2": pick(f"{PAPIRUS_DARK}/apps/utilities-terminal.svg"),
    "vtoy_wimboot": pick(f"{PAPIRUS_DARK}/apps/system-software-install.svg"),
    "sel_wim": pick(f"{PAPIRUS_DARK}/apps/system-software-install.svg"),
    "vtoy_memdisk": pick(f"{PAPIRUS_DARK}/devices/media-memory.svg"),
    "checksum_md5": pick(f"{PAPIRUS_DARK}/apps/security-high.svg"),
    "checksum_sha1": pick(f"{PAPIRUS_DARK}/apps/security-high.svg"),
    "checksum_sha256": pick(f"{PAPIRUS_DARK}/apps/security-high.svg"),
    "checksum_sha512": pick(f"{PAPIRUS_DARK}/apps/security-high.svg"),
    "sel_persistence": pick(f"{PAPIRUS_DARK}/devices/media-flash.svg"),
    "debug_power": pick(f"{PAPIRUS_DARK}/apps/system-shutdown.svg"),
    "debug_halt": pick(f"{PAPIRUS_DARK}/apps/system-shutdown.svg"),
    "debug_reboot": pick(f"{PAPIRUS_DARK}/apps/system-reboot.svg"),
    "F4boot": pick(f"{PAPIRUS_DARK}/apps/display-brightness.svg"),
    "F5tool": pick(f"{PAPIRUS_DARK}/apps/preferences-system.svg"),
    "debug_efisetup": pick(f"{PAPIRUS_DARK}/apps/preferences-system.svg"),
    "debug_hwinfo": pick(f"{PAPIRUS_DARK}/apps/cpu-x.svg"),
    "debug_menu_lang": pick(f"{PAPIRUS_DARK}/apps/preferences-desktop-locale.svg"),
    "sel_auto_install": pick(f"{PAPIRUS_DARK}/apps/system-software-install.svg"),
    "vtoydisk": pick(f"{PAPIRUS_DARK}/devices/drive-harddisk.svg"),
    "boot_xorboot": pick(f"{PAPIRUS_DARK}/apps/grub-customizer.svg"),
    "vhd": pick(f"{PAPIRUS_DARK}/mimetypes/application-x-vhd-disk.svg", f"{PAPIRUS}/mimetypes/application-x-vhd-disk.svg", f"{PAPIRUS_DARK}/devices/drive-harddisk.svg"),
    "vtoyvhd": pick(f"{PAPIRUS_DARK}/devices/drive-harddisk.svg"),
    "win11vhd": pick(f"{SRC}/windows11.svg"),
    "iso": pick(f"{PAPIRUS_DARK}/mimetypes/application-x-cd-image.svg", f"{PAPIRUS_DARK}/places/folder-blue-cd.svg"),
    "utility": pick(f"{PAPIRUS_DARK}/apps/applications-utilities.svg"),

    # Todos os ~150 icones nativos, tipos de arquivo, F5 Tools, debug_* e distros extras
    "7z": pick(f"{PAPIRUS_DARK}/mimetypes/application-7zip.svg"),
    "O&O": pick(f"{PAPIRUS_DARK}/apps/system-save-session.svg"),
    "acronis": pick(f"{HD}/acronis_hd.svg"),
    "android": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-android.svg"),
    "antergos": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-archlinux.svg"),
    "aomei": pick(f"{PAPIRUS_DARK}/apps/deepin-diskmanager.svg"),
    "archlinux": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-archlinux.svg"),
    "bin": pick(f"{PAPIRUS_DARK}/mimetypes/application-x-executable.svg"),
    "boot": pick(f"{PAPIRUS_DARK}/apps/grub-customizer.svg"),
    "boot_disk": pick(f"{PAPIRUS_DARK}/devices/drive-harddisk.svg"),
    "boot_g4d": pick(f"{PAPIRUS_DARK}/apps/grub-customizer.svg"),
    "boot_uefi": pick(f"{PAPIRUS_DARK}/apps/preferences-system.svg"),
    "boot_windows": pick(f"{PAPIRUS}/apps/distributor-logo-windows.svg"),
    "c": pick(f"{PAPIRUS_DARK}/mimetypes/text-x-csrc.svg"),
    "cancel": pick(f"{PAPIRUS_DARK}/24x24/actions/dialog-cancel.svg", "/usr/share/icons/Papirus-Dark/24x24/actions/dialog-cancel.svg"),
    "centos": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-rhel.svg"),
    "cfg": pick(f"{PAPIRUS_DARK}/mimetypes/text-x-script.svg"),
    "chakra": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-archlinux.svg"),
    "check": pick("/usr/share/icons/Papirus-Dark/24x24/actions/dialog-ok.svg"),
    "cmd": pick(f"{PAPIRUS_DARK}/apps/utilities-terminal.svg"),
    "copy": pick("/usr/share/icons/Papirus-Dark/24x24/actions/edit-copy.svg"),
    "crt": pick(f"{PAPIRUS_DARK}/mimetypes/application-certificate.svg"),
    "datarecovery": pick(f"{PAPIRUS_DARK}/apps/kbackup.svg"),
    "debug_autoinstall": pick(f"{PAPIRUS_DARK}/apps/system-software-install.svg"),
    "debug_automemdisk": pick(f"{PAPIRUS_DARK}/devices/media-memory.svg"),
    "debug_bootconf_replace": pick(f"{PAPIRUS_DARK}/apps/grub-customizer.svg"),
    "debug_control": pick(f"{PAPIRUS_DARK}/apps/preferences-system.svg"),
    "debug_custom_boot": pick(f"{PAPIRUS_DARK}/apps/grub-customizer.svg"),
    "debug_dud": pick(f"{PAPIRUS_DARK}/apps/system-software-install.svg"),
    "debug_gui_mode": pick(f"{PAPIRUS_DARK}/apps/display-brightness.svg"),
    "debug_imageblacklist": pick(f"{PAPIRUS_DARK}/apps/security-high.svg"),
    "debug_imagelist": pick(f"{PAPIRUS_DARK}/mimetypes/application-x-cd-image.svg"),
    "debug_injection": pick(f"{PAPIRUS_DARK}/apps/applications-utilities.svg"),
    "debug_json": pick(f"{PAPIRUS_DARK}/mimetypes/application-json.svg"),
    "debug_kbd": pick(f"{PAPIRUS_DARK}/apps/org.xfce.settings.keyboard.svg"),
    "debug_krdlayout": pick(f"{PAPIRUS_DARK}/apps/org.xfce.settings.keyboard.svg"),
    "debug_menualias": pick(f"{PAPIRUS_DARK}/apps/accessories-character-map.svg"),
    "debug_menuclass": pick(f"{PAPIRUS_DARK}/apps/preferences-desktop-theme-global.svg"),
    "debug_persistence": pick(f"{PAPIRUS_DARK}/devices/media-flash.svg"),
    "debug_pwd": pick(f"{PAPIRUS_DARK}/apps/passwords.svg"),
    "debug_resolution": pick(f"{PAPIRUS_DARK}/apps/display-brightness.svg"),
    "debug_screen_mode": pick(f"{PAPIRUS_DARK}/apps/display-brightness.svg"),
    "debug_text_mode": pick(f"{PAPIRUS_DARK}/apps/utilities-terminal.svg"),
    "debug_theme": pick(f"{PAPIRUS_DARK}/apps/preferences-desktop-theme-global.svg"),
    "debug_util": pick(f"{PAPIRUS_DARK}/apps/applications-utilities.svg"),
    "debug_videomode": pick(f"{PAPIRUS_DARK}/apps/display-brightness.svg"),
    "deepin": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-deepin.svg"),
    "devuan": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-devuan.svg"),
    "dir": pick(f"{PAPIRUS_DARK}/places/folder.svg"),
    "doc": pick(f"{PAPIRUS_DARK}/mimetypes/application-msword.svg"),
    "elementaryos": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-pureos.svg"),
    "elive": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-debian.svg"),
    "endeavouros": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-endeavouros.svg"),
    "exe": pick(f"{PAPIRUS_DARK}/mimetypes/application-x-ms-dos-executable.svg"),
    "extix": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-ubuntu.svg"),
    "file": pick(f"{PAPIRUS_DARK}/mimetypes/text-x-generic.svg"),
    "fm": pick(f"{PAPIRUS_DARK}/apps/system-file-manager.svg"),
    "frag": pick(f"{PAPIRUS_DARK}/apps/kdiskfree.svg"),
    "freebsd": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-freebsd.svg"),
    "gentoo": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-calculate-linux.svg"),
    "gkb": pick(f"{PAPIRUS_DARK}/apps/org.xfce.settings.keyboard.svg"),
    "halt": pick(f"{PAPIRUS_DARK}/apps/system-shutdown.svg"),
    "hdd": pick(f"{PAPIRUS_DARK}/devices/drive-harddisk.svg"),
    "helenos": pick(f"{PAPIRUS_DARK}/apps/preferences-system.svg"),
    "help": pick(f"{PAPIRUS_DARK}/apps/help-browser.svg"),
    "img": pick(f"{PAPIRUS_DARK}/mimetypes/application-x-raw-disk-image.svg"),
    "info": pick("/usr/share/icons/Papirus-Dark/24x24/actions/help-about.svg"),
    "ipfire": pick(f"{PAPIRUS_DARK}/apps/security-high.svg"),
    "iso_file": pick(f"{PAPIRUS_DARK}/mimetypes/application-x-cd-image.svg"),
    "kaos": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-archlinux.svg"),
    "knoppix": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-knoppix.svg"),
    "konboot": pick(f"{PAPIRUS_DARK}/apps/1password.svg"),
    "korora": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-korora.svg"),
    "kubuntu": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-ubuntu.svg"),
    "lang": pick(f"{PAPIRUS_DARK}/apps/preferences-desktop-locale.svg"),
    "logout": pick(f"{PAPIRUS_DARK}/apps/system-log-out.svg"),
    "lua": pick(f"{PAPIRUS_DARK}/mimetypes/text-x-lua.svg"),
    "lubuntu": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-lubuntu.svg"),
    "macOS": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-mac.svg"),
    "macosx": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-mac.svg"),
    "mageia": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-openmandriva.svg"),
    "manjaro": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-manjaro.svg"),
    "medicat": pick(f"{PAPIRUS_DARK}/apps/deepin-repair-tools.svg"),
    "mem": pick(f"{PAPIRUS_DARK}/devices/media-memory.svg"),
    "memtest": pick(f"{PAPIRUS_DARK}/devices/media-memory.svg"),
    "mod": pick(f"{PAPIRUS_DARK}/mimetypes/application-x-sharedlib.svg"),
    "mode_text": pick(f"{PAPIRUS_DARK}/apps/utilities-terminal.svg"),
    "mp3": pick(f"{PAPIRUS_DARK}/mimetypes/audio-x-generic.svg"),
    "mp4": pick(f"{PAPIRUS_DARK}/mimetypes/video-x-generic.svg"),
    "ms-dos": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-ms-dos.svg"),
    "net": pick(f"{PAPIRUS_DARK}/apps/preferences-system-network.svg"),
    "netbsd": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-netbsd.svg"),
    "nt5": pick(f"{PAPIRUS}/apps/distributor-logo-windows.svg"),
    "nt6": pick(f"{PAPIRUS}/apps/distributor-logo-windows.svg"),
    "openbsd": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-openbsd.svg"),
    "opensuse": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-opensuse.svg"),
    "os": pick(f"{PAPIRUS_DARK}/apps/display-brightness.svg"),
    "part": pick(f"{PAPIRUS_DARK}/apps/gparted.svg"),
    "partitionassistant": pick(f"{PAPIRUS_DARK}/apps/deepin-diskmanager.svg"),
    "pass": pick(f"{PAPIRUS_DARK}/apps/passwords.svg"),
    "passcape": pick(f"{PAPIRUS_DARK}/apps/password-manager.svg"),
    "pclinuxos": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-pclinuxos.svg"),
    "pcunlocker": pick(f"{PAPIRUS_DARK}/apps/1password.svg"),
    "pf2": pick(f"{PAPIRUS_DARK}/mimetypes/font-x-generic.svg"),
    "pmagic": pick(f"{PAPIRUS_DARK}/apps/gparted.svg"),
    "png": pick(f"{PAPIRUS_DARK}/mimetypes/image-x-generic.svg"),
    "porteus": pick(f"{PAPIRUS_DARK}/devices/drive-removable-media-usb-pendrive.svg"),
    "power_halt": pick(f"{PAPIRUS_DARK}/apps/system-shutdown.svg"),
    "power_reboot": pick(f"{PAPIRUS_DARK}/apps/system-reboot.svg"),
    "powerdatarecovery": pick(f"{PAPIRUS_DARK}/apps/kdisknav.svg"),
    "py": pick(f"{PAPIRUS_DARK}/mimetypes/text-x-python.svg"),
    "q4os": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-q4os1.svg"),
    "reboot": pick(f"{PAPIRUS_DARK}/apps/system-reboot.svg"),
    "rename": pick("/usr/share/icons/Papirus-Dark/24x24/actions/document-edit.svg"),
    "sabayon": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-calculate-linux.svg"),
    "screen": pick(f"{PAPIRUS_DARK}/apps/display-brightness.svg"),
    "search": pick(f"{PAPIRUS_DARK}/apps/gnome-search-tool.svg"),
    "select": pick("/usr/share/icons/Papirus-Dark/24x24/actions/edit-select-all.svg"),
    "settings": pick(f"{PAPIRUS_DARK}/apps/preferences-system.svg"),
    "sh": pick(f"{PAPIRUS_DARK}/mimetypes/application-x-shellscript.svg"),
    "shadowmaker": pick(f"{PAPIRUS_DARK}/apps/com.synology.CloudStationBackup.svg"),
    "siduction": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-debian.svg"),
    "slackware": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-salentos.svg"),
    "slax": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-simply.svg"),
    "solaris": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-smartos.svg"),
    "solus": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-solus.svg"),
    "sort": pick("/usr/share/icons/Papirus-Dark/24x24/actions/view-sort-ascending.svg"),
    "space": pick(f"{PAPIRUS_DARK}/apps/kdiskfree.svg"),
    "steamos": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-steamos.svg"),
    "strcase": pick(f"{PAPIRUS_DARK}/apps/accessories-character-map.svg"),
    "symantec": pick(f"{PAPIRUS_DARK}/apps/grsync.svg"),
    "terminal": pick(f"{PAPIRUS_DARK}/apps/utilities-terminal.svg"),
    "todobackup": pick(f"{PAPIRUS_DARK}/apps/deja-dup.svg"),
    "trash": pick(f"{PAPIRUS_DARK}/places/user-trash.svg"),
    "txt": pick(f"{PAPIRUS_DARK}/mimetypes/text-plain.svg"),
    "uefi": pick(f"{PAPIRUS_DARK}/apps/preferences-system.svg"),
    "ventoy": pick(f"{PAPIRUS_DARK}/devices/drive-removable-media-usb-pendrive.svg"),
    "void": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-void.svg"),
    "vtoyefi": pick(f"{PAPIRUS_DARK}/apps/preferences-system.svg"),
    "vtoyimg": pick(f"{PAPIRUS_DARK}/mimetypes/application-x-raw-disk-image.svg"),
    "vtoyiso": pick(f"{PAPIRUS_DARK}/mimetypes/application-x-cd-image.svg"),
    "vtoyvtoy": pick(f"{PAPIRUS_DARK}/devices/drive-removable-media-usb-pendrive.svg"),
    "vtoywim": pick(f"{PAPIRUS_DARK}/apps/system-software-install.svg"),
    "wifislax": pick(f"{PAPIRUS}/apps/distributor-logo-kali-linux.svg"),
    "wim": pick(f"{PAPIRUS_DARK}/apps/system-software-install.svg"),
    "win10vhd": pick(f"{SRC}/windows10.svg"),
    "win8vhd": pick(f"{SRC}/windows10.svg"),
    "win_pe": pick(f"{PAPIRUS_DARK}/apps/system-software-install.svg"),
    "xubuntu": pick(f"{PAPIRUS_DARK}/apps/distributor-logo-xubuntu.svg"),
}

def render_icon(src_path: str, dst_path: str, canvas_size: int, inner_size: int, tint_hex: str | None = None) -> None:
    with tempfile.TemporaryDirectory() as td:
        if src_path.lower().endswith(".svg"):
            svg_to_use = src_path
            if tint_hex:
                with open(src_path, "r", encoding="utf-8") as f:
                    svg_txt = f.read()
                svg_txt = re.sub(r'fill="[^"]*"', f'fill="{tint_hex}"', svg_txt)
                if "fill=" not in svg_txt:
                    svg_txt = svg_txt.replace("<path ", f'<path fill="{tint_hex}" ')
                svg_to_use = os.path.join(td, "tinted.svg")
                with open(svg_to_use, "w", encoding="utf-8") as f:
                    f.write(svg_txt)
            tmp_png = os.path.join(td, "rendered.png")
            subprocess.run(
                ["rsvg-convert", "-w", str(inner_size), "-h", str(inner_size), "-a", svg_to_use, "-o", tmp_png],
                check=True,
            )
            im = Image.open(tmp_png).convert("RGBA")
        else:
            im = Image.open(src_path).convert("RGBA")
            im.thumbnail((inner_size, inner_size), Image.Resampling.LANCZOS)

        canvas = Image.new("RGBA", (canvas_size, canvas_size), (0, 0, 0, 0))
        x = (canvas_size - im.width) // 2
        y = (canvas_size - im.height) // 2
        canvas.paste(im, (x, y), im)
        canvas.save(dst_path, "PNG")

for d in (THEME_BIG, THEME_SM, CORP_BIG, CORP_SM):
    os.makedirs(d, exist_ok=True)

for name, src in ICON_MAP.items():
    render_icon(src, os.path.join(THEME_BIG, f"{name}.png"), 128, 120)
    render_icon(src, os.path.join(THEME_SM, f"{name}.png"), 64, 58)
    shutil.copy2(os.path.join(THEME_BIG, f"{name}.png"), os.path.join(CORP_BIG, f"{name}.png"))
    shutil.copy2(os.path.join(THEME_SM, f"{name}.png"), os.path.join(CORP_SM, f"{name}.png"))

# Special: vtoyret (FluentUI arrow_circle_left in #E0F2FE)
vtoyret_svg = f"{DL}/fluent_arrow_circle_left_48_filled.svg"
render_icon(vtoyret_svg, os.path.join(THEME_BIG, "vtoyret.png"), 128, 116, tint_hex="#E0F2FE")
render_icon(vtoyret_svg, os.path.join(THEME_SM, "vtoyret.png"), 64, 56, tint_hex="#E0F2FE")
for name in ("go-previous.png",):
    shutil.copy2(os.path.join(THEME_BIG, "vtoyret.png"), os.path.join(THEME_BIG, name))
    shutil.copy2(os.path.join(THEME_SM, "vtoyret.png"), os.path.join(THEME_SM, name))
for name in ("vtoyret.png", "go-previous.png"):
    shutil.copy2(os.path.join(THEME_BIG, "vtoyret.png"), os.path.join(CORP_BIG, name))
    shutil.copy2(os.path.join(THEME_SM, "vtoyret.png"), os.path.join(CORP_SM, name))

# Audit 100% of ALL icons in icons_big/ (259 total)
all_icons = sorted(f[:-4] for f in os.listdir(THEME_BIG) if f.endswith(".png"))
low_lum = []
white_boxes = []
for c in all_icons:
    p = os.path.join(THEME_BIG, f"{c}.png")
    im = Image.open(p).convert("RGBA")
    assert im.size == (128, 128), f"{p} size {im.size}"
    sm = os.path.join(THEME_SM, f"{c}.png")
    assert Image.open(sm).size == (64, 64), f"{sm} size"
    lums = [0.299*r + 0.587*g + 0.114*b for (r,g,b,a) in im.getdata() if a > 20]
    mean_lum = sum(lums)/len(lums) if lums else 0.0
    w, h = im.size
    corners = [im.getpixel((2,2)), im.getpixel((w-3,2)), im.getpixel((2,h-3)), im.getpixel((w-3,h-3))]
    if any(a > 200 and r > 220 and g > 220 and b > 220 for (r,g,b,a) in corners):
        white_boxes.append(c)
    if mean_lum < 75:
        low_lum.append((c, round(mean_lum, 1)))

print(f"Audited ALL {len(all_icons)} icons. white_boxes={white_boxes}, low_lum(<75)={low_lum}")

# Generate qa_all_259_hd.png
cols = 14
rows = (len(all_icons) + cols - 1) // cols
cell_w, cell_h = 165, 172
img = Image.new("RGBA", (cols * cell_w, rows * cell_h + 60), (10, 14, 20, 255))
draw = ImageDraw.Draw(img)
try:
    font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 11)
    title_font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 20)
except Exception:
    font = ImageFont.load_default()
    title_font = font

draw.text((20, 16), f"GrubUi Boot — QA 100% de TODOS os {len(all_icons)} Ícones em 128x128 HD (#0A0E14)", fill=(56, 189, 248, 255), font=title_font)

for idx, name in enumerate(all_icons):
    r, c = divmod(idx, cols)
    cx = c * cell_w + cell_w // 2
    cy = r * cell_h + 60 + 70
    p = os.path.join(THEME_BIG, f"{name}.png")
    ic = Image.open(p).convert("RGBA")
    img.paste(ic, (cx - 64, cy - 64), ic)
    lbl = name if len(name) <= 18 else name[:16] + ".."
    bbox = draw.textbbox((0, 0), lbl, font=font)
    tw = bbox[2] - bbox[0]
    draw.text((cx - tw // 2, cy + 70), lbl, fill=(226, 232, 240, 255), font=font)

out_qa = f"{MASTER}/qa_all_259_hd.png"
img.save(out_qa, "PNG")
print(f"OK: {out_qa} salvo.")
