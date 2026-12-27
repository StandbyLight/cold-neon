#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../web/aft_web.c"
static i32 ad(i32 x) { return x < 0 ? -x : x; }
static i32 stepmax(const i32 *b, i32 *p) { i32 n, m = 0; for (n = 0; n < BLK; n++) { i32 d = b[n] - 2 * p[1] + p[0]; if (ad(d) > m) m = ad(d); p[0] = p[1]; p[1] = b[n]; } return m; }
int main(void)
{
    u32 b, k; i32 n; static i32 pv[NV][2], pe[2], pw[2], ph_[2], po[2], pes[2];
    web_dm_seed(1); web_boot();
    for (b = 0; b < CTL * 100; b++) {
        i32 m[NV], e, w, h, es; static i32 t0[BLK], t1[BLK];
        S.vol = 14848; score_block();
        for (n = 0; n < BLK; n++) busl[n] = busr[n] = ensl[n] = ensr[n] = sndl[n] = sndr[n] = 0;
        S.wowt++; S.wow = ((sinq((u32)S.wowt * 5100000u) * 2 >> 13) + (sinq((u32)S.wowt * 1330000u) * 3 >> 11));
        for (k = 0; k < NV; k++) { for (n = 0; n < BLK; n++) t0[n] = sndr[n]; v_run(&vv[k], k); for (n = 0; n < BLK; n++) t1[n] = sndr[n] - t0[n]; m[k] = stepmax(t1, pv[k]); }
        es = stepmax(ensr, pes); for (n = 0; n < BLK; n++) t0[n] = busr[n]; ensemble(); for (n = 0; n < BLK; n++) t1[n] = busr[n] - t0[n]; e = stepmax(t1, pe);
        for (n = 0; n < BLK; n++) t0[n] = busr[n]; weather(); for (n = 0; n < BLK; n++) t1[n] = busr[n] - t0[n]; w = stepmax(t1, pw);
        for (n = 0; n < BLK; n++) t0[n] = busr[n]; hall(); for (n = 0; n < BLK; n++) t1[n] = busr[n] - t0[n]; h = stepmax(t1, ph_);
        n = stepmax(busr, po);
        if (n > 2300) { printf("%.3f s all %d ens-in %d ensemble %d weather %d hall %d |", b / (double)CTL, n, es, e, w, h); for (k = 0; k < NV; k++) if (m[k] > 300) printf(" v%u kind %d age %d e %d: %d", k, vv[k].kind, vv[k].age, vv[k].e, m[k]); puts(""); }
    }
    return 0;
}
