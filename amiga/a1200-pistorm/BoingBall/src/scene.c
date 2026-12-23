/* scene.c - procedurele retro-futuristische achtergrond, volledig op de Amiga berekend:
 * sterrenhemel met nevel, ondergaande zon, bergen, palmen en neon-perspectiefraster. */
#include <math.h>
#include "boing.h"

static u32 rng = 0x1984a026;
static u32 rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static float frnd(void) { return (rnd() & 0xffffff) / 16777216.0f; }

static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static float smooth(float e0, float e1, float x) { float t = clampf((x - e0) / (e1 - e0), 0, 1); return t * t * (3 - 2 * t); }

/* waardenruis */
static float hash2(int x, int y)
{
    u32 h = (u32)x * 374761393u + (u32)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return ((h ^ (h >> 16)) & 0xffff) / 65535.0f;
}
static float vnoise(float x, float y)
{
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - ix, fy = y - iy, a, b, c, d;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    a = hash2(ix, iy); b = hash2(ix + 1, iy); c = hash2(ix, iy + 1); d = hash2(ix + 1, iy + 1);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
static float fbm(float x, float y)
{
    return 0.5f * vnoise(x, y) + 0.25f * vnoise(x * 2.03f, y * 2.03f) + 0.125f * vnoise(x * 4.1f, y * 4.1f)
         + 0.0625f * vnoise(x * 8.3f, y * 8.3f);
}

/* box-gefilterde lijnpuls: dekking van een lijn met breedte w (fractie van de periode),
 * gecentreerd op gehele u, gemiddeld over een pixelvoetafdruk du. */
#define LINE_W 0.014f
#define GLOW_W 0.060f
static float pint(float u, float w)
{
    float f = floorf(u + w * 0.5f), r = u + w * 0.5f - f;
    return f * w + (r < w ? r : w);
}
static float fline(float u, float du, float w)
{
    float c;
    if (du < 1e-6f) du = 1e-6f;
    c = (pint(u + du * 0.5f, w) - pint(u - du * 0.5f, w)) / du;
    return clampf(c, 0, 1);
}

void scene_init(Scene *s, int W, int H, int radius)
{
    s->W = W; s->H = H;
    s->horizon = H * 0.60f;
    s->floor_y = H * 0.88f;
    s->sun_x = W * 0.74f;
    s->cam_h = 1.0f;
    s->grid_s = 0.55f;
    s->R = radius > 0 ? (float)radius : H * 0.16f;
}

/* additief een gloeiende kleur toevoegen */
static inline u32 px_add(u32 d, float r, float g, float b)
{
    int R = ((d >> 16) & 255) + (int)(r * 255), G = ((d >> 8) & 255) + (int)(g * 255), B = (d & 255) + (int)(b * 255);
    if (R > 255) R = 255; if (G > 255) G = 255; if (B > 255) B = 255;
    if (R < 0) R = 0; if (G < 0) G = 0; if (B < 0) B = 0;
    return ((u32)R << 16) | ((u32)G << 8) | (u32)B;
}

/* anti-aliased schijf (silhouetten) */
static void disc(Img *im, float cx, float cy, float r, u32 col, float maxy)
{
    int x0 = (int)(cx - r - 1), x1 = (int)(cx + r + 2), y0 = (int)(cy - r - 1), y1 = (int)(cy + r + 2), x, y;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > im->w) x1 = im->w; if (y1 > im->h) y1 = im->h;
    if (y1 > (int)maxy) y1 = (int)maxy;
    for (y = y0; y < y1; y++)
        for (x = x0; x < x1; x++) {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy, d = sqrtf(dx * dx + dy * dy);
            float a = clampf(r - d + 0.5f, 0, 1);
            if (a > 0) {
                u32 *p = &im->px[y * im->w + x];
                *p = a >= 1 ? col : px_blend(*p, col, (u32)(a * 256));
            }
        }
}

/* palmboom als silhouet: gebogen stam + gebogen, taps toelopende bladeren */
static void palm(Img *im, float bx, float by, float hgt, float lean, u32 col, float maxy)
{
    int i, f;
    float tx = bx, ty = by;
    int steps = (int)(hgt / 2) + 8;
    for (i = 0; i <= steps; i++) {
        float t = (float)i / steps;
        float x = bx + lean * hgt * t * t;
        float y = by - hgt * t;
        float w = hgt * (0.030f - 0.012f * t);
        disc(im, x, y, w, col, maxy);
        tx = x; ty = y;
    }
    for (f = 0; f < 9; f++) {
        float ang = -2.9f + f * (2.6f / 8.0f) + (frnd() - 0.5f) * 0.25f;   /* waaiervormig */
        float len = hgt * (0.42f + 0.18f * frnd());
        float dx = cosf(ang), dy = sinf(ang);
        int n = (int)(len / 2) + 6;
        for (i = 0; i <= n; i++) {
            float t = (float)i / n;
            float x = tx + dx * len * t;
            float y = ty + dy * len * t + len * 0.55f * t * t;    /* doorhangend */
            float w = hgt * 0.022f * (1.0f - t) * (0.6f + 0.8f * sinf(t * 3.1416f)) + 0.6f;
            disc(im, x, y, w, col, maxy);
            /* blaadjes langs de nerf: korte, hangende strepen aan beide kanten */
            if (i % 2 == 0 && t > 0.08f && t < 0.95f) {
                float l = hgt * 0.075f * (1.1f - t), side;
                int k;
                for (side = -1; side <= 1; side += 2)
                    for (k = 1; k <= 6; k++) {
                        float q = k / 6.0f;
                        disc(im, x + side * (-dy) * l * q * 0.6f + dx * l * q * 0.35f,
                             y + side * dx * l * q * 0.25f + l * q * 0.8f,
                             0.55f + 0.9f * (1 - q) * (hgt / 300.0f), col, maxy);
                    }
            }
        }
    }
    disc(im, tx, ty, hgt * 0.035f, col, maxy);
}

int scene_build(Img *bg, const Scene *s, void (*progress)(int pct))
{
    int W = s->W, H = s->H, x, y, i;
    float hz = s->horizon, sunx = s->sun_x, suny = hz - H * 0.045f, sunr = H * 0.115f;
    float sc = H / 1080.0f;
    float *mount = 0;
    static float mtab[4096];

    if (W > 4096) return 0;
    rng = 0x1984a026;

    /* bergsilhouetten (twee lagen) */
    for (x = 0; x < W; x++) {
        float u = (float)x / W;
        float m1 = fbm(u * 6.0f, 1.7f) * 0.11f + 0.015f;
        mtab[x] = hz - H * m1 * (0.55f + 0.45f * sinf(u * 3.1416f));
    }
    mount = mtab;

    for (y = 0; y < H; y++) {
        u32 *row = bg->px + y * W;
        if (progress && (y & 31) == 0) progress(y * 80 / H);
        if (y < hz) {
            float t = y / hz;   /* 0 boven, 1 horizon */
            float r, g, b;
            /* verloop: nachtblauw -> violet -> magenta -> oranje */
            if (t < 0.55f) { float k = t / 0.55f; r = 0.02f + 0.22f * k; g = 0.02f + 0.03f * k; b = 0.10f + 0.28f * k; }
            else if (t < 0.85f) { float k = (t - 0.55f) / 0.30f; r = 0.24f + 0.50f * k; g = 0.05f + 0.07f * k; b = 0.38f + 0.02f * k; }
            else { float k = (t - 0.85f) / 0.15f; r = 0.74f + 0.26f * k; g = 0.12f + 0.33f * k; b = 0.40f - 0.18f * k; }
            for (x = 0; x < W; x++) {
                float u = (float)x / W, v = (float)y / H;
                float rr = r, gg = g, bb = b;
                /* melkweg/nevel: diagonale band met ruis (alleen hoge lucht) */
                if (t < 0.8f) {
                    float d1 = (v - (0.05f + 0.35f * u)) * 6.0f, d2 = (v - (0.42f - 0.32f * u)) * 7.0f;
                    float band = expf(-d1 * d1 * 3.0f) * (0.15f + 0.85f * (1.0f - smooth(0.25f, 0.55f, u))) + expf(-d2 * d2 * 3.0f) * (0.10f + 0.90f * smooth(0.50f, 0.80f, u));
                    if (band > 0.02f) {
                        float n = fbm(u * 9.0f, v * 9.0f);
                        float neb = band * n * n * 1.6f * (1.0f - t * 1.1f);
                        if (neb > 0) { rr += neb * 0.35f; gg += neb * 0.22f; bb += neb * 0.65f; }
                    }
                }
                /* zonnegloed */
                {
                    float dx = (x - sunx) / (W * 0.45f), dy = (y - suny) / (H * 0.35f);
                    float gl = expf(-(dx * dx + dy * dy) * 2.5f);
                    rr += gl * 0.55f; gg += gl * 0.22f; bb += gl * 0.05f;
                }
                row[x] = rgbf(rr, gg, bb);
            }
        } else {
            /* vloer: perspectiefraster */
            float dyh = y + 0.5f - hz;
            float Z = s->cam_h * H * 0.9f / dyh;            /* diepte */
            float dZ = Z / dyh;                              /* wereld per pixel (verticaal) */
            float dX = s->cam_h / dyh;                       /* wereld per pixel (horizontaal) */
            float gs = s->grid_s, lwz, fog;
            float fl = clampf(dyh / (H - hz), 0, 1);
            /* horizontale lijnen: exact box-gefilterd (geen moire), plus brede gloed */
            lwz = fline(Z / gs, dZ / gs, LINE_W) + 0.30f * fline(Z / gs, dZ / gs, GLOW_W);
            fog = expf(-Z * 0.035f);
            for (x = 0; x < W; x++) {
                float X = (x + 0.5f - W * 0.5f) * dX;
                float lwx = fline(X / gs, dX / gs, LINE_W) + 0.30f * fline(X / gs, dX / gs, GLOW_W);
                float line = 1.0f - (1.0f - clampf(lwx, 0, 1)) * (1.0f - clampf(lwz, 0, 1));
                float r = 0.06f + 0.10f * (1 - fl), g = 0.01f + 0.02f * (1 - fl), b = 0.13f + 0.12f * (1 - fl);
                float dxs = (x - sunx) / (W * 0.10f);
                float streak = expf(-dxs * dxs) * (0.30f + 0.25f * (1 - fl));  /* zonreflectie in de vloer */
                line *= 0.45f + 0.55f * fog;
                r += line * 0.95f + streak * 0.95f; g += line * 0.18f + streak * 0.40f; b += line * 0.95f + streak * 0.20f;
                /* nevel bij de horizon */
                {
                    float hf = expf(-dyh / (H * 0.025f));
                    r += hf * 0.65f; g += hf * 0.20f; b += hf * 0.40f;
                }
                row[x] = rgbf(r, g, b);
            }
        }
    }
    if (progress) progress(82);

    /* zon met synthwave-strepen, achter de bergen */
    for (y = (int)(suny - sunr); y < (int)hz; y++) {
        float dy = y + 0.5f - suny, t = (y - (suny - sunr)) / (2 * sunr);
        int gap = 0;
        if (y < 0) continue;
        /* strepen worden dikker naar beneden */
        if (t > 0.45f) {
            float p = (t - 0.45f) * 14.0f;
            float w = 0.15f + (t - 0.45f) * 1.2f;
            gap = (p - floorf(p)) < w;
        }
        if (gap) continue;
        for (x = (int)(sunx - sunr - 1); x <= (int)(sunx + sunr + 1); x++) {
            float dx = x + 0.5f - sunx, d = sqrtf(dx * dx + dy * dy), a;
            if (x < 0 || x >= W) continue;
            a = clampf(sunr - d + 0.5f, 0, 1);
            if (a > 0) {
                u32 c = rgbf(1.0f, 0.85f - 0.55f * t, 0.30f - 0.15f * t + 0.25f * (t > 0.6f ? t - 0.6f : 0));
                bg->px[y * W + x] = px_blend(bg->px[y * W + x], c, (u32)(a * 256));
            }
        }
    }

    /* sterren (na de zon, alleen in de hoge lucht) */
    {
        int n = (int)(W * H / 2600);
        for (i = 0; i < n; i++) {
            int sx = rnd() % W, sy = rnd() % (int)(hz * 0.85f);
            float br = frnd(), tt = (float)sy / hz;
            float a = (0.25f + 0.75f * br * br) * (1.0f - tt);
            if (a <= 0.02f) continue;
            bg->px[sy * W + sx] = px_add(bg->px[sy * W + sx], a, a * 0.95f, a);
            if (br > 0.93f) {   /* heldere ster met kruisgloed */
                int k, len = (int)(3 + 6 * sc * br);
                for (k = 1; k <= len; k++) {
                    float f = a * (1.0f - (float)k / (len + 1)) * 0.6f;
                    if (sx + k < W) bg->px[sy * W + sx + k] = px_add(bg->px[sy * W + sx + k], f, f, f);
                    if (sx - k >= 0) bg->px[sy * W + sx - k] = px_add(bg->px[sy * W + sx - k], f, f, f);
                    if (sy + k < hz) bg->px[(sy + k) * W + sx] = px_add(bg->px[(sy + k) * W + sx], f, f, f);
                    if (sy - k >= 0) bg->px[(sy - k) * W + sx] = px_add(bg->px[(sy - k) * W + sx], f, f, f);
                }
            }
        }
    }
    if (progress) progress(88);

    /* bergen */
    for (x = 0; x < W; x++) {
        int y0 = (int)mount[x];
        for (y = y0 < 0 ? 0 : y0; y < (int)hz; y++) {
            float k = (y - mount[x]) / (hz - mount[x] + 1);
            u32 c = rgbf(0.16f + 0.10f * k, 0.04f + 0.03f * k, 0.22f + 0.08f * k);
            float a = clampf(y + 1.0f - mount[x], 0, 1);
            bg->px[y * W + x] = a >= 1 ? c : px_blend(bg->px[y * W + x], c, (u32)(a * 256));
        }
    }
    if (progress) progress(92);

    /* palmen: rechts een groepje, links een enkele */
    rng = 0xb0119;
    {
        u32 pc = 0x0a0310;
        float maxy = hz + 2;
        palm(bg, W * 0.865f, hz + 1, H * 0.36f, -0.10f, pc, maxy);
        palm(bg, W * 0.935f, hz + 1, H * 0.27f, 0.12f, pc, maxy);
        palm(bg, W * 0.790f, hz + 1, H * 0.20f, -0.16f, pc, maxy);
        palm(bg, W * 0.075f, hz + 1, H * 0.25f, 0.14f, pc, maxy);
    }
    if (progress) progress(96);

    /* lichte vignettering */
    for (y = 0; y < H; y++) {
        float vy = (y - H * 0.5f) / (H * 0.5f);
        for (x = 0; x < W; x += 1) {
            float vx = (x - W * 0.5f) / (W * 0.5f), v = 1.0f - 0.22f * (vx * vx * 0.6f + vy * vy * 0.4f);
            bg->px[y * W + x] = px_scale(bg->px[y * W + x], (u32)(v * 256));
        }
    }
    if (progress) progress(100);
    return 1;
}
