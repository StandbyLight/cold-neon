/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* COLD NEON in the browser: the names the FM-1 page's worklet calls (web/worklet.js, after Felucca's web/emu, GPL-3.0). The same C runs here as
 * on the FM-1 (src/); the screen takes as long as the FM-1's does (12 MHz), so it moves no faster here than it could there. */
#ifdef __EMSCRIPTEN__
#define EXPORT __attribute__((used, visibility("default")))
#else
#define EXPORT
#endif
#include "../build/gen.h"
#include "../src/all.c"
static u16 fb[240 * 240]; static u32 draws, now_f, next_f; static float ol_[1024], or_x[1024];
static i16 blk[BLK * 2]; static u32 have, seed_ = 1; static u8 stock[4];
#ifdef INJECT
static void inject(void), wire_run(u32 tx, u32 ty, u32 w, const u16 *s), wire_pump(void);      /* (test/race.c: the sound comes in between, as it does on the FM-1, and its screen queue is used) */
#else
#define inject() (void)0
#define wire_run(a, b, c, d) (void)0
#define wire_pump() (void)0
#endif
static void lcd_run(u32 tx, u32 ty, u32 w, const u16 *s) { u32 j, i; inject(); wire_run(tx, ty, w, s); for (j = 0; j < 16; j++) for (i = 0; i < w * 16u; i++) { u16 v = s[j * 240 + i]; fb[(ty * 16 + j) * 240 + tx * 16 + i] = (u16)(v >> 8 | v << 8); } }
static void lcd_pump(void) { inject(); wire_pump(); }
#define PUT (F.lite ? 25u : 38u)                           /* ms of work for a picture there, all of it or a light one, the sound taking its share: as the real one says (fm1/main.c, p and w) */
static void tick(void)
{
    box_block(blk); now_f += BLK;
    if ((i32)(now_f - next_f) >= 0) { u32 wire, msec; picture(); draws++; wire = sent * 8u / 30000u; msec = (wire > PUT ? wire : PUT) + 5u; if (msec < 40u) msec = 40u; next_f = now_f + msec * 441u / 10u; { static u32 over; over += msec * 16u; pic_dt = over / 50u; over %= 50u; } }      /* the wire is busy while the next rows are made (fm1/lcd.c); what is left over: 5 */
}
EXPORT void web_dm_seed(u32 s) { seed_ = s ? s : 1u; }
EXPORT void web_nor_erase(void) {}
EXPORT u8 *web_nor(void) { return stock; }
EXPORT u32 web_nor_size(void) { return 0; }
EXPORT u32 web_flash_writes_count(void) { return 0; }
EXPORT void web_boot(void) { box_boot(seed_); }
EXPORT u32 web_sample_rate(void) { return 44100; }
EXPORT float *web_out_l(void) { return ol_; }
EXPORT float *web_out_r(void) { return or_x; }
EXPORT void web_render(u32 n) { u32 k; for (k = 0; k < n && k < 1024; k++) { u32 i = BLK - have; if (!have) { tick(); have = BLK; i = 0; } ol_[k] = blk[i * 2] / 32768.f; or_x[k] = blk[i * 2 + 1] / 32768.f; have--; } }
EXPORT void web_master(u32 v) { bx.mst = (i32)(v > 1023u ? 1023u : v); }
EXPORT u32 web_midi(u32 st, u32 a, u32 b) { box_midi(st, a, b); return 1; }
EXPORT void web_keys(u32 m) { u32 k; for (k = 0; k < 27; k++) if (!(m >> k & 1u)) bx.prs[k] = 0; box_keys(m); }
EXPORT void web_press(u32 k, u32 v) { if (k < 27u && bx.hk >> k & 1u) bx.prs[k] = (u8)(v > 127u ? 127u : v); }
EXPORT void web_buttons(u32 m) { box_buttons(m); }
EXPORT void web_enc(u32 r, i32 n) { box_knob(r, n); }
EXPORT u16 *web_screen(void) { return fb; }
EXPORT u32 web_screen_draws(void) { return draws; }
EXPORT u32 web_now_ms(void) { return (u32)((uint64_t)now_f * 10u / 441u); }
EXPORT u32 web_lit_buttons(void) { u32 l = lit_buttons(); return S.pause ? l : l | 1u << 14; }
EXPORT u32 web_lit_keys(void) { return M.keys; }
EXPORT u32 web_dim_buttons(void) { return 0x3FFFu & ~web_lit_buttons(); }
EXPORT u32 web_dim_keys(void) { u32 c = cmask(CH()), m = 0, k; for (k = 0; k < 27; k++) if (c >> ((53 + k) % 12) & 1) m |= 1u << k; return S.pause ? 0 : m & ~M.keys; }     /* the keys that are in the chord glow */
EXPORT u8 *web_anim_levels(void) { return lv; }
EXPORT u32 web_dim_level(void) { return 0; }
EXPORT u32 web_breath_buttons(void) { return 0; }
EXPORT u32 web_breath_keys(void) { return 0; }
EXPORT void web_batt(i32 v) { bat_ = v; }
/* for the tests */
EXPORT u32 web_t(u32 i) { switch (i) { case 0: return M.mv; case 1: return M.ch; case 2: return cmask(CH()); case 3: return sent; case 4: return tiles; case 5: return M.nph; case 6: { u32 m = 0, k; for (k = 0; k < NV; k++) if (vv[k].on && vv[k].kind != DRUM && vv[k].gate && vv[k].kind != GLASS) m |= 1u << ((vv[k].to >> 12) % 12); return m; }
    case 7: { u32 n = 0, k; for (k = 0; k < NV; k++) n += vv[k].on; return n; } case 8: return okmask(CH()); case 9: return (u32)(vv[V_LEAD].on && vv[V_LEAD].gate ? vv[V_LEAD].to >> 12 : 0); case 10: return M.reply; case 11: return M.count; default: return 0; } }
