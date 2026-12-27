/* each song by itself, two minutes: how loud, how bright, how much moves, and how unlike the others? And the eight sounds of the keys: how loud beside each other?   songs [DIR] also writes them, raw */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../web/aft_web.c"
#define BN 9
int main(int c, char **v)
{
    double sp[MOVES][BN + 2] = {{0}}; u32 m, k, b, i, bad = 0; i16 o[BLK * 2];
    for (m = 0; m < MOVES; m++) {
        double e = 0, f[BN] = {0}, z[BN * 2] = {0}, pk = 0, env = 0, on = 0, e1 = 0; u32 n = 0; FILE *q = 0; if (c > 1) { char t[200]; snprintf(t, 200, "%s/song%u.raw", v[1], m); q = fopen(t, "wb"); }
        web_dm_seed(41); web_boot(); for (b = 0; b < CTL; b++) box_block(o); move_to(m, 2600);
        for (b = 0; b < CTL * 85; b++) { box_block(o); if (M.mv != m) { move_to(m, 2600); } if (q) fwrite(o, 4, BLK, q); if (b < CTL * 5) continue;
            for (i = 0; i < BLK; i++) { double x = (o[i * 2] + o[i * 2 + 1]) / 2.; const double x0 = x; if (fabs(o[i * 2]) > pk) pk = fabs(o[i * 2]); e += x * x; e1 += x * x; for (k = BN; k--;) { const double a = 1 - exp(-6.2832 * 60 * pow(2, k) / 44100); z[k] += (x - z[k]) * a; f[k] += (x - z[k]) * (x - z[k]); x = z[k]; } (void)x0; n++; }
            if (b % 18 == 0) { const double l = 10 * log10(e1 / BLK / 18 + 1); if (l > env + 1.2) on++; env = l; e1 = 0; } }
        if (q) fclose(q);
        for (k = 0; k < BN; k++) sp[m][k] = 10 * log10(f[k] / e + 1e-6); sp[m][BN] = on / 8; sp[m][BN + 1] = 10 * log10(e / n) - 90.3;
        printf("%-15s %6.1f dB, peak %5.0f, onsets %4.1f a 10 s;", MV[m].name, sp[m][BN + 1], pk, on / 8); for (k = 0; k < BN; k++) printf(" %5.1f", sp[m][k]); puts(""); if (pk > 32000) bad++;
    }
    printf("how unlike (dB between their colours):\n"); for (m = 0; m < MOVES; m++) { printf("%-15s", MV[m].name); for (b = 0; b < m; b++) { double d = 0; for (k = 0; k < BN; k++) d += pow(fmax(sp[m][k], -40) - fmax(sp[b][k], -40), 2); d = sqrt(d / BN); printf(" %4.1f", d); } puts(""); }
    { double lo = 99, hi = -99; for (m = 0; m < MOVES; m++) { if (sp[m][BN + 1] < lo) lo = sp[m][BN + 1]; if (sp[m][BN + 1] > hi) hi = sp[m][BN + 1]; } printf("softest to loudest: %.1f dB\n", hi - lo); if (hi - lo > 6) bad++; }
    for (m = 0; m < INSTS; m++) { printf("%-10s", INST[m]); for (k = 0; k < 4; k++) { double e = 0, pk = 0; web_dm_seed(5); web_boot(); for (b = 0; b < CTL; b++) box_block(o); for (i = 0; i < NV; i++) vv[i].on = 0; M.inst = (u8)m; memset(busl, 0, sizeof busl);
            M.oct = (i8)(k / 2 - (k == 0)); key_voice(V_KEY, 13, k < 3 ? 48 + 12 * k : 81); for (b = 0; b < CTL * 3 / 2; b++) { memset(busl, 0, sizeof busl); memset(busr, 0, sizeof busr); memset(ensl, 0, sizeof ensl); memset(ensr, 0, sizeof ensr); v_run(&vv[V_KEY], V_KEY); for (i = 0; i < BLK; i++) { const double x = busl[i] + ensl[i]; e += x * x; if (fabs(x) > pk) pk = fabs(x); } }
            printf("  %5.1f dB (peak %5.0f)", 10 * log10(e / (CTL * 1.5 * BLK) + 1) - 90.3, pk); } puts("     at C3, C4, C5, A5"); }
    printf("songs: %u wrong\n", bad); return bad != 0;
}
