/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* figure 5: all of her, further away, and she moves. Eleven parts that hang on each other (art/far.py), each with its points in its own measure: they turn at the waist, the neck, the shoulders, the
 * elbows. A pose is a set of angles; she goes from one to the next as something heavy does, never at a stroke. Half of the points can be done by the FM-1's second core (JOB_RUN, fm1/main.c) */
enum { P_HEAD, P_CHEST, P_SKIRT, P_TL, P_SL, P_TR, P_SR, P_UL, P_FL, P_UR, P_FR };
enum { A_LEAN, A_TILT, A_TWIST, A_HIP, A_LOOK, A_NOD, A_LT, A_LF, A_LR, A_LB, A_RT, A_RF, A_RR, A_RB, A_YAW, A_DOWN, A_HEAD, A_N };
/* degrees: she leans forward, to a side, turns in the waist; the hip; the head turns, nods; an arm: which way it is lifted (0 forwards, 90 out), how far, rolled about itself, and the elbow; all of her turned; lower, in units; the head to a side */
static const i16 POSE[6][A_N] = {
    {  0,  2,   4,  3,   0,  4,   70,  8, -40,  15,   74,  7, -44,  12,   0,  0},      /* she stands */
    {  2, -3,  -6, -4,   5,  6,   95, 43,   0,-100,   66,  8, -42,  18,   8,  0},      /* a hand on her hip */
    {  1,  3,   8,  3,  -6,  8,   64,  9, -40,  18,   30, 30, -56, 128, -10,  0},      /* a hand at her collar */
    { -4,  0,   0,  0,   0, -8,   74, 27, -52,  30,   74, 27, -52,  30,   0,  0},      /* the arms open */
    {  2,  1,   0,  2,   0,  3,   24,  4, -14,  16,   24,  4, -14,  16,   0,  0},      /* she walks: the arms hang, and swing */
    { 50, 24,   0, -4,   0,-26,   52, 50, -36,  34,   58, 16, -40,  34,  13, 22, 12},      /* she bends down to whoever is on the walkway */
};
/* nothing in her starts or stops together: the head goes first, the chest after it, the hips after that; the arms come last and swing on a little. How stiff each joint is (more: slower), how soon it is at rest (more: later) */
static const u8 STIFF[A_N] = {110, 120, 85, 150, 42, 48, 120, 95, 120, 78, 130, 104, 126, 84, 165, 90, 70}, REST[A_N] = {6, 6, 5, 7, 4, 4, 8, 9, 8, 9, 8, 9, 8, 9, 7, 6, 5};
static struct { i32 a, v, look, nod, wait; } hs;      /* her hair, hanging: it comes after the head; and where her eyes stray to */
static struct { i32 a[A_N], v[A_N]; u8 at; i32 left, ptr; u8 ch; u8 on; } ps;       /* 1/65536 of a turn, << 6 */
static struct { i32 m[9], o[3]; } pt[FAR_PARTS]; static i16 pf[FAR_PARTS][256]; static u8 pl_[FAR_PARTS][256], ou_[4][256], pm_[FAR_PARTS][256], my_[240];      /* each part's place; how much each of 256 directions on it looks this way, and into the sign's light; a sleeve: how much it is its outer edge; into the other light, the one that wanders, and how much of that there is at each height */
static struct { u32 t; i32 x, z, on; } ml;      /* off a screen on some house to the left: a soft patch of it slides round her and up and down her, and changes as pictures do */
static void other_light(void)
{
    i32 i; const i32 a = sinq(ml.t * 7300000u) / 3 + sinq(ml.t * 3100000u + 0x20000000u) / 5 - 12200, y = 92 + (sinq(ml.t * 11300000u + 0x50000000u) >> 9); ml.x = sinq((u32)a * 65536u) >> 1; ml.z = sinq((u32)a * 65536u + 0x40000000u) >> 1;
    ml.on = follow(ml.on, 150 + (i32)(h32(ml.t / 70u) % 106u), 9); for (i = 0; i < 240; i++) { const i32 d = i - y; my_[i] = (u8)(clampi(256 - d * d / 14, 40, 255) * ml.on * Pq >> 11); }
}

static i32 cs_(i32 a) { return sinq((u32)a * 65536u + 0x40000000u) >> 1; } static i32 sn_(i32 a) { return sinq((u32)a * 65536u) >> 1; }
static void turn(i32 *m, i32 ax, i32 a)      /* m = m * a rotation about its own x, y or z. Q14 */
{
    const i32 c = cs_(a), s = sn_(a), p = ax == 0 ? 1 : ax == 1 ? 2 : 0, q = ax == 0 ? 2 : ax == 1 ? 0 : 1; i32 r;
    for (r = 0; r < 9; r += 3) { const i32 u = m[r + p], v = m[r + q]; m[r + p] = (u * c + v * s) >> 14; m[r + q] = (v * c - u * s) >> 14; }
}
static void hang(u32 k, u32 on)          /* a part's joint, where the part it hangs on has it */
{
    const i8 *j = &FAR_JOINT[k * 3]; const i32 *m = pt[on].m; i32 r; for (r = 0; r < 3; r++) pt[k].o[r] = pt[on].o[r] + ((m[r * 3] * j[0] + m[r * 3 + 1] * j[1] + m[r * 3 + 2] * j[2]) >> 10); for (r = 0; r < 9; r++) pt[k].m[r] = m[r];      /* (1/16 of a unit) */
}
/* ---- what she does. She isn't there for us: she looks at the sign, at what passes, down into the street, away; with some of the chords she goes and stands somewhere else, a step or two as slow as
 * something that large would take them. When somebody plays she only sometimes looks over. And now and then she goes to the man on the walkway, bends down to him and says something */
enum { G_US, G_SIGN, G_AWAY, G_DOWN, G_MAN, G_N };
static const i8 GAZE[G_N][3] = {{0, 4, 0}, {58, -5, 26}, {-74, 1, -48}, {-16, 19, -8}, {44, 16, 30}};      /* degrees, from where we are: the head turned, bent; the body turned */
static struct { i32 x, x0, x1, t, T, n, dir, leg, lift, dx, dleg, dlift; i32 gz, glance, rest, bend, since; u8 up; } wk = {.gz = G_SIGN, .since = 20 * 70};      /* x: from her place in the middle, 1/256 pixel */
static i32 her_at(void) { return wk.x + wk.dx * (i32)part_ / 16; } static i32 her_x(void) { return (wk.x + 128) >> 8; }
static void walk_to(i32 x)
{
    const i32 d = x * 256 - wk.x, a = d < 0 ? -d : d; if (wk.T || a < 6 * 256) return;
    wk.x0 = wk.x; wk.x1 = x * 256; wk.dir = d < 0 ? -1 : 1; wk.n = 1 + a / (15 * 256); wk.t = -26; wk.T = wk.n * 40 + 14;      /* (first she turns that way) */
}
static u8 gone_;                         /* the battery is nearly empty: she has gone home (behind the wall on the left), and isn't drawn any more */
static void bend_down(void) { if (S.bye) return; if (!wk.bend) { wk.bend = 1; wk.since = 0; } }
static void walked_(void);
static void walking(void) { const i32 x = wk.x, l = wk.leg, u = wk.lift; walked_(); wk.dx = wk.x - x; wk.dleg = wk.leg - l; wk.dlift = wk.lift - u; }
static void walked_(void)                /* the foot on the ground stays where it is: how far the hip has gone is what that leg has turned */
{
    i32 e, f, k; if (!wk.T) return; if (++wk.t < 0) return;
    if (wk.t >= wk.T) { wk.x = wk.x1; wk.T = wk.leg = wk.lift = 0; return; }
    e = wk.t * 4096 / wk.T; e = e * e / 4096 * (3 * 4096 - 2 * e) / 4096; f = e * wk.n * 8;      /* 32768 a step */
    k = f >> 15; { const i32 s = sinq((u32)(f & 32767) << 16) >> 1, half = (f & 32767) < 16384 ? s / 2 : 16384 - s / 2, amp = (wk.x1 - wk.x0) * wk.dir / wk.n; i32 c = sinq(((u32)(f & 32767) << 16) + 0x40000000u) >> 1;
        wk.x = wk.x0 + (i32)((i64)(wk.x1 - wk.x0) * (k * 16384 + half) / (wk.n * 16384)); wk.leg = (i32)((i64)amp * s >> 14) * 26 / 100 * (k & 1 ? -1 : 1); wk.lift = (i32)((i64)amp * (c < 0 ? -c : c) >> 14) * 80 / 100 * ((c > 0) ^ (k & 1) ? 1 : -1); }
}
static void pose_step(u32 up)            /* twenty times a second */
{
    static const i8 SPOT[4] = {-17, 0, 20, 9}; i32 k, to_y, to_l, to_n, gy, gn; const u32 t = F.t;
    { static u8 asked; if (S.point != asked) { asked = S.point; bend_down(); } }      /* (S is a copy here: it is counted, not taken away) */
    walking(); wk.since++; ml.t++; if (wk.glance) wk.glance--; if (ps.left > 0) ps.left--;
    if (up && !wk.up && !wk.bend && prn(4) == 0) wk.glance = 20 * 4;
    wk.up = (u8)(up != 0);
    if (ps.ch != M.ch) {                 /* a new chord */
        const u32 r = prn(16); ps.ch = M.ch;
        if (!wk.bend) {
            ps.at = (u8)(S.arc > 24000 && r < 6 ? 3 : r < 7 ? 0 : r < 10 ? 1 : r < 13 ? 2 : 0); wk.gz = (i32)prn(8); wk.gz = wk.gz < 3 ? G_SIGN : wk.gz < 5 ? G_AWAY : wk.gz < 7 ? G_DOWN : G_US;
            if (S.bye) {} else if (wk.since > 20 * 150 && man_ > 3 << 8 && man_ < 16 << 8 && prn(3) == 0) bend_down(); else if (prn(5) < 2) { static u8 sp = 1; sp = (u8)((sp + 1u + prn(3)) & 3u); walk_to(SPOT[sp]); }
        }
    }
    if (S.bye) { if (wk.bend > 1 && wk.bend < 20 * 17) wk.bend = 20 * 17; else if (wk.bend == 1) wk.bend = 0; if (!wk.bend) walk_to(-152); gone_ = !wk.T && wk.x < -146 * 256; } else if (gone_ || wk.x < -60 * 256) gone_ = 0, walk_to(0);      /* (there is power again: she comes back) */
    if (wk.bend) {                       /* 1: she goes over to him; then she is down there; then up again, and she still looks at him */
        ps.at = 0; wk.gz = G_MAN; wk.glance = 0;
        if (wk.bend == 1) { if (!wk.T) { if (wk.x < 27 * 256) walk_to(31); else if ((man_ > 5 << 8 && man_ < 11 << 8) || ++wk.rest > 20 * 12) wk.bend = 2, wk.rest = 0; } }
        else if (++wk.bend < 20 * 17) ps.at = 5; else if (wk.bend > 20 * 21) wk.bend = 0, wk.gz = G_AWAY, wk.since = 0, walk_to(S.bye ? -152 : prn(2) ? 4 : -12);
    }
    if (--hs.wait <= 0) hs.wait = 24 + (i32)prn(70), hs.look = (i32)prn(15) - 7, hs.nod = (i32)prn(7) - 3;
    hs.v += (clampi(-(ps.v[A_LOOK] + ps.v[A_YAW] + ps.v[A_TWIST]) / 260 - ps.v[A_HEAD] / 200, -900, 900) - hs.a) / 14 - hs.v / 7; hs.a += hs.v;
    talk_ = clampi((ps.a[A_LEAN] / 11651 - 14) * 12, 0, 256);
    {   const i32 ph = sinq(t * 8100000u) + sinq(t * 5300000u) / 2, sy = (i32)(h32(t / 5u * 77u) & 255u); F.talk = follow(F.talk, talk_ > 200 && ph > -9000 ? sy : 0, 3); }      /* her voice isn't heard; the light in her face goes as one would */
    gy = GAZE[wk.glance ? G_US : wk.gz][0]; gn = GAZE[wk.glance ? G_US : wk.gz][1]; to_y = GAZE[wk.glance ? G_US : wk.gz][2]; if (wk.glance) to_y = ps.a[A_YAW] / 11651;      /* (only the head) */
    if (!wk.bend && !wk.glance && go_.k == 1) gy = clampi(go_.x - G.ox, -66, 66), gn = 20, to_y = gy / 3; else if (!wk.bend && !wk.glance && go_.k == 3) gy = clampi((go_.x - G.ox) / 2, -60, 60), gn = -17, to_y = gy / 3;      /* the metro, an airship: she looks after them */
    if (wk.T) to_y = wk.dir * 54;
    to_l = clampi(gy + hs.look - (ps.a[A_YAW] + ps.a[A_TWIST]) / 11651, -64, 64); to_n = gn + hs.nod;
    const i32 w0 = sinq(t * 14600000u) + sinq(t * 5900000u + 0x40000000u) / 2, ws = clampi(w0 * 2, -32767, 32767), air = sinq(t * 48000000u), turning = (ps.v[A_LOOK] < 0 ? -ps.v[A_LOOK] : ps.v[A_LOOK]) + (ps.v[A_YAW] < 0 ? -ps.v[A_YAW] : ps.v[A_YAW]);      /* she stands on one leg, then on the other; she breathes; how fast she is turning */
    for (k = 0; k < A_N; k++) {
        i32 to = POSE[wk.T && ps.at != 5 ? 4 : ps.at][k];
        if (k == A_YAW) to = ps.at == 5 ? to : to_y; else if (k == A_LOOK) to = ps.at == 5 ? 4 : to_l; else if (k == A_NOD && ps.at != 5) to = to_n;
        to = k == A_DOWN ? to * 64 * 64 : to * 11651;      /* (65536 * 64 / 360) */
        if (k == A_LF || k == A_RF) to += sinq(t * 31000000u + (u32)k * 900000000u) * 2; else if (k == A_LB || k == A_RB) to += sinq(t * 23000000u + (u32)k * 700000000u) * 2; else if (k == A_TILT || k == A_HIP) to += sinq(t * 13000000u + (u32)k * 1500000000u);      /* nobody stands quite still */
        if (ps.at == 5) { if (k == A_NOD) to += (sinq(t * 95000000u) >> 7) * (F.talk + 40); else if (k == A_HEAD) to += sinq(t * 21000000u) * 3; else if (k == A_LF) to += sinq(t * 47000000u) * 4; else if (k == A_LB) to += sinq(t * 61000000u + 0x30000000u) * 6; else if (k == A_LOOK) to += sinq(t * 17000000u) * 2; }      /* small nods, a hand that says it too */
        if (wk.T) switch (k) {           /* walking: an arm goes with the other leg, the chest against the hips, the hip over the leg that stands, and all of her sinks a little between the steps */
            case A_LF: to -= wk.leg * 150; break; case A_RF: to += wk.leg * 150; break; case A_LB: to -= wk.leg * 60; break; case A_RB: to += wk.leg * 60; break;
            case A_TWIST: to += wk.leg * 64; break; case A_YAW: to -= wk.leg * 40; break; case A_HIP: to -= wk.lift * 13; break; case A_TILT: to -= wk.lift * 5; break; case A_DOWN: to += (wk.leg < 0 ? -wk.leg : wk.leg) * 5; break; default: break; }
        else switch (k) { case A_HIP: to += ws; break; case A_TILT: to += ws / 3; break; case A_HEAD: to -= ws / 2; break; case A_TWIST: to -= ws / 2; break; case A_DOWN: to += (ws < 0 ? -ws : ws) / 12; break; default: break; }
        switch (k) { case A_LF: case A_RF: to += air / 3 + ps.v[A_YAW] * (k == A_LF ? 5 : -5); break; case A_LR: case A_RR: to -= (ps.v[A_YAW] + ps.v[A_TWIST]) * 6; break; case A_NOD: to += turning * 2 + air / 4; break; case A_HEAD: if (ps.at != 5) to -= ps.a[A_LOOK] / 9; break; default: break; }      /* turned, the arms are left behind; a head that turns dips, and leans into it */
        ps.v[k] += (to - ps.a[k]) / STIFF[k] - ps.v[k] / REST[k]; ps.a[k] += ps.v[k];
    }
}
#define DEG(k) ((ps.a[k] + ps.v[k] * (i32)part_ / 16) >> 6)
static void place(void)
{
    const i32 yaw = (F.yaw >> 16) + DEG(A_YAW); i32 k, i; static const i32 I[9] = {16384, 0, 0, 0, 16384, 0, 0, 0, 16384}; const i32 br = sinq(F.t * 48000000u) * 3 >> 8;
    for (i = 0; i < 9; i++) pt[P_SKIRT].m[i] = I[i]; turn(pt[P_SKIRT].m, 1, yaw); pt[P_SKIRT].o[0] = 0; pt[P_SKIRT].o[1] = DEG(A_DOWN) >> 2; pt[P_SKIRT].o[2] = 0;
    turn(pt[P_SKIRT].m, 2, DEG(A_HIP)); turn(pt[P_SKIRT].m, 0, DEG(A_LEAN) / 5); for (i = 0; i < 3; i++) pt[P_SKIRT].o[i] += pt[P_SKIRT].m[i * 3] * DEG(A_HIP) >> 18;
    for (k = 0; k < 2; k++) {            /* the legs: each from the hip, and from the knee straight down, out of the picture; walking, one swings and lifts, the other stays */
        const u32 u = k ? P_TR : P_TL; const i32 g_ = wk.leg + wk.dleg * (i32)part_ / 16, h_ = clampi(wk.lift + wk.dlift * (i32)part_ / 16, -9000, 9000), a = k ? -g_ : g_, l = k ? -h_ : h_; hang(u, P_SKIRT); turn(pt[u].m, 0, a - DEG(A_LEAN) / 5 + (l > 0 ? l / 2 : 0)); hang(u + 1u, u); turn(pt[u + 1u].m, 0, l > 0 ? -l : 0); turn(pt[u + 1u].m, 2, -DEG(A_HIP) * 5 / 4);
    }
    hang(P_CHEST, P_SKIRT); turn(pt[P_CHEST].m, 1, DEG(A_TWIST)); turn(pt[P_CHEST].m, 0, -DEG(A_LEAN) * 6 / 5 - br); turn(pt[P_CHEST].m, 2, DEG(A_TILT) - DEG(A_HIP));
    hang(P_HEAD, P_CHEST); turn(pt[P_HEAD].m, 1, (F.hyaw >> 16) + DEG(A_LOOK)); turn(pt[P_HEAD].m, 0, -DEG(A_NOD) + F.pitch * 20); turn(pt[P_HEAD].m, 2, DEG(A_HEAD) - DEG(A_TILT));
    for (k = 0; k < 2; k++) {
        const u32 u = k ? P_UR : P_UL; const i32 a[4] = {DEG((k ? A_RT : A_LT)), DEG((k ? A_RT : A_LT) + 1), DEG((k ? A_RT : A_LT) + 2), DEG((k ? A_RT : A_LT) + 3)}, sg = k ? -1 : 1;
        hang(u, P_CHEST); turn(pt[u].m, 1, sg * a[0]); turn(pt[u].m, 0, a[1]); turn(pt[u].m, 1, sg * a[2]); hang(u + 1u, u); turn(pt[u + 1u].m, 0, a[3]);
    }
}
static void looks(u32 k)                 /* a part's 256 directions */
{
    u32 i; for (i = 0; i < 256; i++) {
        const i32 s = SIN[i * 4], c = SIN[(i * 4 + 256) & 1023], *m = pt[k].m, nx = (m[0] * s + m[2] * c) >> 14, nz = (m[6] * s + m[8] * c) >> 14; pf[k][i] = (i16)clampi(nz, -32767, 32767); pl_[k][i] = (u8)clampi(40 + ((nx * 7 + nz * 3) * 13 >> 15), 34, 150);
        { const i32 d = (nx * ml.x + nz * ml.z) >> 14; pm_[k][i] = (u8)(d > 4000 ? clampi((d - 4000) * 9 >> 10, 0, 255) : 0); }
        if (k >= P_UL) { i32 o = 32767 - (nz < 0 ? -nz : nz); o = o > 0 ? o * (o >> 3) >> 12 : 0; if ((k < P_UR ? nx : -nx) < 0) o /= 2; ou_[k - P_UL][i] = (u8)(13 + (o * 88 >> 15)); }
    }
}
static u8 line_[240];
/* (six thousand points, a dozen divisions each: these say the same without one) */
HOT i32 by_84480(i32 v) { const u32 a = ((u32)(v < 0 ? -v : v) >> 9) * 25421u >> 22; return v < 0 ? -(i32)a : (i32)a; }      /* exact as far as 157 pixels from her middle: beyond is out of the picture */
HOT i32 by_112(i32 v) { return (i32)((u32)v * 37450u >> 22); }      /* 0 .. 43689 */
typedef struct { i8 *zg; u8 *cell; u32 at, room, p0, p1, from, to, n; } half_t;      /* (at: where in pp[] its points go, one after another, only those in view) */
static void some_points(void *arg)       /* of the points from h->from to h->to: where they are now, how bright. (It writes nothing that the other half reads; both only set touch[]) */
{
    half_t *const h = (half_t *)arg; u32 i, p = h->p0, nl = 0, warm, mint; const u32 tt = F.t * 9u; const i32 z14 = F.scat * 3; const i8 *lo = &FAR_LO[p * 12]; const u8 *kind = &FAR_KIND[FAR_KA[p]];
    for (i = h->p0; i < h->p1; i++) looks(i);
    for (i = 0; i < 40 * GR; i++) h->zg[i] = -127, h->cell[i] = 0;
    for (i = h->from; i < h->to; i++) {
        i32 g, x, y, z, X, Y, Z, sx, sy, b, face; u32 r; const i32 *m; while (i >= FAR_AT[p + 1]) p++, lo += 12, kind = &FAR_KIND[FAR_KA[p]];
        if (!(i & 15u)) BREATH(); if (behind & i) continue;
        const u32 w_ = FIG[i], az = w_ & 255u, kd = kind[w_ >> 8 & 31u]; const i8 *const l_ = &lo[(w_ >> 6 & 3u) * 3];      /* (a word for each: art/far.py four_bytes) */
        face = pf[p][az]; g = kd & 7; if (face < (g == 3 || g == 4 ? -4000 : g > 5 ? -26000 : -900)) continue;
        x = l_[0] + (i32)(w_ >> 20 & 63u); y = l_[1] + (i32)(w_ >> 13 & 127u); z = l_[2] + (i32)(w_ >> 26); b = (i32)(kd >> 3); m = pt[p].m; r = h32(i);
        if (p == P_HEAD && (g == 3 || g == 4) && y > -44) x += (y + 44) * hs.a >> 11;      /* (the ends of her hair) */
        X = (((m[0] * x + m[1] * y + m[2] * z) >> 10) + pt[p].o[0]) >> 4; Y = (((m[3] * x + m[4] * y + m[5] * z) >> 10) + pt[p].o[1]) >> 4; Z = (((m[6] * x + m[7] * y + m[8] * z) >> 10) + pt[p].o[2]) >> 4;
        if (p >= P_UL && g == 6) { const u32 o = ou_[p - P_UL][az]; b = b * (i32)o >> 5; if (o > 40u) g = 7; }      /* the arms are told from the coat by their outer edge */
        else if (g == 2) b = b * (40000 - face) >> 14; else if (g == 5) b = b * (44000 - over(face, 1u)) >> 15; else if (g > 5) b = b * (46000 - (face < 0 ? -face : face)) >> 15; else if (g >= 3) b = b * (13000 + (32767 - face) * 3 / 5) >> 15; 
        { const i32 l = pl_[p][az]; b = by_112(b * (26 + l)); warm = l > 100 + (i32)(r >> 8 & 31u); }      /* the sign's light on her right, as we see it; the other side falls away into blue */
        if (behind) b += b >> 2;
        if (b <= 0) continue;
        if (F.scat) { i32 s = F.scat, a = (i32)(r & 255u) - 128, c = (i32)(r >> 8 & 255u) - 128, w = (i32)(r >> 16 & 255u); if (w * 256 < z14) { X += a * s >> 14; Y += (c * s >> 14) - (s * w >> 17); } }
        { const i32 zf = ZOOM * (330 + Z); sx = G.ox + by_84480(X * zf + G.fx); sy = G.oy + by_84480(Y * zf); }
        if ((u32)sy < 240u) sx += line_[sy] >> 2;      /* (a line of her is out of place now and then) */
        if (S.wob) sx += sinq((u32)sy * 50000000u + F.t * 90000000u) * S.wob >> 15;
        if (F.glitch && (u32)(sy - F.gy) < 22u) sx += F.glitch;
        if (F.rip) { i32 d = sy - F.ripy; if (d > -13 && d < 13) { i32 w = 13 - (d < 0 ? -d : d); sx += (((i + (u32)sy) & 1 ? w : -w) * F.rip) >> 11; b += w * F.rip >> 11; } }
        if (sx < 1 || sx > 238 || sy < 1 || sy > 238) continue;
        if (front(sx, sy)) continue;
        const i32 li = pm_[p][az] * my_[sy] >> 8; b = b * (112 + li) >> 7; mint = !warm && li > 64 + (i32)(r >> 13 & 63u);
        if ((((r >> 24) + tt) & 255u) < 10u + F.bell) b += 3;
        if (b <= 0) continue; if ((line_[sy] & 3u) == 2) b += 3; else if (line_[sy] & 1u) b = b * (g > 1 ? 4 : 5) >> 3;
        if (nl >= h->room) break; Z = clampi(over(Z, 1u), -126, 127); { const u32 o = h->at + nl++; pp[o].x = (u8)sx; pp[o].y = (u8)sy; pp[o].z = (i8)Z; pp[o].next = (u16)(mint << 15); pp[o].c = (u8)(warm << 7 | (u32)g << 4 | (u32)clampi(b, 1, 15)); }
        if ((u32)(sx - G.gx) >= 40u * CS || (u32)(sy - G.gy) >= (u32)(GR * CS)) mark(sx - 1, sy - 1, sx + 1, sy + 4);
        else if (g > 5) { const u32 c = (((u32)(sy - G.gy) >> 2) * 40u + ((u32)(sx - G.gx) >> 2)); if (!h->cell[c]) h->cell[c] = (u8)(3u << 6 | (u32)clampi((p >= P_UL ? 9 : 6) + b / 3, 1, 30)); }      /* the coat: a breath of its colour, and one sees through it */
        else { const u32 c = (((u32)(sy - G.gy) >> 2) * 40u + ((u32)(sx - G.gx) >> 2)); if (Z > h->zg[c] || h->cell[c] > 191u) { h->zg[c] = (i8)Z; { const i32 e = g == 2 || g == 5 ? 12 + (Y > 50 ? 5 : 0) + ((32767 - face) * 5 >> 15) + (pl_[p][az] - 40) / 10 - 3 + (talk_ >> 6) + (li >> 4) : g >= 3 ? 5 + b * 3 / 4 : ((9 + (face * 16 >> 15)) * pl_[p][az] >> 6) * (g ? 3 : 4) / 4 + (li >> 5); h->cell[c] = (u8)((g < 2 ? 1 : g == 3 || g == 4 ? 2 : 0) << 6 | (u32)clampi(e, 1, 30)); } } }
    }
    h->n = nl;
}
static __attribute__((noinline)) void figure(void)
{
    static i8 zg1[40 * GR]; static u8 cell1[40 * GR]; static half_t h[2]; u32 i, n, k;
    place(); other_light(); for (i = 0; i < 240; i++) line_[i] = (u8)(((i + (F.t >> 1)) % 46u < 3u ? 2 : i & 1u) | (h32((i >> 2) * 131u + (F.t >> 2) * 97u) % 89u ? 0u : 3u << 2));
    for (i = 0; i < 15; i++) bhead[i] = NONE_;
    h[0] = (half_t){zg, cell, 0, FAR_LIVE, 0, FAR_CUT, 0, FAR_HALF, 0}; h[1] = (half_t){zg1, cell1, FAR_LIVE, FAR_LIVE2, FAR_CUT, FAR_PARTS, FAR_HALF, FIG_N, 0};
    if (JOB_RUN(some_points, &h[1])) { some_points(&h[0]); if (JOB_WAIT()) some_points(&h[1]); } else { some_points(&h[0]); some_points(&h[1]); }
    for (i = 0; i < 40 * GR; i++) if (zg1[i] > zg[i]) zg[i] = zg1[i], cell[i] = cell1[i]; else if (!cell[i]) cell[i] = cell1[i];
    {   i32 y; const i32 y1 = clampi((pt[P_HEAD].o[1] >> 4) * ZOOM / 256 + G.oy - G.gy + 20, 0, GR * CS - 1) / CS;      /* her head is whole: where there happened to be no strand, there is hair all the same */
        for (y = 0; y < y1; y++) { i32 last = -9; for (i = 0; i < 40; i++) { const u32 o = (u32)(y * 40) + i, h_ = cell[o] >> 6; if (cell[o] && (h_ == 1 || h_ == 2)) { const i32 gap = (i32)i - last; if (gap > 1 && gap < 7) for (n = 1; n < (u32)gap; n++) if (zg[o - n] == -127) zg[o - n] = zg[o] < zg[o - gap] ? zg[o] : zg[o - gap], cell[o - n] = 2 << 6 | 5; last = (i32)i; } } }
    }
    npts = 0;
    for (k = 0; k < 2; k++) for (n = 0; n < h[k].n && n < h[k].room; n++) {      /* (the bounds: some FM-1s' second core misreads now and then) */
        i32 sx, sy; i = k * FAR_LIVE + n; sx = pp[i].x; sy = pp[i].y; if (sy > 239) continue;
        if ((u32)(sx - G.gx) < 40u * CS && (u32)(sy - G.gy) < (u32)(GR * CS) && pp[i].z < zg[((sy - G.gy) / CS) * 40 + (sx - G.gx) / CS] - 7) continue;
        pp[i].next = (u16)((pp[i].next & 0x8000u) | bhead[sy / TH]); bhead[sy / TH] = (u16)i; npts++;
    }
    shade();
}
static void eyes_at(void)
{
    i32 s; const i32 *m = pt[P_HEAD].m, *o = pt[P_HEAD].o;
    for (s = -1; s <= 1; s += 2) {
        const i32 k = s > 0, x = s * EYE_X, y = EYE_Y, z = EYE_Z, X = ((m[0] * x + m[1] * y + m[2] * z) >> 6) + o[0] * 16, Y = ((m[3] * x + m[4] * y + m[5] * z) >> 6) + o[1] * 16, Z = (((m[6] * x + m[7] * y + m[8] * z) >> 10) + o[2]) >> 4;      /* (1/256 of a unit) */
        ey[k].on = 0; if (pf[P_HEAD][s > 0 ? 18 : 238] < 9000 || F.scat > 20000) continue;
        ey[k].on = 1; ey[k].s = (i8)s; ey[k].w = 1; ey[k].sx = (i16)(G.ox + (X / 16 * ZOOM / 16 * (330 + Z) / 330 + 128) / 256); ey[k].sy = (i16)(G.oy + (Y / 16 * ZOOM / 16 * (330 + Z) / 330 + 128) / 256);
        mark(ey[k].sx - 4, ey[k].sy - 2, ey[k].sx + 4, ey[k].sy + 2);
    }
}
