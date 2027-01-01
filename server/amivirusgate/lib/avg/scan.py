"""Scans a set of files with every engine and decides one status per file.

AmiScan opens Amiga archives and disk images itself. ClamAV does not know most
Amiga formats, so the contents are unpacked first (avgunpack) and ClamAV gets
every member. Containers that avgunpack does not know (gzip, compress, ISO, deb,
partitioned images ...) are opened with 7-Zip; their contents go through both
engines again. What nobody can open is UNSCANNED, never CLEAN."""
import bisect, collections, json, math, os, re, shutil, stat, struct, tempfile, time, zlib
from .common import STATUS, VERDICT, SandboxError, rmtree, sandbox, sha256, show, tree_size, worst
from .engines import ENGINES, Finding

DISK = ("adf", "adz", "dms", "hdf")
STREAMS = ("gzip", "compress", "xz", "bzip2", "zstd")


def foreign(head, tail=b""):
    """containers that need 7-Zip"""
    if head[:8] == b"AGAPAK2\n": return "agapak"
    if head[:2] == b"\x1f\x8b": return "gzip"
    if head[:2] == b"\x1f\x9d": return "compress"
    if head[:6] == b"\xfd7zXZ\0": return "xz"
    if head[:3] == b"BZh" and head[4:10] == b"1AY&SY": return "bzip2"
    if head[:4] == b"\x28\xb5\x2f\xfd": return "zstd"
    if head[:8] == b"!<arch>\n" and len(head) > 8: return "ar"
    if head[:4] == b"hsqs": return "squashfs"
    if head[:6] in (b"070701", b"070702", b"070707"): return "cpio"
    if head[257:262] == b"ustar": return "tar"
    if head[32769:32774] == b"CD001": return "iso"
    if head[1080:1082] == b"\x53\xef" and head[1024:1028] != b"\0\0\0\0": return "ext"
    if head[510:512] == b"\x55\xaa" and len(head) > 1024:
        if head[54:57] == b"FAT" or head[82:85] == b"FAT": return "fat"
        if any(head[446 + 16 * i + 4] and head[446 + 16 * i] in (0, 0x80) for i in range(4)): return "mbr"
    return None


def sniff(path):
    with open(os.open(path, os.O_RDONLY | os.O_NOFOLLOW), "rb") as f:
        return foreign(f.read(33000))


def agapak(path, out, limit):
    """a container of LSN installers: uncompressed records with a CRC.
    -> {numbered file: name inside}"""
    names, total = {}, 0
    with open(os.open(path, os.O_RDONLY | os.O_NOFOLLOW), "rb") as f:
        def rd(n):
            b = f.read(n)
            if len(b) != n:
                raise ValueError("cut short")
            return b
        for i in range(struct.unpack(">8xI", rd(12))[0]):
            typ, nl = struct.unpack(">BH", rd(3))
            name = rd(nl).decode("latin-1")
            size, want = struct.unpack(">16xII", rd(24))
            total += size
            if total > limit or i > 100000:
                raise ValueError("larger than the limit")
            if typ == 1:
                continue
            q, crc = os.path.join(out, str(i)), 0
            with open(q, "wb") as o:
                while size:
                    b = rd(min(size, 1 << 20))
                    crc, size = zlib.crc32(b, crc), size - len(b)
                    o.write(b)
            if crc != want:
                raise ValueError("CRC error in " + show(name))
            names[q] = show(name)
        if f.read(1):
            raise ValueError("unknown data after the end")
    return names


class Batch:
    """one scan run over `files` (absolute paths); `ro` are the folders they are in"""

    def __init__(self, cfg, work, log=lambda s: None, clam_seen=None):
        self.clam_seen = {} if clam_seen is None else clam_seen      # content hash -> findings, over several batches
        self.cfg, self.pol, self.log = cfg, cfg["policy"], log
        self.work = tempfile.mkdtemp(prefix="scan-", dir=work)
        self.engines = [e(cfg) for e in ENGINES]
        self.stats = {}

    def close(self):
        rmtree(self.work)

    def timed(self, what, fn):
        t = time.time()
        try:
            return fn()
        finally:
            self.stats[what] = round(self.stats.get(what, 0) + time.time() - t, 1)

    # -- unpacking ---------------------------------------------------------------------------------
    def avgunpack(self, paths, ro):
        out = tempfile.mkdtemp(prefix="u-", dir=self.work)
        lst, js = out + ".list", out + ".json"
        with open(lst, "w", encoding="utf-8") as f:
            f.write("".join(p + "\n" for p in paths))
        exe = os.path.join(self.cfg["bin"], "avgunpack")
        pol = self.pol
        sandbox(self.cfg, [exe, out, lst, str(pol["max_memory_file"]), str(min(pol["max_memory_total"], pol["max_total"])), str(pol["max_count"]), str(pol["max_depth"])],
                ro=list(ro) + [exe, lst], out=out, stdout=js)
        with open(js, encoding="utf-8", errors="replace") as f:
            rows = [json.loads(x) for x in f]
        if not rows or not rows.pop().get("done"):
            raise SandboxError("avgunpack gave no complete result")
        for r in rows:
            if r.get("out"):
                r["disk"] = os.path.join(out, r["out"])
        return out, rows

    def seven(self, jobs, ro):
        """jobs: [(path, kind)] -> {path: (folder or None, problem, {file: name inside})}"""
        res = {}
        for p, kind in jobs:
            if kind == "agapak":
                d = tempfile.mkdtemp(prefix="a-", dir=self.work)
                try:
                    res[p] = (d, "", agapak(p, d, self.pol["max_total"]))
                except (ValueError, struct.error) as e:
                    res[p] = (d, "agapak could not be opened completely: %s" % e, {})
        jobs = [j for j in jobs if j[0] not in res]
        if not jobs:
            return res
        out = tempfile.mkdtemp(prefix="z-", dir=self.work)
        script = ("n=0; while IFS= read -r p; do n=$((n+1)); mkdir \"$1/$n\"; "
                  "7z x -y -snl- -p- -bso0 -bsp0 -o\"$1/$n\" -- \"$p\" 2>/tmp/e </dev/null; "
                  "echo \"$n $? $(head -c 200 /tmp/e | tr '\\n' ' ')\"; done < \"$2\"")
        lst, log = out + ".list", out + ".log"
        with open(lst, "w", encoding="utf-8") as f:
            f.write("".join(p + "\n" for p, _ in jobs))
        sandbox(self.cfg, ["/usr/bin/bash", "-c", script, "avg", out, lst], ro=list(ro) + [lst], out=out, stdout=log,
                max_file=self.pol["max_total"])
        with open(log, encoding="utf-8", errors="replace") as f:
            for line in f:
                n, rc, err = (line.rstrip("\n") + "  ").split(" ", 2)
                p, kind = jobs[int(n) - 1]
                d = os.path.join(out, n)
                # rc 1 = warnings only; links and devices are removed: they hold no data to scan
                got = 0
                for m, ds, fs in os.walk(d):
                    os.chmod(m, 0o700)
                    for x in ds + fs:
                        q = os.path.join(m, x)
                        s = os.lstat(q)
                        if stat.S_ISREG(s.st_mode):
                            os.chmod(q, 0o600)
                            got += 1
                        elif not stat.S_ISDIR(s.st_mode):
                            os.unlink(q)
                problem = "" if rc in ("0", "1") and got else "%s could not be opened completely: %s" % (kind, err.strip()[:160] or "empty")
                res[p] = (d if got else None, problem, {})
        for p, kind in jobs:
            res.setdefault(p, (None, kind + " not opened", {}))
        return res

    def seven_test(self, paths, ro):
        """integrity test -> {path: problem or ""}"""
        base = tempfile.mkdtemp(prefix="t-", dir=self.work)
        lst, log = base + ".list", base + ".log"
        with open(lst, "w", encoding="utf-8") as f:
            f.write("".join(p + "\n" for p in paths))
        script = "while IFS= read -r p; do 7z t -p- -bso0 -bsp0 -- \"$p\" 2>/tmp/e </dev/null; echo \"$? $(head -c 200 /tmp/e | tr '\\n' ' ')\"; done < \"$1\""
        sandbox(self.cfg, ["/usr/bin/bash", "-c", script, "avg", lst], ro=list(ro) + [lst], stdout=log)
        with open(log, encoding="utf-8", errors="replace") as f:
            out = f.read().splitlines()
        if len(out) != len(paths):
            raise SandboxError("7z gave an incomplete result")
        return {p: "" if x.split(" ", 1)[0] in ("0", "1") else (x.split(" ", 1)[1].strip()[:160] or "7-Zip error") for p, x in zip(paths, out)}

    def safe_name(self, p):
        try:
            p.encode("utf-8")
        except UnicodeEncodeError:
            return False
        return "\n" not in p and "\r" not in p and "�" not in p

    # -- the scan ----------------------------------------------------------------------------------
    def scan(self, files, ro):
        """-> {path: {engine: (status, [findings])}}, problems count as unscanned"""
        self.unsure = set()                     # engines whose results may not be reused
        self.owner, self.names, self.known = {}, {}, set()      # known: containers that were opened
        alias = os.path.join(self.work, "alias")
        os.makedirs(alias, exist_ok=True)
        first = []
        for i, p in enumerate(files):
            q = p
            if not self.safe_name(p):           # odd names are scanned under a number
                q = os.path.join(alias, "%d%s" % (i, os.path.splitext(p)[1] if self.safe_name(os.path.splitext(p)[1]) else ""))
                shutil.copyfile(p, q, follow_symlinks=False)
            self.owner[q], self.names[q] = p, ""
            first.append(q)
        roots = list(ro) + [self.work]
        problems = {p: [] for p in files}       # coverage gaps, for both engines
        found = {e.name: {p: [] for p in files} for e in self.engines}
        broken = {}
        members, formats = {p: 0 for p in files}, {}
        opened = set()                          # packed files that 7-Zip opened
        clam_input, todo, depth = [], first, 0
        try:
            while todo:
                clam_input += todo
                ami = self.engines[0]
                big = [q for q in todo if os.path.getsize(q) > self.pol["max_memory_file"]]
                todo = [q for q in todo if q not in set(big)]
                if ami.name not in broken and todo:
                    try:
                        for q, fs in self.timed("amiscan", lambda: ami.run(todo, roots, self.work)).items():
                            for f in fs:
                                f["path"] = self.names[q] + f["path"][len(q):]
                                f["key"] = (q, f["path"][len(self.names[q]):])
                            found["amiscan"][self.owner[q]] += fs
                    except (SandboxError, OSError, ValueError, KeyError) as e:
                        broken["amiscan"] = str(e)
                rows = self.timed("unpacking", lambda: self.avgunpack(todo, roots))[1] if todo else []
                jobs, fresh, disks, late = [], {}, {}, {}
                for q in big:                   # contents only, by way of the disk
                    if k := sniff(q):
                        jobs.append((q, k, (q, "")))
                    else:
                        problems[self.owner[q]].append(Finding(path=self.names[q], status="UNSCANNED", name="", reason="larger than %d MB and not a known container" % (self.pol["max_memory_file"] >> 20)))
                inside = sorted(r["path"] for r in rows if r.get("disk") and not r.get("boot"))
                for r in rows:
                    q = r["file"]
                    o, inner = self.owner[q], r["path"][len(q):]
                    disk, name = r.get("disk", q), self.names[q] + inner
                    up = (q, inner.rpartition("/")[0])
                    if "bigger than" in r.get("problem", "") and up in fresh and sniff(disks[up]):
                        late.setdefault(up, []).append(Finding(path=name, status="UNSCANNED", name="", reason=r["problem"]))
                    elif r.get("problem") and not r.get("damaged"):
                        problems[o].append(Finding(path=name, status="UNSCANNED", name="", reason=r["problem"]))
                    elif r.get("problem"):
                        problems[o].append(Finding(path=name, status="ERROR", name="", reason=r["problem"]))
                    if r.get("disk"):
                        members[o] += 1
                        clam_input.append(disk)
                        self.owner[disk], self.names[disk] = o, name
                    if r.get("boot") or (r.get("problem") and not r.get("disk")):
                        continue
                    if r.get("format"):
                        fresh[(q, inner)] = (r["format"], o, name)
                        disks[(q, inner)] = disk
                    else:
                        k = sniff(disk)
                        if k:
                            jobs.append((disk, k, (q, inner)))
                for (q, inner), (fmt, o, name) in fresh.items():
                    if fmt in DISK:
                        pre, at = q + inner + "/", bisect.bisect_left(inside, q + inner + "/")
                        if at == len(inside) or not inside[at].startswith(pre):
                            problems[o].append(Finding(path=name, status="UNSCANNED", name="",
                                                       reason="disk image (%s) without a readable AmigaDOS file system; only the boot block and raw content were checked" % fmt))
                # compressed files that avgunpack opened: it does not notice a cut-off stream, so 7-Zip tests them
                test = [k for k in fresh if k not in late and sniff(disks[k]) in STREAMS]
                if test:
                    bad = self.timed("unpacking", lambda: self.seven_test([disks[k] for k in test], roots))
                    for k in test:
                        if why := bad[disks[k]]:
                            problems[fresh[k][1]].append(Finding(path=fresh[k][2], status="ERROR", name="", reason="damaged: " + why))
                        else:
                            opened.add(k)
                formats.update(fresh)
                self.known |= set(disks.values())
                # one big compressed file that the memory-based reader refused: 7-Zip writes it to disk
                jobs += [(disks[k], sniff(disks[k]), k) for k in late]
                todo = []
                if jobs:
                    depth += 1
                    if depth > self.pol["max_depth"]:
                        for disk, k, _ in jobs:
                            problems[self.owner[disk]].append(Finding(path=self.names[disk], status="UNSCANNED", name="", reason="nested too deeply"))
                        break
                    got = self.timed("unpacking", lambda: self.seven([(d, k) for d, k, _ in jobs], roots))
                    n, size = tree_size(self.work)
                    if size > self.pol["max_total"] or n > self.pol["max_count"]:
                        raise SandboxError("unpacked content is larger than the limit")
                    for disk, k, key in jobs:
                        o, (d, why, inner_names) = self.owner[disk], got[disk]
                        if why:
                            problems[o] += late.get(key, [])
                            problems[o].append(Finding(path=self.names[disk], status="UNSCANNED", name="", reason=why))
                        else:
                            opened.add(key)
                        if not d:
                            continue
                        for m, _, fs in os.walk(d):
                            for x in fs:
                                q = os.path.join(m, x)
                                rel = inner_names.get(q, os.path.relpath(q, d))
                                if not self.safe_name(q):
                                    a = os.path.join(alias, "k%d" % len(self.owner))
                                    os.rename(q, a)
                                    q = a
                                self.owner[q] = o
                                self.names[q] = self.names[disk] + "/" + show(rel)
                                members[o] += 1
                                todo.append(q)
        except (SandboxError, OSError, ValueError) as e:
            broken["coverage"] = str(e)
            for p in files:
                problems[p].append(Finding(path="", status="UNSCANNED", name="", reason="unpacking failed: %s" % e))
        clam = self.engines[1]
        try:
            clam.check_age()
            same, forget = {}, []               # every distinct content once
            for q in clam_input:
                same.setdefault(self.timed("hashing", lambda: sha256(q)), []).append(q)
            new = {h: qs[0] for h, qs in same.items() if h not in self.clam_seen}
            self.stats["clamav_uniek"], self.stats["clamav_onderdelen"] = len(new), len(clam_input)
            if new:
                got = self.timed("clamav", lambda: clam.run(list(new.values()), roots, self.work))
                self.clam_seen.update((h, [dict(f) for f in got[q]]) for h, q in new.items())
                if clam.gaps:                   # these answers are used once and never remembered
                    self.unsure.add("clamav")
                    forget = [h for h, q in new.items() if q in set(clam.gaps)]
            for q, fs in ((q, [Finding(f) for f in self.clam_seen[h]]) for h, qs in same.items() for q in qs):
                o = self.owner[q]
                for f in fs:
                    f["path"] = self.names[q]
                    # too big as one piece, but its contents were opened and scanned
                    if f["status"] == "UNSCANNED" and "Limits" in f["name"] and any(self.names[x].startswith(f["path"] + "/") and self.owner[x] == o for x in clam_input if x != q):
                        f.update(status="CLEAN", reason="too large as a whole; its content was scanned separately")
                    found["clamav"][o].append(f)
            for h in forget:
                self.clam_seen.pop(h, None)
        except (SandboxError, OSError, ValueError, KeyError) as e:
            broken["clamav"] = str(e)
        # a packed file AmiScan's decruncher gave up on is fine when 7-Zip opened it: the contents were rescanned
        for o, fs in found["amiscan"].items():
            for f in fs:
                key = f.pop("key", None)
                if key and f["status"] == "UNSCANNED" and f["reason"].startswith("bigger than") and \
                        (key in opened or (key[0], key[1].rpartition("/")[0]) in opened):
                    f.update(status="CLEAN", reason="too large as a whole; its content was scanned separately")
                elif key and f["status"] in ("ERROR", "UNSCANNED") and key[1].endswith(" (packed contents)") and (key[0], key[1][:-18]) in opened:
                    f.update(status="CLEAN", reason="opened with 7-Zip and scanned again")
        unknown = self.unknown_formats(first, members, formats, roots)
        self.opaque(clam_input, set(first), problems, roots)
        res = {}
        for p in files:
            r = {}
            for e in self.engines:
                fs = found[e.name][p]
                if e.name in broken:
                    st, fs = "ERROR", fs + [Finding(path="", status="ERROR", name="", reason=broken[e.name])]
                    st = worst(f["status"] for f in fs)
                else:
                    st = worst(f["status"] for f in fs)
                r[e.name] = (st, len(fs), [dict(f) for f in fs if f["status"] != "CLEAN"])
            gaps = problems[p] + unknown.get(p, [])
            r["coverage"] = (worst([f["status"] for f in gaps] or ["CLEAN"]), members[p], [dict(f) for f in gaps])
            res[p] = r
        self.unsure |= set(broken)
        return res

    def opaque(self, paths, first, problems, roots):
        """big members that nobody recognises and that look packed or encrypted:
        the engines saw only noise, so the archive around them is not fully scanned"""
        big = [q for q in paths if q not in first and q not in self.known and os.path.getsize(q) >= self.pol["opaque_bytes"] and noise(q)]
        if not big:
            return
        try:
            kinds = self.kinds(big, roots, "opaque")
        except (SandboxError, OSError) as e:
            kinds = ["data"] * len(big)
            self.log("file: %s" % e)
        for q, k in zip(big, kinds):
            if not sniff(q) and not recognised(q, k):
                problems[self.owner[q]].append(Finding(path=self.names[q], status="UNSCANNED", name="", reason="unreadable part (packed or encrypted, unknown format)"))

    def kinds(self, paths, roots, name):
        lst, log = os.path.join(self.work, name + ".list"), os.path.join(self.work, name + ".log")
        with open(lst, "w", encoding="utf-8") as f:
            f.write("".join(q + "\n" for q in paths))
        sandbox(self.cfg, ["/usr/bin/file", "-b", "-e", "elf", "-f", lst], ro=roots, stdout=log)
        with open(log, encoding="utf-8", errors="replace") as f:
            kinds = f.read().splitlines()
        if len(kinds) != len(paths):
            raise SandboxError("file gave an incomplete result")
        return kinds

    def unknown_formats(self, first, members, formats, roots):
        """a file on its own (not a member) whose type nobody recognises"""
        res = {}
        try:
            kinds = self.kinds(first, roots, "file")
        except (SandboxError, OSError) as e:
            return {self.owner[q]: [Finding(path="", status="UNSCANNED", name="", reason=str(e))] for q in first}
        for q, k in zip(first, kinds):
            o = self.owner[q]
            if not members[o] and (q, "") not in formats and not sniff(q) and not recognised(q, k):
                res[o] = [Finding(path="", status="UNSCANNED", name="", reason="unknown file format")]
        return res


def noise(path):
    """does the data look compressed or encrypted? (entropy)"""
    size, bits = os.path.getsize(path), []
    if size < 256:
        return False
    with open(path, "rb") as f:
        for part in (0,) if size <= 1 << 18 else (0.1, 0.35, 0.6, 0.85):
            f.seek(int(size * part))
            b = f.read(1 << 18 if part == 0 else 65536)
            # random data of n bytes measures about 8 - 184/n bits, so the bar is lower for small files
            bits.append(-sum(n / len(b) * math.log2(n / len(b)) for n in collections.Counter(b).values()) + 184 / len(b))
    return sorted(bits)[len(bits) // 3] > (7.9 if size >= 1024 else 7.6)


STRONG = re.compile(r"(PNG|JPEG|GIF|TIFF) image|RIFF|IFF data|Ogg data|Audio file with ID3|MPEG ADTS|ISO Media|Matroska|WebM|PDF document|ELF|PE32|TrueType|OpenType|Web Open Font|"
                    r"(gzip|bzip2|XZ|Zstandard|LZMA|LZ4|compress'd|RAR|7-zip|Zip|LHa|LZX|ARJ|Zoo|Microsoft Cabinet|POSIX tar|cpio|Debian|Squashfs|ISO 9660|ext[234])\b|Linux kernel|U-Boot|Device Tree|DOS/MBR boot")
PACKED = (b"\0\0\x03\xf3", b"\0\0\x03\xe7", b"FORM", b"LIST", b"PP20", b"PX20", b"XPKF", b"RNC\1", b"RNC\2", b"IMP!", b"CrM2", b"CrM!", b"CrND", b"S404", b"AMOS")


def recognised(path, kind):
    """`file` finds some name for one in twenty blocks of noise, so for data that
    looks like noise only an unmistakable signature counts"""
    if noise(path):
        with open(path, "rb") as f:
            return f.read(4) in PACKED or STRONG.match(kind.strip()) is not None
    return kind.strip() != "data" or known_amiga(path)


def known_amiga(path):
    """Amiga formats that `file` calls data"""
    with open(path, "rb") as f:
        b = f.read(65536)
    h = b[:64]
    if not h:
        return True
    plain = sum(c >= 0xA0 or 32 <= c < 127 or c in (8, 9, 10, 12, 13, 27, 0x9B) for c in b)
    if b"\0" not in b and plain >= 0.97 * len(b): return True                                                     # Latin-1 text, with printer or console codes
    if h[2:4] == b"\x4e\xf9" and h[:2] in (b"\x11\x11", b"\x11\x14", b"\x11\x16"): return True                     # Kickstart ROM
    if h[:4] in (b"\0\0\x03\xf3", b"\0\0\x03\xe7", b"\0\0\x03\xfa", b"FORM", b"LIST", b"CAT "): return True   # hunk, IFF
    if h[:2] == b"\xe3\x10" or h[:4] == b"\xe3\x10\0\1": return True                                              # icon
    if h[:2] in (b"\x0f\0", b"\x0f\2", b"\x0f\3"): return True                                                     # font contents
    if re.match(rb"\0\0\0\0\0\0\0\0\0\0", h) and b".font" in h: return True
    return False


def decide(per_engine):
    """one status: the worst of the engines and of the coverage"""
    st = worst(v[0] for v in per_engine.values())
    return st, VERDICT[st]


assert STATUS[0] == "CLEAN"
