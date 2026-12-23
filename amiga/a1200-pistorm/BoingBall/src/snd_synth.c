/* snd_synth.c - synthese van het "boing"-geluid (platformonafhankelijk) */
#include <math.h>

void boing_synth(signed char *s, int LEN, int RATE)
{
    int i;
    float ph1 = 0, ph2 = 0, ph3 = 0, n = 0, lp = 0;
    unsigned int r = 0x5eed;
    static float buf[16000];
    float peak = 0;
    for (i = 0; i < LEN; i++) {
        float t = (float)i / RATE;
        float f = 58.0f + 92.0f * expf(-t * 22.0f);           /* toonhoogte zakt snel */
        float e1 = expf(-t * 7.5f), e2 = expf(-t * 16.0f), e3 = expf(-t * 30.0f);
        float v;
        ph1 += 6.2831853f * f / RATE;
        ph2 += 6.2831853f * f * 2.31f / RATE;
        ph3 += 6.2831853f * f * 4.07f / RATE;
        r = r * 1103515245u + 12345u;
        n = ((r >> 16) & 0x7fff) / 16384.0f - 1.0f;
        lp += (n - lp) * 0.25f;                               /* gefilterde ruis = aanslag */
        v = sinf(ph1) * e1 * (1.0f + 0.12f * sinf(t * 75.0f))
          + 0.45f * sinf(ph2) * e2 + 0.18f * sinf(ph3) * e3
          + 1.3f * lp * expf(-t * 160.0f);
        if (i < 24) v *= i / 24.0f;                           /* geen klik */
        buf[i] = v;
        if (fabsf(v) > peak) peak = fabsf(v);
    }
    for (i = 0; i < LEN; i++) {
        float v = buf[i] / peak * 124.0f;
        if (i > LEN - 200) v *= (LEN - i) / 200.0f;
        s[i] = (signed char)(int)v;
    }
}

