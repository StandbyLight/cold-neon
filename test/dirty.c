/* only what changed is drawn again. Is the rest really as it would be? The same evening, everything touched, once with all of the picture made anew every time (-DEVERYTHING); test/dirty.sh compares them */
#include <stdio.h>
#include <stdlib.h>
#include "../web/aft_web.c"
int main(int c, char **v)
{
    const u32 seed = c > 1 ? (u32)atoi(v[1]) : 1; u32 t, i, n = 0, r = seed * 7919u, last = 0; i16 o[BLK * 2]; web_dm_seed(seed); web_boot();
    for (t = 0; t < CTL * 100; t++) {
        const u32 k = t % (CTL * 2), w = t / (CTL * 2);
        if (seed > 9) {                  /* the menu, page by page, and keys pressed harder and eased */
            if (k == 10) box_buttons(1u << (w & 1u ? B_LFO : B_OD)); if (k == 700) box_knob(0, w % 5 == 4 ? -1 : 1 + (i32)(w % 4u)); if (k == 760) box_buttons(0); if (k > 800 && k % 90 == 0) box_knob(3 + k / 90 % 4u, (i32)(w % 5u) - 2); if (k == 300) box_keys(0x1010u << (w & 7u)); if (k == 1250) box_keys(0);
            if (k > 300 && k < 1250 && k % 20 == 0) { u32 z = (k * (3u + w % 5u)) / 20u % 254u; for (i = 0; i < 20; i++) web_press(i, z < 128 ? z : 254 - z); }
        } else if (seed > 5) {                  /* the pages: every button held, its knobs turned, HOME in between, the battery, the volumes, the night's end */
            if (k == 5) r = r * 1103515245u + 12345u, bat_ = w % 3 ? (i32)(r >> 20 & 127u) - 10 : bat_; if (k == 10) box_buttons(1u << (r >> 16) % 14u); if (k > 400 && k < 900 && k % 60 == 0) box_knob(3 + (r >> 9) % 4u, (i32)(k / 60 & 1u) * 4 - 1);
            if (k == 920 && w & 1u) box_buttons(bx.hb | 1u << B_HOME); if (k == 960) box_buttons(0); if (w % 4 == 2 && k == 980) box_buttons(1u << B_OD | 1u << B_OU); if (w % 4 == 2 && k == 1000) box_buttons(0); if (k == 1100) box_keys(0x1010u << (r >> 22 & 7u)); if (k == 1300) box_keys(0);
            if (w == 40 && k == 0) S.sli = 1, S.slT = CTL * 300, S.sl = CTL * 5; if (w == 45 && k == 0) box_knob(4, 2);
        } else {
        if (k == 10) { r = r * 1103515245u + 12345u; const u32 z = r >> 16; static const u8 B[8] = {B_GLO, B_REC, B_GLO, B_REC, B_HOME, B_HOME, B_ENV, B_EDIT};
            box_buttons(1u << B[z & 7u]); if ((z & 7u) < 4) box_knob(0, 1); if ((z & 7u) == 4 || (z & 7u) == 5) box_keys(1u << (z >> 3) % 24u); }
        if (k == 60) box_buttons(0); if (k == 90) box_keys(w % 3 == 0 ? 0x1010u << (r >> 20 & 7u) : 0); if (k == 200) box_keys(0);
        if (k == 220) box_knob(1 + (r >> 24 & 3u), (i32)(r >> 27 & 15u) - 5); if (k == 260 && w % 7 == 3) { box_buttons(1u << B_OD | 1u << B_OU); } if (k == 270) box_buttons(0);
        }
        box_block(o); if (t % 18 == 0) { u32 h = 2166136261u; pic_dt = 10u + n * 7u % 13u; picture(); for (i = 0; i < 57600; i++) h = (h ^ fb[i]) * 16777619u; printf("%u %u %08x\n", seed, n++, h); last = h; }
    }
    (void)last; return 0;
}
