/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* A computer that plays the box's sound straight back to it (unloop() in src/snd.c): it dies out, however loud the computer, with gaps in the cable's sound, and after keys held down for long. Nothing else is turned down: not the band, not the keys, not
 * a computer's music. Loudness as in ITU-R BS.1770: its weighting, windows of 0.4 s; MASTER always in one place. With -DLP_T=4000000000u the guard never acts, and the loops must be wrong */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../web/aft_web.c"
#define RN 65536
static i16 o_[BLK * 2]; static i32 in_[BLK * 2], rec_[BLK * 2], ring[RN * 2]; static u32 rw_, dly, blkn, mn, mp, bad; static int from, recon, gaps; static double fad, mg; static float *mus; static i32 kmin;      /* from: 0 no computer, 1 the box's own sound, 2 music */
typedef struct { double b0, b1, b2, a1, a2, x1, x2, y1, y2; } bq; static bq F_[2][2], G_[2][2];
static double bqr(bq *q, double x) { double y = q->b0 * x + q->b1 * q->x1 + q->b2 * q->x2 - q->a1 * q->y1 - q->a2 * q->y2; q->x2 = q->x1; q->x1 = x; q->y2 = q->y1; q->y1 = y; return y; }
static void f_in(bq F[2][2])
{
    int c; const double fs = 44118;
    for (c = 0; c < 2; c++) {
        double f0 = 1681.974450955533, G = 3.999843853973347, Q_ = .7071752369554196, K = tan(M_PI * f0 / fs), Vh = pow(10, G / 20), Vb = pow(Vh, .4996667741545416), a0 = 1 + K / Q_ + K * K;
        F[c][0] = (bq){(Vh + Vb * K / Q_ + K * K) / a0, 2 * (K * K - Vh) / a0, (Vh - Vb * K / Q_ + K * K) / a0, 2 * (K * K - 1) / a0, (1 - K / Q_ + K * K) / a0};
        f0 = 38.13547087602444; Q_ = .5003270373238773; K = tan(M_PI * f0 / fs); a0 = 1 + K / Q_ + K * K; F[c][1] = (bq){1, -2, 1, 2 * (K * K - 1) / a0, (1 - K / Q_ + K * K) / a0};
    }
}
static double L_[20000], sw[4]; static u32 nl_, sc, sn;
static i32 sat(double v) { return v > 8388607 ? 8388607 : v < -8388607 ? -8388607 : (i32)v; }
static void go(double s)
{
    u32 b, k, n = (u32)(s * CTL);
    for (b = 0; b < n; b++, blkn++) {
        bx.mst = 1000; ext_in = from ? in_ : 0; ext_out = recon ? rec_ : 0;
        for (k = 0; k < BLK && from; k++) {
            if (from == 1) { const u32 r = (rw_ + k + RN - dly) % RN; in_[k * 2] = sat(ring[r * 2] * fad); in_[k * 2 + 1] = sat(ring[r * 2 + 1] * fad); }
            else { in_[k * 2] = sat(mus[mp * 2] * mg); in_[k * 2 + 1] = sat(mus[mp * 2 + 1] * mg); mp = (mp + 1) % mn; }
        }
        if (gaps && blkn % (CTL * 6) < 14) ext_in = 0; box_block(o_); if (ext_k < kmin) kmin = ext_k;
        for (k = 0; k < BLK; k++) {
            const double l = bqr(&F_[0][1], bqr(&F_[0][0], o_[k * 2] / 32768.)), r = bqr(&F_[1][1], bqr(&F_[1][0], o_[k * 2 + 1] / 32768.)); const u32 w = (rw_ + k) % RN;
            ring[w * 2] = rec_[k * 2]; ring[w * 2 + 1] = rec_[k * 2 + 1]; sw[sn & 3] += l * l + r * r;
            if (++sc == 4412) { if (++sn >= 4 && nl_ < 20000) L_[nl_++] = -.691 + 10 * log10((sw[0] + sw[1] + sw[2] + sw[3]) / (4 * 4412) + 1e-9); sw[sn & 3] = 0; sc = 0; }
        }
        rw_ = (rw_ + BLK) % RN;
    }
}
static double above(u32 a, double x) { double t = 0; u32 i; for (i = a; i < nl_; i++) t += (L_[i] > x) * .1; return t; }      /* seconds, from the a-th tenth of a second on */
static void ck(int ok, const char *s) { printf("  %s %s\n", ok ? "ok  " : "FAIL", s); fflush(stdout); bad += !ok; }
static void boot(u32 s) { u32 k; web_dm_seed(s); web_boot(); for (k = 0; k < 4; k++) bx.kn[k] = 0; for (k = 0; k < 20; k++) bx.prs[k] = 0; ext_set(100); from = recon = gaps = 0; memset(ring, 0, sizeof ring); go(16); nl_ = 0; kmin = 32767; }
static double turned(void) { return 20 * log10(kmin / 32767.); }
#define CH_ (1u << 5 | 1u << 9 | 1u << 12 | 1u << 16)
static void hard(u32 ks, double s) { u32 k; box_keys(ks); for (k = 0; k < 20; k++) bx.prs[k] = ks >> k & 1u ? 127 : 0; go(s); for (k = 0; k < 20; k++) bx.prs[k] = 0; box_keys(0); }
static void music(void)      /* the box's own, with chords in it, two minutes, and how loud that is */
{
    u32 i, k; double e = 0; mn = 44118 * 120 / BLK * BLK; mus = malloc(mn * 2 * sizeof *mus); boot(99); bx.kn[1] = 60;
    for (i = 0; i < mn / BLK; i++) { if (i % (CTL * 2) == 0) box_keys(CH_); if (i % (CTL * 2) == CTL) box_keys(0); bx.mst = 1000; ext_in = 0; ext_out = 0; box_block(o_); for (k = 0; k < BLK * 2; k++) mus[i * BLK * 2 + k] = o_[k] / 32768.f; }
    box_keys(0); for (i = 0; i < mn; i++) { const double l = bqr(&G_[0][1], bqr(&G_[0][0], mus[i * 2])), r = bqr(&G_[1][1], bqr(&G_[1][0], mus[i * 2 + 1])); e += l * l + r * r; } mg = 8388607 / pow(10, (-.691 + 10 * log10(e / mn)) / 20);
}
int main(void)
{
    static const u32 D[3] = {900, 8000, 14000}; static const double FA[3] = {.4, .7, 1.25}; char t[240]; u32 v, r, d, f, k, g; double a, b, wa, wb, unit;
    f_in(F_); f_in(G_);
    /* a sound that goes round */
    for (g = 0; g < 2; g++) for (v = 100; v <= 150; v += 50) for (r = 0; r < 2; r++) {
        for (wa = wb = 0, d = 0; d < 3; d++) for (f = 0; f < 3; f++) { boot(3 + d); ext_set((i32)v); bx.kn[0] = r ? 127 : 0; dly = D[d]; fad = FA[f]; recon = 1; from = 1; gaps = (int)g; box_keys(CH_); go(3); box_keys(0); go(117); a = above(0, -6); b = above(600, -9); if (a > wa) wa = a; if (b > wb) wb = b; }
        sprintf(t, "sent straight back%s, volume %u, REVERB %s, nine ways: over -6 for at most %.1f s, a minute later over -9 for at most %.1f s", g ? ", with gaps" : "", v, r ? "full" : "0", wa, wb); ck(wa < 40 && wb < 40, t);
    }
    for (wa = wb = 0, d = 1; d < 3; d++) for (k = 4; k < 6; k++) { boot(k); ext_set(150); bx.kn[0] = k & 1 ? 127 : 0; dly = D[d]; fad = 1; recon = 1; from = 1; hard(CH_ | 1u << 19, 40); nl_ = 0; go(120); a = above(0, -6); b = above(600, -9); if (a > wa) wa = a; if (b > wb) wb = b; }
    sprintf(t, "five keys held hard for 40 s in it, then let go: over -6 for at most %.1f s, a minute later over -9 for at most %.1f s", wa, wb); ck(wa < 30 && wb < 40, t);
    boot(5); ext_set(150); bx.kn[0] = 127; dly = 8000; fad = 1; recon = 1; from = 1; box_keys(CH_); go(3); box_keys(0); go(40); a = 20 * log10(ext_k / 32767.); from = 0; go(20); sprintf(t, "the cable pulled out of it: turned down %.0f dB, %.1f twenty seconds later", -a, -20 * log10(ext_k / 32767.)); ck(ext_k > 32000, t);
    /* and what does not */
    for (r = 0; r < 2; r++) { boot(8); recon = (int)r; bx.kn[0] = 127; for (k = 0; k < 12; k++) { hard(CH_ | (k & 1 ? 1u << 19 : 0), 4); go(1); } sprintf(t, "five keys pressed hard, REVERB full, %s: nothing is turned down", r ? "a computer records" : "no computer"); ck(kmin == 32767, t); }
    music(); unit = mg;
    for (r = 0; r < 2; r++) { boot(11); from = 2; recon = (int)r; mp = 0; mg = unit * pow(10, -9 / 20.); for (k = 0; k < 20; k++) { box_keys(CH_); go(2); box_keys(0); go(2); } sprintf(t, "music at -9 from the computer, four keys on top%s: turned down %.1f dB", r ? ", recorded" : "", -turned()); ck(kmin == 32767, t); }
    boot(12); from = 2; recon = 1; mp = 0; for (k = 0; k < 20; k++) { mg = unit * pow(10, (-7 - (k % 4 == 3) * 8) / 20.); go(4); } sprintf(t, "at -7, with quiet parts, recorded, no keys: turned down %.1f dB", -turned()); ck(turned() > -3, t);
    boot(13); from = 2; recon = 1; mp = 0; mg = unit * pow(10, -14 / 20.); go(10); mg = unit * pow(10, -4 / 20.); go(2); mg = unit * pow(10, -14 / 20.); go(60); sprintf(t, "at -14, two seconds of it at -4: a minute later %.1f dB down", -20 * log10(ext_k / 32767.)); ck(ext_k > 29000, t);
    printf("a sound that goes round: %u wrong\n", bad); return bad != 0;
}
