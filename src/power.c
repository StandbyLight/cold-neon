/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* HOME: what is done to everything that is heard, for as long as it is done.
 *   HOME and a key    a punch: one of twelve, for as long as the key is down. The lower octave does it gently, the upper one all the way. Let go of HOME first, and it stays (box.c).
 *                     They go together, all of them, and two are what the one does, done to what the other does: a chain, and each has a tape of its own.
 *                       only the hall > backwards, or a piece that goes round (either way) > an octave down, up, and the tape that stops > a warped tape > water > radio > line > breath
 *                     AGAIN and QUICKER: the short piece is said twice, then the one after it, round the long one. DOWN and UP: both octaves.
 *   a tap             the last ones again, as they were together, for a moment; if some have been left on, all off
 *   held, no key      the city goes dark a part at a time, and with each part of it one of the band is gone: the chords, the glass, the bass, the tune; then there is
 *                     the rain and the city, and whoever plays. Let go, it all comes back.
 * HOME and a knob set it (ui.pwr): how much, how fast, how gradually it comes and goes, how slowly a blackout comes. S.dark, S.tr, S.fog, S.wob, S.stut and S.sur say to the picture
 * what is going on. Nothing here waits for anything. */
#define PW_N 8192                        /* 186 ms of what was heard */
#define PX_N 4096                        /* what is heard while a piece goes round: whatever comes after it has something to begin with */
#define PB_N 4096                        /* the octaves' and the stop's tape */
#define PC_N 2048                        /* the warped one's */
#define PW_X 220                         /* where a loop closes: 5 ms from its end into what was before its beginning, so there is no edge */
enum { P_STOP, P_BACK, P_AGAIN, P_QUICK, P_DOWN, P_UP, P_WATER, P_RADIO, P_LINE, P_WARP, P_BREATH, P_HALL, P_N };
static const char *const PNAME[P_N] = {"TAPE STOP", "REVERSE", "LOOP", "STUTTER", "OCTAVE DOWN", "OCTAVE UP", "UNDERWATER", "DISTANT RADIO", "BAD PHONE LINE", "WARPED TAPE", "TREMOLO", "REVERB ONLY"};
static const char *const PSHORT[P_N] = {"STOP", "REVERSE", "LOOP", "STUTTER", "DOWN", "UP", "WATER", "RADIO", "LINE", "WARP", "TREMOLO", "REVERB"};      /* .. where there are several */
enum { T_OFF, T_BACK, T_LOOP };
enum { H_RUN, H_DOWN, H_UP, H_WARP, H_N };
static i16 pwl[PW_N], pwr[PW_N], pxl[PX_N], pxr[PX_N], pbl[PB_N], pbr[PB_N], pcl[PC_N], pcr[PC_N];
static struct {
    u32 w, bw, cw, hx, keys, order[P_N], n, br, wp, hm, now, came, at[27], combo; i32 wa, rd; i32 ph[H_N], m[H_N], ph0, have, sur, mix, L, p, sl, rep, lp[2], q, s, sg, end, sag, cut[7], t, tap, e[P_N], wl[4], rl[4], g, hl, hr, hn, ll[4], dry;
    i32 up, down;                        /* a frame's share of the way in, and out, Q8 */
    u8 mode, a, kind, one, room, last, gone, home;                      /* mode: some of it moves the tape; a: T_.. */
} pw = {.cut = {4096, 4096, 4096, 4096, 4096, 4096, 4096}, .g = 30000, .q = 65536, .s = 65536, .end = 32767, .combo = 1, .dry = 32767};
static const char *const PDOES[P_N] = {"IT SLOWS DOWN TO A STOP", "THE MUSIC PLAYS IN REVERSE", "A SHORT PIECE REPEATS", "A SHORTER PIECE REPEATS", "EVERYTHING AN OCTAVE LOWER", "EVERYTHING AN OCTAVE HIGHER",
    "MUFFLED, ONLY LOW SOUNDS", "THIN AND FAR AWAY", "ROUGH AND DULL", "THE PITCH BENDS SLOWLY", "THE VOLUME RISES AND FALLS", "ONLY THE REVERB IS LEFT"};
static const u8 PORD[P_N] = {P_BACK, P_AGAIN, P_QUICK, P_DOWN, P_UP, P_WARP, P_STOP, P_WATER, P_RADIO, P_LINE, P_BREATH, P_HALL};      /* the order they are said in */
static void surge(i32 blocks) { if (pw.sur < blocks) pw.sur = blocks; }
static i32 toward(i32 v, i32 to, i32 k) { const i32 d = to - v; return v + d / k + (d > 0) - (d < 0); }
static u32 pw_of(u32 m)                  /* the keys' punches; | 1 << 16: the hard one of it */
{
    u32 o = 0, k; for (k = 0; k < 27; k++) if (m >> k & 1u) o |= 1u << k % P_N | (k >= P_N ? 0x10000u << k % P_N : 0); return o;
}
static void punch_say(u32 keys)          /* its name; of several, their short ones, as many as there is room for */
{
    const u8 *const IN = PORD; char t[30]; u32 m = pw_of(keys) & 0xFFFu, n = 0, k, c, left, all = 0;
    for (k = 0; k < P_N; k++) all += m >> k & 1u; if (!all) return; if (all == 1) { for (k = 0; !(m >> k & 1u); k++) {} label2(PNAME[k], PDOES[k]); return; }
    for (k = 0, left = all; k < P_N; k++) if (m >> IN[k] & 1u) {
        const char *w = PSHORT[IN[k]]; for (c = 0; w[c]; c++) {} if (n + (n ? 3 : 0) + c + (left > 1 ? 4 : 0) > 27) break;      /* (" + 3" has to fit after it, if there are more) */
        if (n) t[n++] = 32, t[n++] = '+', t[n++] = 32; while (*w) t[n++] = *w++; left--;
    }
    if (left) t[n++] = 32, t[n++] = '+', left > 9u ? t[n++] = 49 : 0, t[n++] = (char)(48 + left % 10u); t[n] = 0; label2(t, "COMBINED");
}
static void punch(u32 keys)              /* the keys that punch, as they are down now */
{
    const u32 d = keys & ~pw.keys, up = pw.keys & ~keys; u32 k; pw.keys = keys;
    if (d) { for (k = 0; k < 27; k++) if (d >> k & 1u) { pw.order[k % P_N] = ++pw.n; pw.last = (u8)k; pw.at[k] = pw.now; } pw.tap = 0; pw.came = pw.now; pw.combo = keys; punch_say(keys); }
    if (up && keys && pw.now - pw.came < CTL / 10)      /* (from one key to the next, a little late off the first: that was not the two together) */
        for (k = 0; k < 27; k++) if (up >> k & 1u && pw.came - pw.at[k] > CTL / 10) pw.combo &= ~(1u << k);
}
static void punch_tap(void) { pw.tap = (10 + pw_fade(ui.pwr[2]) / 3) * CTL / 10; punch_say(pw.combo); }
static i32 pw_amt(i32 base) { const i32 v = ui.pwr[0]; return v < 50 ? base * v / 50 : base + (32767 - base) * (v - 50) / 50; }
static u32 pw_down(void) { return ui.pwr[0] ? pw_of(pw.keys | (pw.tap > 0 ? pw.combo : 0)) : 0; }      /* which are wanted */
static __attribute__((noinline)) void punch_dry(void)     /* before the weather and the hall: ONLY THE HALL takes the players out of the room and leaves what they left in it */
{
    const i32 to = 32767 - pw.e[P_HALL], st = (to - pw.dry) / BLK; i32 n, g = pw.dry; if (to == 32767 && g == 32767) return;
    for (n = 0; n < BLK; n++) { g += st; busl[n] = mq15(busl[n], g); busr[n] = mq15(busr[n], g); sndl[n] += mq15(sndl[n], 32767 - g) >> 3; sndr[n] += mq15(sndr[n], 32767 - g) >> 3; }
    pw.dry = to;
}
static inline i32 pw_at(const i16 *b, u32 mask, u32 w, i32 dq)      /* what was heard dq / 256 frames ago */
{
    const u32 i = w - (u32)(dq >> 8); const i32 a = b[i & mask], c = b[(i - 1u) & mask]; return a + ((c - a) * (dq & 255) >> 8);
}
static inline i32 pw_ramp(i32 v, i32 to, i32 up, i32 down) { return v < to ? (v + up > to ? to : v + up) : v - down < to ? to : v - down; }
/* two places on a tape that take turns, so that it can run at another speed than time does; *q: how far back the one is, Q8. W frames, of which W >> 8 is whole */
static inline void pw_two(const i16 *bl_, const i16 *br_, u32 mask, u32 w, i32 W, i32 *q, i32 inc, i32 one, i32 *l, i32 *r)
{
    const i32 a = *q, b = a >= W << 7 ? a - (W << 7) : a + (W << 7); i32 g = a / (W >> 8), x, y; if (g > 32767) g = 65535 - g; if (g < 0) g = 0; if (one) g = 32767;      /* 0 where it jumps, all of it half way */
    x = pw_at(bl_, mask, w, b); x += m25(pw_at(bl_, mask, w, a) - x, g); y = pw_at(br_, mask, w, b); y += m25(pw_at(br_, mask, w, a) - y, g); *l = x * 2; *r = y * 2;
    *q = a + inc; if (*q >= W << 8) *q -= W << 8; else if (*q < 0) *q += W << 8;
}
static void pw_goes_on(void)             /* a piece has gone round: what was heard meanwhile goes to where it would have been */
{
    const u32 all = pw.hx < PX_N - 64u ? pw.hx : PX_N - 64u; u32 k; for (k = 0; k < all; k++) { const u32 i = pw.w + 1u + k, j = pw.hx - all + k; pwl[i & (PW_N - 1)] = pxl[j & (PX_N - 1)]; pwr[i & (PW_N - 1)] = pxr[j & (PX_N - 1)]; }
    pw.w += all; pw.have = all < pw.hx ? (i32)all : pw.have + (i32)all > PW_N ? PW_N : pw.have + (i32)all; pw.hx = 0;
}
static __attribute__((noinline)) void tape_a(u32 want)      /* backwards; again and again */
{
    const i32 fast = pw_fast(ui.pwr[1]), back = want >> P_BACK & 1u, ag = want >> P_AGAIN & 1u, qk = want >> P_QUICK & 1u, room = want >> P_HALL & 1u, to = ag | qk ? T_LOOP : back ? T_BACK : T_OFF, kind = ag + qk * 2, full = pw_amt(32767) << 8; i32 n, on;
    if (!pw.a && to && pw.have >= (to == T_BACK ? 3900 : ag && !qk ? 7000 : qk && ag ? 7000 : 4000)) {
        pw.a = (u8)to; pw.kind = (u8)kind; pw.room = (u8)room; pw.mix = 0; pw.q = back ? -65536 : 65536; pw.rep = pw.p = pw.sl = 0; pw.sg = 32000; pw.ph0 = 0; pw.one = 1; pw.hx = 0;
        if (to == T_LOOP) {
            const i32 h = pw.hm >> (qk ? P_QUICK : P_AGAIN) & 1u; pw.L = clampi((qk ? (h ? 2640 : 3950) : h ? 5600 : 7900) * 100 / fast, 1400, (pw.have - PW_X - 2) >> (ag & qk));
            if (back) pw.p = pw.L << 8, pw.sl = ag & qk ? 3 : 0;
            pw.lp[0] = busl[0] >> 1; pw.lp[1] = busr[0] >> 1;
        }
    }
    on = pw.a && pw.a == to && (to != T_LOOP || (kind == pw.kind && room == pw.room));      /* (ONLY THE HALL while something goes round: it is caught again, without the players) */
    for (n = 0; n < BLK; n++) {          /* what is heard is kept, always; while something goes round, beside it */
        const i16 l = (i16)clampi(busl[n] >> 1, -32768, 32767), r = (i16)clampi(busr[n] >> 1, -32768, 32767);
        if (pw.a == T_LOOP) pxl[(pw.hx + (u32)n) & (PX_N - 1)] = l, pxr[(pw.hx + (u32)n) & (PX_N - 1)] = r; else pwl[(pw.w + (u32)n + 1u) & (PW_N - 1)] = l, pwr[(pw.w + (u32)n + 1u) & (PW_N - 1)] = r;
    }
    S.stut = pw.a == T_LOOP && pw.mix > full / 2;
    if (pw.a == T_LOOP) {
        static const i32 TONE[4] = {24000, 16000, 11000, 8000}, SOFT_[4] = {32000, 29500, 27500, 26000}; const i32 L = pw.L << 8, both = pw.kind == 3; i32 inc;
        if (on) pw.q = toward(pw.q, back ? -65536 : 65536, 8); inc = pw.q >> 8;
        for (n = 0; n < BLK; n++) {      /* where in the piece: p. Of both: four of them, the first of the two twice, the second twice */
            const i32 k = pw.rep > 3 ? 3 : pw.rep, D = both ? pw.sl < 2 ? L * 2 : L : L, d = D - pw.p, q = (pw.p >> 8) - (pw.L - PW_X); i32 a = pw_at(pwl, PW_N - 1, pw.w, d), b = pw_at(pwr, PW_N - 1, pw.w, d);
            if (q > 0) { const i32 e = (both ? pw.sl == 0 || pw.sl == 3 ? L * 2 : L : L) + L - pw.p; a += (pw_at(pwl, PW_N - 1, pw.w, e) - a) * q / PW_X; b += (pw_at(pwr, PW_N - 1, pw.w, e) - b) * q / PW_X; }      /* (its end goes over into what was before the beginning of the next: it can go round either way) */
            pw.lp[0] += mq15(a - pw.lp[0], TONE[k]); pw.lp[1] += mq15(b - pw.lp[1], TONE[k]); pw.sg += clampi(SOFT_[k] - pw.sg, -12, 12);
            busl[n] += mq15(mq15(pw.lp[0] * 2, pw.sg) - busl[n], pw.mix >> 8); busr[n] += mq15(mq15(pw.lp[1] * 2, pw.sg) - busr[n], pw.mix >> 8);
            pw.mix = pw_ramp(pw.mix, on ? full : 0, pw.up, pw.down);
            pw.p += inc; if (pw.p >= L) { pw.p -= L; if (!both || (pw.sl = (pw.sl + 1) & 3) == 0) pw.rep++; } else if (pw.p < 0) { pw.p += L; if (!both || (pw.sl = (pw.sl + 3) & 3) == 3) pw.rep++; }
        }
        pw.hx += BLK; if (!on && !pw.mix) { pw.a = T_OFF; pw_goes_on(); }
        return;
    }
    if (pw.a) for (n = 0; n < BLK; n++) {
        i32 a, b; pw_two(pwl, pwr, PW_N - 1, pw.w + (u32)n + 1u, 7680, &pw.ph0, 512, pw.one, &a, &b); if (pw.ph0 >= 3840 << 8) pw.one = 0;      /* (at first there may be only one place far enough back) */
        busl[n] += mq15(a - busl[n], pw.mix >> 8); busr[n] += mq15(b - busr[n], pw.mix >> 8); pw.mix = pw_ramp(pw.mix, on ? full : 0, pw.up, pw.down);
    }
    if (pw.a && !on && !pw.mix) pw.a = T_OFF;
    pw.w += BLK; if ((pw.have += BLK) > PW_N) pw.have = PW_N;
}
static __attribute__((noinline)) void tape_b(u32 want)      /* its speed: an octave down, or up, or both, and the one that stops */
{
    const i32 fast = pw_fast(ui.pwr[1]), stop = want >> P_STOP & 1u; i32 n, k, to[3], inc[3];
    for (n = 0; n < BLK; n++) { pbl[(pw.bw + (u32)n + 1u) & (PB_N - 1)] = (i16)clampi(busl[n] >> 1, -32768, 32767); pbr[(pw.bw + (u32)n + 1u) & (PB_N - 1)] = (i16)clampi(busr[n] >> 1, -32768, 32767); }
    if (stop) pw.s -= 65536 * fast / 100 / (CTL * (pw.hm >> P_STOP & 1u ? 45 : 115) / 100); else if (pw.s < 65536) pw.s += 65536 / (CTL * (3 + pw_fade(ui.pwr[2])) / 12);      /* it runs down, and up again when it is let go */
    pw.s = clampi(pw.s, 0, 65536);
    to[H_RUN] = stop || pw.s < 65536 ? pw_amt(32767) << 8 : 0; for (k = 0; k < 2; k++) to[H_DOWN + k] = want >> (P_DOWN + k) & 1u ? pw_amt(pw.hm >> (P_DOWN + k) & 1u ? 32767 : 22000) << 8 : 0;      /* (an octave, gently: beside what is there) */
    inc[H_RUN] = (65536 - pw.s) >> 8; inc[H_DOWN] = (65536 - pw.s / 2) >> 8; inc[H_UP] = (65536 - pw.s * 2) >> 8;
    if (to[0] | to[1] | to[2] | pw.m[0] | pw.m[1] | pw.m[2]) {
        for (k = 0; k < 3; k++) if (!pw.m[k]) pw.ph[k] = 0;
        for (n = 0; n < BLK; n++) {
            const u32 w = pw.bw + (u32)n + 1u; i32 l = busl[n], r = busr[n], a, b, x = 0, y = 0; const i32 d = pw.m[H_DOWN] >> 8, u = pw.m[H_UP] >> 8, most = d > u ? d : u;
            if (pw.m[0] | to[0]) { pw_two(pbl, pbr, PB_N - 1, w, 3840, &pw.ph[0], inc[0], 0, &a, &b); l += mq15(a - l, pw.m[0] >> 8); r += mq15(b - r, pw.m[0] >> 8); }
            if (pw.m[1] | to[1]) { const i32 g = d - mq15(mq15(d, 9600), u); pw_two(pbl, pbr, PB_N - 1, w, 3840, &pw.ph[1], inc[1], 0, &a, &b); x = mq15(a, g); y = mq15(b, g); }
            if (pw.m[2] | to[2]) { const i32 g = u - mq15(mq15(u, 9600), d); pw_two(pbl, pbr, PB_N - 1, w, 3840, &pw.ph[2], inc[2], 0, &a, &b); x += mq15(a, g); y += mq15(b, g); }
            if (most) l += x - mq15(l, most), r += y - mq15(r, most); busl[n] = l; busr[n] = r;
            for (k = 0; k < 3; k++) pw.m[k] = pw_ramp(pw.m[k], to[k], pw.up, pw.down);
        }
    }
    pw.bw += BLK;
}
static __attribute__((noinline)) void tape_c(u32 want)      /* warped: one place on it, pushed and pulled */
{
    const u32 wi = (u32)(pw.hm >> P_WARP & 1u ? 73000 : 58000) * (u32)pw_fast(ui.pwr[1]) / 100u * BLK; const i32 to = want >> P_WARP & 1u ? pw_amt(32767) << 8 : 0; i32 n;
    for (n = 0; n < BLK; n++) { pcl[(pw.cw + (u32)n + 1u) & (PC_N - 1)] = (i16)clampi(busl[n] >> 1, -32768, 32767); pcr[(pw.cw + (u32)n + 1u) & (PC_N - 1)] = (i16)clampi(busr[n] >> 1, -32768, 32767); }
    const i32 full_ = pw.hm >> P_WARP & 1u ? 760 : 380; if (!pw.m[H_WARP]) pw.wp = 0, pw.wa = full_;
    if (to | pw.m[H_WARP]) {
        const i32 d0 = (1000 << 8) + (sinq(pw.wp) * pw.wa >> 7), a1 = pw.wa < full_ ? pw.wa + 2 : pw.wa > full_ ? pw.wa - 2 : full_, d1 = (1000 << 8) + (sinq(pw.wp + wi) * a1 >> 7); pw.wa = a1;      /* (from light to full and back in a quarter of a second: the place on the tape doesn't jump) */
        for (n = 0; n < BLK; n++) {
            const i32 d = d0 + over((d1 - d0) * n, BLK_K); const u32 w = pw.cw + (u32)n + 1u;
            busl[n] += m25(pw_at(pcl, PC_N - 1, w, d) * 2 - busl[n], pw.m[H_WARP] >> 8); busr[n] += m25(pw_at(pcr, PC_N - 1, w, d) * 2 - busr[n], pw.m[H_WARP] >> 8); pw.m[H_WARP] = pw_ramp(pw.m[H_WARP], to, pw.up, pw.down);
        }
        pw.wp += wi;
    }
    pw.cw += BLK;
}
static __attribute__((noinline)) void tape(u32 want)      /* the seven that move the tape, one after the other */
{
    const i32 f = pw_fade(ui.pwr[2]); i32 n; pw.down = 32767 * 256 / (f * 4410); pw.up = pw.down * 3; for (n = 0; n < 12; n++) if (want >> n & 1u) pw.hm = (pw.hm & ~(1u << n)) | (want >> (16 + n) & 1u) << n;      /* (it stays as hard as it was until it is gone) */
    tape_a(want); tape_b(want); tape_c(want); pw.mode = pw.a || pw.m[0] || pw.m[1] || pw.m[2] || pw.m[3];
    {   const i32 g1 = 32767 - mq15(32767 - clampi(pw.s, 0, 32767), pw_amt(32767)), gd = ((g1 - pw.end) << 8) / BLK; i32 g = pw.end << 8;      /* and nothing is heard of a tape that stands */
        if (g1 != 32767 || pw.end != 32767) for (n = 0; n < BLK; n++) { g += gd; busl[n] = mq15(busl[n], g >> 8); busr[n] = mq15(busr[n], g >> 8); } pw.end = g1; }
}
static __attribute__((noinline)) void tone(u32 want)      /* those that change the tone */
{
    const i32 fast = pw_fast(ui.pwr[1]), f = pw_fade(ui.pwr[2]) * CTL / 10; i32 n, k, e[P_N], de[P_N];
    for (k = P_WATER; k < P_N; k++) { const i32 to = want >> k & 1u ? pw_amt(k == P_LINE ? (pw.hm >> k & 1u ? 32767 : 24000) : 32767) : 0; e[k] = pw.e[k]; pw.e[k] = toward(e[k], to, to > e[k] ? f / 12 + 4 : f / 5 + 6); de[k] = (pw.e[k] - e[k]) / BLK; }
    if (e[P_WATER] | pw.e[P_WATER]) {
        pw.g = toward(pw.g, want >> P_WATER & 1u ? (pw.hm >> P_WATER & 1u ? 1500 : 3000) : 24000, 9000 / fast + 30);
        for (n = 0; n < BLK; n++) {
            pw.wl[0] += mq15(busl[n] - pw.wl[0], pw.g); pw.wl[1] += mq15(pw.wl[0] - pw.wl[1], pw.g); pw.wl[2] += mq15(busr[n] - pw.wl[2], pw.g); pw.wl[3] += mq15(pw.wl[2] - pw.wl[3], pw.g); e[P_WATER] += de[P_WATER];
            busl[n] += mq15(pw.wl[1] - busl[n], e[P_WATER]); busr[n] += mq15(pw.wl[3] - busr[n], e[P_WATER]);
        }
    } else pw.g = 24000, pw.wl[0] = pw.wl[1] = busl[BLK - 1], pw.wl[2] = pw.wl[3] = busr[BLK - 1];
    if (e[P_RADIO] | pw.e[P_RADIO]) {    /* small, far away, on one side of nothing */
        const i32 r0 = pw.rd, r1 = clampi(pw.hm >> P_RADIO & 1u ? r0 + 4 : r0 - 4, 0, 256), lo = 2300 + (1900 * r1 >> 8), hi = 10500 - (3500 * r1 >> 8); i32 up = 640 * 64 + r0 * 64; pw.rd = r1;      /* (from light to full in a tenth of a second) */
        for (n = 0; n < BLK; n++) {
            const i32 x = (busl[n] + busr[n]) >> 1; i32 y; pw.rl[0] += mq15(x - pw.rl[0], lo); y = x - pw.rl[0]; pw.rl[1] += mq15(y - pw.rl[1], hi); pw.rl[2] += mq15(pw.rl[1] - pw.rl[2], hi); up += r1 - r0; y = m25(pw.rl[2], up) * 2; e[P_RADIO] += de[P_RADIO];
            busl[n] += mq15(y - busl[n], e[P_RADIO]); busr[n] += mq15(y - busr[n], e[P_RADIO]);
        }
    } else pw.rl[0] = pw.rl[1] = pw.rl[2] = 0, pw.rd = pw.hm >> P_RADIO & 1u ? 256 : 0;
    if (e[P_LINE] | pw.e[P_LINE]) {      /* not enough of it comes through */
        const i32 N = pw.hm >> P_LINE & 1u ? 22 : 13;
        for (n = 0; n < BLK; n++) {
            if (--pw.hn <= 0) pw.hn = N, pw.hl = (busl[n] - pw.ll[0]) / N, pw.hr = (busr[n] - pw.ll[1]) / N; pw.ll[0] += pw.hl; pw.ll[1] += pw.hr; pw.ll[2] += mq15(pw.ll[0] - pw.ll[2], 16000); pw.ll[3] += mq15(pw.ll[1] - pw.ll[3], 16000);      /* (from one to the next in a line: steps would click) */
            e[P_LINE] += de[P_LINE];
            busl[n] += mq15(pw.ll[2] - busl[n], e[P_LINE]); busr[n] += mq15(pw.ll[3] - busr[n], e[P_LINE]);
        }
    } else pw.hn = pw.hl = pw.hr = 0, pw.ll[0] = pw.ll[2] = busl[BLK - 1], pw.ll[1] = pw.ll[3] = busr[BLK - 1];
    if (e[P_BREATH] | pw.e[P_BREATH]) {
        const u32 bi = (u32)(pw.hm >> P_BREATH & 1u ? 430000 : 215000) * (u32)fast / 100u; i32 g, dg, g1;      /* 4.4 or 2.2 a second */
        g = 32767 - mq15(e[P_BREATH], (32767 - sinq(pw.br + 0x40000000u)) * 29 >> 6); pw.br += bi * BLK; g1 = 32767 - mq15(pw.e[P_BREATH], (32767 - sinq(pw.br + 0x40000000u)) * 29 >> 6); dg = ((g1 - g) << 8) / BLK; g <<= 8;
        for (n = 0; n < BLK; n++) { g += dg; busl[n] = mq15(busl[n], g >> 8); busr[n] = mq15(busr[n], g >> 8); }
    } else pw.br = 0;
}
static __attribute__((noinline)) void power(void)       /* once a block, on all that is heard, before MASTER */
{
    static const u8 WHO[4] = {0, 6, 2, 1}, HOME_[4] = {3, 0, 2, 1};      /* (HOME_: at the night's end the glass goes first, then the tune, the bass, the chords) */
    static const char *const SAY[5] = {"CHORDS OFF", "BELLS OFF", "BASS OFF", "MELODY OFF", "CITY SOUNDS ONLY"}; static const i16 DARK[5] = {0, 7000, 14000, 20000, 32767};
    const u32 want = pw_down(); i32 n, d, r; const i32 bk = want >> P_BACK & 1u;
    pw.now++; if (!S.out) pw.t = pw.gone = 0;
    else if (pw.gone < 5 && pw.t++ >= pw.gone * pw_step(ui.pwr[3]) * CTL / 10) { if (pw.gone < 4) surge(CTL * 45 / 100); label(SAY[pw.gone++], -1); }
    if (pw.sur > 0) pw.sur--; if (pw.tap > 0) pw.tap--;
    if (S.wake > 0 && !S.out) S.wake--;
    tape(want); tone(want); r = pw.m[H_DOWN] && !pw.m[H_UP] ? pw.s / 2 : pw.m[H_UP] && !pw.m[H_DOWN] ? pw.s * 2 : pw.s; if (pw.a && bk) r = -r;      /* how fast it goes, for the eye */
    d = (65536 - pw.s) >> 8; d = d * 104 > 26000 ? 26000 : d * 104; if (pw.sur > 0 && d < 4000) d = 4000;      /* the lights go down with the tape, and come up with it: no strobe, however it is played */
    n = DARK[pw.gone < 4 ? pw.gone : 4]; if (d < n) d = n; n = S.slg > 5 ? 20000 : S.slg > 4 ? 9000 : 0; if (d < n) d = n;
    S.dark = toward(S.dark, d, 60); S.sur = pw.sur > 0 || (pw.a && bk) || pw.e[P_RADIO] > 6000 || pw.e[P_LINE] > 6000;
    S.tr = (i16)(pw.mode ? (r >> 12) - 16 + (pw.m[H_WARP] ? sinq(pw.wp) >> 12 : 0) : 0);
    n = pw.e[P_WATER] > pw.e[P_HALL] ? pw.e[P_WATER] : pw.e[P_HALL]; S.fog = (u8)(n > 22000 ? 24 : n > 9000 ? 12 : 0);
    S.wob = (u8)((pw.e[P_WATER] >> 13) + (pw.e[P_BREATH] >> 14) + (pw.m[H_WARP] >> 21));
    pw.sag = toward(pw.sag, pw.sur > 0 || S.out ? S.dark / 22 : 0, 90); for (n = 0; n < 4; n++) { const i32 o = S.out && pw.gone > n; if (!o && S.slg > HOME_[n]) { if (!(pw.now & 3u) && pw.cut[WHO[n]] > 0) pw.cut[WHO[n]]--; continue; } pw.cut[WHO[n]] = toward(pw.cut[WHO[n]], o ? 0 : 4096, o ? 320 : 700); }
}
