/* boing.h - PowerAmiga Boing Ball 2026 - gedeelde definities
 * The Love Shack Network - Revival of the fittest - 1984-2026
 */
#ifndef BOING_H
#define BOING_H

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;
typedef signed short   s16;

/* Pixelformaat overal: 0x00RRGGBB (big-endian ARGB, alfa genegeerd) */
typedef struct {
    int w, h;
    u32 *px;
} Img;

typedef struct { int x0, y0, x1, y1; } Rect;   /* x1/y1 exclusief; leeg als x1<=x0 */

/* Scènegeometrie (in schermpixels) */
typedef struct {
    int W, H;
    float horizon;      /* y van de horizon */
    float floor_y;      /* y waar de bal de vloer raakt */
    float sun_x;        /* x van de zon */
    float cam_h;        /* camerahoogte voor perspectiefraster */
    float grid_s;       /* rastermaat (wereldeenheden) */
    float R;            /* balstraal */
} Scene;

/* --- platform --- */
void *mem_alloc(u32 n);   /* gewist geheugen, NULL bij tekort */
void  mem_free(void *p);

/* --- scene.c --- */
void scene_init(Scene *s, int W, int H, int radius);
int  scene_build(Img *bg, const Scene *s, void (*progress)(int pct));

/* --- text.c --- */
int  text_compose(Img *bg, const Scene *s);

/* --- ball.c --- */
typedef struct {
    int R, D;
    float c;                 /* tabelcentrum */
    u8  *cov;
    u16 *lon;
    u8  *band;
    float *nrm;              /* nx,ny,nz per pixel */
    float *stat;             /* statisch per pixel: fresnel*omgeving (r,g,b), randfactor */
    short *span;             /* per rij eerste/laatste pixel met dekking */
    short *nrmi;             /* normaal in vaste komma (x4096) */
    short *stati;            /* statische termen in vaste komma (x4096) */
    u32 *colR[2], *colW[2];  /* belichte kleuren, dubbel gebufferd */
    int cur;                 /* actieve set */
    int upd_row;             /* voortgang herberekening */
    int swaps;
    /* lichtparameters voor de set in opbouw */
    float L[3], Lsun[3], bounce;
} Ball;

int  ball_init(Ball *b, int R);
void ball_free(Ball *b);
void ball_set_light(Ball *b, const Scene *s, float cx, float cy);
void ball_update_shading(Ball *b, int rows);
void ball_shade_all(Ball *b);
/* Tekenen; sx/sy = vervorming (1 = rond) */
Rect ball_rect(const Ball *b, float cx, float cy, float sx, float sy, int W, int H);
void ball_draw(const Ball *b, Img *dst, float cx, float cy, float sx, float sy, u16 spin, Rect clip);
Rect refl_rect(const Ball *b, float cx, float cy, float sx, float sy, float floor_y, int W, int H);
void refl_draw(const Ball *b, Img *dst, float cx, float cy, float sx, float sy, u16 spin,
               float floor_y, float strength, Rect clip);
Rect shadow_rect(const Scene *s, float cx, float cy, int W, int H);
void shadow_draw(const Scene *s, Img *dst, float cx, float cy, Rect clip);

/* --- sound.c --- */
int  snd_init(void);
void snd_play(float pan, int vol);    /* pan 0..1, vol 0..64 */
void snd_exit(void);
int  snd_is_open(void);
extern unsigned int snd_plays, snd_errors;

/* --- display.c --- */
typedef struct {
    int W, H;
    int window;
    int use_cgx;
    unsigned long modeid;
    struct Screen *scr;
    struct Window *win;
    int ox, oy;          /* offset binnen venster */
    const char *path;    /* "P96" of "CGX" */
    void *blankptr;
    int depth;
} Display;

int  disp_open(Display *d, int W, int H, int window, unsigned long modeid, int force_cgx, char *err, int errlen);
void disp_blit(Display *d, Img *src, Rect r);
void disp_close(Display *d);
void disp_list_modes(void);

/* --- util --- */
static inline Rect rect_union(Rect a, Rect b)
{
    Rect r;
    if (a.x1 <= a.x0 || a.y1 <= a.y0) return b;
    if (b.x1 <= b.x0 || b.y1 <= b.y0) return a;
    r.x0 = a.x0 < b.x0 ? a.x0 : b.x0;  r.y0 = a.y0 < b.y0 ? a.y0 : b.y0;
    r.x1 = a.x1 > b.x1 ? a.x1 : b.x1;  r.y1 = a.y1 > b.y1 ? a.y1 : b.y1;
    return r;
}
static inline int rect_area(Rect a) { return (a.x1 > a.x0 && a.y1 > a.y0) ? (a.x1 - a.x0) * (a.y1 - a.y0) : 0; }
static inline int rect_overlap(Rect a, Rect b)
{
    return a.x0 < b.x1 && b.x0 < a.x1 && a.y0 < b.y1 && b.y0 < a.y1;
}
static inline Rect rect_clip(Rect a, int W, int H)
{
    if (a.x0 < 0) a.x0 = 0;  if (a.y0 < 0) a.y0 = 0;
    if (a.x1 > W) a.x1 = W;  if (a.y1 > H) a.y1 = H;
    return a;
}

/* alfa 0..256 */
static inline u32 px_blend(u32 d, u32 s, u32 a)
{
    u32 ia = 256 - a;
    u32 rb = (((s & 0xff00ff) * a + (d & 0xff00ff) * ia) >> 8) & 0xff00ff;
    u32 g  = (((s & 0x00ff00) * a + (d & 0x00ff00) * ia) >> 8) & 0x00ff00;
    return rb | g;
}
static inline u32 px_scale(u32 d, u32 f)
{
    return ((((d & 0xff00ff) * f) >> 8) & 0xff00ff) | ((((d & 0x00ff00) * f) >> 8) & 0x00ff00);
}
static inline u32 rgbf(float r, float g, float b)
{
    int R = (int)(r * 255.0f + 0.5f), G = (int)(g * 255.0f + 0.5f), B = (int)(b * 255.0f + 0.5f);
    if (R < 0) R = 0; if (R > 255) R = 255;
    if (G < 0) G = 0; if (G > 255) G = 255;
    if (B < 0) B = 0; if (B > 255) B = 255;
    return ((u32)R << 16) | ((u32)G << 8) | (u32)B;
}

#endif
