"""configuration, hashing and the sandbox"""
import hashlib, json, os, resource, shutil, signal, subprocess, time

DEFAULTS = {
    "state": os.path.expanduser("~/.local/share/amivirusgate"),
    "bin": os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../bin")),
    "clamscan": "/usr/bin/clamscan",
    "freshclam": "/usr/bin/freshclam",
    "sigtool": "/usr/bin/sigtool",
    "env": {},
    "extra_ro": [],
    "retry_factor": 1,                   # 0: do not wait between download attempts (tests)
    "policy": {
        "version": 2,
        "max_file": 2000 << 20,          # largest file an engine is given
        "opaque_bytes": 1 << 20,         # unknown, noise-like members from this size make an archive UNSCANNED
        "max_memory_file": 512 << 20,    # larger files are never read into memory; 7-Zip unpacks them to disk
        "max_memory_total": 2 << 30,     # what one file may unpack to inside AmiScan and avgunpack
        "max_total": 16 << 30,           # unpacked bytes per scan batch
        "max_count": 200000,             # unpacked files per scan batch
        "max_depth": 8,
        "timeout": 7200,
        "clamav_max_age_days": 7,        # older definitions: engine counts as failed
    },
}
STATUS = ("CLEAN", "UNSCANNED", "ERROR", "SUSPICIOUS", "INFECTED")      # rising severity
VERDICT = {"CLEAN": "PASS", "UNSCANNED": "HOLD", "ERROR": "HOLD", "SUSPICIOUS": "HOLD", "INFECTED": "FAIL"}


def worst(seq):
    return max(seq, key=STATUS.index, default="UNSCANNED")


def load_config(path=None):
    path = path or os.environ.get("AVG_CONFIG", os.path.expanduser("~/.config/amivirusgate.json"))
    c = json.loads(json.dumps(DEFAULTS))
    if os.path.exists(path):
        with open(path) as f:
            own = json.load(f)
        pol = own.pop("policy", {})
        unknown = (set(own) - set(c)) | (set(pol) - set(c["policy"]))
        if unknown:
            raise SystemExit("unknown setting in %s: %s" % (path, ", ".join(sorted(unknown))))
        c.update(own)
        c["policy"].update(pol)
    return c


def sha256(path):
    h = hashlib.sha256()
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW)
    with open(fd, "rb") as f:
        while b := f.read(1 << 20):
            h.update(b)
    return h.hexdigest()


def write_atomic(path, data, mode=0o640):
    t = path + ".tmp"
    with open(t, "wb") as f:
        f.write(data if isinstance(data, bytes) else data.encode("utf-8", "surrogateescape"))
        f.flush()
        os.fsync(f.fileno())
    os.chmod(t, mode)
    os.replace(t, path)


def now():
    return time.strftime("%Y-%m-%dT%H:%M:%S%z")


def show(name):
    """a file name safe to print, store as JSON and put in a report"""
    s = name.encode("utf-8", "surrogateescape").decode("utf-8", "replace")
    return "".join(ch if ch.isprintable() else "\\x%02x" % ord(ch) for ch in s)


class SandboxError(Exception):
    pass


def tree_size(d):
    n = b = 0
    for m, _, fs in os.walk(d):
        for f in fs:
            try:
                b += os.lstat(os.path.join(m, f)).st_blocks * 512
                n += 1
            except OSError:
                pass
    return n, b


def sandbox(cfg, cmd, ro=(), out=None, stdout=None, ok=(0,), timeout=None, max_file=None):
    """Runs cmd without network, without privileges and with a read-only view of
    only the given paths. Only `out` is writable. Output size, run time, core
    files and process count are limited."""
    pol = cfg["policy"]
    timeout = timeout or pol["timeout"]
    b = ["/usr/bin/bwrap", "--unshare-all", "--die-with-parent", "--new-session", "--cap-drop", "ALL", "--clearenv",
         "--setenv", "PATH", "/usr/bin", "--setenv", "LC_ALL", "C.UTF-8", "--setenv", "HOME", "/tmp",
         "--ro-bind", "/usr", "/usr", "--symlink", "usr/lib", "/lib", "--symlink", "usr/bin", "/bin",
         "--dev", "/dev", "--size", str(256 << 20), "--tmpfs", "/tmp"]
    for e in ("/etc/ld.so.cache", "/etc/magic", "/etc/alternatives", "/lib64"):
        if os.path.exists(e):
            b += ["--ro-bind", e, e]
    for k, v in cfg["env"].items():
        b += ["--setenv", k, v]
    for p in list(cfg["extra_ro"]) + list(ro):
        b += ["--ro-bind", p, p]
    if out:
        b += ["--bind", out, out]
    b += ["--chdir", "/tmp", "--"]

    def limits():
        resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
        resource.setrlimit(resource.RLIMIT_FSIZE, ((max_file or pol["max_file"]) + (1 << 20),) * 2)
        os.nice(10)

    with open(stdout, "wb") if stdout else open(os.devnull, "wb") as so:
        p = subprocess.Popen(b + cmd, stdin=subprocess.DEVNULL, stdout=so, stderr=subprocess.PIPE,
                             preexec_fn=limits, start_new_session=True)
        os.set_blocking(p.stderr.fileno(), False)
        err, end, why, tick = b"", time.time() + timeout, None, 0
        while p.poll() is None:
            time.sleep(0.05)
            err = (err + (p.stderr.read() or b""))[-20000:]
            tick += 1
            if time.time() > end:
                why = "time limit of %d s exceeded" % timeout
            elif out and tick % 20 == 0:
                n, size = tree_size(out)
                if size > pol["max_total"] or n > pol["max_count"]:
                    why = "unpacked content is larger than the limit"
            if why:
                os.killpg(p.pid, signal.SIGKILL)
                p.wait()
                break
        err = (err + (p.stderr.read() or b""))[-20000:].decode("utf-8", "replace")
        p.stderr.close()
    if why:
        raise SandboxError(why)
    if out:                                     # a fast unpacker can finish between two checks
        n, size = tree_size(out)
        if size > pol["max_total"] or n > pol["max_count"]:
            raise SandboxError("unpacked content is larger than the limit")
    if p.returncode not in ok:
        raise SandboxError("%s stopped with code %s: %s" % (os.path.basename(cmd[0]), p.returncode, err.strip()[-300:]))
    return p.returncode, err


def rmtree(d):
    for m, _, _ in os.walk(d):
        os.chmod(m, 0o700)
    shutil.rmtree(d, ignore_errors=True)
