#!/usr/bin/env python3
"""
GrubUi-Boots — Procedural 1920x1080 Wallpaper Generator
Generates a dark obsidian / cyber-blue wallpaper with:
- Smooth vertical/diagonal gradient (#050A14 -> #0A1628)
- Soft radial cyan/blue glow behind the 128x128 dynamic preview area (x=70%+64, y=20%+64)
- Subtle futuristic geometric circuit lines in the lower-right quadrant
- Zero text, zero logos, zero personal data
- Fast-decoding lossless PNG (compress_level=1) for GRUB2
"""

import argparse
import math
import os
from PIL import Image, ImageDraw


def generate_wallpaper(output_path: str, width: int = 1920, height: int = 1080) -> None:
    img = Image.new("RGB", (width, height), (5, 10, 20))
    px = img.load()

    # Preview icon center in theme.txt: left=70% (1344) + 64 = 1408, top=20% (216) + 64 = 280
    glow_cx = int(width * 0.70) + 64
    glow_cy = int(height * 0.20) + 64
    glow_r = 340.0

    # Secondary ambient glow bottom-right
    amb_cx = int(width * 0.85)
    amb_cy = int(height * 0.82)
    amb_r = 520.0

    for y in range(height):
        ty = y / float(height)
        for x in range(width):
            tx = x / float(width)
            # Base dark obsidian -> deep cyber-navy gradient
            r = 5.0 + 5.0 * (0.4 * tx + 0.6 * ty)
            g = 10.0 + 12.0 * (0.4 * tx + 0.6 * ty)
            b = 20.0 + 20.0 * (0.4 * tx + 0.6 * ty)

            # Radial cyan/blue glow behind preview icon
            dx = x - glow_cx
            dy = y - glow_cy
            d = math.sqrt(dx * dx + dy * dy)
            if d < glow_r:
                w = (1.0 - d / glow_r)
                w = w * w * 0.85
                r += 14.0 * w
                g += 88.0 * w
                b += 155.0 * w

            # Subtle ambient glow bottom-right
            adx = x - amb_cx
            ady = y - amb_cy
            ad = math.sqrt(adx * adx + ady * ady)
            if ad < amb_r:
                aw = (1.0 - ad / amb_r)
                aw = aw * aw * 0.35
                r += 8.0 * aw
                g += 45.0 * aw
                b += 95.0 * aw

            px[x, y] = (
                max(0, min(255, int(r))),
                max(0, min(255, int(g))),
                max(0, min(255, int(b))),
            )

    # Overlay subtle geometric circuit/architecture lines in bottom-right
    overlay = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    draw = ImageDraw.Draw(overlay)

    # Subtle grid dots in right half (low opacity)
    for gx in range(int(width * 0.56), width - 40, 48):
        for gy in range(80, height - 40, 48):
            draw.ellipse((gx - 1, gy - 1, gx + 1, gy + 1), fill=(56, 189, 248, 22))

    # Circuit traces in lower-right
    traces = [
        [(1280, 1080), (1380, 980), (1560, 980), (1640, 900), (1920, 900)],
        [(1360, 1080), (1440, 1000), (1610, 1000), (1710, 900)],
        [(1480, 1080), (1550, 1010), (1750, 1010), (1830, 930), (1920, 930)],
        [(1180, 940), (1300, 940), (1380, 860), (1660, 860), (1740, 780), (1920, 780)],
        [(1620, 860), (1700, 780), (1700, 680), (1760, 620), (1920, 620)],
        [(1780, 1080), (1840, 1020), (1920, 1020)],
    ]
    for pts in traces:
        draw.line(pts, fill=(56, 189, 248, 42), width=2)
        for (px0, py0) in pts[1:-1]:
            draw.ellipse((px0 - 4, py0 - 4, px0 + 4, py0 + 4), outline=(56, 189, 248, 70), width=1)

    final_img = Image.alpha_composite(img.convert("RGBA"), overlay).convert("RGB")
    os.makedirs(os.path.dirname(os.path.abspath(output_path)), exist_ok=True)
    final_img.save(output_path, format="PNG", compress_level=1)
    print(f"WALLPAPER_OK: {output_path} ({width}x{height})")


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate GrubUi-Boots wallpaper.")
    parser.add_argument(
        "-o", "--output",
        default="theme/grubui_boots/background.png",
        help="Output PNG path",
    )
    args = parser.parse_args()
    generate_wallpaper(args.output)


if __name__ == "__main__":
    main()
