/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* Small things that hands found in 1.0.3 and a screen that said something else than what was so */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static u32 bad; static void ck(int ok, const char *s) { printf("  %s %s\n", ok ? "ok  " : "FAIL", s); bad += !ok; }
static void go(double s) { u32 b, n = (u32)(s * CTL); for (b = 0; b < n; b++) { box_block(o_); if (b % 28 == 0) picture(); } }
static void boot(u32 s) { web_dm_seed(s * 7919u); web_boot(); bx.btn = bx.hb = bx.lat = bx.hall = bx.hk = bx.keys = bx.pun = 0; keys_are(); S.pause = S.out = S.asleep = 0; M.spread = M.vibr = M.come = M.stay = M.inst = 0; M.oct = 0; ui.nav = ui.hp = ui.page = 0; go(14); }
static void tap(u32 b) { box_buttons(1u << b); go(.1); box_buttons(0); go(.1); }
static i32 heard(i32 *rel) { u32 k; for (k = V_KEY; k < NV; k++) if (vv[k].on && M.kkey[k]) { *rel = vv[k].rel; return vv[k].vib; } return -1; }
int main(void)
{
    i32 a, b, r, q; u32 k, n, w, mv, key; char t[120]; static u16 one[240 * 240];
    boot(1); box_buttons(1u << B_HOME); go(.2); box_keys(1u << 6); go(.3); box_buttons(0); go(.3); ck(bx.lat != 0, "HOME let go before an effect's key: it stays"); tap(B_HOME); ck(!bx.lat && !(lab.d && !strncmp(lab.d, "STAYS", 5)), "HOME tapped with that key still down: off, and the screen doesn't say that it stays"); box_keys(0); go(1); ck(!S.fx && !bx.lat, "and nothing is left on");
    boot(2); box_keys(0x91); go(1.5); a = heard(&r); tap(B_LFO); b = heard(&r); ck(b != a && b == vib_now(), "LFO tapped: the notes that are held tremble too"); tap(B_LFO); tap(B_LFO); ck(heard(&r) == a, "and stop with it");
    heard(&r); tap(B_ENV); heard(&q); ck(q != r, "ENV tapped: they fade out as it says"); tap(B_ENV); heard(&q); ck(q == r, "and as before again"); box_keys(0);
    for (n = w = mv = 0; mv < MOVES; mv++) { boot(mv + 50); if (M.mv != mv) { move_to(mv, 500); go(3); } for (key = 0; key < 27; key++) for (k = 0; k < MV[mv].n; k++) { u32 i; M.ch = (u8)k; M.oct = -2; M.spread = 3; M.nph = 0; box_keys(1u << key); for (i = 0; i < M.nph; i++) { n++; w += !(cmask(CH()) >> M.ph[i].note % 12u & 1u); } box_keys(0); M.nph = 0; } }
    sprintf(t, "ARP two octaves down: %u of %u added notes don't belong to the chord", w, n); ck(n > 2000 && !w, t);
    boot(4); tap(B_PLAY); go(2); S.sli = 1; S.slT = CTL * 300; S.sl = CTL; go(2); k = S.asleep; box_keys(1u << 5); go(.05); ck(k && !S.asleep && S.pause && !strcmp(lab.s, "THE CITY IS BACK"), "woken with the band off: it doesn't say that the band is back"); box_keys(0);
    boot(5); ui_next(); s_turn(S_OUT, 1); go(8); k = S.out; s_turn(S_FX + 6, 1); go(3); ck(k == 2 && !S.out && vg[0] > 0, "the band faded out in the full list: an effect set in that list brings it back");
    boot(5); ui_next(); s_turn(S_OUT, 1); go(8); ui.nav = 0; tap(B_PLAY); go(3); tap(B_PLAY); ck(!strcmp(lab.s, "BAND ON"), "faded out, PLAY tapped twice: BAND ON"); go(5); ck(!S.out && !S.pause && vg[0] > 0, "and it is heard");
    boot(6); ui_next(); while (ui_is() != UI_ALL || MEN_) nav_goes(1); go(.5); box_buttons(1u << B_HOME); go(.1); box_buttons(1u << B_HOME | 1u << B_OD); S.rain = S.rain; go(.1); pic_dt = 0; picture(); memcpy(one, fb, sizeof one); for (k = 0; k < 225; k++) thash[k] = ~thash[k]; cwas = 0xFFFFFFFFu; picture();
    for (n = 0, k = 212 * 240; k < 234 * 240; k++) n += k % 240 < 130 && one[k] != fb[k]; sprintf(t, "HOME and then OCT- on SETTINGS: the last line is drawn whole (%u points differ)", n); ck(!n, t);
    printf("hands: %u wrong\n", bad); return bad != 0;
}
