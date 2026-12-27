/* what all of HOME's punches together cost: 40 s of sound with the heaviest stacks, beside none */
#include <stdio.h>
#include <time.h>
#include "../web/aft_web.c"
static double now(void) { struct timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
int main(void)
{
    static const struct { const char *n; u32 m; } C[7] = {{"nothing", 0}, {"BACK alone", 2}, {"AGAIN alone", 4}, {"five tones", 0xDC0}, {"BACK and the tones", 0xDC2}, {"BACK DOWN WARP and the tones", 0xFD2}, {"AGAIN BACK UP WARP and the tones", 0xFE6}}; static i16 o[BLK * 2]; u32 k, b, r;
    for (k = 0; k < 7; k++) { double best = 1e9; for (r = 0; r < 5; r++) { double t; web_dm_seed(5); web_boot(); for (b = 0; b < CTL * 10; b++) box_block(o); box_keys(0x5u << 24); if (C[k].m) punch(C[k].m << 12); t = now(); for (b = 0; b < CTL * 40; b++) box_block(o); t = now() - t; if (t < best) best = t; } printf("%-34s %.0f ms\n", C[k].n, best); }
    return 0;
}
