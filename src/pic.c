/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* COLD NEON's picture: we stand on a walkway, one level of many in a city; she is a projection in it, drawn in points of light.
 * No picture buffer: sixteen rows at a time are put together, cut into tiles of 16 x 16, and only the tiles that changed go to the screen
 * (it takes 12 million bits a second and no more). A tile that nothing is on, now or in the picture before, isn't even put together (touch[]).
 * What the music does is in the figure: the chords are the warmth of her light, the hall is the glow of the hair, DRIFT scatters her, and when
 * a key is down she turns to whoever plays and looks up.
 * On the FM-1 the sound comes in between, anywhere in here, and moves everything on (box.c). So a picture starts with a copy of what it
 * needs of the music and the lettering (picture_of), and M, S, lab, ui, own and oh in this file and in over.c are that copy. The rest of it (drawn) the FM-1's second core does by itself,
 * while the first one makes the sound (fm1/main.c). */
#ifndef SND_OFF
#define SND_OFF() 0u                     /* the FM-1's: no sound in between (a few microseconds) */
#define SND_ON(f) (void)(f)
#endif
#ifndef LOW_RAM
#define LOW_RAM                          /* the FM-1's: a piece of memory below the rest, for what only the picture uses (fm1/app.ld) */
#endif
#ifndef BREATH
#define BREATH() (void)0                 /* a place where the picture can wait a moment, while the sound is short of time (fm1/main.c) */
#endif
#ifndef LAP
#define LAP(i) (void)0                    /* a stopwatch between the parts of a picture (fm1/main.c, the letter w) */
#endif
static u32 pic_dt = 16, steps = 1, part_;        /* how long ago the last picture was, in sixteenths of 50 ms (fm1/main.c, web/aft_web.c say so); and in whole ones: what is counted, is counted that often.
                                          * So when there is much to do there are fewer pictures, and not a slower night */
static __typeof__(M) Mp; static __typeof__(S) Sp; static __typeof__(lab) labp; static __typeof__(ui) uip; static __typeof__(own) ownp; static __typeof__(oh) ohp;
static u32 behind;                       /* a page with a drawing stands before her: half of her points, and she is drawn in every other picture. It is most of the work, and one can't tell */
static void picture_of(void)             /* what is counted in pictures is counted here */
{
    static u32 left; u32 f, k; left += pic_dt; steps = left >> 4; left &= 15u; if (steps > 6) steps = 6; part_ = left;      /* (none at all if the last picture was less than 50 ms ago; and what is left over, sixteenths of a step: whoever moves is drawn where she is by then) */
    f = SND_OFF();
    for (k = 0; k < steps; k++) if (lab.t > 0) lab.t--;
    Mp = M; Sp = S; labp = lab; uip = ui; ownp = own; ohp = oh;
    SND_ON(f);
}
#define M Mp
#define S Sp
#define lab labp
#define ui uip
#define own ownp
#define oh ohp
#define PTS FIG_N
#define TH 16
enum { ZOOM = FIGV == 5 ? 176 : FIGV == 4 ? 146 : FIGV ? 136 : 164, OY = FIGV == 5 ? 116 : FIGV == 4 ? 83 : FIGV ? 78 : 95, OX = 118, CS = 4, GX = 38, GR = FIGV == 5 ? 56 : 40, GU = FIGV == 5 ? 100 : 84 };                           /* how large she is, where; the depth cells: how large, where they begin */
static u16 band[240 * TH] __attribute__((aligned(32))); static LOW_RAM u16 cpal[8][4][128]; static u32 thash[225];
static u8 lm[16][16]; static i32 glows;                                    /* GLOW: her light on the city, 0..112, at the tiles' corners; and how much of it there is */
static u8 touch[225], was_[225];          /* the tiles something is on */
static u8 her_[225], oth_[225]; static const u8 *trow = touch, *told = was_;      /* those she is on, and those all the rest was on; and the row of them that is being drawn */
#define ON(x) (trow[(x) >> 4] | told[(x) >> 4])
static LOW_RAM u8 mask[41 * (GR + 1)];                 /* where she stands in the light of the city, softly: 0..28 of 32 is gone */
#if FIGV == 5
#define FAR_CUT 1                        /* the head is one half, the rest the other */
#define FAR_HALF FAR_AT[FAR_CUT]
enum { FAR_LIVE = 1536, FAR_LIVE2 = 3392 };      /* of each half's points, those that can be in view at once: there is room for all, whichever way she turns (test/live.c) */
static struct { u8 x, y; i8 z; u8 c; u16 next; } pp[FAR_LIVE + FAR_LIVE2];
#else
static struct { u8 x, y; i8 z; u8 c; u16 next; } pp[PTS]; static u16 live[PTS];
#endif
enum { HUES = FIGV == 5 ? 4 : 2 };
static LOW_RAM u8 hue[HUES][41 * (GR + 1)]; static u8 cell[40 * GR], some[40 * GR]; static u32 tint[4][32];         /* a projection is filled with light: hair and face, how much of each; the colours, spread */
static u16 bhead[15];
#define NONE_ (FIGV == 5 ? 0x7FFFu : 0xFFFFu)      /* (in figure 5 the top bit of a point's next is a colour) */
static i8 zg[40 * GR];
static struct { i32 yaw, hyaw, pitch, look, lid, blink, scat, warm, hair, idle; u32 t, tq, tm, n, ht, due; u8 lite, busy, shown, glitch; i32 gy; i32 rip, ripy, undo, hitw; u32 bell; u8 chw; i32 talk; } F;
static struct { i32 oy, gy, ox, gx, fx; } G = {0, 0, OX, GX, 0};                                           /* she floats: how high she is, and the depth cells with her */
static u32 sent, tiles, made, npts;       /* bytes to the screen this frame; tiles sent; tiles put together; points drawn */
static i32 lab_sp(void) { return lab.s[15] ? 1 : 2; }      /* a long one is set closer */
static u32 h32(u32 x) { x *= 0x9E3779B1u; x ^= x >> 15; x *= 0x85EBCA77u; return x ^ x >> 13; }
/* a pixel spread out, so that its three parts are added or dimmed at once */
#define SPREAD 0x07E0F81Fu
HOT u32 ex565(u32 c) { return (c | c << 16) & SPREAD; }
HOT u16 addx(u32 p, u32 cx) { u32 s = ex565(p) + cx, o = s & 0x08010020u; if (o) s |= (o - (o >> 5)) | (o >> 6 & 0x00200000u); s &= SPREAD; return (u16)(s | s >> 16); }       /* light on light */
HOT u16 add565(u16 p, u32 c) { return addx(p, ex565(c)); }
static u32 rgb(i32 r, i32 g, i32 b) { r = clampi(r, 0, 255); g = clampi(g, 0, 255); b = clampi(b, 0, 255); return (u32)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3); }
HOT u32 dim565(u32 c, u32 a) { c = ex565(c) * a >> 5 & SPREAD; return (c | c >> 16) & 0xFFFFu; }      /* a: 0..32 */
static u32 lut[FIGV == 5 ? 24 : 6][16];                   /* spread */
static u32 pdice = 1; static u32 prn(u32 n) { pdice ^= pdice << 13; pdice ^= pdice >> 17; pdice ^= pdice << 5; return (u32)(((uint64_t)pdice * n) >> 32); }      /* (its own dice: the music's are the music's) */
static u32 cwas = 0xFFFFFFFFu, gwas = 0xFFFFFFFFu;
static u8 city_[240 * 240] __attribute__((aligned(4))), cityn_[15];      /* the city's picture: it is kept packed (LZ4), and unpacked once, a band at a time, when it is first needed */
static __attribute__((noinline)) void unlz4(const u8 *s, const u8 *e, u8 *d)
{
    while (s < e) {
        u32 t = *s++, n = t >> 4, b; const u8 *m;
        if (n == 15) do { b = *s++; n += b; } while (b == 255);
        while (n--) *d++ = *s++;
        if (s >= e) break;
        m = d - (s[0] | (u32)s[1] << 8); s += 2; n = t & 15u;
        if (n == 15) do { b = *s++; n += b; } while (b == 255);
        for (n += 4; n--;) *d++ = *m++;
    }
}
static const u8 *cband(u32 b)
{
    u8 *d = &city_[b * 240 * TH]; if (!cityn_[b]) { unlz4(CATWALK_Z + CATWALK_ZO[b], CATWALK_Z + CATWALK_ZO[b + 1], d); cityn_[b] = 1; }
    return d;
}
static u16 edge_[240];                       /* (the first: is it known?) see edges() */
static inline u32 front(i32 x, i32 y) { return (u32)x < 240u && (u32)y < 240u && city_[y * 240 + x] > 63u; }     /* something stands there, nearer than she is: the colours from 64 on are only for that (art/gen.py). All of the city has to be unpacked (drawn) */
static void mark(i32 x0, i32 y0, i32 x1, i32 y1)
{
    i32 x, y; if (x1 < 0 || y1 < 0 || x0 > 239 || y0 > 239) return;
    x0 = x0 < 0 ? 0 : x0 >> 4; y0 = y0 < 0 ? 0 : y0 >> 4; x1 = x1 > 239 ? 14 : x1 >> 4; y1 = y1 > 239 ? 14 : y1 >> 4;
    for (y = y0; y <= y1; y++) for (x = x0; x <= x1; x++) touch[y * 15 + x] = 1;
}
static i32 Pq = 8;                       /* the city's power, in steps: 8 all of it, 6, 4, 2, 0 (each step is the whole screen) */
/* the sign is the battery: red from the bottom up as far as that is full, all of it when it is, or when nobody knows. At the very end of the night it goes out */
#define SG_T 40
#define SG_B 119
static i32 sign_out(void) { const i32 b = bat_; return S.slg > 5 || S.bye > 1 ? SG_B : b < 0 || b >= 99 ? SG_T : SG_B - clampi(b * (SG_B - SG_T) / 100, 5, SG_B - SG_T); }      /* the first row that is lit */
static i32 born = -1;                    /* when the city began (logo) */
/* the start: the logo, the city with the title, a moment of only the city, then the main page, softly. Somebody who plays or turns something does not wait for it: the title goes at once. (Up to 0.35 the page counted from power-on and the title from the end of the logo: they were on top of each other for four seconds) */
#define TTL_ (CTL * 62 / 10)               /* the title is gone by itself */
static i32 ttl_cut = -1, tx_ = 32, txt_ = 32;      /* when a hand sent it away; how bright what is written is now, and the main page as it comes */
static i32 ttl_at(i32 age) { return clampi(age < CTL * 48 / 10 ? (age - CTL * 8 / 10) * 32 / (CTL * 3 / 2) : (TTL_ - age) * 32 / (CTL * 14 / 10), 0, 32); }
static i32 ttl_is(i32 age) { return ttl_cut < 0 ? ttl_at(age) : clampi(ttl_at(ttl_cut) * (CTL / 3 - (age - ttl_cut)) / (CTL / 3), 0, 32); }
static i32 page_in(void) { return born < 0 ? -1 : M.age - born - (ttl_cut < 0 ? TTL_ : ttl_cut + CTL / 3) - CTL / 2; }      /* how long the main page may be there; less than 0: not yet */
static inline u32 sign_px(u32 c) { const u8 *const v = &CATWALK_PAL[c * 3]; return v[0] > v[1] + 34 ? rgb(v[0] * 262 >> 8, v[1] * 262 >> 8, v[2] * 262 >> 8) : 0; }      /* the red of the sign, as it is in the picture */
static struct { i16 row, a, b, by; } tear[2]; static u32 ntear;
static u32 spl_[32]; static i32 spq = -1;      /* her light on the edge of the viaduct she stands behind: 32 steps; how strong */
static void luts(u32 her)
{
    #if FIGV == 5
    enum { NG_ = 16 }; static const i16 C[NG_][3] =      /* face, skin, suit, hair, its edge, seams, coat, its edges: as they are, and in the sign's light. Nothing in her is a colour of skin or cloth */
#if HUE == 1                             /* one light: all of her is the same blue; only the sign is on her */
        {{150, 200, 255}, {110, 170, 250}, {14, 92, 210}, {10, 52, 210}, {34, 130, 255}, {30, 150, 255}, {10, 50, 170}, {24, 110, 250}, {255, 170, 150}, {240, 80, 60}, {190, 22, 26}, {180, 14, 34}, {255, 48, 36}, {255, 52, 34}, {190, 16, 20}, {255, 40, 26}};
    static const u8 TN[4][3] = {{10, 84, 214}, {80, 132, 240}, {4, 30, 190}, {6, 50, 176}}, SPL[3] = {24, 110, 200};
#elif HUE == 2                           /* violet, a coat of deep blue, and the sign turns to rose on her */
        {{206, 166, 255}, {172, 120, 255}, {104, 34, 236}, {50, 22, 214}, {112, 70, 255}, {144, 78, 255}, {16, 44, 200}, {44, 84, 255}, {255, 176, 190}, {250, 90, 130}, {240, 24, 130}, {190, 14, 130}, {255, 44, 150}, {255, 56, 160}, {200, 20, 90}, {255, 48, 110}};
    static const u8 TN[4][3] = {{88, 14, 176}, {158, 90, 224}, {34, 8, 168}, {8, 26, 170}}, SPL[3] = {92, 60, 214};
#else                                    /* a suit of ice, a coat of magenta one sees through */
        {{170, 180, 255}, {146, 150, 255}, {20, 104, 236}, {22, 36, 232}, {50, 116, 255}, {44, 146, 255}, {150, 14, 190}, {200, 30, 230}, {255, 180, 196}, {250, 96, 130}, {150, 50, 220}, {150, 24, 210}, {255, 60, 170}, {255, 66, 150}, {250, 10, 110}, {255, 36, 110}};
    static const u8 TN[4][3] = {{12, 62, 184}, {120, 110, 236}, {8, 14, 190}, {168, 6, 150}}, SPL[3] = {36, 104, 210};
#endif
    const u32 sg_ = S.slg < 6 && S.bye < 2 && (S.sign <= 0 || sign_lit(S.sign));      /* (when the sign goes out, so does its light on her) */
#else
    enum { NG_ = 6 }; static const i16 C[NG_][3] = {{255, 190, 140}, {230, 170, 130}, {60, 190, 220}, {80, 110, 255}, {150, 190, 255}, {0, 0, 0}};
#endif
    i32 g, k, w[8], f = S.flash >> 7 & ~3, m = 262 + (S.arc >> 11); const i32 hz = S.hall >> 10 > S.fog ? S.hall >> 10 : S.fog; const u32 key = (u32)hz << 26 | (u32)(f >> 2) << 16 | (u32)m << 4 | (u32)Pq; const u8 *pal = CATWALK_PAL; const i32 dw = S.dawn >> 10;
    if (her) {
    k = S.glow >> 9; w[0] = 180 + F.warm * 130 / 256 + k + F.talk / 2; w[1] = FIGV == 5 ? w[0] / 2 : w[0] - 20; w[2] = 190 + F.warm / 4 + S.flash / 220 + k; w[3] = 230 + F.hair * 150 / 256 + k; w[4] = 270 + F.hair * 200 / 256 + k; w[5] = w[2] + 20; w[6] = w[2] - 10; w[7] = w[2] + 40; if (FIGV == 5) { const u32 n = h32(F.t >> 1) & 63u; const i32 fl = n == 0 ? 225 : n < 4 ? 240 : 256; for (g = 0; g < 8; g++) w[g] = w[g] * fl >> 8; }      /* (a projection flickers; by less than anybody could call a flash) */ for (g = 0; g < (NG_ > 8 ? 8 : NG_); g++) w[g] = (w[g] * Pq >> 3) * (128 - (S.dawn >> 10)) >> 7;      /* (by day there is less of her) */
    for (g = 0; g < NG_; g++) for (k = 0; k < 16; k++) { i32 a = k * (k + 9) * w[g & 7] / 300; const i16 *c = C[FIGV == 5 && !sg_ ? g & 7 : g]; if (FIGV == 5 && (g & 7) > 1 && a > 256) a = 256; lut[g][k] = ex565(rgb(c[0] * a >> 8, c[1] * a >> 8, c[2] * a >> 8)); }
#if FIGV == 5
    for (g = 0; g < 8; g++) for (k = 0; k < 16; k++) { i32 a = k * (k + 9) * w[g] / 300; const i16 *c = C[g]; a = a > 256 ? 256 : a; lut[16 + g][k] = ex565(rgb((c[0] + 90) * a >> 9, (c[1] + 255) * a >> 9, (c[2] + 205) * a >> 9)); }      /* in the other light: paler, a little of the sea in it */
#endif
    for (k = 0; k < 32; k++) { i32 a = k * (150 + (S.glow >> 9) + F.hair * 90 / 256 + S.flash / 200) / 31, e = k * (112 + (S.glow >> 9) + F.warm * 110 / 256 + F.look / 5 + clampi(S.leadl >> 9, 0, 56) + F.talk / 2) / 31; a = a * Pq >> 3; e = e * Pq >> 3; tint[0][k] = ex565(FIGV == 5 ? rgb(a * TN[0][0] >> 8, a * TN[0][1] >> 8, a * TN[0][2] >> 8) : rgb(a * 34 >> 8, a * 78 >> 8, a)); tint[2][k] = ex565(rgb(a * TN[2][0] >> 8, a * TN[2][1] >> 8, a * TN[2][2] >> 8)); tint[3][k] = ex565(rgb(a * TN[3][0] >> 8, a * TN[3][1] >> 8, a * TN[3][2] >> 8)); tint[1][k] = ex565(FIGV == 5 ? rgb(e * TN[1][0] >> 8, e * TN[1][1] >> 8, e * TN[1][2] >> 8) : rgb(e, e * 120 >> 8, e * 128 >> 8)); }
    }
#if FIGV == 5
    if (her) { i32 q = clampi((150 + F.warm / 3 + (S.glow >> 9)) >> 4, 0, 20) * Pq; if ((q | G.ox << 16) != spq) { spq = q | G.ox << 16; for (k = 0; k < 32; k++) { const i32 a = k * q / 5; spl_[k] = ex565(rgb(SPL[0] * a >> 8, SPL[1] * a >> 8, SPL[2] * a >> 8)); } mark(70, 138, 166, 148); } }
#endif
    {   static i32 br; i32 x, y, e; u32 gk; const i32 gl = S.glow >> 8, R = 158, cy = OY + 2;
        if (F.warm - br > 44 || br - F.warm > 44) br = F.warm;             /* it breathes with the chords, in steps: every step is the whole screen */
        glows = (gl * (96 + br / 4) >> 7) * Pq >> 3; gk = (u32)glows | (u32)dw << 8 | (u32)(S.lie >> 4) << 16;
        if (key == cwas && gk == gwas) return;
        if (glows && !lm[5][7]) for (y = 0; y < 16; y++) for (x = 0; x < 16; x++) { i32 dx = x * 16 - 118, dy = (y * 16 - cy) * 9 / 8, d2 = dx * dx + dy * dy; for (e = 0; e * e < d2; e++) ; e = clampi(R + 24 - e, 0, R); lm[y][x] = (u8)(112 * e / R * e / R); }
        gwas = gk;
    }
    cwas = key; for (k = 0; k < 225; k++) touch[k] = 1;
    for (i32 lv = 0; lv < (glows ? 8 : 1); lv++) for (g = 0; g < 4; g++) for (k = 0; k < 128; k++) {                   /* four of each, a quarter of a step apart, laid like a woven cloth: the sky has no edges */
        static const u8 D[4] = {0, 4, 6, 2}, HZ[3] = {60, 116, 126}; i32 q = D[g], c, a = k > 63 ? hz * 5 : hz * 14, v[3];      /* (HALL: the further it goes, the more air there is between; what is near keeps its colour) */
        for (c = 0; c < 3; c++) { v[c] = pal[k * 3 + c]; if (a) v[c] += (HZ[c] - v[c]) * a >> 10; if (dw) { static const u8 LO[3] = {76, 66, 112}, HI_[3] = {255, 176, 150}; const i32 l_ = (pal[k * 3] + pal[k * 3 + 1] * 2 + pal[k * 3 + 2]) >> 2, t_ = LO[c] + (HI_[c] - LO[c]) * clampi(l_, 0, 160) / 160; v[c] += (t_ - v[c]) * dw * (k > 63 ? 4 : 20) >> 10; } if (Pq < 8) { static const u8 N_[3] = {20, 30, 38}; const i32 d = (v[c] > 40 ? 27 : v[c] * 2 / 3) * N_[c] / 32 + (v[c] > 40 ? (v[c] - 40) / 11 : 0); v[c] = d + ((v[c] - d) * Pq >> 3); } }      /* (what shone goes out; what was dark stays as it was, nearly) */
        {   const i32 a = lv * glows, near_ = k > 63, mm = m + (a * 5 >> (near_ ? 6 : 5)), b = near_ ? a / 2 : a;      /* what she shines on gets brighter; the air between shows her colour */
            cpal[lv][g][k] = (u16)rgb((v[0] * mm >> 8) + b * 9 / 512 + (near_ ? f * 7 : f * (34 + v[0] / 3)) / 256 + q, (v[1] * mm >> 8) + b * 14 / 512 + (near_ ? f * 9 : f * (44 + v[1] / 3)) / 256 + q / 2, (v[2] * mm >> 8) + b * 27 / 512 + (near_ ? f * 13 : f * (60 + v[2] / 4)) / 256 + q); }
    }
}
#ifndef JOB_RUN                          /* the FM-1's second core: takes a job, or doesn't (0: do it yourself); is it done (not 0: it is given up, do it yourself) */
#define JOB_RUN(fn, arg) ((fn)(arg), 1)
#define JOB_WAIT() 0
#endif
typedef struct { i32 from, to; } rows_t;
static u8 sh_m[5], sh_a[FIGV == 5 ? 253 : 509];             /* what a corner is, for each sum there can be: worked out once a picture, and not nine thousand times */
#if FIGV == 5
static i32 talk_;                        /* 0..256: how near she is to the man on the walkway, bent down (far.c) */
static i32 man_ = 8 << 8;                /* how far along the walkway he is */
#endif
static void shade_rows(void *arg)        /* rows of corners; two of these can go at once: each writes its own */
{
    const rows_t *const r = (const rows_t *)arg; i32 x, y, i, j;
    for (y = r->from; y < r->to; y++) for (x = 0; x < 41; x++) {
        if (!x) BREATH();
        const i32 o = y * 41 + x; i32 s = 0, a[4] = {0, 0, 0, 0};
        if (FIGV == 5 && x && y && x < 40 && y < GR) { const u8 *c = &cell[y * 40 + x]; if (!(c[0] | c[-1] | c[-40] | c[-41])) { mask[o] = hue[0][o] = hue[1][o] = hue[2 % HUES][o] = hue[HUES - 1][o] = 0; continue; } }      /* (most of it: nobody there) */
        for (j = -1; j <= 0; j++) for (i = -1; i <= 0; i++) { i32 u = x + i, b = y + j; if (b < GR && (u32)u < 40u && b >= 0 && zg[b * 40 + u] > -127) s++; }
        mask[o] = sh_m[s];
        /* the light in the four cells round this corner */
        for (j = -1; j <= 0; j++) for (i = -1; i <= 0; i++) { u32 c = (u32)(x + i) < 40u && (u32)(y + j) < (u32)GR ? cell[(y + j) * 40 + x + i] : 0; if (c) a[FIGV == 5 ? c >> 6 : c >> 7] += FIGV == 5 ? c & 63 : c & 127; }
        hue[0][o] = sh_a[a[0]]; hue[1][o] = sh_a[a[1]]; if (HUES > 2) hue[2 % HUES][o] = sh_a[a[2]], hue[HUES - 1][o] = sh_a[a[3]];
    }
}
static void shade(void)                  /* the depth cells, blurred: how much of the city she hides (a projection: a third of that) */
{
    static rows_t up_ = {0, GR / 2 - 2}, low = {GR / 2 - 2, GR + 1}; i32 x, y;
    const i32 all = clampi(14000 - F.scat, 0, 14000), hid = (all * Pq >> 3) * (FIGV == 5 ? 24 + talk_ / 14 : FIGV ? 48 : 32) / 64;      /* (bent down to him she is before the sign: it mustn't shine through her face) */
    for (x = 0; x < 5; x++) sh_m[x] = (u8)(x * 7 * hid / 14000); for (x = 0; x < (i32)sizeof sh_a; x++) sh_a[x] = (u8)(x * all / 56000);
    if (JOB_RUN(shade_rows, &low)) { shade_rows(&up_); if (JOB_WAIT()) shade_rows(&low); } else { shade_rows(&up_); shade_rows(&low); }
    for (y = 0; y < GR; y++) for (x = 0; x < 40; x++) { const u32 i_ = (u32)(y * 41 + x); u32 b_; const u8 *q = &mask[i_]; b_ = (q[0] | q[1] | q[41] | q[42]) != 0; q = &hue[0][i_]; b_ |= (u32)((q[0] | q[1] | q[41] | q[42]) != 0) << 1; q = &hue[1][i_]; b_ |= (u32)((q[0] | q[1] | q[41] | q[42]) != 0) << 2; if (HUES > 2) { q = &hue[2 % HUES][i_]; b_ |= (u32)((q[0] | q[1] | q[41] | q[42]) != 0) << 3; q = &hue[HUES - 1][i_]; b_ |= (u32)((q[0] | q[1] | q[41] | q[42]) != 0) << 4; } some[y * 40 + x] = (u8)b_; }      /* is there anything in it: hidden, hair, face */
    for (y = 0; y < GR; y++) for (x = 0; x < 40; x++) if (zg[y * 40 + x] > -127 || cell[y * 40 + x]) mark(G.gx + (x - 1) * CS, G.gy + (y - 1) * CS, G.gx + (x + 2) * CS, G.gy + (y + 2) * CS + 4);
}
HOT i32 by5(i32 v) { return v < 0 ? -(i32)(((u32)-v >> 14) * 205u >> 10) : (i32)(((u32)v >> 14) * 205u >> 10); }      /* / (320 * 256), exactly, for all that can be */
static i32 follow(i32 v, i32 to, i32 k) { i32 d = (to - v) / k; return d ? v + d : to; }
static i16 slit[256];                    /* a light from one side: how much of it is on what looks that way, 128 is all */
static inline i32 side(i32 az) { return slit[(u8)az]; }
#if FIGV == 3
static i32 hint(i32 x, i32 y) { const i32 a = (x + 40) >> 2, b = (y - HINT_Y) >> 2; return (u32)a < 20u && (u32)b < 26u ? HINT[b * 20 + a] : 32; }      /* a feature is only hinted at: how much light gets there, of 32 (art/gen.py) */
#else
#define hint(x, y) 32
#endif
#if FIGV == 5
static struct { i32 k, x, y; } go_;      /* what passes, and where */
#define RAIL(x) (142 + ((x) - 112) / 19)      /* the viaduct's edge (art/city.py) */
static inline u32 train(i32 x, i32 y) { return go_.k == 1 && (u32)(RAIL(x) - 1 - y) < 9u && (u32)(x - go_.x + 93) < 186u; }      /* it passes before her */
static struct { i16 sx, sy; i8 w, s, on; } ey[2];
#include "far.c"
#else
#define her_at() 0
enum { gone_ = 0 };
static __attribute__((noinline)) void figure(void)
{
    u32 i, n, nl = 0, tt = F.t * 9u; i32 cb, sb, ch, sh, cp = F.pitch /* Q8, a small angle */, z14 = F.scat * 3; static i16 fh[256], fb_[256]; static u8 line[240];
    cb = sinq((u32)F.yaw + 0x40000000u) >> 1; sb = sinq((u32)F.yaw) >> 1;
    ch = sinq((u32)(F.yaw + F.hyaw) + 0x40000000u) >> 1; sh = sinq((u32)(F.yaw + F.hyaw)) >> 1;
    for (i = 0; i < 256; i++) { fh[i] = (i16)sinq((i << 24) + (u32)(F.yaw + F.hyaw) + 0x40000000u); fb_[i] = (i16)sinq((i << 24) + (u32)F.yaw + 0x40000000u); }
    const i32 breath = (sinq(F.t * 48000000u) >> 8) * 3 / 128 / (FIGV == 4 ? 2 : 1);
    if (FIGV == 3) for (i = 0; i < 256; i++) slit[i] = (i16)clampi(34 + (sinq((i << 24) + (u32)(F.yaw + F.hyaw) + 0x40000000u - 0x2C000000u) * 120 >> 15), 26, 150);      /* (the sign is on the right) */
    for (i = 0; i < 240; i++) line[i] = (i + (F.t >> 1)) % 46u < 3u ? 2 : i & 1u;
    for (i = 0; i < 15; i++) bhead[i] = 0xFFFF;
    for (i = 0; i < sizeof zg; i++) zg[i] = -127, cell[i] = 0;
    for (i = 0; i < PTS; i++) {
        const i8 *q = &FIG[i * 5]; i32 g = q[4] & 7, x, y, z, X, Z, sx, sy, b, face = g == 1 || g == 2 ? fb_[(u8)q[3]] : fh[(u8)q[3]]; u32 r;
        if (face < (g == 3 || g == 4 ? -3000 : 0)) continue;       /* it looks away: nothing else has to be known of it */
        x = q[0]; y = q[1]; z = q[2]; b = (u8)q[4] >> 3;
        if (g != 2 && g != 1) {                                     /* the head and the hair turn further, and nod about the neck */
            i32 yy = y - NECK, zz = z;                                /* (longer hair stays on the shoulders) */
            if (g < 3 || y < NECK) { y += zz * cp >> 8; z -= yy * cp >> 8; }
            X = (x * ch + z * sh) >> 14; Z = (z * ch - x * sh) >> 14;
        } else { X = (x * cb + z * sb) >> 14; Z = (z * cb - x * sb) >> 14; }
        if (FIGV && g == 2 && y < NECK + 90) y -= breath;                    /* the shoulders go up and down a little: she breathes */
        if (g == 2) b = FIGV ? b * (38000 - face) >> (FIGV == 4 ? 14 : 13) : b * (32767 - face * 5 / 8) >> 14; else if (g == 1) b = FIGV == 3 ? b * side(q[3]) >> 7 : b; else if (g == 0 && FIGV == 3) b = b * side(q[3]) >> 7; if (g >= 3) b = b * (FIGV == 4 ? 5000 + (32767 - face) * 3 / 8 : FIGV ? 8000 + (32767 - face) * 5 / 8 : 18000 + (32767 - face) / 2) >> 15;      /* a coat has a rim of light */
        if (b <= 0) continue;
        r = h32(i);
        if (F.scat) { i32 s = F.scat, a = (i32)(r & 255u) - 128, c = (i32)(r >> 8 & 255u) - 128, w = (i32)(r >> 16 & 255u); if (w * 256 < z14) { X += a * s >> 14; y += (c * s >> 14) - (s * w >> 17); } }
        { const i32 zf = ZOOM * (320 + Z); sx = OX + by5(X * zf); sy = G.oy + by5(y * zf); }
        if (S.wob) sx += sinq((u32)sy * 50000000u + F.t * 90000000u) * S.wob >> 15;
        if (F.glitch && (u32)(sy - F.gy) < 22u) sx += F.glitch;
        if (F.rip) { i32 d = sy - F.ripy; if (d > -13 && d < 13) { i32 w = 13 - (d < 0 ? -d : d); sx += (((i + (u32)sy) & 1 ? w : -w) * F.rip) >> 11; b += w * F.rip >> 11; } }
        if (sx < 1 || sx > 238 || sy < 1 || sy > 238) continue;
        if (front(sx, sy)) continue;
        if ((((r >> 24) + tt) & 255u) < 14u + F.bell) b += 3;                    /* they twinkle */
        { i32 low = y - LOWA; if (low > 0) { b = b * (LOWN - low) / LOWN; if (b <= 0) continue; } if (line[sy] == 2) b += 3; else if (line[sy]) b = b * 5 / 8; }       /* it thins out below, and is drawn in lines; one goes up it */
        Z = clampi(Z, -127, 127); pp[i].x = (u8)sx; pp[i].y = (u8)sy; pp[i].z = (i8)Z; pp[i].c = (u8)(g << 4 | clampi(b, 1, 15));
        if ((u32)(sx - G.gx) >= 40u * CS || (u32)(sy - G.gy) >= 40u * CS) { mark(sx - 1, sy - 1, sx + 1, sy + 4); }
        else if (g != 1) { i8 *c = &zg[((sy - G.gy) / CS) * 40 + (sx - G.gx) / CS]; if (Z > *c) { *c = (i8)Z; { i32 e = g == 2 ? (FIGV ? 7 + ((32767 - face) * 5 >> 15) : 3) : g == 0 ? (FIGV == 3 ? (8 + (face * 24 >> 15)) * side(q[3]) >> 7 : FIGV ? 12 + (face * 18 >> 15) : 6 + (face * 24 >> 15)) - clampi((EYE_Y - 9 - y) * 2 / 3, 0, 16) : FIGV ? 5 + b * 3 / 4 : 7 + b * 5 / 4, low = g == 0 && FIGV == 3 ? hint(q[0], q[1]) : y > LOWC ? clampi((LOWC + 50 - y) * 32 / 50, 0, 32) : 32; cell[c - zg] = (u8)((g == 0 ? 128 : 0) | clampi(e * low >> 5, 1, 30)); } } }
        else { mark(sx - 1, sy - 1, sx + 1, sy + 1); { u8 *c = &cell[((sy - G.gy) / CS) * 40 + (sx - G.gx) / CS]; if (!*c) *c = 128 | (FIGV ? clampi(((clampi(y - NECK, 8, 40) - 4) * (FIGV == 3 ? side(q[3]) : 100) >> 8) + 2, 1, 16) : 11); } }
        live[nl++] = (u16)i;
    }
    npts = 0;
    for (n = 0; n < nl; n++) {
        i32 sx, sy; i = live[n]; sx = pp[i].x; sy = pp[i].y;
        if ((u32)(sx - G.gx) < 40u * CS && (u32)(sy - G.gy) < 40u * CS && pp[i].z < zg[((sy - G.gy) / CS) * 40 + (sx - G.gx) / CS] - 17) continue;      /* somebody is in front of it */
        pp[i].next = bhead[sy / TH]; bhead[sy / TH] = (u16)i; npts++;
    }
    shade();
}
#endif
static inline void px(i32 x, i32 y, i32 y0, u32 c) { if ((u32)x < 240u && (u32)(y - y0) < TH) { u16 *p = &band[(y - y0) * 240 + x]; *p = add565(*p, c); } }
static i32 text(const u8 *bits, const u16 *off, const u8 *wid, const u8 *top, i32 h, i32 x, i32 y, i32 trk, const char *s, u32 a, i32 y0, i32 draw)      /* a: 0..32 */
{
    if (draw && (y + h <= y0 || y >= y0 + TH)) return 0;
    static u8 at[128]; if (!at['A']) { u32 k; for (k = 1; FCH[k]; k++) at[FCH[k] & 127] = (u8)k; }      /* which letter is where; one there is none of is a space */
    u16 col[16]; a = a * (u32)tx_ >> 5; if (draw) { u32 k; for (k = 0; k < 16; k++) col[k] = (u16)dim565(0xF71C, k * a / 15u); }
#ifdef TEXT_LOG
    if (draw) tl_add(x, y, text(bits, off, wid, top, h, 0, 0, trk, s, 0, 0, 0) - trk, h, s, (int)a);      /* (test/overlap.c) */
#endif
    const i32 j0 = y < y0 ? y0 - y : 0, j1 = y + h > y0 + TH ? y0 + TH - y : h;
    for (; *s; s++) {
        const u32 k = at[*s & 127], w = wid[k]; i32 i, j;
        if (draw && *s != 0x20 && x < 240 && x + (i32)w > 0 && (ON(x < 0 ? 0 : x) || ON(x + (i32)w > 239 ? 239 : x + (i32)w) || ON(clampi(x + (i32)w / 2, 0, 239))))      /* (its middle too: a large W is wider than a tile) */
            { const i32 t = top[k]; j = j0 > t ? j0 : t; for (u32 o = off[k] + (u32)(j - t) * w; j < j1 && o < off[k + 1]; j++) for (i = 0; i < (i32)w; i++, o++) { const u32 v = bits[o >> 1] >> (o & 1u ? 4 : 0) & 15u; if (v) px(x + i, y + j, y0, col[v]); } }
        x += (i32)w + trk;
    }
    return x;
}
#define T_S(x, y, trk, s, a, y0, d) text(FS_BITS, FS_OFF, FS_W, FS_TOP, FS_H, x, y, trk, s, a, y0, d)
#define T_L(x, y, trk, s, a, y0, d) text(FL_BITS, FL_OFF, FL_W, FL_TOP, FL_H, x, y, trk, s, a, y0, d)
static void lcd_run(u32 tx, u32 ty, u32 w, const u16 *src);   /* the panel's: w tiles side by side. It has taken them when it comes back */
static void lcd_pump(void);              /* and now and then, while there is something else to do: the next of them may go */
#if FIGV != 5
static struct { i16 sx, sy; i8 w, s, on; } ey[2];
static void eyes_at(void)
{
    i32 s, a = F.yaw + F.hyaw, c = sinq((u32)a + 0x40000000u) >> 1, si = sinq((u32)a) >> 1;
    for (s = -1; s <= 1; s += 2) {
        i32 y = EYE_Y + (EYE_Z * F.pitch >> 8), z = EYE_Z - ((EYE_Y + 20) * F.pitch >> 8), x = s * EYE_X, X = (x * c + z * si) >> 14, Z = (z * c - x * si) >> 14, f = sinq((u32)a + 0x40000000u + (u32)(s * 0x08000000)), k = s > 0, w;
        ey[k].on = 0; if (f < 9000 || F.scat > 20000) continue;
        w = 2;
        ey[k].on = 1; ey[k].s = (i8)s; ey[k].w = (i8)w; ey[k].sx = (i16)(OX + X * ZOOM * (320 + Z) / (320 * 256)); ey[k].sy = (i16)(G.oy + y * ZOOM * (320 + Z) / (320 * 256));
        mark(ey[k].sx - (EYES ? 4 : w), ey[k].sy - 2, ey[k].sx + (EYES ? 4 : w), ey[k].sy + 2);
    }
}
#endif
static void eyes(i32 y0)
{
#if EYES
    /* an eye with a colour of its own: a lid that comes down over three rows, and a line where it is shut */
    static const u8 EYC[5][3] = {{255, 168, 48}, {84, 255, 158}, {170, 226, 255}, {56, 116, 255}, {255, 100, 180}}; const u8 *c = EYC[EYES - 1]; i32 e, a, b;
    for (e = 0; e < 2; e++) {
        const i32 sx = ey[e].sx, sy = ey[e].sy, L = (150 + F.look * 105 / 256) * Pq >> 3; if (!ey[e].on || sy + 3 < y0 || sy - 3 >= y0 + TH) continue;
        for (b = -2; b <= 2; b++) for (a = -4; a <= 4; a++) {
            const i32 x = sx + a, y = sy + b, d = a < 0 ? -a : a; i32 v = 0; u16 *p; if ((u32)(y - y0) >= TH || (u32)x > 239u) continue;
            if (FIGV == 5) { if (!b && d <= 1) v = (d ? a == ey[e].s ? 150 : 40 : 256) * F.lid >> 8; } else if (b >= -1 && b <= 1 && d <= (b ? 1 : 2)) v = (d == 0 && !b ? 256 : d <= 1 && !b ? 215 : 120) * clampi((F.lid - (b < 0 ? 170 : b ? 0 : 85)) * 3, 0, 256) >> 8;      /* (the top row goes first) */
            p = &band[(y - y0) * 240 + x];
            if (FIGV == 5 ? d <= 1 && b >= -1 && b <= 1 : d <= 3 && b >= -1 && b <= 1) { const i32 o = (d <= 2 ? 17 : 8) * F.lid >> 8, z = b == (d == 2 ? 0 : 1) && d <= 2 ? 15 * (256 - F.lid) >> 8 : 0; *p = (u16)dim565(*p, 32u - (u32)(o > z ? o : z)); }      /* open, it lies in a little shade, or the face would wash it out; shut, there is a line, bent up at its ends */
            if (v) *p = add565(*p, rgb(c[0] * v / 256 * L / 256, c[1] * v / 256 * L / 256, c[2] * v / 256 * L / 256));
            else if (F.lid > 60 && FIGV != 5) { const i32 h = (5 - d) * (3 - (b < 0 ? -b : b)) * F.lid * L / 65536; *p = add565(*p, rgb(c[0] * h / 96, c[1] * h / 96, c[2] * h / 96)); }      /* and shines a little */
        }
    }
    return;
#endif
    i32 k, i;
    for (k = 0; k < 2; k++) {
        i32 sx = ey[k].sx, sy = ey[k].sy, w = ey[k].w; if (!ey[k].on || sy + 2 < y0 || sy - 2 >= y0 + TH) continue;
        for (i = -w; i <= w; i++) {
            i32 e = 256 - (i < 0 ? -i : i) * 150 / w, L = ((90 + F.look * 150 / 256) * e >> 8) * Pq >> 3;
            if (F.lid < 40) continue; px(sx + i, sy, y0, rgb(L, L * 7 / 8, L * 6 / 8)); if (F.lid > 200 && !(i * i > 1)) px(sx + i, sy - 1, y0, rgb(L * 5 / 8, L / 2, L / 2));
        }
    }
}
/* ---- what moves in the cities, as a list of small lights */
#define NSPK 64
static struct { i16 x, y; u16 c; u8 k; } spk[NSPK]; static u32 nspk;           /* k: 0 a dot, 1 a dot and its halo */
static void spark(i32 x, i32 y, u32 c, u32 k) { if (nspk < NSPK && !front(x, y) && x >= 0 && x < 240 && y >= 0 && y < 240) { spk[nspk].x = (i16)x; spk[nspk].y = (i16)y; spk[nspk].c = (u16)c; spk[nspk++].k = (u8)k; mark(x - 2, y - 2, x + 2, y + 2); } }
static void beacons(const u8 *at, u32 n, u32 tt) { u32 k; for (k = 0; k < n; k++) { i32 a = (sinq(tt * 60000000u + h32(k) * 5u) >> 10) * Pq >> 3; if (a > 4) spark(at[k * 2], at[k * 2 + 1], dim565(0xF9C6, (u32)a), a > 24); } }
static void alive(u32 tt)
{
    u32 k; nspk = 0;
    static const struct { i16 y, x0, x1; i8 v, dy; } LN[5] = {{58, 66, 172, 3, 5}, {66, 60, 172, -2, -4}, {104, 56, 178, 4, 3}, {128, 50, 160, -5, 6}, {146, 44, 140, 3, -4}};
    for (k = 0; k < 13; k++) {
        u32 l = k % 5u, r = h32(k + 500u); i32 w = LN[l].x1 - LN[l].x0, p = (i32)((r % 4096u + (F.tq * (u32)(LN[l].v < 0 ? -LN[l].v : LN[l].v) >> 4)) % (u32)(w * 16)), x = LN[l].v > 0 ? LN[l].x0 + p / 16 : LN[l].x1 - p / 16, e = p < w * 8 ? p : w * 16 - p, a = clampi(e / 4, 0, 26);
        spark(x, LN[l].y + (x - LN[l].x0) * LN[l].dy / w, dim565(LN[l].v > 0 ? 0xDF1C : 0xF98A, (u32)a), 0);
    }
    beacons(BC_CATWALK, BC_CATWALK_N, tt);
}
static void sparks(i32 y0)
{
    u32 k; for (k = 0; k < nspk; k++) {
        i32 x = spk[k].x, y = spk[k].y; u32 c = spk[k].c; if (y + 2 < y0 || y - 2 >= y0 + TH) continue;
        px(x, y, y0, c); if (!spk[k].k) continue;
        px(x - 1, y, y0, dim565(c, 12)); px(x + 1, y, y0, dim565(c, 12)); px(x, y - 1, y0, dim565(c, 12)); px(x, y + 1, y0, dim565(c, 12));
    }
}
#include "over.c"
/* somebody on the walkway: stands at the rail, shifts from one foot to the other, looks about; now and then goes on a little */
static struct { i32 z, to, wait, n, x0, y0, h, lean, head, step; u32 dice; i32 lit; } sb = {8 << 8, 8 << 8, 260, 0, 0, 0, 0, 0, 0, 0, 0x5EED1E55u, 0};
static u32 sb_rnd(u32 n) { sb.dice ^= sb.dice << 13; sb.dice ^= sb.dice >> 17; sb.dice ^= sb.dice << 5; return sb.dice % n; }
static void somebody_is(void);
static i32 deck(i32 y) { return 172 - (y - 154) * 90 / 255; }          /* where the walkway begins, at that height */
#if FIGV != 5
enum { talk_ = 0 };
#endif
static void somebody(void)               /* once a picture: where, and how */
{
    i32 i, f, w = 0; const i16 *p; u32 st;
#if FIGV == 5
    man_ = sb.z; if (wk.bend == 1) sb.to = 8 << 8;      /* she is coming: he goes to where they can talk */
    if (talk_ > 90) { sb.to = sb.z; if (sb.wait < 200) sb.wait = 200 + (i32)sb_rnd(200); }      /* she speaks to him: he stands still, and for a while after */
#endif
    for (st = 0; st < steps; st++) {
        sb.n++;
        if (sb.z != sb.to) { i32 d = sb.to - sb.z; sb.z += clampi(d, -26, 26); w = 1; if (sb.z == sb.to) sb.wait = 160 + (i32)sb_rnd(420); }      /* (half metres << 8: about a metre a second) */
        else if (--sb.wait <= 0) sb.to = (i32)sb_rnd(43) << 8;
    }
    i = sb.z >> 8; f = sb.z & 255; p = &PATH[i * 3];
    sb.x0 = p[0] + (p[3] - p[0]) * f / 256; sb.y0 = p[1] + (p[4] - p[1]) * f / 256; sb.h = p[2] + (p[5] - p[2]) * f / 256;
    sb.step = w ? sinq((u32)sb.n * 520000000u) : 0;
    sb.lean = follow(sb.lean, FIGV == 5 && talk_ > 90 ? 26 : w ? sb.step / 1500 : sinq((u32)sb.n * 11000000u) / 1100, 4);                               /* 1/1000 of its height */
    sb.head = follow(sb.head, FIGV == 5 && talk_ > 90 ? -20 : w ? 0 : sinq((u32)sb.n * 7300000u) > 18000 ? 16 : sinq((u32)sb.n * 7300000u) < -22000 ? -18 : 0, 4);
    i = sb.h / 5; mark((sb.x0 - i) >> 4, (sb.y0 - sb.h) >> 4, (sb.x0 + i) >> 4, (sb.y0 >> 4) + 1); if (talk_ > 8 || sb.lit) mark((sb.x0 >> 4) - 17, (sb.y0 >> 4) - 4, (sb.x0 >> 4) + 17, (sb.y0 >> 4) + 6); sb.lit = talk_ > 8 ? talk_ * Pq >> 3 : 0; somebody_is();
}
#define SBW 18
static u8 sbc[36 * SBW];                 /* how much of each pixel that is, 0..16: worked out when it has moved */
static void somebody_is(void)
{
    static struct { i32 a[6]; } was; const i32 now[6] = {sb.x0, sb.y0, sb.h, sb.lean, sb.head, sb.step}; i32 x, y, k, d = 0, U[SBW * 4]; const i32 q = sb.h / 5, xa = (sb.x0 - q) >> 4, xb = (sb.x0 + q) >> 4, ya = (sb.y0 - sb.h) >> 4, yb = (sb.y0 >> 4) + 1;
    for (k = 0; k < 6; k++) d |= was.a[k] ^ now[k], was.a[k] = now[k]; if (!d) return;
    for (x = xa; x <= xb && x < xa + SBW; x++) for (k = 0; k < 4; k++) U[(x - xa) * 4 + k] = (x * 16 + k * 4 + 2 - sb.x0) * 1000 / sb.h;
    for (y = ya; y <= yb && y < ya + 36; y++) {
        u8 *o = &sbc[(y - ya) * SBW]; for (x = 0; x < SBW; x++) o[x] = 0;
        for (k = 0; k < 4; k++) {                                      /* sixteen places in the pixel; u, v: thousandths of its height */
            const i32 v = (sb.y0 - (y * 16 + k * 4 + 2)) * 1000 / sb.h, sh = sb.lean * v / 1000, l = v > 210 ? 128 + (v < 450 ? (450 - v) / 9 : 0) - (v > 270 && v < 630 ? 22 : 0) + (v < 520 ? sb.step / 4000 : 0) : 0, up = sb.step / 420, dn = -sb.step / 420;
            if (v < 0) continue;
            for (x = 0; x <= xb - xa && x < SBW; x++) { i32 j, in = 0; for (j = 0; j < 4; j++) { const i32 u = U[x * 4 + j] - sh, w = u < 0 ? -u : u;
                if (v > 860) { const i32 a = u - sb.head, b = v - 932; in += a * a * 17 + b * b * 10 < 46000; }
                else if (v > 800) in += w < 45 + (885 - v);
                else if (v > 210) in += u > -l && u < l;
                else in += w > 12 && w < 78 && v > (u < 0 ? (sb.step > 0 ? up : 0) : (sb.step < 0 ? dn : 0)); }      /* two legs, one of them off the ground */
                o[x] += (u8)in; }
        }
    }
}
static void somebody_in(i32 y0)
{
    i32 x, y, q = sb.h / 5, xa = (sb.x0 - q) >> 4, xb = (sb.x0 + q) >> 4, ya = (sb.y0 - sb.h) >> 4, yb = (sb.y0 >> 4) + 1; const i32 x1 = xa, y1 = ya;
    if (sb.lit) for (y = -4; y <= 6; y++) for (x = -17; x <= 17; x++) { const i32 l = 289 - x * x - (y - 1) * (y - 1) * 9, px_ = (sb.x0 >> 4) + x, py = (sb.y0 >> 4) + y; if (l > 0 && px_ > deck(py) + 1) px(px_, py, y0, rgb(0, l * sb.lit * 5 >> 15, (l * sb.lit * 11 >> 15) + ((x ^ y) & 1) * 3)); }      /* her light, about his feet and down the side of him she is on */
    if (ya < y0) ya = y0; if (yb > y0 + TH - 1) yb = y0 + TH - 1; if (xa < 0) xa = 0; if (xb > 239) xb = 239;
    for (y = ya; y <= yb; y++) for (x = xa; x <= xb; x++) { const i32 in = sbc[(y - y1) * SBW + x - x1]; if (in) { u16 *p = &band[(y - y0) * 240 + x]; *p = add565((u16)dim565(*p, (u32)(32 - in * 2)), rgb(in / 2, in, in * 5 / 4)); if (sb.lit) { const i32 e = in - (x > x1 ? sbc[(y - y1) * SBW + x - x1 - 1] : 0); if (e > 0) *p = add565(*p, rgb(e * sb.lit >> 8, e * sb.lit * 7 >> 8, e * sb.lit * 14 >> 8)); } } }
}
/* ---- the rain (KNOB 2): falling, near and far; on the walkway; and on a pane of glass between them and us */
static struct { i16 x, y; u8 q, s; } sp_[34]; static struct { i16 x, y; u8 rx, ry; } gl_[84]; static u32 nsp, ngl;
static void drop(i32 x, i32 y, i32 rx, i32 ry) { if (ngl < 84 && x > 3 && x < 236 && y > -5 && y < 244) { gl_[ngl].x = (i16)x; gl_[ngl].y = (i16)y; gl_[ngl].rx = (u8)rx; gl_[ngl++].ry = (u8)ry; mark(x - rx, y - ry, x + rx, y + ry); } }
static void wet(u32 tt, i32 amt)
{
    i32 k, n, j; nsp = ngl = 0;
    for (n = amt * 34 / 127, k = 0; k < n; k++) {  /* where a drop lands */
        u32 r = h32((u32)k + 611u), T = 11u + (r & 15u), at = tt + (r >> 8 & 255u), q = at % T, g = h32((u32)k * 97u + at / T); i32 y, x0; if (q > 4) continue;
        y = 126 + (i32)(g % 112u); x0 = deck(y) + 2;
        sp_[nsp].x = (i16)(x0 + (i32)((g >> 12) % (u32)(236 - x0))); sp_[nsp].y = (i16)y; sp_[nsp].q = (u8)q; sp_[nsp].s = (u8)(1 + (y - 126) / 40); mark(sp_[nsp].x - 5, y - 5, sp_[nsp].x + 5, y + 1); nsp++;
    }
    if (amt > 8) { mark(232, 150, 237, 178); mark(210, 131, 213, 146); }
    if (amt < 12) return;
    for (n = 1 + amt * 9 / 127, k = 0; k < n; k++) {                   /* drops that run down the glass: they stick, and go on; what they leave behind stays a while */
        u32 r = h32((u32)k + 9u), life = 230u + (r & 255u), at = tt + (r >> 9 & 1023u), g = h32((u32)k * 7u + at / life); i32 age = (i32)(at % life), x = 6 + (i32)(g % 226u), y = age * 262 / (i32)life - 6 + (sinq((u32)age * 107000000u) >> 13), big = (i32)(g >> 20 & 1u);
        drop(x + (sinq((u32)y * 60000000u) >> 14), y, 2 + big, 4 + big);
        for (j = (y - 8) / 11; j >= 0 && j > (y - 70) / 11; j--) { u32 q = h32(g + (u32)j); if (q & 3u) drop(x + (sinq((u32)(j * 11) * 60000000u) >> 14), j * 11 + (i32)(q >> 4 & 7u), 1, 1 + (i32)(q >> 8 & 1u)); }
    }
    for (n = amt * 22 / 127, k = 0; k < n; k++) { u32 r = h32((u32)k + 1300u), g = h32((u32)k * 13u + (tt + r % 700u) / 700u); drop(4 + (i32)(g % 232u), 4 + (i32)((g >> 10) % 232u), 1 + (g >> 24 & 7u ? 0 : 1), 1 + (i32)(g >> 27 & 1u)); }      /* and those that only sit there */
}
static void lens(i32 y0)                 /* each drop has the city in it, upside down */
{
    u32 k; for (k = 0; k < ngl; k++) {
        i32 x = gl_[k].x, y = gl_[k].y, rx = gl_[k].rx, ry = gl_[k].ry, i, j, my = 26 / ry, mx = 22 / rx, a = rx * rx, b = ry * ry, in = a * b + (rx > 1 ? a + b : 1); if (y + ry < y0 || y - ry >= y0 + TH) continue;
        for (j = -ry; j <= ry; j++) { if ((u32)(y + j - y0) >= TH) continue; for (i = -rx; i <= rx; i++) if (i * i * b + j * j * a < in) {
            i32 yy = clampi(y - j * my + 24, 0, 239), xx = clampi(x - i * mx, 0, 239); u32 s = cpal[0][0][city_[yy * 240 + xx]], rim = i * i * b + j * j * a > in * 5 / 8;
            band[(y + j - y0) * 240 + x + i] = rx < 2 ? add565((u16)dim565(s, 26), j < 0 ? rgb(26, 36, 40) : rgb(58, 76, 84)) : add565((u16)dim565(s, rim && j <= 0 ? 22 : 32), i == -1 && j == 1 - ry ? rgb(130, 146, 150) : j == ry || (rim && j > 0) ? rgb(66, 86, 94) : rgb(20, 28, 32)); } }
    }
}
static void lands(i32 y0, i32 amt)
{
    u32 k; i32 j;
    for (k = 0; k < nsp; k++) {
        i32 x = sp_[k].x, y = sp_[k].y, q = sp_[k].q, s = sp_[k].s; if (y < y0 || y - 5 >= y0 + TH) continue;
        if (q == 0) { px(x, y - 1, y0, rgb(60, 80, 88)); px(x, y, y0, rgb(110, 134, 142)); }
        else if (q < 3) { px(x - q, y - q * s / 2, y0, rgb(66, 84, 92)); px(x + q, y - q * s / 2, y0, rgb(66, 84, 92)); px(x, y - q * s / 2 - 1, y0, rgb(44, 58, 64)); px(x, y, y0, rgb(50, 64, 70)); }
        else for (j = -(q - 1) * s / 2; j <= (q - 1) * s / 2; j++) px(x + j, y, y0, q == 3 ? rgb(34, 46, 52) : rgb(18, 26, 30));
    }
    if (amt > 8) for (j = 0; j < 28; j++) {         /* the lamps in the wet */
        i32 a = amt * (28 - j) * (10 + (i32)(h32((u32)j + (F.t >> 2) * 31u) & 7u)) / 2400 * Pq >> 3, w; for (w = 0; w < 5; w++) px(232 + w + (j & 1), 150 + j, y0, rgb(a * 5, a * 3, a)); if (j < 14) { px(211, 132 + j, y0, rgb(a * 3, a * 2, a / 2)); px(212, 132 + j, y0, rgb(a * 3, a * 2, a / 2)); }
    }
}
/* ---- the flats in the wall on the left. How many are awake goes with the clock on the screen (it says 2:11 when the FM-1 is switched on); and the music
 * has a hand in it: a new chord, the tune, and most of all a key: somebody has heard it, and puts a light on */
static struct { u8 lv, on; i16 own; } fl_[FLATS]; static struct { u32 dice; i32 ch, lead, hit, wait; } fq_ = {0xC0FFEE11u, -1, 0, 0, 0};
static i32 awake(u32 m)                  /* of a hundred, by the minute of twelve hours */
{
    static const u8 A[13] = {58, 46, 34, 20, 10, 14, 32, 48, 55, 58, 60, 60, 58}; u32 h = m / 60u % 12u; return A[h] + ((i32)A[h + 1] - A[h]) * (i32)(m % 60u) / 60;
}
static void flat_flip(u32 want, i32 secs)            /* one that is not so is now, for a while */
{
    u32 k, i; for (k = 0; k < 12; k++) { fq_.dice = fq_.dice * 1664525u + 1013904223u; i = (fq_.dice >> 12) % FLATS; if (fl_[i].on != want && !fl_[i].own) { fl_[i].on = (u8)want; fl_[i].own = (i16)(secs * 15); return; } }
}
static void flats(u32 tt)
{
    u32 i, k; const i32 st = Pq < 8 ? 22 : 8; i32 a = awake(minute_(M.age));
    {
        if (fq_.ch != M.ch) { if (fq_.ch >= 0 && (h32(tt) & 3u)) flat_flip(h32(tt + 1u) >> 8 & 1u, 60 + (i32)(h32(tt) >> 9 & 63u)); fq_.ch = M.ch; }
        if (S.leadl > 5000 && fq_.lead <= 0) { flat_flip(1, 50); fq_.lead = 15 * 12; } else if (fq_.lead > 0) fq_.lead--;
        if (M.hit > fq_.hit + 9000 && !fq_.wait) fq_.wait = 9 + (i32)(h32(tt) & 15u); fq_.hit = M.hit;            /* (it takes them a moment) */
        if (fq_.wait && !--fq_.wait) flat_flip(1, 30 + (i32)(h32(tt) >> 7 & 31u));
        i = F.n % FLATS; if (fl_[i].own > 0) fl_[i].own = (i16)(fl_[i].own - (i32)FLATS < 0 ? 0 : fl_[i].own - (i32)FLATS); else fl_[i].on = (i32)(h32(i * 7u + 21u) % 100u) < a;      /* one a picture is looked at */
    }
    for (k = 0; k < FLAT_N; k++) {
        const u8 *r = &FLAT[k * 4]; i32 to, v; i = r[0]; if (k && FLAT[k * 4 - 4] == i) continue;
        to = fl_[i].on ? 22 : 0; if (to && h32(i + 60u) % 7u == 0) to = 11 + (i32)(h32(tt / 5u + i * 31u) % 9u);      /* a television */
        to = S.wake > (i32)(h32(i + 77u) % (u32)(CTL * 5 / 2)) ? 0 : to * Pq >> 3;                       /* the power: gone at once; back, one after the other */
        v = fl_[i].lv; v = v < to ? (to - v > st ? v + st : to) : v > to ? (v - to > st ? v - st : to) : v;
        if (v != fl_[i].lv) { u32 q; fl_[i].lv = (u8)v; for (q = k; q < FLAT_N && FLAT[q * 4] == i; q++) mark(FLAT[q * 4 + 2], FLAT[q * 4 + 1], FLAT[q * 4 + 2] + FLAT[q * 4 + 3], FLAT[q * 4 + 1]); }
    }
}
static u8 tube_, tube_was;               /* one block of the sign on the corner is on its way out: mostly dark, it tries again, buzzes, gives up */
static void tube(u32 tt)
{
    const u32 h = h32(tt / 110u + 300u), in = tt % 110u; const u8 v = h % 3u == 0 ? 0 : h % 3u == 1u ? (h32(tt / 2u) & 3u ? 12 : 3) * (in < 70u) : in < 9u ? (tt & 2u ? 14 : 0) : in < 80u ? 15 : 0;
    tube_ = (u8)(v * Pq >> 3); if (tube_ != tube_was) { tube_was = tube_; mark(TUBE[0] - 2, TUBE[1] - 2, TUBE[2] + 2, TUBE[3] + 2); }
}
static void tube_in(i32 y0)
{
    i32 x, y; if (tube_) for (y = TUBE[1] - 2; y <= TUBE[3] + 2; y++) if (y >= y0 && y < y0 + TH) for (x = TUBE[0] - 2; x <= TUBE[2] + 2; x++) { const i32 in = x >= TUBE[0] && x <= TUBE[2] && y >= TUBE[1] && y <= TUBE[3]; u16 *p = &band[(y - y0) * 240 + x]; *p = add565(*p, in ? rgb(tube_ * 9, tube_ * 2, tube_ * 4) : rgb(tube_ * 2, 0, tube_)); }
}
static void flats_in(i32 y0)
{
    static const u16 C[4] = {0xFE74, 0xE6F9, 0xFD8F, 0x8E9A}; static u16 at[15], nx[FLAT_N]; static u8 made_; u32 k; i32 x;
    if (!made_) { made_ = 1; for (k = 0; k < 15; k++) at[k] = 0xFFFF; for (k = FLAT_N; k--;) { const u32 b = FLAT[k * 4 + 1] / TH; nx[k] = at[b]; at[b] = (u16)k; } }      /* which of them are in which band */
    for (k = at[y0 / TH]; k != 0xFFFF; k = nx[k]) {
        const u8 *r = &FLAT[k * 4]; u32 v = fl_[r[0]].lv, c; if (!v) continue;
        c = C[h32(r[0] + 60u) % 7u == 0 ? 3u : h32(r[0] + 5u) % 3u]; if (h32(r[0] + 90u) % 3u == 0 && !(k && FLAT[k * 4 - 4] == r[0] && k > 1 && FLAT[k * 4 - 8] == r[0])) v = v * 2u / 3u;      /* (a blind, half down) */
        for (x = r[2]; x < r[2] + r[3]; x++) { u16 *p = &band[(r[1] - y0) * 240 + x]; *p = add565((u16)dim565(*p, 32u - v), dim565(c, v)); }
    }
}
/* ---- smoke out of the levels below: three plumes, thin, with the wind that has the rain. Each moves on every third picture, so it costs the screen little */
static const struct { i16 x, y, h; u8 w0, w1, d; } SM[3] = {{64, 204, 112, 4, 19, 26}, {106, 172, 84, 3, 14, 23}, {130, 208, 70, 3, 13, 22}};
static u8 nz[256]; static u32 smt[3];                     /* (sixteenths) */
static i32 nrow[16];
static void noise_row(u32 y) { const u8 *b = &nz[(y >> 4 & 15u) * 16], *d = &nz[((y >> 4) + 1u & 15u) * 16]; const i32 g = (i32)(y & 15u); u32 a; for (a = 0; a < 16; a++) nrow[a] = b[a] * (16 - g) + d[a] * g; }
static inline i32 noise(u32 x) { const i32 f = (i32)(x & 15u); return (nrow[x >> 4 & 15u] * (16 - f) + nrow[(x >> 4) + 1u & 15u] * f) >> 8; }      /* 0..255, a step is 16 */
static i32 sm_c(u32 k, i32 h) { i32 H = SM[k].h; return SM[k].x + h / 7 + h * h / (H * 3) + (sinq((u32)h * 52000000u - smt[k] * 3000000u) * h / H >> 13); }
static i32 sm_w(u32 k, i32 h) { return SM[k].w0 + (SM[k].w1 - SM[k].w0) * h / SM[k].h; }
static u8 sma[112 * 41 + 84 * 31 + 70 * 29]; static const u16 SMA[3] = {0, 112 * 41, 112 * 41 + 84 * 31};      /* how thick each is, 0..18: worked out when it moves */
static void smoke_is(u32 k)
{
    i32 h, x; const i32 H = SM[k].h, W = 2 * SM[k].w1 + 3; u8 *o = &sma[SMA[k]];
    for (h = 0; h < H; h++, o += W) {
        const i32 y = SM[k].y - h, c = sm_c(k, h), w = sm_w(k, h), inv = 65536 / (w * w), d = SM[k].d * (h < 8 ? h + 2 : 10) * (H - h) / H * (Pq + 2) / 10, edge = y > 116 ? 180 - (y - 118) * 62 / 122 : 0;      /* the walkway's rail is nearer */
        u8 at[24]; i32 n = 0, nx = -9; { i32 a = 0, t = 0; for (x = 0; x <= w; x++) { at[x] = (u8)t; for (a += 26; a >= w; a -= w) t++; } }      /* |dx| * 26 / w */
        for (x = 0; x < W; x++) o[x] = 0;
        noise_row((u32)(h * 3 + 4096) - (smt[k] * 3u >> 4));
        for (x = c - w < 0 ? 0 : c - w; x <= c + w && x < 240; x++) {
            const i32 dx = x - c, e = (w * w - dx * dx) * inv >> 8; i32 a;                                     /* e: 0..256 */
            if (x > nx + 1) { n = noise((u32)((dx < 0 ? -at[-dx] : at[dx]) + 64 + (i32)k * 80)); nx = x; }
            if (n < 60 || (edge && x > edge)) continue;
            a = (d * e >> 8) * (n - 60) >> 7; a = (a + ((x ^ y) & 1) * 4) / 8; if (a > 0) o[dx + w] = (u8)(a > 18 ? 18 : a);
        }
    }
}
static void smoke_at(void)
{
    static i32 pq = -1; u32 k; i32 h, i; if (!nz[0]) { for (k = 0; k < 256; k++) nz[k] = (u8)(h32(k + 9000u) >> 24); nz[0] |= 1; }
    for (k = F.n % 3u, i = 0; i < 2; i++) { if (i) smt[k] = F.tq; for (h = 0; h < SM[k].h; h += 6) { i32 c = sm_c(k, h), w = sm_w(k, h) + 2, y = SM[k].y - h; mark(c - w, y - 6, c + w, y); } }      /* where it was, and where it is; the others' tiles stay as they are */
    if (pq == Pq) smoke_is(k); else for (pq = Pq, k = 0; k < 3; k++) smoke_is(k);
}
static void smoke(i32 y0)
{
    u32 k; i32 y, x;
    for (k = 0; k < 3; k++) {
        const i32 H = SM[k].h, W = 2 * SM[k].w1 + 3; if (SM[k].y < y0 || SM[k].y - H >= y0 + TH) continue;
        for (y = y0; y < y0 + TH; y++) {
            i32 h = SM[k].y - y, c, w, l, r, q, x1; u32 col; const u8 *o; if (h < 0 || h >= H) continue;
            c = sm_c(k, h); w = sm_w(k, h); x1 = c + w > 239 ? 239 : c + w;
            for (q = c - w < 0 ? 0 : (c - w) >> 4; q <= x1 >> 4 && !(trow[q] | told[q]); q++) ; if (q > x1 >> 4) continue;
            l = glows ? lm[y >> 4][clampi(c, 0, 239) >> 4] * glows >> 7 : 0;                                       /* her light on it, and the red sign's */
            r = 0; q = 52 - (c > 175 ? c - 175 : 175 - c); if (q > 0 && y < 132) r = q * Pq >> 3;
            col = rgb(124 + l / 4 + r, 142 + l / 3 + r / 4, 150 + l * 2 / 3 + r / 5); o = &sma[SMA[k] + (u32)(h * W)] + w - c;
            for (x = c - w < 0 ? 0 : c - w; x <= x1; x++) {
                const u32 a = o[x]; u16 *p; if (!ON(x)) { x |= 15; continue; } if (!a) continue;
                p = &band[(y - y0) * 240 + x]; *p = add565((u16)dim565(*p, 32u - a), dim565(col, a));
            }
        }
    }
}
/* ---- somebody passes, and what the light of it falls on: worked out beforehand in the city itself (art/city.py passing), at eleven places on the way */
static struct { i32 on, x, y, q, f, lit; } cr; static u8 pa_[2][120 * TH / 2] __attribute__((aligned(4)));
static __attribute__((noinline)) void light_in(u32 i, u32 *d)      /* one row of tiles of it, unpacked (art/packing.py light): cells of 8 x 8, each row of them two fours of pixels, as above or one of those there are (PASS_CATWALK_F, in the order of how many there are) */
{
    const u8 *s = PASS_CATWALK_Z + PASS_CATWALK_ZO[i]; u32 t = PASS_CATWALK_T[i], w = 0, n = 0, k, y, z, e, *p;      /* w: what is to be read next, from the top; n: how many bits of it are there */
#define MORE_() while (n < 25u) w |= (u32)*s++ << (24u - n), n += 8u
    for (k = 0; k < 240; k++) d[k] = 0;
    for (; t; t >>= 1, d += 2) if (t & 1u) for (p = d, y = 0; y < 8; y++, p += 30) {
        u32 v[2], m; v[0] = y ? p[-30] : 0; v[1] = y ? p[-29] : 0; MORE_();
        if (w >> 31) m = 0, k = 1; else if (w >> 30) m = 3, k = 2; else m = w >> 29 ? 2 : 1, k = 3;      /* which of the two isn't as above */
        w <<= k; n -= k;
        for (k = 0; k < 2; k++) if (m >> k & 1u) {
            MORE_(); z = (u32)__builtin_clz(w); e = PASS_CATWALK_K[z * 2 + 1]; w = w << z << 1; n -= z + 1u + e;
            z = PASS_CATWALK_F[PASS_CATWALK_K[z * 2] + (w >> 1 >> (31u - e))]; w <<= e; z = (z | z << 8) & 0x00FF00FFu; v[k] = (z | z << 4) & 0x0F0F0F0Fu;
        }
        p[0] = v[0]; p[1] = v[1];
    }
}
static u32 nearer(i32 x, i32 y)          /* nearer than they are: what is nearer than she is, but for a few pixels (NEAR_X; NEAR_XM: the columns they are in, of 32) */
{
    u32 k, v = front(x, y); if ((u32)x < 240u && NEAR_XM >> (x & 31) & 1u) for (k = 0; k < NEAR_XN; k++) if (NEAR_X[k] == y * 240 + x) v ^= 1u;
    return v;
}
static void craft_at(void)
{
    i32 t = S.flyT - S.fly; cr.on = S.fly > 0 && !S.flyk; if (!cr.on) return;
    cr.x = 120 + (t * 2 - S.flyT) * 190 / S.flyT * S.flyp; cr.y = 54 + (cr.x - 120) * (cr.x - 120) / 900;
    mark(cr.x - 20, cr.y - 14, cr.x + 20, cr.y + 14);
}
static void craft_tiles(void) { const u16 *T = PASS_CATWALK_T; i32 b, x; for (b = 0; b < 15; b++) { u32 m = T[cr.q * 15 + b] | T[cr.q * 15 + 15 + b]; for (x = 0; m; x++, m >>= 1) if (m & 1u) touch[b * 15 + x] = 1; } }
static void craft_shines(void)           /* what the light falls on: when she is drawn, too (it is a lot of picture) */
{
    i32 t; static u8 not_; if (cr.lit && cr.on && F.busy && (not_ ^= 1)) return; if (cr.lit) craft_tiles(); cr.lit = cr.on; if (!cr.on) return;      /* (where it was, too: the picture before may have been one that left it as it was) */
    t = clampi(cr.x + 70, 0, 379); cr.q = t / 38; cr.f = t % 38;
    craft_tiles();
}
static void craft_light(i32 y0)
{
    i32 x, y, b = y0 / TH;
    {
        const u16 *T = PASS_CATWALK_T; u32 any = T[cr.q * 15 + b] | T[cr.q * 15 + 15 + b];
        for (x = 0; x < 15; x++) if (!(trow[x] | told[x])) any &= ~(1u << x);
        if (any && cr.lit) {
            for (x = 0; x < 2; x++) light_in((u32)((cr.q + x) * 15 + b), (u32 *)pa_[x]);
            static u32 add[33]; if (!add[32]) for (x = 1; x < 33; x++) add[x] = ex565(rgb(x * 2, x * 2, x * 3 / 2));
            for (y = 0; y < TH / 2; y++) for (x = 0; x < 120; x++) {        /* (it is kept at half the size: two by two pixels, woven) */
                i32 l, k; if (!(any >> (x >> 3) & 1u)) { x |= 7; continue; }
                l = pa_[0][y * 120 + x]; k = pa_[1][y * 120 + x]; if (!(l | k)) continue; l = (l * (38 - cr.f) + k * cr.f) * 2; if (!l) continue;
                { const i32 a = l / 38, b = (l + 30) / 38; u16 *p = &band[y * 480 + x * 2];
#define LIT(q, l) if (l) q = addx(addx(q, ex565(dim565(q, (u32)(l)))), (l) < 33 ? add[l] : ex565(rgb((l) * 2, (l) * 2, (l) * 3 / 2)))
                    LIT(p[0], a); LIT(p[1], b); LIT(p[240], b); LIT(p[241], a); }
            }
        }
    }
    if (cr.on && cr.y + 14 >= y0 && cr.y - 14 < y0 + TH) for (y = y0; y < y0 + TH; y++) for (x = cr.x < 20 ? 0 : cr.x - 20; x <= cr.x + 20 && x < 240; x++) {      /* the wet air just round it */
        i32 dx = x - cr.x, dy = (y - cr.y) * 3 / 2, l = 400 - dx * dx - dy * dy; if (l > 0 && !nearer(x, y)) { u16 *p = &band[(y - y0) * 240 + x]; l = l * l / 9000; if (l) *p = add565(*p, rgb(l * 2 + 2, l * 2 + 2, l * 2)); }
    }
}
static void craft(i32 y0)
{
    i32 i, j, f = S.flyp; if (cr.y + 8 < y0 || cr.y - 8 >= y0 + TH) return;
    for (i = -13; i <= 13; i++) for (j = -3; j <= 3; j++) {
        i32 x = cr.x + i, y = cr.y + j, h = 3 - (i * f > 4 ? (i * f - 4) / 3 : i * f < -9 ? 1 : 0); u16 *p; if ((u32)x > 239u || (u32)(y - y0) >= TH || j < -h || j > (h < 2 ? h : 2) || nearer(x, y)) continue;
        p = &band[(y - y0) * 240 + x]; *p = add565((u16)dim565(*p, 5), j == -h ? rgb(40, 54, 60) : i * f > 2 && i * f < 8 && j == -1 ? rgb(150, 190, 190) : rgb(12, 17, 21));
    }
#define PXF(x, y, c) do { if (!nearer(x, y)) px(x, y, y0, c); } while (0)
    for (i = 0; i < 4; i++) { PXF(cr.x + f * (12 + i), cr.y, rgb(255 - i * 60, 240 - i * 56, 200 - i * 48)); PXF(cr.x + f * (12 + i), cr.y + 1, rgb(200 - i * 48, 180 - i * 44, 140 - i * 34)); }      /* lamps ahead, red behind, a thin line of light under it */
    for (i = 0; i < 2; i++) { PXF(cr.x - f * (13 + i), cr.y, rgb(230 - i * 110, 40, 30)); PXF(cr.x - f * (13 + i), cr.y - 1, rgb(150 - i * 80, 24, 20)); }
    for (i = -8; i <= 8; i++) PXF(cr.x + i, cr.y + 3, rgb(30, 110, 120)); if (F.t & 8u) { PXF(cr.x - f * 4, cr.y - 4, rgb(255, 70, 50)); PXF(cr.x - f * 4, cr.y - 5, rgb(120, 30, 20)); }
}
/* ---- the other things that pass, and what GLO brings (box.c): all of it behind what is near, and none of it lights what it couldn't reach */
static struct { i16 x, y; } bolt[40]; static u32 nbolt; static struct { i32 on, x, w; } bm_;
static void bolt_seg(i32 x, i32 y, i32 y1, u32 r)      /* down, from side to side; now and then it forks */
{
    u32 k = 0; while (y < y1 && nbolt < ARRN(bolt) - 1u) { bolt[nbolt].x = (i16)x; bolt[nbolt++].y = (i16)y; r = h32(r + ++k); y += 4 + (i32)(r & 7u); x += (i32)(r >> 8 & 15u) - 7 + (r >> 16 & 7u ? 0 : (i32)(r >> 20 & 15u) - 8); }
    bolt[nbolt].x = -99; bolt[nbolt++].y = 0;
}
static void events_at(void)
{
    static u32 seed; i32 k, x; const i32 t = S.flyT - S.fly;
    if (S.lseed != seed) { seed = S.lseed; nbolt = 0; if (S.ld < 150) { const u32 r = h32(seed); const i32 x0 = 74 + (i32)(r % 90u); bolt_seg(x0, 0, 96 + (i32)(r >> 8 & 31u), r); if (nbolt > 6 && nbolt < 24) bolt_seg(bolt[nbolt / 2].x, bolt[nbolt / 2].y, 78, r ^ 0x55u); } }
    if (S.flash > 11000) for (k = 0; k < (i32)nbolt; k++) if (bolt[k].x > -90) mark(bolt[k].x - 9, bolt[k].y - 2, bolt[k].x + 9, bolt[k].y + 13);
    go_.k = S.fly > 0 ? S.flyk : 0;
    if (go_.k == 1) { go_.x = 110 + (t * 2 - S.flyT) * 260 / S.flyT * S.flyp; go_.y = 140; mark(go_.x - 94, 128, go_.x + 94, 150); }
    if (go_.k == 2) { go_.x = 110 + (t * 2 - S.flyT) * 96 / S.flyT * S.flyp; go_.y = 152; mark(go_.x - 36, 126, go_.x + 36, 178); }
    if (go_.k == 3) { go_.x = 116 + (t * 2 - S.flyT) * 190 / S.flyT * S.flyp; go_.y = 25 + (sinq((u32)t * 900000u) >> 14); mark(go_.x - 50, go_.y - 14, go_.x + 50, go_.y + 20); }
    bm_.on = S.beam > 0 ? clampi((S.beam < CTL * 7 ? S.beam : CTL * 14 - S.beam) * 32 / (CTL * 2), 0, 32) * Pq >> 3 : 0;
    if (bm_.on) { const i32 a = sinq((u32)(CTL * 14 - S.beam) * 700000u); bm_.x = 122 + (a * 34 >> 15); for (k = 0; k < 240; k += 16) { x = 128 + (bm_.x - 128) * (240 - k) / 120; mark(x - 26, k, x + 26, k + 15); } }
    { static i32 was = -1; const i32 n = sign_out(); if (S.sign > 0 || n != was) mark(166, SG_T, 188, SG_B); was = n; }
}
static inline void pxb(i32 x, i32 y, i32 y0, u32 c) { if ((u32)x < 240u && (u32)(y - y0) < TH && !front(x, y)) { u16 *p = &band[(y - y0) * 240 + x]; *p = add565(*p, c); } }
static void events_in(i32 y0)
{
    i32 x, y, k; const i32 pw_ = Pq;
    if (y0 < 149 && y0 + TH > 138) for (y = y0 < 138 ? 138 : y0; y < y0 + TH && y < 149; y++) for (x = 70; x < 166; x++) if (ON(x)) {      /* her light, along the edge she stands behind */
        const i32 dy = RAIL(x) - y, dx = x < G.ox ? G.ox - x : x - G.ox; i32 l; u16 *const p = &band[(y - y0) * 240 + x]; if (dy < 0 || dy > 3) continue;
        if (front(x, y)) { if (dy > 3 || front(x, y - 1)) continue; l = 22 - dx * 5 / 8; } else continue;
        if (l > 0) *p = addx(*p, spl_[l > 31 ? 31 : l]);
    }
    if (born >= 0 && M.age - born < CTL * 6 / 5 && S.dark < 2500 && y0 < SG_B && y0 + TH > SG_T) { const u8 *const s = &city_[y0 * 240]; for (y = 0; y < TH; y++) if (y0 + y >= SG_T && y0 + y < SG_B) for (x = 166; x < 188; x++) if (ON(x)) { const u32 c = sign_px(s[y * 240 + x]); if (c) band[y * 240 + x] = (u16)c; } }      /* at the start the sign is there first */
    { const i32 till = S.sign > 0 && !sign_lit(S.sign) ? SG_B : sign_out(); for (y = y0 < SG_T ? SG_T : y0; y < y0 + TH && y < till; y++) for (x = 166; x < 188; x++) if (ON(x)) { u16 *p = &band[(y - y0) * 240 + x]; const i32 r = *p >> 11, g = *p >> 6 & 31; if (r > g + 4) *p = (u16)dim565(*p, 9); } }      /* the red goes out of the sign; the wall stays */
    if (bm_.on) for (y = y0; y < y0 + TH; y++) { const i32 c = 128 * 16 + (bm_.x - 128) * (240 - y) * 16 / 120, w = 30 + (240 - y) * 260 / 240; for (x = (c - w) >> 4; x <= (c + w) >> 4; x++) { i32 d = x * 16 - c, l; if ((u32)x > 239u || !ON(x) || front(x, y)) continue; d = d < 0 ? -d : d; l = (w - d) * bm_.on / w; l = l * (120 + (sinq((u32)(x * 7 + y * 3) * 30000000u + F.t * 40000000u) >> 11)) >> 7; if (l > 0) { u16 *p = &band[(y - y0) * 240 + x]; *p = add565(*p, rgb(l * 2, l * 5 / 2, l * 5 / 2)); } } }      /* a beam in wet air */
    if (S.flash > 11000 && nbolt) for (k = 0; k + 1 < (i32)nbolt; k++) if (bolt[k].x > -90 && bolt[k + 1].x > -90) {
        const i32 ya = bolt[k].y, yb = bolt[k + 1].y, a = clampi((S.flash - 11000) / 80, 0, 255); for (y = ya > y0 ? ya : y0; y < yb && y < y0 + TH; y++) { x = bolt[k].x + (bolt[k + 1].x - bolt[k].x) * (y - ya) / (yb - ya); pxb(x, y, y0, rgb(a, a, a)); pxb(x + 1, y, y0, rgb(a / 2, a * 5 / 8, a)); pxb(x - 1, y, y0, rgb(a / 3, a / 2, a * 3 / 4)); pxb(x + 3, y, y0, rgb(a / 14, a / 10, a / 6)); pxb(x - 3, y, y0, rgb(a / 14, a / 10, a / 6)); }
    }
    if (go_.k == 1 && y0 < 150 && y0 + TH > 128) for (k = -93; k < 93; k++) {      /* the metro on its viaduct, before her: three cars, half of the windows lit */
        const i32 c = (k + 93) % 62, xx = go_.x + k; if ((u32)xx > 239u || c > 59 || !ON(xx)) continue; y = RAIL(xx);
        for (i32 j = -9; j < 0; j++) { const i32 yy = y + j; u16 *p; if ((u32)(yy - y0) >= TH || front(xx, yy) || (j == -9 && (c < 1 || c > 58))) continue; p = &band[(yy - y0) * 240 + xx]; *p = add565((u16)dim565(*p, 5), j == -9 ? rgb(38, 58, 66) : rgb(12, 18, 22)); if (j >= -7 && j <= -4 && c % 6 && c > 2 && c < 57) { const u32 h = h32((u32)(k + 93) / 6u) % 7u; if (h > 1) *p = add565(*p, dim565(h == 2 ? 0x8E9A : 0xFE74, (u32)(j == -4 ? 15 : 22) * (u32)pw_ / 8u)); } }
        if ((k == 92 && S.flyp > 0) || (k == -93 && S.flyp < 0)) { pxb(xx, y - 2, y0, rgb(255, 240, 200)); pxb(xx, y - 3, y0, rgb(180, 170, 140)); }
    }
    if (go_.k == 2 && y0 < 178 && y0 + TH > 126) { const i32 t = S.flyT - S.fly, a = sinq((u32)t * 5200000u) >> 8, g = pas_in(t, S.flyT, CTL * 3) >> 8; for (y = y0; y < y0 + TH; y++) for (x = go_.x - 34; x <= go_.x + 34; x++) {      /* only the light of it, on the houses down there */
        const i32 dx = x - go_.x, dy = (y - go_.y) * 3 / 2; i32 l = 1156 - dx * dx - dy * dy; if (l <= 0 || (u32)x > 239u || !ON(x) || front(x, y)) continue; l = l * (a < 0 ? -a : a) / 578 * g >> 8; { u16 *p = &band[(y - y0) * 240 + x]; const i32 lum = (*p >> 11) + (*p >> 6 & 31) + (*p & 31) + 14; l = l * lum * 3 >> 7; *p = add565(*p, a > 0 ? rgb(l, l / 7, l / 9) : rgb(l / 9, l / 5, l)); } } }
    if (go_.k == 3 && go_.y - 14 < y0 + TH && go_.y + 20 > y0) for (y = y0; y < y0 + TH; y++) for (x = go_.x - 46; x <= go_.x + 46; x++) {      /* an airship: a dark shape, a board of light under it */
        const i32 dx = x - go_.x, dy = y - go_.y, e = dx * dx * 100 / 2116 + dy * dy * 100 / 100; u16 *p; if ((u32)x > 239u || !ON(x) || front(x, y)) continue; p = &band[(y - y0) * 240 + x];
        if (e < 100) { *p = add565((u16)dim565(*p, 9), dy < -5 && e > 72 ? rgb(34, 46, 54) : rgb(9, 13, 17)); if (dx > -26 && dx < 26 && dy > -4 && dy < 5) { const u32 c = (u32)(dx + 200 + (i32)(F.t >> 2)), h = h32(c / 5u * 7u + (u32)(dy + 4) / 3u); if (c % 5u && (dy + 4) % 3) { const i32 l = (int)(h & 3u) * 38 * pw_ >> 3; *p = add565(*p, h >> 4 & 1u ? rgb(l, l * 5 / 8, l / 3) : rgb(l / 3, l * 3 / 4, l)); } } }
        else if (dx * S.flyp < -34 && dx * S.flyp > -46 && dy > -9 && dy < 9) *p = (u16)dim565(*p, 12);
        else if (dy >= 10 && dy < 13 && dx > -7 && dx < 7) *p = add565((u16)dim565(*p, 9), rgb(24, 22, 16));
    }
    if (go_.k == 3 && F.t & 16u) { pxb(go_.x - 44 * S.flyp, go_.y - 1, y0, rgb(255, 60, 44)); pxb(go_.x + 1, go_.y + 13, y0, rgb(255, 240, 220)); }
}
#ifndef VERSION_
#define VERSION_ "?"
#endif
static const char *const BIG = "COLD NEON";
static struct { i16 x, y; u8 len; u16 a, b; } rn_[72];      /* (len 200, 201: a flake, far or near) */
static __attribute__((noinline)) void edges(void)      /* for each row, which tiles have the top of something in them (front() here and not above), from the top bit on. Looked for once, when the first snow lies */
{
    i32 y, k, i; for (y = 1; y < 240; y++) { const u32 *f = (const u32 *)&city_[y * 240]; u32 m = 0, e; for (k = 0; k < 15; k++) { for (e = 0, i = 0; i < 4; i++, f++) e |= *f & ~f[-60]; if (e & 0x40404040u) m |= 0x8000u >> k; } edge_[y] = (u16)m; if (!(y & 7)) BREATH(); }
    edge_[0] = 1;
}
static void snow_lies(i32 y0)            /* on what is near, wherever something can lie: along the top of it, and on the walkway */
{
    const i32 L = S.lie >> 4; i32 y, x, k; u32 on = 0; if (!L) return; if (!edge_[0]) edges();
    for (k = 0; k < 15; k++) if (ON(k * 16)) on |= 0x8000u >> k;
    for (y = y0 ? y0 : 1; y < y0 + TH; y++) {
        u16 *const p = &band[(y - y0) * 240]; const i32 d = y > 125 ? deck(y) + 2 : 240; u32 t = edge_[y] & on;
        while (t) { const u8 *f; k = __builtin_clz(t) - 16; t &= ~(0x8000u >> k); f = &city_[y * 240]; for (x = k * 16; x < k * 16 + 16; x++) if (f[x] > 63u && f[x - 240] < 64u) p[x] = add565((u16)dim565(p[x], (u32)(32 - L)), rgb(L * 5, L * 7, L * 9)); }
        for (x = d; x < 240; x++) if (ON(x)) { const i32 a = L - (i32)(h32((u32)(y * 240 + x)) & 7u) - 2; if (a > 0) p[x] = add565((u16)dim565(p[x], (u32)(32 - a)), rgb(a * 3, a * 4, a * 5)); }
    }
}
static struct { const u8 *img; i32 y0; u32 on, on2; } gw;
static void glow_lines(void *arg)        /* she is in front of it; and there is light in her, line by line. Two of these can go at once, each on its own lines of the band */
{
    const rows_t *const r_ = (const rows_t *)arg; const u8 *const img = gw.img; const i32 y0 = gw.y0; const u32 inv = 65536 / CS / CS + 1, on = gw.on, on2 = gw.on2; i32 x, y;
    for (y = r_->from; y < r_->to; y++) {
        BREATH(); const i32 q = y0 + y - G.gy, cy = q >> 2, fy = q & 3, dim_ = (u32)(y0 + y + (i32)(F.ht >> 1)) % 46u >= 3u && ((y0 + y) & 1); u16 *p = &band[y * 240 + G.gx]; const u8 *f4 = &img[y * 240 + G.gx], *sm; if (q < 0 || cy >= GR) continue; sm = &some[cy * 40];
        for (x = 0; x < 40; x++, p += CS, f4 += CS) {
            const u32 w = sm[x]; i32 j, t; if (!w || !((x < 32 ? on >> x : on2 >> (x - 32)) & 1u)) continue; if (go_.k == 1 && train(G.gx + x * CS + 2, y0 + y)) continue;
            const u32 sg = (u32)(G.gx + x * CS - 164) < 24u;      /* (where the red sign is; elsewhere it may be a window in the morning's light) */
            if (w & 1u) { const u8 *c = &mask[cy * 41 + x]; const i32 l = c[0] * (CS - fy) + c[41] * fy, r = c[1] * (CS - fy) + c[42] * fy; u32 v = (u32)(l * CS) * inv; const u32 dv = (u32)(r - l) * inv; if (l | r) for (j = 0; j < CS; j++, v += dv) if (f4[j] < 64) { u32 a = v >> 16; if (FIGV == 5 && sg && (p[j] >> 11) > 16u && (p[j] >> 6 & 31u) + 4u < (p[j] >> 11)) { const u32 c3 = a * 3 > 28 ? 28 : a * 3, f_ = c3 * (32u - a); p[j] = add565((u16)dim565(p[j], 32u - c3), rgb((i32)(18 * f_ >> 10), (i32)(62 * f_ >> 10), (i32)(80 * f_ >> 10))); } else p[j] = (u16)dim565(p[j], 32u - a); } }      /* (the red sign: before that she is as dark as before the haze, or it would shine through her face) */
            for (t = 0; t < HUES; t++) if (w >> t & 2u) {
                const u8 *c = &hue[t][cy * 41 + x]; const i32 l = c[0] * (CS - fy) + c[41] * fy, r = c[1] * (CS - fy) + c[42] * fy; u32 z = (u32)(l * CS) * inv; const u32 dz = (u32)(r - l) * inv;
                for (j = 0; j < CS; j++, z += dz) { u32 v = (z + ((u32)((j + y) & 1) << 15)) >> 16; if (dim_) v = v * 3 >> 3; if (v && f4[j] < 64) p[j] = addx(p[j], tint[t][v & 31u]); }
            }
        }
    }
}
static void nothing(void)                /* the night is over: a dark screen, sent once */
{
    u32 k, y, any = 0; sent = tiles = made = 0; for (k = 0; k < 225; k++) any |= thash[k]; if (!any) return;
    for (k = 0; k < 240 * TH; k++) band[k] = 0; for (y = 0; y < 15; y++) lcd_run(0, y, 15, band); sent = 115200u; tiles = 225; for (k = 0; k < 225; k++) thash[k] = 0; cwas = 0xFFFFFFFFu;      /* (and then all of it again) */
}
/* at the start, before the city: who made it. A light passes over the letters, what trails behind them grows out of them, the floor comes, then the red light goes on. The rest goes dark, and the light draws itself out into the sign that hangs in the city.
 * The picture is kept packed like the city, unpacked where that will be, and shown in the city's colour table; so it takes no memory. A key or a button, and it is over */
#define LOGO_T (CTL * 39 / 10)
#define LOGO_M (CTL * 32 / 10)            /* from here on it is only the light */
static u32 logo_t;  /* when the city began; how long the logo has been there, in 320ths of a second: by the pictures' clock, so that it ends even if there is no sound */
static i32 ease(i32 a, i32 from, i32 len, i32 to) { const i32 q = clampi((a - from) * 256 / len, 0, 256); return (q * q >> 8) * (768 - 2 * q) / 256 * to >> 8; }      /* 0..to, softly at both ends */
static void logo_out(i32 t_)              /* t_, 0..256: from the light to the sign. A box with round corners; when it is where the sign hangs, it turns into it */
{
    const i32 q = ease(t_, 0, 196, 256);
    static const i16 W_[4] = {-2, 0, 1, -1}; const i32 cx = (190 * 16 + 8) * (256 - q) / 256 + 177 * q / 16, hw = 19 * 16 - 13 * q / 16, top = (88 * (256 - q) + sign_out() * q) / 16, bot = (126 * (256 - q) + SG_B * q) / 16, cy = (top + bot) / 2, hh = (bot - top) / 2, cr = hw < hh ? hw * (256 - q) >> 8 : hh * (256 - q) >> 8, mx = clampi((t_ - 184) * 5, 0, 256); i32 y0, x, y, c;
    for (y0 = 32; y0 < 128; y0 += TH) {
        const u8 *const s = cband((u32)y0 / TH); for (x = 0; x < 240 * TH; x++) band[x] = 0;
        for (y = 0; y < TH; y++) { i32 e = 0; for (x = 144; x < 232; x++) {
            i32 dx = x * 16 + 8 - cx, dy = (y0 + y) * 16 + 8 - cy, d, v[3], g; const i32 ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, ox = ax > hw - cr ? ax - hw + cr : 0, oy = ay > hh - cr ? ay - hh + cr : 0;
            d = ox * ox + oy * oy; while (e * e < d) e += 4; while (e >= 4 && (e - 4) * (e - 4) >= d) e -= 4; d = ox | oy ? e - cr : ax - hw > ay - hh ? ax - hw : ay - hh; if (!(ox | oy) && d < -99) d = -99;      /* 16ths of a pixel to its edge */
            g = clampi(8 - d, 0, 16); { const i32 h = clampi(224 - d, 0, 224) * (320 - q) / 320, r_ = clampi(256 - (dx * dx + (dy + 60) * (dy + 60)) / 420, 0, 256) * (256 - q) >> 8; static const i16 A[3] = {214, 34, 30}, B[3] = {246, 152, 139}, H[3] = {74, 12, 12}, R[3] = {38, 44, 38};
                for (c = 0; c < 3; c++) { const i32 in = A[c] + ((B[c] - A[c]) * q >> 8) + (R[c] * r_ >> 8), out = H[c] * (h * h >> 8) / 196; v[c] = (in * g + out * (16 - g)) >> 4; } }
            { const u32 t = (u32)(x - 166) < 22u && y0 + y >= sign_out() && y0 + y < SG_B ? sign_px(s[y * 240 + x]) : 0; const i32 n = W_[(x & 1) | (y & 1) << 1];
              band[y * 240 + x] = (u16)rgb((v[0] * (256 - mx) + (i32)(t >> 11 << 3) * mx >> 8) + (mx < 256 && v[0] > 4 ? n : 0), (v[1] * (256 - mx) + (i32)(t >> 5 << 2 & 255) * mx) >> 8, (v[2] * (256 - mx) + (i32)(t << 3 & 255) * mx) >> 8); }
        } BREATH(); }
        lcd_run(9, (u32)y0 / TH, 6, &band[144]); sent += 3083u; tiles += 6; lcd_pump();
    }
}
static u32 logo(void)
{
    static u32 shown; static u8 dark_; const i32 a = (i32)(logo_t * CTL / 320u); i32 k, y0, c, p; u16 *const C = cpal[0][0];
    if (born >= 0) return 0; logo_t += pic_dt;
    if (a >= LOGO_T || M.keys || ui.down) { born = M.age; shown = 0; dark_ = 0; for (k = 0; k < 15; k++) cityn_[k] = 0; for (k = 0; k < 225; k++) thash[k] = 0; cwas = 0xFFFFFFFFu; return 0; }
    sent = tiles = made = 0;
    if (a >= LOGO_M) {
        if (!dark_) { dark_ = 1; for (k = 0; k < 15; k++) cityn_[k] = 0; for (k = 0; k < 240 * TH; k++) band[k] = 0; for (k = 0; k < 15; k++) lcd_run(0, (u32)k, k > 1 && k < 8 ? 9 : 15, band); sent = 115200u; }
        logo_out(clampi((a - LOGO_M) * 256 / (LOGO_T - LOGO_M - CTL / 12), 0, 256)); return 1;
    }
    {   const i32 at = ease(a, CTL / 12, CTL * 9 / 10, 1) + (a - CTL / 12) * 400 / (CTL * 9 / 10), tr = clampi((a - CTL * 6 / 10) * 280 / (CTL * 8 / 10), 0, 280), fl = ease(a, CTL, CTL * 7 / 10, 32), l = clampi((a - CTL * 17 / 10) * 32 / (CTL / 7), 0, 32), out = 32 - ease(a, LOGO_M - CTL * 6 / 10, CTL * 5 / 10, 32);
        static const u8 LV[8] = {0, 9, 22, 32, 32, 32, 32, 32}, WH[8] = {0, 30, 90, 150, 96, 50, 20, 0}; u8 lvl[240 + 84 + 8]; const u32 now = 1u + (u32)(clampi(at, 0, 511) | tr << 9) * 31u + (u32)(fl << 6 | l) * 40503u + (u32)out * 77773u;
        if (now == shown) return 1; shown = now;
        for (p = 0; p < 8; p++) for (k = 0; k < 256; k++) {                                          /* each colour, as far as the light has come (8), in two that are woven: half a step between them */
            const i32 t = LOGO_PRT[k], g = (t == 0 || t == 254 ? LV[p] : t == 255 ? fl : clampi((tr - t) * 32 / 60, 0, 32)) * (t == 254 && l ? 32 : out) >> 5, w = t == 0 || t == 254 ? WH[p] * out >> 5 : 0; i32 v[3];
            for (c = 0; c < 3; c++) { v[c] = (LOGO_PAL[k * 3 + c] * (32 - l) + LOGO_PAL[768 + k * 3 + c] * l) * g >> 10; v[c] += (255 - v[c]) * w >> 8; }
            if (g < 7) v[1] = v[1] & ~7;      /* (the screen has more greens than reds: nearly dark, all would look green) */
            C[p * 512 + k] = (u16)rgb(v[0], v[1], v[2]); C[p * 512 + 256 + k] = (u16)(g ? rgb(v[0] + 4, v[1] + 2, v[2] + 4) : 0);
        }
        for (k = 0; k < (i32)sizeof lvl; k++) lvl[k] = (u8)clampi((at - k) / 11 + 1, 0, 7);
        for (y0 = 0; y0 < 240; y0 += TH) {
            const u8 *s; i32 x, y; const i32 b = y0 / TH; if (!cityn_[b]) { unlz4(LOGO_Z + LOGO_ZO[b], LOGO_Z + LOGO_ZO[b + 1], &city_[y0 * 240]); cityn_[b] = 1; } s = &city_[y0 * 240];
            for (y = 0; y < TH; y++) { const u8 *const L = &lvl[(y0 + y) * 84 / 240 + (y & 1) * 5]; const u32 e = y & 1 ? 256 : 0, o = 256 - e; u16 *q = &band[y * 240]; for (x = 0; x < 240; x += 2, s += 2, q += 2) { q[0] = C[L[x] * 512u + e + s[0]]; q[1] = C[L[x + 3] * 512u + o + s[1]]; } BREATH(); }
            lcd_run(0, (u32)b, 15, band); sent += 7691u; tiles += 15; lcd_pump();
        }
    }
    return 1;
}
static __attribute__((noinline)) void drawn(void)                  /* one frame, from the copy that picture_of made */
{
    static u32 again_; i32 y0, k, n, nr, amt, open, tw = 0, title; u32 up, tt, her, st;
    const u8 *img; u32 she;
    LAP(-1); if (S.asleep) { nothing(); return; } if (logo()) return; for (k = 0; k < 15; k++) cband((u32)k); const i32 age = M.age - born; up = M.keys != 0 || M.quiet < CTL * 2; amt = S.rain >> 8; open = age < CTL * 6 ? age * 256 / (CTL * 6) : 256; Pq = age < CTL * 6 / 5 && S.dark < 2500 ? 2 + age * 5 / CTL / 2 * 2 : S.dark < 2500 ? 8 : S.dark < 11000 ? 6 : S.dark < 18000 ? 4 : S.dark < 27000 ? 2 : 0; she = Pq > 0 && !gone_; const i32 wet_ = amt * (256 - S.snw) >> 8, all_ = S.snw ? 8 + (S.snw * 7 >> 5) : 0;
    if (S.stut) tt = F.t - 3u + again_++ % 3u, F.tq = tt * 16u; else { F.tq = F.tm; tt = F.tq >> 4; F.t = tt + 1u; { const i32 d = (i32)pic_dt * (16 + S.tr) / 16; F.tm = d < 0 && F.tm < (u32)-d ? 0 : F.tm + (u32)d; } again_ = 0; }                       /* the sound says itself again, and so does what is seen */
    F.due += steps; if (F.due > 6u) F.due = 6u;
    F.busy = F.lite != 0; { const u32 pg = ui_is(); behind = pg > UI_ALONE && pg != UI_N + 1 + B_GLO && pg != UI_N + 1 + B_REC; } F.lite = she != F.shown ? 0 : !F.lite ? behind || pic_dt > 19u : F.lite == 1 && pic_dt > 24u ? 2 : 0; her = !F.lite; F.shown = (u8)she;                                       /* too much to do for 16 pictures a second: she, who is the most work, is drawn in every other one. The rain and the lights are in all of them */
    for (k = 0; k < 225; k++) { was_[k] = oth_[k]; touch[k] = 0; }
    /* where she looks */
    if (her) { for (st = 0; st < F.due; st++) {
    F.idle += up ? 0 : 1;
    {   i32 sway = sinq((u32)F.idle * 9200000u), full = F.idle % (FIGV ? 4500 : 1500), yaw = sway * (FIGV == 5 ? 5200 : FIGV ? 10500 : 17000);                                          /* about 47 degrees each way; now and then all the way round */
        if (FIGV != 5 && full > (FIGV ? 4200 : 1200)) { i32 q = (full - (FIGV ? 4200 : 1200)) * 32767 / 300, e = (32767 - sinq((u32)q * 65536u + 0x40000000u)) >> 1; yaw = (i32)((u32)yaw + (u32)e * 131072u); }
        if (FIGV == 5) F.yaw = sway * 2400; else if (up) F.yaw = follow(F.yaw, 0, 9); else { i32 d = (i32)((u32)yaw - (u32)F.yaw); F.yaw = (i32)((u32)F.yaw + (u32)(d / 14)); }
        F.hyaw = follow(F.hyaw, FIGV == 5 ? sinq((u32)F.idle * 14300000u) * 700 : up ? sinq(tt * 21000000u) * 1500 : sinq((u32)F.idle * 14300000u) * 7000, 10); }
    F.pitch = follow(F.pitch, up && FIGV != 5 ? -34 : 26 + (sinq(tt * 17000000u) >> 12), 7);
#if FIGV == 5
    pose_step(up);
#endif
    F.look = follow(F.look, up ? 256 : FIGV ? 170 : 70, 6);
    if (!F.blink && prn(90) == 0) F.blink = 5; if (F.blink) F.blink--;
    F.lid = F.blink > 1 ? 0 : FIGV || up ? 256 : 120;
#if EYES
    {   /* she shuts her eyes while a chord goes, and opens them on the next. A glass note makes her blink. A key: she looks at once */
        static i32 lid, wink, rest_; static u8 bell_; const i32 left = M.len - M.t; const u32 going = !S.pause && !up && (left < CTL * 5 / 4 || M.t < CTL / 2);
        if (M.bellat != bell_) { bell_ = M.bellat; if (!wink && !rest_ && !going && lid > 250) wink = 1; }
        if (rest_) rest_--;
        if (up) { wink = 0; lid = clampi(lid + 64, 0, 256); } else if (going) { wink = 0; rest_ = 70; lid = clampi(lid - 11, 0, 256); }
        else if (wink) { lid = clampi(lid - 26, 0, 256); if (!lid) { wink = 0; rest_ = 90; } }
        else lid = clampi(lid + (rest_ > 70 ? 14 : 8), 0, 256);
        F.lid = lid * lid / 256 * (768 - 2 * lid) / 256;                      /* (it starts and ends softly) */
    }
#endif
    F.warm = follow(F.warm, clampi(S.padl >> 7, 0, 256), 4); F.hair = follow(F.hair, clampi(S.hallv >> 4, 0, 256), 4);
    if (M.hit > F.hitw + 9000) { F.rip = 256; F.ripy = G.oy + 46; }      /* (hit: a key has just gone down) */
    F.hitw = M.hit; if (F.rip) { F.ripy -= 7; F.rip = F.ripy < G.oy - 90 ? 0 : F.rip - F.rip / 24; }
    if (F.chw != M.ch) { F.chw = M.ch; if (age > CTL * 8) F.undo = 3400; } F.undo -= F.undo / 9 + (F.undo > 0); F.bell = (u32)clampi(S.belll >> 9, 0, 60);
    k = S.drift >> 8; n = open < 256 ? (256 - open) * 120 : 0; F.scat = follow(F.scat, n + (k ? 1000 + k * 85 + k * k / 12 : 0) + (k * (M.hit >> 8) >> 1) + F.undo, 3);
    } F.due = 0;
    F.glitch = (u8)(k > 30 && prn(400) < (u32)k ? 3 + prn(7) : 0); F.gy = 20 + (i32)prn(180);
    if (S.sur && prn(2)) F.glitch = (u8)(5 + prn(9));
    }
    if (her) {
        G.oy = OY + (FIGV == 5 ? 0 : sinq(F.tq * 1437500u) * 3 >> 16); G.gy = G.oy - GU; if (FIGV == 5) G.ox = OX + (her_at() >> 8), G.fx = (her_at() & 255) * 330, G.gx = clampi(G.ox - 80, 0, 80); F.ht = F.t; if (she) { figure(); lcd_pump(); eyes_at(); } LAP(0); craft_at(); craft_shines();
        for (k = 0; k < 225; k++) { was_[k] |= her_[k]; her_[k] = touch[k]; touch[k] = 0; }
    }
    luts(her);
    const u32 pg_ = ui_is(), read_ = pg_ == UI_ALL || pg_ == UI_USB || pg_ == UI_OWN || (pg_ == UI_NOW && ui.home) || (pg_ > UI_N && PG[pg_ - UI_N - 1u].r[0].q == Q_PICK);      /* (a page full of words stays whole) */
    for (ntear = 0; !read_ && ntear < (S.stut ? (S.fxl & 6u ? prn(6) == 0 : 2u) : S.sur ? prn(3) == 0 : 0u); ntear++) {      /* a strip of the picture slips sideways */
        tear[ntear].row = (i16)(pg_ == UI_ALONE ? prn(15) : pg_ == UI_NOW ? 6 + prn(4) : 4 + prn(4));      /* (not through what there is to read) */ tear[ntear].a = (i16)prn(10); tear[ntear].b = (i16)(tear[ntear].a + 3 + (i32)prn(10)); tear[ntear].by = (i16)(prn(2) ? 3 + prn(12) : 237u - prn(12));
        mark(0, tear[ntear].row * TH, 239, tear[ntear].row * TH + 15);
    }
    alive(tt);
    somebody();
    if (lab.t > 0) mark(0, 192, 239, 239);
    if (ttl_cut < 0 && age < TTL_ && (M.keys || ui.down || lab.t > 0 || ui_is() > UI_ALONE)) ttl_cut = age;
    title = ui_is() <= UI_ALONE ? ttl_is(age) : 0;
    if (title || (ui.page == UI_ALONE && M.title > 0)) mark(0, 200, 239, 239);
    ui_words();
    for (nr = k = 0; k < all_ && nr < 72; k++) {      /* snow: slowly, this way and that */
        const u32 r = h32((u32)k + 977u), near_ = k % 4 == 0, fq = F.tq * (near_ ? 6u + (r & 3u) : 3u + (r & 3u)); const i32 q = (i32)((fq >> 6 & 0xFFFFFu) + (r >> 8 & 511u)), y = q % 256 - 8, x = (i32)(h32((u32)k * 37u + (u32)(q / 256)) % 256u) - 8 + (sinq(fq * 160000u + r) >> 12), c = near_ ? 230 : 150; u32 col;
        if ((r >> 24) >= (u32)S.snw || (u32)x > 239u || (u32)y > 239u || (!near_ && front(x, y))) continue;
        col = rgb(c * 7 / 8, c * 15 / 16, c); rn_[nr].x = (i16)x; rn_[nr].y = (i16)y; rn_[nr].len = (u8)(200u + near_); rn_[nr].a = (u16)col; rn_[nr++].b = (u16)dim565(col, 12); mark(x - 1, y - 1, x + 1, y + 1);
    }
    for (k = 0; k < 8 + amt * 34 / 127 && nr < 44; k++) { if ((h32((u32)k + 1977u) & 255u) < (u32)S.snw) continue;     /* rain in the city: every third drop is near, long and bright; the wind has it */
        u32 r = h32((u32)k + 77u), near_ = k % 3 == 0; i32 v = near_ ? 24 + (i32)(r & 7u) : 12 + (i32)(r & 7u), len = near_ ? 13 + (i32)(r >> 4 & 7u) + amt / 10 : 5 + (i32)(r >> 4 & 3u) + amt / 24, q = (i32)((F.tq * (u32)v >> 4) + (r >> 8 & 511u)), y = q % 300 - 34, x = (i32)(h32((u32)k * 31u + (u32)(q / 300)) % 270u) - 24 + y / 7, c = near_ ? 40 + amt / 3 : 26 + amt / 5; u32 col = rgb(c * 3 / 4, c, c * 9 / 8);
        if (y + len < 0 || y > 239 || x > 239 || x + len / 7 < 0) continue;
        rn_[nr].x = (i16)x; rn_[nr].y = (i16)y; rn_[nr].len = (u8)len; rn_[nr].a = (u16)dim565(col, 15); rn_[nr++].b = (u16)dim565(col, 28);
        mark(x, y, x + len / 14, y + len / 2); mark(x + len / 14, y + len / 2, x + len / 7, y + len);
    }
    wet(tt, wet_); smoke_at(); craft_at(); if (cr.on) mark(cr.x - 20, cr.y - 14, cr.x + 20, cr.y + 14); flats(tt); tube(tt); events_at(); F.n++;
    for (k = 0; k < 225; k++) { oth_[k] = touch[k]; if (her) touch[k] |= her_[k]; }
#ifdef EVERYTHING
    mark(0, 0, 239, 239);                /* (test/dirty.c: is what isn't drawn again really as it was?) */
#endif
    LAP(1); sent = tiles = made = 0;
    for (y0 = 0; y0 < 240; y0 += TH) {
        const u8 *row = &touch[y0 / TH * 15], *old = &was_[y0 / TH * 15]; u32 any = 0; trow = row; told = old; img = &city_[y0 * 240];
        for (k = 0; k < 15; k++) if (row[k] | old[k]) {                 /* the city, where anything is or was */
            const u8 *c = &img[k * 16]; u32 *p = (u32 *)&band[k * 16]; i32 j, i; any = 1; made++; if (k & 1) lcd_pump(); else BREATH();
            if (glows) { const u8 *A = &lm[y0 / TH][k], *C = A + 16; if (A[0] | A[1] | C[0] | C[1]) {       /* her light: which of the eight, two pixels at a time, woven */
                for (j = 0; j < TH; j++, c += 240, p += 120) { static const u8 W[4] = {0, 8, 12, 4}; i32 l = A[0] * (16 - j) + C[0] * j, r = A[1] * (16 - j) + C[1] * j, st = (r - l) / 8;
                    for (i = 0; i < 8; i++, l += st) { const u16 *a = cpal[((l >> 4) + W[(i & 1) | (j & 1) << 1]) >> 4][(j & 1) << 1]; p[i] = a[c[i * 2]] | (u32)a[128 + c[i * 2 + 1]] << 16; } }
                continue; } }
            for (j = 0; j < TH; j++, c += 240, p += 120) { const u16 *a = cpal[0][(j & 1) << 1], *b = a + 128; for (i = 0; i < 8; i++) p[i] = a[c[i * 2]] | (u32)b[c[i * 2 + 1]] << 16; }
        }
        LAP(2); if (!any) continue;
        lcd_pump(); flats_in(y0); tube_in(y0); snow_lies(y0); events_in(y0); smoke(y0); LAP(3); if (cr.on | cr.lit) craft_light(y0); if (cr.on) craft(y0); LAP(4);
        somebody_in(y0);
        sparks(y0);
        for (k = 0; k < nr; k++) { i32 x = rn_[k].x, y = rn_[k].y, len = rn_[k].len, j; if (len > 199) { px(x, y, y0, rn_[k].a); if (len > 200) { px(x - 1, y, y0, rn_[k].b); px(x + 1, y, y0, rn_[k].b); px(x, y - 1, y0, rn_[k].b); px(x, y + 1, y0, rn_[k].b); } continue; } if (y + len < y0 || y > y0 + TH) continue; for (j = 0; j < len; j++) px(x + j / 7, y + j, y0, j > len / 2 ? rn_[k].b : rn_[k].a); }
        lcd_pump(); lands(y0, wet_); lens(y0); LAP(5); lcd_pump();
        if (she) {
            u32 i; i32 x; static rows_t a_ = {0, TH / 2}, b_ = {TH / 2, TH}; gw.img = img; gw.y0 = y0; gw.on = gw.on2 = 0;
            for (x = 0; x < 40; x++) if (ON(G.gx + x * CS) | ON(G.gx + x * CS + 3)) { if (x < 32) gw.on |= 1u << x; else gw.on2 |= 1u << (x - 32); }
            if ((gw.on | gw.on2) && y0 + TH > G.gy && y0 < G.gy + GR * CS) { if (JOB_RUN(glow_lines, &b_)) { glow_lines(&a_); if (JOB_WAIT()) glow_lines(&b_); } else { glow_lines(&a_); glow_lines(&b_); } }
            for (x = y0 ? -1 : 0; x < 1; x++) for (i = bhead[y0 / TH + x]; i != NONE_; i = pp[i].next & NONE_) {      /* (the band above's too: what hangs down from it) */
                i32 yy = pp[i].y - y0; u32 lv, gr, col; i32 p; if ((x && yy < -5) || !ON(pp[i].x) || train(pp[i].x, pp[i].y)) continue;
                lv = pp[i].c & 15u; gr = (u32)pp[i].c >> 4; if (FIGV == 5 && pp[i].next >> 15) gr = 16u | (gr & 7u); col = lut[gr][lv]; p = yy * 240 + pp[i].x;
#define AT(dx, dy, c) do { if ((u32)(yy + (dy)) < TH) { u16 *q_ = &band[p + (dy) * 240 + (dx)]; *q_ = addx(*q_, c); } } while (0)
                AT(0, 0, col);
                if ((gr & 7u) > 2u && lv > 7u) AT(0, 1, lut[gr][lv >> 1]);
            }
            eyes(y0);
        }
        LAP(6); lcd_pump(); ui_draw(y0); lcd_pump();
        if (title && y0 >= 176) { tw = T_L(0, 0, 5, BIG, 0, 0, 0) - 5; T_L(120 - tw / 2, 200, 5, BIG, (u32)title, y0, 1); tw = T_S(0, 0, 2, VERSION_, 0, 0, 0) - 2; T_S(120 - tw / 2, 224, 2, VERSION_, (u32)title / 2u, y0, 1); }
        else if (lab.t > 0 && y0 >= 192 && uw.shown != UI_ALL + 1) {
            i32 a = lab.t > 8 ? 32 : lab.t * 4; tw = T_S(0, 0, lab_sp(), lab.s, 0, 0, 0) - 2; T_S(120 - tw / 2, lab.d ? 205 : 212, lab_sp(), lab.s, (u32)a, y0, 1); if (lab.d) { tw = T_S(0, 0, 1, lab.d, 0, 0, 0) - 1; T_S(120 - tw / 2, 221, 1, lab.d, (u32)a * 5u / 8u, y0, 1); }
            if (lab.val >= 0) for (k = 0; k < 96; k++) px(72 + k, 230, y0, dim565(0xF71C, (u32)(k * 127 / 96 < lab.val ? a : a / 5)));
        } else if (ui_is() == UI_ALONE && M.title > 0 && page_in() >= 0 && y0 >= 192) { i32 a = clampi(M.title * 32 / (CTL * 2), 0, 26); a = clampi(a, 0, (CTL * 7 - M.title) * 32 / CTL); tw = T_S(0, 0, 3, MV[M.mv].name, 0, 0, 0) - 3; T_S(120 - tw / 2, 218, 3, MV[M.mv].name, (u32)a, y0, 1); }
        for (u32 t = 0; t < ntear; t++) if (tear[t].row * TH == y0) for (n = tear[t].a; n < tear[t].b && n < TH; n++) { static u16 was[240]; u16 *p = &band[n * 240]; for (k = 0; k < 240; k++) was[k] = p[k]; for (k = 0; k < 240; k++) p[k] = was[(k + tear[t].by) % 240]; }
        LAP(7); for (n = -1, k = 0; k <= 15; k++) {                             /* only what changed; tiles side by side go as one */
            u32 now = 0;
            if (k < 15 && (row[k] | old[k])) {
                BREATH(); u32 h = 2166136261u; i32 i, j; const u32 *p = (const u32 *)&band[k * 16];
                for (j = 0; j < TH; j++, p += 120) { for (i = 0; i < 8; i++) h = (h ^ p[i]) * 16777619u; h ^= h >> 15; }
                if (thash[y0 / TH * 15 + k] != h) { thash[y0 / TH * 15 + k] = h; now = 1; tiles++; }
            }
            if (now && n < 0) n = k;
            if (!now && n >= 0) { lcd_run((u32)n, (u32)(y0 / TH), (u32)(k - n), &band[n * 16]); sent += 512u * (u32)(k - n) + 11u; n = -1; }
        }
        LAP(8);
    }
}
#undef M
#undef S
#undef lab
#undef ui
#undef own
#undef oh
static void picture(void) { picture_of(); drawn(); }
