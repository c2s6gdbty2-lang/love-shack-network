/* anim.c - natuurkunde, dirty-rectangle-beheer en compositie van één frame */
#include <string.h>
#include <math.h>
#include "anim.h"

static double noclock(void) { return 0; }
double (*anim_clock)(void) = noclock;

int anim_init(Anim *a, int W, int H, int R, void (*progress)(int pct))
{
    float h, th;
    memset(a, 0, sizeof(*a));
    a->first = 1;
    scene_init(&a->sc, W, H, R);
    a->bg.w = a->work.w = W; a->bg.h = a->work.h = H;
    a->bg.px = mem_alloc((u32)W * H * 4);
    a->work.px = mem_alloc((u32)W * H * 4);
    if (!a->bg.px || !a->work.px) return 0;
    if (!scene_build(&a->bg, &a->sc, progress)) return 0;
    if (!text_compose(&a->bg, &a->sc)) return 0;
    memcpy(a->work.px, a->bg.px, (u32)W * H * 4);
    if (!ball_init(&a->ball, (int)a->sc.R)) return 0;

    a->R = a->sc.R;
    a->yfloor = a->sc.floor_y - 0.86f * a->R;          /* middelpunt bij maximale indrukking */
    a->ytop = H * 0.30f;
    if (a->ytop > a->yfloor - a->R) a->ytop = a->yfloor - a->R;
    h = a->yfloor - a->ytop;
    th = 0.62f;                                        /* stijg-/valtijd in s */
    a->g = 2 * h / (th * th);
    a->v0 = a->g * th;
    a->x = W * 0.30f; a->y = a->ytop + h * 0.2f;
    a->vx = (W - 2 * a->R - W * 0.06f) / 4.6f;
    a->vy = 0;
    a->spin = 0; a->spin_dir = 1; a->spin_speed = 0.55f * 65536.0f;
    a->refl = 0.30f;
    a->margin = W * 0.03f;
    ball_set_light(&a->ball, &a->sc, a->x, a->y);
    ball_shade_all(&a->ball);
    return 1;
}

void anim_free(Anim *a)
{
    ball_free(&a->ball);
    if (a->bg.px) mem_free(a->bg.px);
    if (a->work.px) mem_free(a->work.px);
    a->bg.px = a->work.px = 0;
}

void anim_step(Anim *a, float dt)
{
    float lo = a->R + a->margin, hi = a->sc.W - a->R - a->margin;
    if (dt > 0.1f) dt = 0.1f;          /* na een hapering niet door de vloer schieten */
    a->events = 0;
    a->vy += a->g * dt;
    a->y += a->vy * dt;
    if (a->y >= a->yfloor && a->vy > 0) {
        a->y = 2 * a->yfloor - a->y;
        a->vy = -a->v0;                /* elastisch: constante hoogte, zoals het origineel */
        a->events |= EV_FLOOR;
        a->bounces++;
    }
    a->x += a->vx * dt;
    if (a->x < lo) { a->x = 2 * lo - a->x; a->vx = -a->vx; a->spin_dir = -a->spin_dir; a->events |= EV_WALL; }
    if (a->x > hi) { a->x = 2 * hi - a->x; a->vx = -a->vx; a->spin_dir = -a->spin_dir; a->events |= EV_WALL; }
    a->spin += a->spin_dir * a->spin_speed * dt;
    while (a->spin >= 65536.0f) a->spin -= 65536.0f;
    while (a->spin < 0) a->spin += 65536.0f;
    a->pan = a->x / a->sc.W;
}

static void restore(Anim *a, Rect r)
{
    int y, w = r.x1 - r.x0;
    if (w <= 0) return;
    for (y = r.y0; y < r.y1; y++)
        memcpy(a->work.px + y * a->sc.W + r.x0, a->bg.px + y * a->sc.W + r.x0, (u32)w * 4);
}

void anim_render(Anim *a)
{
    int W = a->sc.W, H = a->sc.H, i, j, n;
    float sx = 1, sy = 1, cy = a->y;
    Rect nr[3], u[3];
    u16 spin = (u16)(int)a->spin;

    /* vervorming bij vloercontact: onderkant blijft op de vloer */
    if (cy + a->R > a->sc.floor_y) {
        sy = (a->sc.floor_y - cy) / a->R;
        if (sy < 0.80f) sy = 0.80f;
        sx = 1.0f + (1.0f - sy) * 0.75f;
    }
    /* belichting progressief bijwerken (volledige herberekening elke ~24 frames = 0,4 s) */
    double c0 = anim_clock(), c1, c2, c3, c4, c5;
    if (!a->freeze_light) {
        if (a->ball.upd_row == 0) ball_set_light(&a->ball, &a->sc, a->x, cy);
        ball_update_shading(&a->ball, a->ball.D / 24 + 1);
    }

    nr[0] = a->shadows_off ? (Rect){0, 0, 0, 0} : shadow_rect(&a->sc, a->x, cy, W, H);
    nr[1] = a->refl_off ? (Rect){0, 0, 0, 0} : refl_rect(&a->ball, a->x, cy, sx, sy, a->sc.floor_y, W, H);
    nr[2] = ball_rect(&a->ball, a->x, cy, sx, sy, W, H);
    for (i = 0; i < 3; i++) u[i] = a->first ? nr[i] : rect_union(a->prev[i], nr[i]);

    /* overlappende gebieden samenvoegen als dat goedkoper is */
    n = 0;
    for (i = 0; i < 3; i++) if (rect_area(u[i])) a->dirty[n++] = u[i];
    for (i = 0; i < n; i++)
        for (j = i + 1; j < n; j++) {
            Rect m = rect_union(a->dirty[i], a->dirty[j]);
            if (rect_overlap(a->dirty[i], a->dirty[j]) &&
                rect_area(m) <= rect_area(a->dirty[i]) + rect_area(a->dirty[j])) {
                a->dirty[i] = m; a->dirty[j] = a->dirty[--n]; j = i;   /* opnieuw vergelijken */
            }
        }
    a->ndirty = n;

    c1 = anim_clock();
    for (i = 0; i < n; i++) restore(a, a->dirty[i]);
    c2 = anim_clock();
    if (rect_area(nr[0])) shadow_draw(&a->sc, &a->work, a->x, cy, nr[0]);
    c3 = anim_clock();
    if (rect_area(nr[1])) refl_draw(&a->ball, &a->work, a->x, cy, sx, sy, spin, a->sc.floor_y, a->refl, nr[1]);
    c4 = anim_clock();
    ball_draw(&a->ball, &a->work, a->x, cy, sx, sy, spin, nr[2]);
    c5 = anim_clock();
    a->t_shade += c1 - c0; a->t_restore += c2 - c1; a->t_shadow += c3 - c2; a->t_refl += c4 - c3; a->t_ball += c5 - c4;
    for (i = 0; i < 3; i++) a->prev[i] = nr[i];
    a->first = 0;
    a->pixels = 0;
    for (i = 0; i < n; i++) a->pixels += rect_area(a->dirty[i]);
}
