"""Convert one picture to any number of profiles. Sources are read only; everything written is recorded with SHA-256."""
import hashlib, io, json, os
import numpy as np
from PIL import Image
from . import __version__, ilbm, load as L, layout, palette as P, profiles as PR, sheet
sha = lambda b: hashlib.sha256(b).hexdigest()

def encode(pic, p, colours=None, strength=1., note=None):
    """(ILBM bytes, decoded preview)"""
    a = (10, 11) if abs(p["out_aspect"] - 10 / 11) < .01 else (16, 15) if abs(p["out_aspect"] - 16 / 15) < .01 else (8, 15) if abs(p["out_aspect"] - 8 / 15) < .01 else (1, 1); m = p["mode"]
    if m == "rgb24": b = ilbm.write(pic, aspect=a, camg=p["camg"], tekst=note)
    elif m in ("ham6", "ham8"): c, q = P.ham(pic, 4 if m == "ham6" else 6); b = ilbm.write(c, q, p["planes"], p["camg"], a, note)
    elif m == "ehb":
        q = P.optimise(pic, 32, True, True); q = np.vstack([q, np.zeros((32 - len(q), 3), np.uint8)]); i = P.dither(pic, np.vstack([q, q >> 1]), strength); b = ilbm.write(i, q, 6, p["camg"], a, note)
    else:
        n = min(colours or (224 if p["planes"] == 8 and p["chipset"] == "AGA" else 1 << p["planes"]), 1 << p["planes"]); q = P.best(pic, n, m == "indexed12", strength); i, q = P.by_use(P.dither(pic, q, strength), q); b = ilbm.write(i, q, p["planes"], p["camg"], a, note)
    return b, ilbm.read(b)["rgb"]

def psnr(a, b):
    from .restore import vaag
    d = ((vaag(a.astype(float), 1.2) - vaag(b.astype(float), 1.2)) ** 2).mean(); return 99. if d == 0 else round(float(10 * np.log10(65025 / d)), 1)

def convert(path, out, names, prof, method=None, fill="black", colours=None, strength=1., truecolour=True, sheets=True, areas=None, scale=None, name=None, dark=None, straight=None, note=None, crop=None):
    """writes into directory out (must not exist or be empty); returns the metadata"""
    src = open(path, "rb").read(); s = sha(src); im = L.load(src); rgb, pa = im["rgb"], im["pixel_aspect"]; areas = areas or {}; stem = name or os.path.splitext(os.path.basename(path))[0]
    full = rgb
    if crop:
        y0, y1, x0, x1 = crop; H, W = rgb.shape[:2]
        if not (0 <= y0 < y1 <= H and 0 <= x0 < x1 <= W): raise ValueError("crop outside the picture")
        rgb = rgb[y0:y1, x0:x1]; areas = {k: [(a - y0, b - y0, c - x0, d - x0) for a, b, c, d in v] for k, v in areas.items()}
    for v in areas.values():
        for a, b, c, d in v:
            if not (0 <= a < b <= rgb.shape[0] and 0 <= c < d <= rgb.shape[1]): raise ValueError("area outside the picture")
    if os.path.isdir(out) and os.listdir(out): raise ValueError("output directory is not empty: " + out)
    os.makedirs(out, exist_ok=True); meta = dict(tool="LSN AmiArt " + __version__, source=dict(name=os.path.basename(path), bytes=len(src), sha256=s, kind=im["kind"], mode=im["mode"], **im["info"]), generative_ai=False, crop=crop, rights="not checked: do not publish without permission", outputs=[])
    def put(n, b, **k): open(os.path.join(out, n), "wb").write(b); meta["outputs"].append(dict(file=n, bytes=len(b), sha256=sha(b), **k))
    def png(a): f = io.BytesIO(); Image.fromarray(a).save(f, "PNG", optimize=True); return f.getvalue()
    if truecolour:
        b = png(full); assert (np.asarray(Image.open(io.BytesIO(b)).convert("RGB")) == full).all(); put(stem + "-truecolour.png", b, lossless=True); x = ilbm.write(full, aspect=(10, 11) if abs(pa - 10 / 11) < .005 else (1, 1) if abs(pa - 1) < .005 else (max(1, min(255, round(pa * 100))), 100)); assert (ilbm.read(x)["rgb"] == full).all(); put(stem + "-truecolour-24.iff", x, lossless=True)
    if scale:
        h, w = rgb.shape[:2]; k = method or "restore"; g, pr = layout.enlarge(rgb, round(h * scale), round(w * scale * pa) if k != "pixel" else round(w * scale), k, areas.get("fine", ()), areas.get("keep", ())); put("%s-x%g.png" % (stem, scale), png(np.clip(np.round(g), 0, 255).astype(np.uint8)), method=k, square_pixels=k != "pixel")
    items = []
    for n in names:
        p = prof[n]; pic, prov, geo = layout.fit(rgb, pa, p["width"], p["height"], p["out_aspect"], method or p["method"], fill, areas.get("fine", ()), areas.get("keep", ()), p["visible"], straight, dark); b, seen = encode(pic, p, colours, strength, note); share = {layout.NAMES[k]: round(float((prov == k).mean() * 100), 1) for k in (2, 1, 0)}
        put(f"{stem}-{n}.iff", b, profile=n, chipset=p["chipset"], mode=p["mode"], method=method or p["method"], fill=fill, geometry=geo, provenance_percent=share, colours=len(np.unique(seen.reshape(-1, 3), axis=0)), psnr_to_target=psnr(pic, seen), memory=PR.memory(p)); items.append((n, seen, prov, p["out_aspect"], p["mode"]))
        if sheets: put(f"{stem}-{n}-provenance.png", png(prov), legend="0 reconstructed, 1 interpolated, 2 original pixel")
    if sheets and items: put(stem + "-comparison.png", png(np.asarray(sheet.make(stem, rgb, pa, items))))
    if sha(open(path, "rb").read()) != s: raise RuntimeError("source changed while working: " + path)
    meta["source_unchanged"] = True; open(os.path.join(out, "metadata.json"), "w").write(json.dumps(meta, indent=1, ensure_ascii=False) + "\n"); L1 = sorted([o["file"] for o in meta["outputs"]] + ["metadata.json"]); open(os.path.join(out, "SHA256SUMS"), "w").write("".join(f"{sha(open(os.path.join(out, f), 'rb').read())}  {f}\n" for f in L1)); return meta
