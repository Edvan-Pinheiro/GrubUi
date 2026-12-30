#!/usr/bin/env python3
"""
GrubUi-Boots — Modern Dark Cyber-Blue GTK3 USB Installer + Visual Customization Studio
Single-screen Ventoy2Disk-inspired UX with strict USB-only safety lock.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import threading

import gi
gi.require_version("Gtk", "3.0")
from gi.repository import Gdk, GdkPixbuf, GLib, Gtk

try:
    from PIL import Image
    HAS_PIL = True
except ImportError:
    HAS_PIL = False

CSS = b"""
window {
    background-color: #050A14;
    color: #F8FAFC;
    font-family: "Inter", "Sans";
}
.header-title {
    font-size: 21px;
    font-weight: bold;
    color: #F8FAFC;
}
.header-sub {
    font-size: 12px;
    color: #94A3B8;
}
.card {
    background-color: #0D1628;
    border: 1px solid #1E3A5F;
    border-radius: 10px;
    padding: 12px;
}
.card-title {
    font-size: 13px;
    font-weight: bold;
    color: #38BDF8;
}
.card-value {
    font-size: 12px;
    color: #CBD5E1;
}
.btn-primary {
    background-image: none;
    background-color: #2563EB;
    color: #FFFFFF;
    border: 1px solid #3B82F6;
    border-radius: 8px;
    padding: 10px 18px;
    font-weight: bold;
    font-size: 13px;
}
.btn-primary:hover {
    background-color: #1D4ED8;
}
.btn-secondary {
    background-image: none;
    background-color: #0F172A;
    color: #38BDF8;
    border: 1px solid #38BDF8;
    border-radius: 8px;
    padding: 10px 18px;
    font-weight: bold;
    font-size: 13px;
}
.btn-secondary:hover {
    background-color: #1E293B;
}
.btn-small {
    background-image: none;
    background-color: #0F172A;
    color: #CBD5E1;
    border: 1px solid #334155;
    border-radius: 6px;
    padding: 5px 10px;
    font-size: 12px;
}
.btn-preset {
    background-image: none;
    background-color: #0F172A;
    color: #E2E8F0;
    border: 1px solid #1E3A5F;
    border-radius: 6px;
    padding: 5px 8px;
    font-size: 11px;
}
.btn-preset:hover {
    border-color: #38BDF8;
}
notebook > header {
    background-color: #09101E;
    border-bottom: 1px solid #1E3A5F;
}
notebook > header tab {
    background-color: #09101E;
    color: #94A3B8;
    padding: 8px 18px;
    font-weight: bold;
}
notebook > header tab:checked {
    color: #38BDF8;
    border-bottom: 2px solid #38BDF8;
}
progressbar trough {
    background-color: #0F172A;
    border-radius: 6px;
    min-height: 12px;
}
progressbar progress {
    background-color: #38BDF8;
    border-radius: 6px;
}
combobox button {
    background-image: none;
    background-color: #0F172A;
    color: #F8FAFC;
    border: 1px solid #1E3A5F;
    border-radius: 6px;
}
treeview.view {
    background-color: #09101E;
    color: #F8FAFC;
}
treeview.view:selected {
    background-color: #1D4ED8;
    color: #FFFFFF;
}
entry {
    background-color: #0F172A;
    color: #F8FAFC;
    border: 1px solid #1E3A5F;
    border-radius: 6px;
}
"""

PRESETS = [
    ("Cyber Blue",    "#38BDF8", "#2563EB", "#60A5FA", "#F8FAFC", "#38BDF8", "#38BDF8", "#00E5FF", "#7DD3FC"),
    ("Emerald Mint",  "#10B981", "#059669", "#34D399", "#ECFDF5", "#10B981", "#10B981", "#34D399", "#6EE7B7"),
    ("Crimson Saber", "#F43F5E", "#E11D48", "#FB7185", "#FFF1F2", "#F43F5E", "#F43F5E", "#FF2A5F", "#FDA4AF"),
    ("Violet Neon",   "#A855F7", "#7C3AED", "#C084FC", "#FAF5FF", "#A855F7", "#A855F7", "#C026D3", "#D8B4FE"),
    ("Amber Gold",    "#F59E0B", "#D97706", "#FBBF24", "#FFFBEB", "#F59E0B", "#F59E0B", "#FCD34D", "#FDE68A"),
    ("Arctic Mono",   "#E2E8F0", "#475569", "#94A3B8", "#FFFFFF", "#CBD5E1", "#E2E8F0", "#F8FAFC", "#CBD5E1"),
]

STRINGS = {
    "en": {
        "title": "GrubUi Boots — USB Installer",
        "subtitle": "GrubUi Engine + Boots Multiboot (Ventoy 1.1.19 | Any USB Size)",
        "tab_install": "Install",
        "tab_custom": "Customize",
        "usb_label": "USB Storage Device",
        "refresh": "Refresh",
        "no_usb": "No USB storage devices detected",
        "local_pkg": "Local Package",
        "pkg_ver": "GrubUi-Boots v2.1 (Ventoy 1.1.19)",
        "pkg_sb": "Secure Boot: MOK Signed Ready",
        "pkg_plug": "Plug-and-drop: ISOs work in any folder",
        "usb_status": "USB Device Status",
        "adv_opts": "Advanced Options (GPT/MBR, Filesystem)",
        "part_lbl": "Partition Style:",
        "fs_lbl": "Filesystem:",
        "iso_lbl": "Optional ISO Folder:",
        "browse": "Browse",
        "btn_install": "Install (Format USB)",
        "btn_update": "Update (Keep ISOs)",
        "ready": "Ready. Select a USB drive to begin.",
        "confirm_title": "Confirm USB Format",
        "confirm_msg": "ALL DATA on {dev} ({info}) will be erased.\n\nProceed with fresh installation ({part}, {fs})?",
        "running": "Running installation... Please wait.",
        "done": "Completed successfully! USB is safely unmounted.",
        "err": "Error: ",
        "wp_sec": "Wallpaper (Auto 1920x1080 PNG)",
        "wp_choose": "Choose Image",
        "wp_reset": "Reset Default",
        "style_sec": "Interface Colors and Style",
        "presets_lbl": "1-Click Presets:",
        "accent_lbl": "Accent Color:",
        "sel_lbl": "Selection Bar:",
        "alpha_lbl": "Card Opacity (%):",
        "diag_lbl": "Enable Diagonal Wallpaper Panel",
        "title_lbl": "Boot Title:",
        "stick_sec": "Stick Man Animation (60 FPS)",
        "stick_en": "Enable Stick Man",
        "stick_body": "Body:",
        "stick_scarf": "Scarf:",
        "stick_saber": "Saber / Beam:",
        "stick_speed": "Speed (%):",
        "tab_icons": "Icons, Wallpapers and Folders",
        "search_ph": "Search class, folder, or keyword...",
        "add_sys": "+ Add System / Folder",
        "hidden_dirs_btn": "Hidden Folders (.ventoyignore)",
        "hidden_dirs_title": "Hidden Folders (.ventoyignore)",
        "hidden_dirs_desc": "Folders marked as hidden receive a .ventoyignore file on the USB drive so Ventoy skips them.",
        "folder_path_ph": "/FolderName or /OSimages/Subfolder",
        "hide_btn": "Hide Folder",
        "unhide_btn": "Unhide (Remove)",
        "remove_entry": "Remove from List",
        "add_sys_title": "Add System or Folder Rule",
        "cls_name_lbl": "Class Name (e.g. myos or dir_custom):",
        "kw_lbl": "ISO Keyword or Folder Path (e.g. myos-live or /MyFolder):",
        "alias_lbl": "Display Name (optional, menu_alias):",
        "tip_lbl": "Caption / Tip (optional, menu_tip):",
        "folder_meta_card": "Display Name and Caption (Folders / Items)",
        "save_meta": "Stage Name/Tip",
        "icon_card": "System Icon (64x64 + 128x128 PNG)",
        "chg_icon": "Change Icon",
        "rst_btn": "Reset",
        "wp_diag_card": "Diagonal Wallpaper (864x1080 Baseline JPEG)",
        "chg_wp": "Change Wallpaper",
        "builtin_lbl": "Built-in / Theme",
        "wp_fallback": "Fallback: default.jpg (no dedicated wallpaper)",
        "custom_staged": "Custom staged: ",
    },
    "pt": {
        "title": "Instalador USB",
        "subtitle": "Ventoy 1.1.19 + Tema 60 FPS Zero-Flicker (Qualquer Tamanho de USB)",
        "tab_install": "Instalar",
        "tab_custom": "Personalizar",
        "usb_label": "Unidade USB",
        "refresh": "Atualizar",
        "no_usb": "Nenhuma unidade USB detectada",
        "local_pkg": "Pacote Local",
        "pkg_ver": "Versão v2.1 (Ventoy 1.1.19)",
        "pkg_sb": "Secure Boot: Assinado com MOK",
        "pkg_plug": "Plug-and-drop: ISOs funcionam em qualquer pasta",
        "usb_status": "Status do Dispositivo USB",
        "adv_opts": "Opções Avançadas (GPT/MBR, Sistema de Arquivos)",
        "part_lbl": "Tabela de Partições:",
        "fs_lbl": "Sistema de Arquivos:",
        "iso_lbl": "Pasta de ISOs (opcional):",
        "browse": "Procurar",
        "btn_install": "Instalar (Formatar USB)",
        "btn_update": "Atualizar (Preservar ISOs)",
        "ready": "Pronto. Selecione uma unidade USB para iniciar.",
        "confirm_title": "Confirmar Formatação do USB",
        "confirm_msg": "TODOS OS DADOS em {dev} ({info}) serão apagados.\n\nContinuar com a instalação nova ({part}, {fs})?",
        "running": "Executando instalação... Aguarde.",
        "done": "Concluído com sucesso! USB desmontado com segurança.",
        "err": "Erro: ",
        "wp_sec": "Papel de Parede (Auto 1920x1080 PNG)",
        "wp_choose": "Escolher Imagem",
        "wp_reset": "Restaurar Padrão",
        "style_sec": "Cores e Estilo da Interface",
        "presets_lbl": "Presets de 1 Clique:",
        "accent_lbl": "Cor Principal:",
        "sel_lbl": "Barra de Seleção:",
        "alpha_lbl": "Transparência do Card (%):",
        "diag_lbl": "Ativar Painel Diagonal de Wallpaper",
        "title_lbl": "Título do Boot:",
        "stick_sec": "Boneco de Palito (Stick Man 60 FPS)",
        "stick_en": "Ativar Boneco de Palito",
        "stick_body": "Corpo:",
        "stick_scarf": "Cachecol:",
        "stick_saber": "Sabre / Feixe:",
        "stick_speed": "Velocidade (%):",
        "tab_icons": "Ícones, Wallpapers e Pastas",
        "search_ph": "Buscar classe, pasta ou palavra-chave...",
        "add_sys": "+ Adicionar Sistema / Pasta",
        "hidden_dirs_btn": "Pastas Ocultas (.ventoyignore)",
        "hidden_dirs_title": "Pastas Ocultas (.ventoyignore)",
        "hidden_dirs_desc": "Pastas ocultas recebem o arquivo nativo .ventoyignore no USB para o Ventoy ignorar o conteúdo.",
        "folder_path_ph": "/MinhaPasta ou /OSimages/Subpasta",
        "hide_btn": "Ocultar Pasta",
        "unhide_btn": "Reexibir (Remover)",
        "remove_entry": "Remover da Lista",
        "add_sys_title": "Adicionar Sistema ou Pasta",
        "cls_name_lbl": "Nome da Classe (ex.: myos ou dir_custom):",
        "kw_lbl": "Palavra-chave do ISO ou Caminho da Pasta (ex.: /MeusSistemas):",
        "alias_lbl": "Nome de Exibição (opcional, menu_alias):",
        "tip_lbl": "Legenda (opcional, menu_tip):",
        "folder_meta_card": "Nome de Exibição e Legenda (Pastas / Itens)",
        "save_meta": "Salvar Nome/Legenda",
        "icon_card": "Ícone do Sistema (64x64 + 128x128 PNG)",
        "chg_icon": "Trocar Ícone",
        "rst_btn": "Restaurar Padrão",
        "wp_diag_card": "Wallpaper Diagonal (864x1080 JPEG Baseline)",
        "chg_wp": "Trocar Wallpaper",
        "builtin_lbl": "Nativo / Tema",
        "wp_fallback": "Padrão: default.jpg (sem wallpaper dedicado)",
        "custom_staged": "Personalizado: ",
    },
}


def hex_to_rgba(hex_str: str) -> Gdk.RGBA:
    rgba = Gdk.RGBA()
    rgba.parse(hex_str)
    return rgba


def rgba_to_hex(rgba: Gdk.RGBA) -> str:
    r = max(0, min(255, int(round(rgba.red * 255))))
    g = max(0, min(255, int(round(rgba.green * 255))))
    b = max(0, min(255, int(round(rgba.blue * 255))))
    return f"#{r:02X}{g:02X}{b:02X}"


def hex_to_rgb_tuple(hex_str: str):
    h = hex_str.lstrip("#")
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16))


def recolor_png(src_path: str, dst_path: str, target_hex: str):
    if not HAS_PIL or not os.path.exists(src_path):
        return
    tr, tg, tb = hex_to_rgb_tuple(target_hex)
    im = Image.open(src_path).convert("RGBA")
    px = im.load()
    w, h = im.size
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a == 0:
                continue
            # Preserve dark interior, recolor bright border/bar pixels
            lum = (r * 299 + g * 587 + b * 114) // 1000
            sat = max(r, g, b) - min(r, g, b)
            if sat > 25 or lum > 70:
                scale = max(r, g, b) / 255.0
                nr = min(255, int(tr * scale))
                ng = min(255, int(tg * scale))
                nb = min(255, int(tb * scale))
                px[x, y] = (nr, ng, nb, a)
    im.save(dst_path, "PNG", compress_level=1)


def convert_wallpaper_1080p(src_path: str, dst_path: str):
    if not HAS_PIL:
        shutil.copy2(src_path, dst_path)
        return
    im = Image.open(src_path).convert("RGB")
    sw, sh = im.size
    tw, th = 1920, 1080
    src_ratio = sw / sh
    dst_ratio = tw / th
    if src_ratio > dst_ratio:
        nw = int(sh * dst_ratio)
        left = (sw - nw) // 2
        im = im.crop((left, 0, left + nw, sh))
    else:
        nh = int(sw / dst_ratio)
        top = (sh - nh) // 2
        im = im.crop((0, top, sw, top + nh))
    im = im.resize((tw, th), Image.Resampling.LANCZOS)
    im.save(dst_path, "PNG", compress_level=1)


def convert_icon_pngs(src_path: str, dst_64: str, dst_128: str):
    if src_path.lower().endswith(".svg"):
        for size, dst in ((64, dst_64), (128, dst_128)):
            pb = GdkPixbuf.Pixbuf.new_from_file_at_scale(src_path, size, size, True)
            if HAS_PIL:
                tmp_png = dst + ".tmp.png"
                pb.savev(tmp_png, "png", [], [])
                im = Image.open(tmp_png).convert("RGBA")
                canvas = Image.new("RGBA", (size, size), (0, 0, 0, 0))
                canvas.paste(im, ((size - im.width) // 2, (size - im.height) // 2), im)
                canvas.save(dst, "PNG", compress_level=1)
                os.remove(tmp_png)
            else:
                pb.savev(dst, "png", [], [])
        return
    if not HAS_PIL:
        shutil.copy2(src_path, dst_64)
        shutil.copy2(src_path, dst_128)
        return
    im = Image.open(src_path).convert("RGBA")
    for size, dst in ((64, dst_64), (128, dst_128)):
        canvas = Image.new("RGBA", (size, size), (0, 0, 0, 0))
        im_copy = im.copy()
        im_copy.thumbnail((size, size), Image.Resampling.LANCZOS)
        canvas.paste(im_copy, ((size - im_copy.width) // 2, (size - im_copy.height) // 2), im_copy)
        canvas.save(dst, "PNG", compress_level=1)


def convert_diagonal_wallpaper_jpg(src_path: str, dst_path: str):
    if not HAS_PIL:
        shutil.copy2(src_path, dst_path)
        return
    im = Image.open(src_path)
    if im.mode in ("RGBA", "LA", "P"):
        bg = Image.new("RGB", im.size, (5, 10, 20))
        rgba = im.convert("RGBA")
        bg.paste(rgba, (0, 0), rgba)
        im = bg
    else:
        im = im.convert("RGB")
    sw, sh = im.size
    tw, th = 864, 1080
    src_ratio = sw / sh
    dst_ratio = tw / th
    if src_ratio > dst_ratio:
        nw = int(sh * dst_ratio)
        left = (sw - nw) // 2
        im = im.crop((left, 0, left + nw, sh))
    else:
        nh = int(sw / dst_ratio)
        top = (sh - nh) // 2
        im = im.crop((0, top, sw, top + nh))
    im = im.resize((tw, th), Image.Resampling.LANCZOS)
    im.save(dst_path, "JPEG", quality=86, progressive=False, optimize=False)


class InstallerWindow(Gtk.Window):
    def __init__(self, base_dir: str, lang: str, brand: str):
        self.s = STRINGS[lang]
        self.base_dir = base_dir
        self.lang = lang
        self.brand = brand
        self.theme_name = "grubui_boots"
        self.theme_dir = self._resolve_theme_dir(base_dir)
        self.default_title = "GrubUi"
        win_title = f"{self.default_title} — {self.s['title']}" if lang == "pt" else self.s["title"]

        super().__init__(title=win_title)
        self.usb_devices = []
        self.busy = False
        self.custom_wp_path = None
        self.custom_icons = {}
        self.custom_wallpapers = {}
        self.added_menu_classes = []
        self.added_menu_aliases = []
        self.added_menu_tips = []
        self.hidden_folders = {}
        self.selected_class = None

        self.set_default_size(740, 580)
        self.set_resizable(False)
        self.set_position(Gtk.WindowPosition.CENTER)

        icon_candidates = [
            os.path.join(base_dir, "payload", "grubui_boots_icon.png"),
            os.path.join(self.theme_dir, "icons_big", "grubui.png"),
            os.path.join(os.path.dirname(os.path.dirname(base_dir)), "docs", "assets", "icone_512.png"),
            os.path.join(base_dir, "payload", "autorun.ico"),
        ]
        ico_path = next((p for p in icon_candidates if p and os.path.exists(p)), "")
        if os.path.exists(ico_path):
            try:
                self.set_icon_from_file(ico_path)
            except Exception:
                pass

        provider = Gtk.CssProvider()
        provider.load_from_data(CSS)
        Gtk.StyleContext.add_provider_for_screen(
            Gdk.Screen.get_default(), provider, Gtk.STYLE_PROVIDER_PRIORITY_APPLICATION
        )

        root = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=10)
        root.set_margin_top(14)
        root.set_margin_bottom(14)
        root.set_margin_start(18)
        root.set_margin_end(18)
        self.add(root)

        # Header
        hdr = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=12)
        if os.path.exists(ico_path):
            try:
                pb = GdkPixbuf.Pixbuf.new_from_file_at_scale(ico_path, 40, 40, True)
                hdr.pack_start(Gtk.Image.new_from_pixbuf(pb), False, False, 0)
            except Exception:
                pass
        hdr_txt = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=2)
        lbl_t = Gtk.Label(label=win_title, xalign=0)
        lbl_t.get_style_context().add_class("header-title")
        lbl_s = Gtk.Label(label=self.s["subtitle"], xalign=0)
        lbl_s.get_style_context().add_class("header-sub")
        hdr_txt.pack_start(lbl_t, False, False, 0)
        hdr_txt.pack_start(lbl_s, False, False, 0)
        hdr.pack_start(hdr_txt, True, True, 0)
        root.pack_start(hdr, False, False, 0)

        notebook = Gtk.Notebook()
        root.pack_start(notebook, True, True, 0)

        # ==================== TAB 1: INSTALL ====================
        tab1 = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=12)
        tab1.set_margin_top(12)
        tab1.set_margin_bottom(8)
        tab1.set_margin_start(4)
        tab1.set_margin_end(4)

        usb_box = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
        usb_lbl = Gtk.Label(label=self.s["usb_label"] + ":", xalign=0)
        self.usb_combo = Gtk.ComboBoxText()
        self.usb_combo.connect("changed", self.on_usb_changed)
        btn_ref = Gtk.Button(label=self.s["refresh"])
        btn_ref.get_style_context().add_class("btn-small")
        btn_ref.connect("clicked", lambda *_: self.scan_usb())
        usb_box.pack_start(usb_lbl, False, False, 0)
        usb_box.pack_start(self.usb_combo, True, True, 0)
        usb_box.pack_start(btn_ref, False, False, 0)
        tab1.pack_start(usb_box, False, False, 0)

        cards = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=12)
        cards.set_homogeneous(True)

        c1 = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=5)
        c1.get_style_context().add_class("card")
        c1_t = Gtk.Label(label=self.s["local_pkg"], xalign=0)
        c1_t.get_style_context().add_class("card-title")
        c1.pack_start(c1_t, False, False, 0)
        for txt in (self.s["pkg_ver"], self.s["pkg_sb"], self.s["pkg_plug"]):
            l = Gtk.Label(label=txt, xalign=0)
            l.get_style_context().add_class("card-value")
            l.set_line_wrap(True)
            c1.pack_start(l, False, False, 0)
        cards.pack_start(c1, True, True, 0)

        c2 = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=5)
        c2.get_style_context().add_class("card")
        c2_t = Gtk.Label(label=self.s["usb_status"], xalign=0)
        c2_t.get_style_context().add_class("card-title")
        c2.pack_start(c2_t, False, False, 0)
        self.lbl_usb_model = Gtk.Label(label="-", xalign=0)
        self.lbl_usb_model.get_style_context().add_class("card-value")
        self.lbl_usb_part = Gtk.Label(label="-", xalign=0)
        self.lbl_usb_part.get_style_context().add_class("card-value")
        self.lbl_usb_serial = Gtk.Label(label="-", xalign=0)
        self.lbl_usb_serial.get_style_context().add_class("card-value")
        c2.pack_start(self.lbl_usb_model, False, False, 0)
        c2.pack_start(self.lbl_usb_part, False, False, 0)
        c2.pack_start(self.lbl_usb_serial, False, False, 0)
        cards.pack_start(c2, True, True, 0)
        tab1.pack_start(cards, False, False, 0)

        exp = Gtk.Expander(label=self.s["adv_opts"])
        opt_box = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=12)
        opt_box.set_margin_top(6)
        opt_box.pack_start(Gtk.Label(label=self.s["part_lbl"]), False, False, 0)
        self.part_combo = Gtk.ComboBoxText()
        self.part_combo.append("gpt", "GPT (UEFI)")
        self.part_combo.append("mbr", "MBR (BIOS)")
        self.part_combo.set_active_id("gpt")
        opt_box.pack_start(self.part_combo, False, False, 0)

        opt_box.pack_start(Gtk.Label(label=self.s["fs_lbl"]), False, False, 0)
        self.fs_combo = Gtk.ComboBoxText()
        self.fs_combo.append("exfat", "exFAT")
        self.fs_combo.append("ntfs", "NTFS")
        self.fs_combo.set_active_id("exfat")
        opt_box.pack_start(self.fs_combo, False, False, 0)
        exp.add(opt_box)
        tab1.pack_start(exp, False, False, 0)

        self.iso_entry = None
        if brand == "custom":
            iso_box = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
            iso_box.pack_start(Gtk.Label(label=self.s["iso_lbl"]), False, False, 0)
            self.iso_entry = Gtk.Entry()
            btn_br = Gtk.Button(label=self.s["browse"])
            btn_br.get_style_context().add_class("btn-small")
            btn_br.connect("clicked", self.on_browse_iso)
            iso_box.pack_start(self.iso_entry, True, True, 0)
            iso_box.pack_start(btn_br, False, False, 0)
            tab1.pack_start(iso_box, False, False, 0)

        self.progress = Gtk.ProgressBar()
        self.lbl_status = Gtk.Label(label=self.s["ready"], xalign=0)
        self.lbl_status.get_style_context().add_class("header-sub")
        tab1.pack_start(self.progress, False, False, 0)
        tab1.pack_start(self.lbl_status, False, False, 0)

        btn_row = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=12)
        btn_row.set_homogeneous(True)
        self.btn_install = Gtk.Button(label=self.s["btn_install"])
        self.btn_install.get_style_context().add_class("btn-primary")
        self.btn_install.connect("clicked", lambda *_: self.start_action("fresh"))
        self.btn_update = Gtk.Button(label=self.s["btn_update"])
        self.btn_update.get_style_context().add_class("btn-secondary")
        self.btn_update.connect("clicked", lambda *_: self.start_action("update"))
        btn_row.pack_start(self.btn_install, True, True, 0)
        btn_row.pack_start(self.btn_update, True, True, 0)
        tab1.pack_end(btn_row, False, False, 0)

        notebook.append_page(tab1, Gtk.Label(label=self.s["tab_install"]))

        # ==================== TAB 2: CUSTOMIZE STUDIO ====================
        tab2 = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=10)
        tab2.set_margin_top(10)
        tab2.set_margin_bottom(8)
        tab2.set_margin_start(4)
        tab2.set_margin_end(4)

        # 2.1 Wallpaper Card
        wp_card = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=12)
        wp_card.get_style_context().add_class("card")
        self.wp_thumb = Gtk.Image()
        self.refresh_wp_thumb()
        wp_card.pack_start(self.wp_thumb, False, False, 0)

        wp_right = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=6)
        wp_t = Gtk.Label(label=self.s["wp_sec"], xalign=0)
        wp_t.get_style_context().add_class("card-title")
        wp_right.pack_start(wp_t, False, False, 0)
        self.wp_path_lbl = Gtk.Label(label="background.png (Default)", xalign=0)
        self.wp_path_lbl.get_style_context().add_class("card-value")
        self.wp_path_lbl.set_ellipsize(2)
        wp_right.pack_start(self.wp_path_lbl, False, False, 0)
        wp_btns = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
        btn_wp = Gtk.Button(label=self.s["wp_choose"])
        btn_wp.get_style_context().add_class("btn-small")
        btn_wp.connect("clicked", self.on_choose_wp)
        btn_wp_rst = Gtk.Button(label=self.s["wp_reset"])
        btn_wp_rst.get_style_context().add_class("btn-small")
        btn_wp_rst.connect("clicked", self.on_reset_wp)
        wp_btns.pack_start(btn_wp, False, False, 0)
        wp_btns.pack_start(btn_wp_rst, False, False, 0)
        wp_right.pack_start(wp_btns, False, False, 0)
        wp_card.pack_start(wp_right, True, True, 0)
        tab2.pack_start(wp_card, False, False, 0)

        # 2.2 Colors and Style Card
        st_card = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=8)
        st_card.get_style_context().add_class("card")
        st_t = Gtk.Label(label=self.s["style_sec"], xalign=0)
        st_t.get_style_context().add_class("card-title")
        st_card.pack_start(st_t, False, False, 0)

        pre_row = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=6)
        pre_row.pack_start(Gtk.Label(label=self.s["presets_lbl"]), False, False, 0)
        for p in PRESETS:
            b = Gtk.Button(label=p[0])
            b.get_style_context().add_class("btn-preset")
            b.connect("clicked", lambda _, pr=p: self.apply_preset(pr))
            pre_row.pack_start(b, False, False, 0)
        st_card.pack_start(pre_row, False, False, 0)

        c_row = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=12)
        c_row.pack_start(Gtk.Label(label=self.s["accent_lbl"]), False, False, 0)
        self.clr_accent = Gtk.ColorButton(rgba=hex_to_rgba("#38BDF8"))
        c_row.pack_start(self.clr_accent, False, False, 0)
        c_row.pack_start(Gtk.Label(label=self.s["sel_lbl"]), False, False, 0)
        self.clr_sel = Gtk.ColorButton(rgba=hex_to_rgba("#2563EB"))
        c_row.pack_start(self.clr_sel, False, False, 0)
        c_row.pack_start(Gtk.Label(label=self.s["title_lbl"]), False, False, 0)
        self.ent_title = Gtk.Entry()
        self.ent_title.set_text(self.default_title)
        c_row.pack_start(self.ent_title, True, True, 0)
        st_card.pack_start(c_row, False, False, 0)

        a_row = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=12)
        a_row.pack_start(Gtk.Label(label=self.s["alpha_lbl"]), False, False, 0)
        self.scl_alpha = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 40, 95, 1)
        self.scl_alpha.set_value(72)
        self.scl_alpha.set_size_request(150, -1)
        a_row.pack_start(self.scl_alpha, False, False, 0)
        self.chk_diag = Gtk.CheckButton(label=self.s["diag_lbl"])
        self.chk_diag.set_active(brand == "grubui")
        a_row.pack_start(self.chk_diag, True, True, 0)
        st_card.pack_start(a_row, False, False, 0)
        tab2.pack_start(st_card, False, False, 0)

        # 2.3 Stick Man Card
        sm_card = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=8)
        sm_card.get_style_context().add_class("card")
        sm_top = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=10)
        sm_t = Gtk.Label(label=self.s["stick_sec"], xalign=0)
        sm_t.get_style_context().add_class("card-title")
        sm_top.pack_start(sm_t, True, True, 0)
        self.chk_stick = Gtk.CheckButton(label=self.s["stick_en"])
        self.chk_stick.set_active(True)
        sm_top.pack_end(self.chk_stick, False, False, 0)
        sm_card.pack_start(sm_top, False, False, 0)

        sm_row = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=10)
        sm_row.pack_start(Gtk.Label(label=self.s["stick_body"]), False, False, 0)
        self.clr_sbody = Gtk.ColorButton(rgba=hex_to_rgba("#F8FAFC"))
        sm_row.pack_start(self.clr_sbody, False, False, 0)
        sm_row.pack_start(Gtk.Label(label=self.s["stick_scarf"]), False, False, 0)
        self.clr_sscarf = Gtk.ColorButton(rgba=hex_to_rgba("#38BDF8"))
        sm_row.pack_start(self.clr_sscarf, False, False, 0)
        sm_row.pack_start(Gtk.Label(label=self.s["stick_saber"]), False, False, 0)
        self.clr_ssaber = Gtk.ColorButton(rgba=hex_to_rgba("#38BDF8"))
        sm_row.pack_start(self.clr_ssaber, False, False, 0)
        sm_row.pack_start(Gtk.Label(label=self.s["stick_speed"]), False, False, 0)
        self.scl_speed = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 50, 150, 5)
        self.scl_speed.set_value(100)
        self.scl_speed.set_size_request(110, -1)
        sm_row.pack_start(self.scl_speed, True, True, 0)
        sm_card.pack_start(sm_row, False, False, 0)
        tab2.pack_start(sm_card, False, False, 0)

        notebook.append_page(tab2, Gtk.Label(label=self.s["tab_custom"]))

        # ==================== TAB 3: ICONS AND WALLPAPERS ====================
        tab3 = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=12)
        tab3.set_margin_top(10)
        tab3.set_margin_bottom(8)
        tab3.set_margin_start(4)
        tab3.set_margin_end(4)

        # Left column: Search + List + Add System
        left_col = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=8)
        left_col.set_size_request(280, -1)

        self.search_entry = Gtk.SearchEntry()
        self.search_entry.set_placeholder_text(self.s["search_ph"])
        self.search_entry.connect("search-changed", self.on_icon_search_changed)
        left_col.pack_start(self.search_entry, False, False, 0)

        self.cls_store = Gtk.ListStore(str, str, str)  # class, keywords, markup
        self.cls_filter = self.cls_store.filter_new()
        self.cls_filter.set_visible_func(self.cls_filter_func)

        self.cls_tree = Gtk.TreeView(model=self.cls_filter)
        self.cls_tree.set_headers_visible(False)
        renderer = Gtk.CellRendererText()
        col = Gtk.TreeViewColumn("Class", renderer, markup=2)
        self.cls_tree.append_column(col)
        sel = self.cls_tree.get_selection()
        sel.connect("changed", self.on_class_selected)

        sc_win = Gtk.ScrolledWindow()
        sc_win.set_policy(Gtk.PolicyType.NEVER, Gtk.PolicyType.AUTOMATIC)
        sc_win.add(self.cls_tree)
        left_col.pack_start(sc_win, True, True, 0)

        btn_add_sys = Gtk.Button(label=self.s["add_sys"])
        btn_add_sys.get_style_context().add_class("btn-secondary")
        btn_add_sys.connect("clicked", self.on_add_system)
        left_col.pack_start(btn_add_sys, False, False, 0)

        btn_hidden_dirs = Gtk.Button(label=self.s["hidden_dirs_btn"])
        btn_hidden_dirs.get_style_context().add_class("btn-small")
        btn_hidden_dirs.connect("clicked", self.on_hidden_folders)
        left_col.pack_start(btn_hidden_dirs, False, False, 0)

        tab3.pack_start(left_col, False, False, 0)

        # Right column: Icon Card + Diagonal Wallpaper Card
        right_col = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=10)

        self.lbl_sel_cls = Gtk.Label(label="-", xalign=0)
        self.lbl_sel_cls.get_style_context().add_class("header-title")
        right_col.pack_start(self.lbl_sel_cls, False, False, 0)

        # Icon Card
        ico_card = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=14)
        ico_card.get_style_context().add_class("card")
        self.cls_icon_img = Gtk.Image()
        self.cls_icon_img.set_size_request(128, 128)
        ico_card.pack_start(self.cls_icon_img, False, False, 0)

        ico_info = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=6)
        ico_t = Gtk.Label(label=self.s["icon_card"], xalign=0)
        ico_t.get_style_context().add_class("card-title")
        ico_info.pack_start(ico_t, False, False, 0)
        self.lbl_icon_src = Gtk.Label(label="-", xalign=0)
        self.lbl_icon_src.get_style_context().add_class("card-value")
        self.lbl_icon_src.set_ellipsize(2)
        ico_info.pack_start(self.lbl_icon_src, False, False, 0)
        ico_btns = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
        btn_chg_ico = Gtk.Button(label=self.s["chg_icon"])
        btn_chg_ico.get_style_context().add_class("btn-small")
        btn_chg_ico.connect("clicked", self.on_change_cls_icon)
        btn_rst_ico = Gtk.Button(label=self.s["rst_btn"])
        btn_rst_ico.get_style_context().add_class("btn-small")
        btn_rst_ico.connect("clicked", self.on_reset_cls_icon)
        ico_btns.pack_start(btn_chg_ico, False, False, 0)
        ico_btns.pack_start(btn_rst_ico, False, False, 0)
        ico_info.pack_start(ico_btns, False, False, 0)
        ico_card.pack_start(ico_info, True, True, 0)
        right_col.pack_start(ico_card, False, False, 0)

        # Diagonal Wallpaper Card
        dwp_card = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=14)
        dwp_card.get_style_context().add_class("card")
        self.cls_wp_img = Gtk.Image()
        self.cls_wp_img.set_size_request(128, 160)
        dwp_card.pack_start(self.cls_wp_img, False, False, 0)

        dwp_info = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=6)
        dwp_t = Gtk.Label(label=self.s["wp_diag_card"], xalign=0)
        dwp_t.get_style_context().add_class("card-title")
        dwp_info.pack_start(dwp_t, False, False, 0)
        self.lbl_wp_src = Gtk.Label(label="-", xalign=0)
        self.lbl_wp_src.get_style_context().add_class("card-value")
        self.lbl_wp_src.set_ellipsize(2)
        self.lbl_wp_src.set_line_wrap(True)
        dwp_info.pack_start(self.lbl_wp_src, False, False, 0)
        dwp_btns = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
        btn_chg_dwp = Gtk.Button(label=self.s["chg_wp"])
        btn_chg_dwp.get_style_context().add_class("btn-small")
        btn_chg_dwp.connect("clicked", self.on_change_cls_wp)
        btn_rst_dwp = Gtk.Button(label=self.s["rst_btn"])
        btn_rst_dwp.get_style_context().add_class("btn-small")
        btn_rst_dwp.connect("clicked", self.on_reset_cls_wp)
        dwp_btns.pack_start(btn_chg_dwp, False, False, 0)
        dwp_btns.pack_start(btn_rst_dwp, False, False, 0)
        dwp_info.pack_start(dwp_btns, False, False, 0)
        dwp_card.pack_start(dwp_info, True, True, 0)
        right_col.pack_start(dwp_card, True, True, 0)

        # Folder / Item Display Name and Caption Card
        meta_card = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=6)
        meta_card.get_style_context().add_class("card")
        meta_t = Gtk.Label(label=self.s["folder_meta_card"], xalign=0)
        meta_t.get_style_context().add_class("card-title")
        meta_card.pack_start(meta_t, False, False, 0)
        meta_row = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=8)
        self.ent_meta_alias = Gtk.Entry()
        self.ent_meta_alias.set_placeholder_text(self.s["alias_lbl"])
        self.ent_meta_tip = Gtk.Entry()
        self.ent_meta_tip.set_placeholder_text(self.s["tip_lbl"])
        btn_save_meta = Gtk.Button(label=self.s["save_meta"])
        btn_save_meta.get_style_context().add_class("btn-small")
        btn_save_meta.connect("clicked", self.on_save_class_meta)
        meta_row.pack_start(self.ent_meta_alias, True, True, 0)
        meta_row.pack_start(self.ent_meta_tip, True, True, 0)
        meta_row.pack_start(btn_save_meta, False, False, 0)
        meta_card.pack_start(meta_row, False, False, 0)
        right_col.pack_start(meta_card, False, False, 0)

        tab3.pack_start(right_col, True, True, 0)
        notebook.append_page(tab3, Gtk.Label(label=self.s["tab_icons"]))

        self.sel_border_hex = "#60A5FA"
        self.saber_core_hex = "#E0F2FE"
        self.beam_hex = "#00E5FF"
        self.spark_hex = "#7DD3FC"

        self.load_classes_list()
        self.scan_usb()

    def refresh_wp_thumb(self):
        src = self.custom_wp_path or os.path.join(self.theme_dir, "background.png")
        if os.path.exists(src):
            try:
                pb = GdkPixbuf.Pixbuf.new_from_file_at_scale(src, 176, 99, True)
                self.wp_thumb.set_from_pixbuf(pb)
            except Exception:
                pass

    def on_choose_wp(self, *_):
        dlg = Gtk.FileChooserDialog(
            title=self.s["wp_choose"], parent=self, action=Gtk.FileChooserAction.OPEN
        )
        dlg.add_buttons(Gtk.STOCK_CANCEL, Gtk.ResponseType.CANCEL, Gtk.STOCK_OPEN, Gtk.ResponseType.OK)
        flt = Gtk.FileFilter()
        flt.set_name("Images (PNG, JPG, BMP, WEBP)")
        for pat in ("*.png", "*.jpg", "*.jpeg", "*.bmp", "*.webp", "*.PNG", "*.JPG", "*.JPEG"):
            flt.add_pattern(pat)
        dlg.add_filter(flt)
        if dlg.run() == Gtk.ResponseType.OK:
            self.custom_wp_path = dlg.get_filename()
            self.wp_path_lbl.set_text(os.path.basename(self.custom_wp_path))
            self.refresh_wp_thumb()
        dlg.destroy()

    def on_reset_wp(self, *_):
        self.custom_wp_path = None
        self.wp_path_lbl.set_text("background.png (Default)")
        self.refresh_wp_thumb()

    def apply_preset(self, pr):
        _, acc, sel, sel_b, body, scarf, saber, beam, spark = pr
        self.clr_accent.set_rgba(hex_to_rgba(acc))
        self.clr_sel.set_rgba(hex_to_rgba(sel))
        self.clr_sbody.set_rgba(hex_to_rgba(body))
        self.clr_sscarf.set_rgba(hex_to_rgba(scarf))
        self.clr_ssaber.set_rgba(hex_to_rgba(saber))
        self.sel_border_hex = sel_b
        self.beam_hex = beam
        self.spark_hex = spark

    def build_custom_dir(self) -> str:
        tmp = tempfile.mkdtemp(prefix="grubui_custom_")
        acc = rgba_to_hex(self.clr_accent.get_rgba())
        sel = rgba_to_hex(self.clr_sel.get_rgba())
        sbody = rgba_to_hex(self.clr_sbody.get_rgba())
        sscarf = rgba_to_hex(self.clr_sscarf.get_rgba())
        ssaber = rgba_to_hex(self.clr_ssaber.get_rgba())
        alpha_val = int(round((self.scl_alpha.get_value() / 100.0) * 255))
        diag_en = 1 if self.chk_diag.get_active() else 0
        stick_en = 1 if self.chk_stick.get_active() else 0
        speed_pct = int(round(self.scl_speed.get_value()))
        title_txt = (self.ent_title.get_text().strip() or self.default_title).replace("&", "")

        conf_txt = f"""# Generated by Installer Visual Studio
[general]
title_text = {title_txt}
show_footer_hints = 1
show_menu_tips = 1
show_timeout = 1

[colors]
accent_color = {acc}
selection_color = {sel}
selection_border_color = {self.sel_border_hex}
title_color = #F8FAFC
item_color = #94A3B8
selected_item_color = #FFFFFF
tip_color = #E2E8F0
card_bg_color = #09101E
card_bg_alpha = {alpha_val}
card_border_radius = 14
background_color = #050A14

[preview_card]
enabled = 1
show_title = 1
max_title_chars = 16
icon_size = 128
card_width = 248
card_height = 216

[diagonal_wallpaper]
enabled = {diag_en}
line_color = {acc}
line_width = 3
line_glow = 1
vignette_strength = 35
cache_slots = 6
default_wallpaper = default.jpg

[stickman]
enabled = {stick_en}
fps = 60
speed_percent = {speed_pct}
body_color = {sbody}
head_color = {sbody}
scarf_color = {sscarf}
saber_core_color = {self.saber_core_hex}
saber_glow_color = {ssaber}
beam_color = {self.beam_hex}
spark_color = {self.spark_hex}
"""
        with open(os.path.join(tmp, "grubui.conf"), "w", encoding="utf-8") as f:
            f.write(conf_txt)

        src_theme_txt = os.path.join(self.theme_dir, "theme.txt")
        if os.path.exists(src_theme_txt):
            with open(src_theme_txt, "r", encoding="utf-8") as f:
                tt = f.read()
            tt = re.sub(r'(text\s*=\s*")' + re.escape(self.default_title) + r'(")', rf'\g<1>{title_txt}\2', tt)
            if acc.upper() != "#38BDF8":
                tt = tt.replace("#38BDF8", acc)
            with open(os.path.join(tmp, "theme.txt"), "w", encoding="utf-8") as f:
                f.write(tt)

        if self.custom_wp_path and os.path.exists(self.custom_wp_path):
            convert_wallpaper_1080p(self.custom_wp_path, os.path.join(tmp, "background.png"))

        if HAS_PIL:
            for fn in os.listdir(self.theme_dir):
                if fn.startswith("selected_item_") and fn.endswith(".png") and sel.upper() != "#2563EB":
                    recolor_png(os.path.join(self.theme_dir, fn), os.path.join(tmp, fn), sel)
                elif (fn.startswith("menu_") or fn.startswith("slider_")) and fn.endswith(".png") and acc.upper() != "#38BDF8":
                    recolor_png(os.path.join(self.theme_dir, fn), os.path.join(tmp, fn), acc)

        if self.added_menu_classes or self.added_menu_aliases or self.added_menu_tips:
            vjson_path = self._resolve_ventoy_json()
            if os.path.exists(vjson_path):
                with open(vjson_path, "r", encoding="utf-8") as f:
                    vdata = json.load(f)
                mc = vdata.setdefault("menu_class", [])
                for rule in self.added_menu_classes:
                    if rule not in mc:
                        mc.insert(0, rule)
                ma = vdata.setdefault("menu_alias", [])
                for al in self.added_menu_aliases:
                    ma = [x for x in ma if x.get("dir", x.get("image")) != al.get("dir", al.get("image"))]
                    ma.insert(0, al)
                vdata["menu_alias"] = ma
                mt_obj = vdata.setdefault("menu_tip", {})
                if isinstance(mt_obj, dict):
                    mt_list = mt_obj.setdefault("tips", [])
                    for tp in self.added_menu_tips:
                        mt_list = [x for x in mt_list if x.get("dir", x.get("image")) != tp.get("dir", tp.get("image"))]
                        mt_list.insert(0, tp)
                    mt_obj["tips"] = mt_list
                with open(os.path.join(tmp, "ventoy.json"), "w", encoding="utf-8") as f:
                    json.dump(vdata, f, indent=4, ensure_ascii=False)

        hide_paths = [p for p, h in self.hidden_folders.items() if h]
        unhide_paths = [p for p, h in self.hidden_folders.items() if not h]
        if hide_paths:
            with open(os.path.join(tmp, "ventoyignore_hide.txt"), "w", encoding="utf-8") as f:
                f.write("\n".join(hide_paths) + "\n")
        if unhide_paths:
            with open(os.path.join(tmp, "ventoyignore_unhide.txt"), "w", encoding="utf-8") as f:
                f.write("\n".join(unhide_paths) + "\n")

        if self.custom_icons:
            os.makedirs(os.path.join(tmp, "icons"), exist_ok=True)
            os.makedirs(os.path.join(tmp, "icons_big"), exist_ok=True)
            for cls_name, src_ico in self.custom_icons.items():
                if os.path.exists(src_ico):
                    convert_icon_pngs(
                        src_ico,
                        os.path.join(tmp, "icons", f"{cls_name}.png"),
                        os.path.join(tmp, "icons_big", f"{cls_name}.png"),
                    )

        if self.custom_wallpapers:
            os.makedirs(os.path.join(tmp, "wallpapers"), exist_ok=True)
            for cls_name, src_wp in self.custom_wallpapers.items():
                if os.path.exists(src_wp):
                    convert_diagonal_wallpaper_jpg(
                        src_wp,
                        os.path.join(tmp, "wallpapers", f"{cls_name}.jpg"),
                    )

        return tmp

    def load_classes_list(self, select_cls=None):
        self.cls_store.clear()
        cls_kw = {}
        vjson_path = self._resolve_ventoy_json()
        if os.path.exists(vjson_path):
            try:
                with open(vjson_path, "r", encoding="utf-8") as f:
                    vdata = json.load(f)
                for item in vdata.get("menu_class", []):
                    c = item.get("class", "").strip()
                    k = (item.get("key") or item.get("dir") or item.get("parent") or "").strip()
                    if c:
                        cls_kw.setdefault(c, [])
                        if k and k not in cls_kw[c]:
                            cls_kw[c].append(k)
            except Exception:
                pass
        for item in self.added_menu_classes:
            c = item["class"]
            k = item.get("key") or item.get("dir") or ""
            cls_kw.setdefault(c, [])
            if k and k not in cls_kw[c]:
                cls_kw[c].append(k)

        theme_classes = set()
        for sub, ext in (("icons", ".png"), ("icons_big", ".png"), ("wallpapers", ".jpg")):
            d = os.path.join(self.theme_dir, sub)
            if os.path.isdir(d):
                for fn in os.listdir(d):
                    if fn.endswith(ext):
                        theme_classes.add(fn[: -len(ext)])

        all_cls = sorted(set(cls_kw.keys()) | theme_classes)
        target_iter = None
        for c in all_cls:
            kws = ", ".join(cls_kw.get(c, [])[:3]) or self.s["builtin_lbl"]
            safe_c = GLib.markup_escape_text(c)
            safe_k = GLib.markup_escape_text(kws)
            markup = f"<b>{safe_c}</b>\n<span size='small' foreground='#94A3B8'>{safe_k}</span>"
            it = self.cls_store.append([c, kws, markup])
            if select_cls and c == select_cls:
                target_iter = it
        if target_iter:
            ok, f_iter = self.cls_filter.convert_child_iter_to_iter(target_iter)
            if ok:
                self.cls_tree.get_selection().select_iter(f_iter)
                self.cls_tree.scroll_to_cell(self.cls_filter.get_path(f_iter), None, False, 0, 0)
        elif len(self.cls_filter) > 0:
            self.cls_tree.get_selection().select_path(Gtk.TreePath.new_first())

    def cls_filter_func(self, model, it, _data):
        q = self.search_entry.get_text().strip().lower()
        if not q:
            return True
        return q in model[it][0].lower() or q in model[it][1].lower()

    def on_icon_search_changed(self, *_):
        self.cls_filter.refilter()

    def on_class_selected(self, selection):
        model, it = selection.get_selected()
        if not it:
            return
        self.selected_class = model[it][0]
        self.refresh_class_preview()

    def refresh_class_preview(self):
        c = self.selected_class
        if not c:
            return
        self.lbl_sel_cls.set_text(c)
        # Icon preview
        if c in self.custom_icons and os.path.exists(self.custom_icons[c]):
            ico_src = self.custom_icons[c]
            self.lbl_icon_src.set_text(self.s["custom_staged"] + os.path.basename(ico_src))
        else:
            p_big = os.path.join(self.theme_dir, "icons_big", f"{c}.png")
            p_reg = os.path.join(self.theme_dir, "icons", f"{c}.png")
            ico_src = p_big if os.path.exists(p_big) else (p_reg if os.path.exists(p_reg) else None)
            self.lbl_icon_src.set_text(os.path.relpath(ico_src, self.theme_dir) if ico_src else "-")
        if ico_src and os.path.exists(ico_src):
            try:
                pb = GdkPixbuf.Pixbuf.new_from_file_at_scale(ico_src, 128, 128, True)
                self.cls_icon_img.set_from_pixbuf(pb)
            except Exception:
                self.cls_icon_img.clear()
        else:
            self.cls_icon_img.clear()

        # Wallpaper preview
        if c in self.custom_wallpapers and os.path.exists(self.custom_wallpapers[c]):
            wp_src = self.custom_wallpapers[c]
            self.lbl_wp_src.set_text(self.s["custom_staged"] + os.path.basename(wp_src))
        else:
            p_wp = os.path.join(self.theme_dir, "wallpapers", f"{c}.jpg")
            p_def = os.path.join(self.theme_dir, "wallpapers", "default.jpg")
            if os.path.exists(p_wp):
                wp_src = p_wp
                self.lbl_wp_src.set_text(f"wallpapers/{c}.jpg")
            elif os.path.exists(p_def):
                wp_src = p_def
                self.lbl_wp_src.set_text(self.s["wp_fallback"])
            else:
                wp_src = None
                self.lbl_wp_src.set_text("-")
        if wp_src and os.path.exists(wp_src):
            try:
                pb = GdkPixbuf.Pixbuf.new_from_file_at_scale(wp_src, 128, 160, True)
                self.cls_wp_img.set_from_pixbuf(pb)
            except Exception:
                self.cls_wp_img.clear()
        else:
            self.cls_wp_img.clear()

        # Populate Display Name (menu_alias) and Caption (menu_tip) if mapped to a directory
        dir_key = self.get_dir_for_class(c)
        cur_alias, cur_tip = "", ""
        if dir_key:
            vjson_path = self._resolve_ventoy_json()
            if os.path.exists(vjson_path):
                try:
                    with open(vjson_path, "r", encoding="utf-8") as f:
                        vj = json.load(f)
                    for x in vj.get("menu_alias", []):
                        if x.get("dir") == dir_key:
                            cur_alias = x.get("alias", "").replace(" -->", "")
                    mt_obj = vj.get("menu_tip", {})
                    mt_list = mt_obj.get("tips", []) if isinstance(mt_obj, dict) else (mt_obj if isinstance(mt_obj, list) else [])
                    for x in mt_list:
                        if x.get("dir") == dir_key:
                            cur_tip = x.get("tip", "")
                except Exception:
                    pass
            for x in self.added_menu_aliases:
                if x.get("dir") == dir_key:
                    cur_alias = x.get("alias", "")
            for x in self.added_menu_tips:
                if x.get("dir") == dir_key:
                    cur_tip = x.get("tip", "")
        self.ent_meta_alias.set_text(cur_alias)
        self.ent_meta_tip.set_text(cur_tip)

    def _resolve_theme_dir(self, base_dir: str) -> str:
        repo_root = os.path.dirname(os.path.dirname(os.path.abspath(base_dir)))
        candidates = [
            os.path.join(base_dir, "payload", "ventoy", "theme", self.theme_name),
            os.path.join(repo_root, "theme", self.theme_name),
            os.path.join(base_dir, "theme", self.theme_name),
        ]
        for cand in candidates:
            if os.path.isdir(cand):
                return cand
        return candidates[0]

    def _resolve_ventoy_json(self) -> str:
        repo_root = os.path.dirname(os.path.dirname(os.path.abspath(self.base_dir)))
        candidates = [
            os.path.join(self.base_dir, "payload", "ventoy", "ventoy.json"),
            os.path.join(repo_root, "theme", "ventoy.json"),
            os.path.join(self.base_dir, "theme", "ventoy.json"),
        ]
        for cand in candidates:
            if os.path.isfile(cand):
                return cand
        return candidates[0]

    def get_dir_for_class(self, cls_name: str):
        for x in self.added_menu_classes:
            if x.get("class") == cls_name and x.get("dir"):
                return x["dir"]
        vjson_path = self._resolve_ventoy_json()
        if os.path.exists(vjson_path):
            try:
                with open(vjson_path, "r", encoding="utf-8") as f:
                    vj = json.load(f)
                for x in vj.get("menu_class", []):
                    if x.get("class") == cls_name and (x.get("dir") or x.get("parent")):
                        return x.get("dir") or x.get("parent")
            except Exception:
                pass
        return f"/{cls_name}"

    def on_save_class_meta(self, *_):
        if not self.selected_class:
            return
        dir_key = self.get_dir_for_class(self.selected_class)
        al = self.ent_meta_alias.get_text().strip().replace(" -->", "").replace("&", "")
        tp = self.ent_meta_tip.get_text().strip().replace("&", "")
        if al:
            self.added_menu_aliases = [x for x in self.added_menu_aliases if x.get("dir") != dir_key]
            self.added_menu_aliases.append({"dir": dir_key, "alias": al})
        if tp:
            self.added_menu_tips = [x for x in self.added_menu_tips if x.get("dir") != dir_key]
            self.added_menu_tips.append({"dir": dir_key, "tip": tp})

    def on_change_cls_icon(self, *_):
        if not self.selected_class:
            return
        dlg = Gtk.FileChooserDialog(title=self.s["chg_icon"], parent=self, action=Gtk.FileChooserAction.OPEN)
        dlg.add_buttons(Gtk.STOCK_CANCEL, Gtk.ResponseType.CANCEL, Gtk.STOCK_OPEN, Gtk.ResponseType.OK)
        flt = Gtk.FileFilter()
        flt.set_name("Icons (PNG, JPG, ICO, BMP, WEBP, SVG)")
        for pat in ("*.png", "*.jpg", "*.jpeg", "*.ico", "*.bmp", "*.webp", "*.svg", "*.PNG", "*.JPG", "*.ICO"):
            flt.add_pattern(pat)
        dlg.add_filter(flt)
        if dlg.run() == Gtk.ResponseType.OK:
            self.custom_icons[self.selected_class] = dlg.get_filename()
            self.refresh_class_preview()
        dlg.destroy()

    def on_reset_cls_icon(self, *_):
        if self.selected_class and self.selected_class in self.custom_icons:
            del self.custom_icons[self.selected_class]
            self.refresh_class_preview()

    def on_change_cls_wp(self, *_):
        if not self.selected_class:
            return
        dlg = Gtk.FileChooserDialog(title=self.s["chg_wp"], parent=self, action=Gtk.FileChooserAction.OPEN)
        dlg.add_buttons(Gtk.STOCK_CANCEL, Gtk.ResponseType.CANCEL, Gtk.STOCK_OPEN, Gtk.ResponseType.OK)
        flt = Gtk.FileFilter()
        flt.set_name("Images (PNG, JPG, BMP, WEBP)")
        for pat in ("*.png", "*.jpg", "*.jpeg", "*.bmp", "*.webp", "*.PNG", "*.JPG", "*.JPEG"):
            flt.add_pattern(pat)
        dlg.add_filter(flt)
        if dlg.run() == Gtk.ResponseType.OK:
            self.custom_wallpapers[self.selected_class] = dlg.get_filename()
            self.refresh_class_preview()
        dlg.destroy()

    def on_reset_cls_wp(self, *_):
        if self.selected_class and self.selected_class in self.custom_wallpapers:
            del self.custom_wallpapers[self.selected_class]
            self.refresh_class_preview()

    def on_add_system(self, *_):
        dlg = Gtk.Dialog(title=self.s["add_sys_title"], parent=self, flags=0)
        dlg.add_buttons(Gtk.STOCK_CANCEL, Gtk.ResponseType.CANCEL, Gtk.STOCK_OK, Gtk.ResponseType.OK)
        dlg.set_default_size(420, 270)
        box = dlg.get_content_area()
        box.set_spacing(6)
        box.set_margin_top(12)
        box.set_margin_bottom(12)
        box.set_margin_start(14)
        box.set_margin_end(14)

        box.pack_start(Gtk.Label(label=self.s["cls_name_lbl"], xalign=0), False, False, 0)
        ent_cls = Gtk.Entry()
        ent_cls.set_placeholder_text("myos")
        box.pack_start(ent_cls, False, False, 0)

        box.pack_start(Gtk.Label(label=self.s["kw_lbl"], xalign=0), False, False, 0)
        ent_kw = Gtk.Entry()
        ent_kw.set_placeholder_text("myos-live  or  /OSimages/Custom")
        box.pack_start(ent_kw, False, False, 0)

        box.pack_start(Gtk.Label(label=self.s["alias_lbl"], xalign=0), False, False, 0)
        ent_al = Gtk.Entry()
        ent_al.set_placeholder_text("My Custom Folder")
        box.pack_start(ent_al, False, False, 0)

        box.pack_start(Gtk.Label(label=self.s["tip_lbl"], xalign=0), False, False, 0)
        ent_tp = Gtk.Entry()
        ent_tp.set_placeholder_text("Description shown on selection")
        box.pack_start(ent_tp, False, False, 0)
        dlg.show_all()

        if dlg.run() == Gtk.ResponseType.OK:
            k = ent_kw.get_text().strip().replace("&", "")
            raw_c = ent_cls.get_text().strip().lower()
            if not raw_c and k.startswith("/"):
                raw_c = "dir_" + k.strip("/").replace("/", "_")
            c = re.sub(r"[^a-zA-Z0-9_\-+]", "", raw_c)
            al = ent_al.get_text().strip().replace(" -->", "").replace("&", "")
            tp = ent_tp.get_text().strip().replace("&", "")
            if c and k:
                if k.startswith("/"):
                    self.added_menu_classes.append({"dir": k, "class": c})
                    if al:
                        self.added_menu_aliases.append({"dir": k, "alias": al})
                    if tp:
                        self.added_menu_tips.append({"dir": k, "tip": tp})
                else:
                    self.added_menu_classes.append({"key": k, "class": c})
                self.load_classes_list(select_cls=c)
        dlg.destroy()

    def on_hidden_folders(self, *_):
        dlg = Gtk.Dialog(title=self.s["hidden_dirs_title"], parent=self, flags=0)
        dlg.add_buttons(Gtk.STOCK_CLOSE, Gtk.ResponseType.CLOSE)
        dlg.set_default_size(460, 320)
        box = dlg.get_content_area()
        box.set_spacing(8)
        box.set_margin_top(12)
        box.set_margin_bottom(12)
        box.set_margin_start(14)
        box.set_margin_end(14)

        lbl_d = Gtk.Label(label=self.s["hidden_dirs_desc"], xalign=0)
        lbl_d.set_line_wrap(True)
        box.pack_start(lbl_d, False, False, 0)

        row = Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=6)
        ent_p = Gtk.Entry()
        ent_p.set_placeholder_text(self.s["folder_path_ph"])
        btn_h = Gtk.Button(label=self.s["hide_btn"])
        btn_h.get_style_context().add_class("btn-small")
        btn_u = Gtk.Button(label=self.s["unhide_btn"])
        btn_u.get_style_context().add_class("btn-small")
        row.pack_start(ent_p, True, True, 0)
        row.pack_start(btn_h, False, False, 0)
        row.pack_start(btn_u, False, False, 0)
        box.pack_start(row, False, False, 0)

        store = Gtk.ListStore(str, str)
        def refresh_store():
            store.clear()
            for p, is_hide in sorted(self.hidden_folders.items()):
                store.append([p, "HIDE (.ventoyignore)" if is_hide else "UNHIDE (Remove)"])
        refresh_store()

        tv = Gtk.TreeView(model=store)
        tv.append_column(Gtk.TreeViewColumn("Folder", Gtk.CellRendererText(), text=0))
        tv.append_column(Gtk.TreeViewColumn("Action", Gtk.CellRendererText(), text=1))
        sc = Gtk.ScrolledWindow()
        sc.add(tv)
        box.pack_start(sc, True, True, 0)

        def add_rule(hide_flag):
            p = ent_p.get_text().strip()
            if p:
                if not p.startswith("/"):
                    p = "/" + p
                self.hidden_folders[p.rstrip("/")] = hide_flag
                ent_p.set_text("")
                refresh_store()

        btn_h.connect("clicked", lambda *_: add_rule(True))
        btn_u.connect("clicked", lambda *_: add_rule(False))

        btn_rm = Gtk.Button(label=self.s["remove_entry"])
        btn_rm.get_style_context().add_class("btn-small")
        def on_rm(*_):
            m, it = tv.get_selection().get_selected()
            if it and m[it][0] in self.hidden_folders:
                del self.hidden_folders[m[it][0]]
                refresh_store()
        btn_rm.connect("clicked", on_rm)
        box.pack_start(btn_rm, False, False, 0)

        dlg.show_all()
        dlg.run()
        dlg.destroy()

    def scan_usb(self):
        self.usb_combo.remove_all()
        self.usb_devices = []
        try:
            out = subprocess.check_output(
                ["lsblk", "-J", "-d", "-p", "-n", "-o", "NAME,SIZE,MODEL,SERIAL,TRAN"],
                text=True,
            )
            data = json.loads(out)
            for blk in data.get("blockdevices", []):
                if (blk.get("tran") or "").strip().lower() == "usb":
                    dev = (blk.get("name") or "").strip()
                    size = (blk.get("size") or "?").strip()
                    model = (blk.get("model") or "USB Disk").strip() or "USB Disk"
                    serial = (blk.get("serial") or "-").strip() or "-"
                    if dev:
                        self.usb_devices.append((dev, size, model, serial))
                        self.usb_combo.append_text(f"{dev}  |  {model}  ({size})")
        except Exception:
            pass
        if self.usb_devices:
            self.usb_combo.set_active(0)
        else:
            self.usb_combo.append_text(self.s["no_usb"])
            self.usb_combo.set_active(0)
            self.lbl_usb_model.set_text("-")
            self.lbl_usb_part.set_text("-")
            self.lbl_usb_serial.set_text("-")

    def on_usb_changed(self, *_):
        idx = self.usb_combo.get_active()
        if idx < 0 or idx >= len(self.usb_devices):
            return
        dev, size, model, serial = self.usb_devices[idx]
        self.lbl_usb_model.set_text(f"{model} ({size})")
        self.lbl_usb_serial.set_text(f"Serial: {serial}")
        try:
            p_out = subprocess.check_output(["lsblk", "-no", "PTTYPE,FSTYPE", dev], text=True)
            pt = next((x.split()[0] for x in p_out.splitlines() if x.strip()), "-")
            self.lbl_usb_part.set_text(f"Partition: {pt.upper()}")
        except Exception:
            self.lbl_usb_part.set_text("Partition: -")

    def on_browse_iso(self, *_):
        dlg = Gtk.FileChooserDialog(
            title=self.s["iso_lbl"], parent=self, action=Gtk.FileChooserAction.SELECT_FOLDER
        )
        dlg.add_buttons(Gtk.STOCK_CANCEL, Gtk.ResponseType.CANCEL, Gtk.STOCK_OPEN, Gtk.ResponseType.OK)
        if dlg.run() == Gtk.ResponseType.OK and self.iso_entry:
            self.iso_entry.set_text(dlg.get_filename())
        dlg.destroy()

    def pulse_tick(self):
        if self.busy:
            self.progress.pulse()
            return True
        return False

    def start_action(self, mode: str):
        idx = self.usb_combo.get_active()
        if self.busy or idx < 0 or idx >= len(self.usb_devices):
            return
        dev, size, model, _ = self.usb_devices[idx]
        part = self.part_combo.get_active_id() or "gpt"
        fs = self.fs_combo.get_active_id() or "exfat"

        if mode == "fresh":
            dlg = Gtk.MessageDialog(
                transient_for=self,
                flags=0,
                message_type=Gtk.MessageType.WARNING,
                buttons=Gtk.ButtonsType.YES_NO,
                text=self.s["confirm_title"],
            )
            dlg.format_secondary_text(
                self.s["confirm_msg"].format(dev=dev, info=f"{model}, {size}", part=part.upper(), fs=fs.upper())
            )
            resp = dlg.run()
            dlg.destroy()
            if resp != Gtk.ResponseType.YES:
                return

        custom_dir = self.build_custom_dir()
        cli_script = os.path.join(
            self.base_dir,
            "instalar_grubui_boots_cli_linux.sh",
        )
        cmd = [cli_script, "--device", dev, "--mode", mode, "--part", part, "--fs", fs, "--custom-dir", custom_dir, "--yes"]
        if os.geteuid() != 0:
            if shutil.which("pkexec"):
                cmd = ["pkexec"] + cmd
            else:
                cmd = ["sudo"] + cmd

        self.busy = True
        self.btn_install.set_sensitive(False)
        self.btn_update.set_sensitive(False)
        self.lbl_status.set_text(self.s["running"])
        GLib.timeout_add(90, self.pulse_tick)

        def worker():
            proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            shutil.rmtree(custom_dir, ignore_errors=True)
            def finish():
                self.busy = False
                self.btn_install.set_sensitive(True)
                self.btn_update.set_sensitive(True)
                if proc.returncode == 0:
                    self.progress.set_fraction(1.0)
                    self.lbl_status.set_text(self.s["done"])
                else:
                    self.progress.set_fraction(0.0)
                    last_line = (proc.stdout or "").strip().splitlines()[-1:] or ["Failed"]
                    self.lbl_status.set_text(self.s["err"] + last_line[0])
                self.scan_usb()
                return False
            GLib.idle_add(finish)

        threading.Thread(target=worker, daemon=True).start()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--lang", choices=["en", "pt"], default="en")
    parser.add_argument("--brand", choices=["grubui", "custom"], default="grubui")
    parser.add_argument("--base-dir", default=os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    args = parser.parse_args()

    win = InstallerWindow(args.base_dir, args.lang, args.brand)
    win.connect("destroy", Gtk.main_quit)
    win.show_all()
    Gtk.main()


if __name__ == "__main__":
    main()
