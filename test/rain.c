/* the rain by itself, over the knob's whole way: how loud, and how much of it is hiss */
#define main host_main
#include "host.c"
#undef main
#include <math.h>
int main(void)
{
    static const int R[7] = {0, 20, 40, 64, 90, 110, 127}; int q, i, n;
    for (q = 0; q < 7; q++) {
        double all = 0, lo = 0, hi = 0, l1 = 0, h1 = 0; memset(rl, 0, sizeof rl); S.rain = R[q] << 8; S.thunder = S.fly = 0; vg[5] = 0;
        for (i = 0; i < 6 * 44100 / BLK; i++) { memset(busl, 0, sizeof busl); memset(busr, 0, sizeof busr); weather(); if (i < 40) continue;
            for (n = 0; n < BLK; n++) { double x = busl[n]; l1 += (x - l1) * .0688; h1 += (x - h1) * .3480; all += x * x; lo += l1 * l1; hi += (x - h1) * (x - h1); } }
        printf("RAIN %3d: %6.1f dB   under 500 Hz %3.0f %%   over 3 kHz %3.0f %%\n", R[q], 10 * log10(all / (5.9 * 44100) + 1) - 90.3, 100 * lo / all, 100 * hi / all);
    }
    return 0;
}
