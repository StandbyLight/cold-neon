/* renders to a file: host SECONDS SEED out.raw [script]; script: t:cmd:arg,...  cmd k (keys mask hex) b (buttons hex) e (enc role*100+n) s (shot, file) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../web/aft_web.c"
static void shot(const char *f) { FILE *o = fopen(f, "wb"); int i; fprintf(o, "P6 240 240 255\n"); for (i = 0; i < 57600; i++) { u16 v = (u16)(fb[i] >> 8 | fb[i] << 8); unsigned char c[3] = {(unsigned char)((v >> 11) * 255 / 31), (unsigned char)((v >> 5 & 63) * 255 / 63), (unsigned char)((v & 31) * 255 / 31)}; fwrite(c, 1, 3, o); } fclose(o); }
int main(int c, char **v)
{
    double T = atof(v[1]); FILE *o = strcmp(v[3], "-") ? fopen(v[3], "wb") : 0; char *s = c > 4 ? strdup(v[4]) : 0, *p = s ? strtok(s, ",") : 0; uint64_t n = 0, sb = 0, fr = 0; u32 d0 = 0, mx = 0;
    web_dm_seed((u32)atoi(v[2])); web_boot();
    while (n < (uint64_t)(T * 44100)) {
        i16 q[BLK * 2]; int i;
        while (p && atof(p) * 44100 <= (double)n) { char *a = strchr(p, ':') + 1, *b = strchr(a, ':') + 1; if (*a == 'k') web_keys((u32)strtoul(b, 0, 16)); if (*a == 'b') web_buttons((u32)strtoul(b, 0, 16)); if (*a == 'e') { int z = atoi(b), r = z / 100, m = z % 100 - 50, w; for (w = 0; w < abs(m); w++) web_enc((u32)r, m < 0 ? -1 : 1); } if (*a == 's') shot(b); p = strtok(0, ","); }
        web_render(BLK); for (i = 0; i < BLK; i++) { q[i * 2] = (i16)(ol_[i] * 32768.f); q[i * 2 + 1] = (i16)(or_x[i] * 32768.f); }
        if (o) fwrite(q, 4, BLK, o); n += BLK; if (draws != d0) { d0 = draws; fr++; sb += sent; if (sent > mx) mx = sent; }
    }
    fprintf(stderr, "%.0f s: %.1f pictures a second, %.0f bytes each (most %u)\n", T, fr / T, (double)sb / fr, mx); return 0;
}
