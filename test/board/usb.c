/* the USB port, with an installer at its other end that serves a package (test/board.c); after ota_test.c of Felucca (GPL-3.0, Leo Kuroshita, Hügelton Instruments) */
static struct { volatile uint8_t uboot_req, ota_req, up, config, suspended; } usb = {0, 0, 1, 1, 0};      /* the cable pulled: suspended, and config stays as it was; plugged in again: config 0, then 1 (bsp/chip/usb.c; a real one, 2026-12-24) */
 static struct { volatile uint8_t dtr; } cdc; static uint32_t usb_on, usb_polls;
#define CI_N 256u
#define CO_N 2048u
#define MQ 64u
static uint8_t cdc_in[CI_N], cdc_out[CO_N]; static volatile uint32_t ci_r, ci_w, co_r, co_w, mi_r, mi_w; static uint32_t midi_in_q[MQ]; static volatile uint8_t midi_in_source[MQ], midi_in_overflow;
static int midi_enqueue(uint32_t p, uint32_t s) { if (midi_in_overflow) return 0; if (mi_w - mi_r >= MQ) { midi_in_overflow = 1; return 0; } midi_in_q[mi_w % MQ] = p; midi_in_source[mi_w % MQ] = (uint8_t)s; mi_w++; return 1; }
static void usb_start(void) { usb_on = 1; } static void usb_retry(uint32_t t) {} static void usb_detach(void) { usb_on = 0; } static void usb_poll(void) { usb_polls++; }
static volatile uint32_t fm1_ms; static volatile uint8_t midi_usb_lost; enum { UH_MSG_NONE, UH_MSG_ON, UH_MSG_OFF, UH_MSG_MIDI, UH_MSG_NOMIDI, UH_MSG_LOW, UH_MSG_LOST };      /* (the port as a host: test/keyboard.c has the real one) */
static struct { uint32_t t_ms, retry_ms; uint8_t run; } uh; static void usb_host_switch(uint32_t on) {} static void usb_host_task(uint32_t t) {} static uint32_t usb_host_active(void) { return 0; } static uint32_t usb_host_connected(void) { return 0; } static uint32_t usb_host_message(void) { return 0; } static const char *usb_host_name(void) { return ""; } static uint32_t fm1_usb_line(void) { return 0; }
static uint32_t midi_out_link(void) { return 1; } static int usb_midi_out_ready(void) { return usb.config; } static int midi_out_try(uint32_t p) { return usb.config != 0; }
static uint8_t *logical, rx_[1024]; static uint32_t logical_n, rx_n, rx_full, asked, gone_after = ~0u, idents;
static uint32_t p7(const uint8_t *in, uint32_t n, uint8_t *o) { uint32_t a = 0, b = 0, k = 0; while (n--) { a |= (uint32_t)*in++ << b; b += 8; while (b >= 7) o[k++] = a & 127, a >>= 7, b -= 7; } if (b) o[k++] = a & 127; return k; }
static uint32_t u7(const uint8_t *in, uint32_t n, uint8_t *o) { uint32_t a = 0, b = 0, k = 0; while (n--) { a |= (uint32_t)*in++ << b; b += 7; if (b >= 8) o[k++] = (uint8_t)a, a >>= 8, b -= 8; } return k; }
static int ota_wire_send(const uint8_t *p, uint32_t n)
{
    uint8_t u[64], m[600]; uint32_t at, len, i, s = 0; u7(p + 1, n - 2, u); if (u[2] == 0x11) { idents++; return 0; }
    at = u[7] | u[8] << 8 | u[9] << 16 | (uint32_t)u[10] << 24; len = u[11] | u[12] << 8 | u[13] << 16; if (++asked > gone_after) return 0;
    memcpy(m, "\0\x59\x30", 3); m[3] = (uint8_t)(len + 8); m[4] = (uint8_t)((len + 8) >> 8); m[5] = m[6] = 0; memcpy(m + 7, &at, 4); m[11] = (uint8_t)len; m[12] = (uint8_t)(len >> 8); m[13] = 0;
    if (at == 0xE0000000u) memset(m + 14, 0, len), memcpy(m + 14, "success", 8); else if (at + len > logical_n) stop("read past the package"); else memcpy(m + 14, logical + at, len);
    for (i = 6; i < 14 + len; i++) s += m[i]; m[14 + len] = (uint8_t)~s; rx_n = p7(m, 15 + len, rx_); rx_full = 1; return 0;
}
static int ota_frame_get(const uint8_t **p, uint32_t *n) { if (!rx_full) return 0; *p = rx_; *n = rx_n; return 1; }
static void ota_frame_done(void) { rx_full = 0; }
/* sound over the cable (test/cable.sh tests the real way of it): a computer that plays a tone from pc_play on, never quite at our speed, and one that records from pc_rec on */
#define UO_N 1024u
#define UO_TGT (2u * HALF_FRAMES)
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
static struct { volatile uint8_t alt; uint8_t go; uint32_t pos, underruns; float err; } uo; static struct { volatile uint8_t feed; } uac; static uint32_t uo_ring[UO_N]; static volatile uint32_t uo_w, uo_r;
static uint32_t pc_play, pc_rec, pc_halves, pc_taken, pc_loud, pc_calls; static void pc_ms(void) { static uint32_t ph, fr; uint32_t n; uo.alt = (uint8_t)pc_play; uac.feed = (uint8_t)pc_rec; if (!pc_play) return; fr += 44104u; n = fr / 1000u; fr %= 1000u; while (n--) { const int32_t v = (int32_t)(ph += 42800000u) >> 17; uo_ring[uo_w & (UO_N - 1u)] = (uint32_t)(uint16_t)v | (uint32_t)v << 16; uo_w++; } }
static void uac_render_start(void) { pc_halves++; } static void uac_service(void) { pc_calls++; } static void uac_tap(const int32_t *p, uint32_t n) { uint32_t k; pc_taken += n; for (k = 0; k < 2u * n; k++) { const uint32_t a = (uint32_t)(p[k] < 0 ? -p[k] : p[k]); if (a > pc_loud) pc_loud = a; } }
