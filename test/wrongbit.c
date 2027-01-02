/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* One number of a voice is wrong, once, as an FM-1 now and then gets one wrong: how long is it loud? With REVERB all the way up, each time against the same night without it, and against one where that note just ends (the music then goes on another way). Until 1.1 it went round in the reverb for seconds */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include "../web/aft_web.c"
#define SEC (44100 / BLK)
static i16 o_[BLK * 2]; static int blk_(void) { int k, m = 0; bx.mst = 1000; box_block(o_); for (k = 0; k < BLK * 2; k++) if (abs(o_[k]) > m) m = abs(o_[k]); return m; }
int main(void)
{
    u32 bad = 0, s, w; int n; double *res = mmap(0, 4096, 3, MAP_SHARED | MAP_ANONYMOUS, -1, 0), worst = 0; int *ref = mmap(0, 20 * SEC * sizeof(int), 3, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    for (s = 3; s < 6; s++) for (w = 0; w < 14; w++) {
        if (!fork()) {
            u32 k, loud = 0; voice_t *v = 0; web_dm_seed(s); web_boot(); bx.kn[0] = 127; for (n = 0; n < 20 * SEC; n++) blk_();
            for (k = 0; k < V_KEY; k++) if (vv[k].on && (!v || vv[k].send > v->send)) v = &vv[k]; if (w && !v) _exit(1);
            if (w == 1) v->on = 0, v->ll = v->lr = 0; else if (w > 9) v->send ^= 1 << (18 + w - 9); else if (w > 5) v->s4 ^= 1 << (21 + 2 * (w - 5)); else if (w) v->dl = v->dr = 1 << (19 + 2 * w);
            for (n = 0; n < 15 * SEC; n++) { const int m = blk_(); if (!w || (w == 1 && m > ref[n])) ref[n] = m; else if (w > 1 && m - ref[n] > 6000) loud++; if (w > 9 && !n) v->send ^= 1 << (18 + w - 9); } *res = (double)loud / SEC; _exit(0); }
        wait(&n); if (n) { printf("  FAIL it stopped\n"); bad++; } if (w > 1) { if (*res > worst) worst = *res; if (*res > 1) bad++; } }
    printf("  %s 36 wrong numbers in a voice: loud for %.2f s at most\nwrong numbers: %u wrong\n", bad ? "FAIL" : "ok  ", worst, bad); return bad != 0;
}
