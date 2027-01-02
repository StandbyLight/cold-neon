/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* The page YOUR CHORDS for the manual, as the FM-1 shows it: gcc -O2 -w -fwrapv -o build/chords docs/chords.c -lm && build/chords, then python3 docs/chords.py -> docs/img/box/chords.webp */
#include <stdio.h>
#include "../web/aft_web.c"
static i16 o_[BLK * 2];
static void go(double s) { u32 b, n = (u32)(s * CTL); for (b = 0; b < n; b++) { box_block(o_); if (b % 28 == 0) picture(); } }
static void shot(const char *f) { FILE *o = fopen(f, "wb"); int i; fprintf(o, "P6 240 240 255\n"); for (i = 0; i < 57600; i++) { u16 v = (u16)(fb[i] >> 8 | fb[i] << 8); unsigned char c[3] = {(unsigned char)((v >> 11) * 255 / 31), (unsigned char)((v >> 5 & 63) * 255 / 63), (unsigned char)((v & 31) * 255 / 31)}; fwrite(c, 1, 3, o); } fclose(o); }
static void keys(const u8 *k, u32 n) { u32 i; for (i = 0; i < n; i++) box_midi(0x90, k[i], 100); go(.3); for (i = 0; i < n; i++) box_midi(0x90, k[i], 0); go(.3); }
int main(void)
{
    static const u8 C[5][4] = {{57, 60, 64, 67}, {53, 57, 60, 64}, {55, 60, 64}, {55, 59, 62, 65}, {53, 58, 60, 67}}; static const u8 N[5] = {4, 4, 3, 4, 4}; u32 i;
    web_dm_seed(77); web_boot(); go(14); box_buttons(1u << B_OD | 1u << B_OU); go(.15); box_buttons(0); go(.3); box_knob(0, 1); go(.2); box_knob(0, 1); go(.3); if (ui_is() != UI_OWN) return 1;
    for (i = 0; i < 5; i++) keys(C[i], N[i]);
    box_knob(3, -1); go(.1); box_knob(3, -1); go(.1); box_knob(3, -1); go(.1); for (i = 0; i < 30 && own.note != ON_LEN; i++) box_knob(4, 1), go(.05); box_knob(5, 1); go(.1); box_knob(5, 1); go(.1); while (own.note != ON_NOTE + 2) box_knob(4, 1), go(.05); go(5.2); own.o[0].s = 3; own.o[3].s = 4; go(.2); if (getenv("SOUND")) { box_knob(3, -1); go(.1); box_knob(3, -1); go(.1); box_knob(1, 1); go(.3); }
    printf("page %u, %u chords:", ui_is(), own.m); for (i = 0; i < own.m; i++) printf(" %s", own.nm[i]); printf("; cursor %u, now %u\n", own.sel + 1, M.ch + 1); shot("build/chords.ppm"); return 0;
}
