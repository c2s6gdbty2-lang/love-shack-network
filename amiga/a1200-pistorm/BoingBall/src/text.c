/* text.c - branding: alfamaskers schalen, chroom/neon inkleuren en gloed op de Amiga berekenen */
#include <string.h>
#include <math.h>
#include "boing.h"
#include "assets.h"

static u8 *decode(const Mask *m)
{
    u32 n = (u32)m->w * m->h, o = 0, i = 0;
    u8 *a = mem_alloc(n);
    if (!a) return 0;
    while (i < m->len && o < n) {
        u8 c = m->rle[i++];
        if (c < 128) { u32 k = c + 1; o += k; }
        else { u32 k = c - 127; while (k-- && o < n) a[o++] = m->rle[i++]; }
    }
    return a;
}

/* bilineair schalen naar (sw x sh) met marge 'pad' rondom */
static u8 *scale_mask(const u8 *src, int w, int h, float s, int pad, int *ow, int *oh)
{
    int sw = (int)(w * s + 0.5f), sh = (int)(h * s + 0.5f), W = sw + 2 * pad, H = sh + 2 * pad, x, y;
    u8 *d = mem_alloc((u32)W * H);
    if (!d) return 0;
    for (y = 0; y < sh; y++) {
        float fy = (y + 0.5f) / s - 0.5f;
        int y0 = (int)floorf(fy); float ty = fy - y0;
        for (x = 0; x < sw; x++) {
            float fx = (x + 0.5f) / s - 0.5f, v;
            int x0 = (int)floorf(fx); float tx = fx - x0;
            int xa = x0 < 0 ? 0 : x0, xb = x0 + 1 >= w ? w - 1 : x0 + 1;
            int ya = y0 < 0 ? 0 : y0, yb = y0 + 1 >= h ? h - 1 : y0 + 1;
            if (xa >= w) xa = w - 1; if (ya >= h) ya = h - 1;
            if (s < 0.75f) {  /* bij verkleinen: 2x2 gemiddelde rond het punt (minder aliasing) */
                v = (src[ya * w + xa] + src[ya * w + xb] + src[yb * w + xa] + src[yb * w + xb]) * 0.25f;
            } else {
                v = (src[ya * w + xa] * (1 - tx) + src[ya * w + xb] * tx) * (1 - ty)
                  + (src[yb * w + xa] * (1 - tx) + src[yb * w + xb] * tx) * ty;
            }
            d[(y + pad) * W + x + pad] = (u8)(v + 0.5f);
        }
    }
    *ow = W; *oh = H;
    return d;
}

/* drievoudige box-blur (benadert gauss) in 16-bit buffer */
static u16 *blur(const u8 *a, int W, int H, int r)
{
    u16 *b = mem_alloc((u32)W * H * 2), *t = mem_alloc((u32)W * H * 2);
    int pass, x, y;
    if (!b || !t) { if (b) mem_free(b); if (t) mem_free(t); return 0; }
    for (x = 0; x < W * H; x++) b[x] = (u16)(a[x] << 4);
    if (r < 1) r = 1;
    for (pass = 0; pass < 3; pass++) {
        for (y = 0; y < H; y++) {           /* horizontaal */
            u32 sum = 0; int n = 2 * r + 1;
            u16 *row = b + y * W, *o = t + y * W;
            for (x = -r; x <= r; x++) sum += row[x < 0 ? 0 : (x >= W ? W - 1 : x)];
            for (x = 0; x < W; x++) {
                int xa = x - r, xb = x + r + 1;
                o[x] = (u16)(sum / n);
                sum += row[xb >= W ? W - 1 : xb];
                sum -= row[xa < 0 ? 0 : xa];
            }
        }
        for (x = 0; x < W; x++) {           /* verticaal */
            u32 sum = 0; int n = 2 * r + 1;
            for (y = -r; y <= r; y++) sum += t[(y < 0 ? 0 : (y >= H ? H - 1 : y)) * W + x];
            for (y = 0; y < H; y++) {
                int ya = y - r, yb = y + r + 1;
                b[y * W + x] = (u16)(sum / n);
                sum += t[(yb >= H ? H - 1 : yb) * W + x];
                sum -= t[(ya < 0 ? 0 : ya) * W + x];
            }
        }
    }
    mem_free(t);
    return b;
}

typedef void (*ColFn)(float v, float u, float *rgb);   /* v = 0..1 van boven naar onder, u = horizontaal */

static void col_chrome(float v, float u, float *c)
{
    /* chroom: hemelsblauw-wit boven, harde horizonlijn, warm oranje-roze onder */
    (void)u;
    if (v < 0.50f) { float k = v / 0.50f; c[0] = 0.80f + 0.20f * k; c[1] = 0.88f + 0.12f * k; c[2] = 1.0f; }
    else if (v < 0.56f) { c[0] = 0.30f; c[1] = 0.12f; c[2] = 0.45f; }
    else { float k = (v - 0.56f) / 0.44f; c[0] = 1.0f; c[1] = 0.55f - 0.25f * k; c[2] = 0.75f - 0.35f * k; }
}
static void col_cyan(float v, float u, float *c) { (void)u; c[0] = 0.55f + 0.3f * (1 - v); c[1] = 0.95f; c[2] = 1.0f; }
static void col_warm(float v, float u, float *c) { (void)u; c[0] = 1.0f; c[1] = 0.80f - 0.40f * v; c[2] = 0.45f + 0.25f * v; }
static void col_pale(float v, float u, float *c) { (void)u; (void)v; c[0] = 1.0f; c[1] = 0.82f; c[2] = 0.95f; }

static int place(Img *bg, const Mask *m, float s, float cx, float cy, int anchor,
                 ColFn fn, float gr, float gg, float gb, float glow_amt, float glow_rad, int shadow)
{
    int pad = (int)(glow_rad * 2.5f) + 2, W, H, x, y, x0, y0;
    u8 *raw = decode(m), *a;
    u16 *gl = 0;
    if (!raw) return 0;
    a = scale_mask(raw, m->w, m->h, s, pad, &W, &H);
    mem_free(raw);
    if (!a) return 0;
    if (glow_amt > 0) gl = blur(a, W, H, (int)(glow_rad + 0.5f));
    /* anker: 0 = midden, 1 = links, 2 = rechts (cx = rand) */
    x0 = anchor == 0 ? (int)(cx - W / 2) : (anchor == 1 ? (int)cx - pad : (int)cx - W + pad);
    y0 = (int)(cy - H / 2);
    for (y = 0; y < H; y++) {
        int Y = y0 + y;
        float v = (float)(y - pad) / (H - 2 * pad);
        if (Y < 0 || Y >= bg->h) continue;
        for (x = 0; x < W; x++) {
            int X = x0 + x;
            u32 *p;
            float al = a[y * W + x] / 255.0f, c[3];
            if (X < 0 || X >= bg->w) continue;
            p = &bg->px[Y * bg->w + X];
            if (shadow) {   /* zachte donkere schaduw rechtsonder */
                int sx = x - (int)(4 * s + 1), sy = y - (int)(5 * s + 1);
                if (sx >= 0 && sy >= 0 && gl) {
                    float sh = gl[sy * W + sx] / 4080.0f * 0.75f;
                    if (sh > 0.003f) *p = px_scale(*p, (u32)(256 * (1 - sh)));
                }
            }
            if (gl) {
                float g = gl[y * W + x] / 4080.0f * glow_amt;
                if (g > 0.003f) {
                    int R = ((*p >> 16) & 255) + (int)(g * gr * 255), G = ((*p >> 8) & 255) + (int)(g * gg * 255),
                        B = (*p & 255) + (int)(g * gb * 255);
                    *p = ((u32)(R > 255 ? 255 : R) << 16) | ((u32)(G > 255 ? 255 : G) << 8) | (u32)(B > 255 ? 255 : B);
                }
            }
            if (al > 0.004f) {
                fn(v < 0 ? 0 : (v > 1 ? 1 : v), (float)x / W, c);
                *p = px_blend(*p, rgbf(c[0], c[1], c[2]), (u32)(al * 256));
            }
        }
    }
    if (gl) mem_free(gl);
    mem_free(a);
    return 1;
}

int text_compose(Img *bg, const Scene *sc)
{
    float s = sc->H / 1080.0f;
    float W = (float)sc->W, H = (float)sc->H;
    /* breedte begrenzen voor smalle (venster)formaten */
    float st = s, maxw = W * 0.62f;
    if (t_title.w * st > maxw) st = maxw / t_title.w;
    if (!place(bg, &t_title, st, W * 0.5f, H * 0.115f, 0, col_chrome, 1.0f, 0.15f, 0.75f, 1.25f, 14 * st, 1)) return 0;
    if (!place(bg, &t_lsn, st, W * 0.5f, H * 0.115f + 102 * st, 0, col_cyan, 0.1f, 0.75f, 1.0f, 1.1f, 7 * st, 0)) return 0;
    if (!place(bg, &t_sub, st, W * 0.5f, H * 0.115f + 140 * st, 0, col_pale, 1.0f, 0.3f, 0.8f, 0.6f, 5 * st, 0)) return 0;
    if (!place(bg, &t_motto, s, W * 0.035f, H * 0.955f, 1, col_warm, 1.0f, 0.3f, 0.5f, 0.9f, 7 * s, 1)) return 0;
    if (!place(bg, &t_years, s, W * 0.965f, H * 0.955f, 2, col_cyan, 0.1f, 0.75f, 1.0f, 0.9f, 7 * s, 1)) return 0;
    return 1;
}
