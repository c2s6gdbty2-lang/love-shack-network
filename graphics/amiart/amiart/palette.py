"""Palette optimisation and Amiga colour modes: indexed, EHB, HAM6 and HAM8. Deterministic."""
import numpy as np
W = np.array([.55, .75, .35])          # channel weights, close to perceived difference and cheap

def _near(a, p, blok=65536):
    """index of the nearest palette colour for every row of a"""
    a = a.astype(np.float32) * W.astype(np.float32); q = p.astype(np.float32) * W.astype(np.float32); o = np.empty(len(a), np.int32); pq = (q * q).sum(1)
    for i in range(0, len(a), blok): o[i:i + blok] = (pq - 2 * a[i:i + blok] @ q.T).argmin(1)
    return o

def to12(p): return np.clip(np.round(np.asarray(p, float) / 17), 0, 15).astype(np.uint8) * 17

def optimise(rgb, n, twelve=False, ehb=False, rounds=14, keep=()):
    """k-means palette of n colours. twelve: OCS/ECS, 4 bits per channel. ehb: n base colours that also serve at half brightness."""
    u, c = np.unique(rgb.reshape(-1, 3), axis=0, return_counts=True)
    if twelve and not ehb:
        s = to12(u); v, inv = np.unique(s, axis=0, return_inverse=True)
        if len(v) <= n and (np.abs(s.astype(int) - u).max() == 0): return v.astype(np.uint8)
    if len(u) <= n and not twelve and not ehb: return u.astype(np.uint8)
    if len(u) > 60000:
        q = (u >> 2).astype(np.int64); k = q[:, 0] << 12 | q[:, 1] << 6 | q[:, 2]; kk, inv = np.unique(k, return_inverse=True); cc = np.bincount(inv, c); u = np.stack([np.bincount(inv, c * u[:, j]) / cc for j in range(3)], 1); c = cc
    u = u.astype(float); c = np.sqrt(c.astype(float)) * c.astype(float) ** .25          # rare but distinct colours keep a voice
    # start: median cut, without randomness
    B = [np.arange(len(u))]
    while len(B) < n:
        s = [(np.ptp(u[b], axis=0) * W).max() * c[b].sum() ** .5 if len(b) > 1 else -1 for b in B]; k = int(np.argmax(s))
        if s[k] <= 0: break
        b = B.pop(k); j = int((np.ptp(u[b], axis=0) * W).argmax()); b = b[np.argsort(u[b, j], kind="stable")]; cs = np.cumsum(c[b]); m = int(np.clip(np.searchsorted(cs, cs[-1] / 2), 1, len(b) - 1)); B += [b[:m], b[m:]]
    p = np.array([np.average(u[b], axis=0, weights=c[b]) for b in B]); fix = np.asarray(keep, float).reshape(-1, 3)
    for r in range(rounds):
        q = np.vstack([p, p / 2]) if ehb else p; i = _near(u, q); m = len(p); half = i >= m; i = i % m; w = c * np.where(half, .5, 1.) if ehb else c; t = u * np.where(half, 2., 1.)[:, None] if ehb else u
        s = np.bincount(i, w, m); p = np.where(s[:, None] > 0, np.stack([np.bincount(i, w * t[:, j], m) for j in range(3)], 1) / np.maximum(s, 1e-9)[:, None], p); p = np.clip(p, 0, 255)
        if twelve and r >= rounds - 3: p = to12(p).astype(float)
    if len(fix): p[:len(fix)] = fix
    p = to12(p) if twelve else np.round(p).astype(np.uint8)
    return p if ehb else np.unique(p, axis=0)

def dither(rgb, p, strength=1.):
    """Floyd-Steinberg, row by row; strength 0 = nearest colour"""
    if strength <= 0: return _near(rgb.reshape(-1, 3), p).reshape(rgb.shape[:2]).astype(np.uint8)
    h, w = rgb.shape[:2]; q = [tuple(float(v) for v in c) for c in p]; n = len(q); cube = {}; P = np.asarray(p, np.float32) * W.astype(np.float32); pq = (P * P).sum(1); o = np.zeros((h, w), np.uint8); w0, w1, w2 = W
    below = np.zeros((w + 2, 3))
    for y in range(h):
        row = (np.clip(rgb[y] + below[1:-1], -20, 275)).tolist(); below = [[0., 0., 0.] for _ in range(w + 2)]; er = eg = eb = 0.; out = o[y]
        for x in range(w):
            r, g, b = row[x]; r += er; g += eg; b += eb; r = 0. if r < 0 else 255. if r > 255 else r; g = 0. if g < 0 else 255. if g > 255 else g; b = 0. if b < 0 else 255. if b > 255 else b
            k = (int(r) >> 2) << 12 | (int(g) >> 2) << 6 | int(b) >> 2; i = cube.get(k)
            if i is None: i = cube[k] = int((pq - 2 * (P @ np.array([((k >> 12) * 4 + 2) * w0, ((k >> 6 & 63) * 4 + 2) * w1, ((k & 63) * 4 + 2) * w2], np.float32))).argmin())
            out[x] = i; c = q[i]; dr, dg, db = (r - c[0]) * strength, (g - c[1]) * strength, (b - c[2]) * strength; er, eg, eb = dr * .4375, dg * .4375, db * .4375
            a = below[x]; a[0] += dr * .1875; a[1] += dg * .1875; a[2] += db * .1875; a = below[x + 1]; a[0] += dr * .3125; a[1] += dg * .3125; a[2] += db * .3125; a = below[x + 2]; a[0] += dr * .0625; a[1] += dg * .0625; a[2] += db * .0625
        below = np.array(below)
    return o

def best(rgb, n, twelve=False, strength=1.):
    """try several palettes and keep the one that looks closest to the picture after dithering (measured on a sample)"""
    from PIL import Image
    from .restore import vaag
    im = Image.fromarray(rgb); c = [optimise(rgb, n, twelve)]
    for k in (0, 3):
        q = im.quantize(n, Image.MEDIANCUT, kmeans=k, dither=0).getpalette()[:3 * n]; q = np.array(q, np.uint8).reshape(-1, 3); c.append(np.unique(to12(q) if twelve else q, axis=0))
    h, w = rgb.shape[:2]; f = max(1, round(max(h, w) / 240)); s = rgb[h % f // 2::f, w % f // 2::f]; b = vaag(s.astype(float), 1.2)
    e = [float(((vaag(p[dither(s, p, strength)].astype(float), 1.2) - b) ** 2).mean()) for p in c]; return c[int(np.argmin(np.round(e, 6)))]

def by_use(i, p, first=()):
    """most used colour first: Workbench allocates pens in this order"""
    o = np.argsort(-np.bincount(i.ravel(), minlength=len(p)), kind="stable"); v = np.empty(len(p), int); v[o] = np.arange(len(p)); return v[i].astype(np.uint8), np.asarray(p)[o]

def ham(rgb, bits, strength=.5):
    """encode HAM6 (bits=4) or HAM8 (bits=6): (codes, base palette). Per pixel the best of 4 choices, with light error spreading to the right and down."""
    n = 16 if bits == 4 else 64; pal = optimise(rgb, n, twelve=bits == 4, rounds=8); pal = np.vstack([pal, np.zeros((n - len(pal), 3), np.uint8)]); P = pal.astype(float); h, w = rgb.shape[:2]; out = np.zeros((h, w), np.uint8); w2 = W ** 2
    top = (1 << bits) - 1; full = (lambda v: v * 17) if bits == 4 else (lambda v: v << 2 | v >> 4); cur = np.repeat(P[:1], h, 0); err = np.zeros((h, 3)); rows = np.arange(h)
    for x in range(w):                                   # all rows at once, column by column: HAM only depends on the pixel to the left
        t = np.clip(rgb[:, x] + err, 0, 255); i = _near(t, P); best = P[i]; code = i.copy(); d = ((best - t) ** 2 * w2).sum(1)
        for flag, ch in ((1, 2), (2, 0), (3, 1)):
            v = np.clip(np.round(t[:, ch] * top / 255), 0, top).astype(int); c = cur.copy(); c[:, ch] = full(v); e = ((c - t) ** 2 * w2).sum(1); m = e < d; d = np.where(m, e, d); best = np.where(m[:, None], c, best); code = np.where(m, flag << bits | v, code)
        out[:, x] = code; cur = best; err = (t - best) * strength * .5; err[1:] += (t - best)[:-1] * strength * .2
    return out, pal
