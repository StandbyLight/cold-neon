/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* The menu. SELECT on the page with everything on it (OCT- and OCT+ together, or one of them held), or on any other page that is open, goes through its pages (pages.c NAV_): what the buttons show when they are held, HOME's page (there the keys are the effects, without HOME), the two volume pages, USB and MIDI. Nothing in the menu needs two hands on two buttons. KNOB 1..4 change
 * what is on a page, as they do while its button is held. The last page is this list: everything that a button, a knob or two of them together can do or set, a line each. KNOB 2 goes down it, KNOB 1 changes what the line says, KNOB 3 goes to the
 * next part. Under it: how the same is done without the menu. So nothing has to be known by heart, and whoever has seen a line here knows the quick way */
enum { S_HEAD = 64, S_SONG, S_SOUND, S_OCT, S_KN, S_HOLD = S_KN + 4, S_PWR, S_SKY = S_PWR + 4, S_PAS, S_PC, S_USB, S_MIDI, S_PAUSE, S_OUT, S_RESET, S_PICT, S_UPDATE, S_NONE, S_OWN, S_STAY, S_PADS, S_OCLR, S_FX, S_END = S_FX + P_N };
static const struct { const char *n, *how; u8 q; } MN[] = {
    {"MUSIC", 0, S_HEAD}, {"SONG", "TURN PRESETS", S_SONG}, {"HOW BUSY", "TURN SELECT", Q_MORE}, {"CHORD LENGTH", "HOLD SEL, KNOB 1", Q_PACE}, {"KEEP THIS MELODY", "TAP SAVE", Q_KEEP}, {"STAY IN THIS SONG", "!OFF: THE SONGS CHANGE", S_STAY}, {"CHORD SOUND", "!SONG: WHAT THE SONG USES", S_PADS}, {"YOUR CHORDS", "!TO CHANGE THEM: PAGE 3 OF 15", S_OWN}, {"CLEAR CHORDS", "!DELETES ALL YOUR CHORDS", S_OCLR}, {"THE BAND", "TAP PLAY", S_PAUSE},
    {"SOUND", 0, S_HEAD}, {"REVERB", "KNOB 1", S_KN}, {"RAIN", "KNOB 2", S_KN + 1}, {"GLOW", "KNOB 3", S_KN + 2}, {"DRIFT", "KNOB 4", S_KN + 3}, {"FREEZE THE REVERB", "TAP FX, OR HOLD IT", S_HOLD},
    {"YOUR KEYS", 0, S_HEAD}, {"KEY SOUND", "TURN ALGORITHM", S_SOUND}, {"SOUND VOLUME", "HOLD ENV, KNOB 3", Q_SVOL}, {"OCTAVE", "TAP OCT- OR OCT+", S_OCT}, {"FADE IN", "HOLD ENV, KNOB 1", Q_COME}, {"FADE OUT", "HOLD ENV, KNOB 2", Q_STAY}, {"VIBRATO", "HOLD LFO, KNOB 1", Q_DEEP}, {"VIBRATO SPEED", "HOLD LFO, KNOB 2", Q_FAST}, {"KEY PRESSURE", "HOLD LFO, KNOB 3", Q_LEAN}, {"NOTES PER KEY", "HOLD ARP, KNOB 1", Q_NOTES}, {"TIME BETWEEN NOTES", "HOLD ARP, KNOB 2", Q_APART},
    {"EFFECTS", 0, S_HEAD}, {"ALL EFFECTS", "TAP HOME", S_NONE}, {0, 0, S_FX}, {0, 0, S_FX + 1}, {0, 0, S_FX + 2}, {0, 0, S_FX + 3}, {0, 0, S_FX + 4}, {0, 0, S_FX + 5}, {0, 0, S_FX + 6}, {0, 0, S_FX + 7}, {0, 0, S_FX + 8}, {0, 0, S_FX + 9}, {0, 0, S_FX + 10}, {0, 0, S_FX + 11},
    {"EFFECT DEPTH", "HOME + KNOB 1", S_PWR}, {"EFFECT SPEED", "HOME + KNOB 2", S_PWR + 1}, {"EFFECT FADE", "HOME + KNOB 3", S_PWR + 2}, {"FADE THE BAND OUT", "HOLD HOME, NO KEY", S_OUT}, {"BAND FADE TIME", "HOME + KNOB 4", S_PWR + 3},
    {"CITY", 0, S_HEAD}, {"EVENT", "HOLD GLO, SELECT", S_SKY}, {"TRAFFIC", "HOLD REC, SELECT", S_PAS},
    {"VOLUME", 0, S_HEAD}, {"CHORDS", "BAND VOLUME, KNOB 1", Q_VOL}, {"MELODY", "BAND VOLUME, KNOB 2", Q_VOL + 1}, {"BASS", "BAND VOLUME, KNOB 3", Q_VOL + 2}, {"YOUR KEYS", "BAND VOLUME, KNOB 4", Q_VOL + 3},
    {"RAIN", "CITY VOLUME, KNOB 1", Q_VOL + 4}, {"CITY", "CITY VOLUME, KNOB 2", Q_VOL + 5}, {"BELLS", "CITY VOLUME, KNOB 3", Q_VOL + 6}, {"TRAFFIC", "CITY VOLUME, KNOB 4", Q_VOL + 7}, {"COMPUTER", "USB AND MIDI, KNOB 3", S_PC},
    {"THE FM-1", 0, S_HEAD}, {"SLEEP TIMER", "HOLD PLAY, KNOB 1", Q_SLEEP}, {"USB PORT", "OCT- + FX", S_USB}, {"MIDI OUT", "OCT- + SEL", S_MIDI}, {"ALL SETTINGS", "OCT- + HOME", S_RESET}, {"PICTURE WITHOUT TEXT", "OCT- + OCT+ TWICE", S_PICT}, {"RESCUE MODE", "!HOLD OCT- AND OCT+ FOR 5 S", S_UPDATE},
};
#define MN_N ((i32)ARRN(MN))
static void keys_are(void); static void band_off(u32 off);
static u32 fx_any(void) { return bx.lat || bx.hall; }      /* effects that stay on, and the frozen reverb */
static void fx_none(void) { bx.lat = 0; bx.hall = 0; keys_are(); }
static const char *s_name(u32 i) { return MN[i].n ? MN[i].n : PNAME[MN[i].q - S_FX]; }
static i32 s_get(u32 q)
{
    if (q < Q_N) return q_get(q); if (q >= S_FX) { const u32 k = q - S_FX; return bx.lat >> (k + P_N) & 1u ? 2 : bx.lat >> k & 1u ? 1 : 0; } if (q >= S_PWR && q < S_PWR + 4) return ui.pwr[q - S_PWR]; if (q >= S_KN && q < S_KN + 4) return bx.kn[q - S_KN];
    switch (q) { case S_SONG: return M.want ? M.want - 1 : (i32)M.mv; case S_SOUND: return M.inst; case S_OCT: return M.oct; case S_HOLD: return bx.hall; case S_SKY: return S.sky; case S_PAS: return S.pas; case S_PC: return ext_vol; case S_USB: return usb_want; case S_MIDI: return mid_want;
        case S_OWN: return own.n != 0; case S_OCLR: return !own.m; case S_STAY: return own.stay; case S_PADS: return own.pad; case S_PAUSE: return !S.pause; case S_OUT: return S.out != 0; case S_RESET: return ui.undo == UI_ALL + 1; default: return 0; }
}
static void ext_set(i32 v) { ext_vol = (u8)clampi(v, 0, 150); extv = ext_vol * ext_vol * 4096 / 10000; }
static void s_turn(u32 q, i32 n)         /* KNOB 1, n clicks */
{
    const i32 v = s_get(q), up = n > 0; if (q < Q_N) { q_turn(q, n); return; } if (q != S_RESET) ui.undo = 0;
    if (q >= S_FX) { const u32 k = q - S_FX; const i32 to = clampi(v + (up ? 1 : -1), 0, 2); bx.lat &= ~(0x1001001u << k); if (to) { bx.lat |= 1u << (to > 1 ? k + P_N : k); if (S.out) S.out = 0, S.wake = CTL; } keys_are(); return; }      /* (an effect brings a faded band back, here too) */
    if (q >= S_PWR && q < S_PWR + 4) { ui.pwr[q - S_PWR] = (u8)clampi(v + n * 5, 0, 100); return; } if (q >= S_KN && q < S_KN + 4) { bx.kn[q - S_KN] = clampi(v + n * 4, 0, 127); return; }
    switch (q) {
    case S_SONG: go_to((u32)(v + (up ? 1 : MOVES - 1)) % MOVES); break; case S_SOUND: M.inst = (u8)((v + (up ? 1 : INSTS - 1)) % INSTS); break; case S_OCT: M.oct = (i8)clampi(v + (up ? 1 : -1), -2, 2); break;
    case S_HOLD: bx.hall = (u8)up; break; case S_SKY: S.sky = (u8)((v + (up ? 1 : 5)) % 6); break; case S_PAS: S.pas = (u8)((v + (up ? 1 : 3)) % 4); break; case S_PC: ext_set(v + n * 5); break;
    case S_USB: usb_want = (u8)up; break; case S_MIDI: mid_want = (u8)up; break; case S_PAUSE: if (S.pause == up) band_off(!up), lab.t = 0; break;
    case S_OUT: if (up) S.out = 2; else if (S.out) { S.out = 0; S.wake = CTL * 3; surge(CTL * 9 / 10); } break;
    case S_OWN: if (up != v) own_on((u32)up); break; case S_OCLR: if (up && !v) own_clear(); else if (!up && v && oh.did == DID_CLEAR) own_undo(); break; case S_STAY: own.stay = (u8)up; break; case S_PADS: pad_pick((v + (up ? 1u : PADS - 1u)) % PADS); break;
    case S_NONE: fx_none(); break; case S_PICT: if (up) ui.nav = 0, ui.page = UI_ALONE, lab.t = 0; break;
    case S_RESET: if (up != (ui.undo == UI_ALL + 1)) page_reset(UI_ALL); break; default: break; }
}
static void s_say(char *t, u32 q)
{
    static const char *const ST[3] = {"OFF", "LIGHT", "FULL"}; const i32 v = s_get(q); char *p = t; if (q < Q_N) { q_say(t, q); return; } if (q >= S_FX) { u_s(t, ST[v]); return; }
    if (q >= S_PWR && q < S_PWR + 4) { const u32 k = q - S_PWR; if (k == 0) { if (v) u_n(t, (u32)v); else u_s(t, "OFF"); } else if (k == 1) u_s(u_n(t, (u32)pw_fast((u32)v)), " %"); else { const u32 z = (u32)(k == 2 ? pw_fade((u32)v) : pw_step((u32)v)); p = u_n(p, z / 10u); *p++ = '.'; u_s(u_n(p, z % 10u), " S"); } return; }
    if (q >= S_KN && q < S_KN + 4) { if (v) u_n(t, (u32)(v * 100 + 63) / 127u); else u_s(t, "OFF"); return; }
    switch (q) { case S_OWN: u_s(t, v ? "ON" : own.m ? "OFF" : "NONE YET"); break; case S_OCLR: u_s(t, !v ? "RIGHT: CLEAR" : oh.did == DID_CLEAR ? "LEFT: UNDO" : "NONE YET"); break; case S_PADS: u_s(t, PK[v].n); break; case S_SONG: u_s(t, MV[v].name); break; case S_SOUND: u_s(t, INST[v]); break; case S_OCT: if (v) *p++ = v > 0 ? '+' : '-'; u_n(p, (u32)(v < 0 ? -v : v)); break; case S_SKY: u_s(t, SKY_[v]); break; case S_PAS: u_s(t, PAS_[v]); break; case S_PC: if (v) u_n(t, (u32)v); else u_s(t, "OFF"); break;
        case S_USB: u_s(t, !usb_can ? "ON THE FM-1" : v ? "KEYBOARD" : "COMPUTER"); break; case S_MIDI: u_s(t, !usb_can ? "ON THE FM-1" : v ? "ON" : "OFF"); break; case S_RESET: u_s(t, v ? "LEFT: UNDO" : "RIGHT: RESET"); break; case S_UPDATE: *t = 0; break; case S_NONE: u_s(t, fx_any() ? "TURN: ALL OFF" : "ALL OFF"); break; default: u_s(t, v ? "ON" : "OFF"); }
}
static const char *s_how(char *t, u32 i)      /* how it is done without the menu */
{
    const u32 k = MN[i].q - S_FX; char *p = t; if (MN[i].how && *MN[i].how == '!') return MN[i].how + 1; p = u_s(p, MN[i].q >= Q_VOL && MN[i].q < Q_N || MN[i].q == S_PC ? "ALSO: " : "SHORTCUT: "); if (MN[i].how) { u_s(p, MN[i].how); return t; } p = u_n(u_s(p, "HOME + KEY "), k + 1u); u_n(u_s(p, " OR "), k + 1u + P_N); return t;
}
static void menu_goes(i32 n)             /* KNOB 2: from line to line, past the names of the parts */
{
    i32 d = n > 0 ? 1 : -1, at = ui.at, k = n < 0 ? -n : n;
    while (k--) { i32 to = at + d; while (to >= 0 && to < MN_N && MN[to].q == S_HEAD) to += d; if (to < 0 || to >= MN_N) break; at = to; } ui.at = (u8)at;
}
static void nav_goes(i32 n)              /* SELECT: from page to page, round and round. To the left of the first is the list */
{
    const i32 N = (i32)NAV_N; const u32 is = ui_is(); i32 at = ui.nav ? ui.nav - 1 : 0; if (!ui.nav) { for (at = N - 1; at > 0 && NAV_[at] != is; at--) {} if (is == UI_ALL) at = 0; if (is == UI_N + 1u + B_SEQ || is == UI_N + 1u + B_SAVE) for (at = 0; NAV_[at] != UI_N + 1 + B_EDIT; at++) {} }      /* (it goes on from the page that is there) */
    ui.nav = (u8)((at + n % N + N) % N + 1); ui.hp = ui.page = 0; ui.row = 255; ui.rt = 0; ui.undo = 0; ui.vt = CTL * UI_ALL_S; lab.t = 0; if (MN[ui.at].q == S_HEAD) ui.at++;
}
static void menu_part(i32 n)             /* KNOB 3: from part to part, round and round */
{
    i32 at = ui.at; if (n > 0) { do at = (at + 1) % MN_N; while (MN[at].q != S_HEAD); } else { while (MN[at].q != S_HEAD) at--; do at = (at + MN_N - 1) % MN_N; while (MN[at].q != S_HEAD); } ui.at = (u8)(at + 1);
}
