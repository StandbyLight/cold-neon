/* live SEED: how many of her points are ever in view, in each half, at the worst: every pose, turned every way she can be, wherever she stands, walking, wide and near */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../web/aft_web.c"
int main(int c, char **v) { const u32 seed = atoi(v[1]); u32 b, k, m0 = 0, m1 = 0, mt = 0, s; i16 o[BLK * 2]; static half_t h[2]; static i8 z1[40 * GR]; static u8 c1[40 * GR];
 srand(seed); web_dm_seed(seed); web_boot(); for (b = 0; b < CTL * 12; b++) { box_block(o); if (b % 18 == 0) picture(); }
 for (s = 0; s < 30000; s++) { for (k = 0; k < A_N; k++) { const u32 p = rand() % 6, q = rand() % 6, w = rand() % 257; ps.a[k] = (i32)(((i64)(POSE[p][k] * (256 - w) + POSE[q][k] * w) * (k == A_DOWN ? 4096 : 11651)) >> 8); } F.yaw = (rand() % 24000 - 12000) << 16; F.hyaw = (rand() % 16000 - 8000) << 16; F.scat = 0; F.glitch = 0; G.ox = OX - 17 + rand() % 49; G.gx = clampi(G.ox - 80, 0, 80); wk.leg = rand() % 5000 - 2500; wk.lift = rand() % 5000 - 2500; F.rip = rand() & 1 ? 400 : 0; F.ripy = rand() % 240; F.t = rand() % 100000;
  if (s % 3 == 0) for (k = 0; k < A_N; k++) ps.a[k] = POSE[s / 3 % 6][k] * (k == A_DOWN ? 4096 : 11651);
  for (k = 0; k < 240; k++) line_[k] = 2;
  place(); h[0] = (half_t){zg, cell, 0, FAR_LIVE, 0, FAR_CUT, 0, FAR_HALF, 0}; h[1] = (half_t){z1, c1, FAR_LIVE, FAR_LIVE2, FAR_CUT, FAR_PARTS, FAR_HALF, FIG_N, 0}; some_points(&h[0]); some_points(&h[1]); if (h[0].n > m0) m0 = h[0].n; if (h[1].n > m1) m1 = h[1].n; if (h[0].n + h[1].n > mt) mt = h[0].n + h[1].n; }
 printf("seed %u: of %u + %u at most %u + %u, together %u; room for %u + %u; %s\n", seed, (u32)FAR_HALF, (u32)(FIG_N - FAR_HALF), m0, m1, mt, (u32)FAR_LIVE, (u32)FAR_LIVE2, m0 < FAR_LIVE && m1 < FAR_LIVE2 ? "all fit" : "some are left out"); return 0; }
