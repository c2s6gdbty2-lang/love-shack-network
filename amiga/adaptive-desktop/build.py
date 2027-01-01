#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026-2027 The Love Shack Network contributors
# SPDX-License-Identifier: MIT
"""build.py OUT.adf - build the installation disk of LSN Adaptive Desktop.

Needs m68k-amigaos-gcc 6.5.0b (amiga-gcc) on the PATH and amitools' xdftool
(set XDFTOOL if it is not on the PATH).
"""
import importlib.util
import os
import shutil
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "../.."))
DATE = "01.01.2027 12:00:00.00"
XDF = os.environ.get("XDFTOOL", "xdftool")
CFLAGS = "-noixemul -m68020 -Os -s -Wno-pointer-sign -Wno-int-conversion -Wno-misleading-indentation".split()


def load(p):
    with open(p, "rb") as f:
        return f.read()


def run(*a):
    r = subprocess.run(a, capture_output=True, text=True)
    if r.returncode or "ERROR" in r.stdout + r.stderr:
        sys.exit("FAILED: %s\n%s%s" % (a, r.stdout, r.stderr))


def main():
    sys.dont_write_bytecode = True
    spec = importlib.util.spec_from_file_location("icon", os.path.join(ROOT, "amiga/common/tools/icon.py"))
    icon = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(icon)
    tmp = tempfile.mkdtemp()
    try:
        vol = os.path.join(tmp, "LSNTHEME")
        os.makedirs(vol + "/Packs")
        src = os.path.join(HERE, "src")
        run("m68k-amigaos-gcc", *CFLAGS, "-o", vol + "/LSNTheme", *(os.path.join(src, f) for f in ("lsntheme.c", "kalender.c", "pakket.c")))
        for f in ("Install", "Remove", "Block", "ReadMe"):
            shutil.copyfile(os.path.join(HERE, "disk", f), os.path.join(vol, f))
        shutil.copyfile(os.path.join(ROOT, "LICENSE"), vol + "/LICENSE")
        for p in ("WB31", "WB32"):
            run(sys.executable, "-I", os.path.join(HERE, "make_pack.py"), vol + "/Packs/" + p, "--for", p.lower())
        art = os.path.join(ROOT, "amiga/a600/A600AirPrint")

        def write(name, source, **change):
            d = icon.parse(load(os.path.join(art, source)))
            d.update(change, x=icon.NO_ICON_POSITION, y=icon.NO_ICON_POSITION)
            with open(os.path.join(vol, name + ".info"), "wb") as f:
                f.write(icon.build(d))
        for f in ("Install", "Remove"):
            write(f, "Controle.info", tooltypes=["WINDOW=CON:20/20/600/200/LSN Adaptive Desktop - %s/CLOSE/WAIT" % f, "STACK=40000"])
        write("ReadMe", "LeesMij.info")
        write("LSNTheme", "Controle.info", type=icon.WBTOOL, deftool=None, tooltypes=None, stack=16384)
        shutil.copyfile(art + "/Disk.info", vol + "/Disk.info")
        names = [os.path.relpath(os.path.join(a, q), vol) for a, dd, ff in os.walk(vol) for q in dd + ff]
        with open(tmp + "/LSNTHEME.xdfmeta", "w") as f:
            f.write("\n".join(["LSNTHEME:DOS0,%s,%s,%s" % (DATE, DATE, DATE)] + ["%s:rwed,%s," % (n, DATE) for n in sorted(names, key=str.lower)]) + "\n")
        with open(tmp + "/LSNTHEME.blkdev", "w") as f:
            f.write("chs=80,2,11\nbs=512\n")
        out = os.path.abspath(sys.argv[1])
        if os.path.exists(out):
            os.remove(out)
        run(XDF, out, "pack", vol)
        x = bytearray(load(out))
        r = len(x) // 1024 * 512
        q = list(struct.unpack_from(">128I", x, r))
        q[124] = q[5] = 0
        q[5] = -sum(q) & 0xFFFFFFFF
        struct.pack_into(">128I", x, r, *q)
        with open(out, "wb") as f:
            f.write(x)
    finally:
        shutil.rmtree(tmp)
    print(out, len(x), "bytes")


if __name__ == "__main__":
    main()
