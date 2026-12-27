/* when time is short an old note ends within the new one (src/snd.c, v_leave): does it click more than it does with a voice of its own, and what does it save?   tight EVENING SECONDS */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../web/aft_web.c"
static u32 z; static u32 r_(u32 n) { z ^= z << 13; z ^= z >> 17; z ^= z << 5; return z % n; }
static int up_(const void *a, const void *b) { const double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }
int main(int c, char **v)
{
    const u32 e = (u32)atoi(v[1]), n = CTL * (u32)atoi(v[2]); u32 w, b, i, k; static double d[2][400000]; double vo[2] = {0, 0}; u32 most[2] = {0, 0};
    for (w = 0; w < 1; w++) {
        u32 keys = 0; double a1 = 0, a2 = 0, a3 = 0; const u32 t = c > 3; z = e * 2654435761u + 7u; web_dm_seed(e + 1u); web_boot(); M.inst = (u8)(e % INSTS);
        for (b = 0; b < n; b++) {
            tight = (u8)t; if (b % (CTL / 5) == 0) { u32 m = 4; keys = 0; while (m--) keys |= 1u << r_(27); box_keys(keys); } if (b % (CTL * 11) == 0) { box_buttons(1u << r_(14)); box_buttons(0); }
            box_block(blk); for (k = i = 0; i < NV + 4; i++) k += vv[i].on != 0; vo[0] += k; if (k > most[0]) most[0] = k;
            { double m = 0; for (i = 0; i < BLK; i++) { const double x = blk[i * 2], y = x - 3 * a1 + 3 * a2 - a3; a3 = a2; a2 = a1; a1 = x; if (fabs(y) > m) m = fabs(y); } d[0][b] = m; }
        }
    }
    qsort(d[0], n, sizeof(double), up_); printf("%s: voices %.2f, at most %u; the third difference: median %.0f, 99 %% %.0f, 99.9 %% %.0f, most %.0f\n", c > 3 ? "tight" : "     ", vo[0] / n, most[0], d[0][n / 2], d[0][n * 99 / 100], d[0][n * 999 / 1000], d[0][n - 1]); return 0;
}
