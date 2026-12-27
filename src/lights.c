/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* The lights under the keys and the buttons: one colour, but each its own level, 0..64 of lit, | 128 the faint glow under it (the FM-1's own way of
 * saying it: fm1_led_lv, bsp/boards/fm1/fm1_input.h). From quiet to loud:
 *   the glow      a note that sounds good over what is playing
 *   a little more a note that is in the chord
 *   for a moment  a drop of rain (KNOB 2: none at 0); something passing, from one end to the other
 *   lit           a key that is down */
#define LV_N 41
static u8 lv[LV_N]; static struct { u8 key; i16 e; } dp_[4]; static u32 dpn, lrng = 0x1D872B41u;
static u32 lrnd(void) { lrng ^= lrng << 13; lrng ^= lrng >> 17; lrng ^= lrng << 5; return lrng; }      /* (its own dice: the lights change nothing in the music) */
static void lights(u32 lit, u32 down)    /* every 8 blocks (12 ms): buttons that are lit, buttons that are down. While HOME is held the keys are its punches: the gentle ones glow, the hard ones a little more */
{
    const u32 dk = S.dark > 24000;       /* no power: only what is touched, and the rain */
    u32 k, own = S.pause || dk ? 0 : cmask(CH()), good = S.pause || dk ? 0 : okmask(CH()); i32 q[27], amt = S.pause ? 0 : S.rain >> 8;
    for (k = 0; k < 27; k++) { u32 pc = 1u << ((53 + k) % 12); q[k] = own & pc ? 6 : 0; }
    if (amt > 3 && lrnd() % 9000u < (u32)amt * 6u) { dp_[dpn & 3].key = (u8)(lrnd() % 27u); dp_[dpn++ & 3].e = (i16)(1200 + (i32)(lrnd() % 1300u)); }      /* at most about seven a second */
    for (k = 0; k < 4; k++) if (dp_[k].e > 40) { q[dp_[k].key] += dp_[k].e * 26 / 2500; dp_[k].e -= dp_[k].e / 14 + 1; }
    if (S.fly > 0 && !S.pause) {
        i32 T = S.flyT, x = ((T - S.fly) * 2 - T) * 230 / T * S.flyp + 130;                                    /* tenths of a key: it comes from beyond one end and goes beyond the other */
        for (k = 0; k < 27; k++) { i32 d = (i32)k * 10 - x, w = 900 - d * d; if (w > 0) q[k] += w * 34 / 900; }
    }
    for (k = 0; k < 27; k++) {
        u32 pc = 1u << ((53 + k) % 12);
        lv[14 + k] = M.keys >> k & 1 ? 64 : (u8)(clampi(q[k], 0, 48) | ((own | good) & pc ? 128 : 0));
    }
    if (pw.home) for (k = 0; k < 27; k++) lv[14 + k] = k < 12 || k > 23 ? 128 : 136;
    for (k = 0; k < 27; k++) if (pw.keys >> k & 1u) lv[14 + k] = 64;
    for (k = 0; k < 14; k++) lv[k] = ((dk ? 0 : lit) | down) >> k & 1 ? 64 : dk ? 0 : 128;
}
