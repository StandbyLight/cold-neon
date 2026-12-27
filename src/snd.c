/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* COLD NEON's sound: whole numbers only, as the FM-1 has to have it. A block is 64 frames of 44.1 kHz.
 *   saw voices (two detuned saws and a sine under them, a 24 dB filter that opens and closes with each note) -> ensemble -> hall
 *   a reed (a pulse whose width wanders), a choir (saws through two vowels), an organ (four sines), worn electric keys and a plucked wire (FM), a bamboo flute (a sine and breath)
 *   glass (two-operator FM), a hum (a sine that breathes), the bass, a drum far away
 *   the hall: eight lines at 22.05 kHz, long and dark; a tape echo; the rain (a recording); what passes; thunder */
#define HOT static inline __attribute__((always_inline))      /* the smallest things, done a million times a second: never a call */
#define ARRN(a) (sizeof(a) / sizeof((a)[0]))
static u32 dice = 1;
HOT u32 rnd(void) { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return dice; }
static u32 rn(u32 n) { return (u32)(((uint64_t)rnd() * n) >> 32); }
HOT i32 clampi(i32 v, i32 a, i32 b) { return v < a ? a : v > b ? b : v; }
HOT i32 mq15(i32 a, i32 b) { return (i32)(((i64)a * b) >> 15); }
/* The FM-1's processor now and then gets a bit wrong where it multiplies into 64 bits right beside loads of 16 (felucca-bsp, docs/CPU.md). So: no such loads in the loops of the sound (the sine is kept in memory, 32 bits wide, which is quicker too),
 * and where both fit in 16 bits, or the product in 32, the plain multiply. Every result is the same */
HOT i32 m32(i32 a, i32 b) { return a * b >> 15; }                       /* |a * b| < 2^31 */
HOT i32 m25(i32 a, i32 b) { return ((a >> 10) * b + ((a & 1023) * b >> 10)) >> 5; }      /* mq15 for |a| < 2^26, 0 <= b < 2^15, or |a| < 2^25 and b up to 2^16: in two plain ones */
/* x / 2^k, towards nothing, as '/' does it: built small, the FM-1's compiler makes a real division of it, which takes ten times as long */
HOT i32 over(i32 x, u32 k) { return (x + (i32)((u32)(x >> 31) >> (32u - k))) >> k; }
#define BLK_K 6u
typedef char blk_is_64[BLK == 1 << BLK_K ? 1 : -1];
static i32 SINE[1025];
static i32 HL[8];                        /* how long each line of the hall is (HLEN) */
static void sine_in(void) { u32 k; for (k = 0; k < 1025; k++) SINE[k] = SIN[k]; for (k = 0; k < 8; k++) HL[k] = HLEN[k]; }
HOT i32 sinq(u32 ph) { const i32 *t = &SINE[ph >> 22]; i32 a = t[0]; return a + (((t[1] - a) * (i32)(ph >> 7 & 32767)) >> 15); }
/* a pitch in 1/4096 semitones -> what the phase moves by each frame */
static u32 inc_of(i32 p)
{
    u32 o, r, i, f, m;
    if (p < 0) p = 0;
    if (p > 130 * 4096) p = 130 * 4096;
    o = (u32)p / 49152u; r = (u32)p % 49152u; i = r >> 8; f = r & 255u;
    m = P2[i] + (((P2[i + 1] - P2[i]) >> 8) * f);
    return (u32)(((uint64_t)(796254u << o) * m) >> 30);
}
static i32 cut_of(i32 p) { i32 i; p = clampi(p, 0, 139 * 4096); i = p >> 12; return CUT[i] + (((CUT[i + 1] - CUT[i]) * (p & 4095)) >> 12); }

enum { SAW, GLASS, HUM, BASS, DRUM, REED, CHOIR, ORGAN, BAMBOO, TINE, WIRE };
#define STRUCK(k) ((k) == GLASS || (k) >= TINE)      /* it is struck and dies away: ix is how loud it is, not e */
enum { V_PAD = 0, V_LEAD = 5, V_BASS = 6, V_BELL = 7, V_KEY = 11, NV = 16, NG = 4 };     /* who has which voice: 5 pad, 1 lead, 1 bass, 4 glass, 5 keys; and four where a note goes to die that had to make room */
typedef struct {
    u8 on, kind, gate, scoop;
    i32 p, to;                           /* the pitch now and where it slides to, 1/4096 semitones */
    i32 slide;                           /* how fast: a share of what is left, Q15 a block */
    u32 ph1, ph2, ph3;
    i32 e, atk, rel;                     /* 0..1 << 20, by so much a block */
    i32 fe, fatk, fdec;                  /* the filter's own */
    i32 amt, base;                       /* 1/4096 semitones: how far it opens, from where */
    i32 s1, s2, s3, s4, last;
    i32 lev, pan, send;                  /* Q15 */
    i32 vib, age;                        /* blocks */
    i32 ix, det;
    i32 ll, lr, dl, dr; u8 cut;          /* what it gave last; a new note on it starts from there and not with a step */ i32 soft, damp; u32 vph, vfast; i32 lean; u8 mine, drop, last_;                 /* struck glass: blocks until it is all there */
} voice_t;
static voice_t vv[NV + NG];
static i32 vg[8] = {4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096}, vgt[8] = {4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096};     /* the volumes, Q12: chords, tune, bass, the player, rain, the city, glass, what passes (thunder too) */
static struct {
    i32 hall, rain, glow, drift, vol, rec;    /* the knobs, 0..127, as they are now (they follow softly), << 8 */
    i32 wow; i32 wowt;                   /* the tape's pitch */
    u8 freeze, pause;                    /* pause: PLAY was tapped, the band is off. Keys, rain, city's traffic and effects go on */
    u8 solo;                             /* (but the tune was asked for) */
    i32 bf, tf;                          /* how much there is of the band, and of its tune and bells: 0..4096 */
    i32 back, backt, town, townt;        /* how much of the chords and of the street is left out now, and on its way to: 0..4096 */
    i32 shut, lift;                      /* how far the players have closed down, and how much brighter they are once they have opened again: 0..32767 (score.c) */
    i32 arc;                             /* how far into the evening's own swell, 0..32767 */
    i32 padl, hallv, leadl, belll;       /* what is heard, for the picture: Q15 or so */
    i32 thunder, flash; u32 thp;
    u8 sky, pas;                         /* what GLO and REC bring: chosen with SELECT while they are held (box.c) */
    i32 lt, ld, fl1, fl2, lg; u32 lseed; /* lightning: blocks since it struck, how far away it is 0..255, its light and what is left of it in the clouds, when it strikes again */
    i32 sign, beam;                      /* a sign that goes bad, a searchlight: blocks left */
    u8 point;                            /* she is to lean down and point (far.c) */
    i32 fly, flyp, flyT; u8 flyk;        /* somebody or something passes: blocks left, which way, of how many, what (0 a car, 1 the metro, 2 a siren, 3 an airship) */
    i32 root, ct[2];                     /* the chord's own low note, and two of its others: what passes is in tune with it */
    u32 fx, fxl;                         /* HOME's punches that are on now, and those of them that stay (power.c pw_of) */
    i32 fade;                            /* 0..32768: PLAY */
    i32 sl, slT; u8 sli, slg, asleep, lev[8];      /* the night's end (box.c sleep_goes): blocks left, of how many; which of the times; how many have gone home; it is over. lev: how loud each of the volumes' parts is now, 0..181 */
    i32 dawn, early, snow, snw, lie; u8 bye, snat;   /* the night (box.c night_goes): how far the sky has lifted, 0..32767, and that it does so before its time, blocks left; snow: blocks left, how much falls, how much lies, 0..256; the battery is nearly empty: 1 she goes home, 2 the sign goes out too; the minute of this night it snows by itself, 0 not at all */
    i32 dark, wake; u8 out, stut, sur, fog, wob; i16 tr;      /* HOME (power.c). The city's power: 0 all of it .. 32767 none; blocks since it is back, counted down; it is being taken away; something goes round; it is not itself; the air, 0..24; she sways, pixels; how much faster (+) or slower than time the picture goes, sixteenths */
} S;

static u32 v_vol(const voice_t *v, u32 vi) { return v->mine > 7 ? v->mine - 8u : v->mine ? 3 : vi < V_LEAD ? 0 : vi == V_LEAD ? 1 : vi == V_BASS ? 2 : vi < V_KEY ? 6 : 3; }      /* which of the volumes is its own */
static u8 tight;                         /* the FM-1 has much to do (fm1/main.c) */
static void v_leave(voice_t *v)          /* another note wants this voice: the old one is gone in 12 ms, beside it. That is work for one more: when time is short, only its last value runs out, within the new one (give) */
{
    static u32 at; voice_t *g; i32 k, l, r; if (!v->on || v->drop) return; if (!v->age) { v->on = 0; return; }      /* (struck twice in one block: nothing has been heard of it, and what it took the voice from is still leaving) */
    if (tight) return;
    g = &vv[NV + (at++ & 3u)]; for (k = 0; k < 3 && g->on; k++) g = &vv[NV + (at++ & 3u)]; l = g->on ? g->ll : 0; r = g->on ? g->lr : 0; *g = *v; g->dl += l; g->dr += r;      /* (all four in use: that one's last value runs out here, and not with a step) */
    g->mine = (u8)(8u + v_vol(v, (u32)(v - vv))); g->gate = 0; g->rel = (1 << 20) / 8; g->last_ = 8; v->on = 0; if (v->kind == TINE || v->kind == WIRE) v->s3 = v->s4 = 0;      /* (what its filter holds goes along: the new note began with it, a tick) */
}
static void v_on(voice_t *v, u32 kind, i32 note, i32 atk_ms, i32 rel_ms, i32 lev, i32 pan, i32 send)
{
    v->cut = v->on; if (!v->on) v->ll = v->lr = v->dl = v->dr = 0;
    if (v->kind != kind) v->e = v->last = v->s1 = v->s2 = v->s3 = v->s4 = 0; else if (!v->on) v->e = 0;      /* (what glass keeps in s1 is a phase: a hum that took it for its filter began with a bang) */
    v->kind = (u8)kind; v->on = 1; v->gate = 1;
    v->p = v->to = note << 12; v->slide = 32767;
    v->atk = (1 << 20) / (atk_ms * CTL / 1000 + 1); v->rel = (1 << 20) / (rel_ms * CTL / 1000 + 1);
    v->fatk = v->atk; v->fdec = (1 << 20) / (atk_ms * 3 * CTL / 1000 + 700);
    v->fe = 0; v->lev = lev; v->pan = pan; v->send = send; v->vib = 0; v->age = 0; v->scoop = 0;
    v->amt = 30 << 12; v->base = 52 << 12; v->det = 300; v->ix = 32767; v->soft = 4; v->mine = 0; v->drop = 0; v->last_ = 0; v->damp = 0; v->vph = 0; v->vfast = 32900000u; v->lean = 0;
}
HOT i32 bl(u32 ph, u32 inc)           /* a saw without its corner */
{
    i32 s = (i32)(ph >> 16) - 32768;
    if (ph + inc >= inc * 2u) return s;                               /* (nearly always: one question instead of two) */
    if (ph < inc) { i32 t = (i32)(ph / ((inc >> 15) + 1)); if (t > 32767) t = 32767; t = 32768 - t; s += (t * t) >> 15; }
    else if (ph > 0u - inc) { i32 t = (i32)((0u - ph) / ((inc >> 15) + 1)); if (t > 32767) t = 32767; t = 32768 - t; s -= (t * t) >> 15; }
    return s;
}
static i32 busl[BLK], busr[BLK], ensl[BLK], ensr[BLK], sndl[BLK], sndr[BLK];
/* a voice makes its block in o, by itself; here it goes where it is heard and to the hall. (In two steps, and all that a loop needs in locals: the FM-1 then keeps it in registers. In one, it fetched and put back every bit of the voice for every frame) */
static i32 v_o[BLK];
static __attribute__((noinline)) void give(voice_t *v, i32 *ol, i32 *or_, i32 gl, i32 gr)
{
    const i32 *o = v_o; i32 *sl = sndl, *sr = sndr, n = BLK, L_, R_, dl = v->dl, dr = v->dr; const i32 send = v->send;
    if (v->cut) { dl = v->ll - mq15(*o, gl); dr = v->lr - mq15(*o, gr); v->cut = 0; }      /* it takes over from a note: from where that was, and not with a step */
    for (; n && dl | dr; n--) {
        dl -= (dl >> 8) + (dl > 0); dr -= (dr >> 8) + (dr > 0); L_ = mq15(*o, gl) + dl; R_ = mq15(*o++, gr) + dr;
        *ol++ += L_; *or_++ += R_; *sl++ += mq15(L_, send); *sr++ += mq15(R_, send);
    }
    v->dl = dl; v->dr = dr;
    for (; n; n--) { L_ = mq15(*o, gl); R_ = mq15(*o++, gr); *ol++ += L_; *or_++ += R_; *sl++ += mq15(L_, send); *sr++ += mq15(R_, send); }
    v->ll = L_; v->lr = R_;
}
static __attribute__((noinline)) void v_run(voice_t *v, u32 vi)
{
    i32 n, a0, a1, am, st, gl, gr; i32 *const o_ = v_o;
    u32 i1, i2, i3, p1, p2, p3;
    i32 pit;
    const i32 vol = vg[v_vol(v, vi)], ln = v->lean;      /* ln: how hard its key is pressed (score.c leans): it swells, opens, trembles a little; what is struck lasts longer */
    if (!v->on) return;
    if (v->drop && (v->lev -= v->drop > 1 ? v->lev / 5 + 160 : v->lev / 12 + 40) <= 0) { v->on = 0; return; }
    a0 = (v->e >> 5); a0 = (i32)(((i64)a0 * a0) >> 15);                 /* its loudness: the square, a swell and not a ramp */
    if (v->gate) { v->e += v->atk; if (v->e > 1 << 20) v->e = 1 << 20; }
    else { v->e -= v->rel; if (v->e <= 0) { v->e = 0; } }
    a1 = (v->e >> 5); a1 = (i32)(((i64)a1 * a1) >> 15);
    if (v->fe >= 0 && v->gate && !(v->scoop & 2)) { v->fe += v->fatk; if (v->fe >= 1 << 20) { v->fe = 1 << 20; v->scoop |= 2; } }
    else { i32 floor_ = v->gate ? 5 << 17 : 0; v->fe -= v->fdec; if (v->fe < floor_) v->fe = floor_; }
    v->p += mq15(v->to - v->p, v->slide);
    if (v->to - v->p < 40 && v->to - v->p > -40) v->p = v->to;
    v->age++;
    pit = v->p + S.wow; if (v->kind >= REED) pit += sinq((u32)v->age * 2300000u + (u32)v->to * 40000u) >> 8;      /* (three cents, slowly: nobody plays quite in tune with a tape) */
    if (v->vib | ln) {                                                  /* it comes late, as a hand does */
        i32 d = clampi((v->age - CTL * 6 / 10) * 24, 0, 32767);
        v->vph += v->vfast; pit += mq15(mq15(sinq(v->vph), v->vib + m32(ln, 1100)), d);
    }
    gl = mq15(v->lev * vol >> 12, 32767 - (v->pan > 0 ? v->pan : 0)); gr = mq15(v->lev * vol >> 12, 32767 + (v->pan < 0 ? v->pan : 0));
    if (ln) { const i32 up = ln * 3 >> 2; gl = clampi(gl + mq15(gl, up), 0, 65000); gr = clampi(gr + mq15(gr, up), 0, 65000); }      /* (5 dB) */
    p1 = v->ph1; p2 = v->ph2; p3 = v->ph3;
    am = a0 << 6; st = a1 - a0;                                        /* Q21, a step a frame */
    if (v->kind == SAW || v->kind == BASS || v->kind == REED) {
        i32 det = v->det + (S.drift >> 5), g = cut_of(v->base + (i32)(((i64)v->amt * (v->fe >> 5)) >> 15) + (v->p - (60 << 12)) / 2 + (S.glow * 5 / 2) + ln + (ln >> 1)), s1 = v->s1, s2 = v->s2, s3 = v->s3, s4 = v->s4, res = v->kind == BASS ? 6000 : 15000;
        i1 = inc_of(pit + det); i2 = inc_of(pit - det); i3 = inc_of(pit - (v->kind == BASS ? 0 : 12 << 12));
        if (v->kind == REED) {                                        /* one pulse: a saw less the same saw a little later. How much later wanders */
            const u32 w = 0x3A000000u + (u32)(sinq((u32)v->age * 900000u + (u32)v->to * 70000u) * 9000); i1 = inc_of(pit);
            res = 9000; for (n = 0; n < BLK; n++) { p1 += i1; o_[n] = (bl(p1, i1) - bl(p1 + w, i1)) >> 1; }
        } else {
            const u32 low = v->kind == BASS ? 1 : 2;
            for (n = 0; n < BLK; n++) { p1 += i1; p2 += i2; o_[n] = (bl(p1, i1) + bl(p2, i2)) >> 1; }
            for (n = 0; n < BLK; n++) { p3 += i3; o_[n] += sinq(p3) >> low; }
        }
        for (n = 0; n < BLK; n++) {
            const i32 x = (o_[n] << 4) - (i32)(((i64)s4 * res) >> 14);
            s1 += (i32)(((i64)(x - s1) * g) >> 15); s2 += (i32)(((i64)(s1 - s2) * g) >> 15);
            s3 += (i32)(((i64)(s2 - s3) * g) >> 15); s4 += (i32)(((i64)(s3 - s4) * g) >> 15);
            o_[n] = (i32)(((i64)(s4 >> 4) * (am >> 6)) >> 14); am += st;
        }
        v->s1 = s1; v->s2 = s2; v->s3 = s3; v->s4 = s4;
        if (!v->e && !v->gate) v->on = 0;
    } else if (v->kind == GLASS) {                                    /* struck, and dying away */
        i32 ix = v->ix, k0 = v->p > 76 << 12 ? 32746 : 32754, k = k0 + m32(32764 - k0, ln);
        i1 = inc_of(pit); i2 = inc_of(pit + 40) * 2; i3 = inc_of(pit + 26 * 4096 + 1500);       /* (an octave up, and a tine that is no harmonic) */
        v->ix = mq15(ix, k); if (!v->gate) v->ix = mq15(v->ix, v->damp ? v->damp : 32600);
        const i32 b = mq15(ix, ix), bb = mq15(b, b), age = v->age, soft_ = v->soft, last_ = v->last_; u32 p4 = (u32)v->s1; const u32 i4 = i1 + (i1 >> 9);
        for (n = 0; n < BLK; n++) {
            i32 m; p1 += i1; p2 += i2; p3 += i3; p4 += i4;
            m = m32(sinq(p2), b) + (m32(sinq(p3), bb) >> 2);
            o_[n] = m32(sinq(p1 + ((u32)m << 14)), ix) + (m32(sinq(p4), ix) >> 1);
        }
        if (age < soft_) for (n = 0; n < BLK; n++) o_[n] = o_[n] * ((age - 1) * BLK + n) / ((soft_ - 1) * BLK);
        for (n = 0; n < BLK; n++) o_[n] >>= 1;
        if (last_) for (n = 0; n < BLK; n++) o_[n] = over(o_[n] * (last_ * BLK - n), BLK_K + 3u);
        v->s1 = (i32)p4;
        if (v->ix < 40 || (v->last_ && !--v->last_)) v->on = 0;
    } else if (v->kind == CHOIR) {                                    /* people, or nearly: from "oo" to "ah" as it swells */
        const i32 op = clampi((v->fe >> 5) + (S.glow >> 1) + (ln >> 1), 0, 32767), f1 = 1550 + mq15(op, 1900), f2 = 3700 + mq15(op, 2100), g = cut_of(v->p + (7 << 12)); i32 b1 = v->s1, l1 = v->s2, b2 = v->s3, l2 = v->s4, br = v->last; const i32 det = 420 + (S.drift >> 5); i1 = inc_of(pit + det); i2 = inc_of(pit - det);
        for (n = 0; n < BLK; n++) { p1 += i1; p2 += i2; o_[n] = ((bl(p1, i1) + bl(p2, i2)) >> 2) + (((i32)(rnd() >> 16) - 32768) >> 5); }
        for (n = 0; n < BLK; n++) {
            const i32 x = o_[n]; i32 h; br += mq15(x - br, g); h = x - l1 - mq15(b1, 4600); b1 += mq15(h, f1); l1 += mq15(b1, f1); h = x - l2 - mq15(b2, 3900); b2 += mq15(h, f2); l2 += mq15(b2, f2);
            o_[n] = (i32)(((i64)((b1 >> 3) + (b2 >> 4) + br) * (am >> 6)) >> 15); am += st;
        }
        v->s1 = b1; v->s2 = l1; v->s3 = b2; v->s4 = l2; v->last = br; if (!v->e && !v->gate) v->on = 0;
    } else if (v->kind == ORGAN) {                                    /* pipes: the note, its octave, the twelfth, the one above that */
        const i32 up = 3000 + mq15(v->fe >> 5, 4200) + (sinq((u32)v->age * 1700000u + (u32)v->to * 30000u) >> 5) + (S.glow >> 2); i1 = inc_of(pit); i2 = inc_of(pit + 90);
        for (n = 0; n < BLK; n++) { i32 o; p1 += i1; p2 += i2; o = (sinq(p1) >> 1) + m32(sinq(p2 * 2u), up) + m32(sinq(p1 * 3u), up >> 1) + m32(sinq(p2 * 4u), up >> 2); o = m32(o, am >> 6); am += st; o_[n] = o; }
        if (!v->e && !v->gate) v->on = 0;
    } else if (v->kind == BAMBOO) {                                   /* breath, and the note that comes out of it */
        i32 s1 = v->s1, s2 = v->s2; const i32 g = clampi(cut_of(v->p) * 2, 0, 16000), br = 2300 + (v->age < CTL / 4 ? (CTL / 4 - v->age) * 22 : 0), dk = cut_of((92 << 12) + v->p / 6 + (S.glow >> 1) + ln); i32 lp = v->s3; i1 = inc_of(pit);
        for (n = 0; n < BLK; n++) { const i32 z = (i32)(rnd() >> 16) - 32768, h = (z >> 1) - s2 - mq15(s1, 5200); s1 += mq15(h, g); s2 += mq15(s1, g); o_[n] = mq15(s1, br) + (z >> 8); }
        for (n = 0; n < BLK; n++) { p1 += i1; o_[n] += (sinq(p1) * 5 >> 3) + (sinq(p1 * 2u) >> 4) + (sinq(p1 * 3u) >> 4); }
        for (n = 0; n < BLK; n++) { lp += mq15(o_[n] - lp, dk); o_[n] = (i32)(((i64)lp * (am >> 6)) >> 15); am += st; }
        v->s1 = s1; v->s2 = s2; v->s3 = lp; if (!v->e && !v->gate) v->on = 0;
    } else if (v->kind == TINE || v->kind == WIRE) {                  /* struck: worn electric keys (a tine that is soon gone, a body that stays, a slow tremble), or a wire that is plucked and pulled */
        const u32 key = v->kind == TINE; const i32 ix = v->ix, b = v->amt, hi = v->p > 72 << 12, tr0 = key ? 29000 + (sinq((u32)(v->age - 1) * 26000000u) >> 3) : 32767, tr1 = key ? 29000 + (sinq((u32)v->age * 26000000u) >> 3) : 32767;
        i1 = inc_of(pit); i2 = key ? inc_of(clampi(pit + 45 * 4096 + 2800, 0, 124 << 12)) : i1 * 3u; i3 = inc_of(pit + (key ? 22 : 34));
        const i32 k0 = key ? (hi ? 32735 : 32747) : hi ? 32712 : 32728; v->ix = mq15(ix, k0 + m32(32762 - k0, ln)); v->amt = mq15(b, key ? 32560 : 32600); if (!v->gate) v->ix = mq15(v->ix, v->damp ? v->damp : key ? 32200 : 32640);
        const i32 dk = cut_of((key ? 86 << 12 : 89 << 12) + v->p / 7 + (S.glow >> 1) + ix / 2 + (ln >> 1)); i32 lp = v->s3, l2 = v->s4; const i32 age = v->age, soft_ = v->soft, last_ = v->last_;      /* (worn, and further off: what is bright goes first) */
        if (key) for (n = 0; n < BLK; n++) { i32 m; p1 += i1; p2 += i2; p3 += i3; m = m32(sinq(p1), ix) + (m32(sinq(p2), b) >> 2); o_[n] = m32(m32(sinq(p3 + ((u32)m << 14)), ix), tr0 + over((tr1 - tr0) * n, BLK_K)); }
        else for (n = 0; n < BLK; n++) { i32 m; p1 += i1; p2 += i2; p3 += i3; m = m32(sinq(p2), b) + (m32(sinq(p1 * 2u), ix) >> 1); o_[n] = m32(sinq(p1 + ((u32)m << 15)), ix) + (m32(sinq(p3), ix) >> 1); }
        if (age < soft_) for (n = 0; n < BLK; n++) o_[n] = o_[n] * ((age - 1) * BLK + n) / ((soft_ - 1) * BLK);
        for (n = 0; n < BLK; n++) { lp += mq15((o_[n] >> 1) - lp, dk); l2 += mq15(lp - l2, dk); o_[n] = l2; }
        if (last_) for (n = 0; n < BLK; n++) o_[n] = over(o_[n] * (last_ * BLK - n), BLK_K + 3u);
        v->s3 = lp; v->s4 = l2; if (v->ix < 40 || (v->last_ && !--v->last_)) v->on = 0;
    } else if (v->kind == HUM) {                                      /* a voice with no mouth: a sine, a little of its octave, some breath */
        i32 s1 = v->s1, s2 = v->s2, g = cut_of(v->p + (12 << 12)); const i32 oc = 4096 + (ln >> 2);
        i1 = inc_of(pit); i2 = inc_of(pit + 60);
        for (n = 0; n < BLK; n++) {
            i32 o, z;
            p1 += i1; p2 += i2;
            z = (i32)(rnd() >> 16) - 32768;
            s1 += mq15((z << 3) - s1, g); s2 += mq15(s1 - s2, g >> 1);
            o = (sinq(p1) + sinq(p2)) >> 1; o += m32(sinq(p1 * 2), oc); o += (s1 - s2) >> 6;
            o = m32(o, am >> 6);
            am += st;
            o_[n] = o;
        }
        v->s1 = s1; v->s2 = s2;
        if (!v->e && !v->gate) v->on = 0;
    } else {                                                          /* DRUM: something large, a long way off */
        i32 s1 = v->s1, ix = v->ix;
        v->p += mq15((29 << 12) - v->p, 500);
        i1 = inc_of(v->p); v->ix = mq15(ix, 32700);
        for (n = 0; n < BLK; n++) {
            i32 o;
            p1 += i1;
            s1 += mq15(((i32)(rnd() >> 16) - 32768) - s1, 700);
            o = mq15(sinq(p1) + (sinq(p1 * 2) >> 1) + s1 * 2, ix);
            if (v->age < 8) o = o * ((v->age - 1) * BLK + n) / (7 * BLK);
            {   i32 L_ = mq15(o, gl), R_ = mq15(o, gr); if (v->cut) { v->dl += v->ll - L_ - v->dl; v->dr += v->lr - R_ - v->dr; v->cut = 0; }      /* (struck again before it has died away: no step) */
                if (v->dl | v->dr) { v->dl -= (v->dl >> 9) + (v->dl > 0); v->dr -= (v->dr >> 9) + (v->dr > 0); L_ += v->dl; R_ += v->dr; }
                v->ll = L_; v->lr = R_; sndl[n] += L_; sndr[n] += R_; busl[n] += L_ >> 1; busr[n] += R_ >> 1; }
        }
        v->s1 = s1; v->ph1 = p1;
        if (v->ix < 60) v->on = 0;
        return;
    }
    v->ph1 = p1; v->ph2 = p2; v->ph3 = p3;
    if (v->kind == BASS || v->kind == GLASS || v->kind == HUM) give(v, busl, busr, gl, gr); else give(v, ensl, ensr, gl, gr);
}

/* ------------------------------------------------------------ ensemble: three taps that wander, each side its own */
static i16 en_l[1024], en_r[1024]; static u32 en_w, en_p1, en_p2;
static __attribute__((noinline)) void ensemble(void)
{
    i32 n, j_, dq[3], ds[3], eq[3], es[3];
    for (j_ = 0; j_ < 3; j_++) {                                       /* where the taps are, Q16: worked out once a block, a straight line between (nobody hears it: test) */
        u32 q = (u32)j_ * 1431655765u, p = en_p1 + 55000u, o = en_p2 + 520000u, p2 = p + 55000u * BLK, o2 = o + 520000u * BLK;
        dq[j_] = (430 << 16) + sinq(p + q) * 340 + sinq(o + q) * 18; ds[j_] = ((430 << 16) + sinq(p2 + q) * 340 + sinq(o2 + q) * 18 - dq[j_]) / BLK;
        eq[j_] = (330 << 16) - sinq(p + q + 0x30000000u) * 300 + sinq(o - q) * 18; es[j_] = ((330 << 16) - sinq(p2 + q + 0x30000000u) * 300 + sinq(o2 - q) * 18 - eq[j_]) / BLK;
    }
    en_p1 += 55000u * BLK; en_p2 += 520000u * BLK;
    for (n = 0; n < BLK; n++) {
        i32 k, a = 0, b = 0;
        en_l[en_w & 1023] = (i16)clampi(ensl[n] >> 2, -32768, 32767); en_r[en_w & 1023] = (i16)clampi(ensr[n] >> 2, -32768, 32767);
        for (k = 0; k < 3; k++) {
            i32 i = dq[k] >> 16, f = dq[k] >> 8 & 255, j = eq[k] >> 16, h = eq[k] >> 8 & 255; dq[k] += ds[k]; eq[k] += es[k];
            i32 x0 = en_l[(en_w - (u32)i) & 1023], x1 = en_l[(en_w - (u32)i - 1u) & 1023], y0 = en_r[(en_w - (u32)j) & 1023], y1 = en_r[(en_w - (u32)j - 1u) & 1023];
            a += x0 + (((x1 - x0) * f) >> 8); b += y0 + (((y1 - y0) * h) >> 8);
        }
        en_w++; a *= 4; b *= 4;
        busl[n] += (ensl[n] * 5 >> 4) + (a * 9 >> 5) + (b >> 5); busr[n] += (ensr[n] * 5 >> 4) + (b * 9 >> 5) + (a >> 5);
    }
}

/* ------------------------------------------------------------ the hall */
static i32 HOFF[8] = {0, 1153, 2514, 4121, 5998, 8141, 10600, 13401};      /* where each line begins: end to end (HLEN), not a byte between them */
#define HB_N 16592
static i16 hbh_[HB_N]; static u8 hbl_[HB_N];      /* what is in them never needs more than 24 bits: the upper 16 and the lower 8 */
HOT i32 hb_at(u32 i) { return (i32)hbh_[i] * 256 + hbl_[i]; }
static i32 hp[8], hlp[8]; static u32 hmod;
static i32 ap[113 + 337 + 151 + 419]; static u32 app[4] = {0, 113, 450, 601}; static const u16 APE[5] = {0, 113, 450, 601, 1020};      /* four lines end to end, each as long as it is and no longer */
static i32 hdc[2], hol, hor;
HOT i32 allpass(u32 k, i32 x) { const u32 i = app[k]; i32 d = ap[i], y = x + m25(d, 20000); ap[i] = y; app[k] = i + 1u >= APE[k + 1] ? APE[k] : i + 1u; return d - m25(y, 20000); }      /* (nothing is cut off here: a held chord builds up to several times its size) */
#define EC 16384
static i16 ecl[EC], ecr[EC]; static u32 ecw; static i32 ecfl, ecfr;
static i32 hall_kn(void) { const i32 k = S.hall >> 8; return k + (127 - k) * S.snw * 44 / (127 * 256); }      /* (snow makes it longer: nothing else is heard in it) */
static __attribute__((noinline)) void hall(void)                  /* sndl, sndr -> busl, busr */
{
    static i32 fz, fq; i32 n, k, mq[8], ms_[8], g[8], kn = hall_kn(), ki = kn >> 3, kf = kn & 7, wet = 16500 + kn * 110 + (fz >> 1) * (127 - kn) / 127, damp = 10000 - kn * 24, ein = 9000 + kn * 24, pk = 0, feed = 32767 - kn * 150;      /* (a longer hall is not a louder one) */
    static i32 full = 32767; const i32 room = S.hallv > 48000 ? (i32)(((i64)48000 << 15) / S.hallv) - 1 : 32767;      /* and one that is full takes no more in: with every knob up and both hands down it grew to four times what the FM-1 can say, and broke */
    fz += ((S.freeze ? 24000 : 0) - fz) >> 7;                           /* held, it comes nearer */
    fq = clampi(fq + (S.freeze ? 820 : -820), 0, 32767);               /* it is caught, and let go, over 60 ms: no edge */
    full += (room - full) / 24 + (room > full) - (room < full); feed = full == 32767 ? feed : mq15(feed, mq15(full, full));
    for (k = 0; k < 8; k++) { i32 a = HG[ki * 8 + k], b = HG[(ki + 1 > 16 ? 16 : ki + 1) * 8 + k]; g[k] = a + (b - a) * kf / 8; g[k] = fq == 32767 ? 32768 : g[k] + mq15(32768 - g[k], fq); }
    for (k = 1; k < 8; k += 2) {                                       /* (its drift: the same way) */
        u32 q = (u32)k * 0x20000000u; mq[k] = (12 << 16) + sinq((hmod + 16000u) * (u32)(k + 2) + q) * 22; ms_[k] = ((12 << 16) + sinq((hmod + 16000u * (BLK / 2 + 1)) * (u32)(k + 2) + q) * 22 - mq[k]) / (BLK / 2);
    }
    const i32 hd = 32767 - damp + mq15(damp, fq);
    hmod += 16000u * (BLK / 2);                                        /* (its multiples come round when it does; a share of it would jump) */
    for (n = 0; n < BLK; n += 2) {
        i32 xl = (sndl[n] + sndl[n + 1]) >> 1, xr = (sndr[n] + sndr[n + 1]) >> 1, x[8], sum = 0, ol, or_, t, u;
        u32 e1 = (ecw - 13670u) & (EC - 1), e2 = (ecw - 15110u) & (EC - 1);
        t = ecr[e2] * 4; u = ecl[e1] * 4;                                      /* the echo: side to side, darker each time */
        ecfl += m25(t - ecfl, 9000); ecfr += m25(u - ecfr, 9000);
        ecl[ecw & (EC - 1)] = (i16)clampi((mq15(xl + xr, ein) + mq15(ecfl, 14500)) >> 2, -32000, 32000);       /* (a quarter: room for all of them at once) */
        ecr[ecw & (EC - 1)] = (i16)clampi(mq15(ecfr, 17500) >> 2, -32000, 32000);
        ecw++;
        xl += ecfl >> 1; xr += ecfr >> 1;
        if (fq) { xl = mq15(xl, 32767 - fq); xr = mq15(xr, 32767 - fq); }
        xl = mq15(allpass(1, allpass(0, xl)), feed); xr = mq15(allpass(3, allpass(2, xr)), feed);
        for (k = 0; k < 8; k++) {
            const u32 hb = HOFF[k]; i32 L = HL[k], p = hp[k], y;
            if (k & 1 && fq < 32767) {                                  /* four of them drift: no ringing */
                i32 m = fq ? mq15(mq[k], 32767 - fq) : mq[k], q = p + (m >> 16), f = m >> 8 & 255, q2, a, b; mq[k] += ms_[k];
                if (q >= L) q -= L; q2 = q + 1 >= L ? 0 : q + 1;
                a = hb_at(hb + (u32)q); b = hb_at(hb + (u32)q2) - a; y = a + (b >> 8) * f + ((b & 255) * f >> 8);
            } else y = hb_at(hb + (u32)p);
            if (fq < 32767) { hlp[k] += m25(y - hlp[k], hd); y = hlp[k]; } else hlp[k] = y;
            x[k] = y; sum += y >> 2;
        }
        for (k = 0; k < 8; k++) {
            i32 y = (i32)(((i64)(x[k] - sum) * g[k]) >> 15) + ((k & 1 ? xr : xl) << 4);
            y = clampi(y, -(1 << 23), (1 << 23) - 1); hbh_[HOFF[k] + hp[k]] = (i16)(y >> 8); hbl_[HOFF[k] + hp[k]] = (u8)y;
            if (++hp[k] >= HL[k]) hp[k] = 0;
        }
        ol = (x[0] - x[2] + x[4] - x[6] + (x[1] >> 1) - (x[5] >> 1)) >> 5; or_ = (x[1] - x[3] + x[5] - x[7] + (x[0] >> 1) - (x[4] >> 1)) >> 5;
        hdc[0] += (((ol << 8) - hdc[0]) >> 8); hdc[1] += (((or_ << 8) - hdc[1]) >> 8);             /* nothing under 14 Hz */
        ol = mq15(ol - (hdc[0] >> 8), wet) + (ecfl * 3 >> 3); or_ = mq15(or_ - (hdc[1] >> 8), wet) + (ecfr * 3 >> 3);
        busl[n] += (hol + ol) >> 1; busl[n + 1] += ol; busr[n] += (hor + or_) >> 1; busr[n + 1] += or_;
        hol = ol; hor = or_; k = ol < 0 ? -ol : ol; if (k > pk) pk = k;
    }
    S.hallv += (pk - S.hallv) >> (pk > S.hallv ? 3 : 8);
}

/* ------------------------------------------------------------ the weather, the street */
static struct { u32 at, fr; i32 p, ix, a, b; } rh[5] = {{0, 0, 0, 0, 0, 0}, {RAIN_N / 2, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {TOWN_N * 3 / 8, 0, 0, 0, 0, 0}};      /* rain, left and right; the city; what drives past in it */
static struct { i32 wait, last, lp; u8 on, left; } by = {CTL * 45, 0, 0, 0, 0};      /* a car (1) or the train (2), far below: by itself, minutes apart */
static i32 cl[2]; static u32 cph[2] = {0x20000000u, 0xB0000000u};
static i32 rl[4], fl[4]; static u32 fph1, fph2; static i32 flyg;
static i32 town_o[2]; static u32 town_r = 0x5EED1234u;      /* what is left of the step where the street went on somewhere else; its own dice, so that the music does not depend on it */
static i32 rain_next(u32 h)
{
    static const i8 ID[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
    const u8 *tp = h < 2 ? RAIN : h < 4 ? TOWN : by.on == 1 ? CAR : TRAIN; const i16 *hd = h < 2 ? RAIN_HEAD : h < 4 ? TOWN_HEAD : by.on == 1 ? CAR_HEAD : TRAIN_HEAD; u32 at = rh[h].at; i32 c, st, dq;
    if (h > 1 && h < 4 && !(at & 1023u) && ((town_r = town_r * 1664525u + 1013904223u) >> 27) == 0) {      /* every four seconds or so it goes on from another place: 14 seconds that never come round the same */
        const i32 was = rh[h].p; at = rh[h].at = ((town_r >> 8 & 0xFFFFu) * (TOWN_N >> 10) >> 16) << 10; town_o[h - 2u] += was - hd[(at >> 10) * 2]; }
    if (!(at & 1023u)) { rh[h].p = hd[(at >> 10) * 2]; rh[h].ix = hd[(at >> 10) * 2 + 1]; }
    c = tp[at >> 1] >> (at & 1u ? 4 : 0) & 15; st = IMA[rh[h].ix]; dq = st >> 3;
    if (c & 4) dq += st; if (c & 2) dq += st >> 1; if (c & 1) dq += st >> 2;
    rh[h].p = clampi(c & 8 ? rh[h].p - dq : rh[h].p + dq, -32768, 32767); rh[h].ix = clampi(rh[h].ix + ID[c & 7], 0, 88);
    if (++rh[h].at >= (h < 2 ? RAIN_N : h < 4 ? TOWN_N : by.on == 1 ? CAR_N : TRAIN_N)) { rh[h].at = 0; if (h == 4) by.on = 0; }
    if (h == 4) return rh[h].p;
    if (h > 1) { i32 *o = &town_o[h - 2u]; *o -= (*o >> 6) + (*o > 0); return clampi(rh[h].p + *o, -32768, 32767); }      /* (the step runs out in 25 ms) */
    return rh[h].p;
}
/* thunder. Near: it tears, then it hits, then it rolls away. Far: only the rolling, and darker. Each side has its own, and the hall has all of it */
static __attribute__((noinline)) void thunder(void)
{
    static i32 lo[4], hp[2], md[2], tear, hit, roll, rto = 20000, rn_, g0, c0; const i32 T = CTL * 9; i32 n, t, near_, e, g, cut, gd, cd;
    if (S.thunder <= 0) { if (g0) g0 = c0 = tear = hit = roll = 0; return; }
    t = T - --S.thunder; near_ = 255 - S.ld;
    if (t < CTL * 45 / 100 && near_ > 70 && rnd() % 13u == 0) tear += (i32)(rnd() % 9000u) * near_ / 255; tear -= tear / 9; if (tear > 26000) tear = 26000;      /* many small ones, on the way down */
    { const i32 at = 6 + S.ld; if (t < at) hit += (near_ * 128 - hit) / (at - t + 1); else hit -= hit / 620 + (hit > 0); }
    if (--rn_ <= 0) { rn_ = 70 + (i32)(rnd() % 330u); rto = 6000 + (i32)(rnd() % 26000u); }      /* it comes back from one side of the city and the other */
    e = (i32)((i64)S.thunder * S.thunder / T * 32767 / T); roll += (rto - roll) / 60; if (t < CTL / 2) e = mq15(e, t * 32767 / (CTL / 2));
    g = clampi(hit / 2 + mq15(mq15(roll, e), 23000), 0, 32767); cut = 420 + mq15(near_ * 7, e) + (hit * near_ >> 14);
    gd = (g - g0) * 256 / BLK; cd = (tear - c0) * 256 / BLK; g0 <<= 8; c0 <<= 8;
    for (n = 0; n < BLK; n++) {
        const i32 z = (i32)(rnd() >> 16) - 32768, y = (i32)(rnd() >> 16) - 32768; i32 a, b, v = vg[7] >> 4; g0 += gd; c0 += cd;
        lo[0] += mq15(z * 4 - lo[0], cut); lo[1] += mq15(lo[0] - lo[1], cut + 260); lo[2] += mq15((z + y * 2) * 2 - lo[2], cut); lo[3] += mq15(lo[2] - lo[3], cut + 260);
        a = mq15(lo[1] * 6, g0 >> 8); b = mq15(lo[3] * 6, g0 >> 8);
        if (c0 >> 8) { hp[0] += mq15(z - hp[0], 2600); md[0] += mq15(z - hp[0] - md[0], 7000); hp[1] += mq15(y - hp[1], 2600); md[1] += mq15(y - hp[1] - md[1], 7000); a += mq15(md[0], c0 >> 9); b += mq15(md[1], c0 >> 9); }
        a = clampi(a, -65535, 65535) * v >> 8; b = clampi(b, -65535, 65535) * v >> 8; busl[n] += mq15(a, 3700); busr[n] += mq15(b, 3700); sndl[n] += mq15(a, 6800); sndr[n] += mq15(b, 6800);
    }
    g0 = g; c0 = tear;
}
static void passes(u32 k, u32 left) { static const u8 SEC[4] = {10, 16, 15, 26}; if (S.fly) return; S.flyk = (u8)(k & 3u); S.flyT = S.fly = CTL * SEC[k & 3u]; S.flyp = left ? 1 : -1; }
static i32 pas_in(i32 t, i32 T, i32 s) { return clampi(t < s ? t * 32767 / s : T - t < s ? (T - t) * 32767 / s : 32767, 0, 32767); }
/* what the airship says: an advertisement, too far off for words. A voice through a vocoder: a saw on the notes of the chord, two vowels that wander from one to the next, a sentence, a breath, a sentence. Next to nothing of it comes straight, the city has the rest */
static __attribute__((noinline)) void advert(i32 t, i32 T, i32 v)
{
    static const i16 F_[6][2] = {{3300, 5600}, {2150, 8600}, {1500, 9900}, {2200, 4100}, {1600, 3900}, {2500, 6700}};      /* ah, eh, ee, oh, oo, uh: 2 sin(pi f / 44100) */
    static struct { u32 p; i32 b1, l1, b2, l2, f1, f2, a, b, g, e, left, of, n, all, note, to, lp; } ad; i32 n, g, dg, i, ga, gd;
    if (t == 0) { ad.b1 = ad.l1 = ad.b2 = ad.l2 = ad.g = ad.e = ad.lp = ad.n = 0; ad.left = CTL; ad.f1 = 2500; ad.f2 = 6700; ad.a = 5; ad.note = ad.to = S.ct[0] * 4096; }
    if (t < T / 5 && ad.left < 2) ad.left = 2;                         /* (it has to come nearer first) */
    if (--ad.left <= 0) {
        if (ad.n <= 0 && ad.all) { ad.all = 0; ad.left = CTL * (13 + (i32)rn(9)) / 10; ad.of = 0; }      /* a breath */
        else { if (!ad.all) ad.all = ad.n = 5 + (i32)rn(4); ad.n--; ad.of = ad.left = !ad.n ? CTL * 62 / 100 : CTL * (15 + (i32)rn(13)) / 100; ad.a = (i32)rn(6); { const i32 k = !ad.n ? S.root % 12 : S.ct[rn(3) == 0] % 12; ad.to = (k + (k < 7 ? 60 : 48)) * 4096; } }
    }
    ad.f1 += (F_[ad.a][0] - ad.f1) / 22; ad.f2 += (F_[ad.a][1] - ad.f2) / 22; ad.note += (ad.to - ad.note) / 14;
    g = !ad.of ? 0 : ad.left < 20 ? 5000 : ad.left > ad.of - 6 ? 9000 : 26000; ad.e += (g - ad.e) / (g > ad.e ? 9 : 14); g = mq15(ad.e, pas_in(t, T, CTL * 7)); ga = ad.g; gd = g - ga; ad.g = g;
    if (!(ga | g)) return;
    i = (i32)inc_of(ad.note + S.wow + (sinq((u32)t * 32000000u) >> 6));
    for (n = 0; n < BLK; n++) {
        const i32 z = (i32)(rnd() >> 16) - 32768, x = (bl(ad.p += (u32)i, (u32)i) >> 1) + (z >> 4); i32 h, o;
        h = x - ad.l1 - mq15(ad.b1, 5200); ad.b1 += mq15(h, ad.f1); ad.l1 += mq15(ad.b1, ad.f1); h = x - ad.l2 - mq15(ad.b2, 4400); ad.b2 += mq15(h, ad.f2); ad.l2 += mq15(ad.b2, ad.f2);
        o = (ad.b1 >> 2) + (ad.b2 >> 3); ad.lp += mq15(o - ad.lp, 7000); dg = ga + over(gd * n, BLK_K); o = mq15(ad.lp, dg) * v >> 8; o = mq15(o, 14000);
        busl[n] += o >> 4; busr[n] += o >> 4; sndl[n] += o; sndr[n] += o;
    }
}
static __attribute__((noinline)) void passing(void)
{
    if (S.fly <= 0) return;
    if (!S.flyk) {                                                     /* a car, or something like one, overhead: its pitch falls as it goes by */
        i32 n, T = S.flyT, t = T - S.fly, x = (t * 2 - T) * 4000 / T, near_ = 32767 * 100 / (100 + x * x / 9600), pan, e = clampi(t < CTL * 2 ? t * 32767 / (CTL * 2) : S.fly < CTL * 2 ? S.fly * 32767 / (CTL * 2) : 32767, 0, 32767);
        i32 d = 33 * 4096 - x * 8 * 4096 / (1200 + (x < 0 ? -x : x)) / 7, gv = mq15(mq15(near_, e), 3300);
        u32 a = inc_of(d), b = inc_of(d + 7 * 4096 + 200);
        S.fly--; pan = clampi(x * 15 / 2 * S.flyp, -30000, 30000); gv = mq15(flyg = flyg + (gv - flyg) / 8, 32767);
        for (n = 0; n < BLK; n++) {
            i32 o, z = (i32)(rnd() >> 16) - 32768;
            fph1 += a; fph2 += b;
            o = (bl(fph1, a) + bl(fph2, b)) >> 1;
            fl[0] += mq15(o - fl[0], 1500); fl[1] += mq15(fl[0] - fl[1], 1500); fl[2] += mq15(z - fl[2], 1900); fl[3] += mq15(fl[2] - fl[3], 500);
            o = mq15(fl[1] * 2 + (fl[2] - fl[3]) * 2, gv) * (vg[7] >> 4) >> 8;
            busl[n] += mq15(o, 32767 - (pan > 0 ? pan : 0)); busr[n] += mq15(o, 32767 + (pan < 0 ? pan : 0)); sndl[n] += o * 5 >> 3; sndr[n] += o * 5 >> 3;
        }
    } else {
        static i32 q[8], g_[4], ce[2], r0; static u32 a[6]; const i32 T = S.flyT, t = T - S.fly, x = clampi((t * 2 - T) * 256 / T, -256, 256) * S.flyp, pan = x * 80, v = vg[7] >> 4; i32 n, k, G[4] = {0, 0, 0, 0}, D[4]; u32 i[4] = {0, 0, 0, 0};
        S.fly--; if (t == 0) { for (k = 0; k < 4; k++) g_[k] = 0; ce[0] = ce[1] = 0; r0 = S.root % 12; }
        if (S.flyk == 1) {               /* the metro, some levels down: its weight, the motor that climbs an octave as it pulls out, the joints of the rails; and before it comes, the platform's two notes, out of the chord that is there */
            const i32 u = clampi((t - T / 3) * 1024 / (T * 7 / 12), 0, 1024), sm = u * u / 1024 * (3072 - 2 * u) / 1024, w = t % 700;
            G[0] = mq15(pas_in(t, T, CTL * 6), 5000); G[1] = mq15(mq15(pas_in(clampi(t - T / 5, 0, T), T, CTL * 5), 2500), 8200 + sm * 10); if (w == 0) q[7] = G[0]; else if (w == 104) q[7] = mq15(G[0], 22000); q[7] -= q[7] / 26 + (q[7] > 0); G[2] = q[7];
            i[0] = inc_of((r0 + 48) * 4096 + sm * 48 + S.wow); i[1] = i[0] + (i[0] >> 8);
            for (k = 0; k < 2; k++) { static i32 no[2]; if (t == CTL * 12 / 10 + k * CTL * 62 / 100) ce[k] = 10000, no[k] = S.ct[1 - k] + (S.ct[1 - k] < 68 ? 12 : 0); ce[k] -= ce[k] / 420 + (ce[k] > 0); i[2 + k] = inc_of(no[k] * 4096 + S.wow); }
        } else if (S.flyk == 2) {        /* a siren, streets away and round corners: slowly between two notes of the chord */
            const i32 s_ = sinq((u32)t * 1900000u - 0x40000000u), lo = S.ct[0] % 12 + 60, hi = S.root % 12 + 67; static i32 l_, h_; if (t == 0) l_ = lo * 4096, h_ = hi * 4096; l_ += (lo * 4096 - l_) / 300; h_ += (hi * 4096 - h_) / 300;
            G[0] = mq15(pas_in(t, T, CTL * 5), 5200 + (sinq((u32)t * 2300000u) >> 5)); i[0] = inc_of((l_ + h_) / 2 + mq15((h_ - l_) / 2, s_) - x * S.flyp * 8 + S.wow); i[1] = i[0] + (i[0] >> 9);
        } else {                         /* an airship: four slow screws beating against each other, low, in tune with what is played */
            static i32 rt; const i32 to = (S.root % 12 + 36) * 4096; if (t == 0) rt = to; rt += (to - rt) / 500; G[0] = mq15(pas_in(t, T, CTL * 8), 8000); i[0] = inc_of(rt + 70 + S.wow - x * S.flyp * 5); i[1] = inc_of(rt + 7 * 4096 - 60 + S.wow - x * S.flyp * 5); i[2] = i[0] * 2u + (i[0] >> 7);
        }
        for (k = 0; k < 4; k++) D[k] = (G[k] - g_[k]) * 256 / BLK, g_[k] <<= 8;
        { static i32 cq[2]; const i32 d0 = (ce[0] - cq[0]) / 3, d1 = (ce[1] - cq[1]) / 3; i32 far_ = 0;
        for (n = 0; n < BLK; n++) {
            const i32 z = (i32)(rnd() >> 16) - 32768; i32 o; for (k = 0; k < 3; k++) g_[k] += D[k];
            if (S.flyk == 1) {
                a[0] += i[0]; a[1] += i[1]; a[2] += i[2]; a[3] += i[3];
                q[0] += mq15(z - q[0], 900); q[1] += mq15(q[0] - q[1], 900); q[2] += mq15(z - q[2], 1900); q[3] += mq15(q[2] - q[3], 1500);
                q[4] += mq15((sinq(a[0]) >> 1) + (sinq(a[1] * 2u) >> 2) + (bl(a[1], i[1]) >> 2) - q[4], 4200); o = mq15(q[1] * 7, g_[0] >> 8) + mq15(q[3] * 5, g_[2] >> 8) + mq15(q[4], g_[1] >> 8);
                { const i32 c = mq15((sinq(a[2]) >> 1) + (sinq(a[2] * 3u) >> 5), cq[0] + over(d0 * n, BLK_K)) + mq15((sinq(a[3]) >> 1) + (sinq(a[3] * 3u) >> 5), cq[1] + over(d1 * n, BLK_K)); q[5] += mq15(c - q[5], 5200); far_ = q[5] * v >> 8; }
            } else if (S.flyk == 2) { a[0] += i[0]; a[1] += i[1]; q[0] += mq15(over(bl(a[0], i[0]) + bl(a[1], i[1]), 2u) + (sinq(a[0]) >> 1) - q[0], 1500); q[1] += mq15(q[0] - q[1], 1500); o = mq15(q[1], g_[0] >> 8); }
            else { i32 th; a[0] += i[0]; a[1] += i[1]; a[2] += i[2]; a[3] += 487000u; a[4] += 531000u; th = 18000 + (sinq(a[3]) >> 2) + (sinq(a[4]) >> 2); q[0] += mq15((bl(a[0], i[0]) >> 1) + (bl(a[1], i[1]) >> 2) + (bl(a[2], i[2]) >> 2) + (z >> 3) - q[0], 2600); q[1] += mq15(q[0] - q[1], 2600); o = mq15(mq15(q[1], th), g_[0] >> 8); }
            o = o * v >> 8;
            if (S.flyk == 2) { busl[n] += o >> 5; busr[n] += o >> 5; sndl[n] += o; sndr[n] += o; continue; }      /* (streets away, round corners: next to nothing of it comes straight) */
            busl[n] += mq15(o, 24000 - (pan > 0 ? pan * 3 >> 2 : 0)) + (far_ >> 2); busr[n] += mq15(o, 24000 + (pan < 0 ? over(pan * 3, 2u) : 0)) + (far_ >> 2); sndl[n] += (o * 5 >> 3) + far_; sndr[n] += (o * 5 >> 3) + far_;
        }
        cq[0] += d0; cq[1] += d1; }
        for (k = 0; k < 4; k++) g_[k] = G[k];
        if (S.flyk == 3) advert(t, T, v);
    }
}
static i32 sign_lit(i32 t) { u32 h = (u32)(t / (CTL * 17 / 100)) * 0x9E3779B1u; h ^= h >> 15; h *= 0x85EBCA77u; h ^= h >> 13; return t <= 0 || t > CTL * 6 || h % 100u > 44u; }      /* the sign, t blocks before it is well again: is it lit? (it changes its mind less than six times a second) */
static __attribute__((noinline)) void sky_sounds(void)
{
    static i32 g1, g2, q[4], blow, e, jit, w[5]; static u32 p, p2, r; i32 n, g, d; const i32 v = vg[7] >> 4;
    if (S.sign > 0 || g1) {              /* a tube that is going: the hum of its transformer, low on the chord's own note, and a rough buzz over it that stumbles with the light. It is down the street: hardly any top, and more of the hall than of itself */
        const u32 i = inc_of((S.root % 12 + 36) * 4096 + S.wow), i2 = i * 2u, i3 = i2 + (i2 >> 8); static u8 was; const u8 is = (u8)sign_lit(S.sign); if (is && !was && S.sign > 0) blow = 15000; was = is;
        g = S.sign > CTL ? 6400 : 0; d = (g - g1) / (g ? 260 : 420); if (!d) d = g - g1 > 0 ? 1 : g - g1 < 0 ? -1 : 0; if (g1 + d < 0) d = -g1;
        { const i32 to = is ? 24000 + (i32)rn(8700) : 3800, k = (to - e) / (is ? 5 : 14); jit = k; }
        for (n = 0; n < BLK; n++) {
            const i32 z = (i32)(rnd() >> 16) - 32768, en = e + over(jit * n, BLK_K); i32 o, b; p += i; p2 += i3; b = (bl(p * 2u, i2) + bl(p2, i3)) >> 1; b = mq15(b, 27000 + (z >> 3));
            w[0] += mq15(b - w[0], 6600); w[1] += mq15(w[0] - w[1], 6600); w[2] += mq15(w[1] - w[2], 900); w[3] += mq15(mq15(z, blow) - w[3], 2300);
            o = mq15(w[1] - (w[2] >> 1), en) + (mq15(sinq(p * 2u), 9000 + (en >> 2)) >> 1) + (sinq(p) >> 3) + w[3]; o = mq15(o, g1 + over(d * n, BLK_K)) * v >> 8;
            busl[n] += o >> 2; busr[n] += o >> 1; sndl[n] += o >> 1; sndr[n] += o * 3 >> 2; blow -= blow >> 9;
        }
        e += jit; g1 += d;
    }
    if (S.beam > 0 || g2) {              /* what holds the light hangs in the air somewhere above */
        const i32 T = CTL * 14, t = T - S.beam; g = S.beam > 0 ? mq15(pas_in(t, T, CTL * 3), 6500) : 0; d = (g - g2) / 8; if (!d) d = g - g2;
        for (n = 0; n < BLK; n++) { const i32 z = (i32)(rnd() >> 16) - 32768; i32 o, s; r += 1070000u; s = sinq(r); s = s > 0 ? mq15(s, s) : 0; q[1] += mq15(z - q[1], 1700); q[2] += mq15(q[1] - q[2], 1700); o = mq15(mq15(q[2] * 4, 5000 + mq15(s, 27000)), g2 + over(d * n, BLK_K)); o = o * v >> 8; busl[n] += o * 3 >> 2; busr[n] += o >> 1; sndl[n] += o * 5 >> 3; sndr[n] += o * 5 >> 3; }
        g2 += d;
    }
}
/* how loud the parts are, for the volume pages; and what is heard, sixteen times a second, the last quarter of a minute of it, for HOME's. Only the picture looks at them */
static i32 lvp[8]; static u8 hist[256]; static u32 histn;
static i32 root_(i32 v) { i32 r = 0, b; for (b = 128; b; b >>= 1) if ((r + b) * (r + b) <= v) r += b; return r; }      /* 0..32767: 0..181 */
static void lev_is(u32 k, i32 l) { l = clampi(l, 0, 32767); lvp[k] = l > lvp[k] ? lvp[k] + (l - lvp[k]) / 3 : lvp[k] - (lvp[k] - l) / 60 - (lvp[k] > l); }
static i32 lev_at(void) { i32 k, m = 0; for (k = 7; k < BLK; k += 14) { const i32 a = busl[k] < 0 ? -busl[k] : busl[k], b = busr[k] < 0 ? -busr[k] : busr[k]; if (a > m) m = a; if (b > m) m = b; } return m; }
static void lev_took(u32 k, const i32 *was) { i32 j, m = 0; for (j = 0; j < 5; j++) { const i32 d = busl[7 + j * 14] + busr[7 + j * 14] - was[j]; if (d > m) m = d; if (-d > m) m = -d; } lev_is(k, m * 2); }
static void lev_was(i32 *was) { i32 j; for (j = 0; j < 5; j++) was[j] = busl[7 + j * 14] + busr[7 + j * 14]; }
static __attribute__((noinline)) void drives_by(void)
{
    if (!by.on) {
        if (--by.wait > 0 || S.fly) return;                            /* (not while something passes that was asked for) */
        town_r = (town_r ^ dice) * 1664525u + 1013904223u; by.on = by.last != 2 && (town_r >> 16) % 5u < 2u ? 2 : 1; by.last = by.on; by.left = town_r >> 30 & 1u; by.wait = CTL * (90 + (i32)((town_r >> 8 & 0xFFu) * 150u >> 8)); rh[4].at = rh[4].fr = 0; rh[4].a = rh[4].b = by.lp = 0;
    }
    const i32 g = (mq15(10500, 32767) * vg[5] >> 12) * (512 - S.snw) >> 9, len = by.on == 1 ? CAR_N : TRAIN_N, x = (i32)rh[4].at * 256 / (len >> 7) - 16384, pan = (by.left ? -x : x) * 3 / 2, up = by.on == 1 ? 22 : 44, gl = mq15(g, 32767 - pan / 2 - 8000) * up / 24, gr = mq15(g, 32767 + pan / 2 - 8000) * up / 24; i32 n;
    for (n = 0; n < BLK; n++) {
        i32 o; rh[4].fr += 11889; if (rh[4].fr >= 65536u) { rh[4].fr -= 65536u; rh[4].a = rh[4].b; rh[4].b = by.on ? rain_next(4) : 0; }
        o = rh[4].a + (((rh[4].b - rh[4].a) >> 2) * (i32)(rh[4].fr >> 2) >> 12); by.lp += mq15(o - by.lp, 13000); busl[n] += mq15(by.lp, gl); busr[n] += mq15(by.lp, gr);
    }
}
static __attribute__((noinline)) void weather(void)
{
    i32 lw[5]; lev_was(lw);
    i32 n, h, amt = S.rain >> 8, g = 3600 * S.bf / 4096 + amt * 48, lp = amt < 56 ? 6500 + amt * 74 : 10644 - (amt - 56) * 74, body = amt < 40 ? 0 : (amt - 40) * 130;       /* never quite dry: at 0 it is far away (with the band off it is: then only what was asked for is heard). It opens up to the middle; from there it gets heavier, not brighter */
    static i32 rb[2];
    const i32 gv_ = ((g >> 2) * vg[4] >> 10) * (256 - S.snw) >> 8;      /* (snow falls without a sound) */
    for (h = 0; h < 2; h++)
        for (n = 0; n < BLK; n++) {
            i32 o;
            rh[h].fr += 23777;                                          /* 16 kHz in 44.1, Q16 */
            if (rh[h].fr >= 65536u) { rh[h].fr -= 65536u; rh[h].a = rh[h].b; rh[h].b = rain_next((u32)h); }
            o = rh[h].a + (((rh[h].b - rh[h].a) >> 2) * (i32)(rh[h].fr >> 2) >> 12);
            rl[h] += mq15(o - rl[h], lp); rb[h] += mq15(rl[h] - rb[h], 2600); o = mq15(rl[h] + mq15(rb[h], body), gv_);
            if (h) busr[n] += o; else busl[n] += o;
        }
    lev_took(4, lw); lev_was(lw);
    for (h = 0; h < 2; h++) {                                          /* the city, far below: each side at its own place in it, nearer and further in its own time */
        i32 s = sinq(cph[h] += h ? 91000u : 137000u), cg = (mq15(10500 + (s >> 4) + (s >> 5), 32767) * vg[5] >> 12) * (512 - S.snw) >> 9, clp = (13000 + (s >> 3)) * (384 - S.snw) / 384;
        for (n = 0; n < BLK; n++) {
            i32 o;
            rh[h + 2].fr += 11889;                                      /* 8 kHz in 44.1, Q16 */
            if (rh[h + 2].fr >= 65536u) { rh[h + 2].fr -= 65536u; rh[h + 2].a = rh[h + 2].b; rh[h + 2].b = rain_next((u32)h + 2u); }
            o = rh[h + 2].a + (((rh[h + 2].b - rh[h + 2].a) >> 2) * (i32)(rh[h + 2].fr >> 2) >> 12);
            cl[h] += mq15(o - cl[h], clp); o = mq15(cl[h], cg);
            if (h) busr[n] += o; else busl[n] += o;
        }
    }
    drives_by();
    lev_took(5, lw); lev_was(lw); thunder(); passing(); sky_sounds(); lev_took(7, lw);
}
static u32 sheds;
static void shed(u32 most)              /* the FM-1 has too much to do (fm1/main.c): the faintest voice goes, over 80 ms; one that is let go sooner than one that is held. At most so many are on their way out at once; where it is more than one, there is no time left, and they go in 25 ms */
{
    u32 k, at = NV, n = 0; i32 best = 1 << 30; for (k = 0; k < NV; k++) if (vv[k].drop && vv[k].on) { if (most > 1) vv[k].drop = 2; n++; } if (n >= most) return;
    for (k = 0; k < NV; k++) if (vv[k].on && !vv[k].drop && k != V_BASS) { i32 l = mq15(STRUCK(vv[k].kind) ? vv[k].ix : vv[k].e >> 5, vv[k].lev) + (vv[k].gate ? 20000 : 0); if (l < best) best = l, at = k; }
    if (at < NV) vv[at].drop = most > 1 ? 2 : 1, sheds++;
}
static i32 soft(i32 x)                  /* round the top off; nothing breaks */
{
    i32 a = x < 0 ? -x : x;
    if (a > 18000) { a -= 18000; a = 18000 + (i32)((i64)a * 14000 / (a + 14000)); }
    return x < 0 ? -a : a;
}
#include "power.c"
static i32 outg;
/* the computer, over the USB cable (fm1/main.c): what it plays comes in as one more of the band, through the hall as far as KNOB 1 is turned, and through all that HOME does. PLAY switches the band off, not the computer.
 * And what is heard goes back to it, for it to record, always as loud, whatever the volume knob says */
static const i32 *ext_in; static i32 *ext_out;      /* 64 frames of it, left and right, 24 bits; 0: nobody plays, nobody records. Set before each block */
static i32 ext_mx, ext_t, ext_l, recg;              /* how much it is here, 0..32767: it comes and goes over 25 ms; the hall after it, twelve seconds more; how loud it is */
static __attribute__((noinline)) void ext_mix(void)
{
    static i32 ol, or_, dl, dr; static u8 was; const u32 on = ext_in != 0;      /* what it said last; and what is left of the step where it began or broke off: that runs out in 3 ms, so that there is no click */
    const i32 f0 = ext_t, to = ext_mx + (on ? 1900 : -1900), mx1 = clampi(to, 0, 32767), t1 = mx1 > f0 ? mx1 : f0 > 4 ? f0 - 4 : 0, m0 = ext_mx, fd = clampi(S.fade, 0, 32767); i32 n, m = 0;
    for (n = 0; n < BLK; n++) {
        const i32 mx = m0 + over((mx1 - m0) * n, BLK_K), g = 32767 - mq15(32767 - fd, f0 + over((t1 - f0) * n, BLK_K)); i32 l = 0, r = 0;      /* (the band is paused here, and not at the way out) */
        if (g < 32767) { busl[n] = mq15(busl[n], g); busr[n] = mq15(busr[n], g); sndl[n] = mq15(sndl[n], g); sndr[n] = mq15(sndr[n], g); }
        if (on) { const i32 v = extv * 5 >> 3; l = mq15((ext_in[n * 2] >> 8) * (v >> 2) >> 10, mx); r = mq15((ext_in[n * 2 + 1] >> 8) * (v >> 2) >> 10, mx); }
        if (!n && on != was) dl = (ol - l) * 256, dr = (or_ - r) * 256; if (dl | dr) { dl -= over(dl, 5u); dr -= over(dr, 5u); l += over(dl, 8u); r += over(dr, 8u); } if (n == BLK - 1) ol = l, or_ = r;
        busl[n] += mq15(l, pw.dry); busr[n] += mq15(r, pw.dry); sndl[n] += mq15(l, S.hall) >> 1; sndr[n] += mq15(r, S.hall) >> 1; l = l < 0 ? -l : l; if (l > m) m = l;
    }
    ext_mx = mx1; ext_t = t1; ext_l = m; was = (u8)on;
}
/* once in a song everything the players do goes dull, slowly, over a whole chord, and opens on the next one. The street and the rain stay as they are. Before the hall, so that what rings on in it goes with it */
static __attribute__((noinline)) void shuts(void)
{
    static i32 w[8], g = 32767; i32 *const b[4] = {busl, busr, sndl, sndr}; i32 n, k; const i32 x = 32767 - S.shut, to = S.shut ? 1000 + mq15(mq15(mq15(x, x), x), 31767) : 32767, d = ((to - g) << 8) / BLK;
    if (g == 32767 && to == 32767) { for (k = 0; k < 4; k++) w[k * 2] = w[k * 2 + 1] = b[k][BLK - 1] * 8; return; }
    for (k = 0; k < 4; k++) { i32 q = g << 8, u = w[k * 2], v = w[k * 2 + 1], *p = b[k]; for (n = 0; n < BLK; n++) { q += d; u += mq15(p[n] * 8 - u, q >> 8); v += mq15(u - v, q >> 8); p[n] = v >> 3; } w[k * 2] = u; w[k * 2 + 1] = v; }
    g = to;
}
static __attribute__((noinline)) void snd_block(i16 *out)
{
    i32 n, k, pd = 0, ld = 0, bd = 0, tgt, lq[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    for (n = 0; n < BLK; n++) busl[n] = busr[n] = ensl[n] = ensr[n] = sndl[n] = sndr[n] = 0;
    for (k = 0; k < 8; k++) { const i32 to = k == 1 || k == 2 || k == 6 || !k ? vgt[k] * pw.cut[k] >> 12 : k == 5 ? vgt[k] + (vgt[k] * (4096 - pw.cut[1]) >> 12) : k == 4 ? vgt[k] + (vgt[k] * ((4096 - pw.cut[1]) * (32768 - S.rain) >> 15) >> 12) : vgt[k], tb = k == 0 ? (to * S.bf >> 12) * (4096 - S.back) >> 12 : k == 5 ? (to * S.bf >> 12) * (4096 - S.town) >> 12 : k == 2 ? to * S.bf >> 12 : k == 1 || k == 6 ? to * S.tf >> 12 : to; vg[k] += (tb - vg[k]) / 24 + (tb > vg[k]) - (tb < vg[k]); }      /* (a blackout takes them one after the other, power.c; when the last is gone the rain and the city come nearer) */
    S.bf = clampi(S.bf + (S.pause ? -5 : 6), 0, 4096); S.tf = clampi(S.tf + (S.pause && !S.solo ? -5 : 6), 0, 4096);
    S.back += S.back < S.backt ? 2 : S.back > S.backt ? -1 : 0; S.town += S.town < S.townt ? 1 : S.town > S.townt ? -1 : 0;      /* how far the chords step back while the tune plays, how far off the street is in this song: over seconds (score.c) */ S.wowt++;
    S.wow = ((sinq((u32)S.wowt * 5100000u) * ((S.drift >> 8) + 2) >> 13) + (sinq((u32)S.wowt * 1330000u) * ((S.drift >> 8) + 3) >> 11));     /* up to about a third of a semitone */
    S.wow -= pw.sag;
    for (k = 0; k < NV + NG; k++) {
        v_run(&vv[k], (u32)k);
        if (k < NV && vv[k].on) { i32 l = STRUCK(vv[k].kind) ? vv[k].ix : vv[k].e >> 5; if (k < V_LEAD) pd += l >> 2; else if (k == V_LEAD) ld += l; else if (k >= V_BELL && l > bd) bd = l;
            { const u32 vi = v_vol(&vv[k], (u32)k); lq[vi] += mq15(l, vv[k].lev) * (vg[vi] >> 4) >> 8; } }
    }
    for (k = 0; k < 8; k++) { if (k < 4 || k == 6) lev_is((u32)k, k ? lq[k] : lq[k] / 3); S.lev[k] = (u8)root_(lvp[k]); }
    S.padl = pd; S.leadl = ld; S.belll = bd;
    ensemble();
    if (S.hall > 255) { const i32 dg = 32767 - (S.hall >> 8) * 165; for (n = 0; n < BLK; n++) { busl[n] = mq15(busl[n], dg); busr[n] = mq15(busr[n], dg); } }      /* a longer hall: the players step back in it */
    shuts(); punch_dry(); weather(); if (ext_in || ext_t) ext_mix(); else ext_l = 0; hall(); power();
    { static i32 most, nth; const i32 m = lev_at(); if (m > most) most = m; if (++nth >= 43) { hist[histn++ & 255u] = (u8)clampi(most >> 7, 0, 255); most = nth = 0; } }
    { const i32 f = ext_t ? S.fade + mq15(32768 - S.fade, ext_t) : S.fade; tgt = mq15(S.vol, f);
    if (ext_out) for (n = 0; n < BLK; n++) { recg += (mq15(S.rec, f) * 64 - recg) >> 9; ext_out[n * 2] = soft(mq15(busl[n], recg >> 6)) * 256; ext_out[n * 2 + 1] = soft(mq15(busr[n], recg >> 6)) * 256; } else recg = mq15(S.rec, f) * 64; }
    for (n = 0; n < BLK; n++) {
        outg += (tgt * 64 - outg) >> 9;
        out[n * 2] = (i16)soft(mq15(busl[n], outg >> 6)); out[n * 2 + 1] = (i16)soft(mq15(busr[n], outg >> 6));
    }
}
