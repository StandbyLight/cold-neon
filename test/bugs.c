/* things that were wrong once (found by reading, 2026-12-23), each done on purpose */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static i32 pk, bend, h1[2], h2[2]; static u32 bad;
static void go(double s) { u32 b, k, n = (u32)(s * CTL); for (b = 0; b < n; b++) { box_block(o_); for (k = 0; k < BLK * 2; k++) { i32 x = o_[k], a = x < 0 ? -x : x, d = x - 2 * h1[k & 1] + h2[k & 1]; if (d < 0) d = -d; if (a > pk) pk = a; if (d > bend) bend = d; h2[k & 1] = h1[k & 1]; h1[k & 1] = x; } if (b % 35 == 0) picture(); } }
static void ck(int ok, const char *s, double v, double w) { printf("  %s %s: %.4f (%.4f)\n", ok ? "ok  " : "FAIL", s, v, w); bad += !ok; }
static void boot(u32 s) { u32 i; web_dm_seed(s * 7919u); for (i = 0; i < NV; i++) M.kkey[i] = 0; bx.midi = bx.keys = bx.btn = 0; M.keys = 0; web_boot(); M.inst = 0; M.spread = 0; S.pause = 0; ui.page = UI_NOW; go(15 + s); pk = bend = 0; }
int main(void)
{
    u32 s, k; i32 a, b; double w = 0, v = 0, r = 0;
    for (s = 1; s <= 8; s++) { boot(s); box_knob(1, 1); for (k = 0; k < 5; k++) { box_keys(1u << (k * 4)); go(.4); } box_keys(0); go(.3); pk = bend = 0; go(1); a = pk, b = bend; box_knob(1, -1); pk = bend = 0; for (k = 0; k < 5; k++) { box_keys(1u << (k * 4)); go(.3); } if (pk > w) w = pk; if (bend > v) v = bend; box_keys(0); go(2); }
    ck(w < 26000 && v < 1200, "GLASS, then BRASS on the same voices: peak, bend", w / 32768, v / 32768);
    for (w = v = 0, s = 1; s <= 8; s++) { boot(s); box_knob(1, 1); box_keys(0x11111); go(14); box_keys(0); go(.1); box_knob(1, 1); pk = bend = 0; box_keys(0x22222); go(1.5); if (pk > w) w = pk; if (bend > v) v = bend; box_keys(0); }
    ck(w < 26000 && v < 1200, "GLASS that died under the finger, then A HUM: peak, bend", w / 32768, v / 32768);
    for (w = 0, s = 1; s <= 8; s++) { boot(s); go(1); bend = 0; go(3); a = bend; bend = 0; for (k = 0; k < 6; k++) { box_knob(2, 1); go(.35 + .07 * k); } if (bend - a > w) w = bend - a; }
    ck(w < 300, "PRESETS turned six times in a row: extra bend", w / 32768, 0);
    for (w = 0, s = 1; s <= 8; s++) { boot(s); box_buttons(1u << B_GLO); go(.1); box_buttons(0); go(2.4); box_buttons(1u << B_GLO); go(.1); box_buttons(0); go(1.1); a = bend; bend = 0; go(.4); if (bend - a > w) w = bend - a; }
    ck(w < 300, "GLO again while it thunders: extra bend", w / 32768, 0);
    {   u32 at[3], n = 0, t = 0, was; boot(3); M.spread = 2; M.nph = 0; M.t = ms(3000); M.len = ms(14000); was = M.bellat; box_keys(1u << 7); for (; t < CTL && n < 2; t++) { u32 q = M.bellat; go(1.01 / CTL); if (M.bellat != q) { u32 z = M.bellat - q; while (z-- && n < 2) at[n++] = t; } } box_keys(0); (void)was;
        ck(n == 2 && at[0] > CTL / 10 && at[1] > at[0] + CTL / 10, "ARP: the second and third note come one after the other, s", n ? at[0] / 689. : -1, n > 1 ? at[1] / 689. : -1); }
    {   u32 q, n = 0; boot(3); M.spread = 2; M.t = 0; M.len = ms(60000); M.nph = 0; { u32 own = cmask(CH()); for (k = 0; k < 27 && !(own >> ((53 + k) % 12) & 1); k++) ; } q = M.bellat; for (s = 0; s < 14; s++) { box_keys(1u << k); go(.25); box_keys(0); go(.25); } go(1); n = M.bellat - q; M.spread = 0; ck(n == 28, "ARP: fourteen keys in one chord give 28 more notes", n, 28); }
    boot(3); box_midi(0x90, 75, 100); go(.2); M.oct = 1; box_midi(0x80, 75, 0); go(.2); ck(!M.keys, "a MIDI key let go after the octave was changed", M.keys, 0); M.oct = 0; bx.midi = 0; keys_now(0);
    boot(3); box_midi(0x90, 84, 100); box_midi(0x90, 96, 100); box_midi(0x80, 96, 0); go(.1); ck(M.keys != 0, "two MIDI notes on one key, one let go: the other stays", M.keys, 0); bx.midi = 0; keys_now(0);
    boot(3); { u32 good = 0; static const u8 V[8] = {0, 127, 50, 0, 90, 43, 42, 127}; for (k = 0; k < 8; k++) { box_midi(0xB0, 25, V[k]); go(.1); good += M.inst == V[k] * INSTS / 128; } for (k = 0; k < 8; k++) { box_midi(0xB0, 26, V[k]); go(.1); good += M.mv == V[k] * MOVES / 128; } box_midi(0xB0, 26, 127); go(3); a = M.count; r = M.age; box_midi(0xB0, 26, 120); ck(good == 16 && M.mv == MOVES - 1 && M.count == (u32)a, "CC 25 and 26: your sound, the movement; the same place again changes nothing", good, 16); }
    for (w = 0, s = 1; s <= 8; s++) { boot(s); go(1); bend = 0; go(3); a = bend; bend = 0; for (k = 0; k < 40; k++) { box_midi(0xB0, 20 + k % 4, k * 37 & 4 ? 127 : 0); go(.08); } if (bend - a > w) w = bend - a; } ck(w < 900, "a controller that jumps, all four knobs: extra bend", w / 32768, 0);
    boot(3); M.age = CTL * 60 * (12 * 60 - 131 + 5); go(.2); ck(strstr(uw.l[1], "3:") == uw.l[1] && strstr(uw.l[1], "AM") != 0, "after ten hours it is night, the fourth of them (0.25: it goes round)", 0, 0); printf("     it says %s\n", uw.l[1]);
    boot(3); box_buttons(1u << B_OD | 1u << B_OU); go(.1); box_buttons(0); box_buttons(1u << B_OD | 1u << B_OU); go(.1); box_buttons(0); { double t = 0; box_buttons(1u << B_OD | 1u << B_OU); go(.1); box_buttons(0); ui_next(); box_knob(0, -2); while (ui_is() > UI_ALONE && t < 60) go(.1), t += .1; ck(t > 29 && t < 31, "a volume page stays half a minute", t, 30); }
    boot(3); M.nph = 0; M.t = ms(1000); M.len = ms(14000); phrase(M.t, 64, 1, 0); go(.6); r = vv[V_LEAD].gate; M.nph = 0; phrase(M.t + 100, 74, 1, 1); go(3); ck(r && !vv[V_LEAD].gate, "a tune cut short by bells doesn't hang on its note", vv[V_LEAD].gate, 0);
    boot(3); M.age = 0x7FFFFFF0; go(.2); ck(M.age > CTL * 8, "after 36 days it is still at it", M.age, 0);
    printf("things that were wrong once: %u wrong\n", bad); return bad != 0;
}
