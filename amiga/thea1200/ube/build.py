#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026-2027 The Love Shack Network contributors
# SPDX-License-Identifier: MIT
"""build.py OUT_DIR [--tested-cfg SHA256] - build the LSN UBE beta kit from source.

Needs m68k-amigaos-gcc 6.5.0b (amiga-gcc) on the PATH and amitools' xdftool
(set XDFTOOL if it is not on the PATH). The result is repeatable: the same
sources give the same bytes.
"""
import hashlib
import importlib.util
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "../../.."))
NAME = "LSN-UBE-1.0-beta1"
DATE = "01.01.2027 12:00:00.00"
TESTED = "c3190d1b7ffde6f35ad34e7b5978ccfa7c676a53f0ad569a042fe783d993f95f"  # Amiga Game Selector.cfg of AGS 3.1, A1200 edition
CFLAGS = "-noixemul -m68020 -Os -Wall -Wno-pointer-sign -Wno-int-conversion -s".split()
XDF = os.environ.get("XDFTOOL", "xdftool")
DOCS = ("INSTALL.md", "FAQ.md", "KNOWN-ISSUES.md", "TESTING-GUIDE.md", "COMPATIBILITY.md", "LICENCES.md", "TEST-REPORT.md")


def module(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


def load(p):
    with open(p, "rb") as f:
        return f.read()


def run(*a):
    r = subprocess.run(a, capture_output=True, text=True)
    if r.returncode or "ERROR" in r.stdout + r.stderr:
        sys.exit("FAILED: %s\n%s%s" % (a, r.stdout, r.stderr))


def main():
    sys.dont_write_bytecode = True
    out = os.path.abspath(sys.argv[1])
    tested = sys.argv[sys.argv.index("--tested-cfg") + 1] if "--tested-cfg" in sys.argv else TESTED
    kit = os.path.join(out, NAME)
    shutil.rmtree(kit, ignore_errors=True)
    os.makedirs(kit)
    icon = module(os.path.join(ROOT, "amiga/common/tools/icon.py"), "icon")
    tmp = tempfile.mkdtemp()
    try:
        vol = os.path.join(tmp, "LSNAGS")
        shutil.copytree(os.path.join(HERE, "src/disk"), vol, ignore=shutil.ignore_patterns(".*"))
        os.makedirs(vol + "/LSN/C")
        run("m68k-amigaos-gcc", *CFLAGS, "-o", vol + "/LSN/C/PortCheck", os.path.join(HERE, "src/portcheck.c"))
        art = os.path.join(ROOT, "amiga/a600/A600AirPrint")
        for name in ("Connect", "Disconnect", "Diagnose"):
            d = icon.parse(load(art + "/Controle.info"))
            d["tooltypes"] = ["WINDOW=CON:20/20/600/180/LSN - %s/AUTO/CLOSE/WAIT" % name, "STACK=40000"]
            d["x"] = d["y"] = icon.NO_ICON_POSITION
            open(vol + "/" + name + ".info", "wb").write(icon.build(d))
        d = icon.parse(load(art + "/LeesMij.info"))
        d["x"] = d["y"] = icon.NO_ICON_POSITION
        open(vol + "/ReadMe.info", "wb").write(icon.build(d))
        shutil.copyfile(art + "/Disk.info", vol + "/Disk.info")
        shutil.copyfile(os.path.join(ROOT, "LICENSE"), vol + "/LICENSE")
        names = []
        for a, dd, ff in os.walk(vol):
            names += [os.path.relpath(os.path.join(a, q), vol) for q in dd + ff]
        meta = ["LSNAGS:DOS3,%s,%s,%s" % (DATE, DATE, DATE)] + ["%s:%s,%s," % (n, "rwed", DATE) for n in sorted(names, key=str.lower)]
        open(tmp + "/LSNAGS.xdfmeta", "w").write("\n".join(meta) + "\n")
        open(tmp + "/LSNAGS.blkdev", "w").write("chs=8,16,63\nbs=512\n")
        image = os.path.join(kit, "AGS Online.hdf")
        run(XDF, image, "pack", vol)
        # xdftool leaves a stray value in a reserved field of the root block
        x = bytearray(load(image))
        r = len(x) // 1024 * 512
        q = list(struct.unpack_from(">128I", x, r))
        q[124] = q[5] = 0
        q[5] = -sum(q) & 0xFFFFFFFF
        struct.pack_into(">128I", x, r, *q)
        open(image, "wb").write(x)
    finally:
        shutil.rmtree(tmp)
    tool = load(os.path.join(HERE, "kit/lsn_ube.py")).replace(b"@@BOOT_SHA@@", hashlib.sha256(x).hexdigest().encode()).replace(b"@@TESTED_CFG@@", tested.encode())
    open(os.path.join(kit, "lsn_ube.py"), "wb").write(tool)
    faults = module(os.path.join(kit, "lsn_ube.py"), "tool").hdfcheck(image)
    if faults:
        sys.exit("disk image: " + "; ".join(faults))
    os.makedirs(os.path.join(kit, "docs"))
    for f in DOCS:
        shutil.copyfile(os.path.join(HERE, "docs", f), os.path.join(kit, "docs", f))
    shutil.copyfile(os.path.join(HERE, "README.md"), os.path.join(kit, "README.md"))
    for f in ("LICENSE", "LICENSE-docs"):
        shutil.copyfile(os.path.join(ROOT, f), os.path.join(kit, f))
    shutil.copytree(os.path.join(HERE, "src"), kit + "/src", ignore=shutil.ignore_patterns(".*"))
    files = sorted(os.path.relpath(os.path.join(a, f), kit) for a, _, ff in os.walk(kit) for f in ff)
    sums = "".join("%s  %s\n" % (hashlib.sha256(load(os.path.join(kit, f))).hexdigest(), f) for f in files)
    open(os.path.join(kit, "SHA256SUMS.txt"), "w").write(sums)
    archive = os.path.join(out, NAME + ".zip")
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
        for f in files + ["SHA256SUMS.txt"]:
            info = zipfile.ZipInfo(NAME + "/" + f, (2027, 1, 1, 12, 0, 0))
            info.compress_type, info.external_attr = zipfile.ZIP_DEFLATED, 0o644 << 16
            z.writestr(info, load(os.path.join(kit, f)))
    print("%d files\n%s  %s" % (len(files) + 1, hashlib.sha256(load(archive)).hexdigest(), os.path.basename(archive)))


if __name__ == "__main__":
    main()
