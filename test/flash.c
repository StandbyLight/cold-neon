/* how often does the whole picture get brighter and darker while HOME is used? (three general flashes in any one second is the usual limit; a flash: a tenth of full light down and up again) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../web/aft_web.c"
static i16 o_[BLK * 2];
static double lum(void) { double s = 0; u32 i; const u16 *p = (const u16 *)web_screen(); for (i = 0; i < 57600; i++) { u32 c = p[i]; s += pow((c >> 11) / 31., 2.2) * .2126 + pow((c >> 5 & 63) / 63., 2.2) * .7152 + pow((c & 31) / 31., 2.2) * .0722; } return s / 57600; }
int main(void)
{
    u32 s, g, worst = 0; double big = 0, top = 0;
    static const u8 P[4][4] = {{50, 50, 50, 50}, {100, 100, 100, 0}, {100, 0, 100, 20}, {60, 100, 0, 0}};
    for (g = 0; g < 2; g++) for (s = 1; s <= 16; s++) {
        double y[700], ext; u32 b, n = 0, k, dir = 0, at[200], na = 0; web_dm_seed(s * 7919u); web_boot(); for (b = 0; b < 4; b++) ui.pwr[b] = P[s & 3][b]; for (b = 0; b < CTL * 20; b++) { box_block(o_); if (b % 35 == 0) picture(); }
        for (b = 0; b < CTL * 14; b++) { if (g) { const u32 every = 40 + s * 37; box_buttons(b % every < every / 2 && b < CTL * 13 ? 1u << B_GLO : 0); } else if (b == 0 || b == CTL * 8) box_buttons(1u << B_HOME); if (b == CTL * 11) box_buttons(0);
            if (!g && b < CTL * 7) { const u32 key = (s * 5 + b / CTL * 7) % 24, every = 60 + s * 17; box_keys(b % every < every * (1 + s % 3) / 4 ? 1u << (s % 4 == 0 ? (s & 8 ? 12 : 0) : key) : 0); } if (!g && b == CTL * 7) box_keys(0), box_buttons(0);      /* the punches, drummed on two to nine times a second; every fourth evening only the tape that stops */
            box_block(o_); if (b % 35 == 0 && n < 700) { picture(); y[n++] = lum(); } }
        for (ext = y[0], k = 1; k < n; k++) { if (y[k] > top) top = y[k]; if (dir == 0 ? y[k] < ext * .8 : y[k] > ext * 1.25) { if (fabs(y[k] - ext) > big) big = fabs(y[k] - ext); at[na++] = k; dir ^= 1; ext = y[k]; } else if (dir ? y[k] < ext : y[k] > ext) ext = y[k]; }
        for (k = 0; k < na; k++) { u32 j, c = 0; for (j = k; j < na && at[j] < at[k] + 20; j++) c++; if (c / 2 > worst) worst = c / 2; }
    }
    printf("while HOME is used, and GLO drummed on: at most %u down-and-ups of a fifth or more in a second; the biggest step is %.3f of full light, the brightest picture %.3f\n", worst, big, top); return 0;
}
