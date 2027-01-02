/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* It has been on for days, or the band off for hours: what was wrong then. And a voice that is free again is the band's again.
   sh test/days.sh makes the USB port's part and runs it */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static void run(u32 n) { while (n--) box_block(o_); }
static u32 bad; static void is(int ok, const char *what, double a, double b) { printf("  %s %s (%g, %g)\n", ok ? "ok  " : "FAIL", what, a, b); bad += !ok; }
/* ---- the chip's own code for the port, and the box's line before it */
typedef struct { int x; } uh_midi_t; static struct { u8 detached, up, config, suspended, sx_on; } usb; static u32 usb_retry_ms, connects; static int line = 1;
#define RING_PUBLISH() (void)0
#include "../build/uh_part.h"
static void uh_session_end(void) { uh.run = 0; } static void uh_host_up(void) {} static void fm1_usb_off(void) {} static int fm1_usb_line(void) { return line; }
static void uh_connect(void) { connects++; uh.run = 1; uh.tried = 1; } static int uh_hub_status(u8 p, u8 *b) { return 0; } static void uh_wait(u32 m) {} static int uh_hub_port_probe(u8 p, u32 s, uh_midi_t *m) { return 0; } static void uh_start_ep(uh_midi_t *m) {}
#include "../build/uh_task.h"
static double until(u32 now, u32 most, u32 w) { const u32 c = connects; u32 i; for (i = 0; i < most; i++) { uh.want = (u8)w;
#include "../build/uh_line.h"
    usb_host_task(now + i); if (connects != c) return i / 1000.; } return 1e9; }
int main(void)
{
    static const double D[5] = {.01, 20, 25, 40, 60}; static const double MIN[6] = {1, 21, 205, 420, 1440, 14400}; u32 k, in, sp, mv, lost = 0, due = 0;
    for (k = 0; k < 5; k++) {
        const u32 now = (u32)(i64)(D[k] * 86400000.); double a, b, c; memset(&uh, 0, sizeof uh); until(now - 2000u, 1000, 0); a = until(now, 60000, 1);      /* asked for the first time after days */
        until(now + 60000u, 1000, 1); uh.run = 0; uh.fault = 1; line = 0; until(now + 70000u, 5000, 1); line = 1; b = until(now + 75000u, 60000, 1);          /* pulled out and put back */
        memset(&uh, 0, sizeof uh); line = 0; until(1000, 3000, 1); { u32 t; for (t = 4000; t < now; t += 3600000u) until(t, 200, 1); } line = 1; c = until(now, 60000, 1);      /* looked for all those days */
        is(a < 2 && b < 2 && c < 2, "a USB keyboard is found after days", D[k], a > b ? a > c ? a : c : b > c ? b : c); }
    for (k = 0; k < 6; k++) {
        const u32 n = (u32)(MIN[k] * 60 * CTL); u32 j, red = 0; web_dm_seed(3); web_boot(); run(CTL * 30); for (j = 0; j < 20; j++) picture(); box_buttons(1u << B_PLAY); run(40); box_buttons(0); run(CTL * 5);
        M.t += n; M.len += n; M.fs += n; M.age += n; run(CTL * 2); picture(); box_buttons(1u << B_SCL); run(CTL); for (j = 0; j < 40; j++) run(28), picture(); box_buttons(0);
        for (j = 0; j < wr.nl; j++) red += (wr.l[j].a & W_RED) != 0;
        is(wr.nl < 100 && red == 2, "the page CHORDS with the band off for so many minutes: lines", MIN[k], wr.nl); }
    for (mv = 1; mv < 7; mv++) for (in = 0; in < INSTS; in++) for (sp = 1; sp < 4; sp += 2) { u32 b, fat; if (mv == 3) continue;
        memset(&M, 0, sizeof M); memset(vv, 0, sizeof vv); web_dm_seed(in * 3 + sp); web_boot(); go_to(mv); M.inst = (u8)in; run(CTL * 20); M.spread = (u8)sp; box_keys(1u << 10); run(CTL); box_keys(0); M.spread = 0; fat = M.fat;
        for (b = 0; b < CTL * 240; b++) { if (M.mv != mv && !M.want) go_to(mv); { voice_t *v = &vv[V_BELL + M.fat % 3u]; const int held = v->on && v->mine; box_block(o_); if (M.fat != fat) { fat = M.fat; due++; lost += v->mine && !held; } } } }
    is(!lost, "notes of the band's figure that a dead voice kept: of", lost, due);
    printf("days: %u wrong\n", bad); return bad != 0;
}
