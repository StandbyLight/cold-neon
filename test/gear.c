/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* What ordinary MIDI gear sends without being asked, into the box itself */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
typedef unsigned int zu; static zu q_[65536], qt[65536], qw, qr, now_; static int zz_out(zu p) { q_[qw & 65535] = p; qt[qw++ & 65535] = now_; return 1; }
#define MIDI_OUT(p) zz_out(p)
#define MIDI_LINK() 1u
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static u32 bad; static void ck(int ok, const char *s) { printf("  %s %s\n", ok ? "ok  " : "FAIL", s); bad += !ok; }
static u32 back; static int curve; static u32 hard(u32 v) { return !v ? 0 : curve == 1 ? v + 1 : curve == 2 ? v * 9 / 10 + 1 : curve == 3 ? 100 : v; } static void go(double s) { u32 n = (u32)(s * CTL); while (n--) { for (; qr != qw && back && now_ - qt[qr & 65535] > back; qr++) { const u32 p = q_[qr & 65535]; box_midi(p >> 8 & 255, p >> 16 & 127, hard(p >> 24)); } if (!back) qr = qw; bx.mst = 1000; box_block(o_); now_++; } }      /* (back: what goes out comes in again so many blocks later) */
static void cc(u32 a, u32 b) { box_midi(0xB0, a, b); }
int main(void)
{
    char t[160]; u32 c, n, k, lost[3] = {0, 0, 0}, all = 0; web_dm_seed(3); web_boot(); go(20);
    cc(101, 0); cc(100, 0); cc(6, 2); cc(38, 0); ck(!ui.vol[3], "how far the pitch bends (RPN 0), with its second half: your keys stay as loud"); cc(38, 64); ck(!ui.vol[3], "and again"); cc(101, 127); cc(100, 127);
    cc(38, 0); ck(ui.vol[3] == -100, "after it, CC 38 is the volume of your keys"); cc(38, 85); ck(!ui.vol[3], "and brings it back");
    cc(99, 1); cc(98, 8); cc(38, 0); ck(!ui.vol[3], "NRPN: the same"); cc(123, 0); cc(38, 0); ck(ui.vol[3] == -100, "all notes off ends it"); cc(38, 85);
    { const u32 was = M.apart; cc(0, 0); cc(32, 0); ck(M.apart == was, "a bank of sounds: ARP keeps its time"); cc(32, 127); n = M.apart; cc(32, 0); ck(M.apart != n, "CC 32 by itself sets it"); }
    { const u32 was = M.apart; for (c = 0; c < 15; c++) box_midi(0xB0 | c, 0, 0); for (c = 0; c < 15; c++) box_midi(0xB0 | c, 32, 0); ck(M.apart == was, "a bank on every channel, first all the first halves"); cc(0, 0); cc(7, 100); cc(32, 0); ck(M.apart == was, "a bank with the volume in between");
      cc(0, 0); box_midi(0x90, 60, 90); box_midi(0x80, 60, 0); cc(32, 127); ck(M.apart != was, "a note later CC 32 is ARP's time again"); M.apart = was; }
    cc(99, 1); cc(98, 127); cc(6, 0); cc(38, 0); ck(!ui.vol[3], "NRPN 1, 127"); box_midi(0x90, 60, 90); box_midi(0x80, 60, 0); cc(38, 0); ck(ui.vol[3] == -100, "one that was never closed: over with the next note"); cc(38, 85);
    for (k = 0; k < 24; k++) { u32 a, b, d; curve = k / 6; midi_at = 2; mid_want = 1; M.spread = k & 1 ? 3 : 0; back = 1 + (k % 6 >> 1) * 14; go(1); a = qw; box_keys(1u << 9); go(.3); box_keys(0); go(30); b = qw; go(30); d = qw; back = 0;
        sprintf(t, "MIDI OUT comes back at the jack after %u ms, %s, ARP %s: %u messages in half a minute, then %u", (1 + (k % 6 >> 1) * 14) * 64 * 10 / 441, (const char *[]){"as it was", "a little harder", "softer", "all alike"}[curve], k & 1 ? "on" : "off", b - a, d - b); ck(b - a < 400 && d - b < 400, t); cc(123, 0); M.spread = 0; go(3); }
    { static const u8 TR[4][4] = {{0, 4, 7, 12}, {7, 0, 3, 12}, {3, 10, 7, 0}, {11, 7, 4, 0}}; u32 i, lost = 0, n = 0; mid_want = 1; midi_at = 2; back = 0; go(2);
      for (i = 0; i < 240; i++) { const u32 r = 43 + i * 7 % 24; for (k = 0; k < 4; k++) { const u32 was = bx.midi, nn = r + TR[i & 3][k]; i32 y = (i32)nn - 53; while (y < 0) y += 12; while (y > 26) y -= 12; box_midi(0x90, nn, 90); n++; lost += bx.midi == was && !(was >> y & 1u); go((2 + (i + k) % 8) / (double)CTL); } go(1.3); for (k = 0; k < 4; k++) box_midi(0x80, r + TR[i & 3][k], 0); go(.6); }
      sprintf(t, "MIDI OUT on, chords from a keyboard at the jack, one finger after the other: %u of %u notes lost", lost, n); ck(!lost, t); }
    mid_want = 1;      /* notes go out; each note of a keyboard, over USB and at the jack, on the channels they go out on */
    for (k = 0; k < 2; k++) for (c = 0; c < 5; c++) for (n = 36; n < 90; n++) {
        midi_at = k ? 2 : 1; go(.1); box_midi(0x90 | c, n, 100); if (!bx.midi) lost[k]++; box_midi(0x80 | c, n, 0); all += k; }
    sprintf(t, "MIDI OUT on, and a keyboard at the jack: %u of %u notes don't play (over USB %u: they may be our own, sent back)", lost[1], all, lost[0]); ck(!lost[1] && lost[0], t);
    printf("what MIDI gear sends: %u wrong\n", bad); return bad != 0;
}
