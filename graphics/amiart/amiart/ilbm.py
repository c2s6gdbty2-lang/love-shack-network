"""Read and write IFF ILBM (indexed, EHB, HAM6, HAM8, 24-bit) and read IFF PBM. Needs numpy only. MIT licence."""
import struct
import numpy as np
HAM, EHB, HIRES, LACE = 0x800, 0x80, 0x8000, 0x4

def chunks(b):
    if b[:4] != b"FORM" or b[8:12] not in (b"ILBM", b"PBM "): raise ValueError("not an IFF ILBM or PBM file")
    eind = min(len(b), 8 + struct.unpack(">I", b[4:8])[0]); p = 12
    while p + 8 <= eind:
        n = struct.unpack(">I", b[p+4:p+8])[0]
        if p + 8 + n > eind: raise ValueError("damaged file: chunk %r runs past the end" % b[p:p+4])
        yield b[p:p+4], b[p+8:p+8+n]; p += 8 + n + (n & 1)

def unpack_rle(b, nodig):
    o = bytearray(); i = 0
    while len(o) < nodig and i < len(b):
        c = b[i]; i += 1
        if c < 128: o += b[i:i+c+1]; i += c + 1
        elif c > 128: o += b[i:i+1] * (257 - c); i += 1
    return bytes(o), i

def read(b):
    """dict: w h planes modus camg aspect idx (H,W) pal (N,3) pal_bestand rgb (H,W,3) chunks controles"""
    L = list(chunks(b)); d = {}
    for k, v in L: d.setdefault(k, v)
    if b"BMHD" not in d or b"BODY" not in d: raise ValueError("damaged file: BMHD or BODY is missing")
    w, h, x, y, n, mask, comp, _, trans, xa, ya, pw, ph = struct.unpack(">HHhhBBBBHBBhh", d[b"BMHD"][:20])
    if not (0 < w <= 16384 and 0 < h <= 16384 and 0 < n <= 32): raise ValueError("impossible size %dx%dx%d" % (w, h, n))
    camg = struct.unpack(">I", d[b"CAMG"][:4])[0] if b"CAMG" in d else 0
    cm = np.frombuffer(d.get(b"CMAP", b"")[:len(d.get(b"CMAP", b"")) // 3 * 3], np.uint8).reshape(-1, 3)
    pbm = b[8:12] == b"PBM "; rb = (w + 1) // 2 * 2 if pbm else (w + 15) // 16 * 2; lagen = 1 if pbm else n + (mask == 1); nodig = rb * lagen * h
    if comp == 1: body, verbruikt = unpack_rle(d[b"BODY"], nodig)
    elif comp == 0: body, verbruikt = d[b"BODY"][:nodig], min(nodig, len(d[b"BODY"]))
    else: raise ValueError("unknown compression %d" % comp)
    vol = len(body) == nodig; body = body.ljust(nodig, b"\0")
    if pbm: bits = np.zeros((h, n, w), np.uint8); idxp = np.frombuffer(body[:nodig], np.uint8).reshape(h, rb)[:, :w]
    else: bits = np.unpackbits(np.frombuffer(body[:nodig], np.uint8).reshape(h, lagen, rb), axis=2)[:, :n, :w]
    # OCS-paletten: 4 bits per kleur, als n0 of nn opgeslagen. De chip toont n*17.
    vier = len(cm) > 0 and not (cm & 15).any()
    pal = (cm >> 4) * 17 if vier else cm.copy()
    r = dict(w=w, h=h, planes=n, masker=mask, trans=trans, comp=comp, camg=camg, aspect=(xa, ya), pal_bestand=cm, pal=pal, pal4bit=bool(vier),
             chunks=[(k.decode("latin1"), len(v)) for k, v in L], body_volledig=vol, body_rest=len(d[b"BODY"]) - verbruikt)
    if n in (24, 32):
        g = (bits[:, :24].reshape(h, 3, 8, w) * (1 << np.arange(8))[None, None, :, None]).sum(2)
        r.update(modus="RGB24", idx=None, rgb=g.transpose(0, 2, 1).astype(np.uint8)); return r
    idx = idxp.copy() if pbm else (bits.astype(np.uint16) * (1 << np.arange(n))[None, :, None]).sum(1).astype(np.uint8); r["idx"] = idx
    if camg & HAM and n in (5, 6, 7, 8):
        k = 6 if n > 6 else 4; c, v = idx >> k, (idx & ((1 << k) - 1)).astype(int)
        vv = (v << 2 | v >> 4) if k == 6 else v * 17
        rgb = np.zeros((h, w, 3), np.uint8); nu = np.repeat(pal[:1].astype(int), h, 0); P = pal.astype(int)
        for q in range(w):
            m = c[:, q]; a = m == 0; nu[a] = P[v[a, q]]
            for code, ch in ((1, 2), (2, 0), (3, 1)): a = m == code; nu[a, ch] = vv[a, q]
            rgb[:, q] = nu
        r.update(modus="HAM8" if n > 6 else "HAM6", rgb=rgb); return r
    if camg & EHB and n == 6: pal = np.vstack([pal[:32], pal[:32] >> 1]); r["modus"] = "EHB"
    else: r["modus"] = "INDEX"
    if not len(pal): pal = np.repeat((np.arange(1 << min(n, 8)) * 255 // max(1, (1 << min(n, 8)) - 1))[:, None], 3, 1).astype(np.uint8); r["modus"] = "GREY"
    if idx.max() >= len(pal): raise ValueError("damaged file: colour number outside the palette")
    r["pal"] = pal; r["rgb"] = pal[idx].astype(np.uint8); return r

def pack_rle(r):
    o = bytearray(); i = 0; n = len(r)
    while i < n:
        j = i + 1
        while j < n and r[j] == r[i] and j - i < 128: j += 1
        if j - i >= 3: o += bytes([257 - (j - i), r[i]]); i = j; continue
        s = i
        while i < n and i - s < 128 and not (i + 2 < n and r[i] == r[i+1] == r[i+2]): i += 1
        o += bytes([i - s - 1]) + r[s:i]
    return bytes(o)

def write(a, pal=None, planes=None, camg=0, aspect=(1, 1), tekst=None, comp=1):
    """a = (H,W) kleurnummers of HAM-codes, of (H,W,3) voor 24-bit. Geeft de bytes van een ILBM."""
    h, w = a.shape[:2]
    if a.ndim == 3: n = 24; bits = np.concatenate([(a[:, :, c, None] >> np.arange(8)) & 1 for c in range(3)], 2)
    else: n = planes or max(1, int(a.max()).bit_length()); bits = (a[:, :, None] >> np.arange(n)) & 1
    vul = (-w) % 16; bits = np.pad(bits.astype(np.uint8), ((0, 0), (0, vul), (0, 0)))
    rij = np.packbits(bits.transpose(0, 2, 1), axis=2)
    body = b"".join(pack_rle(rij[y, p].tobytes()) if comp else rij[y, p].tobytes() for y in range(h) for p in range(n))
    def ch(k, v): return k + struct.pack(">I", len(v)) + v + b"\0" * (len(v) & 1)
    o = ch(b"BMHD", struct.pack(">HHhhBBBBHBBhh", w, h, 0, 0, n, 0, comp, 0, 0, *aspect, w, h))
    if tekst: o += ch(b"ANNO", tekst.encode("latin1"))
    if pal is not None: o += ch(b"CMAP", np.asarray(pal, np.uint8).tobytes())
    o += ch(b"CAMG", struct.pack(">I", camg)) + ch(b"BODY", body)
    return b"FORM" + struct.pack(">I", 4 + len(o)) + b"ILBM" + o
