/* (the page with everything on it is left out: 0.26 has a menu there) two builds, the same hands: every sample of the sound and, every fourth of a second, the whole picture, as a checksum a stretch. Two versions that say the same are the same.  twin <evening> <seconds> [no pictures] */
#include <stdio.h>
#include <stdlib.h>
#include "../web/aft_web.c"
static u32 z; static u32 r_(u32 n) { z ^= z << 13; z ^= z >> 17; z ^= z << 5; return z % n; }
int main(int c, char **v)
{
    const u32 e = (u32)atoi(v[1]), secs = (u32)atoi(v[2]), nopic = c > 3; u32 b, i, hs = 2166136261u, hp = 2166136261u, keys = 0, but = 0, kt = 0, bt = 0, peak = 0;
    z = e * 2654435761u + 7u; web_dm_seed(e + 1u); web_boot();
    for (b = 0; b < CTL * secs; b++) {
        if (e) {                                             /* evening 0: nobody touches it */
            if (b >= kt) { u32 n = r_(4); keys = 0; while (n--) keys |= 1u << r_(27); box_keys(keys); kt = b + CTL / 8 + r_(CTL * 3); }
            if (b >= bt) { if (but && r_(3)) but = 0; else but = 1u << r_(14) | (r_(3) ? 0 : 1u << r_(14)); if (!(e & 1) && r_(2)) but |= 1u << 13; box_buttons(but); bt = b + CTL / 10 + r_(CTL * 2); }
            if (!r_(CTL / 3)) { const u32 r = r_(5); const i32 n = (i32)r_(25) - 12; if (ui_is() != UI_ALL) box_knob(r, n); }
            if (!r_(CTL * 4)) web_midi(0xB0, r_(128), r_(128));
        }
        { const u32 was = draws; if (nopic) box_block(blk); else tick(); for (i = 0; i < BLK * 2; i++) { hs = (hs ^ (u16)blk[i]) * 16777619u; if ((u32)abs(blk[i]) > peak) peak = (u32)abs(blk[i]); }
          if (draws != was && draws % 5u == 0 && uw.shown != UI_ALL + 1) for (i = 0; i < 240 * 240; i++) hp = (hp ^ fb[i]) * 16777619u; }
        if ((b + 1) % (CTL * 20) == 0) printf("%u: %3u s  sound %08x  picture %08x  loudest %u\n", e, (b + 1) / CTL, hs, hp, peak);
    }
    return 0;
}
