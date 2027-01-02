// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Standby Light
/* the recordings: is every sample the one the plain 4-bit codes give? The codes are made here once more from assets/, and read by the simple loop the box had up to 1.0; against it, rain_next:
 *   from every place of every recording, 40 samples in one go, and every length of a go; over the end and round; every place the city can go on from; and all five readers by turns, for hours
 *      gcc -O1 -g -w -fwrapv -fsanitize=undefined,address -o build/tapes test/tapes.c -lm && ASAN_OPTIONS=detect_leaks=0 build/tapes        (from the project's folder; half a minute) */
#include <stdio.h>
#include <stdlib.h>
#include "../web/aft_web.c"
static u32 bad; static void ck(int ok, const char *s) { if (!ok && bad++ < 20) printf("  FAIL %s\n", s); }
static struct { u8 *c; i32 *p, *ix; u32 n; } T[4];      /* the codes; what each of them starts from, and where it leads (p[k + 1]) */
static void plain(u32 k, const char *f, u32 n)
{
    static u8 b[1 << 20]; FILE *q = fopen(f, "rb"); const u32 all = (u32)fread(b, 1, sizeof b, q); u32 i, j; i32 p = 0, ix = 0; fclose(q);
    for (i = 12; i + 8 < all && memcmp(b + i, "data", 4); ) i += 8 + (b[i + 4] | b[i + 5] << 8 | b[i + 6] << 16); i += 8;
    T[k].n = n; T[k].c = malloc(n); T[k].p = malloc((n + 1) * 4); T[k].ix = malloc((n + 1) * 4); ck((all - i) / 2048 * 1024 == n, "as long as the file");
    for (j = 0; j < n; j++) { i32 e = (i16)(b[i + j * 2] | b[i + j * 2 + 1] << 8) - p, c = e < 0 ? 8 : 0, st = IMA[ix], dq = st >> 3; T[k].p[j] = p; T[k].ix[j] = ix; e = e < 0 ? -e : e;
        if (e >= st) c |= 4, e -= st, dq += st; if (e >= st >> 1) c |= 2, e -= st >> 1, dq += st >> 1; if (e >= st >> 2) c |= 1, dq += st >> 2;
        p = clampi(c & 8 ? p - dq : p + dq, -32768, 32767); ix = clampi(ix + (c & 4 ? (c & 3) * 2 + 2 : -1), 0, 88); T[k].c[j] = (u8)c; }
    T[k].p[n] = p; T[k].ix[n] = ix;
}
/* the loop up to 1.0, sample by sample, with a head every 1024 */
static struct { u32 at; i32 p, ix; } old[5]; static i32 old_t[2]; static u32 old_r, old_on, went[256];
static void old_next(u32 h, i32 *o, i32 n)
{
    const u32 k = h < 2 ? 0 : h < 4 ? 1 : old_on == 1 ? 2 : 3; u32 at = old[h].at; i32 p = old[h].p, ix = old[h].ix, c, st, dq, t = k == 1 ? old_t[h - 2] : 0;
    for (; n; n--) {
        if (h == 4 && !old_on) { *o++ = 0; continue; }
        if (!(at & 1023u)) { if (k == 1 && ((old_r = old_r * 1664525u + 1013904223u) >> 27) == 0) { at = ((old_r >> 8 & 0xFFFFu) * (T[1].n >> 10) >> 16) << 10; t += p - T[1].p[at]; went[at >> 10]++; } p = T[k].p[at]; ix = T[k].ix[at]; }
        c = T[k].c[at]; st = IMA[ix]; dq = st >> 3; if (c & 1) dq += st >> 2; if (c & 2) dq += st >> 1; if (c & 4) dq += st;
        p = clampi(c & 8 ? p - dq : p + dq, -32768, 32767); ix = clampi(ix + (c & 4 ? (c & 3) * 2 + 2 : -1), 0, 88);
        if (++at >= T[k].n) { at = 0; if (h == 4) old_on = 0; }
        c = p; if (t) t -= (t >> 6) + (t > 0), c = clampi(p + t, -32768, 32767); *o++ = c;
    }
    old[h].at = at; old[h].p = p; old[h].ix = ix; if (k == 1) old_t[h - 2] = t;
}
static void same_(u32 h, i32 n, const char *s)
{
    i32 a[256], b[256], k; old_next(h, a, n); rain_next(h, b, n); for (k = 0; k < n; k++) if (a[k] != b[k]) { ck(0, s); break; }
    ck(old[h].at == rh[h].at && old_on == by.on && (h - 2u > 1u || old_t[h - 2] == town_o[h - 2]) && old_r == town_r, s);
}
int main(void)
{
    u32 k, j, i; u32 *bit[4]; u8 *was[4]; u32 x = 1; const u32 off = 0x80000000u;
    web_dm_seed(1); web_boot();
    plain(0, "assets/rain.wav", RAIN_N); plain(1, "assets/city.wav", TOWN_N); plain(2, "assets/car.wav", CAR_N); plain(3, "assets/train.wav", TRAIN_N);
    /* as the box begins */
    for (k = 0; k < 5; k++) old[k].at = rh[k].at, old[k].p = rh[k].p, old[k].ix = rh[k].ix, ck(!rh[k].p && !rh[k].ix, "begins from nothing"); ck(rh[1].at == RAIN_N / 2 && rh[3].at == TOWN_N * 3 / 8, "begins where it did"); old_r = town_r; old_on = by.on = 0;
    for (i = 0; i < 600000000u; ) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; const i32 n = 1 + (x >> 8 & 7u ? (i32)(x >> 16) % 24 : (i32)(x >> 16) % 256); u32 h = x & 3u;
        if (!(x >> 3 & 7u)) { h = 4; if (!old_on) old_on = by.on = (u8)(1 + (x >> 7 & 1u)), old[4].at = rh[4].at = 0; } same_(h, n, "all five by turns"); i += (u32)n; }
    for (k = j = 0; k < TOWN_N >> 10; k++) j += !went[k]; ck(!j, "the city went on from every place there is");
    /* every place: what the reader keeps there, found one at a time, then 40 from it; and every length of a go */
    for (k = 0; k < 4; k++) {
        const u32 h = k < 2 ? k * 2 : 4, n = T[k].n; i32 o[256]; bit[k] = malloc(n * 4); was[k] = malloc(n); memset(&rh[h], 0, sizeof rh[h]); town_o[0] = 0;
#define STILL { by.on = (u8)(k < 2 ? 0 : k - 1); town_r = off; }      /* (dice that don't make the city jump) */
        for (j = 0; j < n; j++) { STILL bit[k][j] = rh[h].bit; was[k][j] = (u8)rh[h].was; ck(rh[h].at == j, "one at a time: where"); rain_next(h, o, 1); ck(o[0] == T[k].p[j + 1], "one at a time"); }
        ck(!rh[h].at, "round");
        for (j = 0; j < n; j++) { STILL rh[h].at = j; rh[h].bit = bit[k][j]; rh[h].was = was[k][j]; rh[h].p = T[k].p[j]; rh[h].ix = T[k].ix[j]; rain_next(h, o, 40);
            for (i = 0; i < 40; i++) if (o[i] != (j + i < n ? T[k].p[j + i + 1] : k < 2 ? T[k].p[j + i - n + 1] : 0)) { ck(0, "40 from every place"); break; } }
        for (i = 1; i <= 64; i++) { u32 m; memset(&rh[h], 0, sizeof rh[h]); for (j = 0; j < n; j += i) { STILL rain_next(h, o, (i32)i); for (m = 0; m < i && j + m < n; m++) ck(o[m] == T[k].p[j + m + 1], "every length"); } }
    }
    printf("%s: %u wrong\n", bad ? "NOT the same" : "the recordings are sample for sample what they were", bad); return bad != 0;
}
