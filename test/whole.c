#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define lcd_run web_run
#define lcd_pump web_pump
#define INJECT
static volatile int hush_, waits_; static void breath_(void);
#define BREATH() do { if (__atomic_load_n(&hush_, __ATOMIC_ACQUIRE)) breath_(); } while (0)      /* (the picture stands still while the sound is short of time: fm1/main.c) */
#define LCD_SYNC() __sync_synchronize()
#define LCD_MINE() 0
#include <sched.h>
#include "../web/aft_web.c"
#undef lcd_run
#undef lcd_pump
/* the wire */
typedef uint32_t uint32_t_;
static __thread int second_; static void breath_(void) { if (!second_) return; waits_++; while (__atomic_load_n(&hush_, __ATOMIC_ACQUIRE)) sched_yield(); }
static u32 spi_con, w_busy, w_cmd, w_n, w_x0, w_x1, w_y0, w_y1, w_px, errs; static const u8 *w_p; static u8 w_arg[8]; static u16 seen[57600];
static u32 q_ = 7; static u32 qr(u32 n) { q_ ^= q_ << 13; q_ ^= q_ >> 17; q_ ^= q_ << 5; return q_ % n; }
static void w_done(void)                 /* the bytes are read from memory only when they are sent: what is overwritten too early shows */
{
    u32 k; if (!w_p) return;
    if (w_cmd == 0x2A) w_x0 = w_p[1], w_x1 = w_p[3]; else if (w_cmd == 0x2B) w_y0 = w_p[1], w_y1 = w_p[3];
    else if (w_cmd == 0x2C) { if (w_n != (w_x1 - w_x0 + 1) * (w_y1 - w_y0 + 1) * 2) errs++; for (k = 0; k < w_n / 2; k++) { u32 x = w_x0 + k % (w_x1 - w_x0 + 1), y = w_y0 + k / (w_x1 - w_x0 + 1); if (x > 239 || y > 239) { errs++; break; } seen[y * 240 + x] = (u16)(w_p[k * 2] << 8 | w_p[k * 2 + 1]); } }
    w_p = 0;
}
static u32 spi_read(void) { if (w_busy) { w_busy--; return 0; } return 0x8000u; }
#define FM1_LCD_SPI_CON spi_read()
static void fm1_lcd_wait(void) { w_busy = 0; w_done(); }
static void fm1_lcd_deselect(void) {}
static void fm1_lcd_send_cmd(u8 c) { if (w_p) errs++; w_cmd = c; }
static void fm1_lcd_send_data(const void *p, u32 n) { if (w_p) errs++; w_p = p; w_n = n; w_busy = qr(3) ? qr(n / 64 + 2) : qr(2) ? 0 : 400; }
static void fm1_lcd_hw_init(void) {}
static void fm1_lcd_baud(u32 b) { if (w_p) errs++; }
static u32 fm1_ticks(void);
#define FM1_TICKS_PER_US 1u
#include "../fm1/lcd.c"
static u32 fm1_ticks(void) { sched_yield(); return 0; }
static void wire_run(u32 tx, u32 ty, u32 w, const u16 *s) { lcd_run(tx, ty, w, s); }
static void wire_pump(void) { lcd_pump(); }
/* the picture on one thread (the second core), everything else on the other: the sound, the hands, the clock's interrupt that sends the picture off. Truly at the same time.
 * whole SEED PICTURES; with -fsanitize=thread: what do the two both touch? (test/whole.sh) */
#include <pthread.h>
#include <semaphore.h>
#include <sched.h>
static sem_t go_s; static volatile int busy_; static void *second(void *x) { second_ = 1; for (;;) { sem_wait(&go_s); drawn(); __atomic_store_n(&busy_, 0, __ATOMIC_RELEASE); } return x; }
static u32 blocks_; static i16 tmp_[BLK * 2];
static void one(void)                    /* the interrupt */
{
    static u32 keys; u32 k; if (!qr(4)) lcd_tick(); if (!qr(9)) box_buttons(qr(3) ? 0 : 1u << qr(14) | (qr(4) ? 0 : 1u << qr(14))); if (!qr(7)) box_knob(qr(7), (i32)qr(17) - 8); if (!qr(20)) box_knob(2, 1);
    if (!qr(12)) { keys ^= 1u << qr(27); if (!qr(5)) keys = 0; box_keys(keys); } if (!qr(40)) box_midi(0x80u | qr(2) << 4 | (qr(8) ? 0 : 0x30u), qr(128), qr(128)); if (!qr(60)) box_midi(qr(2) ? 0x9Fu : 0x8Fu, qr(70), qr(128)); if (!qr(60)) box_midi(0xB0u | qr(16), qr(2) ? 20u + qr(5) : 102u + qr(12), qr(3) ? qr(128) : 0); pic_dt = 10u + qr(36); if (!qr(3000)) shed(1u + qr(3));
    if (!qr(200)) { M.age = (i32)qr(CTL * 30); } box_block(tmp_); blocks_++; (void)k;
}
static void inject(void) {}
int main(int c, char **v)
{
    u32 f, k, n = (u32)atoi(v[2]), during = 0; pthread_t t; q_ = (u32)atoi(v[1]) * 7919u + 1u; web_dm_seed(q_); web_boot(); sem_init(&go_s, 0, 0); pthread_create(&t, 0, second, 0); lcd_irq = 1;
    for (f = 0; f < n; f++) {
        for (k = 0; k < 6 + qr(20); k++) one();
        picture_of(); __atomic_store_n(&busy_, 1, __ATOMIC_RELEASE); sem_post(&go_s); while (__atomic_load_n(&busy_, __ATOMIC_ACQUIRE)) { if (!qr(40)) { const int h = !qr(3); if (h) __atomic_store_n(&hush_, 1, __ATOMIC_RELEASE); one(); during++; if (h) __atomic_store_n(&hush_, 0, __ATOMIC_RELEASE); } lcd_tick(); sched_yield(); }
        while (rq_r != rq_w) lcd_tick(); w_done();
        for (k = 0; k < 57600; k++) if (seen[k] != (u16)(fb[k] >> 8 | fb[k] << 8)) { errs++; fprintf(stderr, "picture %u: the screen differs at %u,%u\n", f, k % 240, k / 240); break; }
    }
    printf("%u pictures, %u blocks of sound, %u of them during a picture, which waited %d times, %u wrong\n", n, blocks_, during, waits_, errs); return errs != 0;
}
