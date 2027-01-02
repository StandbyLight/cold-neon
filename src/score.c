/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* COLD NEON's score. It plays itself, in free time: chords that swell and go, a phrase over some of them, glass now and then, and room between.
 * Eight movements, each a few chords and which may follow which, and a band of its own: what the chords are played on, the tune, what moves under it, how long a chord stays. A phrase is made from a motif the movement keeps: it comes back higher,
 * turned over, or cut short, so it is remembered. Nothing long is ever a semitone from the chord under it.
 * The keys: a note belongs. One that the chord doesn't have calls for a chord that does; one that no chord here has goes to its neighbour.
 * When the hands are still, something else answers, going the other way. */
typedef struct { u8 bass, v[4], nx[3]; u16 m; } chord_t;                         /* m: its pitch classes, the bass too */
#define CD_(b, p, q, r, s, x, y, z) {b, {p, q, r, s}, {x, y, z}, 1 << b % 12 | 1 << p % 12 | 1 << q % 12 | 1 << r % 12 | 1 << s % 12}
typedef struct { const char *name; u16 scale; u8 n; chord_t c[8]; } move_t;       /* scale: bit k is pitch class k */
#define SC(a, b, c, d, e, f, g) (1 << a | 1 << b | 1 << c | 1 << d | 1 << e | 1 << f | 1 << g)
enum { MOVES = 8, INSTS = 8 };
static const move_t MV[MOVES] = {
    {"LAST TRAM", SC(0, 2, 3, 5, 7, 8, 10), 7, {
        CD_(36, 55, 60, 63, 74, 1, 2, 4), CD_(44, 55, 60, 63, 72, 2, 3, 4), CD_(43, 58, 63, 67, 74, 1, 3, 4), CD_(46, 53, 58, 62, 72, 0, 1, 2),
        CD_(41, 56, 60, 63, 67, 5, 3, 0), CD_(43, 55, 60, 62, 65, 0, 6, 0), CD_(36, 55, 60, 64, 74, 4, 1, 1)}},
    {"WET NEON", SC(0, 1, 3, 5, 7, 8, 10), 6, {
        CD_(37, 56, 60, 65, 72, 1, 2, 5), CD_(39, 55, 58, 63, 70, 2, 5, 0), CD_(41, 56, 60, 65, 67, 3, 0, 4), CD_(44, 55, 60, 63, 70, 0, 1, 4),
        CD_(46, 56, 61, 65, 72, 0, 1, 5), CD_(36, 55, 58, 63, 67, 0, 2, 0)}},
    {"NOBODY HOME", SC(0, 2, 4, 5, 7, 9, 10), 7, {
        CD_(38, 57, 60, 65, 76, 1, 2, 4), CD_(46, 57, 62, 65, 74, 4, 3, 2), CD_(43, 58, 62, 65, 69, 0, 3, 5), CD_(45, 55, 60, 64, 72, 1, 0, 4),
        CD_(41, 57, 60, 64, 72, 5, 2, 1), CD_(40, 55, 60, 64, 74, 0, 4, 1), CD_(38, 57, 62, 64, 69, 1, 2, 0)}},
    {"MORNING, MAYBE", SC(0, 2, 3, 5, 7, 8, 10), 6, {
        CD_(39, 55, 58, 65, 70, 1, 2, 4), CD_(48, 55, 58, 63, 74, 2, 4, 5), CD_(44, 55, 60, 63, 70, 3, 0, 4), CD_(46, 53, 58, 63, 65, 0, 1, 0),
        CD_(43, 58, 62, 65, 70, 2, 1, 2), CD_(41, 56, 60, 65, 67, 3, 3, 2)}},
    {"NIGHT MARKET", SC(0, 2, 3, 5, 7, 9, 10), 6, {
        CD_(43, 58, 62, 65, 72, 1, 2, 4), CD_(39, 58, 62, 67, 70, 2, 0, 3), CD_(41, 57, 60, 62, 69, 0, 3, 5), CD_(36, 55, 58, 63, 74, 4, 1, 0),
        CD_(38, 57, 60, 65, 72, 0, 5, 1), CD_(46, 53, 58, 62, 72, 3, 0, 2)}},
    {"LOST SIGNAL", SC(0, 2, 4, 5, 7, 9, 11), 6, {
        CD_(45, 55, 60, 64, 71, 1, 3, 4), CD_(41, 57, 60, 64, 67, 2, 0, 3), CD_(40, 55, 60, 64, 67, 4, 1, 5), CD_(43, 55, 59, 62, 64, 0, 1, 4),
        CD_(38, 53, 57, 60, 64, 0, 3, 5), CD_(40, 55, 59, 62, 67, 0, 1, 0)}},
    {"TOP FLOOR", SC(1, 3, 4, 6, 8, 10, 11), 6, {
        CD_(40, 68, 71, 75, 78, 1, 2, 4), CD_(40, 70, 73, 78, 82, 0, 3, 2), CD_(44, 71, 75, 78, 83, 3, 4, 0), CD_(37, 64, 68, 71, 75, 4, 1, 0),
        CD_(47, 66, 73, 75, 78, 0, 5, 2), CD_(42, 66, 71, 73, 78, 4, 0, 0)}},
    {"AFTER CURFEW", SC(1, 2, 4, 6, 8, 9, 11), 6, {
        CD_(42, 57, 61, 66, 68, 1, 2, 5), CD_(38, 57, 61, 66, 69, 3, 0, 4), CD_(47, 57, 62, 66, 69, 0, 4, 1), CD_(40, 56, 59, 61, 64, 0, 5, 1),
        CD_(37, 56, 59, 64, 68, 0, 1, 5), CD_(45, 57, 61, 64, 71, 1, 0, 3)}},
};
/* who plays it. pad: what the chords are on, how loud, how slowly they come (percent), how dark (semitones: from, how much further); tune: what, an octave up or down, how often on bells instead (of 4); bell: what the bells are; bass (percent);
 * fig: what moves under it (0 nothing, 1 the chord, rolled, 2 a figure that goes round, 3 a pulse, 4 drops, 5 a pulse and a beacon), on what, how loud; pace: how long a chord stays (percent).
 * And how it is laid out (0: as in most): mask: which of the chord's four notes are held; up: how many semitones higher; stay: when they leave (percent of the chord); hall: how far off it all is (of 255); tv: how long the tune's notes are; fg: how far apart what moves is (percent); tl: how loud the tune is (percent); talk: how much more often it comes (of 256); town: how much of the street is left out (percent); back: how far the chords step back while the tune plays (percent).
 * What they all share, and what makes it one city: the hall, the ensemble, the tape, the street, chords with a ninth or a seventh, and that nothing hurries */
typedef struct { u8 pad; i16 padl, patk; u8 base, amt; u8 tune; i8 lo; u8 bells; u8 bell; i8 bo; u8 bass, fig, fk; i16 fl; u8 pace;
    u8 mask; i8 up; u8 stay, hall, tv, fg, tl, talk, town, back; } band_t;
static const band_t BAND[MOVES] = {
    {SAW,    7000, 100, 55, 16, SAW,      0, 1, GLASS,  0, 100, 0, GLASS,    0, 100},      /* LAST TRAM: brass, as it was from the first */
    {CHOIR,  3400, 130, 64, 18, REED,   -12, 0, TINE, -12,  85, 1, TINE, 32000,  95,  0,  0,  0, 105, 110, 0, 130, 10, 25, 15},      /* WET NEON: worn electric keys close by, a low reed; the choir is far down the street */
    {HUM,    5400, 150, 55, 16, BAMBOO,   0, 0, TINE, -12,  30, 4, TINE, 13500, 150,  9,  0, 50, 250, 175, 240, 120,  0, 28,  0},      /* NOBODY HOME: two notes that soon leave, a key now and then, a flute from another roof */
    {SAW,    6600, 230, 62, 20, CHOIR,    0, 0, WIRE,   0, 135, 0, GLASS,    0, 135, 14, 12,  0,   0, 140,   0, 132, 40, 18, 40},      /* MORNING, MAYBE: strings, high up, opening slowly over a deep bass; one voice */
    {ORGAN,  3300, 130, 55, 16, BAMBOO,   0, 4, WIRE, -12,  65, 2, WIRE, 17000,  80,  5, 12,  0, 105,  70,  84,   0,  0, 10,  0},      /* NIGHT MARKET: plucked strings, two of them, close by; hardly a pipe under it */
    {REED,  10000, 140, 50, 17, HUM,      0, 0, GLASS,  0,   0, 5, TINE, 21000, 110,  6, 12, 70, 235, 100,  86, 122,  0, 10,  0},      /* LOST SIGNAL: no bass, thin reeds, a pulse that comes and goes, and a beacon that calls and waits */
    {ORGAN,  5300, 110, 54, 15, HUM,     12, 2, GLASS,  0,  62, 4, GLASS, 3300, 100,  0,  0,  0,   0,   0,   0, 112, 60,  0, 20},      /* TOP FLOOR: light, high, hardly any bass */
    {SAW,    8100, 220, 57, 20, SAW,    -12, 0, TINE, -12, 105, 0, TINE,     0, 160,  0,  0,  0,   0, 130,   0, 105, 70,  0, 25},      /* AFTER CURFEW: dark and long, a cello by itself */
};
#define BD (&BAND[M.mv])
#define MAXPH 8
typedef struct { i32 at; u8 note, on, bell; i32 dur; u8 slide; } pn_t;
static struct {
    u8 nxt;                                                       /* which chord is next, unless a hand says otherwise */
    u8 mv, ch, count, since, play, keep;                          /* movement, chord; how many chords so far; how many without a phrase; keep: SAVE */
    u8 inst, sound, rnote, nplayed;                               /* what the keys play; what the last phrase was on */
    i32 t, len, age;                                              /* blocks into this chord, its length; blocks since power-on */
    i32 quiet;                                                    /* blocks since a key was down */
    u32 keys, was;                                                /* the keys that are down */
    u8 knote[NV], kkey[NV];
    i8 oct;
    u8 more;                                                      /* SELECT: how much happens, 0..127 */
    i8 mot[6]; u8 motl[6], motn;                                  /* the motif: steps from its first note, lengths in 1/16 s */
    i8 kmot[6]; u8 kmotl[6], kmotn;                               /* the one that was kept */
    pn_t ph[MAXPH * 2]; u8 nph;
    i32 title;                                                    /* blocks its name still shows */
    u8 mvch, reply, spread, vibr, come, stay, fast, apart, pace, lean, come2, stay2, spread2; i32 hit, katt;                  /* for the picture */
    u8 shut, shuts; i32 bellat; i32 fs; u8 fi, fat, fresh, want, wantt;                        /* what moves under it: when the next one comes, which it is */
} M;
/* The player's own chords: up to eight, round and round, played by the band of whichever song PRESETS is on. Each is up to four notes, all of them on the FM-1's own keys (F3 to G5), and a bass note.
 * They are made on their page (over.c page_own), while it is open (ed): keys that go down together become the chord where the cursor is, and it goes on to the next; one key by itself puts its note in, or takes it out; KNOB 1..4: which chord, which of its notes, up or down, which kind.
 * One step back: HOME tapped, on the page. tm: one of them has a length of its own, so all of them keep to theirs: no chance in it, and no tune that makes a chord wait; what is left of the tune goes on over the next chord, on its notes.
 * m: how many there are; n: how many the band plays (0: the song's own); sel: the cursor, m is the empty place behind the last; note: 0 all of it, 1 the bass, 2.. its notes; stay: the song does not end; pad: what the chords are played on (0: as the song has it) */
enum { KINDS = 8, KEY_LO = 53, KEY_HI = 79 };
#define KD_(n, a, b, c, d) {n, {a, b, c, d}, 1 << a | 1 << b | 1 << c | 1 << d}
static const struct { const char *n; u8 i[4]; u16 m; } KD[KINDS] = {KD_("", 0, 4, 7, 0), KD_("m", 0, 3, 7, 0), KD_("7", 0, 4, 7, 10), KD_("maj7", 0, 4, 7, 11), KD_("m7", 0, 3, 7, 10), KD_("sus2", 0, 2, 7, 0), KD_("sus4", 0, 5, 7, 0), KD_("dim", 0, 3, 6, 0)};
static const char *const PCN[12] = {"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
typedef struct { u8 v[4], b; i8 l; u8 s; } oc_t;                 /* its notes, its bass, how long it stays (LQ: 0 is as long as the song's own), what it is played on (PK: 0 is what CHORD SOUND says) */
static const u8 LQ[8] = {1, 2, 3, 4, 6, 8, 12, 16};              /* a quarter, a half, three quarters, once, one and a half, twice, three times, four times */
enum { ON_ALL, ON_BASS, ON_NOTE, ON_TURN = 6, ON_LEN, OH = 8 };   /* what KNOB 2 has picked; how many steps can be taken back */
enum { TIP_NO, TIP_KIND = 9, TIP_UNDO, TIP_NONE, TIP_GONE, TIP_ALG, TIP_DEL, TIP_SND };                /* what the page says for a moment: 1 + what KNOB 2 has picked, or one of these */
typedef struct { oc_t o[8]; u8 m, sel; } oh_t;
static struct { oh_t h[OH], was; u8 at, n, kd; u32 did; } oh;     /* the steps back; was: as it is before a hand does something; kd: the kind before KNOB 4 was turned; did: what was done last (one knob that turns on and on is one step) */
static struct { u8 n, m, off, sel, note, stay, pad, ed, tm, tip; u16 tipt, gone; oc_t o[8]; u16 sc[8]; chord_t c[8]; char nm[8][12]; u8 kd[8], rt[8], as[8][5]; u16 fit[8]; u8 sp, pn; i32 pa; u32 got, old; i32 wait; } own;      /* (old: keys that were down before the page opened: they are not for it; sp: the instrument that plays now; pn: the notes that still wait for a voice, pa: how slowly they come; as: the notes and the bass of each that c, nm, kd, rt and fit were made from; fit: the scales, of the twelve, that have most of it) */
static char *u_s(char *p, const char *s);
static u32 own_len(const oc_t *o) { u32 k = 0; while (k < 4 && o->v[k]) k++; return k; }
static void own_sort(oc_t *o) { u32 i, j; for (i = 1; i < 4; i++) for (j = i; j && o->v[j] && (!o->v[j - 1] || o->v[j] < o->v[j - 1]); j--) { const u8 x = o->v[j]; o->v[j] = o->v[j - 1]; o->v[j - 1] = x; } }
static u32 omask(const oc_t *o) { u32 m = 0, k; for (k = 0; k < 4; k++) if (o->v[k]) m |= 1u << o->v[k] % 12; return m; }
#define MAJ_(j) ((0xAB5u << (j) | 0xAB5u >> (12u - (j))) & 0xFFFu)
static void own_make(void)                    /* what the band plays, what may sound over it, what it is called. One that has the notes it had is not worked out again: this comes in the block where a hand has changed one of eight */
{
    u32 k, j, i, x, all = 0; u8 in[12]; own.n = own.off ? 0 : own.m; own.tm = 0; for (k = 0; k < own.n; k++) own.tm |= own.o[k].l != 0;
    for (k = 0; k < own.m; k++) {
        const oc_t *o = &own.o[k]; chord_t *c = &own.c[k]; u8 *as = own.as[k];
        if (o->b != as[4] || o->v[0] != as[0] || o->v[1] != as[1] || o->v[2] != as[2] || o->v[3] != as[3]) {
            const u32 len = own_len(o), om = omask(o), b = o->b % 12u; u32 best = 0, r = b, a = 0; char *p; for (j = 0; j < 4; j++) as[j] = c->v[j] = o->v[j]; as[4] = c->bass = o->b; c->m = (u16)(om | 1u << b);
            for (j = len, i = 0; j < 4 && i < 16; i++) { const u32 y = o->v[a] + (i < 4 ? 12u : i < 8 ? 24u : i < 12 ? (u32)-12 : (u32)-24); u32 q; if (++a == len) a = 0; if (y > 84 || y < 48) continue; for (q = 0; q < j && c->v[q] != y; q++) {} if (q == j) c->v[j++] = (u8)y; }      /* fewer than four: they come an octave higher or lower too, so that it is as full as the others */
            while (j < 4) c->v[j] = c->v[0], j++;
            for (j = 0; j < 12; j++) { const u32 w = (u32)__builtin_popcount(MAJ_(j) & c->m); if (w > best) best = w, own.fit[k] = 0; if (w == best) own.fit[k] |= (u16)(1u << j); }
            own.kd[k] = 255; own.rt[k] = (u8)b; for (j = 0; j < 12 && own.kd[k] == 255; j++, r = r == 11u ? 0 : r + 1u) if (om >> r & 1u) for (x = (om >> r | om << (12u - r)) & 0xFFFu, i = 0; i < KINDS; i++) if (KD[i].m == x) { own.kd[k] = (u8)i; own.rt[k] = (u8)r; p = u_s(u_s(own.nm[k], PCN[r]), KD[i].n); if (j) u_s(u_s(p, "/"), PCN[b]); break; }
            if (own.kd[k] == 255) u_s(u_s(own.nm[k], PCN[b]), "?");      /* (F?: something on F that is none of the list) */
        }
        all |= c->m; for (j = 0; j < 3; j++) c->nx[j] = (u8)(k + 1u == own.m ? 0 : k + 1u);
    }
    for (j = 0; j < 12; j++) in[j] = (u8)(__builtin_popcount(MAJ_(j) & all) + 1);
    for (k = 0; k < own.m; k++) { u32 best = 0; for (x = own.fit[k]; x; x &= x - 1u) { j = (u32)__builtin_ctz(x); if (in[j] > best) best = in[j], own.sc[k] = (u16)MAJ_(j); } }      /* the scale that has most of it, and then most of the others: what is played over them stays in one key if they do */
}
static const chord_t *CH(void) { return own.n ? &own.c[M.ch] : &MV[M.mv].c[M.ch]; }
static u32 cmask(const chord_t *c) { return c->m; }
static u32 rubs(u32 m) { return (m << 1 | m >> 11 | m >> 1 | m << 11) & 0xFFFu; }
/* what may sound for long over this chord: the scale, without what is a semitone from one of the chord's own notes, and those notes */
static u32 okmask(const chord_t *c) { u32 m = cmask(c); return ((own.n ? own.sc[M.ch] : MV[M.mv].scale) & ~rubs(m)) | m; }
static i32 snap(i32 n, u32 m, i32 way) { i32 k; for (k = 0; k < 7; k++) { if (m >> ((n + way * k + 120) % 12) & 1) return n + way * k; if (m >> ((n - way * k + 120) % 12) & 1) return n - way * k; } return n; }
static i32 step(i32 n, i32 by, u32 m) { i32 d = by < 0 ? -1 : 1; by *= d; n = snap(n, m, d); while (by) { n += d; if (m >> (n + 120) % 12 & 1) by--; } return n; }
static i32 pace_of(i32 v) { return v < 50 ? 60 + v * 40 / 50 : 100 + (v - 50) * 3; }           /* how long a chord stays, of a hundred: 60, as it is, 250 */
static i32 apart_of(i32 v) { return v < 50 ? 20 + v * 80 / 50 : 100 + (v - 50) * 4; }          /* how far apart ARP's notes are: a fifth, as it is, three times */
static i32 far_(i32 send) { const i32 h = BD->hall; return h ? h * 128 : send; }      /* how much of it goes to the hall */
static i32 ms(i32 t) { return (i32)((i64)t * CTL / 1000); }
static u32 thin(u32 m)                                            /* a chord's own seconds: of two that rub, the melody keeps the upper out */
{
    u32 k, c = cmask(CH()); for (k = 0; k < 12; k++) if ((c >> k & 1) && (c >> (k + 1) % 12 & 1)) m &= ~(1u << (k + 1) % 12); return m;
}

enum { PADS = 6 };
static const struct { const char *n; u8 k; } PK[PADS] = {{"SONG", 0}, {"BRASS", SAW}, {"SOFT HUM", HUM}, {"CHOIR", CHOIR}, {"ORGAN", ORGAN}, {"REED", REED}};
static u32 pad_of(void) { return own.n && M.ch < own.n && own.o[M.ch].s ? own.o[M.ch].s : own.pad; }      /* the chord's own instrument, or what CHORD SOUND says */
static u32 pad_kind(void) { const u32 p = pad_of(); return p ? PK[p].k : BD->pad; }
static const u8 PADQ[MOVES][PADS - 1] = {{64, 39, 175, 82, 105}, {22, 11, 64, 28, 24}, {76, 64, 198, 110, 143}, {64, 38, 141, 69, 71}, {81, 30, 147, 64, 113}, {25, 10, 32, 16, 64}, {54, 32, 139, 64, 95}, {64, 43, 189, 88, 88}};      /* how much of the song's own level each of them gets, 64 is all of it: measured, so that they are as loud as the song's own (test/padlev.py) */
static i32 pad_lev(void) { const u32 p = pad_of(); return p ? BD->padl * PADQ[M.mv][p - 1] / 64 : BD->padl; }
static __attribute__((noinline)) void pad(voice_t *v, i32 note, i32 atk, u32 k)      /* (by itself: put into chord_to, its 16-bit loads came right after the dice's multiply, test/near.py) */
{
    static const i16 PAN[5] = {-9000, 11000, -15000, 16000, 0}; const band_t *b = BD; const i32 pl = pad_lev();
    v_on(v, pad_kind(), note, atk * b->patk / 100, 5200, pl - (note > 70 ? pl * 3 / 16 : 0), PAN[k], far_(24000));
    v->base = (b->base << 12) + (i32)rn(3 << 12); v->amt = (b->amt << 12) + S.arc / 3 + (S.glow >> 8) * 340 + S.lift * 3; v->fatk = v->atk * 3 / 4; v->fdec = (1 << 20) / (CTL * 7);
}
static void pads_feed(void)                     /* the notes that wait for a voice of their own */
{
    u32 j, k; for (j = 0; j < 4; j++) if (own.pn >> j & 1u) { for (k = 0; k < V_LEAD && vv[k].on; k++) {} if (k == V_LEAD) return; pad(&vv[k], CH()->v[j] + BD->up, own.pa + (i32)rn(300), j); own.pn &= (u8)~(1u << j); }
}
/* the chord on its instrument. What both chords have goes on; the rest goes, and the new comes, slowly. If the player has given it another instrument than the one before, the notes change hands one after the other: each of the old fades, a little longer than the one before it, and a new one comes in its place.
 * All at once would be four full voices cut off, which is heard as a click, and all of them faded first would be a hole */
static void pads(i32 atk)
{
    const chord_t *c = CH(); const i32 up = BD->up; const u32 pd = pad_kind(), sp = pad_of(), out = BD->mask ? 15u & ~(u32)BD->mask : 0u; u32 k, j, held = out, swap = 0;
    for (k = 0; k < V_LEAD; k++) swap |= vv[k].on && vv[k].kind != pd; swap = swap && (sp != own.sp || own.pn); own.sp = (u8)sp; own.pn = 0;
    for (k = 0; k < V_LEAD; k++) {
        voice_t *v = &vv[k]; u32 keep_ = 0;
        if (!v->on || !v->gate) continue;
        if (v->kind != pd || M.fresh) { v->gate = 0; continue; }      /* another band */
        for (j = 0; j < 4; j++) if (!(held >> j & 1) && v->to == (c->v[j] + up) << 12 && v->age < CTL * 26) { held |= 1u << j; keep_ = 1; break; }
        if (!keep_) v->gate = 0;
    }
    if (swap) {
        const i32 step = clampi(atk / 12, 40, 250); i32 n = 60; for (k = 0; k < V_LEAD; k++) if (vv[k].on && !vv[k].gate) { const i32 r = (1 << 20) / ms(n); if (vv[k].rel < r) vv[k].rel = r; n += step; }
        own.pa = atk < 1200 ? atk : 1200; own.pn = (u8)(15u & ~held); pads_feed(); return; }
    for (j = 0; j < 4; j++) {
        voice_t *b = 0;
        if (held >> j & 1) continue;
        for (k = 0; k < V_LEAD; k++) if (!vv[k].on) { b = &vv[k]; break; }
        if (!b) for (k = 0; k < V_LEAD; k++) if (!vv[k].gate && (!b || vv[k].e < b->e)) b = &vv[k];
        if (b) { if (b->kind != pd) v_leave(b); i32 e = b->on && b->kind == pd ? b->e : 0, s1 = b->s1, s2 = b->s2, s3 = b->s3, s4 = b->s4; pad(b, c->v[j] + up, atk + (i32)rn(900), j); if (e) { b->e = e / 2; b->s1 = s1; b->s2 = s2; b->s3 = s3; b->s4 = s4; } }
    }
}
static void chord_to(u32 to, i32 atk)
{
    const chord_t *c; M.ch = (u8)to; c = CH(); S.root = c->bass; S.ct[0] = c->v[1]; S.ct[1] = c->v[3]; pads(atk);
    M.fresh = 0; M.fs = ms(700); M.fi = 0;
    {   voice_t *v = &vv[V_BASS]; i32 e = v->on ? v->e : 0, s = v->s4;
        v_on(v, BASS, c->bass, atk * 2 / 3, 4200, 45 * BD->bass * (64 - (S.dawn >> 10)) / 64, 0, 9000); v->e = e; v->fe = e; v->s1 = v->s2 = v->s3 = v->s4 = s;
        v->p = v->to; v->base = 54 << 12; v->amt = 16 << 12; v->det = 120; }
    {   u32 r = rn(10); M.nxt = c->nx[r < 5 ? 0 : r < 8 ? 1 : 2]; }
    M.t = 0; M.len = ms((8500 + (i32)rn(5200) + (127 - M.more) * 26) * BD->pace / 100);
    if (own.tm) M.len = ms((11100 + (127 - M.more) * 26) * BD->pace / 100) / 4 * LQ[own.o[to].l + 3];
    M.len += M.len / 64 * (S.dawn >> 10) * 26 / 32;                  /* (and it takes longer: by four tenths) */
    if (M.pace != 50) M.len = M.len * pace_of(M.pace) / 100;
}
static void pad_pick(u32 k) { own.pad = (u8)k; pads(500); }      /* CHORD SOUND: heard right away, or as soon as the band is back, and the chord ends when it would have */
static void room(i32 t) { if (!own.tm && M.len - M.t < t) M.len = M.t + t; }      /* the chord waits for a tune */
static void say(i32 at, i32 note, i32 dur, u32 bell, u32 slide)
{
    pn_t *p; u32 k, j;
    if (M.nph >= ARRN(M.ph)) { for (k = j = 0; k < M.nph; k++) if (!M.ph[k].on || (M.ph[k].on == 1 && !M.ph[k].bell)) M.ph[j++] = M.ph[k]; M.nph = (u8)j; if (j >= ARRN(M.ph)) return; }      /* (what has been played makes room) */
    p = &M.ph[M.nph++]; p->at = at; p->note = (u8)clampi(note, 40, 100); p->dur = dur; p->on = 0; p->bell = (u8)bell; p->slide = (u8)slide;
}
static void motif_new(void)
{
    static const i8 SH[9][5] = {{0, 1, 3, 2, 0}, {0, 4, 3, 1, 2}, {0, -1, 1, 4, 3}, {0, 2, 1, -2, -1}, {0, 3, 4, 2, 0}, {0, -2, 1, 0, 0}, {0, 5, 4, 2, 1}, {0, 1, -1, -3, -2}, {0, 2, 4, 5, 3}};
    static const u8 LN[5][5] = {{20, 9, 26, 13, 60}, {11, 32, 11, 24, 60}, {28, 14, 14, 40, 60}, {8, 8, 40, 18, 60}, {36, 18, 9, 9, 60}};
    u32 a = rn(9), b = rn(5), k;
    M.motn = (u8)(3 + rn(3));
    for (k = 0; k < M.motn; k++) { M.mot[k] = SH[a][k]; M.motl[k] = LN[b][k]; }
}
/* a phrase: the motif from a note of the chord, said again, turned over or cut short; its last note is the chord's own and long */
static void phrase(i32 at, i32 from, i32 way, u32 bell)
{
    u32 ok = thin(okmask(CH())), own = thin(cmask(CH())), n = M.motn, k, turn = way < 0, cut = rn(4) == 0;
    i32 note = snap(from, own, 1), first = note;
    if (bell) vv[V_LEAD].gate = 0;                                 /* (the tune may have been cut short in the middle of a note) */
    if (cut && n > 3) n--;
    for (k = 0; k < n; k++) {
        i32 st = turn ? -M.mot[k] : M.mot[k], d = M.motl[k] * 62 * (92 + (i32)rn(22)) / 100 * (BD->tv ? BD->tv : 100) / 100, last = k == n - 1;
        note = step(first, st, ok);
        if (last || d > 1500) note = snap(note, own, turn ? -1 : 1);
        while (note > (bell ? 94 : 82)) note -= 12;
        while (note < (bell ? 67 : 55)) note += 12;
        if (last) d = 3300 + (i32)rn(2600);
        say(at, note, ms(d), bell, k && rn(3) == 0);
        at += ms(d);
    }
    M.sound = (u8)bell; M.since = 0;
}
static void glass(i32 at, u32 n)
{
    u32 own = thin(cmask(CH())), k; i32 note = snap(74 + (i32)rn(11), own, 1);
    for (k = 0; k < n; k++) {
        say(at, note, ms(300), 1, 0);
        at += ms(260 + (i32)rn(5) * 260); note = step(note, (i32)rn(5) - 2 + (note < 74) - (note > 86), own);
    }
}
static void move_to(u32 m, i32 atk)
{
    M.mv = (u8)(m % MOVES); M.count = 0; M.fresh = 1; M.mvch = (u8)(7 + rn(4)); M.nph = 0; M.title = CTL * 7; M.since = 1; M.shuts = 0; if (M.shut == 1) M.shut = 2, S.lift = 32767;
    if (M.keep) { u32 k; M.motn = M.kmotn; for (k = 0; k < 6; k++) M.mot[k] = M.kmot[k], M.motl[k] = M.kmotl[k]; } else motif_new();
    vv[V_LEAD].gate = 0;
    chord_to(0, atk);
    v_on(&vv[V_BELL + 3], DRUM, 41, 1, 1, 13000, 0, 32767);
}
/* a hand on PRESETS: it goes there once the knob has rested for 80 ms, and not to every song on the way */
static void go_to(u32 m) { M.want = (u8)(m % MOVES + 1u); M.wantt = 55; }
#define NIGHT_ (CTL * 60 * 170)          /* a night: from 2:11 to 5:01, and then another one */
static u32 minute_(i32 age) { return 131u + (u32)(age % NIGHT_) / (u32)(CTL * 60); }      /* what the clock says */
static void own_heard(void)                   /* it has been changed, or looked at: the band plays the one at the cursor, and waits there a while */
{
    const u32 was = own.n; const i32 t = M.t; u32 k; own_make(); own.wait = CTL * 6; if (M.shut == 1) M.shut = 3;      /* (a hand here opens it as one on the keys does) */
    if (!own.n) { if (was) { M.nph = 0; vv[V_LEAD].gate = 0; chord_to(0, 1500); } return; }
    if (own.sel < own.n || !was || M.ch >= own.n) { if (!S.pause) M.nph = 0, vv[V_LEAD].gate = 0; chord_to(own.sel < own.n ? own.sel : 0, 350); if (S.pause) for (k = 0; k < M.nph; k++) M.ph[k].at -= t; }      /* (what one plays oneself goes on, and the chord's clock begins again) */
    else M.nxt = (u8)((M.ch + 1u) % own.n);      /* (never one that is gone: neither now nor next. With the band off it goes there too, and nobody hears it) */
}
static void own_set(void) { own.off = 0; own_heard(); }      /* one has been changed: that is heard, also when they were switched off */
static void own_kind(u32 k, u32 r, u32 kd)    /* the chord of a list: close together from F3 up, and one of them an octave higher. Open, as the songs have it */
{
    oc_t *o = &own.o[k]; u32 j, i = 1, n = KD[kd].i[3] ? 4 : 3; o->b = (u8)(36 + r); for (j = 0; j < 4; j++) o->v[j] = j < n ? (u8)(KEY_LO + (r + KD[kd].i[j] + 7u) % 12u) : 0; own_sort(o);
    if (n == 3) o->v[3] = (u8)(KEY_LO + (r + 7u) % 12u + 12u); else { for (j = 0; j < 3; j++) if (o->v[j + 1] - o->v[j] < 2) i = j; o->v[i] += 12; } own_sort(o);
}
static void own_before(void); static void own_after(u32 did, u32 kd);
static void own_on(u32 on) { u32 k; if (on && !own.m) { own_before(); for (own.m = 4, k = 0; k < 4; k++) own.o[k].l = 0, own.o[k].s = 0, own_kind(k, (const u8[4]){9, 5, 0, 7}[k], (const u8[4]){4, 3, 0, 0}[k]); own_after(0, 0); } own.off = !on; own.sel = own.note = 0; own_heard(); own.wait = 0; }      /* (none yet: four to begin with) */
static void own_gone(void) { u32 k; for (k = own.sel; k + 1u < own.m; k++) own.o[k] = own.o[k + 1]; if (own.sel < own.m) own.m--; own.note = 0; }
static void own_new(void) { if (own.sel >= own.m) { static const oc_t no; own.sel = own.m; own.o[own.m++] = no; own.off = 0; } }
static u32 oc_same(const oc_t *a, const oc_t *b) { u32 k; for (k = 0; k < 4; k++) if (a->v[k] != b->v[k]) return 0; return a->b == b->b && a->l == b->l && a->s == b->s; }
enum { DID_CLEAR = 1 << 16 };
static u32 oh_same(const oh_t *h) { u32 k; if (h->m != own.m) return 0; for (k = 0; k < own.m; k++) if (!oc_same(&h->o[k], &own.o[k])) return 0; return 1; }
static void own_before(void) { u32 k; for (k = 0; k < 8; k++) oh.was.o[k] = own.o[k]; oh.was.m = own.m; oh.was.sel = own.sel; }
static void own_after(u32 did, u32 kd)        /* did: what it was, 0 for what is always a step of its own; kd: the kind it had */
{
    if (oh_same(&oh.was)) { if (did != oh.did && oh.did != DID_CLEAR) oh.did = 0; return; }      /* (nothing has changed; CLEAR CHORDS in the list can be taken back until something does) */
    if (!did || did != oh.did) { oh.h[oh.at] = oh.was; oh.at = (u8)((oh.at + 1u) % OH); if (oh.n < OH) oh.n++; oh.kd = (u8)kd; } oh.did = did;
}
static void own_tip(u32 what) { own.tip = (u8)what; own.tipt = CTL * 4; }
static void own_undo(void)                    /* one step back */
{
    u32 k; const oh_t *h; do { if (!oh.n) { oh.did = 0; own_tip(TIP_NONE); return; } oh.n--; oh.at = (u8)((oh.at + OH - 1u) % OH); h = &oh.h[oh.at]; } while (oh_same(h));
    for (k = 0; k < 8; k++) own.o[k] = h->o[k]; own.m = h->m; own.sel = h->sel; own.note = 0; own.off = 0; oh.did = 0; own_heard(); own_tip(TIP_UNDO);
}
static void own_clear(void) { own_before(); own.m = 0; own.sel = own.note = 0; own_after(DID_CLEAR, 0); own_heard(); }      /* all of them gone */
static void oc_turn(oc_t *o, i32 d)           /* the same notes, turned over: each goes to the next of the chord's, up or down; past one end of the lowest two octaves it comes in at the other, so every chord goes round and nothing is lost */
{
    const u32 m = omask(o), n = own_len(o); oc_t w = *o; u32 k, j; for (k = 0; k < n; k++) { i32 x = o->v[k]; do { x += d; if (x >= KEY_LO + 24) x -= 24; else if (x < KEY_LO) x += 24; } while (!(m >> x % 12 & 1)); w.v[k] = (u8)x; }
    for (k = 1; k < n; k++) for (j = 0; j < k; j++) if (w.v[j] == w.v[k]) return; own_sort(&w); *o = w;      /* (only from the three highest keys can two meet) */
}
static u32 oc_turns(const oc_t *o, u32 *at)   /* how many ways there are; and which it is, from 1, the lowest */
{
    oc_t w = *o; u32 n = 0, k, sum, low = ~0u, was = 0; do { oc_turn(&w, -1); n++; for (sum = k = 0; k < 4; k++) sum += (u32)w.v[k] << 15; for (k = 0; k < 3; k++) sum += (u32)w.v[k] << (10 - 5 * k); if (sum < low) low = sum, was = n; } while (n < 8 && !oc_same(&w, o)); *at = was % n + 1u; return n;
}
static u32 on_at(u32 note, u32 len) { return note == ON_ALL ? 0 : note == ON_TURN ? 1 : note == ON_LEN ? len + 3u : note + 1u; }      /* KNOB 2: all of it, turned over, the bass, its notes, how long */
static u32 on_of(u32 at, u32 len) { return !at ? ON_ALL : at == 1 ? ON_TURN : at == len + 3u ? ON_LEN : at - 1u; }
static void own_does(u32 i, i32 n)
{
    const i32 d = n > 0 ? 1 : -1; const u32 there = own.sel < own.m, places = own.m < 8 ? own.m + 1u : 8u; oc_t *o = &own.o[own.sel]; u32 k; i32 x;
    if (i == 0) { own.sel = (u8)((own.sel + (d > 0 ? 1u : places - 1u)) % places); own.note = 0; if (own.sel < own.m) own_heard(); return; }
    if (i == 3) {                              /* the kind. To the left of the first: the chord goes. Where it was before the knob was turned, it is as it was, however it was played in; one that has no name lies to the left of the first. That click only says so, and one more, after a moment, does it: a chord doesn't go by accident */
        const oh_t *h = &oh.h[(oh.at + OH - 1u) % OH]; const u32 on = oh.did == (4u | (u32)own.sel << 4) && oh.n, made = on && own.sel >= h->m; oc_t was; i32 from, at;      /* (made: by this very turn, so there is nothing it was before) */
        if (!there) { if (d > 0) { own_new(); own_kind(own.sel, own.sel ? own.rt[own.sel - 1] : 0, 0); own_set(); } return; }
        if (d > 0) own.gone = 0; else if (own.gone) { own.gone = CTL * 3 / 5; return; }      /* (one goes at a time, however fast the knob is turned) */
        was = on ? h->o[own.sel] : *o; from = made ? -9 : on ? oh.kd : own.kd[own.sel]; if (from == 255) from = -1; at = own.kd[own.sel] == 255 ? -1 : own.kd[own.sel];
        x = at + d; if (x >= KINDS) return; if (x == from) *o = was; else if (x < 0) { own.gone = CTL * 3 / 5; if (own.tip != TIP_DEL) { own.tip = TIP_DEL; own.wait = CTL * 6; return; } own_gone(); } else own_kind(own.sel, own.rt[own.sel], (u32)x); own.note = 0; own_set(); return; }
    if (!there) return;
    if (i == 1) { const u32 len = own_len(o), N = len + 4u; own.note = (u8)on_of((on_at(own.note, len) + (d > 0 ? 1u : N - 1u)) % N, len); own.wait = CTL * 6; return; }
    if (own.note == ON_LEN) { x = o->l + d; if (x < -3 || x > 4) return; o->l = (i8)x; own_set(); return; }
    if (own.note == ON_TURN) { oc_turn(o, d); own_set(); return; }
    if (own.note != 1) {                       /* up or down: a note by itself goes past the others; all of it goes round at the ends of the keys */
        if (own.note) { x = o->v[own.note - 2]; do { x += d; for (k = 0; k < 4 && o->v[k] != x; k++) {} } while (k < 4); if (x < KEY_LO || x > KEY_HI) return; o->v[own.note - 2] = (u8)x; own_sort(o); for (k = 0; k < 4; k++) if (o->v[k] == x) own.note = (u8)(k + 2); }
        else { static const i8 AT[5] = {0, 12, -12, 24, -24}; u8 w[4] = {0, 0, 0, 0}; u32 z = 0, a, g; for (k = 0; k < 4 && o->v[k]; k++) for (a = 0; a < 5; a++) { x = o->v[k] + d + AT[a]; if (x < KEY_LO || x > KEY_HI) continue; for (g = 0; g < z && w[g] != x; g++) {} if (g == z) { w[z++] = (u8)x; break; } } if (z < own_len(o)) return; for (k = 0; k < 4; k++) o->v[k] = w[k]; own_sort(o); } }
    if (own.note < 2) o->b = (u8)(36 + (o->b + 12 + d) % 12);
    own_set();
}
static void own_knob(u32 i, i32 n)
{
    const u32 s = own.sel, m = own.m, kd = s < m ? own.kd[s] : 255u, did = i == 3 ? 4u | s << 4 : i == 2 ? 3u | s << 4 | (u32)own.note << 8 : 0;
    own_before(); own_does(i, n); if (i == 0) { if (oh.did != DID_CLEAR) oh.did = 0; own.tip = 0; if (own.sel < own.m) own_tip(TIP_ALG); } else { own_after(own.m < m ? 0 : did, kd); if (i == 2 && oh.did == did) oh.did = 3u | s << 4 | (u32)own.note << 8; if (own.m < m) own_tip(TIP_GONE); else if (own.sel >= own.m) own.tip = 0; else own_tip(i != 3 ? 1u + own.note : own.gone ? own.tip : TIP_KIND); }      /* (nothing there: what the keys do) */
}
static void own_sound(i32 n)                   /* ALGORITHM: what this chord is played on. The first click only says it, those that follow while it is still there change it: nobody is to do that by accident */
{
    const u32 s = own.sel, x = own.tip == TIP_SND; if (s >= own.m) { own.tip = 0; return; } own.wait = CTL * 6;
    if (x) { own_before(); own.o[s].s = (u8)((own.o[s].s + (n > 0 ? 1u : PADS - 1u)) % PADS); own_set(); own_after(5u | s << 4, own.kd[s]); } own_tip(TIP_SND);
}
static const char *own_on_what(u32 k) { const u32 x = own.o[k].s; return x || !own.pad ? PK[x].n : "AS IN CHORD SOUND"; }
static void own_plays(void)                    /* the keys, while the page is open: all of them are up again */
{
    u32 k, n = 0, low = 0, mask = own.got; oc_t *o; own.got = 0; for (k = 27; k--;) if (mask >> k & 1u) n++, low = k;
    if (n > 1) { const u32 last = own.sel >= own.m; own_new(); o = &own.o[own.sel]; for (k = 0; k < 4; k++) o->v[k] = 0; for (n = k = 0; k < 27 && n < 4; k++) if (mask >> k & 1u) o->v[n++] = (u8)(KEY_LO + k); o->b = (u8)(36 + (KEY_LO + low) % 12u); own_set(); own.note = 0; if (last && own.m < 8) own.sel = own.m; return; }
    {   const u8 x = (u8)(KEY_LO + low); const u32 is = own.sel < own.m; own_new(); o = &own.o[own.sel]; if (!is) o->b = (u8)(36 + x % 12u); n = own_len(o); for (k = 0; k < n && o->v[k] != x; k++) {}
        if (k < n) { if (n > 1) o->v[k] = 0; else own_gone(); } else { if (n == 4) { u32 j; for (k = j = 0; j < 4; j++) { const i32 p = o->v[j] - x, q = o->v[k] - x; if (p * p < q * q) k = j; } } o->v[k] = x; } if (own.sel < own.m) own_sort(o); own.note = 0; own_set(); }      /* (a fifth note takes the place of the nearest) */
}
static void own_keys(u32 mask)                /* (with every key that moves, up to sixteen in a block: only the last one up has something to compare) */
{
    if (mask) { own.got |= mask; return; } if (!own.got) { if (oh.did != DID_CLEAR) oh.did = 0; return; }
    own_before(); own_plays(); own_after(0, 0); if (!oh_same(&oh.was)) { own.tip = 0; if (own.m < oh.was.m) own_tip(TIP_GONE); }
}
static void tune_on(i32 t)                    /* what is left of a tune, t blocks into the last chord: on over this one, on its notes */
{
    const u32 ok = thin(okmask(CH())); u32 k, j = 0; for (k = 0; k < M.nph; k++) if (!M.ph[k].on) { pn_t p = M.ph[k]; p.at -= t; p.note = (u8)snap(p.note, ok, 1); M.ph[j++] = p; } M.nph = (u8)j;
}
static void next_chord(i32 atk)
{
    const i32 t = M.t;
    u32 to = M.nxt, busy = (((u32)M.more + 40u + (u32)(S.arc >> 9)) * (u32)(32768 - S.dawn * 3 / 4)) >> 15;      /* (towards morning there is less of everything) */
    if (++M.count >= M.mvch) { if (!own.n && !own.stay) { move_to(M.mv + 1u, 3800); return; } M.count = 0; M.shuts = 0; }
    if (M.shut == 1) { M.shut = 2; S.lift = 32767; }               /* it opens, on this one */
    else if (!M.shuts && M.count * 8 >= M.mvch * 5 && M.quiet > CTL * 8 && M.len > ms(3500)) M.shut = M.shuts = 1;      /* once in a song, past its middle, everything closes down over one chord (not a very short one) */
    if (own.tm && LQ[own.o[to].l + 3] < 4) atk = atk * LQ[own.o[to].l + 3] / 4;
    chord_to(to, atk); if (own.tm && M.shut != 2) tune_on(t); else M.nph = 0; vv[V_LEAD].gate = 0;
    if (M.shut == 2) { phrase(ms(2600), 67 + (i32)rn(8), rn(3) ? 1 : -1, 0); M.since = 0; return; }      /* and the tune comes in with it */
    if (M.quiet < CTL * 4 || M.nph) return;                        /* somebody is playing: listen */
    if (own.tm && (i32)rn(4) >= LQ[own.o[to].l + 3]) return;       /* (short chords: no more tunes in a minute than with long ones) */
    if (M.since >= 2 + (S.dawn * 5 >> 15) || rn(256) < busy + BD->talk) {
        phrase(ms(1500 + (i32)rn(1900)), 60 + (i32)rn(14) + (S.arc >> 12), rn(3) ? 1 : -1, rn(4) < BD->bells);
        if (rn(256) < busy / 2) glass(ms(7600), 2 + rn(2));
    } else { M.since++; if (rn(256) < busy + 30u) glass(ms(2200 + (i32)rn(2500)), 2 + rn(4)); }
}

/* ------------------------------------------------------------ the hands */
static const char *const INST[INSTS] = {"BRASS", "GLASS", "SOFT HUM", "ELECTRIC PIANO", "CHOIR", "BAMBOO", "PLUCKED STRING", "REED"};
#define DIES(i) ((i) == 1 || (i) == 3 || (i) == 6)      /* struck: it dies away by itself */
#define HIGH(i) ((i) == 1 || (i) == 2)
static void struck(voice_t *v, u32 kind) { if (kind == TINE) v->amt = 13000, v->soft = 16; else if (kind == WIRE) v->amt = 16000, v->soft = 9, v->p = v->to + 1100, v->slide = 1400; }
/* how they are set (ENV, LFO). 0 and 100 are what QUICK HANDS and SLOW HANDS were; in between it goes by the square, so that there is as much to turn where it is quick */
static i32 hq(i32 a, i32 b, i32 v) { return a + (b - a) * (v * v) / 10000; }
static const i16 REL_[INSTS][2] = {{2600, 6500}, {1, 1}, {1900, 5500}, {1, 1}, {2900, 6000}, {2000, 4200}, {1, 1}, {2300, 5200}}, VIB_[INSTS][2] = {{900, 1500}, {0, 1100}, {1100, 1600}, {0, 1100}, {1000, 1500}, {1500, 1700}, {0, 1100}, {1300, 1500}},
    DAMP_[INSTS][2] = {[1] = {32600, 32735}, [3] = {32200, 32700}, [6] = {32640, 32735}};      /* (what is struck dies away by itself; let go, it is damped, less if notes are to stay) */
static i32 rel_now(void) { return hq(REL_[M.inst][0], REL_[M.inst][1], M.stay); }
static i32 vib_now(void) { return VIB_[M.inst][0] + M.vibr * VIB_[M.inst][1] / 50; }
static u32 fast_now(void) { return 329000u * (u32)pw_fast(M.fast); }
static i32 damp_now(void) { return DIES(M.inst) ? hq(DAMP_[M.inst][0], DAMP_[M.inst][1], M.stay) : 0; }
static void hands_now(void)              /* the notes that are down hear it too */
{
    u32 k; for (k = V_KEY; k < NV; k++) if (vv[k].on && M.kkey[k]) { voice_t *v = &vv[k]; v->vib = vib_now(); v->vfast = fast_now(); v->damp = damp_now(); if (!DIES(M.inst)) v->rel = (1 << 20) / (rel_now() * CTL / 1000 + 1); }
}
static void key_voice(u32 k, u32 key, i32 note)
{
    voice_t *v = &vv[k]; const i32 pan = ((i32)key - 13) * 700, rel = rel_now(), C = M.come, Z = M.stay;
    v_leave(v);
    if (M.inst == 0) {
        v_on(v, SAW, note, hq(60, 1700, C), rel, 15500, pan, hq(21000, 27000, Z));
        v->base = 57 << 12; v->amt = (29 << 12) + (S.glow >> 8) * 300; v->fatk = (1 << 20) / hq(ms(170), ms(2600), C); v->fdec = (1 << 20) / ms(2600); v->p = v->to - 2600; v->slide = 1500;
    } else if (M.inst == 1) { v_on(v, GLASS, note + 12, 1, 1, hq(12800, 15800, C), pan, hq(26000, 30000, Z)); if (C) v->soft = hq(4, ms(420), C); }
    else if (M.inst == 3 || M.inst == 6) { const u32 kd = M.inst == 3 ? TINE : WIRE; v_on(v, kd, note, 1, 1, kd == TINE ? 23000 : 20000, pan, hq(27500, 31000, Z)); struck(v, kd); if (C) { v->soft = hq(v->soft, ms(420), C); v->amt = hq(v->amt, v->amt / 3, C); } }
    else if (M.inst == 4) { v_on(v, CHOIR, note, hq(400, 1900, C), rel, 29000, pan, hq(28000, 30000, Z)); v->fatk = (1 << 20) / ms(hq(1100, 3000, C)); v->fdec = (1 << 20) / ms(3500); v->p = v->to - 2600; v->slide = 1100; }
    else if (M.inst == 5) { v_on(v, BAMBOO, note, hq(240, 1100, C), rel, 13500, pan, hq(28500, 31000, Z)); v->p = v->to - 5200; v->slide = 2200; }
    else if (M.inst == 7) { v_on(v, REED, note, hq(230, 1500, C), rel, 13500, pan, hq(26000, 29000, Z)); v->base = 53 << 12; v->amt = (21 << 12) + (S.glow >> 8) * 300; v->fatk = (1 << 20) / ms(hq(260, 1900, C)); v->fdec = (1 << 20) / ms(2400); v->p = v->to - 2000; v->slide = 1700; }
    else { v_on(v, HUM, note + 12, hq(260, 2000, C), rel, 10300, pan, hq(25000, 29000, Z)); v->p = v->to - 4096; v->slide = 900; }
    v->vib = vib_now(); v->vfast = fast_now(); v->damp = damp_now(); M.katt = M.age; if (!DIES(M.inst)) v->tap = clampi((1 << 20) / v->atk * 3 / 4, 0, ms(320));      /* a key that is only tapped: it comes three quarters of the way, a third of a second at most, and then goes */
    M.knote[k] = (u8)note; M.kkey[k] = (u8)(key + 1);
}
/* how hard the keys are pressed. What presses hardest counts on the page; the FM-1 can feel the lower twenty (F3 .. C5): the seven above them go along with the hardest of those that are down with them */
static u32 press_of(u32 key) { u32 p = bx.mpr[key]; return bx.prs[key] > p ? bx.prs[key] : p; }
static u32 pressed(void) { u32 k, p, m = 0; for (k = 0; k < 27; k++) if (M.keys >> k & 1u && (p = press_of(k)) > m) m = p; return m * 100u / 127u; }
static void leans(void)                  /* once a block: a note follows the finger slowly, a third of a second up and half a second down */
{
    u32 k, all = 0, p; if (M.lean) for (k = 0; k < 20; k++) if (bx.prs[k] > all) all = bx.prs[k];
    for (k = V_KEY; k < NV; k++) if (vv[k].on) {
        voice_t *v = &vv[k]; const u32 key = M.kkey[k]; i32 to = 0, d; if (key && M.lean) { p = press_of(key - 1u); if (key > 20u && bx.hk >> (key - 1u) & 1u && all > p) p = all; to = (i32)p * 258; }
        d = to - v->lean; if (d > 0) v->lean += d / 240 + 1; else if (d) v->lean += d / 340 - 1;
    }
}
static void key_down(u32 key)
{
    i32 raw = 53 + (i32)key + 12 * M.oct, note = raw; const move_t *m = &MV[M.mv]; u32 pc = (u32)(raw + 120) % 12u, j, k, best = 99, score = 0, held = 1u << pc;
    if (own.ed) note = raw;
    else if (key < own.n && !S.pause && S.out != 2) { M.nph = 0; vv[V_LEAD].gate = 0; chord_to(key, 900); return; }      /* the lowest keys: that chord, now, and for as long as it is held. (Not when the band is faded out: nobody would hear it) */
    for (k = V_KEY; k < NV; k++) if (M.kkey[k] && vv[k].on && vv[k].gate) held |= 1u << M.knote[k] % 12;
    if (!own.n && !own.ed && !(cmask(CH()) >> pc & 1) && S.fade > 16000 && !S.pause && (!(okmask(CH()) >> pc & 1) || M.t > ms(3500))) {   /* call for a chord that has it, and as many of the others that are down as can be */
        for (j = 0; j < m->n; j++) { u32 c = cmask(&m->c[j]), s; if (!(c >> pc & 1)) continue; for (s = 1, k = 0; k < 12; k++) s += (c & held) >> k & 1; if (s > score) { score = s; best = j; } }
        if (best != 99) { M.nph = 0; vv[V_LEAD].gate = 0; chord_to(best, 1100); if (M.count < 250) M.count++; }
    }
    note = S.pause || own.ed ? raw : snap(raw, okmask(CH()), 1);      /* (the band is off: every key is its own note) */
    for (best = 99, k = V_KEY; k < NV; k++) if (!vv[k].on) { best = k; break; }
    if (best == 99) for (best = V_KEY, k = V_KEY; k < NV; k++) { if (!vv[k].gate && vv[best].gate) best = k; else if (vv[k].gate == vv[best].gate && vv[k].age > vv[best].age) best = k; }
    key_voice(best, key, note);
    if (M.spread) { u32 own = S.pause ? okmask(CH()) : cmask(CH()); for (j = 0; j < M.spread; j++) { i32 x = step(note, 2 + 2 * (i32)j, own) + (HIGH(M.inst) ? 12 : 0); while (x > 100) x -= 12; while (x < 40) x += 12; say(M.t + ms((170 + 250 * (i32)j) * apart_of(M.apart) / 100), x, ms(500), 2, 0); } }
    else if (vv[V_LEAD].gate) { vv[V_LEAD].gate = 0; M.nph = 0; }      /* the tune gives way */
    M.rnote = (u8)note; if (M.nplayed < 255) M.nplayed++; M.quiet = 0; M.reply = 0; M.hit = 32767;
}
static void keys_now(u32 mask)
{
    u32 k, d = mask & ~M.keys; own.old &= mask; if (own.ed) own_keys(mask & ~own.old); else own.got = 0;
    for (k = V_KEY; k < NV; k++) if (M.kkey[k] && !(mask >> (M.kkey[k] - 1) & 1)) { vv[k].gate = 0; M.kkey[k] = 0; }
    M.keys = mask; for (k = bx.mpn & (~mask | d); k; k &= k - 1u) bx.mpr[__builtin_ctz(k)] = 0; bx.mpn &= mask & ~d;
    for (; d; d &= d - 1u) key_down((u32)__builtin_ctz(d));
}
/* what moves under it. Soft, never on a beat that could be counted for long, and it steps back while somebody plays */
static void figure_goes(void)
{
    static const i8 GO[2][10] = {{0, 2, 1, 3, 2, -1, 1, 2, -1, 3}, {0, -1, 0, 0, 2, 0, -1, 0, 0, 1}}; static const u8 PH[4] = {0, 1, 2, 3}; const band_t *w = BD; const chord_t *c = CH(); const u32 fig = w->fig == 5 ? 3 : w->fig; u32 fk = w->fk; i32 note = 0, l = w->fl, gap = 0; voice_t *v; u32 i = M.fi;
    if (!w->fig || M.t < M.fs || M.t > M.len - ms(900)) return;
    M.fi++;
    if (w->fig == 5 && i % 24 > 19) {                                /* the beacon: three calls on one note, each fainter, and a wait */
        const i32 n_ = (i32)(i % 24) - 20; if (n_ == 3) { M.fs = M.t + ms(1800 + (i32)rn(1800)); return; }
        fk = GLASS; note = c->v[3] + 12; while (note < 78) note += 12; while (note > 89) note -= 12; l = 5200 >> n_; gap = 720;
    } else if (fig == 1) {                                               /* the chord, rolled, from below; and once more, the other way, further on */
        if (i > 9) { M.fs = 1 << 29; return; }
        if (i == 0) note = c->bass + 12; else note = i < 5 ? c->v[i - 1] : i < 9 ? c->v[8 - i] + (i == 5 ? 12 : 0) : c->bass + 12;
        gap = i == 4 ? 2600 + (i32)rn(1500) : 250 + (i32)i * 45 + (i32)rn(170); l = l * (i < 5 ? 100 - (i32)i * 7 : 74) / 100;
    } else if (fig == 2 || fig == 3) {
        const i32 s = GO[fig - 2][i % 10], sw = 32767 - sinq((u32)i * (fig == 2 ? 107374182u : 71582788u) + 0x40000000u);      /* it swells and is gone again, forty or sixty steps to a turn */
        gap = fig == 2 ? 415 + (i32)rn(40) : 285 + (i32)rn(12); l = mq15(l, 3000 + (sw * 29 >> 6)); if (s < 0 || rn(6) == 0) { M.fs = M.t + ms(gap); return; }
        note = fig == 2 ? c->v[PH[s]] + w->up + (i % 20 > 12 && !w->up ? 12 : 0) : c->bass + (s == 2 ? 24 : s == 1 ? 12 : 12);
    } else { note = c->v[rn(4)] + (fk == TINE ? 0 : 12) + (rn(3) == 0 ? 12 : 0); gap = 900 + (i32)rn(3400); l = l * (60 + (i32)rn(40)) / 100; if (note > 88) note -= 12; }
    if (w->fg) gap = gap * w->fg / 100;
    if (M.quiet < CTL * 4) l /= 2; l = mq15(l, clampi(32767 - S.dawn * 3 / 2, 0, 32767)); if (l < 60) { M.fs = M.t + ms(gap); return; }
    M.fs = M.t + ms(gap); v = &vv[V_BELL + M.fat++ % 3u]; if (v->on && v->mine) return; v_leave(v);
    v_on(v, fk, note, 1, 1, l, (i32)rn(22000) - 11000, far_(fig == 3 ? 24000 : 30500)); struck(v, fk); if (fig == 3 && fk == TINE) v->amt = 2500, v->gate = 0, v->soft = 20; else if (fk == TINE) v->amt = 8000, v->soft = 24; else if (fk == WIRE) v->amt = 11000, v->soft = 14;
}
static void score_block(void)
{
    u32 k; const u32 up = M.keys;
    if (++M.age >= 1 << 30) M.age -= NIGHT_ * 150;                 /* (after eighteen days: as many whole nights back) */
    if (M.want && !--M.wantt) { const u32 m = M.want - 1u; M.want = 0; if (m != M.mv) move_to(m, 2600); else M.title = CTL * 7; }
    if (M.title > 0) M.title--;
    M.hit -= M.hit >> 7;
    S.arc = 16384 - (sinq((u32)M.age * 9300u + 0x40000000u) >> 1);  /* eleven minutes, there and back */
    if (up) M.quiet = 0; else if (M.quiet < 1 << 28) M.quiet++;
    if (S.fade < 32768) S.fade = S.fade + 24 > 32768 ? 32768 : S.fade + 24;
    if (S.pause) { M.t++; M.len++; M.fs++; M.nplayed = 0; }          /* the band is off: its chord waits, the clock of what is played goes on */
    else {
        M.t++; if (own.pn) pads_feed(); if (SELDOM((u32)own.wait > CTL * 6u)) own.wait = 0; if (own.wait > 0) own.wait--; if (own.n && (own.wait > 0 || (!own.ed && up & ((1u << own.n) - 1u))) && M.len - M.t < ms(2000)) M.len++;
        if (SELDOM(M.t < 0)) M.t = 0; if (SELDOM(M.len - M.t > CTL * 600)) M.len = M.t;      /* (no chord is as long as that: one of the two was got wrong, and the band would stand still) */
        if (M.t >= M.len) next_chord(2600 + (i32)rn(1900));
        else if (M.t == M.len - ms(1500) && rn(3) == 0 && !up && M.shut != 1) for (k = 0; k < V_LEAD; k++) vv[k].gate = 0;      /* sometimes only the hall is left */
        if (BD->stay && M.shut != 1 && M.t == M.len * BD->stay / 100 && !up) for (k = 0; k < V_LEAD; k++) vv[k].gate = 0;      /* (where the chord does not wait for the next one) */
        if (M.nplayed && !up && M.quiet == ms(1250)) {              /* an answer: the other way, on something else */
            u32 own = thin(cmask(CH())); i32 hi = M.rnote > 67, f = snap(M.rnote + (hi ? -4 : 4) + (DIES(M.inst) ? 0 : 12), own, hi ? -1 : 1);
            M.nph = 0; phrase(M.t + ms(40), f, hi ? -1 : 1, !DIES(M.inst)); M.nplayed = 0; M.reply = 1;
            room(ms(8000));
        }
        if (rn(CTL * 210) == 0 && !S.fly) passes(rn(8) < 5 ? 0 : 1 + rn(3), rn(2));
    }
    if (M.shut == 1) { const i32 all = M.len - ms(1500); if (up || S.pause) M.shut = 3; else S.shut = M.t >= all || all < 1 ? 32767 : (i32)((i64)M.t * 32767 / all); }      /* (a hand on the keys opens it at once) */
    else if (M.shut) { S.shut -= 32767 / ms(M.shut == 3 ? 900 : 6000); if (S.shut <= 0) S.shut = 0, M.shut = 0; }
    if (S.lift > 0 && (S.lift -= 2) < 0) S.lift = 0;
    if (!S.pause) figure_goes();
    S.townt = BD->town * 41; S.backt = vv[V_LEAD].gate && !S.pause ? BD->back * 41 : 0;
    for (k = 0; k < M.nph; k++) {
        pn_t *p = &M.ph[k];
        if (!p->on && M.t >= p->at) {
            p->on = 1;
            if (p->bell) {
                const u32 own = p->bell == 2, kd = own ? (M.inst == 3 ? TINE : M.inst == 6 ? WIRE : GLASS) : BD->bell; u32 b = V_BELL + (M.bellat++ % 3); v_leave(&vv[b]); v_on(&vv[b], kd, p->note + (own ? 0 : BD->bo), 1, 1, (5600 + (i32)rn(2200)) * (kd == GLASS ? 4 : 5) / 4, (i32)rn(30000) - 15000, own ? 30000 : far_(30000)); struck(&vv[b], kd); if (own) { vv[b].mine = 1; vv[b].lev = 10800; }      /* (one of the player's own) */
            } else {
                const band_t *w = BD; voice_t *v = &vv[V_LEAD]; if (v->kind != w->tune) v_leave(v); i32 e = v->on && v->gate && v->kind == w->tune ? v->e : 0, fe = v->fe, s1 = v->s1, s2 = v->s2, s3 = v->s3, s4 = v->s4, was = v->p; u32 a = v->ph1, b = v->ph2, c = v->ph3, on = v->on && v->kind == w->tune; static const i16 LV[WIRE + 1] = {[SAW] = 12500, [HUM] = 5200, [REED] = 7400, [CHOIR] = 19000, [BAMBOO] = 6200};
                v_on(v, w->tune, p->note + w->lo, e ? 260 : w->tune == SAW ? 700 : 950, 2600, w->tl ? LV[w->tune] * w->tl / 100 : LV[w->tune], 0, far_(w->tune == SAW ? 25000 : 30000));
                if (on) { v->e = e ? e * 3 / 4 : 0; v->fe = e ? fe * 5 / 8 : 0; v->s1 = s1; v->s2 = s2; v->s3 = s3; v->s4 = s4; v->ph1 = a; v->ph2 = b; v->ph3 = c; }
                v->base = (w->lo < 0 ? 53 : w->tune == REED ? 54 : 58) << 12; v->amt = ((w->lo < 0 ? 20 : 27) << 12) + S.arc / 2 + (S.glow >> 8) * 420 + S.lift; v->fatk = (1 << 20) / ms(850); v->fdec = (1 << 20) / ms(3800); v->vib = w->tune == SAW && !w->lo ? 1000 : 1700;
                v->p = e && p->slide ? was : v->to - (e ? 1200 : 4200); v->slide = e && p->slide ? 500 : 900;
            }
        }
        if (p->on == 1 && !p->bell && M.t >= p->at + p->dur) { p->on = 2; if (k + 1u >= M.nph || M.ph[k + 1].bell || M.ph[k + 1].at > M.t + 8) vv[V_LEAD].gate = 0; }
    }
    if (!S.pause && !own.ed) { u32 m = okmask(CH());                                        /* a key that is held when the chord goes: it goes along, if it has to */
        for (k = V_KEY; k < NV; k++) if (M.kkey[k] && vv[k].on && !(m >> M.knote[k] % 12 & 1)) { i32 n = snap(M.knote[k], m, -1); vv[k].to += (n - M.knote[k]) * 4096; vv[k].slide = 200; M.knote[k] = (u8)n; }
    }
}
