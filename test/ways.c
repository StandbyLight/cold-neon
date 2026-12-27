/* ways SEED MINUTES: she lives her own life: goes to more than one place, looks at more than one thing, bends down to the man now and then, and only when he is near; never out of the picture, never in jumps; and GLO asks for it at any time (unless she is doing it already).
   How often she does it by herself is chance, so that is counted over all evenings together, by whoever calls this */
#include <stdio.h>
#include <stdlib.h>
#include "../web/aft_web.c"
int main(int c, char **v) { const u32 seed = atoi(v[1]), min = atoi(v[2]); static i16 o[BLK * 2]; u32 b, bends = 0, asked = 0, busy = 0, far_ = 0, look = 0, spots = 0, was = 0, jumps = 0, out = 0, stuck = 0, down = 0; i32 px_ = 0, lo = 999, hi = -999; double us = 0;
 web_dm_seed(seed); web_boot();
 for (b = 0; b < min * 60 * CTL; b++) { box_block(o); if (b % 18 != 17) continue; if (min * 60 * CTL - b < CTL * 45 && !asked) asked = 1, down = bends, busy = wk.bend != 0, S.point++; picture();
  { const i32 x = her_x(), d = x - px_; if (b > CTL && (d > 3 || d < -3)) jumps++; px_ = x; if (x < lo) lo = x; if (x > hi) hi = x; if (x < -20 || x > 34) out++; if (!wk.T) spots |= 1u << ((x + 24) / 8); }
  if (!wk.glance) look |= 1u << wk.gz; else us++; if (wk.bend == 2 && was != 2) { bends++; if (man_ < 5 << 8 || man_ > 11 << 8) far_++; } was = (u32)wk.bend; if (talk_ > 250 && sb.z != sb.to) stuck++; }
 { const u32 n = (u32)__builtin_popcount(spots), l = (u32)__builtin_popcount(look), ok = n > 2 && l > 3 && !jumps && !out && !far_ && !stuck && (bends > down || busy) && down <= min;
 printf("seed %u, %u minutes: %u places (%d..%d), looks at %u things, bends down %u times by herself and %u asked for, %u of them with him far off, %u jumps, %u out of the picture, he walks on %u: %s\n", seed, min, n, lo, hi, l, down, bends - down, far_, jumps, out, stuck, ok ? "fine" : "NOT RIGHT"); return !ok; } }
