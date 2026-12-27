/* HOME and a key: does every punch do something, is none of them louder than the music, does none begin or end with an edge, and is everything as it would have been once it is let go? (test/power.c has the blackout)
 *   punch [SEED0 SEEDS]     "0 wrong" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../web/aft_web.c"
#define SECS 16
#define N (44100 * SECS / BLK)
static i16 *dry, *hit_; static u32 *left_;
static void run_(u32 seed, i32 key, i16 *o, i32 keys, u32 how)
{
    u32 b; static u32 f; web_dm_seed(seed); web_boot();
    for (b = 0; b < CTL * 24; b++) box_block(o);
    if (keys) box_keys(5u << 24);
    for (b = 0; b < N; b++) {
        const u32 ms = b * BLK / 44;
        if (key >= 0 && how == 0) { if (ms >= 2000 && !(bx.hb)) { if (ms < 2010) box_buttons(1u << B_HOME); } if (ms >= 2100 && ms < 2102) box_keys(bx.hk | 1u << key); if (ms >= 5000 && ms < 5002) box_keys(bx.hk & ~(1u << key)); if (ms >= 5200 && ms < 5202) box_buttons(0); }
        if (key >= 0 && how == 1 && ms >= 2000 && ms < 6000) { const u32 p = ms % 230; if (ms < 2002) box_buttons(1u << B_HOME); if (p < 2) box_keys(bx.hk | 1u << key); if (p >= 100 && p < 102) box_keys(bx.hk & ~(1u << key)); if (ms > 5996) { box_keys(bx.hk & ~(1u << key)); box_buttons(0); } }      /* drummed on */
        box_block(&o[b * BLK * 2]); if (f++ % 40 == 0) picture();
    }
    box_keys(0); box_buttons(0);
}
static void run(u32 seed, i32 key, i16 *o, i32 keys, u32 how)      /* each in a box that has just been switched on */
{
    if (!fork()) { run_(seed, key, o, keys, how); *left_ = pw.mode || pw.keys || bx.keys || S.out || S.tr || S.fog || S.wob || S.stut; _exit(0); } wait(0);
}
static double rms(const i16 *p, u32 a, u32 b) { double s = 0; u32 i; for (i = a * 2; i < b * 2; i++) s += (double)p[i] * p[i]; return sqrt(s / (b - a) / 2) + .01; }
static double edge(const i16 *p, u32 a, u32 b)      /* the sharpest corner there is, next to what is usual round it. (An octave up, everything is sharper) */
{
    double m = 0; u32 i, c; for (c = 0; c < 2; c++) { double u = 40; for (i = a + 2; i < b; i++) { const double d = fabs((double)p[i * 2 + c] - 2. * p[i * 2 - 2 + c] + p[i * 2 - 4 + c]), r = d / (u + 60); if (r > m) m = r; u += (d - u) / 400; } } return m;
}
int main(int c, char **v)
{
    const u32 s0 = c > 1 ? (u32)atoi(v[1]) : 1, sn = c > 2 ? (u32)atoi(v[2]) : 3; u32 s, k, bad = 0; const u32 A = 2150 * 441 / 10, B = 5000 * 441 / 10, E = 7000 * 441 / 10, Z = N * BLK;
    dry = mmap(0, N * BLK * 8 + 4096, 3, MAP_SHARED | MAP_ANONYMOUS, -1, 0); hit_ = dry + N * BLK * 2; left_ = (u32 *)(dry + N * BLK * 4);
    double lev[27] = {0}, dif[27] = {0}, ed[27] = {0}, eddry = 0, pk[27] = {0}, dr[27] = {0}, taps[27] = {0};
    for (s = s0; s < s0 + sn; s++) {
        run(s * 7919u, -1, dry, s & 1, 0); { const double e = edge(dry, A - 4000, E); if (e > eddry) eddry = e; }
        for (k = 0; k < 24; k++) {
            u32 i, off = 0; double d = 0, e; run(s * 7919u, (i32)k, hit_, s & 1, 0);
            for (i = (A + 22050) * 2; i < B * 2; i++) d += ((double)hit_[i] - dry[i]) * ((double)hit_[i] - dry[i]); d = sqrt(d / (B - A - 22050) / 2);
            lev[k] += 20 * log10(rms(hit_, A + 22050, B) / rms(dry, A + 22050, B)) / sn; dif[k] += 20 * log10(d / rms(dry, A + 22050, B)) / sn;
            for (i = A * 2; i < E * 2; i++) { const double q = abs(hit_[i]); if (q > pk[k]) pk[k] = q; } for (i = A * 2; i < E * 2; i++) { const double q = abs(dry[i]); if (q > dr[k]) dr[k] = q; }
            e = edge(hit_, A - 4000, E); if (e > ed[k]) ed[k] = e;
            if (memcmp(hit_, dry, 2 * 2 * 2000 * 441 / 10)) bad++, printf("seed %u: %s: not the same before it\n", s, PNAME[k % 12]);
            if (k % 12 != P_HALL) { for (i = (k % 12 == P_STOP ? E + 88200 : E) * 2; i < Z * 2; i++) off += hit_[i] != dry[i]; if (off) bad++, printf("seed %u, %s%s: %u samples are others afterwards\n", s, PNAME[k % 12], k > 11 ? ", hard" : "", off); }
            else if (fabs(20 * log10(rms(hit_, Z - 88200, Z) / rms(dry, Z - 88200, Z))) > 2) bad++, printf("the hall is not as before\n");
            if (*left_) bad++, printf("%s: something stays\n", PNAME[k % 12]);
            run(s * 7919u, (i32)k, hit_, s & 1, 1); e = edge(hit_, A - 4000, E); if (e > taps[k]) taps[k] = e;
        }
    }
    printf("%-18s %14s %14s %12s   sharpest corner (the music itself: %.1f)\n", "", "level, dB", "difference, dB", "peak/dry", eddry);
    for (k = 0; k < 12; k++) printf("%-18s %6.1f %6.1f  %6.1f %6.1f  %5.2f %5.2f   held %5.1f %5.1f  drummed on %5.1f %5.1f\n", PNAME[k], lev[k], lev[k + 12], dif[k], dif[k + 12], pk[k] / dr[k], pk[k + 12] / dr[k + 12], ed[k], ed[k + 12], taps[k], taps[k + 12]);
    for (k = 0; k < 24; k++) { if (lev[k] > (k % 12 == P_AGAIN || k % 12 == P_QUICK || k % 12 == P_HALL ? 3 : 1.5)) bad++, printf("%s: louder than the music\n", PNAME[k % 12]); if (dif[k] < -14) bad++, printf("%s: hardly heard\n", PNAME[k % 12]); if (pk[k] > dr[k] * 1.5) bad++, printf("%s: a peak\n", PNAME[k % 12]); if (k % 12 != P_LINE && (ed[k] > eddry * (k % 12 == P_UP ? 2.6 : 1.6) || taps[k] > eddry * (k % 12 == P_UP ? 2.6 : 1.6))) bad++, printf("%s: an edge\n", PNAME[k % 12]); }
    printf("twelve punches, gently and hard, held and drummed on, %u evenings: %u wrong\n", sn, bad); return bad != 0;
}
