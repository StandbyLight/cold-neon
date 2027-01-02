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
    for (e = 0; e < 8; e++) {                                         /* CHORD SOUND is heard at once: beside the next chord brought by hand, which is as much of a change. One click, and seven as fast as they come */
        double next = 0, one = 0, fast = 0;
        for (s = 1; s < 5; s++) for (r = 0; r < 3; r++) {
            web_dm_seed(s * 7919u); web_boot(); vol_set(4, -100); move_to(e, 100); tick_(CTL * 12, 0); most = 0;
            for (k = 0; k < 10; k++) { u32 q; if (!r) next_chord(500); else if (r == 1) s_turn(S_PADS, 1); else for (q = 0; q < 7; q++) { s_turn(S_PADS, 1); tick_(4, 1); } vol_set(4, -100); tick_(CTL * 9 / 10, 1); }
            if (!r) { if (most > next) next = most; } else if (r == 1) { if (most > one) one = most; } else if (most > fast) fast = most;
        }
        if (one > next * 1.7 + 1 || fast > next * 1.7 + 1) bad++, printf("  FAIL CHORD SOUND in %s: an edge, %.1f and %.1f beside %.1f\n", MV[e].name, one, fast, next); else printf("  ok   CHORD SOUND in %s: %.1f, fast %.1f, a chord by hand %.1f\n", MV[e].name, one, fast, next);
    }
    for (e = 0; e < 8; e++) {                                         /* every chord on an instrument of its own, beside all of them on the song's: brought by hand, by the lowest keys as fast as they come, and by themselves. No edge, and no hole */
        double m[2][3] = {{0}}, low[2] = {1e9, 1e9}, sum[2] = {0};
        for (s = 1; s < 4; s++) for (r = 0; r < 2; r++) {
            u32 q, w; web_dm_seed(s * 7919u); web_boot(); vol_set(4, -100); move_to(e, 100); tick_(CTL * 3, 0); own_on(1); if (r) for (k = 0; k < 4; k++) own.o[k].s = (u8)(1 + (k + s) % (PADS - 1)); own_set(); tick_(CTL * 9, 0);
            for (w = 0; w < 3; w++) { most = 0; for (k = 0; k < (w == 1 ? 24 : 8); k++) { vol_set(4, -100); if (w == 0) next_chord(500), tick_(CTL * 9 / 10, 1); else if (w == 1) box_keys(1u << (k * 3 % 4)), tick_(CTL / 9, 1); else { double lo = 1e9; next_chord(3000); for (q = 0; q < 40; q++) { double en = 0; u32 b, i; for (b = 0; b < CTL / 10; b++) { tick_(1, 1); for (i = 0; i < V_LEAD; i++) if (vv[i].on) en += (double)vv[i].e / (1 << 20); } en /= CTL / 10; sum[r] += en; if (en < lo) lo = en; } if (lo < low[r]) low[r] = lo; } } box_keys(0); if (most > m[r][w]) m[r][w] = most; }
        }
        { u32 w, f = 0; for (w = 0; w < 3; w++) f |= m[1][w] > m[0][w] * 1.7 + 1; bad += f; printf("  %s own instruments in %s: by hand %.1f (%.1f), fast %.1f (%.1f), by themselves %.1f (%.1f); voices at the lowest %.2f (%.2f), on average %.2f (%.2f)\n", f ? "FAIL" : "ok  ", MV[e].name, m[1][0], m[0][0], m[1][1], m[0][1], m[1][2], m[0][2], low[1], low[0], sum[1] / 960, sum[0] / 960); }
    }
    printf("changed while it is on: %u wrong\n", bad); return bad != 0;
}
