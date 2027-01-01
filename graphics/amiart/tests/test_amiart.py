"""Regression tests. Only synthetic pictures: no third-party artwork. Run: python -m unittest -v"""
import io, json, os, shutil, struct, subprocess, sys, tempfile, unittest, zlib
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from amiart import ilbm, load, palette as P, layout, profiles, engine, cli, theme, restore
RNG = np.random.default_rng(7)

def scene(w=96, h=64):
    y, x = np.mgrid[0:h, 0:w]; a = np.stack([x * 255 / (w - 1), y * 255 / (h - 1), 128 + 90 * np.sin(x / 7.)], 2); a[(x - w * .6) ** 2 + (y - h * .5) ** 2 < (h * .25) ** 2] = (238, 187, 85); a[np.abs(x - y * 1.3 - 9) < 2] = (17, 17, 51); return a.round().astype(np.uint8)
def pbm(i, pal):
    c = lambda k, v: k + struct.pack(">I", len(v)) + v + b"\0" * (len(v) & 1); h, w = i.shape; row = np.pad(i, ((0, 0), (0, w & 1))).tobytes(); b = c(b"BMHD", struct.pack(">HHhhBBBBHBBhh", w, h, 0, 0, 8, 0, 0, 0, 0, 1, 1, w, h)) + c(b"CMAP", pal.tobytes()) + c(b"BODY", row); return b"FORM" + struct.pack(">I", 4 + len(b)) + b"PBM " + b

class Codec(unittest.TestCase):
    def test_indexed_all_depths_and_widths(self):
        for n in range(1, 9):
            for w in (1, 15, 16, 17, 33):
                for comp in (0, 1): i = RNG.integers(0, 1 << n, (5, w)).astype(np.uint8); i[0, 0] = (1 << n) - 1; p = RNG.integers(0, 256, (1 << n, 3)).astype(np.uint8); p[0, 0] |= 1; r = ilbm.read(ilbm.write(i, p, n, comp=comp)); self.assertTrue((r["idx"] == i).all() and (r["rgb"] == p[i]).all(), (n, w, comp))
    def test_24bit(self):
        for w in (1, 31, 96): a = RNG.integers(0, 256, (7, w, 3)).astype(np.uint8); self.assertTrue((ilbm.read(ilbm.write(a))["rgb"] == a).all())
    def test_pbm(self): i = RNG.integers(0, 256, (6, 21)).astype(np.uint8); p = RNG.integers(0, 256, (256, 3)).astype(np.uint8); p[0] = 1; r = ilbm.read(pbm(i, p)); self.assertTrue((r["rgb"] == p[i]).all())
    def test_ehb(self): p = P.to12(RNG.integers(0, 256, (32, 3))); i = RNG.integers(0, 64, (8, 40)).astype(np.uint8); r = ilbm.read(ilbm.write(i, p, 6, 0x80)); self.assertEqual(r["modus"], "EHB"); self.assertTrue((r["rgb"] == np.vstack([p, p >> 1])[i]).all())
    def test_ham_known_pixels(self):
        p = np.zeros((16, 3), np.uint8); p[1] = (17, 34, 51); r = ilbm.read(ilbm.write(np.array([[1, 0x1f, 0x2f, 0x3f, 0x10]], np.uint8), p, 6, 0x800)); self.assertEqual(r["rgb"][0].tolist(), [[17, 34, 51], [17, 34, 255], [255, 34, 255], [255, 255, 255], [255, 255, 0]])
        p = np.zeros((64, 3), np.uint8); p[2] = (5, 6, 7); r = ilbm.read(ilbm.write(np.array([[2, 0x7f, 0xbf, 0xc0]], np.uint8), p, 8, 0x800)); self.assertEqual(r["rgb"][0].tolist(), [[5, 6, 7], [5, 6, 255], [255, 6, 255], [255, 0, 255]])
    def test_12bit_palette_expands(self): i = np.array([[0, 1]], np.uint8); r = ilbm.read(ilbm.write(i, np.array([[0, 0, 0], [0xf0, 0x80, 0x10]], np.uint8), 1)); self.assertEqual(r["rgb"][0, 1].tolist(), [255, 136, 17])
    def test_damaged_files_never_crash(self):
        good = ilbm.write(P.dither(scene(), P.optimise(scene(), 32)), P.optimise(scene(), 32), 5); seen = 0
        for k in range(1500):
            b = bytearray(good); m = k % 3
            if m == 0: b = b[:int(RNG.integers(0, len(b)))]
            elif m == 1: b[int(RNG.integers(0, 120))] = int(RNG.integers(0, 256))
            else: [b.__setitem__(int(RNG.integers(0, len(b))), int(RNG.integers(0, 256))) for _ in range(4)]
            try: load.load(bytes(b))
            except ValueError: seen += 1
        self.assertGreater(seen, 400)

class Detect(unittest.TestCase):
    def test_by_content(self):
        im = Image.fromarray(scene())
        for f in ("PNG", "JPEG", "GIF", "BMP", "TIFF"): b = io.BytesIO(); im.save(b, f); self.assertEqual(load.detect(b.getvalue()), (f, True)); load.load(b.getvalue())
        self.assertEqual(load.detect(ilbm.write(scene())), ("IFF ILBM", True)); self.assertEqual(load.detect(b"FORM\0\0\0\0ANIM"), ("IFF ANIM (animation)", False)); self.assertEqual(load.detect(b"#!/bin/sh"), (None, False))
    def test_png_lossless(self): b = io.BytesIO(); Image.fromarray(scene()).save(b, "PNG"); self.assertTrue((load.load(b.getvalue())["rgb"] == scene()).all())
    def test_aspect(self):
        for asp, camg, want in (((10, 11), 0, 10 / 11), ((0, 0), 0x8000, .5), ((0, 0), 0x8004, 1.), ((0, 0), 4, 2.)): self.assertAlmostEqual(load.load(ilbm.write(scene(), camg=camg, aspect=asp))["pixel_aspect"], want)

class Palette(unittest.TestCase):
    def test_12bit(self):
        for n in (8, 16, 32): p = P.optimise(scene(), n, True); self.assertTrue(len(p) <= n and (p % 17 == 0).all())
    def test_exact_when_few_colours(self): a = P.to12(RNG.integers(0, 256, (20, 3)))[RNG.integers(0, 20, (30, 40))]; p = P.optimise(a, 32, True); self.assertTrue((p[P.dither(a, p, 0)] == a).all())
    def test_at_least_as_good_as_pillow(self):
        for n in (16, 32, 64, 200): a = scene(); p = P.best(a, n); q = np.array(Image.fromarray(a).quantize(n, Image.MEDIANCUT, kmeans=3, dither=0).getpalette()[:3 * n], np.uint8).reshape(-1, 3); self.assertGreaterEqual(engine.psnr(a, p[P.dither(a, p)]) + .2, engine.psnr(a, q[P.dither(a, q)]), n)
    def test_ham_quality(self): a = scene(160, 100); c, p = P.ham(a, 4); self.assertGreater(engine.psnr(a, ilbm.read(ilbm.write(c, p, 6, 0x800))["rgb"]), 30); c, p = P.ham(a, 6); self.assertGreater(engine.psnr(a, ilbm.read(ilbm.write(c, p, 8, 0x800))["rgb"]), 38)

class Layout(unittest.TestCase):
    def test_never_distorts(self):
        for w, h in ((96, 64), (64, 96), (320, 100), (50, 200)):
            for pa in (10 / 11, .5, 1.):
                for fill in layout.FILLS:
                    for W, H, oa in ((320, 180, 1.), (160, 128, 16 / 15)): pic, pr, g = layout.fit(scene(w, h), pa, W, H, oa, "smooth", fill); self.assertEqual(pic.shape, (H, W, 3)); self.assertEqual(pr.shape, (H, W)); self.assertLess(g["distortion_percent"], 100 / min(g["picture"][2:]) + .5, (w, h, pa, fill, W))   # at most one pixel of rounding
    def test_provenance(self):
        a = scene(); pic, pr, g = layout.fit(a, 1., 200, 100, 1., "pixel", "black"); x, y, w, h = g["picture"]; self.assertTrue((pr[y:y+h, x:x+w] == 2).all() and (pr == 0).sum() == 200 * 100 - w * h); self.assertTrue({tuple(c) for c in pic[pr == 2]} <= {tuple(c) for c in a.reshape(-1, 3)})
        pic, pr, g = layout.fit(a, 1., 320, 180, 1., "restore", "extend", keep=[(5, 15, 5, 30)]); self.assertEqual(sorted(np.unique(pr)), [0, 1, 2])
    def test_extension_leaves_picture_alone(self):
        a = scene(); q = [layout.fit(a, 1., 320, 180, 1., "restore", f) for f in ("black", "extend")]; x, y, w, h = q[0][2]["picture"]; d = np.abs(q[0][0][y:y+h, x:x+w].astype(int) - q[1][0][y:y+h, x:x+w]); self.assertLessEqual(d.max(), 1)
    def test_restore_returns_to_source(self): a = scene(); g, _ = layout.enlarge(a, 64 * 4, 96 * 4, "restore"); b = restore.verklein(g, 64, 96); self.assertLess(np.abs(restore.vaag(b, 1.2) - restore.vaag(a.astype(float), 1.2)).mean(), 4)

class Whole(unittest.TestCase):
    def setUp(self): self.d = tempfile.mkdtemp(); self.s = self.d + "/src"; os.makedirs(self.s + "/sub"); i, p = P.by_use(P.dither(scene(), P.optimise(scene(), 32, True)), P.optimise(scene(), 32, True)); open(self.s + "/picture", "wb").write(ilbm.write(i, p, 5, aspect=(10, 11))); Image.fromarray(scene()).save(self.s + "/sub/photo.dat", "PNG"); open(self.s + "/readme", "w").write("text"); open(self.s + "/broken.iff", "wb").write(ilbm.write(i, p, 5)[:400])
    def tearDown(self): shutil.rmtree(self.d)
    def run_cli(self, *a):
        o = io.StringIO(); so, se = sys.stdout, sys.stderr; sys.stdout = sys.stderr = o
        try: return cli.main(list(a)), o.getvalue()
        except SystemExit as e: return e.code, o.getvalue()
        finally: sys.stdout, sys.stderr = so, se
    def test_every_profile(self):
        prof = profiles.load(); m = engine.convert(self.s + "/picture", self.d + "/o", list(prof), prof, fill="extend"); got = {o["profile"]: o for o in m["outputs"] if "profile" in o}; self.assertEqual(set(got), set(prof))
        for n, p in prof.items():
            r = ilbm.read(open(f"{self.d}/o/{got[n]['file']}", "rb").read()); self.assertEqual((r["w"], r["h"], r["planes"]), (p["width"], p["height"], p["planes"])); self.assertLess(got[n]["geometry"]["distortion_percent"], 1.5)
            if p["mode"] in ("indexed12", "ehb"): self.assertTrue((r["pal_bestand"] % 17 == 0).all(), n)
        self.assertEqual(cli.main(["verify", self.d + "/o"]), 0)
    def test_batch(self):
        before = {f: open(os.path.join(d, f), "rb").read() for d, _, fs in os.walk(self.s) for f in fs}; rc, t = self.run_cli("batch", self.s, self.d + "/o", "-m", "a600", "--method", "smooth"); self.assertEqual(rc, 1); j = json.load(open(self.d + "/o/batch.json")); self.assertEqual((j["pictures"], j["refused"], j["other_files"]), (2, 1, 1)); self.assertEqual(before, {f: open(os.path.join(d, f), "rb").read() for d, _, fs in os.walk(self.s) for f in fs})
    def test_refuses_to_overwrite(self): self.assertEqual(self.run_cli("convert", self.s + "/picture", self.d + "/o")[0], 0); self.assertEqual(self.run_cli("convert", self.s + "/picture", self.d + "/o")[0], 1); self.assertEqual(self.run_cli("batch", self.s, self.s + "/out")[0], 2)
    def test_same_result_twice(self): [self.run_cli("convert", self.s + "/picture", self.d + "/" + k, "-p", "aga-panel", "-p", "ocs-ham6", "--fill", "extend") for k in "ab"]; self.assertEqual(open(self.d + "/a/SHA256SUMS").read(), open(self.d + "/b/SHA256SUMS").read())
    def test_verify_finds_damage(self): self.run_cli("convert", self.s + "/picture", self.d + "/o"); open(self.d + "/o/picture-truecolour.png", "ab").write(b"x"); self.assertEqual(self.run_cli("verify", self.d + "/o")[0], 1)
    def test_crop_keeps_full_truecolour(self): self.run_cli("convert", self.s + "/picture", self.d + "/o", "--crop", "0,32,0,48"); self.assertEqual(Image.open(self.d + "/o/picture-truecolour.png").size, (96, 64)); self.assertEqual(self.run_cli("convert", self.s + "/picture", self.d + "/q", "--crop", "0,99,0,48")[0], 1); self.assertFalse(os.path.exists(self.d + "/q"))
    def test_theme(self):
        k = self.d + "/V0001"; os.makedirs(k); m = b"LSNTHEME 1\nKICK 47\nMODE 00029004\nITEM Classic Classic.iff tile chip 0 3 352441c2\nEND\n"; open(k + "/Manifest", "wb").write(m); open(k + "/Complete", "w").write("%08x\n" % zlib.crc32(m)); open(k + "/Classic.iff", "wb").write(b"abc"); open(k + "/Calendar", "w").write("* Classic\n"); open(self.d + "/H.iff", "wb").write(b"pic")
        theme.add(k, self.d + "/V0002", "Extra", [self.d + "/H.iff:tile:chip:1000"]); t = open(self.d + "/V0002/Manifest", "rb").read(); self.assertTrue(t.startswith(m[:-4]) and t.endswith(b"END\n") and b"ITEM Extra H.iff tile chip 1000 3 " in t); self.assertEqual(open(self.d + "/V0002/Complete").read().strip(), "%08x" % zlib.crc32(t)); self.assertEqual(open(k + "/Manifest", "rb").read(), m)
        with self.assertRaises(SystemExit): theme.add(k, self.d + "/V0003", "Classic", [self.d + "/H.iff:tile:chip:1"])
if __name__ == "__main__": unittest.main()
