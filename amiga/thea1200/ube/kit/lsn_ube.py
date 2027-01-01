#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026-2027 The Love Shack Network contributors
# SPDX-License-Identifier: MIT
"""LSN Unified Boot Environment - setup tool, 1.0 beta 1.

Adds start choices to a USB stick for the THEA1200, made from YOUR OWN copies:
  - AGS Online: your AGS with access to your file server
  - your own Workbench 3.1 or 3.2 disk, with the same network access
It never changes a file inside the AGS folder, and only copies your disks.

  python3 lsn_ube.py                     ask what to do
  python3 lsn_ube.py check   DRIVE       look only, change nothing
  python3 lsn_ube.py install DRIVE       add AGS Online
  python3 lsn_ube.py workbench DRIVE     add your own Workbench disk
  python3 lsn_ube.py repair  DRIVE       put the start files back
  python3 lsn_ube.py remove  DRIVE       take everything of LSN away again
  python3 lsn_ube.py hdfcheck FILE...    check FFS disk images

DRIVE is the stick, for example E:\\ or /Volumes/AGS or /media/me/AGS.
Needs Python 3.9 or newer and nothing else. Makes no network connection.
"""
import getpass
import hashlib
import json
import os
import re
import shutil
import struct
import sys

VERSION = "1.0-beta1"
HERE = os.path.dirname(os.path.abspath(__file__))
AGS_CFG = "AGS/Amiga Game Selector.cfg"
AGS_HDF = "AGS/Amiga Game Selector.hdf"
OWN_DIR = "Programs/AGS Online"
NEW_HDF = OWN_DIR + "/AGS Online.hdf"
NEW_CFG = OWN_DIR + "/AGS Online.cfg"
CONF = "LSN-Online"
WB_DIR = "Programs/LSN Workbench"
WB_ROM = WB_DIR + "/kickstart-3.2.rom"
WB_NET = CONF + "/LSN Network.hdf"
STICK = "/tmp/mnt/usb0"  # where the THEA1200 mounts the stick
EDITIONS = {"1": "Workbench 3.1", "2": "Workbench 3.2, AGA screen", "3": "Workbench 3.2, graphics card (RTG) screen"}
WB_BASE = """cpu_type=68020/68881
cpu_model=68020
fpu_model=68881
cpu_compatible=false
cpu_24bit_addressing=false
cpu_speed=max
cpu_throttle=5.0
chipmem_size=4
fastmem_size=8
z3mem_size=32
z3mem_start=0x40000000
chipset=aga
chipset_compatible=A1200
fast_copper=false
bsdsocket_emu=true
sound_output=exact
nr_floppies=0
floppy0type=-1
floppy1type=-1
amiberry.rom_path=/usr/share/amiberry/kickstarts/
amiberry.ignore_gui=yes
amiberry.gfx_scale=dynamicfit
amiberry.gfx_auto_crop=true
amiberry.gfx_auto_height=false
amiberry.scaling_method=1
amiberry.gfx_dynamic_safe_zone=0
gfx_width=1280
gfx_height=720
gfx_width_fullscreen=1280
gfx_height_fullscreen=720
gfx_resolution=hires
gfx_linemode=double2
gfx_colour_mode=32bit
"""
WB_RTG = """gfxcard_size=4
gfxcard_type=ZorroIII
gfxcard_hardware_vblank=false
gfxcard_hardware_sprite=true
gfxcard_multithread=false
gfx_backbuffers_rtg=1
gfx_refreshrate_rtg=50
"""
RECORD = CONF + "/installed.json"
TESTED_CFG = "@@TESTED_CFG@@"
BOOT_SHA = "@@BOOT_SHA@@"

# The SMB2 driver is not part of this kit. You download the two original
# archives yourself; only these exact, tested files are accepted from them.
ARCHIVES = (
    ("smb2fs.m68k-amigaos.lha", "https://aminet.net/disk/misc/smb2fs.m68k-amigaos.lha",
     "375a5ecf6d2e34400b184b67b69982db0f4f79584971be2eccea7d3e33cbcfa8"),
    ("filesysbox.m68k-amigaos.lha", "https://github.com/salass00/filesysbox/releases/tag/V54.10",
     "3df65b1c714f58b0d83fd2b43a22f0a5baf8a8556565f27e7467f2d1a877abd5"),
)
DRIVERS = {  # file on the stick: (path inside the archive, SHA-256)
    "smb2-handler": ("smb2fs/L/smb2-handler.020", "c473f45145f5661d3c697ecf33f748443a9705b557d770937e8eff2ab9f13b24"),
    "filesysbox.library": ("filesysbox/Libs/filesysbox.library.020", "ed691f6cb8e21762d9c068b7bed1f295d504b738fb3e20ade15038113a562590"),
    "FbxDismount": ("filesysbox/C/FbxDismount", "8f28c9a52e995630a6067047d843b68e474d32cca447a07b7cf76391b17e59e6"),
}

class Stop(Exception):
    """A problem that is explained to the user; nothing more is done."""


def sha(data):
    return hashlib.sha256(data).hexdigest()


def load(path):
    with open(path, "rb") as f:
        return f.read()


def store(path, data):
    """Write next to the target, read back, then move into place."""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = path + ".lsn-new"
    try:
        with open(tmp, "wb") as f:
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
        if load(tmp) != data:
            raise Stop("the stick did not return what was written to it: " + path)
        os.replace(tmp, path)
    finally:
        if os.path.exists(tmp):
            os.remove(tmp)


# ---------------------------------------------------------------- LhA (-lh0-, -lh5-)
def lha_files(data):
    """Return {name: bytes}. Every file is checked with the CRC in the archive."""
    out, pos = {}, 0
    while pos < len(data) and data[pos]:
        level, method = data[pos + 20], data[pos + 2:pos + 7]
        packed, size = struct.unpack_from("<II", data, pos + 7)
        name, folder = b"", b""
        if level in (0, 1):
            n = data[pos + 21]
            name, crc = data[pos + 22:pos + 22 + n], struct.unpack_from("<H", data, pos + 22 + n)[0]
            start = pos + data[pos] + 2
            ext = start - 2
        elif level == 2:
            crc, start, ext = struct.unpack_from("<H", data, pos + 21)[0], pos + struct.unpack_from("<H", data, pos)[0], pos + 24
        else:
            raise Stop("this LhA archive has an unknown header type")
        if level:
            n = struct.unpack_from("<H", data, ext)[0]
            at = ext + 2
            while n:
                if n < 3 or at + n > len(data):
                    raise Stop("this LhA archive is damaged")
                kind, body = data[at], data[at + 1:at + n - 2]
                if kind == 1:
                    name = body
                elif kind == 2:
                    folder = body.replace(b"\xff", b"/")
                nxt = struct.unpack_from("<H", data, at + n - 2)[0]
                at += n
                if level == 1:
                    packed -= n
                    start += n
                n = nxt
        body = data[start:start + packed]
        pos = start + packed
        name = (folder + name).split(b"\0")[0].replace(b"\\", b"/").decode("latin-1")
        if method == b"-lhd-":
            continue
        if method == b"-lh0-":
            raw = body
        elif method == b"-lh5-":
            raw = lh5(body, size)
        else:
            raise Stop("this LhA archive uses an unsupported method: " + repr(method))
        if len(raw) != size or crc16(raw) != crc:
            raise Stop("this LhA archive is damaged: " + name)
        out[name] = raw
    return out


def crc16(data):
    table = []
    for i in range(256):
        for _ in range(8):
            i = (i >> 1) ^ 0xA001 if i & 1 else i >> 1
        table.append(i)
    c = 0
    for b in data:
        c = table[(c ^ b) & 255] ^ (c >> 8)
    return c


class Bits:
    def __init__(self, data):
        self.data, self.pos, self.acc, self.n = data, 0, 0, 0

    def take(self, k):
        while self.n < k:
            self.acc = (self.acc << 8) | (self.data[self.pos] if self.pos < len(self.data) else 0)
            self.pos += 1
            self.n += 8
        if self.pos > len(self.data) + 8:
            raise Stop("this LhA archive is damaged")
        self.n -= k
        v = (self.acc >> self.n) & ((1 << k) - 1)
        self.acc &= (1 << self.n) - 1
        return v


def huffman(lengths):
    """Canonical code table {(length, code): symbol}."""
    code, table = 0, {}
    for length in range(1, 17):
        for sym, n in enumerate(lengths):
            if n == length:
                table[(length, code)] = sym
                code += 1
        code <<= 1
    return table


def symbol(bits, table):
    if isinstance(table, int):
        return table
    code = 0
    for length in range(1, 17):
        code = (code << 1) | bits.take(1)
        if (length, code) in table:
            return table[(length, code)]
    raise Stop("this LhA archive is damaged")


def small_table(bits, width, special):
    n = bits.take(width)
    if n == 0:
        return bits.take(width)
    lens = []
    while len(lens) < n:
        v = bits.take(3)
        if v == 7:
            while bits.take(1):
                v += 1
        lens.append(v)
        if len(lens) == special:
            lens += [0] * bits.take(2)
    return huffman(lens)


def lh5(data, size):
    bits, out = Bits(data), bytearray()
    while len(out) < size:
        block = bits.take(16)
        temp = small_table(bits, 5, 3)
        n = bits.take(9)
        if n == 0:
            chars = bits.take(9)
        else:
            lens = []
            while len(lens) < n:
                c = symbol(bits, temp)
                if c == 0:
                    lens.append(0)
                elif c == 1:
                    lens += [0] * (bits.take(4) + 3)
                elif c == 2:
                    lens += [0] * (bits.take(9) + 20)
                else:
                    lens.append(c - 2)
            chars = huffman(lens)
        dist = small_table(bits, 4, -1)
        for _ in range(block):
            if len(out) >= size:
                break
            c = symbol(bits, chars)
            if c < 256:
                out.append(c)
                continue
            p = symbol(bits, dist)
            if p > 1:
                p = (1 << (p - 1)) + bits.take(p - 1)
            if p >= len(out):
                raise Stop("this LhA archive is damaged")
            for _ in range(c - 253):
                out.append(out[-p - 1])
    return bytes(out[:size])


# ---------------------------------------------------------------- PFS3, read only
class PFS3:
    """Reads the volume name of a PFS3 partition. Opens the image read only."""

    def __init__(self, f, offset):
        f.seek(offset + 1024)
        root = f.read(512)
        if root[:3] not in (b"PFS", b"AFS"):
            raise ValueError("not a PFS3 partition")
        self.name = root[21:21 + root[20]].decode("latin-1")


def volumes(path):
    """Yield the PFS3 partitions of a hardfile with a partition table."""
    with open(path, "rb") as f:
        head = f.read(8192)
        at = next((i for i in range(16) if head[i * 512:i * 512 + 4] == b"RDSK"), None)
        if at is None:
            return
        nxt, guard = struct.unpack(">I", head[at * 512 + 28:at * 512 + 32])[0], 0
        while nxt != 0xFFFFFFFF and guard < 32:
            guard += 1
            f.seek(nxt * 512)
            part = f.read(512)
            if part[:4] != b"PART":
                return
            env = struct.unpack(">17I", part[128:196])
            try:
                yield PFS3(f, env[9] * env[3] * env[5] * env[1] * 4)
            except (ValueError, struct.error, IndexError):
                pass
            nxt = struct.unpack(">I", part[16:20])[0]


# ---------------------------------------------------------------- FFS image check
def hdfcheck(path):
    """Check an FFS image completely. Returns a list of faults (empty = good)."""
    x, faults = load(path), []
    if x[:4] not in (b"DOS\1", b"DOS\3") or len(x) % 512 or len(x) < 901120:
        return ["not a plain FFS disk image"]
    n = len(x) // 512
    root = n // 2

    def block(b):
        return struct.unpack_from(">128I", x, b * 512)

    q, used = block(root), bytearray(n)
    used[0] = used[1] = 1
    if q[0] != 2 or q[127] != 1 or q[3] != 72:
        return ["no root block"]
    if sum(q) & 0xFFFFFFFF:
        faults.append("root block checksum")
    if q[124]:
        faults.append("root block: reserved field is not zero (the xdftool fault)")
    if q[78] != 0xFFFFFFFF:
        faults.append("the disk is not validated")

    def claim(b, what):
        if not 2 <= b < n:
            faults.append(what + ": block out of range")
            return False
        if used[b]:
            faults.append(what + ": block used twice")
            return False
        used[b] = 1
        return True

    claim(root, "root")
    maps = [b for b in q[79:104] if b and claim(b, "bitmap")]
    e = q[104]
    while e and claim(e, "bitmap extension"):
        z = block(e)
        maps += [b for b in z[:127] if b and claim(b, "bitmap")]
        e = z[127]
    todo = [(root, "")]
    while todo:
        d, where = todo.pop()
        for b in block(d)[6:78]:
            while b and claim(b, where or "/"):
                h = block(b)
                name = where + "/" + x[b * 512 + 433:b * 512 + 433 + min(30, x[b * 512 + 432])].decode("latin-1")
                if h[0] != 2 or h[1] != b or sum(h) & 0xFFFFFFFF or h[125] != d:
                    faults.append(name + ": bad header")
                    break
                if h[127] == 2:
                    todo.append((b, name))
                elif h[127] == 0xFFFFFFFD:
                    count, c = 0, h
                    while True:
                        if c[2] > 72:
                            faults.append(name + ": bad block list")
                            break
                        count += sum(claim(c[77 - i], name) for i in range(c[2]))
                        if not c[126] or not claim(c[126], name):
                            break
                        c = block(c[126])
                        if c[0] != 16 or sum(c) & 0xFFFFFFFF:
                            faults.append(name + ": bad extension block")
                            break
                    if count != (h[81] + 511) // 512:
                        faults.append(name + ": wrong length")
                b = h[124]
    if len(maps) != -(-(n - 2) // 4064):
        faults.append("wrong number of bitmap blocks")
    else:
        wrong = 0
        for k, b in enumerate(maps):
            m = block(b)
            if sum(m) & 0xFFFFFFFF:
                faults.append("bitmap checksum")
            for i in range(min(4064, n - 2 - k * 4064)):
                wrong += (m[1 + i // 32] >> (i % 32) & 1) == used[2 + k * 4064 + i]
        if wrong:
            faults.append("%d blocks are marked wrongly in the bitmap" % wrong)
    return faults


# ---------------------------------------------------------------- the stick
def find_stick(drive, ags=True):
    drive = os.path.abspath(os.path.expanduser(drive))
    if not ags:
        if not os.path.isdir(drive):
            raise Stop("there is no drive or folder " + drive)
        return drive
    if os.path.basename(drive).lower() == "ags" and os.path.isfile(os.path.join(drive, os.path.basename(AGS_CFG))):
        drive = os.path.dirname(drive)
    for rel in (AGS_CFG, AGS_HDF):
        if not os.path.isfile(os.path.join(drive, rel)):
            raise Stop('"%s" not found on %s. This kit needs a stick that already holds your own copy of AGS for the THEA1200.' % (rel, drive))
    return drive


def make_cfg(data):
    """Derive the AGS Online configuration from the user's own AGS configuration."""
    text = data.decode("latin-1").replace("\r\n", "\n")
    lines = text.split("\n")
    m = [re.match(r"hardfile2=rw,dh0:(.*)/AGS/Amiga Game Selector\.hdf,(.*),0,,uae0\s*$", l, re.I) for l in lines]
    m = [q for q in m if q]
    if len(m) != 1:
        raise Stop("the AGS configuration looks different from the tested one: no single boot disk line. Was it changed by the Menu button? Restore your original AGS configuration first.")
    base, geometry = m[0].group(1), m[0].group(2)
    ags = "%s/%s,%s,0,," % (base, AGS_HDF, geometry)
    used = [int(q) for q in re.findall(r"^uaehf(\d+)=", text, re.M)]
    if len(used) != len(set(used)) or 0 not in used:
        raise Stop("the AGS configuration has an unexpected disk list")
    n = max(used) + 1
    boot = "rw,dh0:%s/%s,63,16,2,512,10,,uae0" % (base, NEW_HDF)
    game = "rw,DH1:%suae%d" % (ags, n)
    conf = "ro,LSNCFG:LSNCFG:%s/%s,-128" % (base, CONF)
    if re.search(r"(?i)(hardfile2|filesystem2)=\w+,(DH1|LSNCFG):", text):
        raise Stop("the AGS configuration already uses the device name DH1 or LSNCFG")
    out, seen = [], set()
    for l in lines:
        key = l.split("=", 1)[0].strip().lower()
        if key == "hardfile2" and l.startswith("hardfile2=rw,dh0:"):
            l = "hardfile2=" + boot
            seen.add("disk")
        elif key == "uaehf0":
            l = "uaehf0=hdf," + boot
            seen.add("unit")
        elif key == "bsdsocket_emu":
            l = "bsdsocket_emu=true"
            seen.add("net")
        elif key == "config_description":
            l = "config_description=AGS Online - LSN UBE " + VERSION
        out.append(l)
        if key == "uaehf%d" % max(used):
            out += ["hardfile2=" + game, "uaehf%d=hdf,%s" % (n, game), "filesystem2=" + conf, "uaehf%d=dir,%s" % (n + 1, conf)]
            seen.add("extra")
    if "net" not in seen:
        out.append("bsdsocket_emu=true")
    if not {"disk", "unit", "extra"} <= seen:
        raise Stop("the AGS configuration looks different from the tested one")
    return "\n".join(out).encode("latin-1")


def ags_volumes(drive):
    names, folder = [], os.path.join(drive, "AGS")
    if not os.path.isdir(folder):
        return names
    for f in sorted(os.listdir(folder)):
        if f.lower().endswith(".hdf") and not f.startswith("._"):
            try:
                names += [(f, v.name) for v in volumes(os.path.join(folder, f))]
            except OSError:
                pass
    return names


def check(drive, quiet=False):
    drive = find_stick(drive)
    problems = []
    cfg = load(os.path.join(drive, AGS_CFG))
    print("Stick:             " + drive)
    print("Free space:        %.1f GB" % (shutil.disk_usage(drive).free / 1e9))
    try:
        make_cfg(cfg)
        print("AGS configuration: " + ("the tested AGS 3.1 file" if sha(cfg) == TESTED_CFG else "usable, but not the tested AGS 3.1 file"))
    except Stop as e:
        problems.append(str(e))
        print("AGS configuration: PROBLEM - " + str(e))
    names = ags_volumes(drive)
    if "workbench" in [n.lower() for f, n in names if f == os.path.basename(AGS_HDF)]:
        print("AGS system disk:   found")
    else:
        problems.append("the AGS system disk has no volume called Workbench")
        print("AGS system disk:   PROBLEM - " + problems[-1])
    if os.path.isfile(os.path.join(drive, RECORD)):
        rec = record(drive)
        bad = [r for r, h in rec["files"].items() if not same(drive, r, h)]
        print("LSN entries:       " + ", ".join((["AGS Online"] if NEW_CFG in rec["files"] else []) + sorted(rec["workbench"])) + (", CHANGED FILES: " + ", ".join(bad) + " (use repair)" if bad else ", start files are unchanged"))
    else:
        print("LSN entries:       none")
    return drive, problems, names


NAME = r"[A-Za-z0-9][A-Za-z0-9 ._-]{0,30}"


def record(drive):
    try:
        r = json.loads(load(os.path.join(drive, RECORD)).decode("utf-8"))
        files = r["files"]
        if not all(re.match(r"(Programs/AGS Online|Programs/LSN Workbench|LSN-Online)/[^\\:]+$", f) and ".." not in f.split("/") for f in files):
            raise ValueError
        for name, edition in r["workbench"].items():
            if not re.match(NAME + r"\Z", name) or edition not in EDITIONS:
                raise ValueError
        return r
    except (ValueError, KeyError, TypeError, AttributeError):
        raise Stop(RECORD + " is damaged")


def same(drive, rel, want):
    p = os.path.join(drive, rel)
    return os.path.isfile(p) and sha(load(p)) == want


def clean_value(label, value, pattern, limit):
    if not value or len(value) > limit or not re.match(pattern + r"\Z", value):
        raise Stop(label + " contains characters that AmigaDOS cannot pass on safely, is empty, or is too long (maximum %d)" % limit)
    return value


def settings(names, ask=input, hidden=getpass.getpass):
    """Ask for the network settings. Returns {file name: text}."""
    name, taken = r"[A-Za-z0-9][A-Za-z0-9_-]*", {n.lower() for _, n in names} | {"workbench", "sys", "ram", "c", "s", "l", "libs", "devs", "fonts", "t", "env", "envarc", "lsnags", "lsncfg", "shared", "dh0", "dh1"}
    print("\nYour file server (a NAS, a Raspberry Pi or a PC with SMB2 or SMB3).\nUse a separate account with access to this one share only: the password is\nstored as readable text on the stick.")
    s = {"Server": clean_value("the server address", ask("Server address or name: ").strip(), r"[A-Za-z0-9][A-Za-z0-9.-]*", 60),
         "Share": clean_value("the share name", ask("Share for reading and writing: ").strip(), name, 28),
         "User": clean_value("the user name", ask("User name: ").strip(), r"[A-Za-z0-9][A-Za-z0-9._-]*", 30),
         "Password": clean_value("the password", hidden("Password (letters, digits and . _ + -): "), r"[A-Za-z0-9._+-]+", 48)}
    second = ask("Second share, read only (Enter = none): ").strip()
    if second:
        s["ReadOnlyShare"] = clean_value("the share name", second, name, 28)
    for k in ("Share", "ReadOnlyShare"):
        if s.get(k, "").lower() in taken:
            raise Stop('the share name "%s" is already the name of an AGS disk. Use another share name.' % s[k])
    if s["Share"].lower() == s.get("ReadOnlyShare", "").lower():
        raise Stop("the two shares must be different")
    return s


def drivers(folders):
    out, missing = {}, []
    for name, url, want in ARCHIVES:
        p = next((q for q in (os.path.join(f, name) for f in folders) if os.path.isfile(q)), None)
        if p is None:
            missing.append("  %s\n    %s" % (name, url))
            continue
        data = load(p)
        if sha(data) != want:
            raise Stop("%s is not the tested version. Expected SHA-256 %s." % (p, want))
        out.update(lha_files(data))
    if missing:
        raise Stop("two free driver archives are needed. Download them and put them next to this tool:\n" + "\n".join(missing))
    got = {}
    for name, (path, want) in DRIVERS.items():
        if sha(out.get(path, b"")) != want:
            raise Stop("the driver file %s is not the tested version" % path)
        got[name] = out[path]
    return got


def boot_disk():
    boot = load(os.path.join(HERE, "AGS Online.hdf"))
    if sha(boot) != BOOT_SHA:
        raise Stop('"AGS Online.hdf" in this kit is damaged. Download the kit again.')
    return boot


def begin(drive, names, ask, hidden, folders):
    """The record, plus the network files when they are not on the stick yet."""
    if os.path.exists(os.path.join(drive, RECORD)):
        return record(drive), {}
    if os.path.exists(os.path.join(drive, CONF)):
        raise Stop('"%s" already exists and was not made by this tool. Nothing was changed.' % CONF)
    driver = drivers(folders or [HERE, os.getcwd()])
    conf = settings(names, ask, hidden)
    files = {CONF + "/Drivers/" + k: v for k, v in driver.items()}
    files.update({CONF + "/Settings/" + k: v.encode("ascii") for k, v in conf.items()})
    return {"tool": VERSION, "files": {}, "workbench": {}}, files


def finish(drive, rec, files, ask, copies=()):
    """Ask, write, and undo everything when something fails."""
    need = sum(-(-len(v) // 1048576) + 1 for v in files.values()) * 1048576 + sum(os.path.getsize(c[0]) + 1048576 for c in copies)
    if shutil.disk_usage(drive).free < need:
        raise Stop("not enough free space: %d MB needed" % (need >> 20))
    print("\nThis adds %d new files. Existing files are not changed." % (len(files) + len(copies)))
    if ask("Type YES to continue: ").strip().upper() != "YES":
        raise Stop("stopped; nothing was changed")
    done, first = [], not os.path.exists(os.path.join(drive, RECORD))
    try:
        for src, rel in copies:
            done.append(rel)
            copy(src, os.path.join(drive, rel))
        for rel, data in files.items():
            done.append(rel)
            store(os.path.join(drive, rel), data)
            # No hash of the password file: a hash of a short password can be guessed.
            if not rel.endswith("/Password"):
                rec["files"][rel] = sha(data)
        if first:
            done.append(RECORD)
        store(os.path.join(drive, RECORD), json.dumps(rec, indent=1).encode("utf-8"))
    except (OSError, Stop) as e:
        erase(drive, done)
        raise Stop("writing failed, the new files were removed again: %s" % e)


def copy(src, dst):
    """Copy a large file and compare the result."""
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    sums = []
    with open(src, "rb") as a, open(dst, "xb") as b:
        h = hashlib.sha256()
        for part in iter(lambda: a.read(1 << 22), b""):
            h.update(part)
            b.write(part)
        b.flush()
        os.fsync(b.fileno())
        sums.append(h.digest())
    with open(dst, "rb") as b:
        h = hashlib.sha256()
        for part in iter(lambda: b.read(1 << 22), b""):
            h.update(part)
        sums.append(h.digest())
    if sums[0] != sums[1]:
        raise Stop("the copy is not the same as " + src)


def install(drive, ask=input, hidden=getpass.getpass, folders=None):
    drive, problems, names = check(drive)
    if problems:
        raise Stop("AGS Online cannot be installed on this stick:\n  " + "\n  ".join(problems))
    boot = boot_disk()
    if os.path.exists(os.path.join(drive, RECORD)) and NEW_CFG in record(drive)["files"]:
        raise Stop("AGS Online is already installed. Use repair, or remove it first.")
    if os.path.exists(os.path.join(drive, OWN_DIR)):
        raise Stop('"%s" already exists and was not made by this tool. Nothing was changed.' % OWN_DIR)
    rec, files = begin(drive, names, ask, hidden, folders)
    for k in ("Share", "ReadOnlyShare"):
        p = os.path.join(drive, CONF, "Settings", k)
        if not files and os.path.isfile(p) and load(p).decode("latin-1").lower() in {n.lower() for _, n in names}:
            raise Stop("a share has the same name as an AGS disk. Remove LSN and install it again with another share name.")
    files.update({NEW_HDF: boot, NEW_CFG: make_cfg(load(os.path.join(drive, AGS_CFG)))})
    finish(drive, rec, files, ask)
    print("\nInstalled. Eject the stick safely.\nOn the THEA1200: activate networking first, then open Programs > AGS Online\nand press HOME on \"AGS Online\". Do not use the MENU button: it rewrites the\nconfiguration file.\nTo connect, press Esc in the AGS launcher, open the disk LSNAGS on the\nWorkbench screen and double click Connect.")


def wb_cfg(name, edition, table):
    """Configuration for the user's own Workbench disk."""
    disk = "rw,dh0:%s/%s/%s.hdf,%s,2,512,0,,uae0" % (STICK, WB_DIR, name, "63,16") if not table else "rw,dh0:%s/%s/%s.hdf,0,0,0,512,0,,uae0" % (STICK, WB_DIR, name)
    net = "rw,DH1:%s/%s,63,16,2,512,-128,,uae1" % (STICK, WB_NET)
    conf = "ro,LSNCFG:LSNCFG:%s/%s,-128" % (STICK, CONF)
    rom = "kickstart_rom_file=kick40068.A1200\nkickstart_rom_file_id=1483A091,KS ROM v3.1 (A1200)\n" if edition == "1" else "kickstart_rom_file=%s/%s\n" % (STICK, WB_ROM)
    return ("config_description=%s - LSN UBE %s\n" % (name, VERSION) + rom + "hardfile2=%s\nuaehf0=hdf,%s\nhardfile2=%s\nuaehf1=hdf,%s\nfilesystem2=%s\nuaehf2=dir,%s\n" % (disk, disk, net, net, conf, conf)
            + WB_BASE + (WB_RTG if edition == "3" else "")).encode("ascii")


def has_table(path):
    with open(path, "rb") as f:
        head = f.read(8192)
    if any(head[i * 512:i * 512 + 4] == b"RDSK" for i in range(16)):
        return True
    if head[:3] != b"DOS" or os.path.getsize(path) % 516096:
        raise Stop("this is not a disk image that can be used: it needs a partition table (RDB), or a plain AmigaDOS disk whose size is a multiple of 516,096 bytes")
    return False


def workbench(drive, ask=input, hidden=getpass.getpass, folders=None):
    drive = find_stick(drive, ags=False)
    print("\nThis copies YOUR OWN Workbench hard disk image to the stick and makes a start\nchoice for it. The original stays as it is. Use a copy without private data.")
    source = os.path.abspath(os.path.expanduser(ask("Your Workbench disk image (.hdf): ").strip().strip('"')))
    if not os.path.isfile(source):
        raise Stop("file not found: " + source)
    table = has_table(source)
    if not table and os.path.getsize(source) < 1 << 30:
        faults = hdfcheck(source)
        if faults and faults != ["not a plain FFS disk image"]:
            raise Stop("this disk image has faults. Repair it first:\n  " + "\n  ".join(faults[:8]))
    print("\n".join("  %s  %s" % q for q in EDITIONS.items()))
    edition = ask("Which system is on it? ").strip()
    if edition not in EDITIONS:
        raise Stop("please choose 1, 2 or 3")
    name = ask("Name for the menu: ").strip()
    if not re.match(NAME + r"\Z", name) or name[-1] in " .":
        raise Stop("use 1 to 31 letters, digits, spaces and . _ - in the name")
    target = "%s/%s" % (WB_DIR, name)
    if any(os.path.exists(os.path.join(drive, target + x)) for x in (".hdf", ".cfg")):
        raise Stop('"%s" already exists on the stick. Choose another name.' % name)
    copies = [(source, target + ".hdf")]
    if edition != "1" and not os.path.exists(os.path.join(drive, WB_ROM)):
        rom = os.path.abspath(os.path.expanduser(ask("Your own Kickstart 3.2 file for the A1200 (.rom): ").strip().strip('"')))
        if not os.path.isfile(rom) or os.path.getsize(rom) != 524288 or load(rom)[:2] != b"\x11\x14":
            raise Stop("this is not a 512 KB Kickstart file")
        copies.append((rom, WB_ROM))
    rec, files = begin(drive, ags_volumes(drive), ask, hidden, folders)
    files[target + ".cfg"] = wb_cfg(name, edition, table)
    if WB_NET not in rec["files"]:
        files[WB_NET] = boot_disk()
    rec["workbench"][name] = edition
    finish(drive, rec, files, ask, copies)
    print("\nInstalled. Eject the stick safely.\nOn the THEA1200: activate networking first, then open Programs > LSN Workbench\nand press HOME on \"%s\". To connect, open the disk LSNAGS and double click\nConnect." % name)


def repair(drive):
    drive = find_stick(drive, ags=False)
    rec = record(drive) if os.path.isfile(os.path.join(drive, RECORD)) else None
    if not rec:
        raise Stop("nothing of LSN is installed on this stick")
    good, n = {}, 0
    if NEW_CFG in rec["files"]:
        find_stick(drive)
        good.update({NEW_HDF: boot_disk(), NEW_CFG: make_cfg(load(os.path.join(drive, AGS_CFG)))})
    for name, edition in rec["workbench"].items():
        disk = os.path.join(drive, WB_DIR, name + ".hdf")
        if os.path.isfile(disk):
            good.update({"%s/%s.cfg" % (WB_DIR, name): wb_cfg(name, edition, has_table(disk)), WB_NET: boot_disk()})
    for rel, data in good.items():
        if not same(drive, rel, sha(data)):
            store(os.path.join(drive, rel), data)
            print("Put back: " + rel)
            n += 1
        rec["files"][rel] = sha(data)
    store(os.path.join(drive, RECORD), json.dumps(rec, indent=1).encode("utf-8"))
    bad = [r for r, h in rec["files"].items() if not same(drive, r, h)]
    if bad:
        raise Stop("these files are damaged as well; remove LSN and install it again: " + ", ".join(bad))
    print("%d file(s) put back. Your settings and your own disks were not changed." % n)


def erase(drive, rels):
    for rel in rels:
        for p in (rel, rel + ".uaem", os.path.join(os.path.dirname(rel), "._" + os.path.basename(rel))):
            p = os.path.join(drive, p)
            if os.path.isfile(p):
                os.remove(p)
    left = []
    for rel in (CONF + "/Drivers", CONF + "/Settings", CONF, OWN_DIR, WB_DIR):
        p = os.path.join(drive, rel)
        if os.path.isdir(p):
            if os.listdir(p):
                left.append(rel)
            else:
                os.rmdir(p)
    return left


def remove(drive, ask=input):
    drive = find_stick(drive, ags=False)
    if not os.path.isfile(os.path.join(drive, RECORD)):
        raise Stop("nothing of LSN is installed on this stick")
    rec = record(drive)
    rels = list(rec["files"]) + [CONF + "/Settings/Password", RECORD]
    print("This removes the %d files that this tool made, including your network\nsettings. Your AGS folder is not changed." % len(rels))
    if rec["workbench"]:
        print("Your own Workbench disks and Kickstart stay in \"%s\", because you may\nhave saved work on them. Delete them yourself if you do not need them." % WB_DIR)
    if ask("Type YES to continue: ").strip().upper() != "YES":
        raise Stop("stopped; nothing was changed")
    left = erase(drive, rels)
    print("Removed." + (" Files that are yours are still in: " + ", ".join(left) if left else ""))


def menu():
    print("LSN Unified Boot Environment " + VERSION + "\n\n 1  Check a stick (changes nothing)\n 2  Install AGS Online\n 3  Add your own Workbench disk\n 4  Repair the start files\n 5  Remove everything of LSN\n")
    what = {"1": "check", "2": "install", "3": "workbench", "4": "repair", "5": "remove"}.get(input("Your choice (Enter = stop): ").strip())
    if not what:
        return 0
    return main([what, input("Drive of the stick, for example E:\\ or /Volumes/AGS: ").strip().strip('"')])


def main(args):
    if not args:
        return menu()
    if args[0] == "hdfcheck" and len(args) > 1:
        bad = 0
        for p in args[1:]:
            faults = hdfcheck(p)
            bad |= bool(faults)
            print(("FAIL " if faults else "PASS ") + p + "".join("\n     " + f for f in faults[:12]))
        return bad
    job = {"check": check, "install": install, "workbench": workbench, "repair": repair, "remove": remove}.get(args[0])
    if not job or len(args) != 2:
        print(__doc__)
        return 2
    result = job(args[1])
    return 1 if args[0] == "check" and result[1] else 0


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except Stop as e:
        sys.exit("STOP: %s" % e)
    except (KeyboardInterrupt, EOFError):
        sys.exit("\nStopped.")
    except OSError as e:
        sys.exit("STOP: %s" % e)
