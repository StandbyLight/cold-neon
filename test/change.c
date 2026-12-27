/* An effect that is on is changed: from light to full strength and back, all twelve, while it is held. And notes that are struck twice in the same moment, with every sound. No edge in either.
 *   gcc -O2 -w -fwrapv -o build/change test/change.c -lm && ./build/change     "0 wrong" */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../web/aft_web.c"
static i16 o[BLK * 2]; static double h[2][2], u[2], most; static u32 where, t_;
static void tick_(u32 n, u32 look)
{
    u32 i, k, c; for (k = 0; k < n; k++, t_++) { box_block(o); for (i = 0; i < BLK; i++) for (c = 0; c < 2; c++) { const double x = o[i * 2 + c], d = fabs(x - 2 * h[c][0] + h[c][1]), r = d / (u[c] + 60); if (look && r > most) most = r, where = t_; h[c][1] = h[c][0]; h[c][0] = x; u[c] += (d - u[c]) / 400; } }
}
int main(void)
{
    u32 e, s, k, bad = 0, r;
    for (e = 0; e < 12; e++) {
        double held = 0, turned = 0;
        for (s = 1; s < 5; s++) for (r = 0; r < 2; r++) {           /* r 0: held only, for comparison; 1: with the other strength added and taken away, four times */
            web_dm_seed(s * 7919u); web_boot(); tick_(CTL * 20, 0); box_buttons(1u << B_HOME); tick_(CTL / 5, 0); box_keys(1u << e); tick_(CTL * 2, 0); most = 0;
            for (k = 0; k < 4; k++) { if (r) box_keys(1u << e | 1u << (e + 12)); tick_(CTL * 7 / 10, 1); if (r) box_keys(1u << e); tick_(CTL * 7 / 10, 1); }
            if (r) { if (most > turned) turned = most; } else if (most > held) held = most;
        }
        const double lim = e == P_LINE || e == P_UP ? 3 : 1.7; if (turned > held * lim + 1) bad++, printf("  FAIL %s from light to full: an edge, %.1f beside %.1f\n", PNAME[e], turned, held); else printf("  ok   %s: %.1f, held %.1f\n", PNAME[e], turned, held);
    }
    for (e = 0; e < 8; e++) {
        double one = 0, two = 0;
        for (s = 1; s < 5; s++) for (r = 0; r < 2; r++) {           /* 0: struck again; 1: twice in one block, while it rings */
            web_dm_seed(s * 104729u); web_boot(); for (k = 0; k < e; k++) web_enc(1, 1); tick_(CTL * 18, 0); most = 0;
            for (k = 0; k < 8; k++) { const u32 m = 0x1210u << (k & 3u); box_keys(m); if (r) box_keys(0), box_keys(m); tick_(CTL / 9, 1); box_keys(0); tick_(4, 1); box_keys(m); if (r) box_keys(0), box_keys(m); tick_(CTL / 5, 1); box_keys(0); tick_(CTL / 20, 1); }
            if (r) { if (most > two) two = most; } else if (most > one) one = most;
        }
        if (two > one * 1.7 + 1) bad++, printf("  FAIL %s struck twice at once: an edge, %.1f beside %.1f\n", INST[e], two, one); else printf("  ok   %s: %.1f, once %.1f\n", INST[e], two, one);
    }
    printf("changed while it is on: %u wrong\n", bad); return bad != 0;
}
