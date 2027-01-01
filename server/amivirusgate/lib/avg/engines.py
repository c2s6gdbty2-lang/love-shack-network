"""The scan engines. Each one is independent: it has its own definitions, its own
health check and its own result per file. To add one, write a class with name,
fingerprint(), health() and run(), and add it to ENGINES."""
import json, os, re, time
from .common import SandboxError, sandbox, show, worst

EICAR = b"X5O!P%@AP[4\\PZX54(P^)7CC)7}$" + b"EICAR-STANDARD-ANTIVIRUS-TEST-FILE!$H+H*"


LAMER = ((60, 0x0012123A), (64, 0x0361343C))
BIT16 = ((480, 0x43726577), (484, 0x20313938))


def inert_bootblock(kind="lamer"):
    """A boot block of zeros with only the two longwords virus checkers look for.
    It holds no virus code and cannot run: a safe test for xvs.library."""
    pats = {"lamer": LAMER, "16bit": BIT16}[kind]
    b = bytearray(1024)
    b[:4] = b"DOS\0"
    for off, val in pats:
        b[off:off + 4] = val.to_bytes(4, "big")
    s = 0
    for i in range(0, 1024, 4):
        s += int.from_bytes(b[i:i + 4], "big")
        s = (s & 0xFFFFFFFF) + (s >> 32)
    b[4:8] = (s ^ 0xFFFFFFFF).to_bytes(4, "big")
    return bytes(b)




class Finding(dict):
    """path (inside the file), status, name, reason"""


class Engine:
    name = ""
    gaps = ()                                   # files the last run gave no answer for

    def __init__(self, cfg):
        self.cfg, self.pol = cfg, cfg["policy"]
        self.defs = os.path.join(cfg["state"], "defs", "current", self.name)

    def selftest(self, work):
        """must find the fixtures and must not flag a clean file"""
        d = os.path.join(work, "selftest-" + self.name)
        os.makedirs(d, exist_ok=True)
        files = {"eicar": EICAR, "clean": b"LSN AmiVirusGate\n"}
        files.update(self.fixtures())
        for n, b in files.items():
            with open(os.path.join(d, n), "wb") as f:
                f.write(b)
        r = self.run([os.path.join(d, n) for n in files], d, work)
        got = {n: worst(f["status"] for f in r.get(os.path.join(d, n), [])) for n in files}
        bad = [n for n in files if got[n] != ("CLEAN" if n == "clean" else "INFECTED")]
        if bad:
            raise SandboxError("self-test failed: " + ", ".join("%s=%s" % (n, got[n]) for n in bad))

    def fixtures(self):
        return {}


class AmiScan(Engine):
    """AmiScan runs the real Amiga xvs.library (VirusZ) in a built-in 68020."""
    name = "amiscan"
    title = "AmiScan / xvs.library"

    def fixtures(self):
        return {"boot-lamer": inert_bootblock("lamer"), "boot-16bit": inert_bootblock("16bit")}

    def versions(self):
        with open(self.defs + "/versions.json") as f:
            return json.load(f)

    def fingerprint(self):
        v = self.versions()
        return "amiscan %s; xvs %s; bootdb %s" % (v["amiscan"], v["xvs"], v["parts"][:12])

    def info(self):
        v = self.versions()
        return {"version": v["amiscan"], "definitions": "xvs.library " + v["xvs"], "updated": v["checked"]}

    def check_age(self):
        pass                                    # xvs.library appears about once a year

    def run(self, paths, ro, work):
        res = {p: [] for p in paths}
        exe = os.path.join(self.cfg["bin"], "amiscan")
        roots = [ro] if isinstance(ro, str) else list(ro)
        for i in range(0, len(paths), 1500):
            part, js = paths[i:i + 1500], os.path.join(work, "amiscan.jsonl")
            _, err = sandbox(self.cfg, [exe, "-libs", self.defs, "-json", "-max", "%dM" % (self.pol["max_memory_file"] >> 20),
                               "-max-total", "%dM" % (min(self.pol["max_memory_total"], self.pol["max_total"]) >> 20)] + part,
                    ro=roots + [exe, os.path.realpath(self.defs), self.defs], stdout=js, ok=(0, 1, 2, 3))
            done = False
            with open(js, encoding="utf-8", errors="replace") as f:
                for line in f:
                    d = json.loads(line)
                    if d.get("summary"):
                        done = True
                        continue
                    if d["file"] not in res:
                        raise SandboxError("amiscan reports an unknown file: " + show(d["file"]))
                    st = {"clean": "CLEAN", "virus": "INFECTED", "damaged": "ERROR", "unchecked": "UNSCANNED"}[d["result"]]
                    res[d["file"]].append(Finding(path=d["path"], status=st, name=d.get("virus", ""), kind=d["kind"],
                                                  reason=d.get("reason", ""), type=d.get("type", "")))
            if not done:
                raise SandboxError("amiscan gave no complete result" + (": " + err.strip()[-200:] if err.strip() else ""))
        return res


class ClamAV(Engine):
    name = "clamav"
    title = "ClamAV"

    def versions(self):
        with open(self.defs + "/versions.json") as f:
            return json.load(f)

    def fingerprint(self):
        v = self.versions()
        return "clamav %s; daily %s; main %s" % (v["clamav"], v["daily"], v["main"])

    def info(self):
        v = self.versions()
        return {"version": v["clamav"], "definitions": "daily %s (%s)" % (v["daily"], v["built"]), "updated": v["checked"]}

    def check_age(self):
        age = (time.time() - self.versions()["built_ts"]) / 86400
        if age > self.pol["clamav_max_age_days"]:
            raise SandboxError("definitions are %d days old" % age)

    def run(self, paths, ro, work):
        res = {p: [] for p in paths}
        lst, log = os.path.join(work, "clam.list"), os.path.join(work, "clam.log")
        with open(lst, "w", encoding="utf-8") as f:
            f.write("".join(p + "\n" for p in paths))
        roots = [ro] if isinstance(ro, str) else list(ro)
        lim = "%dM" % (self.pol["max_file"] >> 20)
        tmp = os.path.join(work, "clam.tmp")
        os.makedirs(tmp, exist_ok=True)
        _, err = sandbox(self.cfg, [self.cfg["clamscan"], "--tempdir=" + tmp, "--database=" + self.defs, "--file-list=" + lst, "--stdout", "--no-summary",
                           "--max-filesize=" + lim, "--max-scansize=" + lim, "--max-files=100000", "--max-recursion=30",
                           "--max-scantime=1200000", "--alert-exceeds-max=yes", "--alert-encrypted=yes"],
                ro=roots + [lst, os.path.realpath(self.defs), self.defs], out=tmp, stdout=log, ok=(0, 1, 2), max_file=self.pol["max_total"])
        with open(log, encoding="utf-8", errors="replace") as f:
            for line in f:
                line = line.rstrip("\n")
                p, sep, v = line.rpartition(": ")
                if not sep or p not in res:
                    continue
                if v in ("OK", "Empty file"):
                    res[p].append(Finding(path=p, status="CLEAN", name="", reason=""))
                elif v.endswith(" FOUND"):
                    n = v[:-6]
                    if re.match(r"Heuristics\.(Limits|Encrypted)", n):
                        st, why = "UNSCANNED", "limit or password: " + n
                    elif n.startswith("Heuristics."):
                        st, why = "SUSPICIOUS", "heuristics"
                    else:
                        st, why = "INFECTED", ""
                    res[p].append(Finding(path=p, status=st, name=n, reason=why))
                else:
                    res[p].append(Finding(path=p, status="ERROR", name="", reason=v))
        self.gaps = [p for p, r in res.items() if not r]
        for p, r in res.items():                # no line at all: not scanned
            if not r:
                r.append(Finding(path=p, status="ERROR", name="", reason="clamscan gave no result" + (": " + err.strip()[-200:] if err.strip() else "")))
        return res


ENGINES = (AmiScan, ClamAV)
