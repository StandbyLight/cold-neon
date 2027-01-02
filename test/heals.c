/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* An FM-1 now and then gets one number wrong. Does the sound get over it? Every word of memory that changes while it plays is made wrong once, one bit, each time from the same moment:
 * is it louder than it ever should be, and is it still so four seconds later? (Long rows, like the lines of the reverb: a few words of each.)
   heals PART PARTS SCENE [1: the words that do not change either, and these instead of the others; 2: those the guard looks at in every eighth block, got wrong right after it has looked [only of these, " S HL "]]: 0 with the reverb up, keys held; 1 the reverb held, two effects; 2 thunder, a siren, the four effects that change the tone; 3 a computer plays and records, a loop runs; 4 the metro with its bell; 5 the band off, an airship, all the reverb there is; 6 the sign, the searchlight and a car; 7 the other four effects, and the song goes dull */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include "../web/aft_web.c"
#define W 69                              /* blocks in a tenth of a second */
#define LEN 60
extern char __data_start, _end; static i16 o_[BLK * 2]; static i32 in_[BLK * 2], out_[BLK * 2];
static double win(double *mean) { double e = 0, m = 0; int b, k; for (b = 0; b < W; b++) { bx.mst = 1000; box_block(o_); for (k = 0; k < BLK; k++) { m += o_[k * 2]; e += (double)o_[k * 2] * o_[k * 2] + (double)o_[k * 2 + 1] * o_[k * 2 + 1]; } } *mean = m / (W * BLK); return sqrt(e / (W * BLK * 2)); }
typedef struct { char n[40]; char *at; unsigned size; } sym; static sym sy[4096]; static int ns; static int by_at(const void *a, const void *b) { const char *x = ((const sym *)a)->at, *y = ((const sym *)b)->at; return x < y ? -1 : x > y; }
static int skip(const char *n) { char t[44]; sprintf(t, " %s ", n); return strstr(" o_ fb band oth_ touch city_ old busl busr ensl ensr sndl sndr v_o hx sy in_ out_ tp_w tp_c SINE BOUND sy ns ", t) != 0; }      /* what isn't the box's own, is made anew in each block, or is written once at the start (the guard's own table too) */
int main(int c, char **v)
{
    const int part = atoi(v[1]), parts = atoi(v[2]), scene = c > 3 ? atoi(v[3]) : 0, late = c > 4 && v[4][0] == '2', still = c > 4 && !late; int d0 = 0, wait_ = 0; static const int BIT[] = {10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31}; int i, j, k, st, n = 0, tried = 0, loud = 0, dead = 0, wild = 0; char cmd[300]; FILE *f; unsigned long a, z; char t;
    double top = 0, low = 1e9, m; const size_t all = &_end - &__data_start; char *old = malloc(all), *ch = calloc(1, all); double *res = mmap(0, 4096, 3, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    sprintf(cmd, "nm -S /proc/%d/exe", (int)getpid()); f = popen(cmd, "r"); while (fgets(cmd, 300, f)) if (sscanf(cmd, "%lx %lx %c %39s", &a, &z, &t, sy[ns].n) == 4 && strchr("bBdD", t)) sy[ns].at = (char *)a, sy[ns++].size = z; pclose(f); qsort(sy, ns, sizeof(sym), by_at);
    web_dm_seed(5); web_boot(); bx.kn[0] = scene ? 60 : 110; for (i = 0; i < 200; i++) win(&m); if (scene == 1) { S.freeze = 1; punch(1u << P_BACK | 1u << P_DOWN); } else if (scene == 2) { S.thunder = CTL * 9; S.ld = 60; S.fly = S.flyT = CTL * 20; S.flyk = 2; S.flyp = 1; punch(1u << P_WATER | 1u << P_RADIO | 1u << P_LINE | 1u << P_BREATH); box_keys(1u << 5); } else if (scene == 3) { for (i = 0; i < BLK * 2; i++) in_[i] = (i32)(3000000 * sin(i / 2 * 6.2831853 * 3 / BLK)); ext_in = in_; ext_out = out_; punch(1u << P_AGAIN | 1u << P_WARP); } else if (scene == 4) { bx.kn[0] = 127; S.fly = S.flyT = CTL * 16; S.flyk = 1; S.flyp = 1; for (i = 0; i < 14; i++) win(&m); } else if (scene == 6) { bx.kn[0] = 127; S.sign = CTL * 6; S.beam = CTL * 14; S.fly = S.flyT = CTL * 10; S.flyk = 0; S.flyp = 1; } else if (scene == 7) { M.shut = 1; punch(1u << P_STOP | 1u << P_QUICK | 1u << P_UP | 1u << P_HALL); box_keys(1u << 9); } else if (scene == 5) { bx.kn[0] = 127; S.pause = 1; S.fly = S.flyT = CTL * 26; S.flyk = 3; S.flyp = -1; for (i = 0; i < 60; i++) win(&m); } else box_keys(1u << 8 | 1u << 12);
    for (i = 0; i < 20; i++) win(&m); memcpy(old, &__data_start, all);
    if (!fork()) { double tp = 0, lo = 1e9; for (i = 0; i < LEN; i++) { const double r = win(&m); if (r > tp) tp = r; if (r < lo) lo = r; } res[0] = tp; res[1] = lo; _exit(0); } wait(&st); top = res[0]; low = res[1];
    { char *sh = mmap(0, all, 3, MAP_SHARED | MAP_ANONYMOUS, -1, 0); if (!fork()) { for (i = 0; i < 40; i++) { win(&m); for (k = 0; k + 4 <= (int)all; k += 4) if (memcmp(old + k, &__data_start + k, 4)) sh[k] = 1; } _exit(0); } wait(&st); memcpy(ch, sh, all); }
    if (late) { if (!fork()) { S.thunder = 1 << 28; for (i = 0; i < 9 && S.thunder > CTL * 9; i++) { bx.mst = 1000; box_block(o_); } _exit(i - 1); } wait(&st); d0 = WEXITSTATUS(st); if (d0 > 7) { puts("LOUD the guard did not come round"); return 1; } }      /* (in how many blocks it comes to the first of them) */
    if (!part) fprintf(stderr, "loudest tenth %.0f, quietest %.0f\n", top, low);
    for (i = 0; i < ns; i++) { char nm[44]; sprintf(nm, " %s ", sy[i].n); if (c > 5 && !strstr(v[5], nm)) continue; const int words = sy[i].size / 4, step = words > 500 || !strcmp(sy[i].n, "ap") ? words / 6 : 1; if (!words || skip(sy[i].n)) continue;
        for (j = step > 1 ? step / 2 : 0; j < words; j += step) { u32 *p = (u32 *)(((unsigned long)sy[i].at & ~3ul) + j * 4ul); const size_t at = (char *)p - &__data_start; if (at + 4 > all || (still ? step > 1 || ch[at] : !late && step == 1 && !ch[at])) continue;
            if (late) { for (k = BOUND_1; k < (int)(sizeof BOUND / sizeof *BOUND) && !((i32 *)p >= BOUND[k].at && (i32 *)p < BOUND[k].at + BOUND[k].n); k++) ; if (k == (int)(sizeof BOUND / sizeof *BOUND)) continue; wait_ = ((d0 + k - (int)BOUND_1) & 7) + 1; }
            for (k = 0; k < (int)(sizeof BIT / sizeof *BIT); k++) { if (n++ % parts != part || ((char *)p + BIT[k] / 8 == (char *)&S.asleep && BIT[k] % 8 == 0) || ((c > 5 || late) && ((i32 *)p == &S.sl || (scene == 5 && ((i32 *)p == &S.thunder || p == &S.thp))))) continue; tried++;      /* (asleep, sl: then it is asleep, and any key wakes it; thunder while the band is off: one thunderclap, which is louder than the rest) */
                res[0] = res[1] = res[2] = 0; if (!fork()) { int q, l = 0, e = 0, d = 0; alarm(20); for (q = 0; q < wait_; q++) { bx.mst = 1000; box_block(o_); } *p ^= 1u << BIT[k]; for (q = 0; q < LEN; q++) { const double r = win(&m); const int x = r > top * 1.5 + 800 || fabs(m) > 2500; l += x; if (q >= 40) e += x, d += r < low / 8; } res[0] = l; res[1] = e; res[2] = d; _exit(0); } wait(&st);
                if (st) { wild++; printf("STOP %s+%d bit %d\n", sy[i].n, j, BIT[k]); fflush(stdout); continue; } if (res[0] > 10 || res[1] > 5) { loud++; printf("LOUD %s+%d bit %d: %.1f s, %.1f of the last 2\n", sy[i].n, j, BIT[k], res[0] / 10, res[1] / 10); } else if (res[2] >= 20) { dead++; printf("QUIET %s+%d bit %d\n", sy[i].n, j, BIT[k]); } fflush(stdout); } } }
    printf("tried %d: loud for more than a second %d, quiet %d, it stopped %d\n", tried, loud, dead, wild); return 0;
}
