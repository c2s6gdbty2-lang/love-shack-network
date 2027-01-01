"""Command line. Exit code 0 = all done, 1 = at least one file refused, 2 = wrong use."""
import argparse, hashlib, json, os, sys
from . import __version__, load as L, profiles as PR, layout

def areas(t):
    """kind:y0,y1,x0,x1 in source pixels"""
    k, _, v = t.partition(":"); v = tuple(int(x) for x in v.split(","))
    if k not in ("fine", "keep") or len(v) != 4: raise argparse.ArgumentTypeError("use fine:y0,y1,x0,x1 or keep:y0,y1,x0,x1")
    return k, v

def box(t):
    v = tuple(int(x) for x in t.split(","))
    if len(v) != 4: raise argparse.ArgumentTypeError("use y0,y1,x0,x1")
    return v

def main(argv=None):
    A = argparse.ArgumentParser("amiart", description=f"LSN AmiArt {__version__}: convert, optimise and restore classic Amiga graphics. Sources are never changed."); A.add_argument("--version", action="version", version=__version__); S = A.add_subparsers(dest="cmd", required=True)
    q = S.add_parser("info", help="show what a file is"); q.add_argument("file", nargs="+")
    q = S.add_parser("profiles", help="list output profiles and machines"); q.add_argument("--profiles", dest="extra")
    for c in ("convert", "batch"):
        q = S.add_parser(c, help="one file" if c == "convert" else "a whole directory tree"); q.add_argument("source"); q.add_argument("output"); q.add_argument("-p", "--profile", action="append", default=[]); q.add_argument("-m", "--machine", choices=sorted(PR.MACHINES)); q.add_argument("--profiles", dest="extra", help="JSON file with your own profiles")
        q.add_argument("--method", choices=layout.METHODS); q.add_argument("--fill", choices=layout.FILLS, default="black", help="what to do next to the picture; extend = continue the lines and fade to dark"); q.add_argument("--colours", type=int); q.add_argument("--dither", type=float, default=1.); q.add_argument("--scale", type=float, help="also write an enlarged PNG"); q.add_argument("--no-truecolour", action="store_true"); q.add_argument("--no-sheets", action="store_true")
        if c == "convert": q.add_argument("--crop", type=box, help="y0,y1,x0,x1 in source pixels; the lossless true colour files always keep the whole picture")
        if c == "convert": q.add_argument("--area", type=areas, action="append", default=[], help="fine:y0,y1,x0,x1 (small detail) or keep:... (signature: only enlarged)")
    q = S.add_parser("theme", help="add a picture to an LSN Adaptive Desktop package"); q.add_argument("package"); q.add_argument("output"); q.add_argument("name"); q.add_argument("item", nargs="+", help="FILE:tile|center:fast|chip:MINIMUM")
    q = S.add_parser("verify", help="check SHA256SUMS in a directory tree"); q.add_argument("directory")
    a = A.parse_args(argv); bad = 0
    if a.cmd == "info":
        for f in a.file:
            try: b = open(f, "rb").read(); r = L.load(b); print(json.dumps(dict(file=f, sha256=hashlib.sha256(b).hexdigest(), kind=r["kind"], mode=r["mode"], **r["info"]), ensure_ascii=False))
            except Exception as e: bad = 1; print(f"REFUSED {f}: {e}", file=sys.stderr)
        return bad
    if a.cmd == "verify":
        n = 0
        for d, _, fs in os.walk(a.directory):
            if "SHA256SUMS" in fs:
                for l in open(os.path.join(d, "SHA256SUMS")): s, f = l.rstrip("\n").split("  ", 1); p = os.path.join(d, f); ok = os.path.isfile(p) and hashlib.sha256(open(p, "rb").read()).hexdigest() == s; n += 1; bad |= not ok; ok or print("DIFFERENT", p)
        print(n, "files checked,", "all equal" if n and not bad else "PROBLEM"); return int(bad or not n)
    if a.cmd == "theme":
        from . import theme; print(theme.add(a.package, a.output, a.name, a.item)); return 0
    prof = PR.load(a.extra)
    if a.cmd == "profiles":
        for k, p in prof.items(): m = PR.memory(p); print(f'{k:16} {p["chipset"]:8} {p["width"]}x{p["height"]:<5} {p["mode"]:10} {m["bitmap"] // 1024:5} KB  {p["note"]}')
        print(); [print(f"{k:16} {', '.join(v)}") for k, v in PR.MACHINES.items()]; return 0
    from . import engine; names = a.profile + [n for n in PR.MACHINES.get(a.machine, []) if n not in a.profile]
    for n in names:
        if n not in prof: A.error("unknown profile: " + n)
    kw = dict(method=a.method, fill=a.fill, colours=a.colours, strength=a.dither, truecolour=not a.no_truecolour, sheets=not a.no_sheets, scale=a.scale)
    if a.cmd == "convert":
        ar = {"fine": [v for k, v in a.area if k == "fine"], "keep": [v for k, v in a.area if k == "keep"]}
        try: m = engine.convert(a.source, a.output, names, prof, areas=ar, crop=a.crop, **kw); print(len(m["outputs"]), "files in", a.output); return 0
        except (ValueError, OSError) as e: print("REFUSED", a.source, e, file=sys.stderr); return 1
    src, out = os.path.realpath(a.source), os.path.realpath(a.output)
    if out == src or out.startswith(src + os.sep): A.error("the output directory must not be inside the source directory")
    done = other = 0; rows = []
    for d, ds, fs in os.walk(src):
        ds.sort()
        for f in sorted(fs):
            p = os.path.join(d, f)
            if os.path.islink(p) or not os.path.isfile(p): continue
            with open(p, "rb") as h: kind, _ = L.detect(h.read(16))
            if not kind: other += 1; continue
            rel = os.path.relpath(p, src); t = os.path.join(out, rel + ".amiart")
            try: m = engine.convert(p, t, names, prof, **kw); done += 1; rows.append(dict(source=rel, sha256=m["source"]["sha256"], status="ok", mode=m["source"]["mode"])); print("OK      ", rel, m["source"]["kind"], m["source"]["mode"])
            except Exception as e: bad += 1; rows.append(dict(source=rel, status="refused", reason=f"{type(e).__name__}: {e}")); print("REFUSED ", rel, e); os.path.isdir(t) and not os.listdir(t) and os.rmdir(t)
    os.makedirs(out, exist_ok=True); json.dump(dict(tool="LSN AmiArt " + __version__, pictures=done, refused=bad, other_files=other, files=rows), open(os.path.join(out, "batch.json"), "w"), indent=1, ensure_ascii=False); print(f"{done} converted, {bad} refused, {other} other files skipped"); return int(bool(bad))
