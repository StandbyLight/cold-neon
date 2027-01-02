/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* The drawings on the pages: a model city, white edges, faces of smoked glass, and a red tube where something goes on now.
 *   What stands nearest is drawn first and keeps its place: what is behind it is not seen through it, the city is.
 *   Only where a line is not where it was, the tiles are made again. The camera stands still, for that. */
#define WL_N 320                        /* (the punch page has 293 lines, 886 columns and 25 faces at most) */
#define WC_N 1000
#define W_RED 0x80u                      /* a line's strength with this: a lit tube */
typedef struct { i16 x, y; } wp_t;                      /* on the screen, sixteenths */
typedef struct { i16 x0, y0, x1, y1; u8 a, o, t, b; } wl_t;      /* (t, b: the first and the last band it is in) */
typedef struct { i16 x; u8 w, o; u16 at; u8 t, b; } wf_t;      /* a face: from x on, w columns, each from c[] to c[] */
static struct { u16 nl, nf, nc; u8 o, nn, nd; wl_t l[WL_N]; wf_t f[32]; u8 c[WC_N]; struct { i16 x, y; char s[2]; } n[8]; wp_t d[8]; } wr;
static u8 wm[240 * TH] __attribute__((aligned(4))); static u32 wh_[225], wred[24], wbands;      /* whose a pixel is; outside w_draw it is a scrap of paper (w_wall, w_make) */
#define WH_NEW ((u32 *)wm)
static struct { i32 a, b, p, q, dist, cx, cy, f; } wv;

static void w_cam(i32 yaw, i32 pitch, i32 dist, i32 cx, i32 cy, i32 f)      /* angles: 65536 all the way round */
{
    wv.a = sinq((u32)yaw * 65536u + 0x40000000u) >> 1; wv.b = sinq((u32)yaw * 65536u) >> 1; wv.p = sinq((u32)pitch * 65536u + 0x40000000u) >> 1; wv.q = sinq((u32)pitch * 65536u) >> 1; wv.dist = dist * 16; wv.cx = cx * 16; wv.cy = cy * 16; wv.f = f * 16;
}
static i32 w_deep(i32 x, i32 z) { return x * wv.b + z * wv.a; }
static wp_t W3(i32 x, i32 y, i32 z)      /* sixteenths, too */
{
    const i32 X = (x * wv.a - z * wv.b) >> 14, Z = (x * wv.b + z * wv.a) >> 14, Y = (y * wv.p + Z * wv.q) >> 14, D = ((Z * wv.p - y * wv.q) >> 14) + wv.dist; wp_t r;
    r.x = (i16)(wv.cx + X * wv.f / D); r.y = (i16)(wv.cy - Y * wv.f / D); return r;
}
static void w_l(wp_t p, wp_t q, u32 a) { wl_t *l; if (wr.nl >= WL_N || !a) return; l = &wr.l[wr.nl++]; l->x0 = p.x; l->y0 = p.y; l->x1 = q.x; l->y1 = q.y; l->a = (u8)a; l->o = wr.o; }
static void w_obj(void) { if (wr.o < 249) wr.o++; }
static void w_run(const wp_t *p, u32 n, u32 a) { u32 k; for (k = 1; k < n; k++) w_l(p[k - 1], p[k], a); }
/* a face from its corners: every column from the highest to the lowest of them. Two rounds of corners: what holds them both */
static void w_face(const wp_t *p, u32 n, const wp_t *p2, u32 n2)
{
    i32 lo = 240 * 16, hi = 0, k, x; wf_t *f; u8 *c; u32 r, i; for (r = 0; r < 2; r++) for (i = 0; i < (r ? n2 : n); i++) { const i32 v = (r ? p2 : p)[i].x; if (v < lo) lo = v; if (v > hi) hi = v; }
    lo = clampi((lo + 15) >> 4, 0, 239); hi = clampi(hi >> 4, 0, 239); if (hi < lo || wr.nf >= 32 || wr.nc + (hi - lo + 1) * 2 > WC_N) return;
    f = &wr.f[wr.nf++]; f->x = (i16)lo; f->w = (u8)(hi - lo + 1); f->o = wr.o; f->at = wr.nc; f->t = 255; f->b = 0; c = &wr.c[wr.nc]; wr.nc = (u16)(wr.nc + f->w * 2); for (k = 0; k < f->w; k++) c[k * 2] = 255, c[k * 2 + 1] = 0;
    for (r = 0; r < 2; r++) for (i = 0; i < (r ? n2 : n); i++) {
        const wp_t *P = r ? p2 : p; const u32 m = r ? n2 : n; wp_t a = P[i], b = P[i + 1 < m ? i + 1 : 0]; i32 s; if (a.x > b.x) { const wp_t t = a; a = b; b = t; } if (a.x == b.x) continue; s = (b.y - a.y) * 4096 / (b.x - a.x);
        for (x = clampi((a.x + 15) >> 4, lo, 239); x * 16 <= b.x && x <= hi; x++) { const i32 y = clampi((a.y + ((x * 16 - a.x) * s >> 12) + 8) >> 4, 0, 239); u8 *q = &c[(x - lo) * 2]; if (y < q[0]) q[0] = (u8)y; if (y > q[1]) q[1] = (u8)y; }
    }
    for (k = 0; k < f->w; k++) { if (c[k * 2] < f->t) f->t = c[k * 2]; if (c[k * 2 + 1] > f->b) f->b = c[k * 2 + 1]; }
}
/* a house: its lot, its height, and how high up the lights are on. The highest of those is the tube, if there is one */
static void w_house(i32 x, i32 z, i32 rx, i32 rz, i32 H, i32 on, i32 step, u32 a, u32 red)
{
    static const i8 CX[4] = {-1, 1, 1, -1}, CZ[4] = {-1, -1, 1, 1}; i32 n = 0, k, y, most = 0x7FFFFFFF; wp_t b[3], t[4], h[6]; w_obj();
    for (k = 0; k < 4; k++) { const i32 d = w_deep(CX[k] * rx, CZ[k] * rz); if (d < most) most = d, n = k; }
#define AT_(i, y) W3(x + CX[(n + (i)) & 3] * rx, y, z + CZ[(n + (i)) & 3] * rz)
    for (k = 0; k < 3; k++) b[k] = AT_(k + 3, 0); for (k = 0; k < 4; k++) t[k] = AT_(k + 3, H);      /* the corner before the nearest, the nearest, the one after it, the farthest */
    for (k = 0; k < 3; k++) h[k] = b[k]; h[3] = t[2]; h[4] = t[3]; h[5] = t[0]; w_face(h, 6, 0, 0);
    w_run(b, 3, a); w_run(t, 4, a); w_l(t[3], t[0], a); for (k = 0; k < 3; k++) w_l(b[k], t[k], a);
    if (step) for (y = step; y < H - step / 4; y += step) { const u32 lit = y <= on, last = lit && (y + step > on || y + step >= H - step / 4), s = last && red ? W_RED | 32u : lit ? a * 3u / 4u : a / 7u; const wp_t p = AT_(3, y), q = AT_(0, y), r = AT_(1, y); w_l(p, q, s); w_l(q, r, s); }
#undef AT_
}
static void w_ground(i32 X, i32 Z, i32 step) { i32 k; wr.o = 250; for (k = -X; k <= X; k += step) w_l(W3(k * 16, 0, -Z * 16), W3(k * 16, 0, Z * 16), 4); for (k = -Z; k <= Z; k += step) w_l(W3(-X * 16, 0, k * 16), W3(X * 16, 0, k * 16), 4); }
static void w_num(wp_t p, char c) { if (wr.nn < 8) { wr.n[wr.nn].x = (i16)((p.x >> 4) - 3); wr.n[wr.nn].y = (i16)((p.y >> 4) - 14); wr.n[wr.nn].s[0] = c; wr.n[wr.nn++].s[1] = 0; } }
static void w_dot(wp_t p) { if (wr.nd < 8) wr.d[wr.nd++] = p; }

/* ---- the scenes */
static void w_vols(u32 c)                /* four houses: as high as they are set, lit as loud as they are */
{
    static const i8 X[4] = {-54, 8, -4, 56}, Z[4] = {34, 60, -38, -22}; u8 ord[4] = {0, 1, 2, 3}; i32 i, j; w_cam(5700, 4400, 330, 120, 128, 288);
    for (i = 0; i < 3; i++) for (j = i + 1; j < 4; j++) if (w_deep(X[ord[j]], Z[ord[j]]) < w_deep(X[ord[i]], Z[ord[i]])) { const u8 t = ord[i]; ord[i] = ord[j]; ord[j] = t; }
    for (i = 0; i < 4; i++) { const u32 k = ord[i]; const i32 v = 100 + ui.vol[c + k], H = v ? 6 + v * 84 / 150 : 2, on = S.lev[c + k] * 90 / 181; w_house(X[k] * 16, Z[k] * 16, 304, 304, H * 16, v ? clampi(on, 0, H) * 16 : -1, 112, 30, 1); w_num(W3(X[k] * 16, H * 16 + 40, Z[k] * 16), (char)('1' + k)); }
    w_ground(104, 104, 26);
}
static i32 w_does(u32 fx, u32 who, i32 y)      /* what those of HOME's do to the street that don't touch the tape: small and thin; some houses missing; up and down by itself (and in the hall there are only the outlines of it) */
{
    if (fx >> P_RADIO & 1u) y = y * 2 / 5; if (fx >> P_BREATH & 1u) y = y * (92 + (sinq(pw.br + 0x40000000u) >> 9)) / 156; if (fx >> P_LINE & 1u && h32(who * 31u + 5u) % 5u < 2u) y = 32; return y < 32 ? 32 : y;
}
static void w_tape(void)                 /* what is heard goes by as a street, house by house; the one that is being built is at the head. The reels turn as the tape runs */
{
    static u32 an; static i32 v = 256; const u32 fx = S.fx, n = histn; i32 i, k, lo = 255, hi = 0, r, to = (S.pause && !M.keys) || fx >> P_STOP & 1u ? 0 : fx >> P_DOWN & 1u ? 128 : fx >> P_UP & 1u ? 512 : 256; const i32 wob = fx >> P_WARP & 1u ? 46 : fx >> P_WATER & 1u ? 24 : 0; u8 h[24]; wp_t p[26], q[26];
    if (fx >> P_BACK & 1u) to = -to; v += (to - v) / 5; an += (u32)(v * (i32)pic_dt) * 18750u; w_cam(0, 9600, 300, 120, 96, 250);
    for (i = 0; i < 23; i++) { i32 m = 0; for (k = 0; k < 8; k++) { const u32 at = ((n >> 3) - (u32)i) * 8u + (u32)k; if ((i32)(at - n) < 0 && hist[at & 255u] > m) m = hist[at & 255u]; } h[i] = (u8)m; if (m < lo) lo = m; if (m > hi) hi = m; } r = hi - lo > hi / 4 ? hi - lo : hi / 4 + 1;
    for (i = 0; i < 23; i++) {
        const i32 x = 62 * 16 - (i * 8 + (i32)(n & 7u)) * 120 / 8, x0 = x - 44, x1 = x + 44, y = w_does(fx, (n >> 3) - (u32)i, (h[i] < 1 ? 2 : 6 + h[i] * 14 / (hi | 1) + (h[i] - lo) * 26 / r) * 16), up = wob ? sinq((u32)x * 5000000u + an * 3u) * wob >> 15 : 0; const u32 a = i ? fx >> P_HALL & 1u ? 15u - (u32)i / 2u : 30u - (u32)i * 3u / 4u : 32u | W_RED; if (x < -118 * 16) break; w_obj();
        p[0] = W3(x0, up, -66 * 16); p[1] = W3(x0, y + up, -66 * 16); p[2] = W3(x0, y + up, -56 * 16); p[3] = W3(x1, y + up, -56 * 16); p[4] = W3(x1, y + up, -66 * 16); p[5] = W3(x1, up, -66 * 16); w_face(p, 6, 0, 0); w_run(p, 6, a); w_l(p[5], p[0], a); w_l(p[1], p[4], a);
    }
    w_obj(); w_l(W3(-118 * 16, 0, -74 * 16), W3(118 * 16, 0, -74 * 16), 18); w_l(W3(70 * 16, 0, -56 * 16), W3(118 * 16, 0, -56 * 16), 9);
    for (i = 0; i < 2; i++) {            /* a reel: a disc, twelve high */
        const i32 cx = (i ? 58 : -58) * 16; const u32 off = (u32)wob * 0x1000000u; w_obj();
        for (k = 0; k < 25; k++) { const u32 g = (u32)k * 178956971u; const i32 co = sinq(g + 0x40000000u) * 704 >> 15, si = sinq(g) * 704 >> 15, dy = wob ? sinq(an + g * 2u + off) * wob * 2 >> 15 : 0; p[k] = W3(cx + co, 192 + dy, 40 * 16 + si); q[k] = W3(cx + co, dy, 40 * 16 + si); }
        w_face(p, 24, q, 24); w_run(p, 25, 31); w_run(&q[12], 13, 13); w_l(p[0], q[0], 24); w_l(p[12], q[12], 24);
        for (k = 0; k < 6; k++) { const u32 g = 0u - an + (u32)k * 715827882u; const i32 co = sinq(g + 0x40000000u), si = sinq(g), e = k & 1 ? 384 : 690; w_l(W3(cx + (co * 128 >> 15), 192, 640 + (si * 128 >> 15)), W3(cx + (co * e >> 15), 192, 640 + (si * e >> 15)), k & 1 ? 11 : 27); }
        for (k = 0; k < 13; k++) { const u32 g = (u32)k * 357913941u; p[k] = W3(cx + (sinq(g + 0x40000000u) * 128 >> 15), 192, 640 + (sinq(g) * 128 >> 15)); } w_run(p, 13, 30);
    }
    w_ground(120, 72, 24);
}
static void w_wall(const wp_t *f, const wp_t *b, u32 n, i32 x0, i32 x1, i32 z, u32 from)      /* a wall as deep as a street, its top as it is given: before and behind (there, from its highest on: the rest is behind it) */
{
    wp_t *const t = (wp_t *)wm; u32 k; for (k = 0; k < n; k++) t[k] = f[k]; t[n] = W3(x1, 0, -z); t[n + 1] = W3(x0, 0, -z); w_obj(); w_face(t, n + 2, 0, 0); w_run(f, n, 32); w_l(t[n], t[n + 1], 19); w_l(f[0], t[n + 1], 19); w_l(f[n - 1], t[n], 19);
    w_obj(); { wp_t *const u = (wp_t *)wm; for (k = 0; k < n; k++) u[k] = f[k], u[n * 2 - 1 - k] = b[k]; w_face(u, n * 2, 0, 0); } w_run(b + from, n - from, 15);
}
static void w_hands(void)                /* how a note comes, how it goes. Every note of yours that sounds is a red cut through it */
{
    const i32 st = DIES(M.inst), up = st ? 3 + M.come * 57 / 100 : 5 + M.come * 65 / 100, flat = st ? 0 : 44, off = (st ? 80 : 34) + M.stay * (st ? 78 : 76) / 100; wp_t f[30], b[30]; i32 i, j, n = 0, px_[30], py[30]; u32 k;
    w_cam(-4400, 3500, 330, 120, 118, 296);
#define HX(x) ((x) * 13 - (up + flat + off) * 13 / 2)
#define HY(e) ((sq_(e) * 86 >> 11) + 0)
    for (i = 0; i <= 8; i++, n++) px_[n] = up * i / 8, py[n] = 32767 * i / 8; if (flat) px_[n] = up + flat, py[n++] = 32767; for (i = 1; i <= 16; i++, n++) px_[n] = up + flat + off * i / 16, py[n] = 32767 - 32767 * i / 16;
    for (i = 0; i < n; i++) f[i] = W3(HX(px_[i]), HY(py[i]), -800), b[i] = W3(HX(px_[i]), HY(py[i]), 800); w_wall(f, b, (u32)n, HX(0), HX(up + flat + off), 800, 8);
    for (j = 1; j < 5; j++) { wp_t c[30]; for (i = 0; i < n; i++) c[i] = W3(HX(px_[i]), HY(py[i]), -800 + j * 320); w_run(c + 8, (u32)n - 8, 6); }
    w_l(f[8], b[8], 11); if (flat) w_l(f[9], b[9], 11); w_l(f[n - 1], b[n - 1], 11);
    for (k = V_KEY; k < NV && wr.nd < 6; k++) if (vv[k].on) {
        const voice_t *v = &vv[k]; const i32 so = v->soft, e = st ? v->age < so ? v->age * 32767 / (so | 1) : v->ix : v->e >> 5; i32 x = st ? v->age < so : v->gate && e < 32700, h; x = x ? e * up / 32768 : v->gate && !st ? up + clampi(v->age * 44 / (CTL * 5), 0, 43) : up + flat + (32767 - e) * off / 32768;
        h = HY(clampi(e, 0, 32767)); x = HX(x); wr.o = 1; w_l(W3(x, 0, -800), W3(x, h, -800), W_RED | 32u); wr.o = 2; w_l(W3(x, h, -800), W3(x, h, 800), W_RED | 32u); w_dot(W3(x, h, -800));
    }
    w_ground(104, 78, 26);
}
static void w_tremble(void)              /* the pitch of a held note, a second of it, going by */
{
    static u32 at; const u32 one = 1030368u * (u32)pw_fast(M.fast); const i32 A = M.vibr * 26 * 16 / 100; wp_t f[45], b[45]; i32 k; at += 329000u * (u32)pw_fast(M.fast) * 9u; w_cam(-4400, 4000, 330, 120, 120, 296);
    for (k = 0; k < 45; k++) { const i32 x = k * 65 - 90 * 16, y = 46 * 16 + (sinq(at + (u32)(k * 5) * one) * A >> 15); f[k] = W3(x, y, -560); b[k] = W3(x, y, 560); }
    w_wall(f, b, 45, -1440, 44 * 65 - 1440, 560, 0); for (k = 0; k < 44; k += 4) w_l(f[k], b[k], 8); wr.o = 1; w_l(W3(1420, 0, -560), f[44], W_RED | 32u); wr.o = 2; w_l(f[44], b[44], W_RED | 32u); w_dot(f[44]); w_ground(104, 78, 26);
}
static void w_more(void)                 /* the key, and what comes after it: how much later, how much higher. The one that sounds has its light on */
{
    const i32 since = M.katt ? (M.age - M.katt) * 1000 / CTL : 99999; i32 k; w_cam(-3600, 4400, 330, 118, 128, 290);
    for (k = 0; k < 4; k++) { const i32 t = k ? (170 + 250 * (k - 1)) * apart_of(M.apart) / 100 : 0, x = (t * 170 / 2010 - 3 * apart_of(M.apart) / 10) * 16, z = (k * 30 - 48) * 16, now = k <= M.spread && since >= t && since < t + 350, H = (34 + k * 20) * 16; if (k <= M.spread) w_house(x, z, 176, 176, H, now ? H : 0, 112, 30, 1); else { wr.o = 249; { const wp_t c[5] = {W3(x - 176, 0, z - 176), W3(x + 176, 0, z - 176), W3(x + 176, 0, z + 176), W3(x - 176, 0, z + 176), W3(x - 176, 0, z - 176)}; w_run(c, 5, 12); } } }
    w_ground(104, 78, 26);
}
static void w_chord(void)                /* the chord there is: a house as long as it stays, a window for every second */
{
    i32 k, t = M.t, len = M.len, st = 1; while (len > 1 << 22) t >>= 1, len >>= 1;      /* (the band is off, and it has been the same chord for hours) */
    const i32 sec = len / CTL, X = 1440, H = 640, now = clampi(t * 256 / (len | 1), 0, 256) * (X * 2) / 256 - X; while (sec > 24 * st) st *= 2; w_cam(-3000, 3600, 330, 120, 132, 290);
    w_house(0, 0, X, 256, H, -1, 0, 30, 0); for (k = st; k <= sec; k += st) { const i32 x = k * CTL / 8 * 256 / (len / 8 | 1) * (X * 2) / 256 - X; if (x < X - 20) { const u32 a = x < now ? 22 : 7; w_l(W3(x, 90, -256), W3(x, H - 90, -256), a); } }
    w_l(W3(now, 0, -256), W3(now, H, -256), W_RED | 32u); w_l(W3(now, H, -256), W3(now, H, 256), W_RED | 32u); w_ground(104, 52, 26);
}
static void w_tune(void)                 /* the tune: a house for every note, as high as it is, as wide as it is long. The one that is said is lit. Kept, there is a line round them */
{
    i32 k, sum = 0, x = -92 * 16, now = -1, hi = 0, lo = 0; const i32 n = clampi(M.motn, 0, 6); w_cam(-3400, 4000, 330, 120, 124, 290); for (k = 0; k < n; k++) { sum += M.motl[k]; if (M.mot[k] > hi) hi = M.mot[k]; if (M.mot[k] < lo) lo = M.mot[k]; }
    for (k = 0; k < M.nph && k < n; k++) if (M.ph[k].on == 1 && M.ph[k].bell != 2) now = k;
    { i32 a[6], w[6]; for (k = 0; k < n; k++) { w[k] = M.motl[k] * (184 * 16) / (sum | 1); a[k] = x; x += w[k]; }
      for (k = n - 1; k >= 0; k--) { const i32 r = clampi(w[k] / 2 - 36, 40, 3000), H = (22 + (M.mot[k] - lo) * 62 / (hi - lo > 5 ? hi - lo : 5)) * 16; w_house(a[k] + w[k] / 2, 0, r, 224, H, k == now ? H : H * (M.nph > 0) / 99, 112, 30, 1); } }      /* (the one on the right is the nearest) */
    wr.o = 249; if (M.keep) { const wp_t c[5] = {W3(-1580, 0, -340), W3(1580, 0, -340), W3(1580, 0, 340), W3(-1580, 0, 340), W3(-1580, 0, -340)}; w_run(c, 5, 32); } w_ground(104, 52, 26);
}
static void w_night(void)                /* how long each of them stays: their lights go out from the top, and the last one is the rain's */
{
    const i32 on = S.sl > 0, L = slp_out(S.slT), T = on ? S.slT : 6, gone_ = T - S.sl; i32 k; w_cam(-3500, 3400, 340, 114, 120, 268);
    for (k = 0; k < 5; k++) { const i32 end = T - L + L / 6 * (k + (k == 4)), left = on ? clampi(end - gone_, 0, end) : 1, H = 74 * 16; w_house((k - 2) * 52 * 16, 0, 272, 224, H, !on ? H : left ? clampi(left / 64 * (H / 16) / (end / 64 | 1) * 16, 112, H) : -1, 112, left ? 30 : 9, (u32)on); }
    w_ground(130, 52, 26);
}
static void w_hash(i32 x0, i32 y0, i32 x1, i32 y1, u32 h)
{
    i32 i, j; if (x0 > x1) i = x0, x0 = x1, x1 = i; if (y0 > y1) i = y0, y0 = y1, y1 = i; if (x1 < 0 || y1 < 0 || x0 > 239 || y0 > 239) return; x0 = clampi(x0, 0, 239) >> 4; x1 = clampi(x1, 0, 239) >> 4; y0 = clampi(y0, 0, 239) >> 4; y1 = clampi(y1, 0, 239) >> 4;
    for (j = y0; j <= y1; j++) for (i = x0; i <= x1; i++) WH_NEW[j * 15 + i] += h;
}
static void w_make(u32 pg)               /* what there is to draw on this page, now; and which tiles are not what they were */
{
    u32 k, i, h; wr.nl = wr.nf = wr.nc = 0; wr.o = wr.nn = wr.nd = 0; if (!wred[0]) for (k = 0; k < 24; k++) { static const u8 R[24] = {255, 255, 250, 235, 205, 165, 125, 95, 75, 62, 52, 45, 38, 32, 27, 23, 19, 16, 13, 11, 9, 8, 8, 0}, W[5] = {120, 95, 45, 12, 0}; const i32 w = k < 5 ? W[k] : 0; wred[k] = ex565(rgb(R[k] + w, R[k] / 4 + w, R[k] / 5 + w)); }
    if (pg == UI_BAND || pg == UI_CITY) w_vols(pg == UI_CITY ? 4 : 0); else if (pg == UI_POWER) w_tape();
    else if (pg > UI_N) switch (pg - UI_N - 1u) { case B_ENV: w_hands(); break; case B_LFO: w_tremble(); break; case B_ARP: w_more(); break; case B_SCL: w_chord(); break; case B_PLAY: w_night(); break; case B_EDIT: case B_SEQ: case B_SAVE: w_tune(); break;
        default: { const i32 y = 36 + 22 * (pg - UI_N - 1u == B_REC ? S.pas : S.sky); const wp_t a = {14 * 16, (i16)(y * 16 + 16)}, b = {14 * 16, (i16)(y * 16 + 192)}; w_l(a, b, W_RED | 32u); } }
    for (wbands = k = 0; k < 225; k++) WH_NEW[k] = 0;
    for (k = 0; k < wr.nl; k++) { wl_t *const l = &wr.l[k]; const i32 g = l->a & W_RED ? 7 : 1, ya = l->y0 < l->y1 ? l->y0 : l->y1, yb = l->y0 < l->y1 ? l->y1 : l->y0; l->t = (u8)(clampi((ya >> 4) - 1 - g, 0, 240) >> 4); l->b = (u8)(clampi((yb >> 4) + 1 + g, -1, 239) >> 4); if ((yb >> 4) + 1 + g < 0) l->t = 15, l->b = 0; else for (i = l->t; i <= l->b; i++) wbands |= 1u << i; h = ((((u32)(u16)l->x0 << 16 | (u16)l->y0) * 2654435761u ^ ((u32)(u16)l->x1 << 16 | (u16)l->y1)) * 16777619u ^ (u32)(l->a << 8 | l->o)) * 2246822519u; h ^= h >> 15; w_hash((l->x0 < l->x1 ? l->x0 : l->x1) / 16 - g, (l->y0 < l->y1 ? l->y0 : l->y1) / 16 - g, (l->x0 > l->x1 ? l->x0 : l->x1) / 16 + g, (l->y0 > l->y1 ? l->y0 : l->y1) / 16 + g, h); }
    for (k = 0; k < wr.nf; k++) { const wf_t *f = &wr.f[k]; for (i = f->t >> 4; i <= f->b >> 4; i++) wbands |= 1u << i; for (h = 2166136261u ^ f->o ^ (u32)f->x << 8, i = 0; i < f->w * 2u; i++) h = (h ^ wr.c[f->at + i]) * 16777619u; w_hash(f->x, f->t, f->x + f->w - 1, f->b, h); }
    for (k = 0; k < wr.nn; k++) w_hash(wr.n[k].x, wr.n[k].y, wr.n[k].x + 8, wr.n[k].y + FS_H, ((u32)(u16)wr.n[k].x << 16 | (u16)wr.n[k].y) * 2654435761u + (u8)wr.n[k].s[0]);
    for (k = 0; k < wr.nd; k++) w_hash((wr.d[k].x >> 4) - 3, (wr.d[k].y >> 4) - 3, (wr.d[k].x >> 4) + 3, (wr.d[k].y >> 4) + 3, ((u32)(u16)wr.d[k].x << 16 | (u16)wr.d[k].y) * 2246822519u + 1u);
    for (k = 0; k < 225; k++) if (wh_[k] != WH_NEW[k]) wh_[k] = WH_NEW[k], mark((i32)(k % 15u) * 16, (i32)(k / 15u) * 16, (i32)(k % 15u) * 16 + 15, (i32)(k / 15u) * 16 + 15);
}
static void w_none(void) { u32 k; if (!wr.nl) return; wr.nl = wr.nf = wr.nc = wr.nn = wr.nd = 0; for (k = 0; k < 225; k++) wh_[k] = 0; }
/* ---- on the screen */
static void w_line(const wl_t *l, i32 y0)
{
    i32 x = l->x0, y = l->y0, X = l->x1, Y = l->y1, dx = X - x, dy = Y - y, s, i, e; const u32 red = l->a & W_RED, a = l->a & 63u; const i32 g = red ? 7 : 1, steep = (dy < 0 ? -dy : dy) > (dx < 0 ? -dx : dx); const u8 o = l->o;
#define W_PUT(px_, py_, w_) do { const i32 X_ = (px_), Y_ = (py_); if ((u32)X_ < 240u && (u32)Y_ < TH) { u8 *m_ = &wm[Y_ * 240 + X_]; if (!*m_ || *m_ == o) { u16 *p_ = &band[Y_ * 240 + X_]; *m_ = o; *p_ = addx(*p_, 0x07A0F01Eu * (w_) >> 5 & SPREAD); } } } while (0)
#define W_LIT(px_, py_, d_) do { const i32 X_ = (px_), Y_ = (py_); if ((u32)X_ < 240u && (u32)Y_ < TH) { const u8 m_ = wm[Y_ * 240 + X_]; if (!m_ || m_ >= o) { u16 *p_ = &band[Y_ * 240 + X_]; *p_ = addx(*p_, wred[d_]); } } } while (0)
    if (steep) {
        if (dy < 0) { x = X; y = Y; Y = l->y0; dx = -dx; dy = -dy; } s = dx * 4096 / (dy | !dy); i = (y + 8) >> 4; e = (Y + 8) >> 4; if (i < y0) i = y0; if (e > y0 + TH - 1) e = y0 + TH - 1;
        for (; i <= e; i++) { const i32 v = x + ((i * 16 - y) * s >> 12), c = v >> 4, f = v & 15; if ((u32)(c - 5) < 228u && !(ON(c - 5) | ON(c + 6))) continue; if (red) { i32 k; for (k = -5; k <= 6; k++) { const i32 d = k * 16 - f; W_LIT(c + k, i - y0, (d < 0 ? -d : d) >> 2 > 23 ? 23 : (d < 0 ? -d : d) >> 2); } } else { W_PUT(c, i - y0, a * (u32)(16 - f) >> 4); if (f) W_PUT(c + 1, i - y0, a * (u32)f >> 4); } }
    } else {
        if (dx < 0) { x = X; y = Y; X = l->x0; dx = -dx; dy = -dy; } s = dy * 4096 / (dx | !dx); i = (x + 8) >> 4; e = (X + 8) >> 4; if (i < 0) i = 0; if (e > 239) e = 239;
        if (s > 64 || s < -64) { const i32 p = x + ((s > 0 ? y0 - g - 1 : y0 + TH + g) * 16 - y) * 64 / (s >> 6), q = x + ((s > 0 ? y0 + TH + g : y0 - g - 1) * 16 - y) * 64 / (s >> 6); if (p >> 4 > i) i = p >> 4; if (q >> 4 < e) e = (q >> 4) + 1; if (e > 239) e = 239; }      /* only what of it is in this band */
        for (; i <= e; i++) { const i32 v = y + ((i * 16 - x) * s >> 12), c = (v >> 4) - y0, f = v & 15; if (!ON(i)) continue; if (red) { i32 k; for (k = -5; k <= 6; k++) { const i32 d = k * 16 - f; W_LIT(i, c + k, (d < 0 ? -d : d) >> 2 > 23 ? 23 : (d < 0 ? -d : d) >> 2); } } else { W_PUT(i, c, a * (u32)(16 - f) >> 4); if (f) W_PUT(i, c + 1, a * (u32)f >> 4); } }
    }
}
static void w_draw(i32 y0)
{
    const u32 yb = (u32)y0 / TH; u32 k, f = 0; if (!wr.nl) return; if (wbands >> yb & 1u) {
    for (k = 0; k < 240 * TH / 4; k++) ((u32 *)wm)[k] = 0;
    for (k = 0; k < wr.nl || f < wr.nf;) {
        if (f < wr.nf && (k >= wr.nl || wr.f[f].o <= wr.l[k].o)) { const wf_t *F = &wr.f[f++]; i32 x; if (F->t < y0 + TH && F->b >= y0) for (x = 0; x < F->w; x++) { const u8 *c = &wr.c[F->at + x * 2]; i32 y = c[0] < y0 ? y0 : c[0]; const i32 e = c[1] > y0 + TH - 1 ? y0 + TH - 1 : c[1]; u16 *p; u8 *m; if (y > e || !ON(F->x + x)) continue; p = &band[(y - y0) * 240 + F->x + x]; m = &wm[(y - y0) * 240 + F->x + x]; for (; y <= e; y++, p += 240, m += 240) if (!*m) { *m = F->o; *p = (u16)dim565(*p, 12); } } }
        else { const wl_t *const l = &wr.l[k++]; if (l->t <= yb && l->b >= yb && !(l->a & W_RED)) w_line(l, y0); }
    }
    for (k = 0; k < wr.nl; k++) if (wr.l[k].a & W_RED && wr.l[k].t <= yb && wr.l[k].b >= yb) w_line(&wr.l[k], y0);
    }
    for (k = 0; k < wr.nd; k++) ui_dot(wr.d[k].x >> 4, wr.d[k].y >> 4, 2, y0, 32); for (k = 0; k < wr.nn; k++) T_S(wr.n[k].x, wr.n[k].y, 1, wr.n[k].s, 32, y0, 1);
}
