/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* The MIDI jack: what comes in there goes into the same queue as what comes over USB, as source 2 (main.c hands). The wire's own side is Felucca's fm1_uart.h,
 * which takes a count only when something has come in (felucca-bsp's takes it every time, and a count left over would play old bytes again). The DMA writes the ring, and jack_poll reads it 2000 times a second when no sound is being made: the ring holds 40 ms, a sound takes 3.
 * Notes, controllers and the like only: the clock, SysEx and the rest pass by.
 * An open or badly shielded jack can pick up noise, and noise can look like a note. So the jack has to show first that a MIDI device is talking: until three messages have come without a mistake between them, each waits 4 ms, and one mistake
 * throws away what waits. A mistake is what no MIDI device sends: a value that belongs to nothing, a message that breaks off. After one, whatever the jack still holds is let go, nothing counts for a quarter of a second, and it starts over (test/jack.c) */
#include "fm1_uart.h"
#define JACK_N 128u
#ifndef JACK_HELD
#define JACK_HELD() (bx.midi | bx.mb | bx.mk | bx.mp)      /* is anything down that came in over MIDI? */
#endif
static volatile uint8_t jack_ring[JACK_N] __attribute__((aligned(16)));
static struct { u32 rd, pend, w[4], at, bad; u8 shut, st, need, got, d0, n, good, said, sx, open, feels;      /* open: a message has begun and isn't whole yet; feels: the device says three times a second that it is there */ u32 heard; } jk;
static void jack_out(void) { u32 k; for (k = 0; k < jk.n; k++) midi_enqueue(jk.w[k], 2u); if (jk.n) jk.said = 1; jk.n = 0; }
static void jack_bad(void) { jk.n = jk.good = jk.st = jk.got = jk.sx = jk.open = 0; jk.shut = 1; jk.bad = fm1_ms; if (jk.said) { jk.said = 0; midi_in_overflow = 1; } }      /* (hands() lets everything go) */
static void jack_byte(u32 b)
{
    if (b == 0xFEu && jk.said) jk.feels = 1;
    if (b >= 0xF8u) return;                                                    /* the clock and its kin may come between any two bytes */
    if (b & 0x80u) {
        if (jk.open || b == 0xF4u || b == 0xF5u) jack_bad();
        if (b == 0xF4u || b == 0xF5u) return;
        jk.sx = b >= 0xF0u;                                                    /* (values that follow are not for us, and no mistake) */
        jk.st = b < 0xF0u ? (u8)b : 0; jk.need = (b & 0xE0u) == 0xC0u ? 1 : 2; jk.got = 0; jk.open = jk.st != 0; return;
    }
    if (!jk.st) { if (!jk.sx) jack_bad(); return; }
    if (jk.need == 2 && !jk.got) { jk.d0 = (u8)b; jk.got = jk.open = 1; return; }
    if (jk.shut) { jk.got = jk.open = 0; return; }
    jk.w[jk.n++] = jk.st >> 4 | (u32)jk.st << 8 | (jk.need == 2 ? (u32)jk.d0 << 16 | b << 24 : b << 16); jk.got = jk.open = 0;      /* (the status stays: the next note may come without one) */
    if (jk.n == 1u) jk.at = fm1_ms; if (jk.good < 3u) jk.good++; if (jk.good >= 3u) jack_out();
}
static void jack_poll(void)
{
    jk.pend += fm1_uart1_rx_take(); if (jk.pend) jk.heard = fm1_ms; else if (jk.feels && fm1_ms - jk.heard > 400u) { jk.feels = jk.said = 0; if (JACK_HELD()) midi_in_overflow = 1; }      /* it has gone quiet: the cable is out, and nobody can let its keys go any more */
    if (jk.shut && fm1_ms - jk.bad > 250u) jk.shut = 0;
    if (jk.pend > JACK_N) { jk.rd = (jk.rd + jk.pend) % JACK_N; jk.pend = 0; jk.n = jk.good = jk.st = jk.got = jk.open = jk.said = 0; jk.sx = 1; midi_in_overflow = 1; return; }      /* something was missed: that is no noise, it goes on with the next status */
    while (jk.pend) { jk.pend--; jack_byte(jack_ring[jk.rd]); jk.rd = (jk.rd + 1u) % JACK_N; }
    if (jk.n && fm1_ms - jk.at > 4u) jack_out();
}
