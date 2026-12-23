#ifndef ANIM_H
#define ANIM_H
#include "boing.h"

#define EV_FLOOR 1
#define EV_WALL  2

typedef struct {
    Scene sc;
    Ball ball;
    Img bg, work;
    float R, x, y, vx, vy, g, v0, ytop, yfloor, margin;
    float spin, spin_dir, spin_speed, refl, pan;
    int events, bounces, first;
    int refl_off, shadows_off, freeze_light;
    Rect prev[3];
    Rect dirty[3];
    int ndirty;
    u32 pixels;
    double t_shade, t_restore, t_shadow, t_refl, t_ball;   /* cumulatief (s) */
} Anim;

extern double (*anim_clock)(void);

int  anim_init(Anim *a, int W, int H, int R, void (*progress)(int pct));
void anim_free(Anim *a);
void anim_step(Anim *a, float dt);
void anim_render(Anim *a);
#endif
