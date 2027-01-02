/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* The frozen reverb (src/snd.c, hall): a tap on FX must not leave something that is much louder than the band, and nothing else may change. Loudness as in ITU-R BS.1770: its weighting, windows of 0.4 s; MASTER always in one place */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static i32 in_[BLK * 2], rec_[BLK * 2], ring[8192 * 2]; static u32 rw_, bad; static int loop_;
typedef struct { double b0, b1, b2, a1, a2, x1, x2, y1, y2; } bq;
static double bqr(bq *q, double x) { double y = q->b0 * x + q->b1 * q->x1 + q->b2 * q->x2 - q->a1 * q->y1 - q->a2 * q->y2; q->x2 = q->x1; q->x1 = x; q->y2 = q->y1; q->y1 = y; return y; }
static bq F_[2][2];
static void f_in(void)
{
    int c; const double fs = 44118;
    for (c = 0; c < 2; c++) {
        double f0 = 1681.974450955533, G = 3.999843853973347, Q_ = .7071752369554196, K = tan(M_PI * f0 / fs), Vh = pow(10, G / 20), Vb = pow(Vh, .4996667741545416), a0 = 1 + K / Q_ + K * K;
        F_[c][0] = (bq){(Vh + Vb * K / Q_ + K * K) / a0, 2 * (K * K - Vh) / a0, (Vh - Vb * K / Q_ + K * K) / a0, 2 * (K * K - 1) / a0, (1 - K / Q_ + K * K) / a0};
        f0 = 38.13547087602444; Q_ = .5003270373238773; K = tan(M_PI * f0 / fs); a0 = 1 + K / Q_ + K * K; F_[c][1] = (bq){1, -2, 1, 2 * (K * K - 1) / a0, (1 - K / Q_ + K * K) / a0};
    }
}
static double L_[20000]; static u32 nl_; static double sw[4]; static u32 sc, sn;
static void go(double s)
{
    u32 b, k, n = (u32)(s * CTL);
    for (b = 0; b < n; b++) {
        bx.mst = 1000; if (loop_) for (k = 0; k < BLK; k++) { const u32 r = (rw_ + k + 8192 - 900) % 8192; in_[k * 2] = ring[r * 2]; in_[k * 2 + 1] = ring[r * 2 + 1]; }
        ext_in = loop_ ? in_ : 0; ext_out = rec_; box_block(o_);
        for (k = 0; k < BLK; k++) {
            const double l = bqr(&F_[0][1], bqr(&F_[0][0], o_[k * 2] / 32768.)), r = bqr(&F_[1][1], bqr(&F_[1][0], o_[k * 2 + 1] / 32768.));
            ring[((rw_ + k) % 8192) * 2] = rec_[k * 2]; ring[((rw_ + k) % 8192) * 2 + 1] = rec_[k * 2 + 1]; sw[sn & 3] += l * l + r * r;
            if (++sc == 4412) { if (++sn >= 4 && nl_ < 20000) L_[nl_++] = -.691 + 10 * log10((sw[0] + sw[1] + sw[2] + sw[3]) / (4 * 4412) + 1e-9); sw[sn & 3] = 0; sc = 0; }
        }
        rw_ = (rw_ + BLK) % 8192;
    }
}
static int cmp_(const void *a, const void *b) { const double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }
static double pc(double p) { qsort(L_, nl_, 8, cmp_); return nl_ ? L_[(u32)(p * (nl_ - 1))] : -99; }
static void ck(int ok, const char *s) { printf("  %s %s\n", ok ? "ok  " : "FAIL", s); bad += !ok; }
static i64 bs_; static double pw_(double s) { u32 b, n = (u32)(s * CTL), k; double e = 0; for (b = 0; b < n; b++) { box_block(o_); for (k = 0; k < BLK; k += 2) { e += (double)(busl[k] >> 4) * (busl[k] >> 4) + (double)(busr[k] >> 4) * (busr[k] >> 4); } } return e / n / BLK; }
static void fx_(void) { box_buttons(1u << B_FX); go(.1); box_buttons(0); go(.1); }
static void boot(u32 s) { u32 k; S.pause = 0; bx.hall = 0; web_dm_seed(s); web_boot(); for (k = 0; k < 4; k++) bx.kn[k] = 0; for (k = 0; k < 20; k++) bx.prs[k] = 0; loop_ = 0; go(30); nl_ = 0; }
int main(void)
{
    static const u32 CH_ = 1u << 5 | 1u << 9 | 1u << 12 | 1u << 16; char t[200]; u32 s, i, k;
    f_in();
    for (i = 0; i < 6; i++) for (s = 1; s <= 4; s++) {      /* nobody, a chord, one pressed hard; REVERB at 0 and full */
        double u, d, l, a, z; const u32 how = i % 3; boot(s); if (i > 2) bx.kn[0] = 127; go(10); nl_ = 0; go(60); u = pc(.5);
        if (how) { box_keys(CH_); go(.3); for (k = 0; k < 20; k++) if (CH_ >> k & 1) bx.prs[k] = how == 2 ? 127 : 0; go(2); }
        fx_(); nl_ = 0; go(.6); d = pc(1); if (how) box_keys(0); for (k = 0; k < 20; k++) bx.prs[k] = 0; go(6); nl_ = 0; go(60); l = pc(.5);
        if (!S.pause) { box_buttons(1u << B_PLAY); go(.1); box_buttons(0); } go(12); nl_ = 0; go(20); a = pc(.5);
        fx_(); go(i > 2 ? 40 : 12); nl_ = 0; go(3); z = pc(.5);
        sprintf(t, "%s, REVERB %s, %u: the band %.1f; frozen %+.1f, after a while %+.1f, the drone alone %+.1f; let go %.1f", how == 0 ? "nobody plays" : how == 1 ? "a chord" : "pressed hard", i > 2 ? "full" : "at 0", s, u, d - u, l - u, a - u, z); ck(l - u < 6 && a - u < 3.5 && a - u > -12 && z < -60, t);
    }
    printf("the frozen reverb: %u wrong\n", bad); return bad != 0;
}
