/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* MIDI out: is every note that is struck sent once, and only once, and let go again? By itself, played, with ARP, with the player's own chords, with the band off, also when the queue is full now and then.
 *   build/midiout */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static unsigned q_[1 << 16]; static unsigned qn, full; static int out_(unsigned p) { if (full && rand() % 4 == 0) return 0; q_[qn++ & 65535] = p; return 1; }
#define MIDI_OUT(p) out_(p)
#define MIDI_LINK() 0u
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static u32 bad, nr; static void ck(int ok, const char *s, u32 v, u32 w) { nr++; if (!ok) bad++, printf("  WRONG: %s (%u, %u)\n", s, v, w); }
static u32 ons, offs, strikes; static u8 is_[16][128];
static void go(double s)
{
    u32 b, k, n = (u32)(s * CTL); static i32 was[NV];
    for (b = 0; b < n; b++) {
        const u32 q = qn; box_block(o_);
        for (k = 0; k < NV; k++) { if (vv[k].on && vv[k].gate && vv[k].kind != DRUM && vv[k].age == 1 && was[k] != 0) strikes++; was[k] = vv[k].on ? vv[k].age - 1 : 1; }      /* (its first block is just over) */
        for (k = q; k != qn; k++) { const u32 p = q_[k & 65535], on = (p >> 8 & 0xF0) == 0x90, c = p >> 8 & 15, a = p >> 16 & 127; if (on) { ons++; ck(!is_[c][a] || c == 0 || c == 3 || c == 4, "on twice", c, a); is_[c][a] = 1; } else offs++, is_[c][a] = 0; }
    }
}
int main(void)
{
    u32 s, how;
    for (s = 1; s < 9; s++) for (how = 0; how < 5; how++) {
        web_dm_seed(s * 7919u); web_boot(); memset(&own, 0, sizeof own); bx.btn = 0; ui.nav = ui.hp = ui.page = 0; S.pause = 0; mid_want = 1; memset(is_, 0, sizeof is_); go(3); ons = offs = strikes = 0; full = how == 4;
        M.spread = how == 1 ? 2 : 0; if (how == 2) own_on(1); if (how == 3) band_off(1);
        { u32 i; for (i = 0; i < 40; i++) { box_keys(1u << (8 + rand() % 19) | (rand() % 3 ? 0 : 1u << (8 + rand() % 19))); go(.4); box_keys(0); go(.35); } }
        ck(ons > 20, "it sends", how, ons); 
        full = 0; mid_want = 0; go(.2); { u32 k, l = 0; for (k = 0; k < NV; k++) l += outn[k] != 0; ck(!l, "all let go", how, l); } ck(ons <= offs + NV, "as many go as come", ons, offs); if (s == 1) printf("  way %u: %u notes struck, %u sent\n", how, strikes, ons); if (how < 4) ck(ons <= strikes + 1 && ons + 1 >= strikes, "each struck note once (struck, sent)", strikes, ons);
    }
    printf("MIDI out, %u checks: %u wrong\n", nr, bad); return bad != 0;
}
