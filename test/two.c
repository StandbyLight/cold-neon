/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* The sound and the picture at the same time, as on the FM-1's two cores, while somebody is at YOUR CHORDS (test/two.sh, under the address and undefined-behaviour checkers).
 * The one thing the two wait for each other for is the copy that picture_of takes: SND_OFF is a lock here, and on the FM-1 it holds the sound back. test/race.c lets the sound in
 * only where the picture looks at the screen; here it comes in anywhere. two SEED SECONDS */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static pthread_mutex_t mx = PTHREAD_MUTEX_INITIALIZER; static unsigned lock_(void) { pthread_mutex_lock(&mx); return 0; }
#define SND_OFF() lock_()
#define SND_ON(f) ((void)(f), pthread_mutex_unlock(&mx))
#include "../web/aft_web.c"
static volatile int stop; static u32 q_ = 7, blocks_, press_, pics_; static i16 out_[BLK * 2];
static u32 qr(u32 n) { q_ ^= q_ << 13; q_ ^= q_ >> 17; q_ ^= q_ << 5; return q_ % n; }
static void nav_to_own(void) { u32 k; for (k = 0; k < NAV_N; k++) if (NAV_[k] == UI_OWN) ui.nav = (u8)(k + 1u); ui.vt = CTL * UI_ALL_S; }
static void hand(void)
{
    static u32 down; const u32 w = qr(40); u32 k; press_++;
    if (w < 14) { if (down) { box_keys(0); down = 0; } else { for (k = 1 + qr(5); k--;) down |= 1u << qr(27); box_keys(down); } }      /* a chord, or a note, down and up */
    else if (w < 34) { const u32 n = 3 + qr(4); for (k = 1 + qr(4); k--;) box_knob(n, qr(2) ? 1 : -1); }
    else if (w < 36) box_knob(1, qr(2) ? 1 : -1);
    else if (w < 37) { box_buttons(1u << B_HOME); for (k = 0; k < 9; k++) box_block(out_); box_buttons(0); }      /* a tap: taken back */
    else if (w < 38) own_on(qr(2));
    else if (w < 39) { if (qr(4) == 0) own_clear(); }
    else if (qr(6) == 0) { box_midi(0xB0, 26, qr(8) * 16 + 8); }
    if (qr(300) == 0) { ui.nav = 0; }      /* the main page, with a chord of one's own on it */
    else if (qr(60) == 0) nav_to_own();
}
static void *sound(void *x)
{
    while (!stop) { pthread_mutex_lock(&mx); if (qr(3) == 0) hand(); box_block(out_); blocks_++; pthread_mutex_unlock(&mx); for (volatile u32 k = qr(600); k--;) {} } return x;
}
int main(int c, char **v)
{
    pthread_t t; const time_t end = time(0) + (c > 2 ? atoi(v[2]) : 20); u32 k; q_ = c > 1 ? (u32)atoi(v[1]) * 2654435761u | 1u : 7; web_dm_seed(q_); web_boot(); for (k = 0; k < CTL * 3; k++) box_block(out_);
    nav_to_own(); pthread_create(&t, 0, sound, 0); while (time(0) < end) { picture(); pics_++; } stop = 1; pthread_join(t, 0); printf("%u pictures, %u blocks, %u times somebody did something: 0 wrong\n", pics_, blocks_, press_); return 0;
}
