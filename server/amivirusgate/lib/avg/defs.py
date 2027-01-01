"""Definitions: fetched into a new folder, tested there, and only then put into
use by switching one link. The previous set is kept for rollback."""
import hashlib, json, os, re, shutil, subprocess, tempfile, time
from datetime import datetime
from .common import SandboxError, now, rmtree, sha256, write_atomic
from .engines import AmiScan, ClamAV


def run(cfg, cmd, timeout=1800):
    r = subprocess.run(cmd, capture_output=True, text=True, errors="replace", timeout=timeout,
                       env={"PATH": "/usr/bin:/bin", "LC_ALL": "C.UTF-8", "HOME": cfg["state"], **cfg["env"]})
    return r.returncode, r.stdout + r.stderr


def base(cfg):
    return os.path.join(cfg["state"], "defs")


def fetch_clamav(cfg, d):
    conf = os.path.join(base(cfg), "freshclam.conf")
    write_atomic(conf, "DatabaseDirectory %s\nDatabaseMirror database.clamav.net\nDatabaseOwner %s\nTestDatabases yes\n"
                 % (d, subprocess.run(["/usr/bin/id", "-un"], capture_output=True, text=True).stdout.strip()))
    rc, out = run(cfg, [cfg["freshclam"], "--config-file=" + conf, "--stdout"])
    if rc:
        raise SandboxError("freshclam: " + out.strip()[-300:])
    v = {"checked": now()}
    for part in ("main", "daily", "bytecode"):
        f = next((os.path.join(d, part + x) for x in (".cld", ".cvd") if os.path.exists(os.path.join(d, part + x))), None)
        if not f:
            raise SandboxError("a ClamAV part is missing: " + part)
        rc, out = run(cfg, [cfg["sigtool"], "--info", f])
        if rc or "Verification OK" not in out:
            raise SandboxError("the signature of %s is wrong" % part)
        v[part] = re.search(r"Version: (\d+)", out)[1]
        if part == "daily":
            t = re.search(r"Build time: (.+)", out)[1]
            v["built"] = t
            v["built_ts"] = datetime.strptime(t.strip(), "%d %b %Y %H:%M %z").timestamp()
    rc, out = run(cfg, [cfg["clamscan"], "--version"])
    v["clamav"] = re.search(r"ClamAV ([\w.]+)", out)[1]
    return v


def fetch_amiscan(cfg, d):
    exe = os.path.join(cfg["bin"], "amiscan")
    for wait in (2, 5, 10, 20, 40, 60, 0):      # Aminet often cuts a download short; what has arrived is kept
        rc, out = run(cfg, [exe, "-libs", d, "-update"])
        if not rc:
            break
        time.sleep(wait * cfg.get("retry_factor", 1))
    if rc or not os.path.exists(d + "/xvs.library"):
        raise SandboxError("amiscan -update: " + out.strip()[-300:])
    return amiscan_versions(cfg, d)


def amiscan_versions(cfg, d):
    rc, out = run(cfg, [os.path.join(cfg["bin"], "amiscan"), "-libs", d, "-version"])
    m = re.search(r"AmiScan (\S+)[\s\S]*xvs\.library\s+(\S+ \([\d.]+\))", out)
    if not m:
        raise SandboxError("amiscan -version: " + out[-200:])
    h = hashlib.sha256()
    for r, ds, fs in os.walk(d):
        ds.sort()
        for f in sorted(fs):
            if f not in ("amiscan-update.json", "versions.json") and "archives" not in r:
                h.update((os.path.relpath(os.path.join(r, f), d) + sha256(os.path.join(r, f))).encode())
    return {"amiscan": m[1], "xvs": m[2], "xvs_sha256": sha256(d + "/xvs.library"), "parts": h.hexdigest(), "checked": now()}


def update(cfg):
    """-> list of messages. Each engine is updated on its own: one that cannot
    be reached keeps its present definitions and does not hold up the other."""
    b = base(cfg)
    os.makedirs(b, exist_ok=True)
    cur = os.path.realpath(b + "/current") if os.path.exists(b + "/current") else None
    new = tempfile.mkdtemp(prefix="set-", dir=b)
    os.chmod(new, 0o755)
    msgs, fresh = [], 0
    for name, fetch in (("clamav", fetch_clamav), ("amiscan", fetch_amiscan)):
        d = os.path.join(new, name)
        old = os.path.join(cur, name) if cur else None
        if old and os.path.isdir(old):
            shutil.copytree(old, d)
        else:
            os.makedirs(d)
        try:
            v = fetch(cfg, d)
            write_atomic(d + "/versions.json", json.dumps(v), 0o644)
            tmp = dict(cfg, state=os.path.join(new, "probe"))      # test the new set, not the one in use
            os.makedirs(tmp["state"] + "/defs", exist_ok=True)
            link = tmp["state"] + "/defs/current"
            if not os.path.islink(link):
                os.symlink(new, link)
            eng = ClamAV(tmp) if name == "clamav" else AmiScan(tmp)
            eng.selftest(tmp["state"])
            msgs.append("%s: %s" % (name, eng.fingerprint()))
            fresh += 1
        except (SandboxError, OSError, ValueError, KeyError, TypeError, AttributeError, StopIteration, subprocess.TimeoutExpired) as e:
            rmtree(d)
            if old and os.path.isdir(old):
                shutil.copytree(old, d)
                msgs.append("%s: update failed, the previous definitions stay in use (%s)" % (name, e))
            else:
                msgs.append("%s: update failed, no definitions (%s)" % (name, e))
    rmtree(new + "/probe")
    if fresh:
        if cur:
            swap(b, "previous", cur)
        swap(b, "current", new)
    else:
        rmtree(new)
    keep = {os.path.realpath(b + "/" + x) for x in ("current", "previous") if os.path.exists(b + "/" + x)}
    for x in os.listdir(b):
        if x.startswith("set-") and os.path.join(os.path.realpath(b), x) not in keep:
            rmtree(os.path.join(b, x))
    return msgs, fresh == 2


def swap(b, name, target):
    t = os.path.join(b, name + ".new")
    if os.path.lexists(t):
        os.unlink(t)
    os.symlink(os.path.basename(target), t)
    os.replace(t, os.path.join(b, name))


def rollback(cfg):
    b = base(cfg)
    if not os.path.exists(b + "/previous"):
        raise SandboxError("there are no previous definitions")
    cur, prev = os.path.realpath(b + "/current"), os.path.realpath(b + "/previous")
    swap(b, "current", prev)
    swap(b, "previous", cur)
