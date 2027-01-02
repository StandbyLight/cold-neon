/* the picture, pixel for pixel: keys, buttons, knobs and MIDI at random, all of the screen after every picture; one number for each minute. Two builds that print the same numbers look the same: ./a SEED MINUTES */
#include <stdio.h>
#include <stdlib.h>
#include "../web/aft_web.c"
static u32 r_; static u32 rr(void) { r_ ^= r_ << 13; r_ ^= r_ >> 17; r_ ^= r_ << 5; return r_ >> 4; }
int main(int c, char **a)
{
    u32 b, m, k, keys = 0, was = 0, held = 0; r_ = (u32)atoi(a[1]) * 2654435761u | 1u; web_dm_seed((u32)atoi(a[1])); web_boot();
    for (m = 0; m < (u32)atoi(a[2]); m++) {
        unsigned long long h = 1469598103934665603ull; u32 n = 0;
        for (b = 0; b < CTL * 60; b++) {
            if (b % 90u == 0) { k = rr() & 31; if (k < 27) keys ^= 1u << k; else if (k < 29) keys = 0; web_keys(keys); }
            if (b % 260u == 0) { if (held) held = 0; else if (rr() & 1) { held = 1u << rr() % 14u; if (rr() % 5u == 0) held |= 1u << rr() % 14u; } web_buttons(held); }
            if (b % 170u == 0) web_enc(rr() & 3u, (i32)(rr() % 7u) - 3);
            if (b % 7000u == 0) box_midi(0xB0, 26, rr() & 127);
            tick(); if (draws != was) { was = draws; n++; for (k = 0; k < 240 * 240; k++) h = (h ^ fb[k]) * 1099511628211ull; }
        }
        printf("%s.%u %u %016llx\n", a[1], m, n, h);
    }
    return 0;
}
