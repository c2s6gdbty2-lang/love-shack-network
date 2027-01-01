/* AmiArtInfo - part of LSN AmiArt. MIT licence, The Love Shack Network. 68000, AmigaOS 2.04 or newer.
   AmiArtInfo FILE/A : tells what an IFF picture is, which Amiga can show it and how much memory the bitmap takes. Reads only. */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <dos/dos.h>
#include <graphics/gfxbase.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/graphics.h>
const char ver[] __attribute__((used)) = "$VER: AmiArtInfo 1.0 (1.1.2027) LSN AmiArt";
static ULONG l4(const UBYTE *p) { return ((ULONG)p[0] << 24) | ((ULONG)p[1] << 16) | ((ULONG)p[2] << 8) | p[3]; }
int main(void) {
    LONG a[1] = {0}, rc = 10; struct RDArgs *ra = ReadArgs((STRPTR)"FILE/A", a, NULL); static UBYTE b[32]; BPTR f; ULONG kind, size, used = 12, camg = 0, cols = 0, body = 0; UWORD w = 0, h = 0; UBYTE d = 0, comp = 0; LONG v[4]; const char *m;
    if (!ra) { PutStr((STRPTR)"Use: AmiArtInfo FILE\n"); return 20; }
    if (!(f = Open((STRPTR)a[0], MODE_OLDFILE))) { PrintFault(IoErr(), (STRPTR)a[0]); FreeArgs(ra); return 10; }
    if (Read(f, b, 12) != 12 || l4(b) != 0x464F524DUL || ((kind = l4(b + 8)) != 0x494C424DUL && kind != 0x50424D20UL)) { PutStr((STRPTR)"Not an IFF ILBM or PBM picture\n"); goto end; }
    size = l4(b + 4) + 8;
    while (used + 8 <= size && Read(f, b, 8) == 8) {
        ULONG id = l4(b), n = l4(b + 4), got = 0; used += 8; if (n > size - used) { PutStr((STRPTR)"Damaged: a chunk runs past the end of the file\n"); goto end; }
        if (id == 0x424D4844UL && n >= 20) { got = Read(f, b, 20); w = (b[0] << 8) | b[1]; h = (b[2] << 8) | b[3]; d = b[8]; comp = b[10]; }
        else if (id == 0x43414D47UL && n >= 4) { got = Read(f, b, 4); camg = l4(b); }
        else if (id == 0x434D4150UL) cols = n / 3; else if (id == 0x424F4459UL) { body = n; break; }
        n += n & 1; Seek(f, (LONG)(n - got), OFFSET_CURRENT); used += n;
    }
    if (!w || !h || !d || !body) { PutStr((STRPTR)"Damaged: BMHD or BODY is missing\n"); goto end; }
    m = d >= 24 ? "24-bit true colour" : camg & 0x800 ? (d > 6 ? "HAM8" : "HAM6") : (camg & 0x80) && d == 6 ? "Extra-Halfbrite" : "indexed colours";
    v[0] = w; v[1] = h; v[2] = d; v[3] = (LONG)m; VPrintf((STRPTR)"Picture    : %ld x %ld, %ld bitplanes, %s\n", v); v[0] = cols; v[1] = (LONG)(comp ? "packed" : "not packed"); VPrintf((STRPTR)"Palette    : %ld colours, %s\n", v);
    { ULONG mem = d >= 24 ? (ULONG)w * h * 3 : (ULONG)((w + 15) / 16 * 2) * h * d, chip = AvailMem(MEMF_CHIP | MEMF_LARGEST), fast = AvailMem(MEMF_FAST | MEMF_LARGEST); int aga = GfxBase->LibNode.lib_Version >= 39 && (GfxBase->ChipRevBits0 & 4), fit = d >= 24 ? 0 : aga ? d <= 8 : d <= 6 && !(d > 5 && !(camg & 0x880)) && !(w > 400 && d > 4);
      v[0] = mem / 1024; VPrintf((STRPTR)"Bitmap     : %ld KB\n", v); v[0] = chip / 1024; v[1] = fast / 1024; VPrintf((STRPTR)"Free       : largest Chip %ld KB, largest Fast %ld KB\n", v);
      v[0] = (LONG)(aga ? "AGA" : "OCS/ECS"); v[1] = (LONG)(d >= 24 ? "only on a graphics card, or with fewer colours through datatypes" : !fit ? "not directly; use fewer colours" : mem > chip ? "yes, but there is not enough Chip RAM free now" : "yes"); VPrintf((STRPTR)"This Amiga : %s, can show it: %s\n", v); rc = fit ? 0 : 5; }
end: Close(f); FreeArgs(ra); return rc; }
