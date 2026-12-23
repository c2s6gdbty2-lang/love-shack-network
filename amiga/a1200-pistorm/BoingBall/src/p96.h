/* p96.h - minimale Picasso96API-aanroep (alleen p96WritePixelArray), eigen definitie
 * omdat de toolchain geen P96-headers heeft. Bron LVO: Picasso96API_lib.fd
 * (bias 30, 13e functie -> -102), registers a0,d0,d1,a1,d2,d3,d4,d5. */
#ifndef P96_MIN_H
#define P96_MIN_H
#include <exec/types.h>

struct RenderInfo {
    APTR  Memory;
    WORD  BytesPerRow;
    WORD  pad;
    ULONG RGBFormat;
};
#define RGBFB_A8R8G8B8 6

static inline void p96WPA(struct Library *base, struct RenderInfo *ri, UWORD sx, UWORD sy,
                          struct RastPort *rp, UWORD dx, UWORD dy, UWORD w, UWORD h)
{
    register void *_a6 __asm("a6") = base;
    register struct RenderInfo *_a0 __asm("a0") = ri;
    register ULONG _d0 __asm("d0") = sx;
    register ULONG _d1 __asm("d1") = sy;
    register struct RastPort *_a1 __asm("a1") = rp;
    register ULONG _d2 __asm("d2") = dx;
    register ULONG _d3 __asm("d3") = dy;
    register ULONG _d4 __asm("d4") = w;
    register ULONG _d5 __asm("d5") = h;
    __asm volatile ("jsr %%a6@(-102:W)\n"
                    : "+d"(_d0), "+d"(_d1), "+a"(_a0), "+a"(_a1)
                    : "a"(_a6), "d"(_d2), "d"(_d3), "d"(_d4), "d"(_d5)
                    : "fp0", "fp1", "cc", "memory");
}
#endif
