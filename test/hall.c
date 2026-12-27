/* how full is the hall? by itself and with keys, HALL at 0, 64, 127: middle, nine tenths, most (32768 is as loud as the FM-1 goes); and how loud it all is */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static int cmp(const void *a, const void *b) { return *(const i32 *)a - *(const i32 *)b; }
int main(void)
{
    static i32 h[60 * CTL]; i32 kn, ky, in; for (ky = 0; ky < 3; ky++) for (in = 0; in < (ky ? INSTS : 1); in++) for (kn = 0; kn < 128; kn += 63) {
        u32 b, n = 0, k, s; double e = 0; for (s = 1; s <= 3; s++) { web_dm_seed(s); web_boot(); M.inst = (u8)in; bx.kn[0] = kn; for (b = 0; b < 40 * CTL; b++) { if (ky && b > 15 * CTL) { u32 p = b % (3 * CTL); if (p == 0) box_keys(ky == 1 ? 1u << (4 + b / (3 * CTL) * 5 % 17) : 0x11111u << (b / (3 * CTL) % 4)); if (p == 2 * CTL) box_keys(0); } box_block(o_); if (b >= 20 * CTL) { h[n++] = S.hallv; for (k = 0; k < BLK * 2; k++) e += (double)o_[k] * o_[k]; } } box_keys(0); }
        qsort(h, n, 4, cmp); printf("%s %s HALL %3d: %6d %6d %6d   %.1f dB\n", ky == 0 ? "nobody    " : ky == 1 ? "one key   " : "five keys ", ky ? INST[in] : "", kn, h[n / 2], h[n * 9 / 10], h[n - 1], 10 * log10(e / (n * BLK * 2.) / 1073741824.));
    } return 0;
}
