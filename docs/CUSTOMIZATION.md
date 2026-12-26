# GrubUi-Boots Customization Guide

## 1. Visual Customization Studio (No Code Required)
Both the **Linux GTK3** and **Windows WPF** installers include a **Customize** tab where you can configure everything visually before clicking **Install** or **Update**:
- **Wallpaper:** Pick any PNG, JPG, BMP, or WEBP image; the installer automatically center-crops and converts it to a `1920x1080` lossless PNG (`background.png`).
- **One-Click Presets:** Choose from `Cyber Blue`, `Emerald Mint`, `Crimson Saber`, `Violet Neon`, `Amber Gold`, or `Arctic Mono`.
- **Custom Colors and Style:** Pick custom `accent_color` and `selection_color` (automatically recolors the 9-slice menu PNGs), adjust card opacity (`40%..95%`), toggle the diagonal wallpaper panel, and set a custom boot title.
- **Stick Man:** Toggle animation, customize body, scarf, and saber/beam colors, and adjust speed (`50%..150%`).

## 2. Live `grubui.conf` Reference (Zero Recompilation)
You can also edit `/ventoy/theme/grubui_boots/grubui.conf` directly on the USB drive. Changes take effect on the next boot:

| Section | Key | Default | Description |
| :--- | :--- | :--- | :--- |
| `[general]` | `title_text` | `GrubUi-Boots` | Top-left header title |
| `[general]` | `show_footer_hints` | `1` | Show hotkey hints (`1` or `0`) |
| `[general]` | `show_menu_tips` | `1` | Show Ventoy menu tips (`1` or `0`) |
| `[general]` | `show_timeout` | `1` | Show countdown timer (`1` or `0`) |
| `[colors]` | `accent_color` | `#38BDF8` | Preview card border and highlight color |
| `[colors]` | `card_bg_color` | `#09101E` | Translucent preview card fill color |
| `[colors]` | `card_bg_alpha` | `185` | Preview card opacity (`0..255`) |
| `[colors]` | `card_border_radius` | `14` | Preview card corner radius in pixels |
| `[preview_card]` | `enabled` | `1` | Enable native C preview card (`1` or `0`) |
| `[preview_card]` | `show_title` | `1` | Show selected item title inside card |
| `[preview_card]` | `max_title_chars` | `16` | Maximum characters before ellipsis |
| `[preview_card]` | `icon_size` | `128` | Preview icon size in pixels |
| `[preview_card]` | `card_width` / `card_height` | `248` / `216` | Fixed card dimensions in pixels |
| `[diagonal_wallpaper]` | `enabled` | `1` | Enable right-side diagonal wallpaper panel |
| `[diagonal_wallpaper]` | `line_color` | `#38BDF8` | Diagonal divider border color |
| `[diagonal_wallpaper]` | `line_width` | `3` | Border width in pixels (`0..12`) |
| `[diagonal_wallpaper]` | `line_glow` | `1` | Anti-aliased outer glow (`1` or `0`) |
| `[diagonal_wallpaper]` | `vignette_strength` | `35` | Edge/bottom vignette (`0..100`) |
| `[diagonal_wallpaper]` | `cache_slots` | `6` | LRU RAM cache slots (`1..12`) |
| `[diagonal_wallpaper]` | `default_wallpaper` | `default.jpg` | Fallback wallpaper filename |
| `[stickman]` | `enabled` | `1` | Enable 60 FPS Stick Man (`1` or `0`) |
| `[stickman]` | `fps` | `60` | Frame rate cap (`10..120`) |
| `[stickman]` | `speed_percent` | `100` | Animation speed (`25..250`) |
| `[stickman]` | `body_color` / `head_color` | `#F8FAFC` / `#FFFFFF` | Character body and head colors |
| `[stickman]` | `scarf_color` | `#38BDF8` | Dual-tail scarf color |
| `[stickman]` | `saber_core_color` / `saber_glow_color` | `#E0F2FE` / `#38BDF8` | Saber core and glow colors |
| `[stickman]` | `beam_color` / `spark_color` | `#00E5FF` / `#7DD3FC` | Power beam and spark colors |

## 3. Adding or Replacing System Icons, Diagonal Wallpapers, and Folders
GrubUi-Boots follows Ventoy's plug-and-drop philosophy: place `.iso`, `.wim`, `.img`, or `.vhd` files anywhere on the USB drive (root or any subfolder). Folders are displayed cleanly without ` -->` or `[...]` brackets, using `dir` / `folder_default` as the default folder icon and diagonal wallpaper.

### Option A: 1-Click via GUI (**Icons, Wallpapers and Folders** Tab)
Both the **Linux GTK3** and **Windows WPF** installers include an **Icons, Wallpapers and Folders** tab:
1. Search or select any OS, tool, folder (`dir`, `folder_default`, `osimages`), or Ventoy boot mode (`vtoy_normal`, `default`, etc.) from the left list.
2. Click **Change Icon** (accepts PNG, JPG, ICO, BMP, WEBP, or SVG on Linux) — automatically converted and centered to `64x64` (`icons/<class>.png`) and `128x128` (`icons_big/<class>.png`) RGBA PNGs.
3. Click **Change Wallpaper** (accepts any PNG, JPG, BMP, or WEBP) — automatically center-cropped and encoded to **`864x1080` baseline JPEG** (`progressive=False`, quality 86) in `wallpapers/<class>.jpg`.
4. Edit **Display Name and Caption** (`menu_alias` and `menu_tip`) for any folder or item and click **Stage Name/Tip**.
5. Click **+ Add System / Folder** to register a new ISO keyword or folder path (e.g. `/OSimages/Custom`) with custom icon, wallpaper, display name, and caption.
6. Click **Hidden Folders (.ventoyignore)** to hide or unhide any folder on the USB drive using Ventoy's native `.ventoyignore` mechanism.
7. Click **Install** or **Update** to apply everything to your USB drive.

### Option B: Manual File Drop and `.ventoyignore`
1. **Diagonal Wallpaper:** Drop any baseline JPEG (`progressive=False`, `864x1080` recommended) into `/ventoy/theme/grubui_boots/wallpapers/<class>.jpg`.
2. **HD Icons:** Place `64x64` RGBA PNG in `icons/<class>.png` and `128x128` RGBA PNG in `icons_big/<class>.png` (`dir.png` / `folder_default.png` for default folders).
3. **Mapping, Aliases, and Captions:** Add `menu_class`, `menu_alias`, and `menu_tip` rules in `/ventoy/ventoy.json`.
4. **Hide a Folder:** Create an empty `.ventoyignore` file inside any folder on the USB drive so Ventoy skips scanning it.
