/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* The MIDI jack (fm1/jack.c): music comes through whole, in order and soon; noise doesn't play; and a count is taken only when something has come in */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef uint32_t u32; typedef uint8_t u8;
static u32 fm1_ms, con, count_, bad; static volatile u8 midi_in_overflow; static u32 got_[100000], gt[100000], ng, let;
#define FM1_UART1_CON_READ() (con)
#define FM1_UART1_CON_WRITE(v) (con = (u32)(v) & 0x1400u ? 0 : con)
#define FM1_UART1_COUNT_READ() (count_)      /* the chip leaves the last count standing */
#define FM1_UART1_SYNC() ((void)0)
#define FM1_INLINE static inline
static int midi_enqueue(u32 p, u32 s) { if (s != 2u) abort(); if (midi_in_overflow) return 0; if (ng < 100000) { got_[ng] = p; gt[ng++] = fm1_ms; } return 1; }
static u32 held = 1;
#define JACK_HELD() (held)
#include "../fm1/jack.c"
static u32 wr;
static void take(void) { jack_poll(); if (midi_in_overflow) { midi_in_overflow = 0; let++; } }
static void send(const u8 *p, u32 n) { u32 k; for (k = 0; k < n; k++) { jack_ring[wr++ % JACK_N] = p[k]; } count_ = n; con = 0x4000u; take(); }
static void wait_(u32 n) { while (n--) { fm1_ms++; take(); take(); } }
static void ck(int ok, const char *s) { printf("  %s %s\n", ok ? "ok  " : "FAIL", s); bad += !ok; }
static u32 rn = 1; static u32 rnd(void) { rn = rn * 1664525u + 1013904223u; return rn >> 12; }
static void fresh(void) { memset(&jk, 0, sizeof jk); wr = ng = let = count_ = con = 0; fm1_ms += 100; }
int main(void)
{
    char t[200]; u32 k, i, a, ons;
    { static const u8 n[] = {0x90, 60, 100}; fresh(); a = fm1_ms; send(n, 3); wait_(20); sprintf(t, "the first note of all comes, after %u ms", gt[0] - a); ck(ng == 1 && got_[0] == 0x643C9009u && gt[0] - a <= 6, t); wait_(200); ck(ng == 1, "and only once, though the chip's count still stands"); }
    { static const u8 n[] = {0x90, 60, 100, 64, 100, 67, 100, 60, 0, 0xF8, 64, 0xFE, 0, 0xC3, 5, 0xE0, 1, 64}; fresh(); send(n, sizeof n); ck(ng == 7 && !let && got_[3] == 0x003C9009u && got_[4] == 0x00409009u && got_[5] == 0x0005C30Cu, "a chord without a status each time, the clock in between, a program and a bend: all of it, at once"); }
    { static const u8 n[] = {0x90, 60, 100, 0xF0, 1, 2, 3, 4, 5, 0xF7, 5, 0xF2, 1, 2, 0xF1, 3, 0xF6, 0x80, 60, 0}; fresh(); send(n, sizeof n); wait_(10); ck(ng == 2 && !let, "SysEx and the song's place pass by and are no mistake"); }
    { u8 n[3]; u32 sent = 0; fresh(); for (k = 0; k < 20000; k++) { n[0] = (u8)(0x80 | (rnd() % 7) << 4 | rnd() % 16); n[1] = rnd() & 127; n[2] = rnd() & 127; send(n, (n[0] & 0xE0) == 0xC0 ? 2 : 3); sent++; if (!(rnd() % 3)) wait_(rnd() % 4); } wait_(10); sprintf(t, "%u messages of all kinds: %u came", sent, ng); ck(ng == sent && !let, t); }
    { u8 n[7]; u32 sent = 0, w; fresh(); for (k = 0; k < 5000; k++) { n[0] = 0x90; n[1] = rnd() & 127; n[2] = 1 + rnd() % 127; n[3] = rnd() & 127; n[4] = rnd() & 127; n[5] = rnd() & 127; n[6] = 0; w = 1 + rnd() % 6; send(n, w); send(n + w, 7 - w); sent += 3; } wait_(10); ck(ng == sent && !let, "messages cut anywhere between two readings"); }
    { static const u8 n[] = {100, 0x90, 60, 100, 0x80, 60, 0}; fresh(); send(n, sizeof n); wait_(260); ck(!ng, "plugged in in the middle of a message: a quarter of a second of nothing"); send(n + 1, 6); wait_(10); ck(ng == 2 && !let, "and then all of it"); }
    { static const u8 n[] = {0x90, 60, 100, 0x90, 64, 100, 0x90, 67, 100, 0x90, 0x80, 64, 0}; fresh(); send(n, sizeof n); ck(ng >= 3 && let == 1, "a note broken off after that: everything is let go, once"); }
    { static const u8 n[] = {0x90, 60, 100}, s[] = {0xFE};
      fresh(); send(s, 1); send(n, 3); for (k = 0; k < 20; k++) { wait_(300); send(s, 1); } ck(ng == 1 && !let, "a keyboard that says it is there, and a long note: it stays"); wait_(390); ck(!let, "0.39 s without a word"); wait_(20); ck(let == 1, "its cable is pulled: everything is let go"); wait_(3000); ck(let == 1, "once"); send(n, 3); wait_(3000); ck(ng == 2 && let == 1, "put in again: a note, and nothing is let go before it says so again");
      fresh(); send(n, 3); wait_(5000); ck(!let, "a keyboard that never says so: nothing is taken away");
      fresh(); held = 0; send(n, 3); send(s, 1); wait_(900); held = 1; ck(!let, "nothing down: nothing to let go"); }
    fresh(); for (k = ons = 0; k < 60000; k++) { u8 b = 0; send(&b, 1); if (!(k & 7)) wait_(1); } ck(!ng, "the line held down: nothing");
    for (i = 0; i < 4; i++) {      /* noise: every byte as likely as the next, bursts of one to thirty, 20 ms or a second apart */
        static const u32 OLD[4] = {7088, 7045, 6958, 7121}; static const char *const W[4] = {"", ", all at once", ", a second apart", ", all at once, a second apart"};
        fresh(); for (k = ons = 0; k < 20000; k++) { u8 b[30]; u32 n = 1 + rnd() % 30, j; for (j = 0; j < n; j++) b[j] = (u8)rnd(); if (i & 1) send(b, n); else for (j = 0; j < n; j++) { send(b + j, 1); if (j % 3 == 2) wait_(1); } wait_(i & 2 ? 1000 : 20); }
        for (k = 0; k < ng; k++) ons += (got_[k] & 15) == 9 && got_[k] >> 24; sprintf(t, "20000 bursts of noise%s: %u notes (without the check %u)", W[i], ons, OLD[i]); ck(ons < OLD[i] / 8u, t);
    }
    printf("the MIDI jack: %u wrong\n", bad); return bad != 0;
}
