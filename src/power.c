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
static i32 tpa[PW_N + PX_N], tpb[PB_N], tpc[PC_N];      /* a frame is a word, left in its lower half, right in its upper one */
#define LO(v) ((i32)(i16)(v))
#define HI(v) ((v) >> 16)
#define TWO(l, r) ((i32)((u32)(r) << 16 | (u16)(l)))
static struct {
    u32 w, bw, cw, hx, keys, order[P_N], n, br, wp, hm, now, came, at[27], combo; i32 wa, rd; i32 ph[H_N], m[H_N], ph0, have, sur, mix, L, p, sl, rep, lp[2], q, s, sg, end, sag, cut[7], t, tap, e[P_N], wl[4], rl[4], g, hl, hr, hn, ll[4], dry;
    i32 up, down;                        /* a frame's share of the way in, and out, Q8 */
    u8 mode, a, kind, one, room, last, gone, home;                      /* mode: some of it moves the tape; a: T_.. */
    u32 pc[(PW_N + PX_N) / BLK];         /* tpa is in pieces of a block each, first the PW_N, then the PX_N: where a piece lies, ^ where it lay at first */
} pw = {.cut = {4096, 4096, 4096, 4096, 4096, 4096, 4096}, .g = 30000, .q = 65536, .s = 65536, .end = 32767, .combo = 1, .dry = 32767};
static const char *const PDOES[P_N] = {"IT SLOWS DOWN TO A STOP", "THE MUSIC PLAYS IN REVERSE", "A SHORT PIECE REPEATS", "A SHORTER PIECE REPEATS", "EVERYTHING AN OCTAVE LOWER", "EVERYTHING AN OCTAVE HIGHER",
    "MUFFLED, ONLY LOW SOUNDS", "THIN AND FAR AWAY", "ROUGH AND DULL", "THE PITCH BENDS SLOWLY", "THE VOLUME RISES AND FALLS", "ONLY THE REVERB IS LEFT"};
static const u8 PORD[P_N] = {P_BACK, P_AGAIN, P_QUICK, P_DOWN, P_UP, P_WARP, P_STOP, P_WATER, P_RADIO, P_LINE, P_BREATH, P_HALL};      /* the order they are said in */
static void surge(i32 blocks) { if (pw.sur < blocks) pw.sur = blocks; }
static i32 toward(i32 v, i32 to, i32 k) { const i32 d = to - v; return v + d / k + (d > 0) - (d < 0); }
static u32 pw_of(u32 m)                  /* the keys' punches; | 1 << 16: the hard one of it */
{
    const u32 hard = (m >> P_N | m >> P_N * 2) & 0xFFFu; return (m & 0xFFFu) | hard | hard << 16;      /* (27 keys: no bits above them) */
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
/* what is heard now, onto the tapes. All three in one go: as long as nothing on the way changes it, it is the same for each. Whoever does change it (tape_a, tape_b) has it written again for those that come after. A block begins at a multiple of BLK in each of them */
static __attribute__((noinline)) void keep(i32 *a, i32 *b, i32 *c)
{
    i32 n; for (n = 0; n < BLK; n++) { i32 l = busl[n] >> 1, r = busr[n] >> 1; l = l > 32767 ? 32767 : l; l = l < -32768 ? -32768 : l; r = r > 32767 ? 32767 : r; r = r < -32768 ? -32768 : r; a[n] = b[n] = c[n] = TWO(l, r); }
}
static inline i32 *piece(u32 k) { return &tpa[k * BLK ^ pw.pc[k]]; }
static inline i32 on_tape(u32 i) { i &= PW_N - 1; return tpa[i ^ pw.pc[i / BLK]]; }
#define TAPE_B (&tpb[pw.bw & (PB_N - 1)])
#define TAPE_C (&tpc[pw.cw & (PC_N - 1)])
static inline void pw_at(const i32 *t, u32 mask, u32 w, i32 dq, i32 *l, i32 *r)      /* what was heard dq / 256 frames before the frame w - 1 */
{
    const u32 i = w - 1u - (u32)(dq >> 8); const i32 a = t[i & mask], c = t[(i - 1u) & mask], f = dq & 255; *l = LO(a) + ((LO(c) - LO(a)) * f >> 8); *r = HI(a) + ((HI(c) - HI(a)) * f >> 8);
}
static inline i32 pw_ramp(i32 v, i32 to, i32 up, i32 down) { const i32 a = v - down, b = v + up; to = to < a ? a : to; return to > b ? b : to; }      /* (up and down are more than 0) */
HOT i32 by_220(i32 v) { return (i32)((i64)v * 19522579 >> 32) - (v >> 31); }      /* v / PW_X, exact for |v| up to 65535 * PW_X (every one tried) */
static __attribute__((noinline)) u32 pc_sum(void) { u32 j, x = 0; for (j = 0; j < sizeof pw.pc / sizeof *pw.pc; j += 4) x ^= pw.pc[j] ^ pw.pc[j + 1] ^ pw.pc[j + 2] ^ pw.pc[j + 3]; return x; }      /* pieces change places two at a time: together it is always 0, and with one of them wrong it never is */
static __attribute__((noinline)) u32 pc_ok(void) { u32 j, at[(PW_N + PX_N) / BLK / 32] = {0}; for (j = 0; j < sizeof pw.pc / sizeof *pw.pc; j++) { const u32 p = (j * BLK ^ pw.pc[j]) / BLK; if (pw.pc[j] % BLK || p >= (PW_N + PX_N) / BLK) return 0; at[p >> 5] |= 1u << (p & 31u); } for (j = 0; j < sizeof at / sizeof *at; j++) if (~at[j]) return 0; return 1; }      /* is there one piece in each place? */
static void pw_goes_on(void)             /* a piece has gone round: what was heard meanwhile goes to where it would have been. Nothing is copied, up to 63 blocks change places with old ones */
{
    const u32 all = pw.hx < PX_N - 64u ? pw.hx : PX_N - 64u; u32 k;
    for (k = 0; k < all; k += BLK) { const u32 i = ((pw.w + k) & (PW_N - 1)) / BLK, j = (PW_N + ((pw.hx - all + k) & (PX_N - 1))) / BLK, x = (i ^ j) * BLK, was = pw.pc[i]; pw.pc[i] = pw.pc[j] ^ x; pw.pc[j] = was ^ x; }
    if (SELDOM(!pc_ok()) && !pc_ok()) { AMISS for (k = 0; k < sizeof pw.pc / sizeof *pw.pc; k++) pw.pc[k] = 0; }      /* (x was got wrong: that is in both of them, and pc_sum doesn't see it) */
    pw.w += all; pw.have = all < pw.hx ? (i32)all : pw.have + (i32)all > PW_N ? PW_N : pw.have + (i32)all; pw.hx = 0;
}
static __attribute__((noinline)) u32 tape_a(u32 want)      /* backwards; again and again. Has it changed anything? */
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
    keep(piece((pw.a == T_LOOP ? PW_N + (pw.hx & (PX_N - 1)) : pw.w & (PW_N - 1)) / BLK), TAPE_B, TAPE_C);      /* what is heard is kept, always; while something goes round, beside it */
    S.stut = pw.a == T_LOOP && pw.mix > full / 2;
    if (pw.a == T_LOOP) {
        static const i32 TONE[4] = {24000, 16000, 11000, 8000}, SOFT_[4] = {32000, 29500, 27500, 26000}; const i32 L = pw.L << 8, X = pw.L - PW_X, both = pw.kind == 3, to_ = on ? full : 0, up = pw.up, down = pw.down;
        i32 inc, p = pw.p, sl = pw.sl, rep = pw.rep, u = pw.lp[0], v = pw.lp[1], sg = pw.sg, mix = pw.mix;
        if (on) pw.q = toward(pw.q, back ? -65536 : 65536, 8); inc = pw.q >> 8;
        for (n = 0; n < BLK;) {          /* where in the piece: p. Of both: four of them, the first of the two twice, the second twice. D, E: how far back the piece begins, and what comes after its end */
            const i32 k = rep > 3 ? 3 : rep, tone_ = TONE[k], soft_ = SOFT_[k], D = both && sl < 2 ? L * 2 : L, E = both && (sl == 0 || sl == 3) ? L * 3 : L * 2; i32 *const got = ensl; i32 t = n;      /* (ensl: done with for this block) */
            do {
                const i32 f = -p & 255, q = (p >> 8) - X; const u32 i = pw.w - 1u; i32 x = on_tape(i - (u32)((D - p) >> 8)), a = LO(x), b = HI(x);
                if (__builtin_expect(f, 0)) { x = on_tape(i - 1u - (u32)((D - p) >> 8)); a += (LO(x) - a) * f >> 8; b += (HI(x) - b) * f >> 8; }      /* (it runs at another speed only while it turns round, and may stand between two frames after that) */
                if (q > 0) {             /* (its end goes over into what was before the beginning of the next: it can go round either way) */
                    i32 c, d; x = on_tape(i - (u32)((E - p) >> 8)); c = LO(x); d = HI(x);
                    if (__builtin_expect(f, 0)) { x = on_tape(i - 1u - (u32)((E - p) >> 8)); c += (LO(x) - c) * f >> 8; d += (HI(x) - d) * f >> 8; }
                    a += by_220((c - a) * q); b += by_220((d - b) * q);
                }
                got[n] = TWO(a, b); p += inc;
            } while (++n < BLK && (u32)p < (u32)L);
            for (; t < n; t++) {
                const i32 x = got[t], l = busl[t], r = busr[t], g = mix >> 8; u += mq15(LO(x) - u, tone_); v += mq15(HI(x) - v, tone_); sg = pw_ramp(sg, soft_, 12, 12);
                busl[t] = l + mq15(mq15(u * 2, sg) - l, g); busr[t] = r + mq15(mq15(v * 2, sg) - r, g); mix = pw_ramp(mix, to_, up, down);
            }
            if (p >= L) { p -= L; if (!both || (sl = (sl + 1) & 3) == 0) rep++; } else if (p < 0) { p += L; if (!both || (sl = (sl + 3) & 3) == 3) rep++; }
        }
        pw.p = p; pw.sl = sl; pw.rep = rep; pw.lp[0] = u; pw.lp[1] = v; pw.sg = sg; pw.mix = mix;
        pw.hx += BLK; if (!on && !mix) { pw.a = T_OFF; pw_goes_on(); }
        return 1;
    }
    const u32 was = pw.a; if (was) {     /* two places on it that take turns, 3840 frames apart (at first there may be only one far enough back). Each goes back a frame with every frame, 7680 and round again: in a block it is the first frame of one piece, then the piece before that from its end */
        const u32 i = (pw.w - (u32)(pw.ph0 >> 8)) / BLK, j = pw.ph0 < 3840 << 8 ? i - 3840 / BLK : i + 3840 / BLK, m = PW_N / BLK - 1; const i32 *a = piece((i - 1u) & m) + BLK, *b = piece((j - 1u) & m) + BLK; const i32 one = pw.one, to_ = on ? full : 0, up = pw.up, down = pw.down;
        i32 x = *piece(i & m), y = *piece(j & m), h = pw.ph0 / 30, k = pw.ph0 - h * 30, mix = pw.mix;      /* (h: how far along it is, 0..65535, and what the division leaves: 512 / 30 more each time) */
        for (n = 0; n < BLK; n++) {
            i32 g = 65535 - h, l = busl[n], r = busr[n]; if (h < g) g = h; if (one) g = 32767;      /* 0 where it jumps, all of it half way */
            busl[n] = l + mq15((LO(y) + m32(LO(x) - LO(y), g)) * 2 - l, mix >> 8); busr[n] = r + mq15((HI(y) + m32(HI(x) - HI(y), g)) * 2 - r, mix >> 8); mix = pw_ramp(mix, to_, up, down);
            h += 17; k += 2; if (k >= 30) k -= 30, h++; x = *--a; y = *--b;
        }
        pw.mix = mix; pw.ph0 += 512 * BLK; if (pw.ph0 >= 3840 << 8) pw.one = 0; if (pw.ph0 >= 7680 << 8) pw.ph0 = 0;
    }
    if (pw.a && !on && !pw.mix) pw.a = T_OFF;
    pw.w += BLK; if ((pw.have += BLK) > PW_N) pw.have = PW_N; return was;
}
/* two places on its tape that take turns, so that it can run at another speed than time does: a block of it -> out, half as loud. *at: how far back the one is, Q8, 0 .. 3840 frames, and round; the other is half of that away. whole: they stand on
 * frames, never between two */
HOT void two_(i32 *at, i32 inc, i32 *out, const u32 whole)
{
    const i32 W = 3840 << 8, up = inc / 15 - (inc % 15 < 0), more = inc - up * 15; const u32 m = PB_N - 1, w = pw.bw; i32 a = *at, h = a / 15, k = a - h * 15, n;      /* h: a / 15, 0..65535, k what that leaves; both go on by adding */
    for (n = 0; n < BLK; n++) {
        const u32 i = w + (u32)n - (u32)(a >> 8), j = a >= W / 2 ? i + 1920u : i - 1920u; const i32 f = a & 255; i32 x = tpb[i & m], y = tpb[j & m], g = 65535 - h, l = LO(x), r = HI(x), u = LO(y), v = HI(y); if (h < g) g = h;      /* 0 where it jumps, all of it half way */
        if (!whole) { x = tpb[(i - 1u) & m]; y = tpb[(j - 1u) & m]; l += (LO(x) - l) * f >> 8; r += (HI(x) - r) * f >> 8; u += (LO(y) - u) * f >> 8; v += (HI(y) - v) * f >> 8; }
        l = u + m32(l - u, g); r = v + m32(r - v, g); out[n] = TWO(l, r);
        a += inc; h += up; k += more; if (k >= 15) k -= 15, h++; if (a >= W) a -= W; if (a < 0) a += W; h &= 65535;      /* (W / 15 is 65536) */
    }
    *at = a;
}
static __attribute__((noinline)) void two(i32 *at, i32 inc, i32 *out) { if ((*at | inc) & 255) two_(at, inc, out, 0); else two_(at, inc, out, 1); }
static __attribute__((noinline)) u32 tape_b(u32 want)      /* its speed: an octave down, or up, or both, and the one that stops */
{
    const i32 fast = pw_fast(ui.pwr[1]), stop = want >> P_STOP & 1u; i32 n, k, to[3], inc[3], on;
    if (stop) pw.s -= 65536 * fast / 100 / (CTL * (pw.hm >> P_STOP & 1u ? 45 : 115) / 100); else if (pw.s < 65536) pw.s += 65536 / (CTL * (3 + pw_fade(ui.pwr[2])) / 12);      /* it runs down, and up again when it is let go */
    pw.s = clampi(pw.s, 0, 65536);
    to[H_RUN] = stop || pw.s < 65536 ? pw_amt(32767) << 8 : 0; for (k = 0; k < 2; k++) to[H_DOWN + k] = want >> (P_DOWN + k) & 1u ? pw_amt(pw.hm >> (P_DOWN + k) & 1u ? 32767 : 22000) << 8 : 0;      /* (an octave, gently: beside what is there) */
    inc[H_RUN] = (65536 - pw.s) >> 8; inc[H_DOWN] = (65536 - pw.s / 2) >> 8; inc[H_UP] = (65536 - pw.s * 2) >> 8;
    on = to[0] | to[1] | to[2] | pw.m[0] | pw.m[1] | pw.m[2]; if (on) {
        const i32 up = pw.up, down = pw.down; i32 *const a = ensl, *const b = ensr;      /* (done with for this block) */
        for (k = 0; k < 3; k++) if (!pw.m[k]) pw.ph[k] = 0;
        if (pw.m[0] | to[0]) {
            i32 m = pw.m[0]; two(&pw.ph[0], inc[0], a);
            for (n = 0; n < BLK; n++) { const i32 x = a[n], l = busl[n], r = busr[n], g = m >> 8; busl[n] = l + mq15(LO(x) * 2 - l, g); busr[n] = r + mq15(HI(x) * 2 - r, g); m = pw_ramp(m, to[0], up, down); }
            pw.m[0] = m;
        }
        const u32 low = (pw.m[1] | to[1]) != 0, high = (pw.m[2] | to[2]) != 0;
        if (low) two(&pw.ph[1], inc[1], a); if (high) two(&pw.ph[2], inc[2], low ? b : a);
        if (low && high) {
            i32 m1 = pw.m[1], m2 = pw.m[2];
            for (n = 0; n < BLK; n++) {
                const i32 x = a[n], y = b[n], l = busl[n], r = busr[n], d = m1 >> 8, u = m2 >> 8, most = d > u ? d : u, g = d - m32(m32(d, 9600), u), h = u - m32(m32(u, 9600), d);
                busl[n] = l + (LO(x) * g >> 14) + (LO(y) * h >> 14) - mq15(l, most); busr[n] = r + (HI(x) * g >> 14) + (HI(y) * h >> 14) - mq15(r, most);
                m1 = pw_ramp(m1, to[1], up, down); m2 = pw_ramp(m2, to[2], up, down);
            }
            pw.m[1] = m1; pw.m[2] = m2;
        } else if (low || high) {
            const i32 t = to[low ? 1 : 2]; i32 m = pw.m[low ? 1 : 2];
            for (n = 0; n < BLK; n++) { const i32 x = a[n], l = busl[n], r = busr[n], g = m >> 8; busl[n] = l + (LO(x) * g >> 14) - mq15(l, g); busr[n] = r + (HI(x) * g >> 14) - mq15(r, g); m = pw_ramp(m, t, up, down); }
            pw.m[low ? 1 : 2] = m;
        }
    }
    pw.bw += BLK; return on != 0;
}
static __attribute__((noinline)) void tape_c(u32 want)      /* warped: one place on it, pushed and pulled */
{
    const u32 wi = (u32)(pw.hm >> P_WARP & 1u ? 73000 : 58000) * (u32)pw_fast(ui.pwr[1]) / 100u * BLK; const i32 to = want >> P_WARP & 1u ? pw_amt(32767) << 8 : 0; i32 n;
    const i32 full_ = pw.hm >> P_WARP & 1u ? 760 : 380; if (!pw.m[H_WARP]) pw.wp = 0, pw.wa = full_;
    if (to | pw.m[H_WARP]) {
        const i32 d0 = (1000 << 8) + (sinq(pw.wp) * pw.wa >> 7), a1 = pw.wa < full_ ? pw.wa + 2 : pw.wa > full_ ? pw.wa - 2 : full_, d1 = (1000 << 8) + (sinq(pw.wp + wi) * a1 >> 7); pw.wa = a1;      /* (from light to full and back in a quarter of a second: the place on the tape doesn't jump) */
        for (n = 0; n < BLK; n++) {
            const i32 d = d0 + over((d1 - d0) * n, BLK_K); i32 x, y; pw_at(tpc, PC_N - 1, pw.cw + (u32)n + 1u, d, &x, &y);
            busl[n] += m25(x * 2 - busl[n], pw.m[H_WARP] >> 8); busr[n] += m25(y * 2 - busr[n], pw.m[H_WARP] >> 8); pw.m[H_WARP] = pw_ramp(pw.m[H_WARP], to, pw.up, pw.down);
        }
        pw.wp += wi;
    }
    pw.cw += BLK;
}
static __attribute__((noinline)) void tape(u32 want)      /* the seven that move the tape, one after the other */
{
    const i32 f = pw_fade(ui.pwr[2]); i32 n; pw.down = 32767 * 256 / (f * 4410); pw.up = pw.down * 3; for (n = 0; n < 12; n++) if (want >> n & 1u) pw.hm = (pw.hm & ~(1u << n)) | (want >> (16 + n) & 1u) << n;      /* (it stays as hard as it was until it is gone) */
    if (tape_a(want)) keep(TAPE_B, TAPE_C, TAPE_C); if (tape_b(want)) keep(TAPE_C, TAPE_C, TAPE_C); tape_c(want); pw.mode = pw.a || pw.m[0] || pw.m[1] || pw.m[2] || pw.m[3];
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
