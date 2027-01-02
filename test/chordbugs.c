/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* What a review found before 1.1.0, each once more: your own chords with the band off, faded out or closing down, and taking back. (test/own.c and test/chordpage.c have the rest) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static u32 bad, nr; static void ck(int ok, const char *s, i32 v) { nr++; if (!ok) bad++, printf("  WRONG: %s (%d)\n", s, v); }
static i32 fell; static void go(double s) { u32 b, n = (u32)(s * CTL); for (b = 0; b < n; b++) { const i32 was = S.shut; box_block(o_); if (was - S.shut > fell) fell = was - S.shut; } }
static void tap(u32 b) { box_buttons(1u << b); go(.1); box_buttons(0); go(.1); }
static void open_(void) { box_buttons(1u << B_OD | 1u << B_OU); go(.12); box_buttons(0); go(.1); box_knob(0, 1); box_knob(0, 1); go(.1); }
static void shut_(void) { ui.nav = ui.page = ui.hp = 0; go(.1); }
static void start(u32 s) { memset(&own, 0, sizeof own); memset(&oh, 0, sizeof oh); web_dm_seed(s * 7919u); web_boot(); bx.btn = bx.hb = 0; ui.nav = ui.hp = ui.page = 0; S.pause = 0; S.out = 0; go(2); own_on(1); go(2); }
static u32 mine(void) { u32 k, n = 0; for (k = V_KEY; k < NV; k++) n += M.kkey[k] && vv[k].on && vv[k].gate; return n; }
int main(void)
{
    u32 s, k, b, m;
    for (s = 1; s < 7; s++) {        /* the band off for a while, a tune of one's own, and a hand on the page: the tune's note ends as it would have */
        start(s); tap(B_PLAY); go(60); open_(); tap(B_EDIT); for (b = 0; b < CTL * 8 && !vv[V_LEAD].gate; b++) box_block(o_); ck(vv[V_LEAD].gate, "a tune with the band off", (i32)s); box_knob(3, 1); for (b = 0; b < CTL * 40 && vv[V_LEAD].gate; b++) { box_block(o_); if (b % CTL == 0) ui.vt = CTL * UI_ALL_S; }
        ck(b < CTL * 20, "band off, KNOB 1: a note of the tune hangs, seconds", (i32)(b / CTL));
        start(s); tap(B_PLAY); tap(B_ARP); go(60); open_(); for (k = 0; k < 4; k++) { box_keys(1u << 3 | 1u << (7 + k) | 1u << (12 + k)); go(.15); box_keys(0); go(.15); } go(12); for (k = b = 0; k < M.nph; k++) b += !M.ph[k].on; ck(!b, "band off, ARP: notes left waiting", (i32)b);
    }
    for (m = 0; m < 8; m++) {        /* everything closes down over one chord, and a hand on the page opens it: not at a stroke */
        start(20 + m); move_to(m, 500); go(4); for (b = 0; b < CTL * 200 && !(M.quiet > CTL * 9); b++) box_block(o_); own.wait = 0; M.shut = M.shuts = 1; M.t = 0; go(M.len / (double)CTL * .8); k = (u32)S.shut; open_(); M.shut = 1; M.t = M.len * 8 / 10; go(.02); fell = 0; box_knob(3, 1); go(3); ck(fell < 200, "KNOB 1 while the song closes down: how far it opens in one block", fell); ck(S.shut < 300, "and then it is open", S.shut);
    }
    for (s = 30; s < 36; s++) {      /* CHORD SOUND with the band off: heard when it comes back */
        start(s); tap(B_PLAY); go(3); pad_pick(M.mv == 0 ? 2 : 1); { const u32 want = PK[own.pad].k; tap(B_PLAY); go(1); for (k = b = 0; k < V_LEAD; k++) b += vv[k].on && vv[k].gate && vv[k].kind != want; ck(!b, "CHORD SOUND with the band off: voices on the old one", (i32)b); }
    }
    start(40); S.out = 2; go(4); b = M.ch; box_keys(1u << 1); go(.3); ck(mine() == 1, "the band faded out: the second key plays a note", (i32)mine()); box_keys(0); go(.3); ck(!mine(), "and it ends", 0); S.out = 0; go(3); box_keys(1u << 1); go(.3); ck(M.ch == 1 && !mine(), "back again: it brings the chord", M.ch); box_keys(0);
    start(41); s_turn(S_OCLR, 1); go(.2); ck(!own.m, "cleared", own.m); open_(); box_knob(3, 1); go(.2); box_knob(5, 1); go(.2); shut_(); s_turn(S_OCLR, -1); ck(own.m == 4, "CLEAR CHORDS, a look at the page, and back: they are there again", own.m);
    start(42); s_turn(S_OCLR, 1); open_(); box_keys(7u << 4); go(.1); box_keys(0); go(.2); shut_(); s_turn(S_OCLR, -1); ck(own.m == 1, "but not over a new chord", own.m);
    start(43); open_(); box_knob(6, 1); go(.2); s_turn(S_OWN, -1); go(.2); ck(!own.n, "off", own.n); tap(B_HOME); ck(own.n == 4, "taking a change back is heard: they are on", own.n);
    printf("what the review found, %u checks: %u wrong\n", nr, bad); return bad != 0;
}
