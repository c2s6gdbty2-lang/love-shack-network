/* ball.c - Boing Ball: per-pixel tabellen, dynamische belichting, tekenen, spiegeling, schaduw */
#include <math.h>
#include "boing.h"

#define LAT_BANDS 8          /* 8 breedtebanden, 16 lengtesegmenten (zoals 1984) */
#define TILT_Z  (-0.33f)     /* kanteling van de as (rad) */
#define TILT_X  (0.22f)      /* as iets naar de kijker: polen zichtbaar */

#define SPEC_N 4096
static float spec_tab[SPEC_N + 1];
static short spec_i[SPEC_N + 1];   /* 0.75*pow(x,60) x4096 */

#define amalloc(n) mem_alloc(n)

static void env_color(float rx, float ry, float *o);

int ball_init(Ball *b, int R)
{
    int D = 2 * R + 4, i, j, k, sx, sy;
    float c = D * 0.5f;
    float cz = cosf(TILT_Z), sz = sinf(TILT_Z), cxa = cosf(TILT_X), sxa = sinf(TILT_X);
    u32 n = (u32)D * D;

    b->R = R; b->D = D; b->c = c; b->cur = 0; b->upd_row = 0; b->swaps = 0;
    b->cov = amalloc(n);
    b->lon = amalloc(n * 2);
    b->band = amalloc(n);
    b->nrm = amalloc(n * 12);
    b->stat = amalloc(n * 16);
    b->span = amalloc(D * 4);
    b->nrmi = amalloc(n * 6);
    b->stati = amalloc(n * 8);
    b->colR[0] = amalloc(n * 4); b->colR[1] = amalloc(n * 4);
    b->colW[0] = amalloc(n * 4); b->colW[1] = amalloc(n * 4);
    if (!b->cov || !b->lon || !b->band || !b->nrm || !b->stat || !b->span || !b->nrmi || !b->stati || !b->colR[0] || !b->colR[1] || !b->colW[0] || !b->colW[1])
        return 0;

    for (i = 0; i <= SPEC_N; i++) { spec_tab[i] = powf((float)i / SPEC_N, 60.0f); spec_i[i] = (short)(spec_tab[i] * 0.75f * 4096.0f + 0.5f); }

    for (j = 0; j < D; j++) {
        for (i = 0; i < D; i++) {
            float x, y, r2, nx, ny, nz, bx, by, bz, t, lat, lon;
            int cov = 0;
            k = j * D + i;
            /* dekking via 4x4 supersampling */
            for (sy = 0; sy < 4; sy++)
                for (sx = 0; sx < 4; sx++) {
                    x = (i + (sx + 0.5f) / 4.0f - c) / R;
                    y = (j + (sy + 0.5f) / 4.0f - c) / R;
                    if (x * x + y * y < 1.0f) cov++;
                }
            b->cov[k] = cov == 16 ? 255 : (u8)(cov * 16);
            if (!cov) continue;
            x = (i + 0.5f - c) / R;
            y = (j + 0.5f - c) / R;
            r2 = x * x + y * y;
            if (r2 > 0.999f) { float s = sqrtf(0.999f / r2); x *= s; y *= s; r2 = 0.999f; }
            nx = x; ny = -y; nz = sqrtf(1.0f - r2);      /* y omhoog, z naar kijker */
            b->nrm[k * 3] = nx; b->nrm[k * 3 + 1] = ny; b->nrm[k * 3 + 2] = nz;
            {
                float env[3], fr = 1.0f - nz, rim = 1.0f - nz;
                env_color(2 * nz * nx, 2 * nz * ny, env);
                fr = fr * fr; fr = 0.06f + 0.6f * fr * fr;
                b->stat[k * 4] = fr * env[0]; b->stat[k * 4 + 1] = fr * env[1]; b->stat[k * 4 + 2] = fr * env[2];
                b->stat[k * 4 + 3] = rim * rim * rim * 0.9f;
                for (sx = 0; sx < 3; sx++) b->nrmi[k * 3 + sx] = (short)(b->nrm[k * 3 + sx] * 4096.0f);
                for (sx = 0; sx < 4; sx++) b->stati[k * 4 + sx] = (short)(b->stat[k * 4 + sx] * 4096.0f + 0.5f);
            }
            /* naar balframe: inverse kanteling (eerst Rz^-1, dan Rx^-1) */
            bx = cz * nx + sz * ny;
            by = -sz * nx + cz * ny;
            bz = nz;
            t  = cxa * by + sxa * bz;
            bz = -sxa * by + cxa * bz;
            by = t;
            if (by > 1.0f) by = 1.0f; if (by < -1.0f) by = -1.0f;
            lat = asinf(by);                               /* -pi/2..pi/2 */
            lon = atan2f(bx, bz);                          /* -pi..pi */
            {
                int band = (int)((lat + 1.5707963f) / 3.1415927f * LAT_BANDS);
                if (band >= LAT_BANDS) band = LAT_BANDS - 1;
                if (band < 0) band = 0;
                b->band[k] = (u8)band;
            }
            b->lon[k] = (u16)(int)((lon + 3.1415927f) / 6.2831853f * 65536.0f);
        }
    }
    for (j = 0; j < D; j++) {
        int a = D, e = 0;
        for (i = 0; i < D; i++) if (b->cov[j * D + i]) { if (i < a) a = i; e = i + 1; }
        b->span[j * 2] = (short)(a < e ? a : 0); b->span[j * 2 + 1] = (short)e;
    }
    return 1;
}

void ball_free(Ball *b)
{
    int i;
    if (b->cov) mem_free(b->cov);
    if (b->lon) mem_free(b->lon);
    if (b->band) mem_free(b->band);
    if (b->nrm) mem_free(b->nrm);
    if (b->stat) mem_free(b->stat);
    if (b->span) mem_free(b->span);
    if (b->nrmi) mem_free(b->nrmi);
    if (b->stati) mem_free(b->stati);
    for (i = 0; i < 2; i++) {
        if (b->colR[i]) mem_free(b->colR[i]);
        if (b->colW[i]) mem_free(b->colW[i]);
    }
}

static void norm3(float *v)
{
    float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (l > 0) { v[0] /= l; v[1] /= l; v[2] /= l; }
}

/* Licht volgt de positie van de bal: hoofdlicht linksboven voor het scherm,
 * tegenlicht van de zon achter de bal, paarse terugkaatsing van de vloer. */
void ball_set_light(Ball *b, const Scene *s, float cx, float cy)
{
    float h;
    b->L[0] = s->W * 0.18f - cx;
    b->L[1] = cy - s->H * 0.02f;
    b->L[2] = s->W * 0.75f;
    norm3(b->L);
    b->Lsun[0] = s->sun_x - cx;
    b->Lsun[1] = cy - s->horizon;
    b->Lsun[2] = -s->W * 0.6f;
    norm3(b->Lsun);
    h = (s->floor_y - (cy + s->R)) / (s->floor_y - s->H * 0.18f);
    if (h < 0) h = 0; if (h > 1) h = 1;
    b->bounce = 0.55f * (1.0f - h) + 0.12f;
}

static void env_color(float rx, float ry, float *o)
{
    /* lucht (ry>0) en vloer (ry<0) vloeiend in elkaar laten overgaan rond de horizon */
    float sky[3], flo[3], t = ry > 0 ? ry : 0, f = ry < 0 ? -ry : 0, k;
    float a = t < 0.25f ? t / 0.25f : 1.0f;
    sky[0] = (1.0f - a) * 1.00f + a * (0.25f * (1 - t) + 0.05f * t);
    sky[1] = (1.0f - a) * 0.45f + a * (0.08f * (1 - t) + 0.04f * t);
    sky[2] = (1.0f - a) * 0.35f + a * (0.45f * (1 - t) + 0.20f * t);
    flo[0] = 0.75f * (1 - f) + 0.10f * f;
    flo[1] = 0.20f * (1 - f) + 0.05f * f;
    flo[2] = 0.55f * (1 - f) + 0.18f * f;
    k = 0.5f + ry * 4.0f; if (k < 0) k = 0; if (k > 1) k = 1;
    k = k * k * (3 - 2 * k);
    o[0] = flo[0] + (sky[0] - flo[0]) * k;
    o[1] = flo[1] + (sky[1] - flo[1]) * k;
    o[2] = flo[2] + (sky[2] - flo[2]) * k;
    (void)rx;
}

static void shade_rows(Ball *b, int y0, int y1)
{
    int D = b->D, i, j, k, set = b->cur ^ 1;
    u32 *cr = b->colR[set], *cw = b->colW[set];
    const float *L = b->L, *S = b->Lsun;
    float bounce = b->bounce;
    float H[3], s2 = 1.0f / (sqrtf(S[0] * S[0] + S[1] * S[1]) + 1e-4f), S0 = S[0] * s2, S1 = S[1] * s2;
    H[0] = L[0]; H[1] = L[1]; H[2] = L[2] + 1.0f; norm3(H);
    /* vaste komma: eenheid 4096 */
    int iL0 = (int)(L[0] * 4096), iL1 = (int)(L[1] * 4096), iL2 = (int)(L[2] * 4096);
    int iH0 = (int)(H[0] * 4096), iH1 = (int)(H[1] * 4096), iH2 = (int)(H[2] * 4096);
    int iS0 = (int)(S0 * 2048), iS1 = (int)(S1 * 2048), ib = (int)(bounce * 4096);
    for (j = y0; j < y1; j++) {
        int i1 = b->span[j * 2 + 1];
        for (i = b->span[j * 2]; i < i1; i++) {
            const short *n, *st;
            int dif, nh, sp, rim, bnc, kr, kw, er, eg, eb, r, g, bl;
            k = j * D + i;
            n = &b->nrmi[k * 3]; st = &b->stati[k * 4];
            dif = (n[0] * iL0 + n[1] * iL1 + n[2] * iL2) >> 12;
            if (dif < 0) dif = 0;
            nh = (n[0] * iH0 + n[1] * iH1 + n[2] * iH2) >> 12;
            sp = nh > 0 ? spec_i[nh > SPEC_N ? SPEC_N : nh] : 0;
            rim = (st[3] * (2048 + ((n[0] * iS0 + n[1] * iS1) >> 12))) >> 12;   /* tegenlicht zon */
            bnc = n[1] < 0 ? (-n[1] * ib) >> 12 : 0;                            /* vloerkaatsing */
            er = sp + st[0] + rim; eg = sp + st[1] + ((rim * 1843) >> 12); eb = sp + st[2] + ((rim * 1229) >> 12);
            kr = 655 + ((3891 * dif) >> 12);                                     /* rood: 0.16 + 0.95 dif */
            r = ((3523 * kr + 819 * bnc) >> 12) + er;
            g = ((205 * kr + 82 * bnc) >> 12) + eg;
            bl = ((287 * kr + 1229 * bnc) >> 12) + eb;
            r = (r * 255) >> 12; g = (g * 255) >> 12; bl = (bl * 255) >> 12;
            if (r > 255) r = 255; if (g > 255) g = 255; if (bl > 255) bl = 255;
            if (r < 0) r = 0; if (g < 0) g = 0; if (bl < 0) bl = 0;
            cr[k] = ((u32)r << 16) | ((u32)g << 8) | (u32)bl;
            kw = 655 + ((3195 * dif) >> 12);                                     /* wit: 0.16 + 0.78 dif */
            r = ((3850 * kw + 1229 * bnc) >> 12) + er;
            g = ((3809 * kw + 164 * bnc) >> 12) + eg;
            bl = ((3932 * kw + 1843 * bnc) >> 12) + eb;
            r = (r * 255) >> 12; g = (g * 255) >> 12; bl = (bl * 255) >> 12;
            if (r > 255) r = 255; if (g > 255) g = 255; if (bl > 255) bl = 255;
            if (r < 0) r = 0; if (g < 0) g = 0; if (bl < 0) bl = 0;
            cw[k] = ((u32)r << 16) | ((u32)g << 8) | (u32)bl;
        }
    }
}

/* Herbereken 'rows' rijen van de inactieve set; bij voltooiing wisselen. */
void ball_update_shading(Ball *b, int rows)
{
    int y1 = b->upd_row + rows;
    if (y1 > b->D) y1 = b->D;
    shade_rows(b, b->upd_row, y1);
    b->upd_row = y1;
    if (b->upd_row >= b->D) {
        b->cur ^= 1; b->upd_row = 0; b->swaps++;
    }
}

void ball_shade_all(Ball *b)
{
    shade_rows(b, 0, b->D);
    b->cur ^= 1;
    shade_rows(b, 0, b->D);
    b->upd_row = 0;
}

Rect ball_rect(const Ball *b, float cx, float cy, float sx, float sy, int W, int H)
{
    Rect r;
    float hw = b->c * sx + 2, hh = b->c * sy + 2;
    r.x0 = (int)floorf(cx - hw); r.x1 = (int)ceilf(cx + hw);
    r.y0 = (int)floorf(cy - hh); r.y1 = (int)ceilf(cy + hh);
    return rect_clip(r, W, H);
}

/* scratch voor de x-afbeelding */
static int mapx[4096];

static void build_mapx(const Ball *b, float cx, float sx, int x0, int x1)
{
    int x;
    float inv = 1.0f / sx;
    for (x = x0; x < x1; x++) {
        int t = (int)floorf((x + 0.5f - cx) * inv + b->c);
        mapx[x - x0] = (t < 0 || t >= b->D) ? -1 : t;
    }
}

void ball_draw(const Ball *b, Img *dst, float cx, float cy, float sx, float sy, u16 spin, Rect clip)
{
    int x, y, n;
    float inv = 1.0f / sy;
    const u8 *cov = b->cov, *band = b->band;
    const u16 *lon = b->lon;
    const u32 *cr = b->colR[b->cur], *cw = b->colW[b->cur];
    n = clip.x1 - clip.x0;
    if (n <= 0 || clip.y1 <= clip.y0 || n > 4096) return;
    build_mapx(b, cx, sx, clip.x0, clip.x1);
    for (y = clip.y0; y < clip.y1; y++) {
        int ty = (int)floorf((y + 0.5f - cy) * inv + b->c), row;
        u32 *d = dst->px + y * dst->w + clip.x0;
        if (ty < 0 || ty >= b->D) continue;
        row = ty * b->D;
        for (x = 0; x < n; x++) {
            int tx = mapx[x], k, a;
            u32 c;
            if (tx < 0) continue;
            k = row + tx;
            a = cov[k];
            if (!a) continue;
            c = ((((u16)(lon[k] + spin)) >> 12) ^ band[k]) & 1 ? cw[k] : cr[k];
            d[x] = a == 255 ? c : px_blend(d[x], c, a + 1);
        }
    }
}

Rect refl_rect(const Ball *b, float cx, float cy, float sx, float sy, float floor_y, int W, int H)
{
    Rect r = ball_rect(b, cx, 2 * floor_y - cy, sx, sy, W, H);
    if (r.y0 < (int)floor_y) r.y0 = (int)floor_y;
    return rect_clip(r, W, H);
}

void refl_draw(const Ball *b, Img *dst, float cx, float cy, float sx, float sy, u16 spin,
               float floor_y, float strength, Rect clip)
{
    int x, y, n;
    float inv = 1.0f / sy, fade_len = b->R * 1.6f;
    const u8 *cov = b->cov, *band = b->band;
    const u16 *lon = b->lon;
    const u32 *cr = b->colR[b->cur], *cw = b->colW[b->cur];
    float my = 2 * floor_y - cy;   /* gespiegeld middelpunt */
    n = clip.x1 - clip.x0;
    if (n <= 0 || clip.y1 <= clip.y0 || n > 4096) return;
    build_mapx(b, cx, sx, clip.x0, clip.x1);
    for (y = clip.y0; y < clip.y1; y++) {
        /* gespiegelde rij: tabelrij omgekeerd */
        int ty = (int)floorf(-(y + 0.5f - my) * inv + b->c), row, al;
        float f = 1.0f - (y - floor_y) / fade_len;
        u32 *d = dst->px + y * dst->w + clip.x0;
        if (f <= 0 || ty < 0 || ty >= b->D) continue;
        al = (int)(strength * f * f * 256.0f);
        if (al <= 0) continue;
        row = ty * b->D;
        for (x = 0; x < n; x++) {
            int tx = mapx[x], k, a;
            u32 c;
            if (tx < 0) continue;
            k = row + tx;
            a = cov[k];
            if (!a) continue;
            c = ((((u16)(lon[k] + spin)) >> 12) ^ band[k]) & 1 ? cw[k] : cr[k];
            d[x] = px_blend(d[x], c, ((a + 1) * al) >> 8);
        }
    }
}

/* Zachte schaduw op de vloer; groter en vager naarmate de bal hoger is */
static void shadow_params(const Scene *s, float cx, float cy, float *ex, float *ey, float *a, float *b, float *dark)
{
    float h = (s->floor_y - (cy + s->R)) / (s->floor_y - s->H * 0.18f);
    if (h < 0) h = 0; if (h > 1) h = 1;
    *ex = cx + (cx - s->W * 0.18f) * 0.05f * (0.3f + h);   /* licht linksboven: schaduw iets naar rechts */
    *ey = s->floor_y + s->R * 0.10f;
    *a = s->R * (0.95f + 0.45f * h);
    *b = s->R * (0.20f + 0.08f * h);
    *dark = 0.62f * (1.0f - 0.65f * h);
}

Rect shadow_rect(const Scene *s, float cx, float cy, int W, int H)
{
    float ex, ey, a, b, d;
    Rect r;
    shadow_params(s, cx, cy, &ex, &ey, &a, &b, &d);
    r.x0 = (int)(ex - a - 2); r.x1 = (int)(ex + a + 3);
    r.y0 = (int)(ey - b - 2); r.y1 = (int)(ey + b + 3);
    return rect_clip(r, W, H);
}

void shadow_draw(const Scene *s, Img *dst, float cx, float cy, Rect clip)
{
    /* vaste komma: q = dx^2/a^2 + dy^2/b^2 in eenheden 2^28; zachte rand via tabel (1024 stappen) */
    static u16 fall[1025];
    float ex, ey, a, b, dark;
    int x, y, i, IA, ex16;
    shadow_params(s, cx, cy, &ex, &ey, &a, &b, &dark);
    for (i = 0; i <= 1024; i++) {
        float t = 1.0f - i / 1024.0f;
        t = t * t * (3 - 2 * t);
        fall[i] = (u16)(256 - (int)(dark * t * 256.0f));
    }
    IA = (int)(268435456.0f / (a * a));
    ex16 = (int)(ex * 16.0f);
    for (y = clip.y0; y < clip.y1; y++) {
        float dy = y + 0.5f - ey, qyf = dy * dy / (b * b);
        u32 *d = dst->px + y * dst->w;
        int xa, xb, qy;
        float hw;
        if (qyf >= 1.0f) continue;
        qy = (int)(qyf * 268435456.0f);
        hw = a * sqrtf(1.0f - qyf);                  /* alleen binnen de ellips rekenen */
        xa = (int)(ex - hw); xb = (int)(ex + hw) + 2;
        if (xa < clip.x0) xa = clip.x0;
        if (xb > clip.x1) xb = clip.x1;
        for (x = xa; x < xb; x++) {
            int dx16 = x * 16 + 8 - ex16;            /* 1/16 pixel */
            u32 q = (u32)qy + (u32)(((dx16 * dx16) >> 8) * IA);
            if (q >= 268435456u) continue;
            d[x] = px_scale(d[x], fall[q >> 18]);
        }
    }
}
