"""Optional: add a picture as a theme to a copy of an LSN Adaptive Desktop package. The calendar and the existing themes stay byte-identical."""
import os, re, shutil, zlib

def add(package, out, name, items):
    if not re.fullmatch(r"[A-Za-z0-9]{1,15}", name): raise SystemExit("theme name: 1-15 letters or digits")
    if os.path.exists(out): raise SystemExit("output exists: " + out)
    old = open(os.path.join(package, "Manifest"), "rb").read(); comp = open(os.path.join(package, "Complete")).read().strip()
    if "%08x" % zlib.crc32(old) != comp: raise SystemExit("package is damaged: Complete does not match Manifest")
    r = old.decode("ascii").splitlines()
    if r.pop() != "END": raise SystemExit("package is damaged: END is missing")
    if any(l.split()[:2] == ["ITEM", name] for l in r): raise SystemExit("theme already in package: " + name)
    shutil.copytree(package, out)
    for t in items:
        f, place, mem, mini = t.rsplit(":", 3); n = os.path.basename(f); d = open(f, "rb").read()
        if place not in ("tile", "center") or mem not in ("fast", "chip") or not mini.isdigit() or not re.fullmatch(r"[A-Za-z0-9.-]{1,25}", n) or os.path.exists(os.path.join(out, n)): shutil.rmtree(out); raise SystemExit("wrong item or name in use: " + t)
        open(os.path.join(out, n), "wb").write(d); r.append(f"ITEM {name} {n} {place} {mem} {mini} {len(d)} {zlib.crc32(d):08x}")
    x = ("\n".join(r + ["END"]) + "\n").encode("ascii")
    if len(x) > 7998 or sum(l.startswith("ITEM") for l in r) > 40: shutil.rmtree(out); raise SystemExit("too many themes for LSNTheme")
    open(os.path.join(out, "Manifest"), "wb").write(x); open(os.path.join(out, "Complete"), "w").write(f"{zlib.crc32(x):08x}\n")
    for f in os.listdir(package):
        if f not in ("Manifest", "Complete") and open(os.path.join(package, f), "rb").read() != open(os.path.join(out, f), "rb").read(): raise SystemExit("copy differs: " + f)
    return f"{name}: {len(items)} files added, {len(os.listdir(package)) - 2} existing files unchanged"
