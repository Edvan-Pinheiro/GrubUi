# Changelog

## v2.1.0
- **Native C Translucent Preview Card (`view.c`):** Replaced external `preview_box.png` with a mathematically centered `248x216` rounded card rendered natively in C (`alpha = 185`, `radius = 14px`, 2px anti-aliased accent border, centered `128x128` icon and aligned title with 0.0px horizontal error across all resolutions).
- **Live `grubui.conf` Engine (`grubui_config.h`):** Added zero-float key-value configuration parser read at boot for `[general]`, `[colors]`, `[preview_card]`, `[diagonal_wallpaper]`, and `[stickman]` (all Stick Man colors, FPS, speed, card alpha/size, diagonal line color/width/vignette, and boot title customizable without recompiling).
- **Visual Customization Studio in GUI Installers:** Added a second **Customize** tab to both **Linux GTK3** and **Windows WPF** installers with wallpaper thumbnail preview, automatic `1920x1080` PNG conversion, 6 one-click color presets, custom color pickers, card opacity slider, diagonal toggle, and Stick Man color/speed controls.
- **Strict Zero-Ampersand Policy:** Removed all ampersand symbols from UI labels, titles, themes, installers, and documentation.

## v2.0.0
- **Coupled HUD Preview Box:** Added coupled HUD preview box attached to the upper-right edge of the main menu containing the 128x128 icon and centered title (`raw_text` handler in `gui_label.c`).
- **Diagonal Dynamic Wallpaper Engine (`view.c`):** Added `__grubui_preview_bg__` with pure-integer diagonal clipping, 3px anti-aliased `#38BDF8` border, subtle vignette, and LRU RAM cache with dirty-rect redraw.
- **35+ OS Support:** Expanded `ventoy.json`, HD icons (`64x64` / `128x128`), and 68 validated baseline JPEG wallpapers (`864x1080`).
- **Modern GUI Installers:** Added dark cyber-blue one-screen **Windows WPF** and **Linux GTK3** installers alongside CLI scripts.
- **Brand Assets:** Integrated official `GrubUi-Boots` icon, `autorun.ico`, and promotional banners.

## v1.0.0
- Initial open-source release with zero-flicker RAM wallpaper cache, 60 FPS procedural Stick Man (`grubui_stickman.h`), dynamic 128x128 preview, secondary boot-mode icons, and portable Linux/Windows CLI installers.
