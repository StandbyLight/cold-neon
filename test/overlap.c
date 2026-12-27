/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* no two pieces of text in the same place: from power-on, with and without a hand that is there early, then every page, the menu, HOME's list and what is said when something is turned; with a number from 8 on, somebody who presses, turns, plugs in and unplugs at random, and everything on every page of the menu. Words in a line stand at least four pixels apart, and inside the screen */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TEXT_LOG
typedef struct { int x0, y0, x1, y1, a; char s[40]; } tl_t; static tl_t tl_[512]; static int tl_n; static void tl_add(int x, int y, int w, int h, const char *s, int a) { int k; if (a < 3 || !*s || tl_n > 511) return; for (k = 0; k < tl_n; k++) if (tl_[k].x0 == x && tl_[k].y0 == y && !strcmp(tl_[k].s, s)) return; tl_[tl_n].x0 = x; tl_[tl_n].y0 = y; tl_[tl_n].x1 = x + w; tl_[tl_n].y1 = y + h; tl_[tl_n].a = a; snprintf(tl_[tl_n++].s, 40, "%s", s); }
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static u32 bad, pics, texts; static const char *where = "";
static void look(void)
{
    int i, j; for (i = 0; i < tl_n; i++) for (j = 0; j < i; j++) { const tl_t *a = &tl_[i], *b = &tl_[j]; if (a->x0 < b->x1 + 4 && b->x0 < a->x1 + 4 && a->y0 + 2 < b->y1 - 2 && b->y0 + 2 < a->y1 - 2) { if (bad++ < 12) printf("  FAIL %s, %.1f s: \"%s\" and \"%s\", %d apart\n", where, (double)M.age / CTL, a->s, b->s, a->x0 > b->x0 ? a->x0 - b->x1 : b->x0 - a->x1); } }
    for (i = 0; i < tl_n; i++) if (tl_[i].x0 < 0 || tl_[i].x1 > 236) { if (bad++ < 12) printf("  FAIL %s: \"%s\" stands %d..%d\n", where, tl_[i].s, tl_[i].x0, tl_[i].x1); }
    pics++; texts += tl_n; tl_n = 0;
}
static void go(double s) { u32 b, n = (u32)(s * CTL); for (b = 0; b < n; b++) { box_block(o_); if (b % 28 == 0) { tl_n = 0; picture(); look(); } } }
static u32 rs_ = 1; static u32 rr(u32 n) { rs_ ^= rs_ << 13; rs_ ^= rs_ >> 17; rs_ ^= rs_ << 5; return rs_ % n; }
static void see(double s, const char *w) { static char t[80]; snprintf(t, 80, "%s, page %u of the menu, page %u", w, ui.nav, ui_is()); where = t; go(s); mark(0, 0, 239, 239); tl_n = 0; picture(); look(); }
#define boot_nav(n) (ui.hp = ui.page = 0, ui.nav = (u8)(n), ui.vt = CTL * 30, ui.undo = 0, ui.at += MN[ui.at].q == S_HEAD)
static void anybody(u32 seed)
{
    static const char *const BN[14] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC", "OCT-", "OCT+"}; static const char *const WHO[3] = {"KEYSTATION MINI 32 MK3", "nanoKEY2", ""}; u32 n, b, k, m = 0; rs_ = seed * 2654435761u | 1u; usb_can = 1; go(12.5);
    for (n = 1; n <= NAV_N; n++) for (b = 0; b < 14; b++) {      /* every button on every page of the menu, tapped and held; every knob; and what comes by itself */
        boot_nav(n); if ((n * 14 + b) % 4 != seed % 4) continue; box_buttons(1u << b); see(.1, BN[b]); box_buttons(0); see(.1, BN[b]); see(.7, BN[b]);
        boot_nav(n); box_buttons(1u << b); see(.6, BN[b]); see(.3, BN[b]); box_buttons(0); see(.1, BN[b]);
        boot_nav(n); if (b < 7) box_knob(b, 1), see(.1, "a knob"); else { usb_want = b & 1u; snprintf(usb_who, 25, "%s", WHO[b % 3]); usb_is = (u8)(b & 3u); usb_say = 1; bat_ = (i32)(b * 9); see(.1, "the port"); } see(.5, "after that"); bx.lat = bx.hall = 0; keys_are(); }
    for (n = 0; n < 2600; n++) {
        const u32 w = rr(16); if (S.asleep || M.age > (u32)CTL * 60u * 50u) web_boot(), go(12); if (w < 5) m = rr(3) ? 1u << rr(14) : 0, box_buttons(m); else if (w < 7) box_buttons(m = 0); else if (w < 8) box_buttons(m |= 1u << rr(14)); else if (w < 12) box_knob(rr(7), (i32)rr(9) - 4); else if (w < 14) box_keys(rr(2) ? 1u << rr(27) | 1u << rr(27) : 0);
        else if (w < 15) { usb_want = (u8)rr(2); k = rr(3); snprintf(usb_who, 25, "%s", WHO[k]); usb_is = (u8)rr(4); usb_say = 1; } else { bat_ = (i32)rr(103) - 1; M.oct = (i8)((i32)rr(5) - 2); mid_want = (u8)rr(2); if (!rr(9)) q_put(Q_SLEEP, (i32)rr(9)); }
        if ((m >> B_OD & 3u) == 3u && rr(3)) box_buttons(m = 0); see(rr(4) ? .04 + rr(20) * .02 : 1.2, "at random"); }
}
int main(int argc, char **argv)
{
    const int w = argc > 1 ? atoi(argv[1]) : 0; u32 k, r; static const char *const W[7] = {"switched on, left alone", "a key at 1 s, in the logo", "KNOB 2 as the title comes", "a key while the title is there", "a button held while the title is there", "SELECT as the title goes", "KNOB 1 just before the main page"};
    web_dm_seed(77 + w); web_boot(); 
    if (w < 7) {
        static const double T[7] = {0, 1, 5.5, 7.5, 7.5, 9.6, 10.4}; where = W[w]; go(T[w]); switch (w) { case 1: case 3: box_keys(1u << 9); go(.4); box_keys(0); break; case 2: box_knob(4, 3); break; case 4: box_buttons(1u << B_ENV); go(1.5); box_buttons(0); break; case 5: box_knob(0, 1); break; case 6: box_knob(3, 4); break; default: break; }
        if (!w) { double at = 0; int one = 0, two = 0; while (at < 15) { go(.04); at += .04; one += uw.shown == UI_NOW + 1; two += tx_ != 32; } if (!one || two) bad++, printf("  FAIL the main page never came\n"); }
        go(14); if (uw.shown != UI_NOW + 1 || txt_ != 32) bad++, printf("  FAIL %s: the main page is not there\n", where);
    } else if (w > 7) anybody((u32)w); else {
        static const u8 HELD[10] = {B_SCL, B_ENV, B_LFO, B_EDIT, B_GLO, B_SAVE, B_ARP, B_SEQ, B_REC, B_PLAY}; go(12.5);
        for (k = 0; k < 10; k++) { where = PG[HELD[k]].t; box_buttons(1u << HELD[k]); go(.7); for (r = 0; r < PG[HELD[k]].n; r++) { box_knob(3 + r, 5); go(.2); } box_buttons(0); go(7); if (S.pause) { box_buttons(1u << B_PLAY); go(.1); box_buttons(0); go(.2); } }
        where = "the menu"; box_buttons(1u << B_OD); go(.6); for (k = 0; k < 24; k++) { box_knob(0, 1); go(.2); box_knob(3, 2); go(.2); } box_buttons(0); go(.2); for (k = 0; k < 90; k++) { box_knob(4, 1); go(.08); } go(32);
        for (r = 0; r < 2; r++) { where = r ? "everything, all set to the end" : "everything, one step on"; for (k = 0; k < Q_N; k++) if (k != Q_SLEEP) q_put(k, r ? q_max(k) : q_get(k) + 1); M.oct = 2; go(.5); box_buttons(1u << B_OD); go(1); box_buttons(0); go(1); M.oct = 0; for (k = 0; k < Q_N; k++) q_put(k, q_def(k)); }
        where = "HOME held"; box_buttons(1u << B_HOME); go(.6); box_keys(3u << 6); go(1); box_buttons(0); go(.3); box_keys(0); go(2); for (k = 0; k < 8; k++) { where = "every song and sound"; box_knob(0, 1); go(3.2); box_knob(1, 1); go(1); } where = "the knobs"; for (k = 3; k < 7; k++) { box_knob(k, 6); go(2.5); }
        for (k = 0; k < UI_N; k++) { where = "OCT- and OCT+"; box_buttons(1u << B_OD | 1u << B_OU); go(.1); box_buttons(0); go(.5); box_knob(4, 3); go(.6); }
        where = "all effects on"; go(12); box_buttons(1u << B_HOME); go(.3); box_keys(0xFFFu); go(1); box_buttons(0); go(4); box_keys(0); go(3);
    }
    printf("overlap: %u wrong (%s; %u pictures, %u texts)\n", bad, w < 7 ? W[w] : w > 7 ? "somebody who presses everything" : "every page", pics, texts); return bad != 0;
}
