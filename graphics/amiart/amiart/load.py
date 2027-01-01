"""Recognise and load images by content, never by file name."""
import io
import numpy as np
from PIL import Image
from . import ilbm
Image.MAX_IMAGE_PIXELS = 120_000_000
SIG = ((b"\x89PNG", "PNG"), (b"\xff\xd8\xff", "JPEG"), (b"GIF8", "GIF"), (b"BM", "BMP"), (b"II*\0", "TIFF"), (b"MM\0*", "TIFF"))
LATER = {b"ANIM": "IFF ANIM (animation)", b"DEEP": "IFF DEEP", b"RGB8": "IFF RGB8", b"RGBN": "IFF RGBN", b"ACBM": "IFF ACBM", b"8SVX": "IFF sound", b"ANBM": "IFF ANBM"}

def detect(b):
    """(kind, supported); kind is None for anything that is not an image"""
    if b[:4] == b"FORM" and b[8:12] in (b"ILBM", b"PBM "): return "IFF " + b[8:12].decode().strip(), True
    if b[:4] == b"FORM" and b[8:12] in LATER: return LATER[b[8:12]], False
    for s, n in SIG:
        if b[:len(s)] == s: return n, True
    if b[:4] == b"PP20": return "PowerPacker data", False
    return None, False

def aspect(r):
    """pixel width:height. BMHD wins; without a usable value it follows from the screen mode"""
    x, y = r["aspect"]
    if x and y and .3 < x / y < 3: return x / y, "BMHD"
    return (.5 if r["camg"] & ilbm.HIRES else 1.) * (2. if r["camg"] & ilbm.LACE else 1.), "screen mode"

def load(b):
    """dict: rgb (H,W,3 uint8), kind, mode, pixel_aspect, info. The source bytes are never changed."""
    kind, ok = detect(b)
    if not kind: raise ValueError("not a recognised image")
    if not ok: raise ValueError("recognised but not supported: " + kind)
    if kind.startswith("IFF"):
        r = ilbm.read(b); pa, how = aspect(r)
        if not r["body_volledig"]: raise ValueError("damaged file: picture data is incomplete")
        return dict(rgb=r["rgb"], kind=kind, mode=r["modus"], pixel_aspect=pa, info=dict(width=r["w"], height=r["h"], bitplanes=r["planes"], palette=len(r["pal_bestand"]), palette_12bit=r["pal4bit"], colours_used=len(np.unique(r["rgb"].reshape(-1, 3), axis=0)),
                    camg="%08x" % r["camg"], pixel_aspect=round(pa, 4), pixel_aspect_from=how, masking=r["masker"], compression=r["comp"], chunks=[c for c, _ in r["chunks"]]))
    im = Image.open(io.BytesIO(b)); im.load(); mode = im.mode; note = None
    if mode in ("RGBA", "LA", "PA") or "transparency" in im.info: im = Image.alpha_composite(Image.new("RGBA", im.size, (0, 0, 0, 255)), im.convert("RGBA")); note = "transparency placed on black"
    if mode.startswith("I;16") or mode in ("I", "F"): raise ValueError("more than 8 bits per channel is not supported")
    a = np.asarray(im.convert("RGB")).copy()
    return dict(rgb=a, kind=kind, mode=mode, pixel_aspect=1., info=dict(width=a.shape[1], height=a.shape[0], colours_used=len(np.unique(a.reshape(-1, 3), axis=0)), pixel_aspect=1., pixel_aspect_from="assumed square", note=note))
