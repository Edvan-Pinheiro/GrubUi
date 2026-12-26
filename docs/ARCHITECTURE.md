# GrubUi-Boots Architecture

## Overview

**GrubUi-Boots** extends Ventoy 1.1.19's GRUB 2.04 `gfxmenu` engine with zero-flicker rendering, procedural 60 FPS animation, a native C translucent preview card, diagonal dynamic wallpapers, and live `grubui.conf` runtime configuration—all inside a single signed `grubx64_real.efi` binary.

```
+-------------------------------------------------------------------+
|  GRUB2 gfxmenu (grubx64_real.efi)                                 |
|                                                                   |
|  1. Live Runtime Config (grubui_config.h)                         |
|     - Parses grubui.conf at boot (zero float, zero recompilation) |
|     - Drives colors, card alpha/radius, diagonal, and Stick Man   |
|                                                                   |
|  2. Static Wallpaper RAM Cache (view.c)                           |
|     - Decodes background.png once into s_cached_bg_bitmap         |
|     - Eliminates per-frame PNG decompression and flicker            |
|                                                                   |
|  3. Native C Translucent Preview Card (view.c)                    |
|     - Renders 248x216 rounded card (alpha, radius, 2px border)    |
|     - Porter-Duff src-over blits centered 128x128 icon            |
|                                                                   |
|  4. Diagonal Wallpaper Engine (view.c)                            |
|     - Pure-integer diagonal clipping + anti-aliased glow border   |
|     - Configurable LRU RAM cache (default 6 slots, up to 12)      |
|                                                                   |
|  5. Procedural 60 FPS Stick Man (grubui_stickman.h)               |
|     - Q16.16 fixed-point kinematics (zero float, zero PNG)        |
|     - Live colors, FPS cap, and speed from grubui.conf            |
+-------------------------------------------------------------------+
```

## Key Source Files

| File | Responsibility |
| :--- | :--- |
| `src/grubui_config.h` | Live `grubui.conf` parser (colors, card geometry, diagonal, Stick Man) |
| `src/grubui_stickman.h` | Procedural 60 FPS Stick Man renderer (Q16.16 fixed-point, 96 KiB RAM) |
| `src/view.c` | Native C preview card, diagonal wallpaper engine, LRU cache, dirty-rect redraw |
| `src/gui_label.c` | `raw_text` property handler for dynamic preview titles |
| `src/gui_box.c` | Screen-space clipping fix for nested `hbox` containers and footer bars |
| `src/ventoy_cmd.c` | Secondary boot-mode `--class` icon assignments and clean `"Back"` entry |
| `patches/grubui-boots-ventoy-1.1.19.patch` | Complete unified diff against Ventoy 1.1.19 GRUB2 |
