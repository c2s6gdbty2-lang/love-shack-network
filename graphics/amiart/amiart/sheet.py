"""Comparison sheets and provenance maps."""
import numpy as np
from PIL import Image, ImageDraw, ImageFont
COL = {0: (196, 70, 60), 1: (70, 150, 84), 2: (80, 140, 230)}; LAB = {0: "reconstructed or added", 1: "interpolated from the original", 2: "original pixels"}

def provenance(pic, prov):
    c = np.array([COL[i] for i in (0, 1, 2)], float); return Image.fromarray((pic * .45 + c[prov] * .55).astype(np.uint8))

def _thumb(im, w, h, near=False):
    f = min(w / im.width, h / im.height); return im.resize((max(1, round(im.width * f)), max(1, round(im.height * f))), Image.NEAREST if near and f > 1 else Image.LANCZOS)

def make(title, src, src_aspect, items):
    """items: [(name, picture, provenance, out_aspect, note)]"""
    font = lambda s: ImageFont.load_default(s); cw, ch, pad = 560, 330, 18; n = len(items); S = Image.fromarray(src); S = S.resize((max(1, round(S.width * src_aspect * 8)), S.height * 8) if S.width < 400 else (max(1, round(S.width * src_aspect)), S.height), Image.NEAREST)
    im = Image.new("RGB", (3 * cw + 4 * pad, 60 + (n + 1) * (ch + 62)), (24, 24, 28)); d = ImageDraw.Draw(im); d.text((pad, 16), title, font=font(24), fill=(238, 224, 186)); y = 60
    im.paste(_thumb(S, cw, ch), (pad, y + 28)); d.text((pad, y), "original", font=font(17), fill=(220, 220, 220)); [(d.rectangle((2 * pad + cw, y + 34 + 30 * i, 2 * pad + cw + 18, y + 52 + 30 * i), fill=COL[k]), d.text((2 * pad + cw + 28, y + 32 + 30 * i), LAB[k], font=font(17), fill=(220, 220, 220))) for i, k in enumerate((2, 1, 0))]
    for name, pic, prov, oa, note in items:
        y += ch + 62; h, w = pic.shape[:2]; A = Image.fromarray(pic).resize((max(1, round(w * oa)), h), Image.LANCZOS) if abs(oa - 1) > .01 else Image.fromarray(pic); share = [(prov == k).mean() * 100 for k in (2, 1, 0)]
        im.paste(_thumb(A, cw, ch), (pad, y + 28)); im.paste(_thumb(provenance(pic, prov).resize(A.size), cw, ch), (2 * pad + cw, y + 28)); d.text((pad, y), f"{name}  {w}x{h}  {note}", font=font(17), fill=(220, 220, 220)); d.text((2 * pad + cw, y), "original %.0f%%  interpolated %.0f%%  reconstructed %.0f%%" % tuple(share), font=font(17), fill=(220, 220, 220))
        ys, xs = np.nonzero(prov); cy, cx = (int(ys.mean()), int(xs.mean())) if len(ys) else (h // 2, w // 2); cwz, chz = max(16, w // 5), max(12, int(w / 5 * oa * ch / cw)); x0, y0 = int(np.clip(cx - cwz // 2, 0, max(0, w - cwz))), int(np.clip(cy - chz // 2, 0, max(0, h - chz))); c = Image.fromarray(pic[y0:y0 + chz, x0:x0 + cwz]); im.paste(c.resize((cw, min(ch, round(cw * c.height / (c.width * oa)))), Image.NEAREST), (3 * pad + 2 * cw, y + 28)); d.text((3 * pad + 2 * cw, y), "detail", font=font(17), fill=(220, 220, 220))
    return im
