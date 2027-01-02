/* each player by itself: how loud is it? (dry and in the hall) */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../web/aft_web.c"
int main(void)
{
    static const char *N[8] = {"chords", "tune", "bass", "glass", "keys: brass", "keys: glass", "keys: hum", "rain, knob at 0"}; int w;
    for (w = 0; w < 9; w++) {
        double s = 0, best = 0, c = 0, win = 0, pk = 0; u32 b, k, n = 0;
        memset(&M, 0, sizeof M); memset(vv, 0, sizeof vv); memset(&S, 0, sizeof S); memset(hb, 0, sizeof hb); memset(ecl, 0, sizeof ecl); memset(ecr, 0, sizeof ecr); memset(hlp, 0, sizeof hlp); memset(ap, 0, sizeof ap);
        kn[4] = w == 8 ? 127 : 0; web_dm_seed(77); web_boot(); M.inst = (u8)(w >= 4 && w < 7 ? w - 4 : 0);
        for (b = 0; b < CTL * 200; b++) {
            i32 q;
            if (w >= 4 && w < 7) { if (b % (CTL * 6) == CTL * 5) web_keys(1u << 14); if (b % (CTL * 6) == 0) web_keys(0); }
            for (k = 0; k < NV; k++) { u32 who = k < V_LEAD ? 0 : k == V_LEAD ? 1 : k == V_BASS ? 2 : k < V_KEY ? 3 : 4; if (who != (u32)(w >= 4 && w < 7 ? 4 : w)) vv[k].lev = 0; }
            vol_set(5, -100), vg[5] = 0; if (w < 7) { static i32 z; z = S.rain; (void)z; rh[0].p = rh[1].p = 0; rl[0] = rl[1] = 0; }
            tick();
            for (q = 0; q < BLK * 2; q++) { double x = blk[q] / 32768.; win += x * x; if (fabs(x) > pk) pk = fabs(x); }
            if (++n == CTL / 2) { win /= n * BLK * 2; if (win > 1e-7) s += win, c++; if (win > best) best = win; win = 0; n = 0; }
        }
        printf("%-18s when it sounds %.1f dB, its loudest half second %.1f, peak %.2f\n", w == 8 ? "rain, knob full" : N[w], 10 * log10(s / (c + 1e-9) + 1e-12), 10 * log10(best + 1e-12), pk);
    }
    return 0;
}
