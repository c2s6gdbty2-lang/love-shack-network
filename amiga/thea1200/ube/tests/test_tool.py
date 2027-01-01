#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026-2027 The Love Shack Network contributors
# SPDX-License-Identifier: MIT
"""test_tool.py KIT_DIR STICK_COPY ARCHIVE_DIR WORKBENCH_HDF KICKSTART32 - test
lsn_ube.py on a COPY of a stick, with your own Workbench image and Kickstart.

STICK_COPY must hold an AGS folder and no AGS Online. Every file in it is
hashed before and after; the AGS folder must stay the same in every test.
"""
import hashlib
import importlib.util
import io
import os
import shutil
import struct
import sys
import tempfile
from contextlib import redirect_stdout

sys.dont_write_bytecode = True
KIT, STICK, ARCH, WB, ROM = (os.path.abspath(p) for p in sys.argv[1:6])
spec = importlib.util.spec_from_file_location("lsn_ube", os.path.join(KIT, "lsn_ube.py"))
t = importlib.util.module_from_spec(spec)
spec.loader.exec_module(t)
score = []


def ok(name, good, note=""):
    score.append(bool(good))
    print("PASS" if good else "FAIL", "|", name, "|" if note else "", str(note)[:150], flush=True)


def tree(root, full=False):
    """Every path with its SHA-256. Large files: size and time, unless full."""
    out = {}
    for a, dd, ff in os.walk(root):
        for d in dd:
            out[os.path.relpath(os.path.join(a, d), root) + "/"] = ""
        for f in ff:
            p = os.path.join(a, f)
            rel = os.path.relpath(p, root)
            s = os.stat(p)
            if s.st_size > 64 << 20 and not full:
                out[rel] = (s.st_size, s.st_mtime_ns)
                continue
            h = hashlib.sha256()
            with open(p, "rb") as s:
                for b in iter(lambda: s.read(1 << 22), b""):
                    h.update(b)
            out[rel] = h.hexdigest()
    return out


def stops(f, *a, **k):
    try:
        with redirect_stdout(io.StringIO()):
            f(*a, **k)
    except t.Stop as e:
        return str(e)
    return ""


def quiet(f, *a, **k):
    b = io.StringIO()
    with redirect_stdout(b):
        f(*a, **k)
    return b.getvalue()


def answers(*a):
    q = list(a)
    return lambda prompt="": q.pop(0)


GOOD = ("files.example", "Amiga", "amiga", "", "YES")
everything = tree(STICK, full=True)
before = tree(STICK)
text = quiet(t.check, STICK)
ok("check changes nothing", tree(STICK) == before)
ok("check reports the AGS copy", "tested AGS 3.1" in text and "none" in text)
with tempfile.TemporaryDirectory() as empty:
    ok("a stick without AGS is refused", "already holds your own copy" in stops(t.install, empty))
    ok("missing driver archives are explained", "aminet.net" in stops(t.install, STICK, folders=[empty]))
    for name, _, _ in t.ARCHIVES:
        shutil.copy(os.path.join(ARCH, name), empty)
    with open(os.path.join(empty, t.ARCHIVES[0][0]), "r+b") as f:
        f.seek(5000)
        f.write(b"\0\0\0\0")
    ok("a changed driver archive is refused", "not the tested version" in stops(t.install, STICK, folders=[empty]))
for why, a, pw in (("share name of an AGS disk", ("nas", "WHDLoad", "u", ""), "pw"), ("space in the share name", ("nas", "My Files", "u", ""), "pw"),
                   ("quote in the password", ("nas", "Amiga", "u", ""), 'a"b'), ("dollar in the password", ("nas", "Amiga", "u", ""), "a$b"),
                   ("non-ASCII password", ("nas", "Amiga", "u", ""), "päss"), ("empty password", ("nas", "Amiga", "u", ""), ""),
                   ("the same share twice", ("nas", "Amiga", "u", "amiga"), "pw"), ("command in the server name", ("nas;x", "Amiga", "u", ""), "pw"),
                   ("answer is not YES", GOOD[:4] + ("no",), "pw")):
    ok("refused: " + why, stops(t.install, STICK, answers(*a), lambda p, v=pw: v, [ARCH]) and not os.path.exists(os.path.join(STICK, t.CONF)))
real = t.store
def broken(path, data, n=[0]):
    n[0] += 1
    if n[0] == 5:
        raise OSError("simulated: stick removed")
    real(path, data)
t.store = broken
msg = stops(t.install, STICK, answers(*GOOD), lambda p: "pw", [ARCH])
t.store = real
left = set(tree(STICK)) - set(before)
ok("a write error undoes everything", "removed again" in msg and left <= {"Programs/"}, left)
os.makedirs(os.path.join(STICK, t.OWN_DIR))
ok("a folder of someone else is left alone", "not made by this tool" in stops(t.install, STICK, answers(*GOOD), lambda p: "pw", [ARCH]))
os.rmdir(os.path.join(STICK, t.OWN_DIR))

quiet(t.install, STICK, answers("files.example", "Amiga", "amiga", "Library", "YES"), lambda p: "Test.pw-1", [ARCH])
now = tree(STICK)
ok("install keeps every existing file", all(now.get(k) == v for k, v in before.items()))
ok("install adds only its own two folders", all(k.startswith((t.OWN_DIR, t.CONF, "Programs/")) for k in set(now) - set(before)))
ok("the password is not in the record", b"Password" not in t.load(os.path.join(STICK, t.RECORD)) and b"Test.pw-1" not in t.load(os.path.join(STICK, t.RECORD)))
ok("the driver files are the tested ones", all(now[t.CONF + "/Drivers/" + k] == h for k, (_, h) in t.DRIVERS.items()))
ok("installing twice is refused", "already installed" in stops(t.install, STICK))
cfg = os.path.join(STICK, t.NEW_CFG)
with open(cfg, "wb") as f:
    f.write(b"config_description=rewritten by the Menu button\n")
with open(os.path.join(STICK, t.NEW_HDF), "r+b") as f:
    f.seek(70000)
    f.write(b"damage")
ok("check reports changed files", "CHANGED FILES" in quiet(t.check, STICK))
quiet(t.repair, STICK)
ok("repair puts both files back", tree(STICK) == now)
ok("remove needs YES", stops(t.remove, STICK, answers("n")) and tree(STICK) == now)
mine = os.path.join(STICK, t.OWN_DIR, "my notes.txt")
with open(mine, "w") as f:
    f.write("x")
text = quiet(t.remove, STICK, answers("YES"))
ok("remove leaves a file of the user", os.path.exists(mine) and t.OWN_DIR in text)
os.remove(mine)
os.rmdir(os.path.join(STICK, t.OWN_DIR))
if "Programs/" not in before:
    os.rmdir(os.path.join(STICK, "Programs"))
ok("after remove the stick is as before", tree(STICK) == before)

# your own Workbench, on a stick without AGS and next to AGS
original = hashlib.sha256(t.load(WB)).hexdigest()
with tempfile.TemporaryDirectory() as empty:
    bad = os.path.join(empty, "bad.hdf")
    with open(bad, "wb") as f:
        f.write(b"DOS\3" + bytes(1000000))
    ok("workbench: a disk with a wrong size is refused", "cannot" in stops(t.workbench, empty, answers(bad)) or stops(t.workbench, empty, answers(bad)))
    y = bytearray(t.load(WB))
    r = len(y) // 1024 * 512
    y[r + 20] ^= 1
    with open(bad, "wb") as f:
        f.write(y)
    ok("workbench: a damaged disk is refused", "faults" in stops(t.workbench, empty, answers(bad)))
    os.remove(bad)
    for n in ("../x", "a/b", "a,b", "", " x", "x.", "a" * 40):
        ok("workbench: name refused: " + repr(n), stops(t.workbench, empty, answers(WB, "1", n)) and not os.listdir(empty))
    ok("workbench: a file that is not a Kickstart is refused", "Kickstart" in stops(t.workbench, empty, answers(WB, "2", "My 3.2", WB)))
    quiet(t.workbench, empty, answers(WB, "1", "My Workbench 3.1", "files.example", "Amiga", "amiga", "", "YES"), lambda p: "Test.pw-1", [ARCH])
    quiet(t.workbench, empty, answers(WB, "2", "My 3.2 AGA", ROM, "YES"))
    quiet(t.workbench, empty, answers(WB, "3", "My 3.2 RTG", "YES"))
    one = tree(empty, full=True)
    ok("workbench: three entries, disks are equal to yours", sum(v == original for v in one.values()) == 3 and sum(k.endswith(".cfg") for k in one) == 3)
    ok("workbench: a second time the same name is refused", "already exists" in stops(t.workbench, empty, answers(WB, "1", "My 3.2 RTG")))
    for k in one:
        if k.endswith(".cfg"):
            with open(os.path.join(empty, k), "w") as f:
                f.write("x")
    quiet(t.repair, empty)
    ok("workbench: repair puts all start files back", tree(empty, full=True) == one)
    quiet(t.remove, empty, answers("YES"))
    ok("workbench: remove keeps your disks and Kickstart", sorted(k for k in tree(empty) if not k.endswith("/")) == sorted([t.WB_ROM] + [t.WB_DIR + "/" + n + ".hdf" for n in ("My 3.2 AGA", "My 3.2 RTG", "My Workbench 3.1")]))
quiet(t.install, STICK, answers("files.example", "Amiga", "amiga", "", "YES"), lambda p: "Test.pw-1", [ARCH])
now = tree(STICK)
def broken2(src, dst):
    with open(dst, "wb") as f:
        f.write(b"half")
    raise OSError("simulated: stick full")
os.makedirs(os.path.join(STICK, t.WB_DIR))
keep, t.copy = t.copy, broken2
msg = stops(t.workbench, STICK, answers(WB, "1", "Mine", "YES"))
t.copy = keep
ok("workbench: a write error leaves AGS Online as it was", "removed again" in msg and tree(STICK) == now, msg[:60])
quiet(t.workbench, STICK, answers(WB, "1", "Mine", "YES"))
ok("workbench next to AGS Online", all(tree(STICK).get(k) == v for k, v in now.items() if k != t.RECORD))
quiet(t.remove, STICK, answers("YES"))
os.remove(os.path.join(STICK, t.WB_DIR, "Mine.hdf"))
os.rmdir(os.path.join(STICK, t.WB_DIR))
if "Programs/" not in before:
    os.rmdir(os.path.join(STICK, "Programs"))
ok("after all tests the stick is as before", tree(STICK) == before and tree(STICK, full=True) == everything)
ok("your Workbench image was not changed", hashlib.sha256(t.load(WB)).hexdigest() == original)

orig = t.load(os.path.join(STICK, t.AGS_CFG))
ok("a configuration with Windows line ends works", t.make_cfg(orig.replace(b"\n", b"\r\n")) == t.make_cfg(orig))
for why, bad in (("rewritten by Menu", b"config_description=x\n"), ("two boot disks", orig + b"\nhardfile2=rw,dh0:/x/AGS/Amiga Game Selector.hdf,0,0,0,512,0,,uae0\n"), ("DH1 in use", orig + b"\nhardfile2=rw,DH1:/x,0,0,0,512,0,,uae30\n")):
    ok("refused configuration: " + why, stops(t.make_cfg, bad))

image = os.path.join(KIT, "AGS Online.hdf")
ok("the boot disk passes hdfcheck", not t.hdfcheck(image))
x = t.load(image)
root = len(x) // 1024 * 512
for why, at, value in (("xdftool root block fault", root + 496, 4096), ("bitmap marks a used block free", None, None), ("root checksum", root + 20, 1)):
    y = bytearray(x)
    if at:
        struct.pack_into(">I", y, at, value)
    else:
        b = struct.unpack_from(">I", x, root + 316)[0] * 512
        y[b + 4:b + 512] = b"\xff" * 508
    with tempfile.NamedTemporaryFile(suffix=".hdf", delete=False) as f:
        f.write(y)
    ok("hdfcheck finds: " + why, t.hdfcheck(f.name))
    os.remove(f.name)
print(sum(score), "PASS,", len(score) - sum(score), "FAIL")
sys.exit(sum(score) != len(score))
