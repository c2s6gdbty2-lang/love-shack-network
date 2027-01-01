#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026-2027 The Love Shack Network contributors
# SPDX-License-Identifier: MIT
"""make_pack.py OUT --for wb31|wb32 [NAME=PICTURE.iff ...] - make a theme package.

Without pictures you get seven calculated colour patterns. With pictures, give
at least Classic=...; the other names are Spring, Summer, Autumn, Winter,
Christmas and NewYear. A theme without a picture uses the calculated pattern.

Pictures must be IFF ILBM files that your Workbench can show, for example made
with AmiArt. Use only pictures that you may use. OUT must not exist yet; copy
its content to SYS:LSN/Theme/Cache/V0001 on the Amiga.
"""
import os
import struct
import sys
import zlib

THEMES = {  # two end colours per theme
    "Classic": ((0x10, 0x28, 0x58), (0x58, 0x80, 0xB8)), "Spring": ((0x18, 0x48, 0x28), (0x90, 0xC0, 0x78)),
    "Summer": ((0x10, 0x50, 0x70), (0xE0, 0xC8, 0x80)), "Autumn": ((0x48, 0x20, 0x10), (0xC8, 0x80, 0x38)),
    "Winter": ((0x20, 0x30, 0x48), (0xA8, 0xC0, 0xD8)), "Christmas": ((0x40, 0x08, 0x10), (0x18, 0x58, 0x30)),
    "NewYear": ((0x08, 0x08, 0x20), (0x60, 0x40, 0x88)),
}
WIDTH, HEIGHT, DEPTH = 640, 512, 4


def packbits(row):
    out, i = bytearray(), 0
    while i < len(row):
        n = 1
        while i + n < len(row) and n < 128 and row[i + n] == row[i]:
            n += 1
        if n > 1:
            out += bytes((257 - n, row[i]))
        else:
            j = i + 1
            while j < len(row) and j - i < 128 and (j + 1 >= len(row) or row[j] != row[j + 1]):
                j += 1
            n = j - i
            out += bytes((n - 1,)) + row[i:j]
        i += n
    return bytes(out)


def chunk(name, data):
    return name + struct.pack(">I", len(data)) + data + b"\0" * (len(data) & 1)


def pattern(low, high):
    """A vertical gradient in 16 colours, with an ordered 4 x 4 dither."""
    bayer = ((0, 8, 2, 10), (12, 4, 14, 6), (3, 11, 1, 9), (15, 7, 13, 5))
    top = (1 << DEPTH) - 1
    colours = b"".join(bytes(low[c] + (high[c] - low[c]) * i // top for c in range(3)) for i in range(top + 1))
    body = b""
    for y in range(HEIGHT):
        level = y * top * 16 // (HEIGHT - 1)
        four = [min(top, level // 16 + (level % 16 > bayer[y % 4][x])) for x in range(4)]
        for plane in range(DEPTH):
            nibble = sum((four[x] >> plane & 1) << (3 - x) for x in range(4))
            body += packbits(bytes((nibble * 17,)) * (WIDTH // 8))
    head = struct.pack(">HHhhBBBBHBBhh", WIDTH, HEIGHT, 0, 0, DEPTH, 0, 1, 0, 0, 10, 11, WIDTH, HEIGHT)
    form = b"ILBM" + chunk(b"BMHD", head) + chunk(b"CMAP", colours) + chunk(b"CAMG", struct.pack(">I", 0x8000)) + chunk(b"BODY", body)
    return chunk(b"FORM", form)


def picture(path):
    with open(path, "rb") as f:
        data = f.read()
    if data[:4] != b"FORM" or data[8:12] != b"ILBM" or struct.unpack(">I", data[4:8])[0] + 8 > len(data):
        sys.exit("not a complete IFF ILBM picture: " + path)
    at = data.find(b"BMHD")
    w, h = struct.unpack(">HH", data[at + 8:at + 12])
    return data, ((w + 15) // 16) * 2 * h * max(data[at + 16], 4) * 2


def main(args):
    if len(args) < 3 or args[1] != "--for" or args[2] not in ("wb31", "wb32"):
        sys.exit(__doc__)
    out, own = args[0], {}
    for a in args[3:]:
        name, _, path = a.partition("=")
        if name not in THEMES or not path:
            sys.exit("unknown theme: " + a)
        own[name] = picture(path)
    os.makedirs(out)
    lines = ["LSNTHEME 1", "KICK " + ("40" if args[2] == "wb31" else "47")]
    for name, ends in THEMES.items():
        items = [(own[name][0], name + ".iff", own[name][1] + 600000)] if name in own else []
        items.append((pattern(*ends), name + "-P.iff", 0))
        for data, file, free in items:
            with open(os.path.join(out, file), "wb") as f:
                f.write(data)
            lines.append("ITEM %s %s tile chip %d %d %08x" % (name, file, free, len(data), zlib.crc32(data)))
    manifest = ("\n".join(lines + ["END"]) + "\n").encode("ascii")
    here = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(here, "disk/Calendar"), "rb") as f:
        calendar = f.read()
    for name, data in (("Calendar", calendar), ("Manifest", manifest), ("Complete", b"%08x\n" % zlib.crc32(manifest))):
        with open(os.path.join(out, name), "wb") as f:
            f.write(data)
    print("%s: %d files" % (out, len(os.listdir(out))))


if __name__ == "__main__":
    main(sys.argv[1:])
