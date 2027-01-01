"""Traceable restoration and enlargement: no AI model, no invented detail. MIT licence.
Steps: 1 smooth dither patterns, 2 enlarge along the local line direction, 3 feed back to the source pixels, 4 sharpen existing edges."""
import numpy as np
from PIL import Image, ImageFilter

def vaag(a, s):
    """Gauss per kanaal, randen herhaald"""
    if s <= 0: return a
    n = max(1, int(3 * s + .5)); k = np.exp(-.5 * (np.arange(-n, n + 1) / s) ** 2); k /= k.sum()
    for as_ in (0, 1):
        p = [(0, 0)] * a.ndim; p[as_] = (n, n); b = np.pad(a, p, "edge"); o = 0
        for i, w in enumerate(k): o = o + w * np.take(b, range(i, i + a.shape[as_]), as_)
        a = o
    return a

def ontdither(a, sr=34., straal=2, rondes=2, echt=70.):
    """bilateraal: mengt buren met vergelijkbare kleur; sterke lijnen blijven staan. Gidsbeeld = licht vervaagde versie, zodat
    dambordpatronen wel en contouren niet worden gemengd."""
    for _ in range(rondes):
        g = vaag(a, .8); p = np.pad(a, ((straal,) * 2, (straal,) * 2, (0, 0)), "edge"); q = np.pad(g, ((straal,) * 2, (straal,) * 2, (0, 0)), "edge"); h, w = a.shape[:2]; o = 0; t = 0
        for dy in range(-straal, straal + 1):
            for dx in range(-straal, straal + 1):
                b = p[straal+dy:straal+dy+h, straal+dx:straal+dx+w]; d = ((q[straal+dy:straal+dy+h, straal+dx:straal+dx+w] - g) ** 2).sum(2)
                f = np.exp(-d / (2 * sr * sr) - (dx * dx + dy * dy) / (2 * 1.1 ** 2)); o = o + f[..., None] * b; t = t + f
        n = o / t[..., None]; verschil = np.abs(n - a).max(2, keepdims=True); k = np.clip(1.5 - verschil / echt, 0, 1); a = n * k + a * (1 - k)   # grote afwijking = echt detail
    return a

def structuur(a, s1=.7, s2=1.5):
    L = a @ np.array([.30, .59, .11]); L = vaag(L, s1); gy, gx = np.gradient(L); J = [vaag(v, s2) for v in (gx * gx, gx * gy, gy * gy)]
    hoek = .5 * np.arctan2(2 * J[1], J[0] - J[2]); r = np.sqrt((J[0] - J[2]) ** 2 + 4 * J[1] ** 2); coh = r / (J[0] + J[2] + 12.)
    return hoek, np.clip(coh, 0, 1), np.sqrt(J[0] + J[2])

def monster(v, Y, X):
    h, w = v.shape[:2]; Y = np.clip(Y, 0, h - 1.001); X = np.clip(X, 0, w - 1.001); y = Y.astype(int); x = X.astype(int); fy, fx = Y - y, X - x
    if v.ndim == 3: fy, fx = fy[..., None], fx[..., None]
    return (v[y, x] * (1 - fx) + v[y, x + 1] * fx) * (1 - fy) + (v[y + 1, x] * (1 - fx) + v[y + 1, x + 1] * fx) * fy

def stuurschaal(a, H, W, lang=1.25, smal=.44, rond=.60, straal=3):
    """sturende kernregressie: elke uitvoerpixel is een gewogen gemiddelde van bronpixels, uitgerekt LANGS de plaatselijke lijn"""
    h, w = a.shape[:2]; hoek, coh, _ = structuur(a); Y, X = np.mgrid[0:H, 0:W]; Y = (Y + .5) * h / H - .5; X = (X + .5) * w / W - .5
    c2, s2 = monster(np.cos(2 * hoek) * coh, Y, X), monster(np.sin(2 * hoek) * coh, Y, X); k = np.clip(np.hypot(c2, s2) * 1.25, 0, 1); th = .5 * np.arctan2(s2, c2)
    sn = rond + (smal - rond) * k; sl = rond + (lang - rond) * k; ct, st = np.cos(th), np.sin(th); y0, x0 = np.round(Y).astype(int), np.round(X).astype(int); o = 0; t = 0
    for dy in range(-straal, straal + 1):
        for dx in range(-straal, straal + 1):
            yy, xx = y0 + dy, x0 + dx; ry, rx = yy - Y, xx - X; n = rx * ct + ry * st; l = -rx * st + ry * ct
            f = np.exp(-.5 * ((n / sn) ** 2 + (l / sl) ** 2)); o = o + f[..., None] * a[np.clip(yy, 0, h - 1), np.clip(xx, 0, w - 1)]; t = t + f
    return o / t[..., None]

def verklein(a, h, w):
    """exact vlakgemiddelde, ook bij niet-gehele factoren"""
    def as0(a, n):
        N = a.shape[0]; c = np.concatenate([np.zeros((1,) + a.shape[1:]), np.cumsum(a, 0)]); e = np.linspace(0, N, n + 1); i = np.minimum(e.astype(int), N - 1); f = (e - i).reshape((-1,) + (1,) * (a.ndim - 1)); v = c[i] * (1 - f) + c[i + 1] * f
        return np.diff(v, axis=0) * n / N
    return as0(as0(a, h).swapaxes(0, 1), w).swapaxes(0, 1)

def terugkoppel(g, bron, rondes=6, stap=.8):
    """corrigeert zodat het verkleinde resultaat weer op de (ontditherde) bronpixels uitkomt: kleuren en vorm blijven van de bron"""
    H, W = g.shape[:2]; h, w = bron.shape[:2]
    for _ in range(rondes):
        d = bron - verklein(g, h, w); Y, X = np.mgrid[0:H, 0:W]; g = g + stap * monster(d, (Y + .5) * h / H - .5, (X + .5) * w / W - .5)
    return g

def scherp(g, schaal, kracht=.9, rondes=3):
    """schokfilter: maakt bestaande overgangen steiler zonder halo's (waarden blijven binnen het plaatselijke minimum en maximum)"""
    for _ in range(rondes):
        L = vaag(g, schaal * .28); lo = np.minimum.reduce([np.roll(L, s, a) for a in (0, 1) for s in (-2, 0, 2)]); hi = np.maximum.reduce([np.roll(L, s, a) for a in (0, 1) for s in (-2, 0, 2)])
        g = np.clip(g + kracht * (g - vaag(g, schaal * .5)), lo, hi)
    return g

def lijnglad(g, schaal, tijd=5., zwak=.25, hoekschaal=.9):
    """strijkt pixeltrapjes glad: diffusie uitsluitend LANGS de plaatselijke lijnrichting (niet eroverheen, dus randen blijven scherp).
    tijd in (uitvoerpixels)^2; zwak = aandeel waar geen duidelijke richting is"""
    hoek, coh, _ = structuur(g, schaal * .35, schaal * hoekschaal); ct, st = np.cos(hoek), np.sin(hoek); lx, ly = -st, ct; f = (zwak + (1 - zwak) * np.clip(coh * 1.4 - .2, 0, 1))[..., None]
    a, b, c = (lx * lx)[..., None], (lx * ly)[..., None], (ly * ly)[..., None]
    for _ in range(int(tijd / .2)):
        p = np.pad(g, ((1, 1), (1, 1), (0, 0)), "edge"); m = p[1:-1, 1:-1]
        xx = p[1:-1, 2:] + p[1:-1, :-2] - 2 * m; yy = p[2:, 1:-1] + p[:-2, 1:-1] - 2 * m; xy = (p[2:, 2:] + p[:-2, :-2] - p[2:, :-2] - p[:-2, 2:]) / 4
        g = g + .2 * f * (a * xx + 2 * b * xy + c * yy)
    return g

def zachtkoppel(g, bron, rondes=3, vrij=10.):
    """als terugkoppel, maar een afwijking tot 'vrij' niveaus (kleiner dan een paletstap van 17) blijft toegestaan"""
    H, W = g.shape[:2]; h, w = bron.shape[:2]; Y, X = np.mgrid[0:H, 0:W]; Y = (Y + .5) * h / H - .5; X = (X + .5) * w / W - .5
    for _ in range(rondes):
        d = bron - verklein(g, h, w); d = np.sign(d) * np.clip(np.abs(d) - vrij, 0, None); g = g + .7 * vaag(monster(d, Y, X), H / h * .3)
    return g

def _gang(b, H, W, sr, echt, behoud, tijden, slot):
    a = ontdither(b, sr, 2, 1, echt); _, coh, kracht = structuur(b, .5, 1.); k = np.clip(coh * 1.3 - .3, 0, 1) * np.clip(kracht / 20, 0, 1); k = k[..., None] * .6; k = np.maximum(k, behoud); a = a * (1 - k) + b * k
    s = H / b.shape[0]; g = stuurschaal(a, H, W, 1.3, .40, .52)
    for tijd in tijden: g = lijnglad(g, s, tijd); g = zachtkoppel(g, a, 2); g = scherp(g, s, .7, 2)
    return lijnglad(g, s, slot), a

def remaster(rgb, H, W, fijn=(), teken=()):
    """fijn  = vakken (y0,y1,x0,x1) in bronpixels met kleine details: minder gladmaken
    teken = vakken die ongewijzigd blijven (signatuur): alleen vergroot. Geeft beeld en kaart (0 glad, 1 fijn, 2 teken)."""
    b = rgb.astype(float); h, w = b.shape[:2]; g, _ = _gang(b, H, W, 24., 44., 0., (7., 4.), 2.5); kaart = np.zeros((H, W), np.uint8); lo, hi = b.min((0, 1)), b.max((0, 1))
    def vak(L, n, q, zacht):
        nonlocal g; z = np.zeros((H, W, 1))
        for y0, y1, x0, x1 in L: u = (slice(round(y0 * H / h), round(y1 * H / h)), slice(round(x0 * W / w), round(x1 * W / w))); z[u] = 1; kaart[u] = n
        z = vaag(z, zacht); g = g * (1 - z) + q * z
    if fijn: vak(fijn, 1, _gang(b, H, W, 15., 30., .8, (2.2,), 1.2)[0], H / h * 1.6)
    if teken: vak(teken, 2, np.clip(monster(np.repeat(np.repeat(b, 4, 0), 4, 1), *[(v + .5) * n - .5 for v, n in zip(np.mgrid[0:H, 0:W], (4 * h / H, 4 * w / W))]), lo, hi), .6)
    return np.clip(g, 0, 255), kaart
