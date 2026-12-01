#!/usr/bin/env python3
"""Convert any image into a C++ header of RGBA pixels sized for the LED matrix.

    python3 tools/image_to_header.py resource/square-crop.jpg
    python3 tools/image_to_header.py logo.png --fit cover --preview /tmp/p.png
    python3 tools/image_to_header.py logo.jpg --palette 00ff00,ffffff   # pure colours only

The matrix size is read from include/config.h (PANEL_* x PANELS_*) unless
--width/--height are given. The background (default: the colour of the
top-left corner, e.g. the white around a logo) is keyed out to transparent so
it stays dark on the LEDs instead of burning full white. PNG alpha is kept.

Needs Pillow (pip install pillow).
"""
import argparse
import os
import re
import sys

try:
    from PIL import Image
except ImportError:  # pragma: no cover
    sys.exit("image_to_header.py: Pillow is missing -> pip install pillow")

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_OUT = os.path.join(ROOT, "include", "image_data.h")
CONFIG_H = os.path.join(ROOT, "include", "config.h")


def matrix_size_from_config(path=CONFIG_H):
    text = open(path, encoding="utf-8").read()

    def get(name):
        m = re.search(rf"^\s*constexpr\s+\w+\s+{name}\s*=\s*(\d+)", text, re.MULTILINE)
        if not m:
            sys.exit(f"image_to_header.py: {name} not found in {path}")
        return int(m.group(1))

    return get("PANEL_WIDTH") * get("PANELS_X"), get("PANEL_HEIGHT") * get("PANELS_Y")


def parse_key(value, img):
    if value == "none":
        return None
    if value == "auto":
        return img.convert("RGB").getpixel((0, 0))
    v = value.lstrip("#")
    if not re.fullmatch(r"[0-9a-fA-F]{6}", v):
        sys.exit(f"image_to_header.py: bad --key '{value}' (auto | none | RRGGBB)")
    return tuple(int(v[i:i + 2], 16) for i in (0, 2, 4))


def key_out(img, key, tolerance):
    """Pixels close to `key` become transparent, with a soft edge."""
    if key is None:
        return img
    px = img.load()
    soft = max(1, tolerance)
    for y in range(img.height):
        for x in range(img.width):
            r, g, b, a = px[x, y]
            d = max(abs(r - key[0]), abs(g - key[1]), abs(b - key[2]))
            if d <= tolerance:
                px[x, y] = (r, g, b, 0)
            elif d < tolerance + soft:  # anti-aliased fringe
                px[x, y] = (r, g, b, a * (d - tolerance) // soft)
    return img


def parse_palette(value):
    if not value or value == "none":
        return None
    out = []
    for item in value.split(","):
        v = item.strip().lstrip("#")
        if not re.fullmatch(r"[0-9a-fA-F]{6}", v):
            sys.exit(f"image_to_header.py: bad --palette colour '{item}' (RRGGBB,RRGGBB,...)")
        out.append(tuple(int(v[i:i + 2], 16) for i in (0, 2, 4)))
    return out


def snap_to_palette(img, palette):
    """Every visible pixel becomes the nearest palette colour (pure, solid LEDs)."""
    if not palette:
        return img
    px = img.load()
    for y in range(img.height):
        for x in range(img.width):
            r, g, b, a = px[x, y]
            if a == 0:
                continue
            best = min(palette, key=lambda c: (r - c[0]) ** 2 + (g - c[1]) ** 2 + (b - c[2]) ** 2)
            px[x, y] = (*best, a)
    return img


def fit_image(img, w, h, mode):
    """Resize premultiplied RGBA so transparent pixels don't bleed colour."""
    if mode == "stretch":
        return img.resize((w, h), Image.BOX, reducing_gap=None)
    scale = (min if mode == "contain" else max)(w / img.width, h / img.height)
    sw, sh = max(1, round(img.width * scale)), max(1, round(img.height * scale))
    scaled = img.resize((sw, sh), Image.BOX)
    canvas = Image.new("RGBa", (w, h), (0, 0, 0, 0))
    canvas.paste(scaled, ((w - sw) // 2, (h - sh) // 2))
    return canvas


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("image", help="any image Pillow can read (jpg, png, gif, bmp, ...)")
    ap.add_argument("-o", "--out", default=DEFAULT_OUT, help="header to write (default: %(default)s)")
    ap.add_argument("--width", type=int, help="matrix width  (default: from include/config.h)")
    ap.add_argument("--height", type=int, help="matrix height (default: from include/config.h)")
    ap.add_argument("--fit", choices=["contain", "cover", "stretch"], default="contain",
                    help="contain = whole image, letterboxed (default); cover = fill + crop; stretch = distort")
    ap.add_argument("--key", default="auto",
                    help="background colour to make transparent: auto (top-left pixel), none, or RRGGBB")
    ap.add_argument("--tolerance", type=int, default=40, help="max per-channel distance to the key colour")
    ap.add_argument("--alpha-threshold", type=int, default=64,
                    help="pixels with alpha >= N become fully opaque, the rest transparent: crisp pixels "
                         "instead of dim, flickering edge pixels on the LEDs. 0 keeps soft edges (default: %(default)s)")
    ap.add_argument("--palette", default="none",
                    help="snap visible pixels to the nearest of these colours, e.g. 00ff00,ffffff "
                         "(pure green + pure white). Default: none (keep the image colours)")
    ap.add_argument("--preview", help="also write an upscaled PNG preview of the result")
    args = ap.parse_args()

    cfg_w, cfg_h = matrix_size_from_config() if not (args.width and args.height) else (0, 0)
    w, h = args.width or cfg_w, args.height or cfg_h

    src = Image.open(args.image)
    src.seek(0)  # first frame of an animated GIF
    rgba = src.convert("RGBA")
    rgba = key_out(rgba, parse_key(args.key, src), args.tolerance)
    out = fit_image(rgba.convert("RGBa"), w, h, args.fit).convert("RGBA")

    if args.alpha_threshold > 0:
        out.putalpha(out.getchannel("A").point(lambda a: 255 if a >= args.alpha_threshold else 0))

    out = snap_to_palette(out, parse_palette(args.palette))

    data = list(out.getdata())
    rows = []
    for y in range(h):
        row = data[y * w:(y + 1) * w]
        rows.append("    " + " ".join(f"{r},{g},{b},{a}," for r, g, b, a in row))

    name = os.path.basename(args.image).replace("\\", "/").replace('"', "")
    header = f"""#pragma once
// GENERATED by tools/image_to_header.py from "{name}" -- do not edit.
// Regenerated on every esp32c3 build by tools/pio_image_hook.py ($LEDEQ_IMAGE).
#include <stdint.h>

namespace image_data {{
constexpr const char* SOURCE = "{name}";
constexpr uint16_t WIDTH = {w};
constexpr uint16_t HEIGHT = {h};
// Row-major, (0,0) = top-left. 4 bytes per pixel: r, g, b, alpha (0 = transparent).
constexpr uint8_t RGBA[WIDTH * HEIGHT * 4] = {{
{chr(10).join(rows)}
}};
}}  // namespace image_data
"""
    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
    old = open(args.out, encoding="utf-8").read() if os.path.exists(args.out) else None
    if old != header:  # don't touch the file (and trigger a rebuild) if unchanged
        with open(args.out, "w", encoding="utf-8") as f:
            f.write(header)
    print(f"image_to_header: {args.image} -> {os.path.relpath(args.out, ROOT)} ({w}x{h}, fit={args.fit})")

    if args.preview:
        bg = Image.new("RGBA", (w, h), (0, 0, 0, 255))
        Image.alpha_composite(bg, out).resize((w * 16, h * 16), Image.NEAREST).save(args.preview)


if __name__ == "__main__":
    main()
