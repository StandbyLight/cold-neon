/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* The lettering over the picture. What is on it, and where:
 *   above, left: whether it plays, the time; right: the piece, its key, what the player's own keys are set to
 *   below: the chord and the one after it, then the four knobs; a control that is touched takes the bottom line
 *   OCT- and OCT+ together: the next page (the lettering, the picture alone, the band's volumes, the city's, HOME's punches, everything as it is set). A volume page has the four knobs while it is up; HOME goes back.
 *   a button that is held: its page (pages.c), with a drawing that does what the notes, the chords, the tune are doing now
 * It is drawn as thin letters, hairlines, and a line that runs out as the chord does. */
#define UI_NR 7
static struct { u8 shown, nav, home; char fx[9][10]; char l[2][26], r[UI_NR][24], ch[10], nx[14], k[4][5]; i32 run; u32 key; u8 prs; } uw;
static const char *const CNAME[MOVES][8] = {{"Cm9", "Abmaj7", "Ebmaj7/G", "Bbadd9", "Fm9", "G7sus", "Cadd9"}, {"Dbmaj7", "Eb", "Fm9", "Abmaj9", "Bbm9", "Cm7"},
    {"Dm9", "Bbmaj7", "Gm9", "Am7", "Fmaj7", "Cadd9/E", "Dsus2"}, {"Ebadd9", "Cm9", "Abmaj9", "Bbsus4", "Gm7", "Fm9"},
    {"Gm11", "Ebmaj7", "F6", "Cm9", "Dm7", "Bbadd9"}, {"Am9", "Fmaj9", "C/E", "G6", "Dm9", "Em7"}, {"Emaj9", "F#/E", "G#m7", "C#m9", "Badd9", "F#sus4"}, {"F#m9", "Dmaj7", "Bm7", "E6", "C#m7", "Aadd9"}},
    *const KEYN[MOVES] = {"C MINOR", "F MINOR", "D MINOR", "Eb MAJOR", "G MINOR", "A MINOR", "E MAJOR", "F# MINOR"};
static void w_make(u32 pg); static void w_none(void);
static void ui_words(void)               /* what it says now; where it is not what it said, the tiles are made again */
{
    static u32 fxn; u32 j = 0, over = 0, k, n = 0, h = 2166136261u, min_ = minute_(M.age), hr = min_ / 60u % 12u; const u8 *b; char *p;
    if (page_in() < 0 && ui_is() <= UI_ALONE) { if (uw.shown) { uw.shown = 0; mark(0, 0, 239, 239); } return; }
    { const i32 t = ui_is() > UI_ALONE ? 32 : clampi(page_in() * 32 / (CTL * 6 / 10) + 1, 0, 32); if (t != txt_) txt_ = t, mark(0, 0, 239, 239); }      /* (the first time it comes softly) */
    for (k = 0; k < sizeof uw.fx; k++) ((char *)uw.fx)[k] = 0;
    for (b = (const u8 *)uw.l, k = 0; k < sizeof uw.l + sizeof uw.r + sizeof uw.ch + sizeof uw.nx + sizeof uw.k; k++) ((char *)b)[k] = 0;
    const u32 pg = ui_is(); uw.home = (u8)(ui.home && pg == UI_NOW);
    if (pg == UI_NOW) {
        const i32 kv[4] = {S.hall >> 8, S.rain >> 8, S.glow >> 8, S.drift >> 8};
        u_s(uw.l[0], S.freeze ? "FROZEN" : S.pause ? "BAND OFF" : "PLAY");
        p = u_n(uw.l[1], hr ? hr : 12u); *p++ = ':'; if (min_ % 60u < 10u) *p++ = '0'; p = u_s(u_n(p, min_ % 60u), min_ / 720u & 1u ? " PM" : " AM"); if (S.sl > 0) u_s(u_n(u_s(p, ", SLEEP "), (u32)slp_min()), " MIN"); if (S.freeze && S.pause) u_s(uw.l[1], "BAND OFF");
        u_s(uw.r[n++], MV[M.mv].name); u_s(uw.r[n++], KEYN[M.mv]);
        p = u_s(uw.r[n++], INST[M.inst]); if (M.oct) { p = u_s(p, M.oct > 0 ? "  +" : "  -"); u_n(p, (u32)(M.oct > 0 ? M.oct : -M.oct)); }
        if (M.come | M.stay) hands_say(uw.r[n++]); if (M.vibr) vibr_say(uw.r[n++]); if (M.spread) u_s(uw.r[n++], ONE_[M.spread]); if (M.keep && n < UI_NR) u_s(uw.r[n++], "MELODY KEPT"); if (usb_want && usb_can && n < UI_NR) u_s(uw.r[n++], usb_is == UB_KEYS ? "KEYBOARD" : "NO KEYBOARD YET"); if (ext_mx && n < UI_NR) u_s(uw.r[n++], "COMPUTER PLAYS");
        if (!S.pause || M.spread) u_s(uw.ch, CNAME[M.mv][M.ch]); if (!S.pause) u_s(uw.nx, M.count + 1 >= M.mvch ? CNAME[(M.mv + 1) % MOVES][0] : CNAME[M.mv][M.nxt]);      /* (with the band off nobody plays them, but ARP takes its notes from the chord) */
        for (k = 0; k < 4; k++) if (kv[k]) u_n(uw.k[k], (u32)(kv[k] * 100 + 63) / 127u); else u_s(uw.k[k], "OFF");
        for (k = j = 0; k < P_N; k++) if (S.fx >> PORD[k] & 1u) { if (j > 7) { u_n(u_s(uw.fx[8], "AND "), ++over); continue; } uw.fx[j][0] = (char)(1 + (S.fxl >> PORD[k] & 1u) + (S.fx >> (PORD[k] + 16u) & 1u) * 2u); u_s(&uw.fx[j++][1], PSHORT[PORD[k]]); }      /* HOME's punches, for as long as they are on */
        uw.run = S.pause ? 0 : clampi((M.len - M.t) * 110 / (M.len | 1), 0, 110);
    } else if (pg > UI_ALONE) uw.run = 0;
    for (k = 0; k < sizeof uw.l + sizeof uw.r + sizeof uw.ch + sizeof uw.nx + sizeof uw.k; k++) h = (h ^ b[k]) * 16777619u;
    if (pg > UI_ALONE) for (k = 0; k < Q_N; k++) h = (h ^ (u32)q_get(k)) * 16777619u;
    if (pg >= UI_ALL) h = (h ^ (u32)(M.mv | M.inst << 4 | (u32)(M.oct + 2) << 8 | (u32)S.sky << 27 | (u32)S.pas << 14 | (ui.rt > 0 ? ui.row + 1u : 0) << 16 | (ui.down ? 1u << 24 : 0) | (ui.undo ? 1u << 25 : 0) | (S.pause ? 1u << 26 : 0))) * 16777619u;
    if (pg > UI_ALONE) h = (h ^ (u32)slp_min() ^ (u32)(bat_ + 1) << 8 ^ (u32)ui.undo << 16) * 16777619u;
    if (pg == UI_USB) h = (h ^ ext_vol) * 16777619u; if (pg == UI_ALL || pg == UI_USB) h = (h ^ (usb_want | (u32)usb_is << 1 | (u32)mid_want << 4 | (u32)ui.at << 8)) * 16777619u;
    if (pg == UI_ALL && MEN_) for (k = S_SONG; k < S_END; k++) h = (h ^ (u32)s_get(k)) * 16777619u;
    if (pg == UI_POWER || pg == UI_ALL) for (k = 0; k < 4; k++) h = (h ^ ui.pwr[k]) * 16777619u;
    if (pg == UI_N + B_LFO + 1u) { k = M.lean ? pressed() + 1u : 0; if (k != uw.prs) uw.prs = (u8)k, mark(144, 28, 239, 45); }
    if (pg == UI_N + B_SCL + 1u) h = (h ^ (u32)(M.ch | M.nxt << 8 | M.count << 16)) * 16777619u;
    h = (h ^ (u32)(lab.t > 0) ^ fx_any() << 1) * 16777619u; if (pg == UI_POWER) h = (h ^ S.fxl ^ bx.hall << 20 ^ (ui.rt > 0 ? ui.row + 1u : 0) << 8) * 16777619u;
    if (pg == UI_NOW) { u32 f = 2166136261u; for (k = 0; k < sizeof uw.fx; k++) f = (f ^ (u8)((char *)uw.fx)[k]) * 16777619u; f = (f ^ uw.home ^ S.fx << 1) * 16777619u; if (f != fxn) { fxn = f; mark(0, 36, 95, 172); mark(144, 84, 239, 172); } { static u8 hm; if (hm != uw.home) hm = uw.home, mark(112, 32, 239, 95); } }      /* (what stands at the top right is on a darker ground only without the keys' list) */
    if (uw.shown != pg + 1u || uw.nav != ui.nav) { uw.shown = (u8)(pg + 1u); uw.nav = ui.nav; mark(0, 0, 239, 239); }
    else if (h != uw.key && pg != UI_ALONE) { if (pg == UI_ALL || pg == UI_USB) mark(0, 0, 239, 239); else if (pg > UI_ALONE) mark(0, pg > UI_N && (PG[pg - UI_N - 1u].r[0].q == Q_PICK || pg == UI_N + B_SCL + 1u) ? 28 : 168, 239, 239); else { mark(0, 0, 239, 131); mark(0, 160, 239, 239); } }
    if (pg > UI_ALONE && pg != UI_ALL && pg != UI_USB) w_make(pg); else w_none();      /* (what moves by itself) */
    uw.key = h; if (pg == UI_NOW) mark(10 + uw.run - 4, 198, 10 + uw.run + 4, 199);
}
static void ui_rule(i32 x0, i32 x1, i32 y, i32 y0, u32 a) { i32 x; a = a * (u32)tx_ >> 5; if ((u32)(y - y0) < TH) for (x = x0; x < x1; x++) px(x, y, y0, dim565(0xF71C, a)); }
static void ui_right(i32 y, const char *s, i32 trk, u32 a, i32 y0) { if (*s && y + FS_H > y0 && y < y0 + TH) T_S(231 - (T_S(0, 0, trk, s, 0, 0, 0) - trk), y, trk, s, a, y0, 1); }

/* ---- a button's page. The drawing is what goes on now, not a picture of a knob: the dots are the notes that sound */
static void ui_dot(i32 x, i32 y, i32 r, i32 y0, u32 a) { i32 i, j; if (y + r < y0 || y - r >= y0 + TH) return; for (j = -r; j <= r; j++) for (i = -r; i <= r; i++) if (i * i + j * j <= r * r + (r > 1)) px(x + i, y + j, y0, dim565(0xF71C, a)); }
static void ui_to(i32 x, i32 ya, i32 yb, i32 y0, u32 a) { i32 y; if (ya > yb) { y = ya; ya = yb; yb = y; } if (ya < y0) ya = y0; if (yb > y0 + TH - 1) yb = y0 + TH - 1; for (y = ya; y <= yb; y++) px(x, y, y0, dim565(0xF71C, a)); }      /* one column of a line */
static i32 sq_(i32 e) { return e * e >> 15; }
#include "wire.c"
/* what a knob sets: its name, its value, and how far up that is; the short line is where it is when it is switched on */
static void ui_col(i32 y0, i32 x, i32 wide, const char *n, const char *v, i32 at, i32 most, i32 def, u32 a)
{
    i32 y; if (y0 + TH <= 170 || y0 > 205) return; T_S(x, 170, 1, n, a * 11u / 16u, y0, 1); T_S(x, 184, 1, v, a, y0, 1);
    ui_rule(x, x + wide, 200, y0, 6); ui_rule(x, x + at * wide / most, 200, y0, a); ui_rule(x, x + at * wide / most, 201, y0, a); if (def) for (y = 198; y < 204; y++) px(x + def * wide / most, y, y0, 0x7BEF);
}
static const char *q_name(const page_t *p, u32 q)
{
    static const char *const N[Q_VOL] = {"FADE IN", "FADE OUT", "DEPTH", "SPEED", "NOTES", "SPACING", "LENGTH", "BUSY", "KEEP", "", "TIMER", "PRESSURE"}, *const V[4] = {"CHORDS", "MELODY", "BASS", "KEYS"};
    return q < Q_VOL ? N[q] : p->r[1].q == Q_VOL ? V[q - Q_VOL] : "VOLUME";
}
static void nav_at(i32 y0, const char *b)      /* the menu, above: whose page it is, and how far one is */
{
    char t[24], *q = t; if (b) q = u_s(u_s(q, b), "   "); u_n(u_s(u_n(q, uw.nav), " OF "), NAV_N); ui_right(8, t, 1, 20, y0);
}
static void nav_foot(i32 y0, const char *k) { T_S(10, 220, 1, "SELECT: NEXT PAGE", 24, y0, 1); ui_right(220, k, 1, 18, y0); }
static void page_draw(i32 y0, const page_t *p, u32 b)
{
    const u32 list = p->r[0].q == Q_PICK; char t[14]; u32 k; static const char *const BN[14] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC", "OCT-", "OCT+"};
    w_draw(y0); T_S(10, 8, 2, p->t, 32, y0, 1); if (uw.nav) nav_at(y0, b == B_EDIT ? "EDIT, SEQ" : BN[b]); else ui_right(8, BN[b], 1, 18, y0);
    if (list) { const char *const *L = b == B_REC ? PAS_ : SKY_; const u32 on = b == B_REC ? S.pas : S.sky; for (k = 0; k < (b == B_REC ? 4u : 6u); k++) T_S(24, 36 + (i32)k * 22, 1, L[k], k == on ? 32 : 16, y0, 1); }
    if (b == B_SCL) { T_L(10, 32, 1, CNAME[M.mv][M.ch], 32, y0, 1); ui_right(38, M.count + 1 >= M.mvch ? CNAME[(M.mv + 1) % MOVES][0] : CNAME[M.mv][M.nxt], 1, 20, y0); }
    if (b == B_LFO && uw.prs) { u_n(u_s(t, "PRESSED "), uw.prs - 1u); ui_right(28, t, 1, uw.prs > 1 ? 32 : 18, y0); }      /* (so that it can be set to the hand that plays) */
    if (b == B_PLAY) {      /* who is who; and what will happen */
        static const char *const WHO[5] = {"BELLS", "MELODY", "BASS", "CHORDS", "RAIN"}; for (k = 0; k < 5; k++) { const wp_t c = W3(((i32)k - 2) * 52 * 16, 0, -224); T_S((c.x >> 4) - (T_S(0, 0, 0, WHO[k], 0, 0, 0) >> 1) + 5, (c.y >> 4) + 7 + (k & 1u ? 15 : 0), 0, WHO[k], 22, y0, 1); }
        T_S(92, 170, 1, "INSTRUMENTS FADE", 18, y0, 1); T_S(92, 184, 1, "OUT ONE BY ONE.", 18, y0, 1);
    }
    if (y0 + TH > 170 && y0 <= 205) for (k = list; k < p->n; k++) { const u32 q = p->r[k].q, me = ui.rt > 0 && ui.row == k; q_say(t, q); ui_col(y0, 10 + (i32)k * 74, 64, q_name(p, q), t, q_get(q), q_max(q), q_def(q), me || ui.rt <= 0 ? 32 : 18); }
    if (lab.t > 0) return;               /* (what has just been done stands there) */
    if (uw.nav) {                        /* in the menu: what its button does with a tap, and where one goes from here */
        char w[34]; const char *s = p->tap; while (*s != ':') s++; u_s(u_s(u_s(w, "TAP "), BN[b]), s);
        if (ui.undo) T_S(10, 207, 1, "HOLD HOME: UNDO THE RESET", 27, y0, 1); else if (ui.rt > 0 && ui.row < p->n && p->r[ui.row].s) T_S(10, 207, 1, p->r[ui.row].s, 30, y0, 1); else T_S(10, 207, 1, w, 18, y0, 1);
        nav_foot(y0, p->n == 1 ? "KNOB 1" : p->n == 2 ? "KNOBS 1-2" : "KNOBS 1-3"); return;
    }
    T_S(10, 220, 1, ui.down ? p->tap : fx_any() ? "HOME: ALL OFF" : "HOME: BACK", 18, y0, 1); if (!list && ui.down) ui_right(220, p->n == 1 ? "KNOB 1" : p->n == 2 ? "KNOBS 1-2" : "KNOBS 1-3", 1, 18, y0); else if (!list) ui_right(220, fx_any() ? "SELECT: NEXT" : "SELECT: NEXT PAGE", 1, 24, y0);
    if (!list && ui.rt > 0 && ui.row < p->n) T_S(10, 207, 1, p->r[ui.row].s, 30, y0, 1);      /* the one that is turned, in full */
    else if (list) T_S(10, 207, 1, "SELECT OR KNOB 1: ANOTHER", 18, y0, 1); else if (ui.down) T_S(10, 207, 1, ui.undo ? "HOME: UNDO THE RESET" : "HOME: RESET THIS PAGE", ui.undo ? 27 : 18, y0, 1);
}
static void menu_draw(i32 y0);
static void page_all(i32 y0)             /* everything, and where it is set */
{
    if (uw.nav == NAV_N) { menu_draw(y0); return; }
    static const char *const L[15] = {"PRESETS", "ALGORITHM", "SELECT", "OCT- OCT+", "ENV", "LFO", "ARP", "SEL", "SAVE", "HOME", "GLO", "REC", "PLAY", "OCT- + FX", "OCT- + SEL"}, *const U[4] = {"NO KEYBOARD YET", usb_who, "NOT A MIDI DEVICE", "DEVICE NOT SUPPORTED"}; char t[60], *p; u32 k;
    T_S(10, 8, 2, "SETTINGS", 32, y0, 1); if (bat_ > 100) ui_right(8, "PLUGGED IN", 1, 22, y0); else if (bat_ >= 0) { u_s(u_n(u_s(t, "BATTERY "), (u32)bat_), " %"); ui_right(8, t, 1, bat_ < 15 ? 32 : 22, y0); }
    for (k = 0; k < 15; k++) {
        const i32 yy = 24 + (i32)k * 13; if (yy + FS_H <= y0 || yy >= y0 + TH) continue; p = t;
        switch (k) { case 0: u_s(t, MV[M.mv].name); break; case 1: u_s(t, INST[M.inst]); break; case 2: q_say(u_s(p, "BUSY "), Q_MORE); break; case 3: p = u_s(p, "OCTAVE "); if (M.oct) *p++ = M.oct > 0 ? '+' : '-'; u_n(p, (u32)(M.oct < 0 ? -M.oct : M.oct)); break;
            case 4: q_say(u_s(p, "IN "), Q_COME); while (*p) p++; q_say(u_s(p, ", OUT "), Q_STAY); break; case 5: q_say(u_s(p, "DEPTH "), Q_DEEP); while (*p) p++; q_say(u_s(p, ", "), Q_FAST); while (*p) p++; q_say(u_s(p, " PRESS "), Q_LEAN); break;
            case 6: q_say(p, Q_NOTES); while (*p) p++; q_say(u_s(p, M.spread ? " NOTES, " : " NOTE, "), Q_APART); break; case 7: q_say(u_s(p, "CHORD LENGTH "), Q_PACE); break; case 8: u_s(p, M.keep ? "MELODY KEPT" : "MELODY NOT KEPT"); break;
            case 9: { u32 j; p = u_s(p, "EFFECTS"); for (j = 0; j < 4; j++) *p++ = ' ', p = u_n(p, ui.pwr[j]); break; } case 10: u_s(p, SKY_[S.sky]); break; case 11: u_s(p, PAS_[S.pas]); break; case 13: u_s(usb_want && usb_is == UB_KEYS && usb_who[16] ? p : u_s(p, usb_want ? "USB: " : "USB: FOR "), !usb_want ? "A COMPUTER" : usb_can ? U[usb_is & 3u] : "ONLY ON THE FM-1"); break; case 14: u_s(p, !usb_can ? "ONLY ON THE FM-1" : mid_want ? "MIDI OUT: ON" : "MIDI OUT: OFF"); break; default: q_say(u_s(p, "SLEEP "), Q_SLEEP); }
        if (k == 13) for (p = t; *p; p++) {} if (k == 13) while (p > t && T_S(0, 0, 1, L[13], 0, 0, 0) + T_S(0, 0, 1, t, 0, 0, 0) > 215) { *--p = 0; while (p > t && p[-1] == ' ') *--p = 0; }      /* (a keyboard with a long name) */
        T_S(10, yy, 1, L[k], 17, y0, 1); ui_right(yy, t, 1, 30, y0);
    }
    { const u32 h = bx.btn == 1u << B_HOME, o = bx.btn >> B_OD & 3u; T_S(10, 220, 1, uw.nav && ui.undo ? "HOLD HOME: UNDO" : uw.nav && h ? "HOLD HOME: RESET" : o ? ui.undo ? "HOME: UNDO" : "HOME: RESET" : "HOME: BACK", ui.undo && (uw.nav || o) ? 27 : 18, y0, 1); if (!uw.nav || !(h || ui.undo)) ui_right(220, "SELECT: NEXT PAGE", 1, 24, y0); }
}
/* what goes through the USB port: which way round it is, whether the music goes out as notes, and how loud a computer is that plays through it */
static void page_usb(i32 y0)
{
    static const char *const W[2][6] = {{"USB PORT: FOR A COMPUTER", "NOTES, SOUND AND UPDATES.", "MIDI OUT: OVER USB, THE NOTES", "OF THE BAND AND YOUR KEYS.", "COMPUTER: HOW LOUD ITS", "SOUND IS ON THE FM-1."}, {"USB PORT: FOR A KEYBOARD", "PLUG IN A MIDI KEYBOARD.", "FOR A COMPUTER AGAIN:", "TURN KNOB 1 TO THE LEFT.", 0, 0}}; char t[8]; u32 k;
    T_S(10, 8, 2, "USB AND MIDI", 32, y0, 1); nav_at(y0, 0);
    for (k = 0; k < 6; k++) if (W[usb_want & 1u][k]) T_S(10, 38 + (i32)k * 15 + (i32)(k / 2u) * 8, 1, W[usb_want & 1u][k], k & 1u ? 24 : 30, y0, 1);
    ui_col(y0, 10, 64, "USB PORT", !usb_can ? "FM-1 ONLY" : usb_want ? "KEYBOARD" : "COMPUTER", (i32)(usb_want & 1u), 1, 0, 32); ui_col(y0, 90, 58, "MIDI OUT", !usb_can ? "FM-1 ONLY" : mid_want ? "ON" : "OFF", (i32)(mid_want & 1u), 1, 0, 32);
    if (ext_vol) u_n(t, ext_vol); else u_s(t, "OFF"); ui_col(y0, 162, 68, "COMPUTER", t, ext_vol, 150, 100, 32);
    if (lab.t <= 0) { T_S(10, 207, 1, usb_want && usb_can ? usb_is == UB_KEYS && usb_who[16] ? usb_who : usb_is == UB_KEYS ? "KEYBOARD CONNECTED" : usb_is == UB_NONE ? "NOT A MIDI DEVICE" : usb_is == UB_SLOW ? "DEVICE NOT SUPPORTED" : "NO KEYBOARD YET" : "HOME: BACK", 18, y0, 1); nav_foot(y0, "KNOBS 1-3"); }
}
#define MN_ROWS 13
static void menu_draw(i32 y0)
{
    const i32 top = clampi(ui.at - 6, 0, MN_N - MN_ROWS); char t[40]; i32 k, y;
    T_S(10, 8, 2, "FULL LIST", 32, y0, 1); nav_at(y0, 0);
    for (k = 0; k < MN_ROWS; k++) {
        const i32 i = top + k, yy = 26 + k * 13; const u32 me = i == ui.at; if (yy + FS_H <= y0 || yy >= y0 + TH) continue;
        if (MN[i].q == S_HEAD) { const i32 x = 10 + T_S(10, yy, 2, MN[i].n, 24, y0, 1); ui_rule(x + 4, 231, yy + 7, y0, 5); continue; }
        s_say(t, MN[i].q); if (me) for (y = 0; y < 9; y++) ui_rule(10, 12, yy + 3 + y, y0, 32); T_S(18, yy, 1, s_name((u32)i), me ? 32 : 17, y0, 1); ui_right(yy, t, 1, me ? 32 : 21, y0);
    }
    T_S(10, 205, 1, s_how(t, ui.at), 24, y0, 1); T_S(10, 220, 1, MN[ui.at].q == S_UPDATE ? "KNOB 2: MOVE   3: JUMP" : "KNOB 1: SET   2: MOVE   3: JUMP", 18, y0, 1);
}
static void ui_drawn(i32 y0)
{
    i32 y, x, k; const u8 *row = &touch[y0 / TH * 15], *old = &was_[y0 / TH * 15];
    if (!uw.shown || uw.shown == UI_ALONE + 1) return;
    for (y = y0; y < y0 + TH; y++) {                                    /* the picture steps back a little behind the letters */
        i32 a = uw.shown == UI_ALL + 1 ? 11 : uw.shown > UI_ALONE + 1 ? y < 24 ? 9 : y < 32 ? 9 + (y - 24) : y < 158 ? 17 : y < 172 ? 17 - (y - 158) * 9 / 14 : 8 : y < 28 ? 17 : y < 58 ? 17 + (y - 28) / 2 : y > 188 ? 13 : y > 160 ? 32 - (y - 160) * 19 / 28 : 32; u16 *p = &band[(y - y0) * 240]; a = 32 - ((32 - a) * tx_ >> 5);
        if (uw.home) { if (y >= 90 && y < 172 && a > 13) for (x = 0; x < 240; x++) if (ON(x) && (x < 88 || x > 151)) p[x] = (u16)dim565(p[x], (u32)clampi(13 + clampi(x < 120 ? x - 69 : 170 - x, 0, 19) + clampi((y < 131 ? 98 - y : y - 164) * 5 / 2, 0, 19), 0, 32)); }
        else if (uw.shown == UI_NOW + 1 && y >= 36 && a > 15) { for (k = 0; k < 9 && uw.fx[k][0]; k++) {} if (k && y < 44 + k * 13) for (x = 4; x < 78; x++) if (ON(x)) p[x] = (u16)dim565(p[x], x > 62 ? 16u + (u32)(x - 62) : 16u); }
        if (uw.shown == UI_NOW + 1 && !uw.home && y >= 34 && a > 15 && uw.r[3][0]) { for (k = 3; k < UI_NR && uw.r[k][0]; k++) {} if (y < 36 + k * 13) for (x = 112; x < 240; x++) if (ON(x)) p[x] = (u16)dim565(p[x], (u32)clampi(17 + clampi(132 - x, 0, 20) * 3 / 4 + clampi(y - 24 - k * 13, 0, 12) * 5 / 4 + clampi(42 - y, 0, 8) * 2, 0, 32)); }      /* and behind what is set, on the right: the red sign is there */
        if (a < 32) for (k = 0; k < 15; k++) if (row[k] | old[k]) { u32 *q = (u32 *)&p[k * 16]; for (x = 0; x < 8; x++) { const u32 c = q[x]; q[x] = ((c & SPREAD) * (u32)a >> 5 & SPREAD) | ((c >> 5 & 0x07C0F83Fu) * (u32)a & ~SPREAD); } }      /* (two at a time) */
    }
    if (uw.shown == UI_NOW + 1) {
        static const char *const KN[4] = {"REVERB", "RAIN", "GLOW", "DRIFT"};
        T_S(10, 8, 2, uw.l[0], 32, y0, 1); T_S(10, 22, 1, uw.l[1], 22, y0, 1);
        for (k = 0; k < UI_NR - uw.home; k++) ui_right(8 + k * 13 + (k > 1 ? 3 : 0), uw.r[k], 1, k ? 22 : 32, y0);
        T_L(10, 173, 1, uw.ch, 32, y0, 1);
        if (uw.home) for (k = 0; k < P_N; k++) {                       /* HOME held: what the keys do, from the left; those that are on, bright */
            const i32 yy = 92 + k % 6 * 13; const u32 on = S.fx >> k & 1u, a = on ? 32 : 19; if (yy + FS_H <= y0 || yy >= y0 + TH) continue; if (k < 6) T_S(10, yy, 1, PSHORT[k], a, y0, 1); else ui_right(yy, PSHORT[k], 1, a, y0);
        } else for (k = 0; k < 9; k++) if (uw.fx[k][0]) {                     /* what HOME does to it now: a full square stays by itself, an open one is held; bright is all the way */
            const i32 yy = 40 + k * 13, m = k < 8 ? uw.fx[k][0] - 1 : 0; const u32 a = m & 2 ? 32 : 23; if (yy + FS_H <= y0 || yy >= y0 + TH) continue;
            if (k < 8) for (y = 0; y < 5; y++) for (x = 0; x < 5; x++) if (m & 1 || y == 0 || y == 4 || x == 0 || x == 4) px(10 + x, yy + 4 + y, y0, dim565(0xF71C, a));
            T_S(k < 8 ? 20 : 10, yy, 1, &uw.fx[k][k < 8], a, y0, 1);
        }
        if (uw.nx[0] && y0 + TH > 178 && y0 < 194) { x = 231 - T_S(0, 0, 1, uw.nx, 0, 0, 0); T_S(x, 180, 1, uw.nx, 22, y0, 1); for (k = 0; k < 4; k++) { px(x - 9 + k, 183 + k, y0, dim565(0x9CD3, (u32)tx_)); px(x - 9 + k, 189 - k, y0, dim565(0x9CD3, (u32)tx_)); } }
        ui_rule(10, 120, 198, y0, 5); ui_rule(10, 10 + uw.run, 198, y0, 26);
        if (lab.t > 0) return;
        for (k = 0; k < 4; k++) { T_S(10 + k * 58, 206, 1, KN[k], 20, y0, 1); T_S(10 + k * 58, 220, 1, uw.k[k], 32, y0, 1); }
    } else if (uw.shown == UI_POWER + 1) {
        static const char *const VN[4] = {"DEPTH", "SPEED", "FADE", "BAND"}, *const VL[4] = {"EFFECT DEPTH", "EFFECT SPEED", "EFFECT FADE", "BAND FADE TIME"}; const u32 one = ui.rt > 0 && ui.row < 4; char t[10], *q;      /* how much, how fast, how gradually; how long each step of a blackout is */
        w_draw(y0); T_S(10, 8, 2, "EFFECTS", 32, y0, 1); if (uw.nav) nav_at(y0, "HOME"); else ui_right(8, "HOME + A KEY", 1, 20, y0);
        if (y0 + TH > 170 && y0 <= 205) for (k = 0; k < 4; k++) {
            const i32 v = ui.pwr[k], z = k == 1 ? pw_fast((u32)v) : k == 2 ? pw_fade((u32)v) : k == 3 ? pw_step((u32)v) : v;
            if (k == 0 && !v) u_s(t, "OFF"); else if (k == 0) u_n(t, (u32)z); else if (k == 1) u_s(u_n(t, (u32)z), " %"); else { q = u_n(t, (u32)z / 10u); *q++ = '.'; u_s(u_n(q, (u32)z % 10u), " S"); }
            ui_col(y0, 10 + k * 57, 48, VN[k], t, v, 100, 50, !one || ui.row == k ? 32 : 18);
        }
        if (lab.t <= 0) { T_S(10, 207, 1, one ? VL[ui.row] : uw.nav ? fx_any() ? "HOME: ALL EFFECTS OFF" : "HOLD A KEY, OR TAP: STAYS ON" : S.fxl ? "HOME + SAME KEY: TURNS IT OFF" : "LET GO OF HOME FIRST: STAYS ON", one ? 30 : 22, y0, 1); if (uw.nav) nav_foot(y0, "KNOBS 1-4"); else { T_S(10, 220, 1, fx_any() ? "HOME: ALL OFF" : "HOME: BACK", 16, y0, 1); ui_right(220, fx_any() ? "SELECT: NEXT" : "SELECT: NEXT PAGE", 1, 24, y0); } }
    } else if (uw.shown == UI_USB + 1) page_usb(y0); else if (uw.shown == UI_ALL + 1) page_all(y0); else if (uw.shown > UI_N + 1) page_draw(y0, PG + (uw.shown - UI_N - 2), uw.shown - UI_N - 2u);
    else {
        static const char *const VN[8] = {"CHORDS", "MELODY", "BASS", "KEYS", "RAIN", "CITY", "BELLS", "TRAFFIC"}; i32 c = uw.shown == UI_CITY + 1; char t[6];
        w_draw(y0); T_S(10, 8, 2, c ? "CITY VOLUME" : "BAND VOLUME", 32, y0, 1); if (uw.nav) nav_at(y0, 0); else ui_right(8, c ? "2 OF 2" : "1 OF 2", 1, 20, y0);
        if (y0 + TH > 170 && y0 <= 205) for (k = 0; k < 4; k++) { const i32 v = 100 + ui.vol[c * 4 + k]; if (v) u_n(t, (u32)v); else u_s(t, "OFF"); ui_col(y0, 10 + k * 57, 48, VN[c * 4 + k], t, v, 150, 100, 32); }
        if (lab.t <= 0 && uw.nav) { T_S(10, 207, 1, ui.undo ? "HOLD HOME: UNDO THE RESET" : "HOLD HOME: RESET THIS PAGE", ui.undo ? 27 : 18, y0, 1); nav_foot(y0, "KNOBS 1-4"); }
        else if (lab.t <= 0) { T_S(10, 207, 1, "KNOBS 1-4 SET THEM", 22, y0, 1); T_S(10, 220, 1, "HOME: BACK", 16, y0, 1); ui_right(220, ui.undo ? "HOLD HOME: UNDO" : "HOLD HOME: RESET", 1, ui.undo ? 27 : 16, y0); }
    }
}
static void ui_draw(i32 y0) { tx_ = txt_; ui_drawn(y0); tx_ = 32; }
