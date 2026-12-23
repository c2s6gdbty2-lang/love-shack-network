#!/usr/bin/env python3
"""mkassets.py - rendert de brandingteksten eenmalig als 8-bit alfamaskers (referentiehoogte 1080)
en schrijft src/assets.c (RLE). De kleur, gloed en schaling gebeuren op de Amiga zelf.
Lettertypen: DejaVu (vrije licentie, Bitstream Vera-afgeleid)."""
import os, sys
from PIL import Image, ImageDraw, ImageFont

F = "/usr/share/fonts/truetype/dejavu/"
ITEMS = [  # naam, tekst, font, grootte, letterspatiëring
    ("t_title", "PowerAmiga", "DejaVuSans-BoldOblique.ttf", 150, 2),
    ("t_lsn", "THE LOVE SHACK NETWORK", "DejaVuSans-Bold.ttf", 40, 9),
    ("t_motto", "Revival of the fittest", "DejaVuSerif-BoldItalic.ttf", 42, 1),
    ("t_years", "1984 – 2026", "DejaVuSans-Bold.ttf", 40, 4),
    ("t_sub", "BOING BALL 2026", "DejaVuSans-Bold.ttf", 24, 10),
]


def render(text, font, size, track):
    f = ImageFont.truetype(F + font, size)
    widths = [f.getlength(c) for c in text]
    w = int(sum(widths) + track * (len(text) - 1) + size * 0.6)
    asc, desc = f.getmetrics()
    h = asc + desc + 8
    im = Image.new("L", (w, h), 0)
    d = ImageDraw.Draw(im)
    x = size * 0.2
    for c, cw in zip(text, widths):
        d.text((x, 4), c, font=f, fill=255)
        x += cw + track
    return im.crop(im.getbbox())


def rle(data):
    out = bytearray(); i = 0; n = len(data)
    while i < n:
        if data[i] == 0:
            j = i
            while j < n and data[j] == 0 and j - i < 128: j += 1
            out.append(j - i - 1); i = j          # 0..127: (n+1) nullen
        else:
            j = i
            while j < n and data[j] != 0 and j - i < 128: j += 1
            out.append(127 + (j - i)); out += data[i:j]; i = j   # 128..255: (n-127) letterlijk
    return out


def main(dst):
    lines = ["/* assets.c - GEGENEREERD door tools/mkassets.py; niet bewerken */",
             '#include "assets.h"', ""]
    hdr = ["#ifndef ASSETS_H", "#define ASSETS_H",
           "typedef struct { int w, h; unsigned int len; const unsigned char *rle; } Mask;"]
    prev = os.path.join(os.path.dirname(dst), "..", "out", "preview-teksten.png")
    tot = 0
    for name, text, font, size, track in ITEMS:
        im = render(text, font, size, track)
        data = rle(im.tobytes())
        tot += len(data)
        lines.append(f"static const unsigned char {name}_d[{len(data)}] = {{")
        for k in range(0, len(data), 24):
            lines.append("  " + ",".join(str(b) for b in data[k:k + 24]) + ",")
        lines.append("};")
        lines.append(f"const Mask {name} = {{ {im.width}, {im.height}, {len(data)}, {name}_d }};")
        hdr.append(f"extern const Mask {name};")
        print(f"{name}: {im.width}x{im.height} rle {len(data)} B")
    hdr.append("#endif")
    open(dst, "w").write("\n".join(lines) + "\n")
    open(dst.replace(".c", ".h"), "w").write("\n".join(hdr) + "\n")
    print("totaal", tot, "B")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..", "src", "assets.c"))
