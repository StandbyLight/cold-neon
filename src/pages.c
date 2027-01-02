/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* What can be set, all of it, in one place: where it is kept, how far it goes, how it is said. And what a button's page has on it.
 *   A button that is TAPPED does its thing. HELD, it shows its page: what it is for, what a tap does, a drawing of it that moves, and up to three values, which are on KNOB 1..3 for as long as it is held. Let go, and the city is back.
 *   HOME, while it is held: all of that page as it is when the box is switched on; HOME again: as it was before.
 * GLO and REC have a list there instead: SELECT or KNOB 1 goes down it. OCT- or OCT+ held shows everything as it is set, and is the first page of the menu: SELECT goes from there to all the others, those of the buttons too. FX acts at once and has no page. */
enum { Q_COME, Q_STAY, Q_DEEP, Q_FAST, Q_NOTES, Q_APART, Q_PACE, Q_MORE, Q_KEEP, Q_PICK, Q_SLEEP, Q_LEAN, Q_SVOL, Q_VOL, Q_N = Q_VOL + 8 };
enum { B_FX, B_SCL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC, B_OD, B_OU };
static const char *const SKY_[6] = {"LIGHTNING", "FLICKERING SIGN", "SEARCHLIGHT", "HOLOGRAM LEANS IN", "SNOW", "SUNRISE"}, *const PAS_[4] = {"PASSING CAR", "METRO TRAIN", "DISTANT SIREN", "AIRSHIP"};
typedef struct { const char *t, *tap; u8 n; struct { const char *s; u8 q; } r[3]; } page_t;
#define TUNE_(tap) {"MELODY", tap, 3, {{"HOW BUSY THE MUSIC IS", Q_MORE}, {"KEEP THIS MELODY", Q_KEEP}, {"MELODY VOLUME", Q_VOL + 1}}}
static const page_t PG[14] = {
    [B_SCL] = {"CHORDS", "TAP: NEXT CHORD", 3, {{"CHORD LENGTH", Q_PACE}, {"CHORDS VOLUME", Q_VOL}, {"BASS VOLUME", Q_VOL + 2}}},
    [B_ENV] = {"NOTE SHAPE", "TAP: QUICK OR SLOW", 3, {{"FADE IN", Q_COME}, {"FADE OUT", Q_STAY}, {"SOUND VOLUME", Q_SVOL}}},
    [B_LFO] = {"VIBRATO", "TAP: LOW, HIGH, OFF", 3, {{"VIBRATO DEPTH", Q_DEEP}, {"VIBRATO SPEED", Q_FAST}, {"KEY PRESSURE", Q_LEAN}}},
    [B_ARP] = {"ARPEGGIO", "TAP: ON OR OFF", 2, {{"NOTES PER KEY", Q_NOTES}, {"TIME BETWEEN NOTES", Q_APART}}},
    [B_EDIT] = TUNE_("TAP: NEW MELODY"), [B_SEQ] = TUNE_("TAP: PLAY IT AGAIN"), [B_SAVE] = TUNE_("TAP: KEEP IT OR NOT"),
    [B_PLAY] = {"SLEEP TIMER", "TAP: BAND OFF OR ON", 1, {{"MUSIC ENDS IN", Q_SLEEP}}},
    [B_GLO] = {"CITY EVENTS", "LET GO: IT STARTS", 1, {{0, Q_PICK}}}, [B_REC] = {"TRAFFIC", "LET GO: IT STARTS", 2, {{0, Q_PICK}, {"TRAFFIC VOLUME", Q_VOL + 7}}},
};
static const char *const ONE_[4] = {"1 NOTE PER KEY", "2 NOTES PER KEY", "3 NOTES PER KEY", "4 NOTES PER KEY"};
static const u8 SLP_[10] = {0, 5, 10, 15, 20, 30, 45, 60, 90, 120};      /* minutes */
static i32 slp_out(i32 T) { return T <= 0 ? 6 : T / 3 > CTL * 900 ? CTL * 900 : T / 3; }      /* the end of the night: the last third of it, a quarter of an hour at most, in which one goes after the other */
static i32 slp_min(void) { return (S.sl + CTL * 60 - 1) / (CTL * 60); }
/* the menu's pages, in their order: SELECT goes from one to the next, round and round. The first is everything as it is set, the last every setting there is, a line each (menu.c); between them what the buttons show when they are held */
static const u8 NAV_[] = {UI_ALL, UI_N + 1 + B_SCL, UI_OWN, UI_N + 1 + B_ENV, UI_N + 1 + B_LFO, UI_N + 1 + B_ARP, UI_N + 1 + B_EDIT, UI_N + 1 + B_GLO, UI_N + 1 + B_REC, UI_N + 1 + B_PLAY, UI_POWER, UI_BAND, UI_CITY, UI_USB, UI_ALL};
#define NAV_N ((u32)sizeof NAV_)
#define MEN_ (ui.nav == NAV_N)
static u32 ui_is(void) { return ui.nav ? NAV_[(ui.nav - 1u) % NAV_N] : ui.hp ? ui.hp > B_OD ? UI_ALL : UI_N + ui.hp : ui.page; }      /* the page that shows: UI_N + 1 and on are the buttons' */
#define PICKS_REC (ui_is() == UI_N + 1u + B_REC)
static i32 q_max(u32 q) { return q == Q_SLEEP ? 9 : q == Q_PICK ? (PICKS_REC ? 3 : 5) : q == Q_NOTES ? 3 : q == Q_KEEP ? 1 : q == Q_MORE ? 127 : q >= Q_SVOL ? 150 : 100; }
static i32 q_def(u32 q) { return q == Q_FAST || q == Q_APART || q == Q_PACE || q == Q_LEAN ? 50 : q == Q_MORE ? 48 : q >= Q_SVOL ? 100 : 0; }      /* as it is when it is switched on */
static i32 q_get(u32 q)
{
    switch (q) { case Q_COME: return M.come; case Q_STAY: return M.stay; case Q_DEEP: return M.vibr; case Q_FAST: return M.fast; case Q_NOTES: return M.spread; case Q_APART: return M.apart; case Q_PACE: return M.pace; case Q_MORE: return M.more; case Q_LEAN: return M.lean; case Q_SVOL: return ui.svol[M.inst];
        case Q_KEEP: return M.keep; case Q_PICK: return PICKS_REC ? S.pas : S.sky; case Q_SLEEP: return S.sl > 0 ? S.sli : 0; default: return 100 + ui.vol[q - Q_VOL]; }
}
static void tune_keep(u32 on) { u32 k; M.keep = (u8)on; if (on) { M.kmotn = M.motn; for (k = 0; k < 6; k++) M.kmot[k] = M.mot[k], M.kmotl[k] = M.motl[k]; } }
static void vol_set(u32 i, i32 v) { ui.vol[i] = (i8)clampi(v, -100, 50); vgt[i] = (100 + ui.vol[i]) * (100 + ui.vol[i]) * 4096 / 10000; }
static void svol_again(u32 i)            /* (and now and then again, should the FM-1 have got it wrong: snd.c bounds) */
{
    static const u8 K[INSTS] = {SAW, GLASS, HUM, TINE, CHOIR, BAMBOO, WIRE, REED}; static const u16 T[INSTS] = {KT_SAW, KT_GLASS, KT_HUM, KT_TINE, KT_CHOIR, KT_BAMBOO, KT_WIRE, KT_REED}; const i32 v = ui.svol[i];
    sgt[K[i]] = (u16)(T[i] * v / 100 * v / 100);
}
static void svol_set(u32 i, i32 v) { ui.svol[i] = (u8)clampi(v, 0, 150); svol_again(i); }      /* one sound of the keys: SAW, GLASS, HUM ... as INST has them */
static void q_put(u32 q, i32 v)
{
    v = clampi(v, 0, q_max(q));
    switch (q) {
    case Q_COME: M.come = (u8)v; break; case Q_STAY: M.stay = (u8)v; hands_now(); break; case Q_DEEP: M.vibr = (u8)v; hands_now(); break; case Q_FAST: M.fast = (u8)v; hands_now(); break;
    case Q_NOTES: M.spread = (u8)v; break; case Q_APART: M.apart = (u8)v; break; case Q_MORE: M.more = (u8)v; break; case Q_LEAN: M.lean = (u8)v; break; case Q_KEEP: if (v != M.keep) tune_keep((u32)v); break;
    case Q_PACE: { const i32 was = pace_of(M.pace); M.pace = (u8)v; if (!M.nph && M.len > M.t) M.len = M.t + clampi((M.len - M.t) * pace_of(v) / was, ms(1600), ms(own.tm ? 240000 : 60000)); break; }      /* (this chord too, unless a tune is on its way) */
    case Q_PICK: if (PICKS_REC) S.pas = (u8)v; else S.sky = (u8)v; break;
    case Q_SLEEP: S.sli = (u8)v; S.sl = S.slT = SLP_[v] * 60 * CTL; if (!v) S.slg = 0; break;
    case Q_SVOL: svol_set(M.inst, v); break;
    default: vol_set(q - Q_VOL, v - 100); }
    if (q <= Q_STAY && (M.come | M.stay)) M.come2 = M.come, M.stay2 = M.stay; if (q == Q_NOTES && v) M.spread2 = (u8)v;      /* (a tap brings back what was set last) */
}
static void q_turn(u32 q, i32 n) { ui.undo = 0; if (q == Q_PICK) { const i32 all = q_max(q) + 1; q_put(q, (q_get(q) + (n > 0 ? 1 : all - 1)) % all); } else q_put(q, q_get(q) + n * (q == Q_MORE ? 4 : q_max(q) < 10 ? 1 : 5)); }
static char *u_s(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }
static char *u_n(char *p, u32 n) { char t[10]; u32 k = 0; do t[k++] = (char)(48 + n % 10u); while (n /= 10u); while (k) *p++ = t[--k]; *p = 0; return p; }
static void q_say(char *t, u32 q)
{
    const i32 v = q_get(q); u32 h;
    if (q == Q_SLEEP) { if (v) u_s(u_n(t, (u32)slp_min()), " MIN"); else u_s(t, "OFF"); } else if (q == Q_KEEP) u_s(t, v ? "YES" : "NO"); else if (q == Q_NOTES) u_n(t, (u32)v + 1u); else if (q == Q_FAST) { h = (u32)pw_fast((u32)v) * 53u / 100u; t = u_n(t, h / 10u); *t++ = '.'; u_s(u_n(t, h % 10u), " HZ"); }
    else if (q == Q_APART) u_s(u_n(t, (u32)(170 * apart_of(v) / 100)), " MS"); else if (q == Q_PACE) u_s(u_n(t, (u32)pace_of(v)), " %"); else if (q == Q_MORE) u_n(t, (u32)(v * 100 + 63) / 127u); else if (!v && (q == Q_DEEP || q == Q_LEAN || q >= Q_SVOL)) u_s(t, "OFF"); else u_n(t, (u32)v);
}
/* how your notes come and tremble, in a word if there is one for it */
static void hands_say(char *t) { char *p = t; if (M.come == 100 && M.stay == 100) { u_s(t, "SLOW NOTES"); return; } if (M.come) p = u_n(u_s(p, "IN "), M.come); if (M.stay) u_n(u_s(p, M.come ? " OUT " : "OUT "), M.stay); }
static void vibr_say(char *t) { if (M.vibr == 100) u_s(t, "VIBRATO HIGH"); else if (M.vibr == 50) u_s(t, "VIBRATO LOW"); else u_n(u_s(t, "VIBRATO "), M.vibr); }
/* a page, all of it, as it is when the box is switched on; and back. Of the page with everything: all that is on it but the song, the sound and what GLO and REC bring */
static u32 page_has(u32 pg)              /* which of the values: 1 << q; 1 << 30: HOME's four; 1 << 31: the octave */
{
    u32 m = 0, k; if (pg == UI_OWN) return 1u << 29; if (pg == UI_ALL) return (1u << Q_N) - 1u - (1u << Q_PICK) + (3u << 30); if (pg == UI_BAND || pg == UI_CITY) return 15u << (Q_VOL + (pg == UI_CITY ? 4 : 0));
    if (pg > UI_N) for (k = 0; k < PG[pg - UI_N - 1u].n; k++) m |= 1u << PG[pg - UI_N - 1u].r[k].q; if (pg == UI_POWER) return 1u << 30; return m & ~(1u << Q_PICK);
}
static void ext_set(i32 v);
static void page_reset(u32 pg)
{
    if (pg == UI_OWN) { own_undo(); return; }      /* (there it is one step back) */
    static struct { u8 q[Q_N], pwr[4], sv[INSTS], come2, stay2, spread2, ext; i8 oct; i32 sl, slT; } old; const u32 has = page_has(pg), un = ui.undo == pg + 1u; u32 k;
    if (!un) { for (k = 0; k < Q_N; k++) old.q[k] = (u8)q_get(k); for (k = 0; k < 4; k++) old.pwr[k] = ui.pwr[k]; for (k = 0; k < INSTS; k++) old.sv[k] = ui.svol[k]; old.come2 = M.come2; old.stay2 = M.stay2; old.spread2 = M.spread2; old.oct = M.oct; old.ext = ext_vol; old.sl = S.sl; old.slT = S.slT; }
    for (k = 0; k < Q_N; k++) if (has >> k & 1u) { if (k == Q_KEEP) M.keep = un ? old.q[k] : 0; else if (k == Q_SVOL) { u32 j; for (j = 0; j < INSTS; j++) if (un || pg == UI_ALL || j == M.inst) svol_set(j, un ? old.sv[j] : 100); } else q_put(k, un ? old.q[k] : q_def(k)); }
    if (has >> Q_COME & 1u) M.come2 = un ? old.come2 : 100, M.stay2 = un ? old.stay2 : 100; if (has >> Q_NOTES & 1u) M.spread2 = un ? old.spread2 : 2; if (un && has >> Q_SLEEP & 1u) S.sl = old.sl, S.slT = old.slT;
    if (has >> 30 & 1u) for (k = 0; k < 4; k++) ui.pwr[k] = un ? old.pwr[k] : 50; if (has >> 31) M.oct = un ? old.oct : 0, ext_set(un ? old.ext : 100);
    ui.undo = un ? 0 : (u8)(pg + 1u); ui.rt = 0;
}
