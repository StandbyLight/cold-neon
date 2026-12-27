#include <stdio.h>
#include <time.h>
#include "../web/aft_web.c"
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
int main(void)
{
    double a = 0, v = 0, e = 0, w = 0, h = 0, sc = 0, pi = 0, t; u32 b, k, vc = 0, np = 0; int n;
    web_dm_seed(5); web_boot();
    for (b = 0; b < CTL * 60; b++) {
        S.vol = 14848; t = now(); score_block(); sc += now() - t;
        for (n = 0; n < BLK; n++) busl[n] = busr[n] = ensl[n] = ensr[n] = sndl[n] = sndr[n] = 0;
        t = now(); for (k = 0; k < NV; k++) { vc += vv[k].on; v_run(&vv[k], k); } v += now() - t;
        t = now(); ensemble(); e += now() - t; t = now(); weather(); w += now() - t; t = now(); hall(); h += now() - t;
        if (b % 43 == 0) { t = now(); picture(); pi += now() - t; np++; }
    }
    a = v + e + w + h + sc;
    printf("a minute: sound %.0f ms (voices %.0f, %.1f of them; ensemble %.0f; weather %.0f; hall %.0f; score %.0f), pictures %.0f ms (%u, %.3f each)\n", a, v, vc / (double)b, e, w, h, sc, pi, np, pi / np);
    return 0;
}
