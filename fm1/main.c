/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light
 * After felucca-bsp's hardware test (MPL-2.0) and Felucca's main.c (GPL-3.0), Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* COLD NEON on the FM-1. Three things at once, the more urgent one always first:
 *   TIMER5, 10 000 times a second: the keys, the knobs, the lights; the USB port and the MIDI jack, 2000 times a second, when no sound is being made
 *   the sound's interrupt, every 128 frames (2.9 ms): the buttons and knobs since the last one, the score, the sound (src/box.c)
 *   the rest of the time: the volume knob; the battery; the installer's knock at the USB port; every 40 ms a copy of what the next picture needs
 * The picture itself is drawn by the second core (whole, below), or, on an FM-1 whose second core can't be trusted, by the first one in the rest of the time.
 * It writes nothing to the flash, except that the installer has the next firmware's loader put where the BSP keeps room for it (ota.c). */
#include <stdint.h>
#define FELUCCA_CDC 1                    /* the port the installer knows, and a line of figures when it is asked for one ('p') */
#define FELUCCA_OTA 1
#define FELUCCA_UAC 1                    /* sound over the USB cable: a computer can record the box .. */
#define FELUCCA_UAC_OUT 1                /* .. and play through it (src/snd.c ext_mix) */
#define FELUCCA_UAC_48K 0
#define FELUCCA_UAC_MIDI_LAST 1          /* (the order in which a Mac finds all of them) */
#define HALF_FRAMES 128u
#define FELUCCA_USB_HOST 1               /* a keyboard at the USB port, if it is asked for (port(), below; felucca-bsp docs/USB_HOST.md) */
#define FELUCCA_USB_HOST_NAME 1
#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package's identity (fm1/build.py)"
#endif
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#define FM1_CPU1 1                       /* the picture is drawn by the second core; it gives up by itself, until the power is off, where it misreads */
#define FM1_CPU1_FALLBACK 1
#define FM1_CPU1_TIMEOUT_US 20000u
#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_irq.h"
#include "fm1_guard.h"
#include "fm1_timer.h"
#include "keytouch.h"
#include "fm1_input.h"
#include "fm1_adc.h"
#include "fm1_audio.h"
#include "fm1_lcd_hw.h"
#include "fm1_flash.h"
#include "fm1_cpu1.h"
#include "libc.c"
#include "usb.c"
#include "ota.c"
#include "cable.c"
#define SND_OFF() irq_save()
#define SND_ON(f) irq_restore(f)
#include "../build/gen.h"
static struct { volatile uint32_t isr, t, was, w[2][9], n[2]; } laps;      /* the stopwatch in a picture: ticks for each part of it (without what the sound took meanwhile), in full ones and light ones */
static uint8_t whole = 1, on2;           /* the second core draws all of the picture (0: half of what is most work in it, as before 0.28: 'd' on the serial port); it is at it */
static void lap(int32_t i, uint32_t light) { const uint32_t t = fm1_ticks(), q = on2 ? 0 : laps.isr; if (i >= 0) laps.w[light][i] += t - laps.t - (q - laps.was); laps.t = t; laps.was = q; if (i == 1) laps.n[light]++; }      /* (1: every picture comes by there once, 0 only those with her) */
#ifndef VERSION_
#define VERSION_ "?"
#endif
#define LAP(i) lap(i, F.lite != 0)
/* two cores at work get in each other's way at the memory: with all of the picture on the second one a block of sound took up to 97 % of its time, and 83 % with less on it (measured 2026-12-26, the same mashing).
 * So where a block takes longer than hush_at says, the second core stands still until it is done: it looks at 'hush' every few dozen microseconds (BREATH) */
static volatile uint8_t hush; static uint8_t hush_at = 60, lasting = 1; static uint32_t held_;
static void breath(void) { const uint32_t t = fm1_ticks(); while (hush) fm1_cpu1_sync(); held_ += fm1_ticks() - t; }
#define BREATH() do { if (hush && on2) breath(); } while (0)
#define JOB_RUN(fn, arg) (on2 ? ((fn)(arg), 1) : fm1_cpu1_run((fm1_cpu1_fn)(fn), (uint32_t)(uintptr_t)(arg)))
#define JOB_WAIT() (on2 ? 0 : fm1_cpu1_wait())
#define LCD_SYNC() fm1_cpu1_sync()
#define LCD_MINE() (!on2)                /* (is it the first core that asks) */
#ifndef LOW_RAM
#define LOW_RAM __attribute__((section(".low")))
#endif
#define MIDI_OUT(p) midi_out_try(p)
#define MIDI_LINK() (midi_out_link() << 1 | (u32)(usb_midi_out_ready() != 0))
#include "../src/all.c"
#include "lcd.c"
#include "jack.c"
#include "keytouch.c"

extern uint32_t _data_start[], _data_end[], _data_load[], _bss_start[], _bss_end[], _low_start[], _low_end[], _rt_start[], _rt_end[], _rt_load[];
extern void isr_timer5(void), isr_alnk0(void);
void fm1_spi1_irq(void) {}
#define ms_ fm1_ms                       /* (usb.c's own clock, which its host side waits by) */
static volatile u8 in_audio, mute;
static volatile struct { uint32_t magic, pending, failed; } guard __attribute__((section(".noinit")));      /* (volatile: felucca-bsp#17) */
static u32 seed_keep __attribute__((section(".noinit")));
static struct { volatile u32 avg_q8, max_us, late, over, halves; u32 fps10; volatile u32 t0, h[8]; } st;       /* how hard it works; h: how many blocks took how long ('h' on the serial port) */

/* ---- the sound */
#define HALF 128
#define HALF_US (HALF * 1000000u / 44118u)
#define HALF_T (HALF * 544u)               /* the same in the clock's ticks, exactly: 24 MHz / 544 */
#ifndef BLOCK_DONE
#define BLOCK_DONE() __asm__ volatile("csync" ::: "memory")      /* what was written is there for the DMA to read */
#endif
static int32_t abuf[2 * 2 * HALF]; static i16 blk[BLK * 2]; static int32_t recb[BLK * 2];
static const u8 BTN[14] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1}, ENC[7] = {0, 1, 6, 2, 3, 4, 5};      /* where the BSP has the buttons (box.c's order) and the knobs (SELECT, ALGORITHM, PRESETS, KNOB 1..4) */
static int cabled(void) { return usb.up && usb.config && !usb.suspended; }      /* a computer at the other end. Pulled out, the port only falls silent: 'config' stays until the next one asks */
static int linked(void) { return usb_host_active() ? (int)usb_host_connected() : cabled(); }      /* somebody at the other end who can play */
static void hands(void)                  /* what they did since the last time */
{
    static u32 notes, cable; u32 k, b = 0; const u32 raw = fm1_in.buttons, now = fm1_in.notes;
    for (k = 0; k < 14; k++) b |= (raw >> BTN[k] & 1u) << k;
    if (b != bx.hb) box_buttons(b);
    if (midi_in_overflow) { mi_r = mi_w; box_midi(0xB0, 123, 0); RING_PUBLISH(); midi_in_overflow = 0; }                                              /* some of it was lost, maybe where a key was let go */
    if (!(bx.midi | bx.mb | bx.mk | bx.mp)) cable = 0; else if (cable && !linked()) box_midi(0xB0, 123, 0);                                                       /* the cable is out: nobody can let those keys go any more */
    if (midi_usb_lost) { midi_usb_lost = 0; if (cable || mi_r != mi_w) { mi_r = mi_w; cable = 0; box_midi(0xB0, 123, 0); RING_PUBLISH(); } }                                     /* (a keyboard that was plugged into the box: the same) */
    if (now != notes) { notes = now; box_keys(now); }
    for (k = 0; k < 7; k++) { i32 n = fm1_enc_take(ENC[k]); if (n) box_knob(k, clampi(n, -8, 8)); }
    for (k = 0; k < 16 && mi_r != mi_w; k++) { const u32 p = midi_in_q[mi_r % MQ]; midi_at = midi_in_source[mi_r % MQ]; cable |= midi_at != 2u; RING_PUBLISH(); mi_r++; box_midi(p >> 8 & 255u, p >> 16 & 127u, p >> 24 & 127u); }
}
void fm1_alnk0_irq(void)
{
    /* The chip goes on playing one half while the other is made, whatever happens here; the flag only says that a half is free. It is taken back before the work and not after it: a half that takes
     * longer than there is time for does not lose the next one then. It is only late if the chip gets to a block that isn't there yet: the first has one half's time, the second half as much again, and the
     * next half catches up. (Up to 0.35 every half over 100 % cost the one after it: 2.9 ms of old sound, a click) */
    u32 t0 = fm1_ticks(), at = t0, us, n, b, ext, bad; uint8_t p; in_audio = 1; p = fm1_audio_pending(); fm1_audio_ack_aux(p); const u32 in_ = t0;
    while (p & FM1_AUDIO_HALF) {
        st.t0 = t0; fm1_audio_ack_half(); bad = 0;
        const u32 half = fm1_audio_free_half(); int32_t *o = &abuf[half * 2u * HALF];
        if (mute) { if (mi_r != mi_w) midi_in_overflow = 1, mi_r = mi_w; for (n = 0; n < 2 * HALF; n++) o[n] = 0; BLOCK_DONE(); }
        else {
            hands(); uac_render_start(); ext = (u32)cable_take(o, HALF);      /* (what the computer plays, for all of the half: it waits where the sound that is made of it will go) */
            for (b = 0; b < HALF / BLK; b++) {
                ext_in = ext ? o : 0; ext_out = uac.feed ? recb : 0; box_block(blk); if (ext_out) uac_tap(recb, BLK); for (n = 0; n < BLK * 2; n++) *o++ = (int32_t)blk[n] << 7;
                BLOCK_DONE(); if ((i32)(fm1_ticks() - at) > (i32)(HALF_T + b * (HALF_T / (HALF / BLK)))) bad = 1;
            }
            for (n = 0; n < 14; n++) fm1_led_lv[BTN[n]] = lv[n];
            for (n = 14; n < LV_N; n++) fm1_led_lv[n] = lv[n];
        }
        const u32 t1 = fm1_ticks(); us = (t1 - t0) / FM1_TICKS_PER_US; if (us > st.max_us) st.max_us = us;
        st.avg_q8 = (u32)((i32)st.avg_q8 + ((i32)(us * 256u) - (i32)st.avg_q8) / 64); st.halves++; st.late += bad; st.over += us > HALF_US;
        { static u32 busy; if (us > HALF_US * 72u / 100u) busy = 100; else if (busy) busy--; tight = busy != 0; }      /* (for 0.3 s from then on) */
        {   const u32 c = us * 100u / HALF_US, owe = (t1 - at) * 100u / HALF_T; static u32 hot; st.h[c < 60u ? 0 : c < 70u ? 1 : c < 80u ? 2 : c < 85u ? 3 : c < 90u ? 4 : c < 95u ? 5 : c < 100u ? 6 : 7]++;
            /* too much at once: the faintest voice goes, quickly but not at a stroke; three of them, and quicker, where it is behind already (owe: with what was late before it). It takes 80 ms, so it is no help
             * against one long block, and a note is only taken away where it lasts: a third long one within 20 ms or so, or the second that is behind. (Sooner only takes notes away: test/board.c, "too much") */
            if (owe >= 104u) hot += 10u; else if (c >= 95u) hot += 7u; else if (hot) hot--; if (hot > 24u) hot = 24u;
            if ((c >= 95u || owe >= 104u) && (!lasting || hot >= 17u)) shed(owe >= 104u ? 3u : 1u); }
        p = fm1_audio_pending(); if (!(p & FM1_AUDIO_HALF)) break;
        fm1_audio_ack_aux(p); t0 = fm1_ticks(); at += HALF_T;                 /* the next one is due already */
        if ((i32)(t0 - at) > (i32)(HALF_T * 9u / 10u)) { fm1_audio_ack_half(); st.late++; break; }      /* no hope for that one; and the rest of the program has to come to its turn. (Signed: it may begin a little before it is due by this clock, by what the interrupt had to wait the first time; up to 1.0.3 that one was left out, a click) */
    }
    in_audio = 0; hush = 0; fm1_cpu1_sync(); laps.isr += fm1_ticks() - in_;
}
void fm1_timer5_irq(void)
{
    static u32 sub, last, acc, owed; const u32 t = fm1_ticks(); fm1_timer5_ack(); fm1_input_tick();
    acc += t - last; last = t; while (acc >= 1000u * FM1_TICKS_PER_US) { acc -= 1000u * FM1_TICKS_PER_US; ms_++; }
    if (++sub == 5u) { sub = 0; owed = 1; }
    if (in_audio && hush_at && t - st.t0 > HALF_US * hush_at / 100u * FM1_TICKS_PER_US) { hush = 1; fm1_cpu1_sync(); }
    if (!hush) lcd_tick();
    if (in_audio) { if (!sub) uac_service(); return; }                 /* (the USB port waits until the sound is made, a few ms at most; but sound over USB cannot: a packet each ms) */
    if (owed) { owed = 0; usb_poll(); jack_poll(); }
}

/* ---- the picture, on the second core */
static u32 job_t; static u8 job;
static void all_of_it(uint32_t x) { (void)x; drawn(); }
static void again(void);
static u32 drawing(void)                 /* is it still at it? (Half a second is far too long: then it is given up, and this core draws, from then on) */
{
    if (!job) return 0; if (fm1_cpu1_busy() && ms_ - job_t < 500u) return 1;
    job = 0; if (fm1_cpu1_wait()) { on2 = 0; again(); } on2 = 0; return 0;
}
static void drawn_out(void) { while (drawing()) { fm1_wdt_feed(); (void)fm1_ticks(); } }      /* before anybody else uses what it draws with */
static void draw(void)
{
    if (!whole || !fm1_cpu1_on || !lcd_irq) { picture(); return; }
    picture_of(); on2 = 1; if (fm1_cpu1_run(all_of_it, 0)) { job = 1; job_t = ms_; } else { on2 = 0; drawn(); }
}

/* ---- a screen with nothing on it but a few words */
static char *num(char *p, u32 n) { char t[11]; u32 k = 0; do t[k++] = (char)(48 + n % 10u); while (n /= 10u); while (k) *p++ = t[--k]; *p = 0; return p; }
static void lamp(u32 on) { static u8 off; u32 f; if (off == !on) return; off = !on; f = irq_save(); fm1_lcd_backlight(on); irq_restore(f); }      /* the light behind the screen (port A is the keys' too) */
static void words(const char *big, const char *a, const char *b, const char *c, i32 bar, u32 ground)
{
    const char *const L[3] = {a, b, c}; i32 y, x, k, w; static const u8 ALL_ON[15] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
    drawn_out(); lamp(1); trow = told = ALL_ON;      /* (letters are only put where the picture says that something is: here that is everywhere) */
    for (y = 0; y < 240; y += TH) {
        for (x = 0; x < 240 * TH; x++) band[x] = (u16)ground;
        w = T_L(0, 0, 3, big, 0, 0, 0) - 3; T_L(120 - w / 2, 84, 3, big, 32, y, 1);
        for (k = 0; k < 3; k++) if (L[k]) { w = T_S(0, 0, 1, L[k], 0, 0, 0) - 1; T_S(120 - w / 2, 124 + k * 16, 1, L[k], 24, y, 1); }
        if (bar >= 0) ui_rule(60, 60 + bar * 120 / 6, 184, y, 32), ui_rule(60, 180, 184, y, 6);
        lcd_run(0, (u32)y / TH, 15, band);
    }
    lcd_flush();
}
static void again(void) { u32 k; for (k = 0; k < 225; k++) thash[k] = ~thash[k]; cwas = 0xFFFFFFFFu; }      /* the picture, all of it */
static char s1[40], s2[40], s3[40];
/* the battery. The FM-1's own firmware draws one, two or three bars from 531, 561 and 591 on (Felucca's src/ui_draw.c); a full lithium cell should be near 650. What lies between is a guess until one
 * has been watched while it ran down: 'b' on the serial port says what was read while nothing was plugged in. With a computer on the cable it reads the cable, and says nothing about the battery */
static struct { u32 t, s; i32 f, off, low; } bt;
static i32 bt_pct(i32 v)
{
    static const i16 V[6] = {500, 531, 561, 591, 620, 648}, P[6] = {0, 5, 20, 50, 78, 100}; i32 k; if (v <= V[0]) return 0;
    for (k = 1; k < 6; k++) if (v < V[k]) return P[k - 1] + (P[k] - P[k - 1]) * (v - V[k - 1]) / (V[k] - V[k - 1]); return 100;
}
static void battery(u32 now)             /* twice a second */
{
    static u8 was, out; const u8 on = (u8)cabled(); i32 b, p; if (now - bt.t < 500u) return; bt.t = now;
    b = kt_batt(); if (b <= 0) return; if (on != was || !bt.f) bt.f = b * 16; was = on; bt.f += b - bt.f / 16; b = bt.f / 16;
    if (on) { bat_ = 101; out = 0; return; }
    if (out < 6) out++; else { bt.s++; bt.off = b; if (!bt.low || b < bt.low) bt.low = b; }      /* (not the first three seconds: that may be a cable just put in, before the computer has said hello) */
    p = bt_pct(b); if (bat_ < 0 || bat_ > 100 || p < bat_ - 1 || p > bat_ + 5) bat_ = p;      /* (it sinks a little when much is played, and comes back) */
}
/* the USB port as the host of a keyboard, or whatever plays (src/state.c). While it looks at what was plugged in the picture stands still, for a third of a second, or three seconds if there is no answer; the sound goes on */
static void port(u32 now)
{
    static u8 was; static u32 seen; const char *s; u32 k, c; const u8 w = usb_want;
    if (w != was) { was = w; usb_is = UB_LOOKS; usb_host_switch(w); }
    if (!w || uh.run) uh.t_ms = now; if (!w || uh.run || (i32)(now - uh.retry_ms) > 0) uh.retry_ms = now;      /* (they stand still while nothing is looked for, and a time more than 24 days ago counts as one to come: no keyboard was found until day 49) */
    usb_host_task(now); if (!w) { (void)usb_host_message(); return; }
    switch (usb_host_message()) {
    case UH_MSG_MIDI: for (s = usb_host_name(), k = 0; k < 22 && s[k]; k++) { c = (u8)s[k]; usb_who[k] = (char)(c >= 'a' && c <= 'z' ? c - 32u : c == '_' ? '-' : c); } while (k && usb_who[k - 1] == ' ') k--; usb_who[k] = 0; if (!k) u_s(usb_who, "NO NAME"); usb_is = UB_KEYS; usb_say = 1; break;
    case UH_MSG_NOMIDI: usb_is = UB_NONE; usb_say = 1; break; case UH_MSG_LOW: usb_is = UB_SLOW; usb_say = 1; break; case UH_MSG_LOST: usb_is = UB_LOOKS; usb_say = 1; break; default: break; }
    if (usb_is < UB_NONE || fm1_usb_line()) seen = now; else if (now - seen > 200u) usb_is = UB_LOOKS;      /* (it was pulled out again) */
}
static void figures(void)                /* "SOUND 41%, 63% AT MOST" .. */
{
    char *p = u_s(num(u_s(s1, "SOUND "), st.avg_q8 / 256u * 100u / HALF_US), "%, "); u_s(num(p, st.max_us * 100u / HALF_US), "% AT MOST");
    p = num(u_s(s2, "PICTURES "), st.fps10 / 10u); *p++ = '.'; u_s(num(p, st.fps10 % 10u), " A SECOND");
    p = u_s(num(u_s(s3, "LATE "), st.late), ", SHED "); p = u_s(num(p, sheds), ", CRASHES "); num(p, fm1_crash.magic == FM1_CRASH_MAGIC ? fm1_crash.count : 0u);
}
static void leave(void) { drawn_out(); lcd_flush(); fm1_cpu1_stop(); usb_detach(); fm1_delay_ms(30); guard.pending = 0; guard.failed = 0; }      /* a reset that is meant */

/* ---- the installer (ota.c): it may come at any time */
static uint8_t flash_ok; static uint32_t chip;
static uint32_t ota_now_ms(void) { return ms_; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int ota_in_area(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off) { uint32_t took; if (!ota_in_area(off, 0x1000u) || (off & 0xFFFu)) return -8; return fl_erase4k(off, &took); }
static int ota_prog(uint32_t off, const void *p, uint32_t n) { return ota_in_area(off, n) ? fl_write(off, p, n) : -8; }
static int ota_fread(uint32_t off, void *p, uint32_t n) { return fl_read(off, p, n); }
static void ota_show(uint32_t step, int32_t code)
{
    if (step < 9u) { words("UPDATE", "LEAVE IT PLUGGED IN", 0, 0, step > 6u ? 6 : (i32)step, 0); return; }
    if (code == 1) u_s(s1, "DONE"); else num(u_s(s1, "NOT DONE: "), (u32)(code < 0 ? -code : code));
    words("UPDATE", s1, 0, 0, -1, 0); fm1_delay_ms(1500);
}
static void ota_commit(const uint8_t *parm) { leave(); fm1_enter_update(parm); }

static void hexs(char *p, u32 v) { u32 i; for (i = 8; i--;) *p++ = "0123456789ABCDEF"[v >> (4u * i) & 15u]; *p = 0; }
static void fm1_fault(const fm1_crash_t *c)      /* say where, and start again */
{
    fm1_audio_stop(); fm1_cpu1_stop(); fm1_cpu1_on = job = on2 = 0; lcd_irq = 0;      /* (no interrupt comes any more: this core alone) */
    hexs(u_s(s1, "AT "), c->pc); hexs(u_s(s2, "WHY "), c->emu); hexs(u_s(s3, "FROM "), c->rets);
    words("IT CRASHED", s1, s2, s3, -1, 0x3000); fm1_delay_ms(4000); fm1_reboot();
}

/* ---- the serial port: 'p' the figures, 'c' the last crash, 'w' where a picture's time goes, 'v' which one this is, 'b' the battery, 's' the screen's wire;
 * '0' '1' '2' '3' '4': 60, 30, 20, 15, 12 MHz for it, 'd' who draws, 'q' when the picture waits for the sound, 'n' when a note is taken away: until it is switched off. 'h' how long the blocks of sound took */
static void put(char c) { if (!cdc.dtr || co_w - co_r >= CO_N) return; cdc_out[co_w % CO_N] = (uint8_t)c; RING_PUBLISH(); co_w++; }
static void puts_(const char *s) { while (*s) put(*s++); }
/* the chip's two supplies. The boot loader leaves them at levels 3 and 11, 1.40 and 1.26 V; with both cores at work some FM-1s then read their memory wrong, a bit here and there: a crash, a click or a loud noise, on one unit and never on the next
 * (fm1-x0x's issues 10 and 21, felucca-bsp's fm1_sys.h). So up to 7 and 15, 1.60 and 1.38 V, as M-VAVE's own firmware V15 does when it starts, at the same speed. Before the second core starts, with no interrupt on yet; three tries, and rails[] says what came of it */
static u8 rails[4];
static void supply(void)
{
    u32 k; rails[0] = (u8)fm1_vdc14(); rails[1] = (u8)fm1_sysvdd();
    for (k = 0; k < 3u; k++) { fm1_vdc14_raise(7u); fm1_sysvdd_raise(15u); if (fm1_vdc14() == 7u && fm1_sysvdd() == 15u) break; }
    rails[2] = (u8)fm1_vdc14(); rails[3] = (u8)fm1_sysvdd();
}
static void console(void)
{
    static char was, was2; char c;
    while (ci_r != ci_w) {
        const u32 p_ = was == '=' && was2 == '='; was2 = was; was = c = (char)cdc_in[ci_r % CI_N]; ci_r++; if (((c >= '0' && c <= '4') || c == 'd' || c == 'q' || c == 'n') && !p_) continue;      /* (what changes something wants == before it: there are programs that ask every serial port whether it is a modem or a printer, and a modem's settings have a = in them) */
        if (c == 'p') { figures(); puts_(s1); puts_("; "); puts_(s2); puts_("; "); puts_(s3); puts_(fm1_cpu1_on ? whole ? "; TWO CORES" : "; TWO CORES, HALF AND HALF" : "; ONE CORE, WHY "); if (fm1_cpu1_on) { char t[12]; puts_(", STACK "); num(t, fm1_cpu1_stack_used()); puts_(t); puts_(" OF 4096"); } if (!fm1_cpu1_on) { char t[12]; num(t, fm1_cpu1_gave_up); puts_(t); } puts_("\r\n"); st.max_us = 0; }
        if (c >= '0' && c <= '4') { drawn_out(); lcd_speed((u32)(c - '0')); again(); }
        if (c == 'd') { drawn_out(); whole ^= 1u; puts_(whole ? "SECOND CORE: ALL OF THE PICTURE\r\n" : "SECOND CORE: HALF OF THE FIGURE\r\n"); }
        if (c == 's' || (c >= '0' && c <= '4')) { char t[12]; const u32 n = laps.n[0] + laps.n[1]; puts_("SCREEN "); num(t, 60u / (lcd_b + 1u)); puts_(t); puts_(" MHZ, WAITED "); num(t, lcd_waited / (n | !n) / FM1_TICKS_PER_US); puts_(t); puts_(" US A PICTURE, CHIP "); hexs(t, chip); puts_(t); puts_("\r\n"); }
        if (c == 'b') { char t[12]; puts_("BATTERY "); num(t, (u32)bt.f / 16u); puts_(t); puts_(", ALONE "); num(t, (u32)bt.off); puts_(t); puts_(", LOWEST "); num(t, (u32)bt.low); puts_(t); puts_(", FOR "); num(t, bt.s / 2u); puts_(t); puts_(" S\r\n"); }
        if (c == 'q') { char t[12]; hush_at = hush_at == 60u ? 45u : hush_at ? 0 : 60u; puts_("THE PICTURE WAITS FROM "); num(t, hush_at); puts_(t); puts_(hush_at ? " %\r\n" : " (NEVER)\r\n"); }
        if (c == 'n') { lasting ^= 1u; puts_(lasting ? "NOTES GO: WHERE IT LASTS\r\n" : "NOTES GO: AT ONCE\r\n"); }
        if (c == 'h') { u32 k; char t[12]; puts_("BLOCKS UNDER 60 70 80 85 90 95 100 % AND OVER:"); for (k = 0; k < 8; k++) { puts_(" "); num(t, st.h[k]); puts_(t); st.h[k] = 0; } puts_("; THE PICTURE WAITED "); num(t, held_ / FM1_TICKS_PER_US / 1000u); held_ = 0; puts_(t); puts_(" MS\r\n"); }
        if (c == 'v') puts_("COLD NEON " VERSION_ "\r\n");
        if (c == 'u') { u32 k; char t[12]; const u32 f = irq_save(), a = fm1_vdc14(), b = fm1_sysvdd(); irq_restore(f); puts_("SUPPLY"); for (k = 0; k < 6u; k++) { puts_(k == 0 ? " FOUND " : k == 2u ? ", SET " : k == 4u ? ", NOW " : "/"); num(t, k < 4u ? rails[k] : k == 4u ? a : b); puts_(t); } puts_("\r\n"); }
        if (c == 'w') { u32 l, k; for (l = 0; l < 2; l++) { char t[12]; puts_(l ? "LIGHT" : "FULL"); for (k = 0; k < 9; k++) { puts_(" "); num(t, laps.w[l][k] / (laps.n[l] | !laps.n[l]) / FM1_TICKS_PER_US); puts_(t); laps.w[l][k] = 0; } puts_(" US, "); num(t, laps.n[l]); puts_(t); puts_(" OF THEM\r\n"); laps.n[l] = 0; } lcd_waited = 0; }
        if (c == 'c') { if (fm1_crash.magic != FM1_CRASH_MAGIC) puts_("no crash\r\n"); else { char h[9]; hexs(h, fm1_crash.pc); puts_("pc "); puts_(h); hexs(h, fm1_crash.rets); puts_(" rets "); puts_(h); hexs(h, fm1_crash.emu); puts_(" emu "); puts_(h); hexs(h, fm1_crash.sp); puts_(" sp "); puts_(h); puts_("\r\n"); } }
    }
}

static void box_runs(void)
{
    u32 k, last = 0, both_t = 0, left = 0, n = 0, t10 = 0; i32 pot;
    if (!guard.failed) { const u32 f = irq_save(); fm1_cpu1_bar_build(h32((u32)VERSION_[0] << 16 | (u32)VERSION_[sizeof VERSION_ - 2u] << 8 | FIG_N)); fm1_cpu1_start(); irq_restore(f); }      /* at power-on, before everything else; not after a start that failed */
    {   const u32 id = chip = fl_jedec(); flash_ok = id == 0x856014u || id == 0xB36014u; if (flash_ok) ota_boot_cleanup(); }      /* the two chips it knows how to write */
    lcd_init(); lcd_speed(flash_ok ? 1u : 4u); fm1_input_init(); fm1_adc_init();
    for (k = 0; k < 8; k++) seed_keep = h32(seed_keep ^ (u32)fm1_adc_read(FM1_ADC_BATT) << 12 ^ fm1_ticks()) + k;          /* another night each time */
    box_boot(seed_keep); usb_can = 1;
    pot = fm1_adc_read(FM1_ADC_MASTER); if (pot >= 0) bx.mst = pot;
    if (fm1_audio_init(abuf, 2 * HALF, isr_alnk0, 3)) mute = 1;
    fm1_uart1_midi_init(jack_ring, JACK_N); usb_start(); fm1_led_levels_start(); fm1_timer5_start(isr_timer5, 4); lcd_flush(); lcd_irq = 1; fm1_guard_lock_top(); fm1_irq_enable_all();
    for (;;) {
        const u32 now = ms_, oo = 1u << B_OD | 1u << B_OU;
        fm1_wdt_feed(); port(now); usb_retry(now); console();
        if (now > 30000u && guard.pending) { guard.pending = 0; guard.failed = 0; }                                         /* it runs */
        kt_poll(now); pot = kt_master(); if (pot >= 0) { static i32 p8 = -1; if (p8 < 0) p8 = pot * 8; p8 += pot - p8 / 8; bx.mst = clampi(p8 / 8, 0, 1023); }
        battery(now);
        ota_service();
        if (usb.ota_req) { usb.ota_req = 0; drawn_out(); lcd_flush(); mute = 1; if (flash_ok) ota_session(); mute = 0; again(); }         /* it comes back only if nothing came of it */
        if (usb.uboot_req) { fm1_audio_stop(); words("RESCUE MODE", "TO LEAVE: UNPLUG THE CABLE,", "THEN SWITCH OFF AND ON", 0, -1, 0); leave(); fm1_enter_uboot(); }
        /* OCT- and OCT+ held: for two seconds nothing, then how hard it works and how long is left, after five the chip's rescue mode, for a repair program: no install page finds the FM-1 in it (up to 1.0.3 the screen called it UPDATE MODE) */
        if ((bx.btn & oo) != oo) { if (left) { left = 0; drawn_out(); again(); } both_t = now; }
        else if (now - both_t > 5000u) { fm1_audio_stop(); words("RESCUE MODE", "TO LEAVE: UNPLUG THE CABLE,", "THEN SWITCH OFF AND ON", 0, -1, 0); leave(); fm1_enter_uboot(); }
        else if (now - both_t > 2000u) { const u32 l = (5999u - (now - both_t)) / 1000u; if (l != left) { char t[24]; left = l; figures(); num(u_s(t, "RESCUE MODE IN "), l); words(t, s1, s2, s3, -1, 0); } }
        if (!drawing() && !left && ms_ - last >= 40u) { static u32 over; const u32 is = ms_, d = (is - last) * 16u + over; pic_dt = d / 50u; over = d % 50u; if (pic_dt > 96u) pic_dt = 96u; last = is; draw(); n++; }      /* 25 a second at most */
        if (!left) lamp(!S.asleep);
        lcd_pump();
        if (now - t10 >= 4000u) { st.fps10 = n * 10000u / (now - t10); n = 0; t10 = now; }
    }
}
void fm1_cstart(void)
{
    uint32_t *s, *d; fm1_cpu1_stop(); fm1_time_init(); fm1_wdt_arm(0x0D);
    if (guard.magic != 0x41465431u || guard.pending > 1u || guard.failed > 1u) { guard.magic = 0x41465431u; guard.failed = 0; guard.pending = 0; }
    if (guard.pending) guard.failed++;
    guard.pending = 1;
    if (guard.failed >= 2u) { guard.failed = 0; guard.pending = 0; fm1_enter_uboot(); }                                      /* twice in a row it didn't last half a minute */
    fm1_irq_init();
    for (d = _bss_start; d < _bss_end; d++) *d = 0;
    for (d = _low_start; d < _low_end; d++) *d = 0;
    for (s = _data_load, d = _data_start; d < _data_end; s++, d++) *d = *s;
    for (s = _rt_load, d = _rt_start; d < _rt_end; s++, d++) *d = *s;
    fm1_guard_enable(FM1_GUARD_STACK | FM1_GUARD_WRITE | FM1_GUARD_BUS | FM1_GUARD_PC);
    supply(); box_runs(); for (;;) ;
}
