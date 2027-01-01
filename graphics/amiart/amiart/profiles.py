"""Output profiles. Add your own in a JSON file with the same keys (--profiles FILE)."""
import json
P43 = 16 / 15          # PAL 4:3: a 320x256 or 640x512 pixel is slightly wider than high
H, L = 0x8000, 0x4
def _p(chip, w, h, mode, planes, aspect=1., camg=0, visible=None, method="restore", note="", use=""):
    return dict(chipset=chip, width=w, height=h, mode=mode, planes=planes, out_aspect=aspect, camg=camg, visible=visible, method=method, note=note, use=use)
PROFILES = {
    "ocs-lowres": _p("OCS", 320, 256, "indexed12", 5, P43, note="32 of 4096 colours", use="Amiga 500, 500+, 600, 1000, 2000"),
    "ocs-ehb": _p("OCS", 320, 256, "ehb", 6, P43, 0x80, note="64 colours, 32 at half brightness; not on the very first Amiga 1000", use="as ocs-lowres"),
    "ocs-ham6": _p("OCS", 320, 256, "ham6", 6, P43, 0x800, note="4096 colours; pictures only, not for Workbench", use="as ocs-lowres"),
    "ecs-hires": _p("OCS/ECS", 640, 256, "indexed12", 4, P43 / 2, H, (616, 232), note="16 colours; Workbench backdrop", use="Amiga 600, 500+; OCS too"),
    "ecs-laced": _p("OCS/ECS", 640, 512, "indexed12", 4, P43, H | L, (616, 478), note="16 colours; flickers on a normal monitor", use="Amiga 600, 500+; OCS too"),
    "ecs-mini": _p("OCS/ECS", 320, 200, "indexed12", 3, P43 / 2, H, note="8 colours, centred panel for a hires Workbench with little Chip RAM", use="Amiga 600 with 1-2 MB Chip RAM"),
    "aga-laced": _p("AGA", 640, 512, "indexed", 8, P43, H | L, (616, 478), note="224 colours, leaves pens free for icons", use="Amiga 1200, THEA1200, Workbench 3.1 and 3.2"),
    "aga-panel": _p("AGA", 300, 320, "indexed", 6, P43, H | L, note="64 colours, centred panel; saves Chip RAM", use="as aga-laced"),
    "aga-ham8": _p("AGA", 640, 512, "ham8", 8, P43, H | L | 0x800, note="262144 colours; pictures only, not for Workbench", use="as aga-laced"),
    "rtg-640x480": _p("RTG", 640, 480, "rgb24", 24), "rtg-800x600": _p("RTG", 800, 600, "rgb24", 24), "rtg-1024x768": _p("RTG", 1024, 768, "rgb24", 24),
    "rtg-1280x720": _p("RTG", 1280, 720, "rgb24", 24, visible=(1258, 688), note="Workbench backdrop: fits inside the window border", use="THEA1200 RTG, PiStorm, graphics cards"),
    "rtg-1280x720-8": _p("RTG", 1280, 720, "indexed", 8, visible=(1258, 688), note="256 colours", use="as rtg-1280x720, less memory"),
    "rtg-1920x1080": _p("RTG", 1920, 1080, "rgb24", 24), "photo-1280x720": _p("RTG", 1280, 720, "rgb24", 24, note="full picture, no window border")}
MACHINES = {"a500": ["ocs-lowres", "ocs-ehb", "ocs-ham6"], "a600": ["ecs-hires", "ecs-mini", "ocs-ham6"], "a1200": ["aga-laced", "aga-panel", "aga-ham8"], "thea1200-aga": ["aga-laced", "aga-panel"],
            "thea1200-rtg": ["rtg-1280x720", "rtg-1280x720-8"], "pistorm-rtg": ["rtg-1280x720", "rtg-1920x1080"]}

def load(extra=None):
    p = dict(PROFILES)
    if extra:
        for k, v in json.load(open(extra)).items(): p[k] = {**_p("?", 320, 256, "indexed", 5), **v}; assert p[k]["mode"] in ("indexed", "indexed12", "ehb", "ham6", "ham8", "rgb24"), k
    return p

def bitmap(w, h, planes): return ((w + 15) // 16 * 2) * h * planes if planes <= 8 else w * h * 3

def memory(p):
    """honest estimate in bytes. A native Workbench remaps every backdrop to the depth of its screen."""
    b = bitmap(p["width"], p["height"], p["planes"]); out = dict(bitmap=b, kind="Chip RAM" if p["chipset"] != "RTG" else "Fast RAM or graphics memory")
    if p["chipset"] == "AGA" and p["mode"] == "indexed": out["on_256_colour_workbench"] = bitmap(p["width"], p["height"], 8); out["peak_while_loading_estimate"] = 2 * out["on_256_colour_workbench"]
    return out
