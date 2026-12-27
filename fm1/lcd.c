/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments: the panel's setup and the way it is spoken to (Felucca's firmware/src/lcd.c)
 * Copyright (C) 2026 Standby Light: the queue */
/* The FM-1's screen: ST7789, 240 x 240, set up at 12 MHz, then quicker (lcd_speed; bsp/boards/fm1/fm1_lcd_hw.h has the wiring). What is to go there is copied into a ring and waits its
 * turn: while one run of tiles is on the wire, the picture goes on with the next rows. The clock's interrupt sends the next one off (lcd_tick; until it runs, and after a crash, whoever draws does it).
 * So whoever draws, on whichever core, only fills the queue, and never touches the wire: rq_w is his, rq_r is the wire's. */
#define RB_PX (4 * 240 * 16)             /* four rows of tiles */
#define RB_Q 32
#ifndef LCD_SYNC
#define LCD_SYNC() (void)0               /* what one core has written, the other one sees */
#define LCD_MINE() 1
#endif
static u16 rb[RB_PX] __attribute__((aligned(4))); static u32 rb_w;
static struct { u16 at, x, y, w; } rq[RB_Q]; static volatile u32 rq_r, rq_w; static volatile u8 lcd_irq; static volatile u8 rq_on, small_[64] __attribute__((aligned(4)));      /* rq_r .. rq_w: waiting; rq_on: the first of them is on the wire */
static void lcd_wait_(void) { fm1_lcd_wait(); fm1_lcd_deselect(); }
static void lcd_cmd(u32 c) { fm1_lcd_send_cmd((uint8_t)c); lcd_wait_(); }
static void lcd_small(const u8 *p, u32 n) { u32 k; for (k = 0; k < n; k++) small_[k] = p[k]; if (n) { fm1_lcd_send_data((const void *)small_, n); lcd_wait_(); } }
static void lcd_window(u32 x0, u32 y0, u32 x1, u32 y1) { const u8 a[4] = {0, (u8)x0, 0, (u8)x1}, b[4] = {0, (u8)y0, 0, (u8)y1}; lcd_cmd(0x2A); lcd_small(a, 4); lcd_cmd(0x2B); lcd_small(b, 4); lcd_cmd(0x2C); }
static void lcd_step(u32 wait)           /* what is on the wire: done? Then the next */
{
    if (rq_on) { if (!wait && !(FM1_LCD_SPI_CON & 0x8000u)) return; lcd_wait_(); rq_on = 0; rq_r++; }
    if (rq_r != rq_w) { const u32 i = rq_r % RB_Q; lcd_window(rq[i].x, rq[i].y, rq[i].x + rq[i].w - 1u, rq[i].y + 15u); fm1_lcd_send_data(&rb[rq[i].at], (u32)rq[i].w * 32u); rq_on = 1; }
}
static void lcd_tick(void) { if (lcd_irq) lcd_step(0); }
static void lcd_pump(void) { BREATH(); if (!lcd_irq) lcd_step(0); }
typedef struct { u32 r, t; } since_t;
static void lcd_more(since_t *s)         /* there is something on the wire: until it is done. (No interrupt comes and nothing has moved for a tenth of a second: then the first core does it itself, from then on) */
{
    if (!lcd_irq) { lcd_step(1); return; } LCD_SYNC(); { const u32 t = fm1_ticks(), r = rq_r; if (r != s->r || !s->t) { s->r = r; s->t = t | 1u; } else if (t - s->t > 100000u * FM1_TICKS_PER_US && LCD_MINE()) lcd_irq = 0; }
}
static u32 lcd_waited, lcd_b = 4u;      /* how long the picture stood still because the wire was busy (ticks, the sound's share too); the speed: 60 MHz / (lcd_b + 1) */
static void lcd_flush(void) { since_t s = {0, 0}; while (rq_r != rq_w) lcd_more(&s); }
static u32 rb_take(u32 n)                /* room for n pixels, side by side */
{
    u32 t = 0, on = 0; since_t s = {0, 0};
    for (;; lcd_waited += on ? fm1_ticks() - t : 0u) {
        if (rq_r == rq_w) return rb_w = 0;
        if (rq_w - rq_r < RB_Q) {
            const u32 r = rq[rq_r % RB_Q].at;                          /* the oldest that is still needed */
            if (rb_w > r) { if (RB_PX - rb_w >= n) return rb_w; if (r > n) return rb_w = 0; }
            else if (r > rb_w + n) return rb_w;
        }
        on = 1; t = fm1_ticks(); lcd_more(&s);
    }
}
static void lcd_run(u32 tx, u32 ty, u32 w, const u16 *s)
{
    const u32 px_ = w * 16u, n = px_ * 16u, at = rb_take(n), i = rq_w % RB_Q; u32 j, k; u32 *d = (u32 *)&rb[at]; const u32 *p = (const u32 *)s;
    for (j = 0; j < 16; j++, p += 120) for (k = 0; k < px_ / 2u; k++) { const u32 v = p[k]; *d++ = (v & 0x00FF00FFu) << 8 | (v >> 8 & 0x00FF00FFu); }
    rq[i].at = (u16)at; rq[i].x = (u16)(tx * 16u); rq[i].y = (u16)(ty * 16u); rq[i].w = (u16)px_; rb_w = at + n; LCD_SYNC(); rq_w++; LCD_SYNC();
    lcd_pump();
}
/* ST7789V: the panel's whole setup as the FM-1's own firmware sends it; newer panels need all of it (Felucca #339, #338, #334).
 * cmd, n, n bytes; cmd 0x00: wait, about that many ms */
static const u8 LCD_SEQ[] = {
    0x01, 0, 0x00, 1, 150, 0x28, 0, 0x00, 1, 100, 0x11, 0, 0x00, 1, 120,
    0xB2, 5, 0x0C, 0x0C, 0x0C, 0x00, 0x33, 0xB7, 1, 0x56, 0xBB, 1, 0x18, 0xC0, 1, 0x2C, 0xC2, 1, 0x01, 0xC3, 1, 0x1F, 0xC4, 1, 0x20, 0xC6, 1, 0x0F, 0xD0, 2, 0xA6, 0xA1,
    0xE0, 14, 0xD0, 0x0D, 0x14, 0x0B, 0x0B, 0x07, 0x3A, 0x44, 0x50, 0x08, 0x13, 0x13, 0x2D, 0x32,
    0xE1, 14, 0xD0, 0x0D, 0x14, 0x0B, 0x0B, 0x07, 0x3A, 0x44, 0x50, 0x08, 0x13, 0x13, 0x2D, 0x32,
    0x36, 1, 0x00, 0x3A, 1, 0x55, 0xE7, 1, 0x00, 0x51, 1, 0xFF, 0x21, 0, 0x13, 0};
/* X0X and AMB-1's base have this wire at 60 MHz on many FM-1s, Optimist one that is black at 60 and right at 30; the panel's own limit is 62. The newer FM-1s (flash chip B36014) have
 * another panel, which a quick wire is said to make worse (Felucca #339); with the whole setup above it is clean at 30 on the one that was looked at (2026-12-24, real/fm1screen.py). So 30, and 12 on
 * an FM-1 with a chip that isn't known. Only when nothing is on the wire */
static void lcd_speed(u32 b) { lcd_flush(); lcd_b = b; fm1_lcd_baud(b); }
static void lcd_spin(u32 n) { for (volatile u32 i = 0; i < n; i++) ; }
static void lcd_init(void)
{
    u32 r; fm1_lcd_hw_init(); lcd_spin(2000000u);
    for (r = 0; r < sizeof LCD_SEQ; r += 2u + LCD_SEQ[r + 1u]) {
        if (LCD_SEQ[r] == 0x00u) { lcd_spin(LCD_SEQ[r + 2u] * 25000u); continue; }
        lcd_cmd(LCD_SEQ[r]); lcd_small(&LCD_SEQ[r + 2u], LCD_SEQ[r + 1u]);
    }
    fm1_lcd_baud(4u);                                                  /* 12 MHz */
    for (r = 0; r < 240 * 16; r++) band[r] = 0;
    for (r = 0; r < 15; r++) lcd_run(0, r, 15, band);
    lcd_flush(); lcd_cmd(0x29);
}
