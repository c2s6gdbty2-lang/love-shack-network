"""Fit a picture on a screen without distortion, and keep a provenance map of every output pixel."""
import numpy as np
from PIL import Image
from . import restore as R
RECON, INTERP, ORIGINAL = 0, 1, 2              # provenance classes
NAMES = {RECON: "reconstructed or added", INTERP: "interpolated from the original", ORIGINAL: "original pixel"}
METHODS = ("pixel", "smooth", "restore"); FILLS = ("black", "extend", "blur", "crop")

def enlarge(rgb, h, w, method, fine=(), keep=()):
    """(picture float, provenance). keep areas are only enlarged: they count as original pixels"""
    sh, sw = rgb.shape[:2]; prov = np.full((h, w), INTERP, np.uint8)
    if (h, w) == (sh, sw): prov[:] = ORIGINAL; return rgb.astype(float), prov
    if method == "pixel":
        y, x = (np.arange(h) * sh // h), (np.arange(w) * sw // w)
        if h >= sh and w >= sw: prov[:] = ORIGINAL
        return rgb[y][:, x].astype(float), prov
    if method == "restore" and h >= sh * 1.3 and w >= sw * 1.3 and min(sh, sw) >= 16:
        g, k = R.remaster(rgb, h, w, fine, keep); prov[k == 2] = ORIGINAL; return g, prov
    if h < sh or w < sw: return np.clip(R.verklein(rgb.astype(float), h, w), 0, 255) if h <= sh and w <= sw else np.asarray(Image.fromarray(rgb).resize((w, h), Image.LANCZOS)).astype(float), prov
    return np.asarray(Image.fromarray(rgb).resize((w, h), Image.LANCZOS)).astype(float), prov

def _extend(g, W, x0, dark, straight=None):
    """continue the lines at the left and right edge in their own direction and fade to dark. The picture itself is not touched."""
    H, w = g.shape[:2]; o = np.zeros((H, W, 3)); o[:, x0:x0 + w] = g; ang, coh, _ = R.structuur(g, 1.5, max(1.5, H / 100)); b = min(26, max(4, w // 8))
    for left in (1, 0):
        n = x0 if left else W - x0 - w
        if n <= 0: continue
        k = slice(min(3, b - 1), b) if left else slice(w - b, w - min(3, b - 1)); edge = g[:, k].mean(1); near = g[:, 0 if left else w - 1]
        c, s = (R.vaag((f(2 * ang[:, k]) * coh[:, k]).mean(1)[:, None], H / 50)[:, 0] for f in (np.cos, np.sin)); th = .5 * np.arctan2(s, c); nx, ny = np.cos(th), np.sin(th); sl = np.clip(-nx / np.where(np.abs(ny) < .25, np.copysign(.25, ny), ny), -1.6, 1.6)
        ys = np.arange(H, dtype=float)
        if straight is not None: t = np.clip((ys / H - straight[0]) / max(1e-6, straight[1] - straight[0]), 0, 1); sl = sl * (1 - t * t * (3 - 2 * t))
        for d in range(n):
            x = x0 - 1 - d if left else x0 + w + d; e = d * (1 - d / (3.2 * (n + 2))); y = np.maximum.accumulate(ys + (-sl if left else sl) * e + ys * 1e-6); src = np.interp(ys, y, ys); m = max(0, 1 - d / 26)
            row = np.stack([np.interp(src, ys, edge[:, q]) * (1 - m) + np.interp(src, ys, near[:, q]) * m for q in range(3)], 1); f = max(0., 1 - d / ((n + 2) * .97)) ** 1.35; o[:, x] = row * f + np.asarray(dark, float) * (1 - f)
        u = slice(0, x0) if left else slice(x0 + w, W); o[:, u] = R.vaag(o[:, u], min(1.1, n / 6))
    return o

def fit(rgb, pixel_aspect, W, H, out_aspect=1., method="restore", fill="black", fine=(), keep=(), visible=None, straight=None, dark=None):
    """(picture uint8, provenance, geometry). Screen W x H; out_aspect = width:height of an output pixel; visible = part inside the Workbench window, from top left"""
    VW, VH = visible or (W, H); h, w = rgb.shape[:2]; f = (max if fill == "crop" else min)(VW * out_aspect / (w * pixel_aspect), VH / h); nw, nh = max(1, round(w * pixel_aspect * f / out_aspect)), max(1, round(h * f))
    if fill != "crop": nw, nh = min(nw, VW), min(nh, VH)
    if method == "pixel":                       # whole factors only, otherwise pixels become uneven
        k = f; fy = max(1, int(k + 1e-6)); fx = max(1, round(fy * pixel_aspect / out_aspect))
        while fill != "crop" and (w * fx > VW or h * fy > VH) and fy > 1: fy -= 1; fx = max(1, round(fy * pixel_aspect / out_aspect))
        if w * fx <= VW and h * fy <= VH: nw, nh = w * fx, h * fy
    g, p = enlarge(rgb, nh, nw, method, fine, keep); y0, x0 = (VH - nh) // 2, (VW - nw) // 2; prov = np.zeros((VH, VW), np.uint8)
    if fill == "crop": o = g[-y0:-y0 + VH, -x0:-x0 + VW]; prov = p[-y0:-y0 + VH, -x0:-x0 + VW]
    else:
        prov[y0:y0 + nh, x0:x0 + nw] = p; dk = np.asarray(dark if dark is not None else np.percentile(g.reshape(-1, 3), 3, axis=0) * .6)
        if fill == "extend" and (nw < VW or nh < VH):
            o = _extend(g, VW, x0, dk, straight) if nw < VW else g
            if nh < VH: o = _extend(o.swapaxes(0, 1), VH, y0, dk).swapaxes(0, 1)
        elif fill == "blur":
            s = max(VW / w, VH / h); b = np.asarray(Image.fromarray(rgb).resize((max(VW, round(w * s)), max(VH, round(h * s))), Image.BICUBIC)).astype(float); yy, xx = (b.shape[0] - VH) // 2, (b.shape[1] - VW) // 2; o = R.vaag(b[yy:yy + VH, xx:xx + VW], VH / 24) * .45; o[y0:y0 + nh, x0:x0 + nw] = g
        else: o = np.zeros((VH, VW, 3)); o[y0:y0 + nh, x0:x0 + nw] = g
    o = np.pad(o, ((0, H - VH), (0, W - VW), (0, 0)), "edge"); prov = np.pad(prov, ((0, H - VH), (0, W - VW)))
    src, res = w * pixel_aspect / h, nw * out_aspect / nh; exact = (o == np.round(o)).all()
    noise = 0 if exact else .5 * (np.random.default_rng(1985).random(o.shape[:2] + (1,)) - .5)            # at most one level: avoids bands in dark gradients
    return np.clip(np.floor(o + .5 + noise), 0, 255).astype(np.uint8), prov, dict(picture=[x0, y0, nw, nh], aspect_source=round(src, 4), aspect_result=round(res, 4), distortion_percent=round(abs(res / src - 1) * 100, 2))
