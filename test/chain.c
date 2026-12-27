/* Is a pair of punches what the one does, done to what the other does? The music before power() is written down; then both at once, against one after the other.
 *   chain    a table: stutter's period and pitch, level, and how alike the spectra over time are (1 = the same) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../web/aft_web.c"
#define SEC 4
#define NB (CTL * SEC)
static i32 (*src)[BLK * 2], (*A)[BLK * 2], (*B)[BLK * 2], (*C)[BLK * 2], (*D)[BLK * 2];
static u8 clean[sizeof pw];
static void through(u32 keys, i32 (*in)[BLK * 2], i32 (*out)[BLK * 2])
{
    i32 b, n; memcpy(&pw, clean, sizeof pw); memset(pwl, 0, sizeof pwl); memset(pwr, 0, sizeof pwr); memset(pbl, 0, sizeof pbl); memset(pbr, 0, sizeof pbr); memset(pcl, 0, sizeof pcl); memset(pcr, 0, sizeof pcr); S.out = 0;
    for (b = 0; b < NB; b++) {
        if (b == CTL) punch(keys);
        for (n = 0; n < BLK; n++) busl[n] = in[b][n * 2], busr[n] = in[b][n * 2 + 1];
        { const u32 want = pw_down(); pw.now++; tape(want); tone(want); }
        for (n = 0; n < BLK; n++) out[b][n * 2] = busl[n], out[b][n * 2 + 1] = busr[n];
    }
}
#define FR 40
static double E[2][400][24];
static void bands(i32 (*x)[BLK * 2], double (*e)[24])       /* 24 bands, forty pictures a second */
{
    int k, i, f = 0; memset(e, 0, sizeof(double) * 400 * 24);
    for (k = 0; k < 24; k++) { double w = 2 * M_PI * 70 * pow(2, k / 3.) / 44100, r = 1 - w / 9, a1 = 2 * r * cos(w), a2 = -r * r, y1 = 0, y2 = 0, s = 0; const i32 *p = x[0]; f = 0;
        for (i = 0; i < NB * BLK; i++) { double y = p[i * 2] * (1 - r) + a1 * y1 + a2 * y2; y2 = y1; y1 = y; s += y * y; if (i % (44100 / FR) == 44100 / FR - 1) { if (f < 400) e[f++][k] = sqrt(s / (44100 / FR)); s = 0; } } }
}
static double like(void)       /* of the loudness in the bands, after the first tenth of a second */
{
    double ab = 0, aa = 0, bb = 0; int f, k; for (f = FR * 13 / 10; f < FR * SEC - 2; f++) for (k = 0; k < 24; k++) { double a = E[0][f][k], b = E[1][f][k]; ab += a * b; aa += a * a; bb += b * b; } return ab / sqrt(aa * bb + 1e-9);
}
static double lev(i32 (*x)[BLK * 2]) { double s = 0; int b, n; for (b = CTL * 13 / 10; b < CTL * 3; b++) for (n = 0; n < BLK * 2; n++) s += (double)x[b][n] * x[b][n]; return sqrt(s) + 1; }
int main(int c, char **v)
{
    i32 b, n, x, y, bad = 0, h; static i16 o[BLK * 2]; const int hard = c > 1 ? atoi(v[1]) : 0; src = calloc(NB, sizeof *src); A = calloc(NB, sizeof *A); B = calloc(NB, sizeof *B); C = calloc(NB, sizeof *C); D = calloc(NB, sizeof *D);
    web_dm_seed(c > 2 ? atoi(v[2]) : 7); web_boot(); for (b = 0; b < CTL * 30; b++) box_block(o); memcpy(clean, &pw, sizeof pw); (void)h;
    for (b = 0; b < NB; b++) { box_block(o); for (n = 0; n < BLK * 2; n++) src[b][n] = o[n]; }
    if (c > 3) { double ph = 0, e = 0, f = 440; u32 r = 5; int t = 0; for (b = 0; b < NB; b++) for (n = 0; n < BLK; n++) { if (--t <= 0) { r = r * 1103515245u + 12345u; t = 2600 + (r >> 16) % 5200; f = 220 * pow(2, ((r >> 8) % 25) / 12.); e = 14000; } ph += 2 * M_PI * f / 44100; e *= .9994; src[b][n * 2] = src[b][n * 2 + 1] = (i32)(e * (sin(ph) + .3 * sin(3 * ph))); } }      /* plucked notes: the pads hide what a stutter does */
    printf("%-8s", hard ? "hard" : "gently"); for (y = 0; y < 11; y++) printf("%8s", PSHORT[y]); printf("\n");
    for (x = 0; x < 11; x++) { printf("%-8s", PSHORT[x]); for (y = 0; y < 11; y++) {
        const u32 off = hard ? 12 : 0; double l, l2, dl; if (y <= x) { printf("%8s", y == x ? "-" : ""); continue; }
        through(1u << (x + off), src, A); through(1u << (y + off), A, C); through(1u << (y + off), src, B); through(1u << (x + off), B, D); { u32 m = 1u << (x + off) | 1u << (y + off); i32 (*Z)[BLK * 2] = calloc(NB, sizeof *Z); through(m, src, Z);
        bands(Z, E[0]); bands(C, E[1]); l = like(); bands(D, E[1]); l2 = like(); if (l2 > l) l = l2; dl = 20 * log10(lev(Z) / lev(src)); if (l < .9) bad++; printf("%5.2f%3.0f", l, dl); free(Z); }
    } printf("\n"); }
    printf("pairs that are not one after the other: %d of 55\n", bad); return 0;
}
