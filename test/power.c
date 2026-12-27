/* HOME, the city's power: does the blackout leave the tune, the rain and the player, is HOME and a knob a setting, is a tap the last punch for as long as it is set to last, and is everything as before
 * afterwards? (what the punches themselves do: test/punch.c) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../web/aft_web.c"
static i16 o_[BLK * 2];
static void go(double s) { u32 b, n = (u32)(s * CTL); for (b = 0; b < n; b++) { box_block(o_); if (b % 35 == 0) picture(); } }
static u32 held(void) { u32 b, n = 0; for (b = 0; b < CTL * 8; b++) { box_block(o_); if (b % 35 == 0) picture(); n += pw_down() != 0; } return n * 100 / CTL; }
int main(void)
{
    u32 s, bad = 0, T[3] = {0}; double left = 0;
    for (s = 1; s <= 12; s++) {
        u32 b, k, i, h; web_dm_seed(s * 7919u); web_boot(); for (b = 0; b < 4; b++) ui.pwr[b] = 50; ui.page = UI_NOW; go(20 + s);
        for (i = 0; i < 3; i++) { ui.pwr[2] = (u8)(i * 50); box_buttons(1u << B_HOME); go(.1); box_buttons(0); T[i] += held(); } ui.pwr[2] = 50;
        go(2); if (S.dark || S.sur || pw.sag || pw.cut[0] != 4096 || Pq != 8 || S.tr || pw.mode) bad++, printf("seed %u: not as before after a tap: %d %d %d %d\n", s, S.dark, S.sur, pw.sag, pw.cut[0]);
        {   static const u8 WHO[4] = {0, 6, 2, 1}; static const u8 PQ[4] = {6, 4, 2, 0}; box_buttons(1u << B_HOME); go(2.1);      /* one after the other, two seconds apart */
            for (i = 0; i < 4; i++, go(2)) for (h = 0; h < 4; h++) if (h <= i ? vg[WHO[h]] > 700 : vg[WHO[h]] < 4000) bad++, printf("seed %u, step %u: group %u at %d\n", s, i, WHO[h], vg[WHO[h]]); else if (Pq != PQ[i] && h == 0) bad++, printf("seed %u, step %u: light %d\n", s, i, Pq);
            if (vg[1] > 60 || vg[3] < 4000 || vg[4] < 4000 || vg[5] < 4000 || S.dark < 32000) bad++, printf("seed %u: at the end %d %d %d %d\n", s, vg[1], vg[3], vg[4], vg[5]);
            { double a = 0; for (b = 0; b < CTL * 4; b++) { box_block(o_); for (k = 0; k < BLK * 2; k++) a += o_[k] * (double)o_[k]; } left += 10 * log10(a / (CTL * 4. * BLK * 2) / 1073741824.) / 12; }
            box_buttons(0); go(9); if (S.out || S.dark || S.wake || pw.cut[1] != 4096 || vg[0] != vgt[0] || Pq != 8) bad++, printf("seed %u: the power did not come back: %d %d %d\n", s, S.dark, S.wake, vg[0]); }
        {   const i32 was0 = bx.kn[0]; box_buttons(1u << B_HOME); go(.2); box_knob(3, 4); go(3);       /* HOME and a knob: a setting, not a blackout, and not the hall */
            if (S.out || vg[0] < 4000 || ui.pwr[0] != 70 || bx.kn[0] != was0 || ui.page != UI_POWER) bad++, printf("seed %u: HOME and a knob: %d %d %d\n", s, S.out, ui.pwr[0], ui.page); box_buttons(0); go(.1); if (S.sur || pw_down()) bad++, printf("seed %u: it punched after a knob\n", s); }
        {   box_keys(1u << 3); go(.1); box_buttons(1u << B_HOME); go(.2); box_keys(1u << 3 | 1u << 7); go(2);       /* a key that is down plays on; one that comes while HOME is down punches, and is no note, and there is no blackout */
            if (S.out || M.keys != 1u << 3 || pw.keys != 1u << 7) bad++, printf("seed %u: HOME and a key: %d %x %x\n", s, S.out, M.keys, pw.keys);
            box_buttons(0); go(1); if (pw.keys != 1u << 7 || pw.tap > 0) bad++, printf("seed %u: the punch went with HOME, not with the key\n", s); box_keys(0); go(6); if (pw.keys != 1u << 7 || bx.lat != 1u << 7 || M.keys || !(S.fxl >> 7 & 1u)) bad++, printf("seed %u: it does not stay\n", s);
            box_keys(1u << 7); go(.3); if (M.keys != 1u << 7) bad++, printf("seed %u: the key does not play while its punch stays\n", s); box_keys(0); go(.2);
            box_buttons(1u << B_HOME); go(.1); box_keys(1u << 9); go(.1); box_buttons(0); go(.1); box_keys(0); go(.5); if (bx.lat != (1u << 7 | 1u << 9)) bad++, printf("seed %u: two do not stay: %x\n", s, bx.lat);      /* another one beside it */
            box_buttons(1u << B_HOME); go(.1); box_keys(1u << 21); go(.1); box_buttons(0); go(.1); box_keys(0); go(.5); if (bx.lat != (1u << 7 | 1u << 21)) bad++, printf("seed %u: hard does not take gently's place: %x\n", s, bx.lat);
            box_buttons(1u << B_HOME); go(.1); box_keys(1u << 7); go(.1); box_keys(0); go(.1); box_buttons(0); go(.5); if (bx.lat != 1u << 21 || M.keys) bad++, printf("seed %u: it can't be taken back: %x\n", s, bx.lat);
            box_buttons(1u << B_HOME); go(.1); box_buttons(0); go(3); if (bx.lat || pw.keys || pw_down() || pw.mode || S.fxl) bad++, printf("seed %u: a tap does not end them: %x\n", s, bx.lat);
            box_buttons(1u << B_HOME); go(1.2); if (!S.out) bad++, printf("seed %u: no blackout\n", s); box_keys(1u << 5); go(.3); if (S.out) bad++, printf("seed %u: a punch does not end the blackout\n", s); box_keys(0); box_buttons(0); go(4); if (S.out || S.dark || pw.cut[0] != 4096) bad++, printf("seed %u: not as before after that\n", s); }
    }
    for (s = 0; s < 3; s++) T[s] = (T[s] + 6) / 12;
    printf("a tap lasts %.1f, %.1f, %.1f s (1.0, 1.4, 3.0 wanted); after eight seconds of holding, rain and city are left: %.1f dB\n", T[0] / 100., T[1] / 100., T[2] / 100., left);
    if (abs((int)T[0] - 100) > 5 || abs((int)T[1] - 140) > 8 || abs((int)T[2] - 300) > 10) bad++;
    printf("HOME, twelve evenings; %u wrong\n", bad); return bad != 0;
}
