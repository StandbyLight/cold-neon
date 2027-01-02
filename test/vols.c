/* each of the eight volumes, OFF against 100, in the same music: what goes away */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../web/aft_web.c"
int main(int c, char **v)
{
    static i16 ref[CTL * 60][BLK * 2]; static const char *const N[8] = {"chords", "tune", "bass", "you", "rain", "city", "glass", "passing"}; int off = atoi(v[1]); u32 b, i; FILE *f = fopen("build/vref.raw", off < 0 ? "wb" : "rb"); double d = 0, a = 0;
    if (off >= 0) fread(ref, 1, sizeof ref, f);
    web_dm_seed(4); web_boot(); if (off >= 0) vol_set(off, -100), vg[off] = 0;
    for (b = 0; b < CTL * 60; b++) {
        S.vol = 14848; S.rain = 80 << 8; if (b == CTL * 5) S.thunder = CTL * 7; if (b == CTL * 14) { S.fly = CTL * 9; S.flyp = 1; } if (b == CTL * 26) keys_now(0x1000); if (b == CTL * 30) keys_now(0);
        score_block(); snd_block(blk); if (off < 0) fwrite(blk, 4, BLK, f); else for (i = 0; i < BLK * 2; i++) { double e = blk[i] - ref[b][i]; d += e * e; a += (double)ref[b][i] * ref[b][i]; }
    }
    if (off >= 0) printf("%s off takes away %.1f dB of %.1f; ", N[off], 10 * log10(d / (CTL * 60. * BLK * 2) / 1073741824. + 1e-12), 10 * log10(a / (CTL * 60. * BLK * 2) / 1073741824.));
    return 0;
}
