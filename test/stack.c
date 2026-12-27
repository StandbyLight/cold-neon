/* HOME and several keys: does each of two punches still do something beside the other, does anything begin, end or change with an edge, is it no louder, and is everything as it would have been
 * afterwards? And a tap: is it the same ones again?
 *   stack SEED PART PARTS     "0 wrong" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../web/aft_web.c"
#define N (44100 * 9 / BLK)
static i16 *dry, *hit_, *one_; static u32 *left_;
static void run_(u32 seed, u32 a, u32 b, u32 how, i16 *o)      /* a and b: masks of keys; how 0: a, then b, then a goes, then b; 1: b goes first; 2: b drummed on while a is held; 3: both at once, then a tap */
{
    u32 i, h = 0; static u32 f; web_dm_seed(seed); web_boot(); for (i = 0; i < CTL * 24; i++) box_block(o);
    for (i = 0; i < N; i++) {
        const u32 ms = i * BLK / 44; u32 m = 0, hm = a && ms >= 1000 && ms < 4600;
        if (how < 2) m = (ms >= 1200 && ms < (how ? 4200 : 3000) ? a : 0) | (ms >= 2000 && ms < (how ? 3000 : 4200) ? b : 0);
        else if (how == 2) m = (ms >= 1200 && ms < 4200 ? a : 0) | (ms >= 1700 && ms < 4000 && ms % 260 < 130 ? b : 0);
        else { m = ms >= 1200 && ms < 2000 ? a | b : 0; hm = a && ((ms >= 1000 && ms < 2200) || (ms >= 2600 && ms < 2700)); }
        if (hm != h) box_buttons(hm ? 1u << B_HOME : 0), h = hm; if (m != bx.hk) box_keys(m);
        if (how == 3 && ms == 3000 && a) left_[1] = pw_down();
        box_block(&o[i * BLK * 2]); if (f++ % 40 == 0) picture();
    }
}
static void run(u32 seed, u32 a, u32 b, u32 how, i16 *o) { if (!fork()) { run_(seed, a, b, how, o); left_[0] = pw.mode || pw.keys || bx.keys || S.out || S.tr || S.fog || S.wob || S.stut || pw.s != 65536 || pw.end != 32767; _exit(0); } wait(0); }
static double rms(const i16 *p, const i16 *q, u32 a, u32 b) { double s = 0; u32 i; for (i = a * 2; i < b * 2; i++) { const double d = p[i] - (q ? q[i] : 0); s += d * d; } return sqrt(s / (b - a) / 2) + .01; }
static double edge(const i16 *p, u32 a, u32 b, u32 *at)
{
    double m = 0; u32 i, c; for (c = 0; c < 2; c++) { double u = 40; for (i = a + 2; i < b; i++) { const double d = fabs((double)p[i * 2 + c] - 2. * p[i * 2 - 2 + c] + p[i * 2 - 4 + c]), r = d / (u + 60); if (r > m) m = r, *at = i / 44; u += (d - u) / 400; } } return m;
}
int main(int c, char **v)
{
    const u32 seed = (u32)(c > 1 ? atoi(v[1]) : 1) * 7919u, part = c > 2 ? (u32)atoi(v[2]) : 0, parts = c > 3 ? (u32)atoi(v[3]) : 1, S1 = 44100 * 7 / 10 * 3, Z = N * BLK, T0 = 2300 * 441 / 10, T1 = 2950 * 441 / 10; u32 x, y, h, i, n = 0, bad = 0, at = 0, k; double ed; i16 *base = mmap(0, N * BLK * 16 + 4096, 3, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    static const u16 MORE[10] = {0x003, 0x015, 0x216, 0x043, 0x20B, 0xE40, 0xFFF, 0x092, 0x611, 0x207}; dry = base; hit_ = dry + N * BLK * 2; one_ = hit_ + N * BLK * 2; left_ = (u32 *)(one_ + N * BLK * 2); (void)S1;
    run(seed, 0, 0, 0, dry); ed = edge(dry, 40000, Z, &at); { double pk = 0; for (i = 0; i < Z * 2; i++) if (abs(dry[i]) > pk) pk = abs(dry[i]);
    for (x = 0; x < 12; x++) for (y = 0; y < 12 + (x < 10 ? 1 : 0); y++) {
        const u32 up = (x + y) % 3 == 0 ? 12 : 0, a = y == 12 ? (u32)MORE[x] & (0u - MORE[x]) : 1u << (x + up), b = y == 12 ? ((u32)MORE[x] & (MORE[x] - 1u)) << 12 : 1u << (y + (up ? 0 : 12)); char nm[64]; if (x == y || n++ % parts != part) continue;
        { u32 q = 0; nm[0] = 0; for (k = 0; k < 12; k++) if ((a | b) >> k & 1u || (a | b) >> (k + 12) & 1u) q += (u32)snprintf(nm + q, sizeof nm - q > 60 ? 0 : sizeof nm - q, "%s%s", q ? "+" : "", PSHORT[k]); if (y < 12) snprintf(nm, sizeof nm, "%s, then %s", PSHORT[x], PSHORT[y]); }
        const u32 excl = 0, all = a | b;
        const double lim = all & 0x100100u ? 99 : all & 0x20020u ? 2.9 : 1.7;      /* (a bad line is all edges; an octave up everything is sharper) */
        for (h = 0; h < 4; h++) {
            double e, p = 0; u32 off = 0; if (h == 3 && !excl) left_[1] = 0; run(seed, a, b, h, hit_); e = edge(hit_, 40000, Z, &at); if (e > ed * lim) bad++, printf("%s (%u): an edge, %.1f beside %.1f, at %u ms\n", nm, h, e, ed, at);
            for (i = 0; i < Z * 2; i++) if (abs(hit_[i]) > p) p = abs(hit_[i]); if (p > pk * 1.5) bad++, printf("%s (%u): a peak, %.0f beside %.0f\n", nm, h, p, pk);
            if (left_[0]) bad++, printf("%s (%u): something stays\n", nm, h);
            if (!(all & 0x800800u)) { for (i = (Z - 44100) * 2; i < Z * 2; i++) off += hit_[i] != dry[i]; if (off) bad++, printf("%s (%u): %u samples are others afterwards\n", nm, h, off); }
            if (h == 3 && left_[1] != pw_of(all)) bad++, printf("%s: a tap brings %x, not %x\n", nm, left_[1], pw_of(all));
            if (h == 1 && y < 12 && x != P_STOP) {      /* (nothing is heard of a tape that stands) */ double d, l = rms(dry, 0, T0, T1); run(seed, a, 0, 1, one_); d = 20 * log10(rms(hit_, one_, T0, T1) / l); if (d < -17) bad++, printf("%s: the second is hardly heard, %.1f dB\n", nm, d); }
        }
    } }
    printf("%u evening's part %u: %u wrong\n", seed / 7919u, part, bad); return bad != 0;
}
