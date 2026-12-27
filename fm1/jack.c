/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* The MIDI jack: what comes in there goes into the same queue as what comes over USB, as source 2 (main.c hands). The wire's own side is felucca-bsp's
 * fm1_uart.h, the DMA writes the ring, and jack_poll reads it 2000 times a second when no sound is being made: the ring holds 40 ms, a sound takes 3.
 * Notes, controllers and the like only: the clock, SysEx and the rest pass by. */
#include "fm1_uart.h"
#define JACK_N 128u
static volatile uint8_t jack_ring[JACK_N] __attribute__((aligned(16)));
static struct { u32 rd, pend; u8 st, need, got, d0; } jk;
static void jack_byte(u32 b)
{
    if (b >= 0xF8u) return;                                                    /* the clock and its kin may come between any two bytes */
    if (b & 0x80u) { jk.st = b < 0xF0u ? (u8)b : 0; jk.need = (b & 0xE0u) == 0xC0u ? 1 : 2; jk.got = 0; return; }      /* (from F0 on: nothing counts until the next status) */
    if (!jk.st) return;
    if (jk.need == 2 && !jk.got) { jk.d0 = (u8)b; jk.got = 1; return; }
    midi_enqueue(jk.st >> 4 | (u32)jk.st << 8 | (jk.need == 2 ? (u32)jk.d0 << 16 | b << 24 : b << 16), 2u); jk.got = 0;      /* (the status stays: the next note may come without one) */
}
static void jack_poll(void)
{
    jk.pend += fm1_uart1_rx_take();
    if (jk.pend > JACK_N) { jk.rd = (jk.rd + jk.pend) % JACK_N; jk.pend = 0; jk.st = 0; midi_in_overflow = 1; return; }      /* something was missed: hands() lets everything go */
    while (jk.pend) { jk.pend--; jack_byte(jack_ring[jk.rd]); jk.rd = (jk.rd + 1u) % JACK_N; }
}
