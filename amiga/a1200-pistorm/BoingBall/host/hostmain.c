/* hostmain.c - ALLEEN voor ontwikkeling op de Pi: rendert frames van dezelfde kern als de Amiga-versie
 * naar PPM, en controleert de dirty-rectangle-logica tegen een volledige referentie-render. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../src/anim.h"

void *mem_alloc(u32 n) { return calloc(1, n); }
void mem_free(void *p) { free(p); }

static void ppm(const char *f, Img *im)
{
    FILE *o = fopen(f, "wb");
    int i;
    fprintf(o, "P6 %d %d 255\n", im->w, im->h);
    for (i = 0; i < im->w * im->h; i++) {
        u32 p = im->px[i];
        fputc(p >> 16 & 255, o); fputc(p >> 8 & 255, o); fputc(p & 255, o);
    }
    fclose(o);
}

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }

int main(int argc, char **argv)
{
    int W = argc > 1 ? atoi(argv[1]) : 1920, H = argc > 2 ? atoi(argv[2]) : 1080;
    int frames = argc > 3 ? atoi(argv[3]) : 0, every = argc > 4 ? atoi(argv[4]) : 1, f, mism = 0;
    const char *dir = argc > 5 ? argv[5] : ".";
    static Anim a, ref;
    char fn[512];
    double t0 = now();
    anim_clock = now;
    if (!anim_init(&a, W, H, 0, 0)) { puts("init FAIL"); return 1; }
    printf("init %dx%d %.2fs R=%.0f D=%d\n", W, H, now() - t0, a.R, a.ball.D);
    snprintf(fn, sizeof fn, "%s/bg.ppm", dir); ppm(fn, &a.bg);
    for (f = 0; f < frames; f++) {
        anim_step(&a, 1.0f / 60);
        anim_render(&a);
        if (f % every == 0) {
            snprintf(fn, sizeof fn, "%s/f%04d.ppm", dir, f / every);
            ppm(fn, &a.work);
        }
        if (a.events) printf("frame %d event %d x=%.0f y=%.0f\n", f, a.events, a.x, a.y);
    }
    if (frames) printf("host per frame: shade %.3f restore %.3f shadow %.3f refl %.3f ball %.3f ms\n",
        a.t_shade / frames * 1e3, a.t_restore / frames * 1e3, a.t_shadow / frames * 1e3, a.t_refl / frames * 1e3, a.t_ball / frames * 1e3);
    /* referentie: verse buffer met alleen de laatste toestand; moet identiek zijn aan de dirty-rect-buffer */
    if (frames) {
        Img chk; int i;
        chk.w = W; chk.h = H; chk.px = malloc((size_t)W * H * 4);
        memcpy(chk.px, a.bg.px, (size_t)W * H * 4);
        { Img save = a.work; a.work = chk; a.first = 1; a.freeze_light = 1; anim_render(&a); chk = a.work; a.work = save; }
        for (i = 0; i < W * H; i++) if (chk.px[i] != a.work.px[i]) mism++;
        printf("dirty-rect controle: %d afwijkende pixels\n", mism);
    }
    (void)ref;
    return mism ? 2 : 0;
}
