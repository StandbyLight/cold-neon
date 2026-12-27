/* pressure on a held key, for each sound: how much louder, how much brighter, does it click; off: nothing; by MIDI, a key's own and that of all; the keys that can't be felt go along */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../web/aft_web.c"
static u32 bad; static void ck(u32 ok, const char *w) { if (!ok) { bad++; printf("  FAIL %s\n", w); } }
static void only(u32 i) { u32 j; box_keys(0); box_midi(0xB0, 123, 0); for (j = 0; j < 27; j++) bx.prs[j] = 0; web_dm_seed(5); web_boot(); M.inst = (u8)i; q_put(Q_VOL, 0); q_put(Q_VOL + 1, 0); q_put(Q_VOL + 2, 0); { u32 k; for (k = 4; k < 8; k++) q_put(Q_VOL + k, 0); } { u32 b; for (b = 0; b < CTL * 3; b++) box_block(blk); } }
static double run(double secs, double *bright, double *sharp)
{
    static double a1, a2, a3; double e = 0, h = 0, m = 0; u32 b, i, n = (u32)(secs * CTL); for (b = 0; b < n; b++) { box_block(blk); for (i = 0; i < BLK; i++) { const double x = blk[i * 2], y = x - 3 * a1 + 3 * a2 - a3; e += x * x; h += (x - a1) * (x - a1); a3 = a2; a2 = a1; a1 = x; if (b && fabs(y) > m) m = fabs(y); } }
    if (bright) *bright = sqrt(h / (e + 1)); if (sharp) *sharp = m; return sqrt(e / n / BLK);
}
static i32 lean_(void) { u32 k; i32 m = 0; for (k = V_KEY; k < NV; k++) if (vv[k].on && vv[k].lean > m) m = vv[k].lean; return m; }
int main(void)
{
    u32 i; for (i = 0; i < INSTS; i++) {
        double q[2], b[2], s[2], z; u32 w; for (w = 0; w < 2; w++) { only(i); box_keys(1u << 7); run(1.2, 0, &s[w]); bx.prs[7] = w ? 127 : 0; run(1, 0, &z); if (z > s[w]) s[w] = z; q[w] = run(1.5, &b[w], &z); if (z > s[w]) s[w] = z; bx.prs[7] = 0; run(.2, 0, &z); box_keys(0); run(1, 0, &z); if (z > s[w]) s[w] = z; }
        printf("%-15s pressed: %+5.1f dB, brighter by %3.0f %%, sharpest edge %4.0f, without %4.0f\n", INST[i], 20 * log10(q[1] / q[0]), (b[1] / b[0] - 1) * 100, s[1], s[0]); ck(q[1] > q[0] * 1.3 && q[1] < q[0] * (DIES(i) ? 5.5 : 3.2), "louder, not by too much (what dies away lasts longer)"); ck(s[1] < s[0] * 3 + 60, "no click");
    }
    only(0); q_put(Q_LEAN, 0); box_keys(1u << 7); bx.prs[7] = 127; run(1, 0, 0); ck(!lean_(), "off: nothing");
    only(0); box_midi(0x90, 60, 90); box_midi(0xD0, 100, 0); run(2, 0, 0); ck(lean_() > 24000, "all of them, by MIDI"); box_midi(0x80, 60, 0); ck(!bx.mpr[7], "let go: forgotten");
    only(0); box_midi(0x90, 60, 90); box_midi(0x90, 64, 90); box_midi(0xA0, 64, 100); run(2, 0, 0); ck(!bx.mpr[7] && bx.mpr[11] == 100 && lean_() > 24000, "one key's own, by MIDI"); ck(pressed() == 78, "the page says so");
    only(0); box_midi(0x9F, 36 + 7, 90); box_midi(0xDF, 100, 0); run(2, 0, 0); ck(lean_() > 24000, "as at the box");
    only(0); box_keys(1u << 7 | 1u << 24); bx.prs[7] = 110; run(2, 0, 0); { u32 k, n = 0; for (k = V_KEY; k < NV; k++) n += vv[k].on && vv[k].lean > 25000; ck(n == 2, "one that can't be felt goes along"); }
    only(0); box_midi(0xA0, 60, 100); box_midi(0xAF, 5, 100); box_midi(0xAF, 127, 100); box_midi(0xD0, 100, 0); { u32 k, n = 0; for (k = 0; k < 27; k++) n += bx.mpr[k]; ck(!n, "nobody plays: nothing"); }
    printf("%u wrong\n", bad); return bad != 0;
}
