/* the sound, bit for bit: every key sound, song, knob, punch and event, played at random by hand; one number for each minute. Two builds that print the same numbers sound the same: ./a SEED MINUTES */
#include <stdio.h>
#include <stdlib.h>
#include "../web/aft_web.c"
int main(int c, char **a)
{
    u32 r = (u32)atoi(a[1]) * 2654435761u | 1u, b, m, k; static i16 o[BLK * 2]; u32 keys = 0; web_dm_seed((u32)atoi(a[1])); web_boot();
    for (m = 0; m < (u32)atoi(a[2]); m++) {
        unsigned long long h = 1469598103934665603ull; u32 drops = 0;
        for (b = 0; b < CTL * 60; b++) {
            if (b % 70u == 0) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; k = r >> 8 & 31; if (k < 27) keys ^= 1u << k; else if (k == 27) keys = 0; box_keys(keys); }
            if (b % 2100u == 0) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; box_midi(0xB0, 25, r >> 5 & 127); if (r >> 20 & 1) box_midi(0xB0, 20 + (r >> 21 & 3), r >> 24 & 127); }
            if (b % 9000u == 0) { box_midi(0xB0, 26, r >> 9 & 127); S.pas = r >> 3 & 3; if (!S.fly) passes(S.pas, r & 1); }
            if (b % 5000u == 0) box_midi(0xB0, 102 + r % 12u, r >> 6 & 127); if (b % 5000u == 900u) for (k = 0; k < 12; k++) box_midi(0xB0, 102 + k, 0);
            if (b % 16000u == 8000u) S.thunder = CTL * 9, S.ld = r >> 4 & 255;
            box_block(o); for (k = 0; k < BLK * 2; k++) h = (h ^ (u16)o[k]) * 1099511628211ull; for (k = 0; k < NV; k++) drops += vv[k].drop;
        }
        printf("%s.%u %016llx\n", a[1], m, h);
    }
    return 0;
}
