/* what a figure costs: figcost -> ms for 2000 figures, all and the half that can be done elsewhere */
#include <stdio.h>
#include <time.h>
#include "../web/aft_web.c"
static double now_(void) { struct timespec t; clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
int main(void) { u32 i; i16 o[BLK * 2]; double a, b; web_dm_seed(3); web_boot(); for (i = 0; i < CTL * 20; i++) { box_block(o); if (i % 18 == 0) picture(); }
    a = now_(); for (i = 0; i < 2000; i++) { F.yaw += 9000000; figure(); } b = now_(); printf("a figure: %.3f ms here\n", (b - a) / 2000);
#if FIGV == 5
    { static i8 z[40 * GR]; static u8 c[40 * GR]; static half_t h; h = (half_t){z, c, FAR_LIVE, FAR_LIVE2, FAR_CUT, FAR_PARTS, FAR_HALF, FIG_N, 0}; a = now_(); for (i = 0; i < 2000; i++) some_points(&h); b = now_(); printf("the second core's half: %.3f ms\n", (b - a) / 2000); }
#endif
    a = now_(); for (i = 0; i < 2000; i++) picture(); b = now_(); printf("a whole picture: %.3f ms\n", (b - a) / 2000); return 0; }
