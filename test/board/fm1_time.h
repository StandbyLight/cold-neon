/* a make-believe FM-1 for test/board.c: time passes when the program looks at the clock, feeds the watchdog, waits for the screen or reads a pot; what is due then interrupts it.
 * All the other headers of the hardware layer that fm1/main.c asks for are this one too. */
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define FM1_TICKS_PER_US 24u
#define LOW_RAM
#define FM1_INLINE static inline
static uint64_t T_; static uint32_t irq_off_ = 1, lvl_, t5_on, au_on, au_play, au_pend, wd_last, wd_gap; static uint64_t t5_next, au_next; static uint32_t au_cost = 1100;    /* the sound's work, us a half buffer */
void fm1_timer5_irq(void); void fm1_alnk0_irq(void); static void each_ms(void);
#define AU_T 69632u                        /* 128 frames at 44118 Hz */
/* what the chip plays: two blocks in each half. Was each there when it got to it, and new? (au_old: how many were not) */
static uint64_t au_from[2], au_done[2][2]; static uint32_t au_old, au_w, au_b;
static uint32_t au_wait;      /* us: how long the sound's interrupt waits for whoever is at it (the timer's, or a moment without interrupts) */
static void au_swap(void) { uint32_t h = au_play, c; for (c = 0; c < 2; c++) if (au_from[h] && T_ > 48000000ull && !(au_done[h][c] > au_from[h] - AU_T && au_done[h][c] <= au_from[h] + c * (AU_T / 2))) au_old++; au_play ^= 1; au_from[au_play] = T_; au_next += AU_T; au_pend = 1; }
static void adv(uint32_t us)
{
    uint64_t end = T_ + us * 24ull;
    for (;;) {
        uint64_t n = end; int w = 0;
        if (t5_on && t5_next < n) n = t5_next, w = 1;
        if (au_on && au_next < n) n = au_next, w = 2;
        T_ = n > T_ ? n : T_; if (!w) return;
        if (w == 2) { if (lvl_ >= 1 || irq_off_) { au_swap(); continue; } au_swap(); }
        if (w == 1) { t5_next += 2400; if (lvl_ < 2 && !irq_off_) { uint32_t l = lvl_; lvl_ = 2; fm1_timer5_irq(); lvl_ = l; if (!l) each_ms(); } }
        if (au_pend && lvl_ == 0 && !irq_off_) { T_ += au_wait * 24u; lvl_ = 1; fm1_alnk0_irq(); lvl_ = 0; }
    }
}
static uint32_t fm1_ticks(void) { if (lvl_ == 0) adv(1); return (uint32_t)T_; }
static void fm1_time_init(void) {}
static void fm1_delay_ms(uint32_t n) { while (n--) adv(1000); }
/* sys */
static void stop(const char *why);
static uint32_t wd_armed; static void fm1_wdt_arm(uint8_t t) { wd_armed = t; wd_last = 0; }
static void fm1_wdt_feed(void) { uint32_t now = (uint32_t)(T_ / 24000u); if (now - wd_last > wd_gap) wd_gap = now - wd_last; wd_last = now; adv(5); }
/* the two supplies as the boot loader leaves them; one step takes 100 us; c1 asks what they were when it started */
static uint32_t v14_ = 3, vsys_ = 11, v_stuck; static uint32_t fm1_vdc14(void) { return v14_; } static uint32_t fm1_sysvdd(void) { return vsys_; }
static void fm1_vdc14_raise(uint32_t l) { if (!irq_off_) stop("the supply changed with interrupts on"); while (v14_ < l && !v_stuck) v14_++, T_ += 2400; }
static void fm1_sysvdd_raise(uint32_t l) { if (v14_ < 7 && !v_stuck) stop("the core's supply raised before the one it comes from"); while (vsys_ < l && !v_stuck) vsys_++, T_ += 2400; }
static void fm1_reboot(void) { stop("reboot"); }
static void fm1_enter_uboot(void) { stop("uboot"); }
static uint8_t upd_[112]; static void fm1_enter_update(const uint8_t *p) { memcpy(upd_, p, 112); stop("update"); }
/* irq, guard, timer */
typedef struct { uint32_t magic, count, pc, emu, rets, sp; } fm1_crash_t; static fm1_crash_t fm1_crash;
#define FM1_CRASH_MAGIC 0xC0DEDEADu
static void fm1_fault(const fm1_crash_t *c);
static void fm1_irq_init(void) {} static void fm1_irq_enable_all(void) { irq_off_ = 0; }
static uint32_t irq_save(void) { uint32_t o = irq_off_; irq_off_ = 1; return o; } static void irq_restore(uint32_t o) { irq_off_ = o; }
enum { FM1_GUARD_STACK = 1, FM1_GUARD_WRITE = 2, FM1_GUARD_BUS = 4, FM1_GUARD_PC = 8 }; static uint32_t guards_, locked_; static void fm1_guard_enable(uint32_t w) { guards_ = w; } static void fm1_guard_lock_top(void) { locked_ = 1; }
static void fm1_timer5_start(void (*f)(void), uint32_t p) { if (!irq_off_) stop("timer started with interrupts on"); t5_on = p == 4; t5_next = T_ + 2400; } static void fm1_timer5_ack(void) {}
/* input: the matrix's own numbers */
static struct { volatile uint32_t buttons, notes; } fm1_in; static int32_t enc_[7]; static uint32_t in_ticks; static volatile uint8_t fm1_led_lv[41]; static uint32_t leds_on; static int32_t pot_ = 700, batt_ = 600;
static struct { uint16_t con; uint8_t drive, probe; volatile uint8_t pend; uint16_t master; } fm1_an; static uint32_t press_[27], an_n, an_clash;      /* the keys' own readings: 1023 open, less the harder it is pressed */
#define FM1_ADC_CON(d, l) ((uint32_t)((d) & 7u) | 8u | ((uint32_t)((l) & 15u) << 12))
static void kt_sample(int32_t n, uint32_t v, uint32_t driven);
static void fm1_input_init(void) {} static void fm1_input_tick(void) { in_ticks++; if (fm1_an.pend) { const uint32_t k = in_ticks % 22u; fm1_an.pend = 0; if (k < 20u) { if (fm1_in.notes >> k & 1u) kt_sample((int32_t)k, press_[k] + in_ticks / 22u % 3u, 1); } else fm1_an.master = (uint16_t)pot_; } if (fm1_an.con) fm1_an.pend = 1, an_n++; } static int32_t fm1_enc_take(uint32_t k) { int32_t n = enc_[k]; enc_[k] = 0; return n; } static void fm1_led_levels_start(void) { leds_on = 1; }
#define FM1_ADC_MASTER 1u
#define FM1_ADC_BATT 2u
static void fm1_adc_init(void) {} static int32_t fm1_adc_read(uint32_t c) { if (fm1_an.con || fm1_an.pend) an_clash++; adv(20); return c == FM1_ADC_MASTER ? pot_ : batt_; }
/* sound */
#define FM1_AUDIO_HALF 0x80u
static int32_t *au_buf; static uint32_t au_words, au_peak, au_n, au_nested, au_stop; static int au_err;
static int fm1_audio_init(int32_t *b, uint32_t w, void (*f)(void), uint32_t p) { if (!irq_off_) stop("sound started with interrupts on"); memset(b, 0, w * 8); if (au_err) return au_err; au_buf = b; au_words = w; au_on = p == 3; au_next = T_ + AU_T; return 0; }
static uint8_t fm1_audio_pending(void) { return au_pend ? FM1_AUDIO_HALF : 0; }      /* (the flag stays until it is taken back; one that comes while the work is done and is taken back after it is lost) */ static void fm1_audio_ack_aux(uint8_t p) {}
static uint32_t fm1_audio_free_half(void) { au_b = 0; return au_w = au_play ^ 1u; }
static void fm1_audio_ack_half(void) { au_pend = 0; }
#define BLOCK_DONE() au_block()
static uint32_t (*au_costs)(uint32_t ms);      /* (by the clock: the test itself only gets its turn when nothing else is due) */
static void au_block(void) { uint32_t k; const int32_t *b = au_buf; if (au_costs) au_cost = au_costs((uint32_t)(T_ / 24000u)); adv(au_cost / 2); if (au_b < 2) au_done[au_w][au_b++] = T_; if (au_b != 2) return; au_n++; for (k = 0; k < au_words * 2; k++) { uint32_t a = (uint32_t)abs(b[k]); if (a > 8388607u) stop("a sample beyond 24 bits"); if (a > au_peak) au_peak = a; } }
static void fm1_audio_stop(void) { au_on = 0; au_stop++; }
/* the screen: what arrives is read from memory only when it is sent */
static uint16_t seen[57600]; static uint32_t w_x0, w_x1, w_y0, w_y1, w_cmd, w_n, w_err, w_on; static const uint8_t *w_p; static uint64_t w_end;
static void w_done(void) { uint32_t k; if (!w_p) return; if (w_cmd == 0x2A) w_x0 = w_p[1], w_x1 = w_p[3]; else if (w_cmd == 0x2B) w_y0 = w_p[1], w_y1 = w_p[3]; else if (w_cmd == 0x2C) { if (w_n != (w_x1 - w_x0 + 1) * (w_y1 - w_y0 + 1) * 2 || w_x1 > 239 || w_y1 > 239) w_err++; else for (k = 0; k < w_n / 2; k++) seen[(w_y0 + k / (w_x1 - w_x0 + 1)) * 240 + w_x0 + k % (w_x1 - w_x0 + 1)] = (uint16_t)(w_p[k * 2] << 8 | w_p[k * 2 + 1]); } w_p = 0; }
static uint32_t spi_(void) { adv(30); return T_ >= w_end ? 0x8000u : 0u; }
#define FM1_LCD_SPI_CON spi_()
static void fm1_lcd_hw_init(void) {} static uint32_t w_baud = 4, w_slow = 1; static void fm1_lcd_baud(uint32_t b) { if (w_p) w_err++; w_baud = b; } static void fm1_lcd_deselect(void) {} static uint32_t lamp_ = 1; static void fm1_lcd_backlight(uint32_t on) { if (!irq_off_) w_err++; lamp_ = on; }
static int fm1_lcd_wait(void) { while (T_ < w_end) adv(5); w_done(); return 0; }
static void fm1_lcd_send_cmd(uint8_t c) { if (w_p) w_err++; w_cmd = c; if (c == 0x29) w_on = 1; w_end = T_ + 24; }
static void fm1_lcd_send_data(const void *p, uint32_t n) { if (w_p) w_err++; w_p = p; w_n = n; w_end = T_ + n * 16u * (w_baud + 1u) / 5u; if (!w_on && w_baud != 4u) w_slow = 0; }            /* 12 MHz: 0.67 us a byte */
/* flash */
static uint8_t nor[0x100000]; static uint32_t fl_id = 0x856014u, fl_bad, fl_writes;
static uint32_t fl_jedec(void) { return fl_id; }
#define FL_IN(off, n, a, b) ((off) >= (a) && (off) < (b) && (n) <= (b) - (off))
static int fl_erase4k(uint32_t o, uint32_t *t) { fl_writes++; if (o < 0xE0000u || o >= 0xE5000u) fl_bad++; else memset(nor + o, 255, 4096); adv(20000); return 0; }
static int fl_write(uint32_t o, const void *p, uint32_t n) { uint32_t i; fl_writes++; if (o < 0xE0000u || o + n > 0xE5000u) fl_bad++; else for (i = 0; i < n; i++) nor[o + i] &= ((const uint8_t *)p)[i]; adv(700); return 0; }
static int fl_read(uint32_t o, void *p, uint32_t n) { memcpy(p, nor + o, n); return 0; }
