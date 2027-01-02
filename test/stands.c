/* SPDX-License-Identifier: GPL-3.0-only
   Numbers an FM-1 got wrong that make no noise: they would leave the band standing still, a volume or the tape wrong until it is switched off. Each is made wrong once; everything has to be as before soon after */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static int bad; static void go(u32 n) { while (n--) { bx.mst = 1000; box_block(o_); } }
static void ck(int w, const char *t) { if (w) bad++; printf("  %s %s\n", w ? "FAIL" : "ok  ", t); }
static int chords(void) { u32 b; int n = 0; for (b = 0; b < CTL * 180; b++) { const i32 t = M.t; go(1); n += M.t < t; } return n; }
static int in_child(i32 *at, int bit) { int fd[2], r = 0; pipe(fd); if (!fork()) { if (at) *at ^= (i32)(1u << bit); r = chords(); write(fd[1], &r, sizeof r); _exit(0); } read(fd[0], &r, sizeof r); wait(0); close(fd[0]); close(fd[1]); return r; }
int main(void)
{
    char t[200]; u32 k, j; int bit, clean, few = 999; static i32 *const AT[] = {&M.t, &M.len, &own.wait, &S.fly}; static const char *const N[] = {"how long the chord has been there", "how long it stays", "a hand on page CHORDS", "what passes"};
    web_dm_seed(6); web_boot(); go_to(1); own.stay = 1; go(CTL * 40); clean = in_child(0, 0);
    for (k = 0; k < 4; k++) { for (few = 999, bit = 19; bit < 32; bit++) { const int n = in_child(AT[k], bit); if (n < few) few = n; } sprintf(t, "%s: %d chords in three minutes at least, %d without", N[k], few, clean); ck(few * 3 < clean * 2, t); }
    { static i32 v0[8]; i32 e; memcpy(v0, vgt, sizeof v0); e = extv; for (k = 0; k < 8; k++) vgt[k] = k & 1 ? 9216 : 0; extv = 9216; go(9); ck(memcmp(v0, vgt, sizeof v0) || extv != e, "the eight volumes and the computer's: as the page shows them"); }
    for (j = k = 0; k < sizeof pw.pc / sizeof *pw.pc; k++) for (bit = 0; bit < 32; bit++) { u32 i, x = 0; pw.pc[k] ^= 1u << bit; go(1); for (i = 0; i < sizeof pw.pc / sizeof *pw.pc; i++) x |= pw.pc[i] && pc_sum(); j += x; } sprintf(t, "a piece of the tape in the wrong place: %u of %u stay there", j, (u32)(sizeof pw.pc / sizeof *pw.pc * 32)); ck(j, t);
    { static u32 was[sizeof pw.pc / sizeof *pw.pc]; u32 e, n = 0, miss = 0; for (e = 0; e < 32; e++) for (k = 3; k < 190; k += 31) { const u32 o = (k + 17) % 192, x = 1u << e; memcpy(was, pw.pc, sizeof was); pw.pc[k] ^= x; pw.pc[o] ^= x; n++; miss += pc_ok(); memcpy(pw.pc, was, sizeof was); } sprintf(t, "two pieces wrong in the same way: %u of %u not seen", miss, n); ck(miss || !pc_ok(), t); }
    printf("numbers that make no noise: %d wrong\n", bad); return bad;
}
