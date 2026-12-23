/* display.c - RTG-weergave: volledig scherm of venster op de Workbench.
 * Pad 1 (standaard): Picasso96API p96WritePixelArray (Emu68-RTG is een P96-kaart).
 * Pad 2 (terugval of CGX/S): cybergraphics.library WritePixelArray. */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/displayinfo.h>
#include <graphics/gfxbase.h>
#include <cybergraphx/cybergraphics.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/cybergraphics.h>
#include <string.h>
#include <stdio.h>
#include "boing.h"
#include "p96.h"

struct Library *P96Base = 0;
struct Library *CyberGfxBase = 0;
extern struct GfxBase *GfxBase;

static UWORD pens[] = { (UWORD)~0 };

static int mode_dims(ULONG id, int *w, int *h, int *depth, char *name, int nlen)
{
    struct DimensionInfo dims;
    struct NameInfo ni;
    DisplayInfoHandle hnd = FindDisplayInfo(id);
    if (!hnd) return 0;
    if (GetDisplayInfoData(hnd, (UBYTE *)&dims, sizeof(dims), DTAG_DIMS, 0) < 66) return 0;
    *w = dims.Nominal.MaxX - dims.Nominal.MinX + 1;
    *h = dims.Nominal.MaxY - dims.Nominal.MinY + 1;
    *depth = dims.MaxDepth;
    if (name) {
        name[0] = 0;
        if (GetDisplayInfoData(hnd, (UBYTE *)&ni, sizeof(ni), DTAG_NAME, 0) > 16) {
            strncpy(name, (char *)ni.Name, nlen - 1); name[nlen - 1] = 0;
        }
    }
    return 1;
}

void disp_list_modes(void)
{
    ULONG id = INVALID_ID;
    char name[40];
    int w, h, d, n = 0;
    printf("Beschikbare schermmodi met >= 15 bit kleurdiepte (RTG):\n");
    while ((id = NextDisplayInfo(id)) != INVALID_ID) {
        if (ModeNotAvailable(id)) continue;
        if (!mode_dims(id, &w, &h, &d, name, sizeof(name))) continue;
        if (d < 15) continue;
        printf("  MODEID=0x%08lx  %4d x %4d  %2d bit  %s\n", (unsigned long)id, w, h, d, name);
        n++;
    }
    if (!n) printf("  (geen - is er een RTG-kaart/Emu68-RTG actief?)\n");
}

/* exacte W x H met de grootste diepte (32/24 boven 16/15) */
static ULONG find_mode(int W, int H, int *depth)
{
    ULONG id = INVALID_ID, best = INVALID_ID;
    int w, h, d, bd = 0;
    while ((id = NextDisplayInfo(id)) != INVALID_ID) {
        if (ModeNotAvailable(id)) continue;
        if (!mode_dims(id, &w, &h, &d, 0, 0)) continue;
        if (w == W && h == H && d >= 15 && d > bd) { bd = d; best = id; }
    }
    *depth = bd;
    return best;
}

int disp_open(Display *d, int W, int H, int window, unsigned long modeid, int force_cgx, char *err, int errlen)
{
    memset(d, 0, sizeof(*d));
    d->window = window;
    if (!force_cgx) P96Base = OpenLibrary((CONST_STRPTR)"Picasso96API.library", 2);
    if (P96Base) d->path = "P96";
    else {
        CyberGfxBase = OpenLibrary((CONST_STRPTR)"cybergraphics.library", 40);
        if (!CyberGfxBase) {
            snprintf(err, errlen, "Picasso96API.library noch cybergraphics.library gevonden: RTG vereist.");
            return 0;
        }
        d->use_cgx = 1; d->path = "CGX";
    }

    if (window) {
        struct Screen *wb = LockPubScreen(0);
        int depth, maxw, maxh;
        if (!wb) { snprintf(err, errlen, "Workbench-scherm niet gevonden."); return 0; }
        depth = GetBitMapAttr(wb->RastPort.BitMap, BMA_DEPTH);
        if (depth < 15) {
            UnlockPubScreen(0, wb);
            snprintf(err, errlen, "Venstermodus vereist een RTG-Workbench met >= 15 bit (nu %d bit).", depth);
            return 0;
        }
        maxw = wb->Width - wb->WBorLeft - wb->WBorRight - 8;
        maxh = wb->Height - wb->BarHeight - wb->WBorBottom - 16;
        if (W > maxw) W = maxw;
        if (H > maxh) H = maxh;
        d->win = OpenWindowTags(0,
            WA_PubScreen, (ULONG)wb,
            WA_InnerWidth, W, WA_InnerHeight, H,
            WA_Left, (wb->Width - W) / 2 > 0 ? (wb->Width - W) / 2 : 0,
            WA_Top, wb->BarHeight + 2,
            WA_Title, (ULONG)"PowerAmiga Boing Ball 2026  -  The Love Shack Network",
            WA_ScreenTitle, (ULONG)"PowerAmiga Boing Ball 2026  -  Esc: stop  S: geluid  F: fps  Spatie: pauze",
            WA_DragBar, TRUE, WA_DepthGadget, TRUE, WA_CloseGadget, TRUE,
            WA_Activate, TRUE, WA_SimpleRefresh, TRUE, WA_RMBTrap, TRUE,
            WA_IDCMP, IDCMP_CLOSEWINDOW | IDCMP_VANILLAKEY | IDCMP_REFRESHWINDOW | IDCMP_RAWKEY,
            TAG_DONE);
        UnlockPubScreen(0, wb);
        if (!d->win) { snprintf(err, errlen, "Venster kon niet geopend worden."); return 0; }
        d->W = d->win->Width - d->win->BorderLeft - d->win->BorderRight;
        d->H = d->win->Height - d->win->BorderTop - d->win->BorderBottom;
        d->ox = d->win->BorderLeft; d->oy = d->win->BorderTop;
        d->depth = depth;
        d->modeid = GetVPModeID(&wb->ViewPort);
        return 1;
    } else {
        int depth = 0, w, h;
        ULONG id;
        if (modeid) {
            id = modeid;
            if (!mode_dims(id, &w, &h, &depth, 0, 0) || depth < 15) {
                snprintf(err, errlen, "MODEID 0x%08lx onbekend of < 15 bit. Gebruik MODES voor een lijst.", modeid);
                return 0;
            }
            W = w; H = h;
        } else {
            id = find_mode(W, H, &depth);
            if (id == INVALID_ID) {
                snprintf(err, errlen, "Geen RTG-schermmodus %dx%d (>=15 bit). Gebruik MODES voor een lijst, of WIDTH/HEIGHT.", W, H);
                return 0;
            }
        }
        if (depth > 24) depth = 24;   /* SA_Depth 24 = truecolor; 32-bit modi melden 32 */
        d->scr = OpenScreenTags(0,
            SA_DisplayID, id, SA_Width, W, SA_Height, H, SA_Depth, depth,
            SA_Quiet, TRUE, SA_ShowTitle, FALSE, SA_Type, CUSTOMSCREEN,
            SA_Title, (ULONG)"PowerAmiga Boing Ball 2026", SA_Pens, (ULONG)pens,
            SA_Draggable, FALSE, SA_Exclusive, TRUE, SA_Interleaved, FALSE,
            TAG_DONE);
        if (!d->scr) { snprintf(err, errlen, "Scherm 0x%08lx %dx%dx%d kon niet geopend worden.", (unsigned long)id, W, H, depth); return 0; }
        SetRGB32(&d->scr->ViewPort, 0, 0, 0, 0);
        SetRGB32(&d->scr->ViewPort, 1, 0xffffffff, 0xffffffff, 0xffffffff);
        SetRGB32(&d->scr->ViewPort, 2, 0x10101010, 0x08080808, 0x30303030);
        d->win = OpenWindowTags(0,
            WA_CustomScreen, (ULONG)d->scr, WA_Left, 0, WA_Top, 0, WA_Width, W, WA_Height, H,
            WA_Borderless, TRUE, WA_Backdrop, TRUE, WA_Activate, TRUE, WA_RMBTrap, TRUE,
            WA_NoCareRefresh, TRUE, WA_SimpleRefresh, TRUE,
            WA_IDCMP, IDCMP_VANILLAKEY | IDCMP_RAWKEY | IDCMP_MOUSEBUTTONS,
            TAG_DONE);
        if (!d->win) { snprintf(err, errlen, "Venster op het scherm kon niet geopend worden."); return 0; }
        d->blankptr = AllocVec(16, MEMF_CHIP | MEMF_CLEAR);
        if (d->blankptr) SetPointer(d->win, d->blankptr, 1, 16, 0, 0);
        d->W = W; d->H = H; d->depth = depth; d->modeid = id;
        return 1;
    }
}

void disp_blit(Display *d, Img *src, Rect r)
{
    int w = r.x1 - r.x0, h = r.y1 - r.y0;
    if (w <= 0 || h <= 0) return;
    if (!d->use_cgx) {
        struct RenderInfo ri;
        ri.Memory = src->px;
        ri.BytesPerRow = (WORD)(src->w * 4);
        ri.pad = 0;
        ri.RGBFormat = RGBFB_A8R8G8B8;
        p96WPA(P96Base, &ri, r.x0, r.y0, d->win->RPort, r.x0 + d->ox, r.y0 + d->oy, w, h);
    } else {
        WritePixelArray(src->px, r.x0, r.y0, src->w * 4, d->win->RPort, r.x0 + d->ox, r.y0 + d->oy, w, h, RECTFMT_ARGB);
    }
}

void disp_close(Display *d)
{
    if (d->win) {
        if (d->blankptr) ClearPointer(d->win);
        CloseWindow(d->win);
    }
    if (d->blankptr) FreeVec(d->blankptr);
    if (d->scr) CloseScreen(d->scr);
    if (P96Base) CloseLibrary(P96Base);
    if (CyberGfxBase) CloseLibrary(CyberGfxBase);
    P96Base = CyberGfxBase = 0;
    memset(d, 0, sizeof(*d));
}
