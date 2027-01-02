/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* The box itself: its buttons, knobs and keys, and what it says when they are used. The same code in the browser (web/aft_web.c) and on the FM-1
 * (fm1/main.c). Everything here, and all the music, happens in box_block(), once a block: on the FM-1 that is the sound's interrupt, and the picture
 * is drawn in the time between. The picture never writes to any of this, and reads a copy (pic.c picture_of). */
/* lightning: it strikes two or three times down the same way, a little less each time, and the clouds keep some of it */
static void strike(void) { S.fl1 = S.fl1 > 32000 ? S.fl1 : 32000 - S.ld * 60; S.fl2 = 9000 - S.ld * 12; S.lt = 0; S.lg = CTL * (18 + (i32)rn(9)) / 100; }
static void sky_goes(void)               /* once a block */
{
    if (S.fl1 | S.fl2) {
        S.lt++; S.fl1 -= S.fl1 / 60 + (S.fl1 > 0); S.fl2 -= S.fl2 / 330 + (S.fl2 > 0);
        if (S.lg && S.lt == S.lg) { S.fl1 += 25000 - S.ld * 40; S.lg = S.lt < CTL * 30 / 100 && S.lseed & 1u ? S.lt + CTL * 34 / 100 : 0; }
    }
    S.flash = clampi(S.fl1 + S.fl2, 0, 32767); if (S.sign > 0) S.sign--; if (S.beam > 0) S.beam--;
}
static const char *const KNOB_[4] = {"REVERB", "RAIN", "GLOW", "DRIFT"};
static void event_say(void) { label2(bx.btn >> B_GLO & 1u ? SKY_[S.sky] : PAS_[S.pas], "HOLD: CHOOSE ANOTHER"); }
static void sky_now(void)                /* GLO, let go */
{
    if (S.sky == 3) S.point++; else if (S.sky == 4) S.snow = S.snow > 0 ? 0 : CTL * 60 * 4; else if (S.sky == 5) S.early = S.early > 0 ? 0 : CTL * 60 * 5;      /* (once more: it stops) */
    else if (S.sky == 1) S.sign = CTL * 6; else if (S.sky == 2) { if (!S.beam) S.beam = CTL * 14; else if (S.beam < CTL * 2) S.beam = CTL * 14 - S.beam; }
    else if (!(S.fl1 | S.fl2) || S.lt > CTL * 5 / 4) { S.ld = (i32)rn(256); S.lseed = rnd(); strike(); S.thp = (u32)(CTL * 3 / 10 + S.ld * CTL * 32 / 2560); }      /* (0.3 to 3.5 s: a kilometre and a bit at the most) */
    label(SKY_[S.sky], -1);
}
/* the night's end (PLAY held, KNOB 1). In the last third of it they go home, the glass, the tune, the bass, the chords, then the rain and the city, then the sign goes out; and then there is nothing, no sound, no picture, until somebody touches it */
static void sleep_goes(void)
{
    i32 L; if (S.sl <= 0) { S.slg = 0; return; }
    L = slp_out(S.slT); S.slg = (u8)(--S.sl >= L ? 0 : 6 - S.sl / (L / 6 + 1)); if (S.sl < L / 3) { const i32 g = clampi(S.sl / (L / 768 + 1), 0, 256); S.vol = S.vol * g >> 8; S.rec = S.rec * g >> 8; }
    if (!S.sl) S.asleep = 1, S.slg = S.sli = 0, ui.hp = ui.page = ui.nav = 0;
}
/* the night. It is 2:11 when the box is switched on. After an hour of it the sky begins to lift; at 4:21 it is as light as it gets, and there is little left of the band; before 5:01 the clouds close again, and it is 2:11. In one night out of two it snows, for four minutes, some time. And when the battery is nearly empty she goes home, and then the sign goes out */
static void night_goes(void)             /* once a block */
{
    static u32 n; static i32 was = 1 << 30, to; i32 b; n++;
    if (!(n & 63u)) {
        const i32 s = M.age % NIGHT_ / CTL; if (s < was) { const u32 r = dice * 0x9E3779B1u >> 8; S.snat = (u8)(r & 1u ? 25u + (r >> 1) % 120u : 0u); } was = s;
        if (S.snat && s / 60 == S.snat) { S.snat = 0; if (!S.snow) S.snow = CTL * 60 * 4; }
        to = s < 3600 ? 0 : s < 7800 ? (s - 3600) * 78 / 10 : s < 9000 ? 32767 : clampi((10170 - s) * 28, 0, 32767);
        b = bat_; b = b < 0 || b > 100 ? 0 : b <= (S.bye > 1 ? 5 : 3) ? 2 : b <= (S.bye ? 12 : 8) ? 1 : 0; if (b > S.bye) label2(b > 1 ? "BATTERY ALMOST EMPTY" : "BATTERY LOW", "PLUG IN THE USB CABLE"); S.bye = (u8)b;
    }
    if (S.early > 0) S.early--; S.dawn += clampi((S.early > 0 ? 32767 : to) - S.dawn, -1, 1);
    if (S.snow > 0) S.snow--; if (n % 40u == 0) S.snw = clampi(S.snw + (S.snow > 0 ? 1 : -1), 0, 256); if (n % 240u == 0) S.lie = clampi(S.lie + (S.snw > 90 ? 1 : -1), 0, 256);
}
/* what is played goes out as notes (OCT- or OCT+ held, and SEL): the chords on channel 1, the tune on 2, the bass on 3, the glass on 4, the box's own keys on 5. What comes in is never sent back, and nothing is left hanging: not by a pause, nor by sleep, nor when it is switched off */
#ifndef MIDI_OUT
#define MIDI_OUT(p) 1                    /* (fm1/main.c: puts it in the queue; 0: no room, or nobody there) */
#define MIDI_LINK() 0u                   /* another cable, another number */
#endif
static u8 midi_at;                       /* where it comes from: 2 is the jack (fm1/main.c) */
static u8 outn[NV], outv[NV]; static u32 outt[NV];      /* what each voice has out: the note, + 1; how hard; and since which block (pw.now) */
static u32 out_ch(u32 k) { return k < V_LEAD ? 0u : k == V_LEAD ? 1u : k == V_BASS ? 2u : k < V_KEY ? 3u : 4u; }
static u32 out_pkt(u32 on, u32 ch, u32 a, u32 b) { return (on ? 0x9u : 0x8u) | ((on ? 0x90u : 0x80u) | ch) << 8 | a << 16 | b << 24; }
static void out_goes(void)               /* once a block */
{
    static u8 any; static u32 link; u32 k; const u32 l = MIDI_LINK(), go = mid_want && !S.asleep;
    if (l != link) { link = l; for (k = 0; k < NV; k++) outn[k] = 0; }
    if (!go && !any) return;
    for (any = 0, k = 0; k < NV; k++) {
        voice_t *v = &vv[k]; i32 n = go && (!S.pause || k >= V_KEY || v->mine || (S.solo && k == V_LEAD)) && v->on && v->gate && v->kind != DRUM && !(k >= V_KEY && bx.midi) ? (v->to + 2048) >> 12 : -1; const u32 c = out_ch(k); if (n < 0 || n > 127) n = -1;
        if (outn[k] && (n + 1 != outn[k] || v->due)) { if (MIDI_OUT(out_pkt(0, c, outn[k] - 1u, 0))) outn[k] = 0; else { any = 1; continue; } }
        const u32 hard = (u32)clampi(30 + (v->lev >> 8), 1, 120);
        if (n >= 0 && !outn[k] && MIDI_OUT(out_pkt(1, c, (u32)n, hard))) outn[k] = (u8)(n + 1), outv[k] = (u8)hard, outt[k] = pw.now, v->due = 0;      /* (once: until 1.1 it asked how young the note was, and that was true in two blocks, so every note went out twice) */
        any |= outn[k] != 0;
    }
}
/* Is it one of our own notes, sent straight back? That would go round for ever. From the computer: any that we have out. At the jack there is a keyboard as well, and a chord's first key can bring the band to the notes that the next fingers play: there it has to have gone out a moment ago, and exactly as hard. Or it is the fifth in a row that went out a moment ago (a computer that makes them softer or louder on the way): no hand does that */
static u32 out_mine(u32 ch, u32 a, u32 b)
{
    static u8 row; u32 k, near_ = 0, same = 0;
    for (k = 0; k < NV; k++) if (outn[k] == a + 1u && out_ch(k) == ch) { if (midi_at != 2u) return 1; if (pw.now - outt[k] < CTL / 20) near_ = 1, same |= outv[k] == b; }
    if (midi_at != 2u) return 0; row = near_ ? row + (row < 5) : 0; return same || row > 4;
}
static void sleep_ends(void) { S.asleep = 0; S.fade = 0; S.dark = 32767; S.wake = CTL * 3; label(S.pause ? "THE CITY IS BACK" : "THE BAND IS BACK", -1); }
static void ui_next(void)                /* OCT- and OCT+ together: the menu, which SELECT goes through (menu.c); again: the picture by itself; again: back */
{
    const u32 on = ui_is(), was = ui.nav; ui.hp = ui.nav = ui.page = 0; ui.row = 255; ui.rt = 0; ui.undo = 0; lab.t = 0; if (was) ui.page = UI_ALONE; else if (on != UI_ALONE) ui.nav = 1, ui.vt = CTL * UI_ALL_S;
}
static void page_open(u32 k) { if (ui.hp == k + 1u) return; ui.hp = (u8)(k + 1u); ui.row = 255; ui.nav = 0; ui.rt = 0; lab.t = 0; bx.helped = 1; }      /* the page of a button that is held */
static u32 lit_buttons(void)
{
    u32 l = bx.btn | (u32)((M.come | M.stay) != 0) << B_ENV | (u32)(M.vibr != 0) << B_LFO | (u32)M.keep << B_SAVE | (u32)(M.spread != 0) << B_ARP | (u32)bx.hall | (u32)(S.out || S.sur || pw.mode || bx.lat) << B_HOME | (S.fly > 0 ? 1u << B_REC : 0) | (S.flash > 2000 || S.sign > 0 || S.beam > 0 || S.snow > 0 || S.early > 0 ? 1u << B_GLO : 0);
    return S.pause ? l : l | 1u << B_PLAY;
}
/* a button that is held shows its page (pages.c), and then does nothing when it is let go. FX acts at once and has none; GLO and REC bring what was chosen */
static void hold(void)
{
    u32 k; ui.home = 0;
    if ((bx.pun | bx.mp) && lab.t < 12) { if (lab.t <= 0) punch_say(pw.keys); lab.t = 12; }
    if (!ui.hp && bx.btn & (1u << B_GLO | 1u << B_REC) && lab.t < 12) { if (lab.t <= 0) event_say(); lab.t = 12; }      /* (what it is stays there as long as it does) */
    if (bx.btn >> B_HOME & 1 && !S.out) ui.home = !bx.left && (bx.tune || bx.held > CTL / 4);      /* (a tap is over before that) */
    if (!bx.btn || bx.btn & (bx.btn - 1)) { bx.held = 0; return; }
    for (k = 0; !(bx.btn >> k & 1); k++) {}
    bx.held++;
    if (ui.nav && k >= B_OD) { if (bx.held == CTL * 4 / 10) bx.helped = 1; ui.vt = CTL * UI_ALL_S; return; }      /* (the menu is up: it stays where it is) */
    if (ui.nav && k == B_HOME && !(bx.pun | bx.tune) && ui_is() == UI_OWN) { if (bx.held == CTL / 2) ui.nav = 0, lab.t = 0, bx.helped = bx.left = 1; else ui.vt = CTL * UI_ALL_S; return; }      /* (there a tap takes back a step, and this is the way out) */
    if (ui.nav && k == B_HOME && !(bx.pun | bx.tune)) { if (bx.held == CTL / 2 && !MEN_ && page_has(ui_is())) page_reset(ui_is()), bx.helped = 1, ui.vt = CTL * UI_ALL_S; return; }
    if (k == B_HOME) {                   /* held: the city goes dark, a part at a time (power.c) */
        if (bx.held != CTL * 11 / 10 || bx.tune || bx.left) return;      /* (time to read what the keys do) */
        bx.helped = 1; S.out = 1; ui.home = 0;
        if (S.leadl < 3000 && !S.pause) { M.nph = 0; phrase(M.t + ms(1100), 62 + (i32)rn(10), rn(2) ? 1 : -1, 0); room(ms(9000)); }
        return;
    }
    if (k == B_FX) { if (bx.held > CTL * 8 / 10 && lab.t < 12) { label2("REVERB FROZEN", "TAP FX: IT STAYS FROZEN"); lab.t = 12; } return; }
    if (bx.held == CTL * 4 / 10) page_open(k);
}
/* PLAY: without the band it is a small synth. The band fades out in a second, every key is its own note, and the sounds, REVERB, RAIN and the effects are as they were */
static void band_off(u32 off)
{
    S.pause = (u8)off; S.solo = 0; M.nph = 0; vv[V_LEAD].gate = 0; if (!off && S.out == 2) S.out = 0, S.wake = CTL * 3;      /* (it was faded out as well: whoever switches it on wants to hear it) */
    label2(off ? "BAND OFF" : "BAND ON", off ? "THE KEYS STILL PLAY" : 0);
}
static u32 fx_page(void) { return ui.nav && ui_is() == UI_POWER; }      /* the menu's EFFECTS: there the keys are the effects, without HOME */
static void buttons_are(u32 m)
{
    const u32 far_ = bx.held; u32 d = m & ~bx.btn, was = bx.btn, up, own; u8 back = 0;
    if (S.asleep && d) { sleep_ends(); return; }      /* (whoever wakes it wants nothing else from that button) */
    own = ui.nav ? 1u << B_OD | 1u << B_OU : !ui.hp ? 0 : ui.hp > B_OD ? 1u << B_OD | 1u << B_OU : 1u << (ui.hp - 1u);      /* the button whose page it is */
    if (!ui.nav && !ui.hp && d == 1u << B_HOME && !(was & (was - 1u)) && !bx.helped && was && was < 1u << 14 && ((was & (1u << B_OD | 1u << B_OU)) || PG[__builtin_ctz(was)].n)) page_open((u32)__builtin_ctz(was)), own = was;      /* (however soon after it) */
    if (was & own && d == 1u << B_HOME && page_has(ui_is())) { page_reset(ui_is()); ui.row = 254; bx.btn = m; bx.helped = 1; return; }      /* HOME while it is held: as it was switched on, and again: as it was */
    if (d == 1u && was & (1u << B_OD | 1u << B_OU) && !(was & (was - 1u))) { if (ui.nav) ui.nav = 1; usb_want ^= 1u; bx.btn = m; bx.held = CTL; bx.helped = 1; if (!ui.hp) ui.vt = CTL * UI_ALL_S; return; }      /* OCT and FX: what the USB port is for (however soon after OCT) */
    if (d == 1u << B_SCL && was & (1u << B_OD | 1u << B_OU) && !(was & (was - 1u))) { if (ui.nav) ui.nav = 1; mid_want ^= 1u; bx.btn = m; bx.held = CTL; bx.helped = 1; if (!ui.hp) ui.vt = CTL * UI_ALL_S; return; }      /* OCT and SEL: what is played goes out as notes, or not */
    if (was & own && !d && !(was & ~m & own)) { bx.btn = m; bx.held = CTL; return; }
    if (ui.hp) { if (d) { back = (u8)(d >> B_HOME & 1u && !fx_any()); ui.hp = 0; } else if (was & ~m) { if (ui.row != 255 && ui.hp <= B_OD && ui.hp != B_GLO + 1 && ui.hp != B_REC + 1) ui.vt = CTL * 6; else ui.hp = 0; } }      /* let go: back to the city; if something was set, the page stays six seconds more, so that there is a hand for the keys */
    up = bx.helped ? 0 : was & ~m; const u8 told = bx.helped; u8 none = 0; bx.btn = m; bx.held = 0; if (d >> B_HOME & 1 && !back && !ui.nav) label("HOME + A KEY: EFFECT", -1); if (!m) bx.helped = 0; if (!(m >> B_HOME & 1)) bx.tune = bx.left = 0; if (back) bx.helped = 1;
    if (d >> B_HOME & 1 && bx.pun && fx_page()) bx.helped = bx.tune = 1;      /* (HOME while an effect is held there: it stays, and so does the menu) */
    if (d >> B_FX & 1) label("FREEZE THE REVERB", -1);
    if (was & ~m & 1u << B_FX && !told) { if (bx.hall) { bx.hall = 0; label("REVERB BACK TO NORMAL", -1); } else if (far_ && far_ < CTL * 35 / 100) { bx.hall = 1; label2("REVERB STAYS FROZEN", "TAP FX: BACK TO NORMAL"); } }
    if (up >> B_SCL & 1) { next_chord(1500); if (S.pause) M.nph = 0; label("NEXT CHORD", -1); }
    if (up >> B_ENV & 1) { const u32 on = !(M.come | M.stay); M.come = on ? M.come2 : 0; M.stay = on ? M.stay2 : 0; hands_now(); char t[20]; hands_say(t); label(on ? t : "QUICK NOTES", -1); }
    if (up >> B_LFO & 1) { M.vibr = M.vibr < 50 ? 50 : M.vibr < 100 ? 100 : 0; hands_now(); label(M.vibr == 0 ? "VIBRATO OFF" : M.vibr == 50 ? "VIBRATO LOW" : "VIBRATO HIGH", -1); }
    if (up >> B_EDIT & 1) { M.keep = 0; motif_new(); M.nph = 0; phrase(M.t + ms(200), 64 + (i32)rn(8), 1, 0); room(ms(9000)); label("NEW MELODY", -1); S.solo = 1; }
    if (was & ~m & 1u << B_GLO) sky_now();
    if (d & (1u << B_GLO | 1u << B_REC)) event_say();
    if (S.out == 2 ? (up >> B_HOME & 1) && !ui.nav && ui.page <= UI_ALONE : S.out && !(m >> B_HOME & 1)) { if (S.out == 2) up &= ~(1u << B_HOME); S.out = 0; S.wake = CTL * 3; surge(CTL * 9 / 10); label(S.pause ? "THE CITY IS BACK" : "THE BAND IS BACK", -1); }
    if (up >> B_HOME & 1) { const u32 fp = ui_is() == UI_POWER; if (fx_any() && (fp || (!ui.nav && ui.page <= UI_ALONE))) { const u32 had = bx.lat; fx_none(); none = 1; if (ui.nav) ui.vt = CTL * UI_ALL_S; else if (fp) ui.page = UI_NOW; label("ALL EFFECTS OFF", -1); if (ui.nav) lab.d = "HOME: BACK"; else if (had) lab.d = "TAP HOME: LAST EFFECTS AGAIN"; if (lab.d) lab.t = 44; }      /* everything off, the frozen reverb too */
        else if (ui.nav && ui_is() == UI_OWN) own_undo(), ui.vt = CTL * UI_ALL_S; else if (ui.nav) ui.nav = 0, lab.t = 0; else if (ui.page > UI_ALONE) ui.page = UI_NOW, lab.t = 0; else punch_tap(); }
    if (was & ~m & 1u << B_HOME && bx.pun && !none) { bx.lat |= bx.pun; keys_are(); lab.d = "STAYS ON. TAP HOME: ALL OFF"; lab.t = 60; }      /* HOME is let go before the key: it stays (but not if that tap has just switched it off, with the key still down) */
    if (up >> B_SAVE & 1) { tune_keep(!M.keep); label(M.keep ? "MELODY KEPT" : "MELODY NOT KEPT", -1); }
    if (up >> B_ARP & 1) { M.spread = M.spread ? 0 : M.spread2; label(ONE_[M.spread], -1); }
    if (up >> B_SEQ & 1) { M.nph = 0; phrase(M.t + ms(150), 60 + (i32)rn(14), rn(2) ? 1 : -1, rn(3) == 0); room(ms(9000)); label("MELODY AGAIN", -1); S.solo = 1; }
    if (up >> B_PLAY & 1) band_off(!S.pause);
    if (was & ~m & 1u << B_REC) { passes(S.pas, rn(2)); label(PAS_[S.pas], -1); }
    {   const u32 o = 1u << B_OD | 1u << B_OU, rel = was & ~m;                                  /* one of them: the octave, when it is let go; the two together: the next page */
        if ((d & o) && (m & o) == o) { bx.both = 1; ui_next(); }
        if ((rel & o) && !bx.both && !told) { M.oct = (i8)clampi(M.oct + (rel >> B_OU & 1 ? 1 : -1), -2, 2); label("OCTAVE", (M.oct + 2) * 127 / 4); }
        if (!(m & o)) bx.both = 0; }
}
static void box_buttons(u32 m) { bx.hb = m; buttons_are(m | bx.mb); }
static void keys_are(void)               /* a key that goes down while HOME is held punches, for as long as it is down; when HOME is let go before it, it stays. The same key again, with HOME, takes it back. The others play.
                                          * On the menu's page of effects one hand is enough: held, a key is its effect for as long; tapped, it stays; again, it is off */
{
    const u32 m = (bx.hk | bx.mk) & 0x7FFFFFFu; u32 d = m & ~bx.down, k; bx.down = m;
    const u32 page = fx_page(), home = bx.btn >> B_HOME & 1u, up = page && !home ? bx.pun & bx.tap & ~m : 0; u32 tap = 0; if (up) for (k = 0; k < 27; k++) if (up >> k & 1u && pw.now - pw.at[k] < CTL / 4) tap |= 1u << k; bx.pun &= m; bx.eat &= m; bx.tap &= m;
    if (tap) { bx.lat |= tap; punch_say(bx.lat); lab.d = "STAYS ON. HOME: ALL OFF"; }
    if (page) ui.vt = CTL * UI_ALL_S;
    if (d && (home || page)) { for (k = 0; k < 27; k++) if (d >> k & 1u) { const u32 same = 0x1001001u << k % P_N & 0x7FFFFFFu; if (bx.lat >> k & 1u) d &= ~(1u << k), bx.eat |= 1u << k, label2(PNAME[k % P_N], "SWITCHED OFF"); bx.lat &= ~same; }      /* (gently or hard: the one or the other) */
        bx.pun |= d; if (home) bx.helped = bx.tune = 1; else bx.tap |= d; if (S.out) { S.out = 0; S.wake = CTL; } }      /* (and whoever punches didn't want a blackout) */
    if (S.asleep && d) sleep_ends();
    if ((bx.pun | bx.mp | bx.lat) != pw.keys) punch(bx.pun | bx.mp | bx.lat);
    bx.keys = m & ~(bx.pun | bx.eat); keys_now(bx.keys | bx.midi);
}
static void box_keys(u32 m) { bx.hk = m & 0x7FFFFFFu; keys_are(); }
static void box_knob(u32 r, i32 n);
static void box_set(u32 r, i32 v);
/* MIDI, over USB or at the jack. A keyboard there plays the same 27 keys; what is above or below them is folded in. CC 20..23: KNOB 1..4, 24: SELECT, 25: ALGORITHM, 26: PRESETS, 27..33: how your notes come, stay, tremble, how fast; ARP's notes, how far apart; how long a chord stays; 34: the sleep timer; 35..42: the eight volumes, chords, tune, bass, you, rain, city, glass, passing (85 is as it is mixed); 43: the computer's; 44: how much the keys' pressure does. Pressure itself is taken too, a key's own or that of all of them. CC 102..113: the punches, 1..63 gently, from 64 all the way, 0 lets go.
 * Channel 16 is somebody at the box itself (a test over MIDI plays an FM-1 so): notes 0..11 the buttons, FX first, 14 the next page, 15 the menu and its next page, 36..62 the keys; CC 12..18: SELECT, ALGORITHM, PRESETS, KNOB 1..4 are turned one click, above 64 to the right, below it to the left. (OCT- and OCT+ are not among them: held together they lead to the update mode, and that stays with the hands) */
static void box_midi(u32 st, u32 a, u32 b)
{
    static u8 on[128]; i32 k = (i32)a - 53 - 12 * M.oct; u32 j; const u32 dn = (st & 0xF0u) == 0x90u && b; a &= 127u;                /* on: which key each note that is down has (the octave may change while it is) */
    if ((st & 0xF0u) == 0xD0u) { bx.mpn = bx.midi | bx.mk; for (j = 0; j < 27; j++) bx.mpr[j] = bx.mpn >> j & 1u ? (u8)a : 0; return; }
    if ((st & 0xF0u) == 0xA0u) { j = (st & 15u) == 15u ? a - 36u : on[a] - 1u; if (j < 27u) bx.mpr[j] = (u8)b, bx.mpn |= 1u << j; return; }
    if (st == 0xBFu && a >= 12u && a <= 18u) { if (b != 64u) box_knob(a - 12u, b > 64u ? 1 : -1); return; }
    static u16 bank, par; static u8 pv[16][4]; const u32 ch = 1u << (st & 15u); if (dn) bank &= (u16)~ch, par &= (u16)~ch;      /* (each channel by itself; once a note comes, that is over) */
    if ((st & 0xF0u) == 0xB0u) {
        if (a >= 98u && a <= 101u) { u8 *const q = pv[st & 15u]; q[a - 98u] = (u8)b; a &= 126u; if (q[a - 98u] == 127u && q[a - 97u] == 127u) par &= (u16)~ch; else par |= (u16)ch; return; }
        if (a >= 120u) bank = par = 0; if (a == 0u) bank |= (u16)ch;
        if (a == 38u && par & ch) return; if (a == 32u && bank & ch) { bank &= (u16)~ch; return; }      /* these two are also the second half of something that isn't for us: how far the pitch bends, as many keyboards and programs send it when they start (until 1.1 that silenced your keys), and a bank of sounds */
        if (a >= 120u) { for (j = 0; j < 128; j++) on[j] = 0; bx.mk = bx.mp = bx.lat = bx.tap = 0; bx.hall = 0; keys_are(); if (bx.mb) { bx.helped = 1; bx.mb = 0; buttons_are(bx.hb); } bx.midi = 0; }      /* (the keys first: a punch that HOME leaves behind would stay) */
        else if (a >= 20u && a <= 26u) { box_set(a - 20u, (i32)b); return; }
        else if (a >= 27u && a <= 34u) { static const u8 Q[8] = {Q_COME, Q_STAY, Q_DEEP, Q_FAST, Q_NOTES, Q_APART, Q_PACE, Q_SLEEP}; q_put(Q[a - 27u], ((i32)b * q_max(Q[a - 27u]) + 63) / 127); return; }
        else if (a >= 35u && a <= 42u) { q_put(Q_VOL + a - 35u, ((i32)b * 150 + 63) / 127); return; }
        else if (a == 44u) { q_put(Q_LEAN, ((i32)b * 100 + 63) / 127); return; }
        else if (a == 45u) { q_put(Q_SVOL, ((i32)b * 150 + 63) / 127); return; }
        else if (a == 43u) { ext_set(((i32)b * 150 + 63) / 127); return; }
        else if (a >= 102u && a < 102u + P_N) { bx.mp &= ~(0x1001u << (a - 102u)); if (b) bx.mp |= (b > 63u ? 0x1000u : 1u) << (a - 102u); keys_are(); return; }
        else return;
    } else if ((st & 0xE0u) != 0x80u) return;
    else if ((st & 15u) == 15u) {
        if (a < 12u) { bx.mb = dn ? bx.mb | 1u << a : bx.mb & ~(1u << a); buttons_are(bx.hb | bx.mb); }
        else if (a == 14u && dn) ui_next(); else if (a == 15u && dn) nav_goes(1); else if (a >= 36u && a < 63u) { bx.mk = dn ? bx.mk | 1u << (a - 36u) : bx.mk & ~(1u << (a - 36u)); keys_are(); }
        return;
    }
    else { if (dn && mid_want && out_mine(st & 15u, a, b)) return;
        while (k < 0) k += 12; while (k > 26) k -= 12;
        const u32 was = on[a]; u32 m = bx.midi; on[a] = dn ? (u8)(k + 1) : 0; if (was) { for (j = a % 12u; j < 128u && on[j] != was; j += 12u) {} if (j >= 128u) m &= ~(1u << (was - 1u)); } if (dn) m |= 1u << k; bx.midi = m; }      /* (another note may have the same key: only one that is octaves away) */
    if (S.asleep && dn) sleep_ends();
    keys_now(bx.keys | bx.midi);
}
/* SELECT 0, ALGORITHM 1, PRESETS 2, KNOB 1..4: 3..6; n clicks */
static void box_knob(u32 r, i32 n)
{
    if (S.asleep) { sleep_ends(); return; }
    const u32 one = bx.btn && !(bx.btn & (bx.btn - 1u)) ? (u32)__builtin_ctz(bx.btn) : 31u, pg = ui.hp ? ui.hp - 1u : one < 14u && PG[one].n ? one : 31u, oct = one == B_OD || one == B_OU;      /* the page that has the knobs: the one that shows, or that of the button that is down (whoever turns doesn't wait for it) */
    if (r == 0 && (oct || (ui_is() > UI_ALONE && !ui.nav && !(ui_is() > UI_N && PG[ui_is() - UI_N - 1u].r[0].q == Q_PICK)))) { nav_goes(n); if (bx.btn) bx.helped = 1; return; }      /* the menu (menu.c), from whatever page is there. (GLO's and REC's, while they are held, have a list for SELECT) */
    if (ui.nav && r == 1 && ui_is() == UI_OWN) { ui.vt = CTL * UI_ALL_S; if (bx.btn >> B_HOME & 1) bx.helped = 1; own_sound(n); return; }
    if (ui.nav && (r >= 3 || r == 0) && r < 7) {
        const u32 at = ui_is(), i = r - 3u; ui.vt = CTL * UI_ALL_S; if (bx.btn >> B_HOME & 1) bx.helped = bx.tune = 1; if (r == 0) { nav_goes(n); return; }
        if (at > UI_N) { const page_t *const p = &PG[at - UI_N - 1u]; if (i < p->n) { q_turn(p->r[i].q, n); ui.row = (u8)i; ui.rt = CTL * 3 / 2; } return; }
        if (MEN_) { if (r == 3) s_turn(MN[ui.at].q, n); else if (r == 4) menu_goes(n); else if (r == 5) menu_part(n); return; }
        if (at == UI_ALL && bx.btn >> B_HOME & 1) while (ui_is() != UI_POWER) nav_goes(1);      /* (HOME and a knob: that page, there too) */
        if (ui_is() == UI_POWER) { ui.undo = 0; ui.pwr[i] = (u8)clampi(ui.pwr[i] + n * 5, 0, 100); ui.row = (u8)i; ui.rt = CTL * 3 / 2; return; }
        if (at == UI_OWN) { ui.undo = 0; own_knob(i, n); return; }
        if (at == UI_USB) { if (i < 3) s_turn(i == 0 ? S_USB : i == 1 ? S_MIDI : S_PC, n); return; }
        if (at == UI_BAND || at == UI_CITY) { const u32 v = (at - UI_BAND) * 4u + i; ui.undo = 0; vol_set(v, ui.vol[v] + n * 5); return; }
    }
    if (pg < 14u && PG[pg].n && ((r >= 3 && r < 7) || (r == 0 && PG[pg].r[0].q == Q_PICK))) {
        const u32 i = r ? r - 3u : 0; if (!ui.hp) page_open(pg); if (i < PG[pg].n) { q_turn(PG[pg].r[i].q, n); ui.row = (u8)i; ui.rt = CTL * 3 / 2; } if (!bx.btn) ui.vt = CTL * 6;
    }
    else if (r == 0) { M.more = (u8)clampi(M.more + n * 4, 0, 127); label("HOW BUSY", M.more); }
    else if (r == 1) { M.inst = (u8)((M.inst + INSTS + (n > 0 ? 1 : -1)) % INSTS); label(INST[M.inst], -1); }
    else if (r == 2) { go_to((M.want ? M.want - 1u : M.mv) + (n > 0 ? 1u : MOVES - 1u)); label(MV[M.want - 1u].name, -1); }
    else if (r < 7 && (bx.btn >> B_HOME & 1 || ui.page == UI_POWER)) {     /* HOME and a knob, or its page: how it punches. (Whoever turns a knob didn't want a blackout) */
        if (bx.btn >> B_HOME & 1) { bx.helped = bx.tune = 1; if (S.out) { S.out = 0; S.wake = CTL; } }
        if (ui.page != UI_POWER) { ui.page = UI_POWER; lab.t = 0; }
        ui.pwr[r - 3] = (u8)clampi(ui.pwr[r - 3] + n * 5, 0, 100); ui.row = (u8)(r - 3); ui.rt = CTL * 3 / 2; ui.vt = CTL * UI_VOL_S;
    }
    else if (r < 7) { r -= 3; bx.kn[r] = clampi(bx.kn[r] + n * 4, 0, 127); label(KNOB_[r], bx.kn[r]); }
}
static void box_set(u32 r, i32 v)          /* (by MIDI: 0..127 is the whole of it) */
{
    if (r == 5) { v = v * INSTS / 128; if (v != M.inst) { M.inst = (u8)v; label(INST[v], -1); } }
    else if (r == 6) { v = v * MOVES / 128; if ((u32)v != (M.want ? M.want - 1u : M.mv)) { go_to((u32)v); label(MV[v].name, -1); } }
    else if (r == 4) { M.more = (u8)v; label("HOW BUSY", v); } else { bx.kn[r] = v; label(KNOB_[r], v); }
}
static void box_boot(u32 seed)
{
    u32 k; if (born >= 0) born = 0, ttl_cut = 0;      /* (a second time in one run, in a test: no logo and no title) */
    sine_in(); tapes_in(); dice = seed ? seed : 1u; for (k = 0; k < 8; k++) rnd();
    M.fast = M.apart = M.pace = M.lean = 50; M.come2 = M.stay2 = 100; M.spread2 = 2; M.more = 48; M.quiet = CTL * 60; M.oct = 0; S.arc = 0; F.scat = 30000; F.idle = 40; pdice = dice | 1u; bx.mst = 700; motif_new(); move_to(0, 4200); M.title = 0; S.fade = 0; S.bf = S.tf = 4096; S.solo = 0; born = -1; logo_t = 0; S.wake = LOGO_T + CTL * 3;
}
static void box_block(i16 *out)          /* 64 frames */
{
    static i32 *const to[4] = {&S.hall, &S.rain, &S.glow, &S.drift}; static u32 n; u32 k;
    for (k = 0; k < 4; k++) { i32 d = bx.kn[k] * 256 - *to[k]; *to[k] += d / 90 ? d / 90 : d > 0 ? 1 : d < 0 ? -1 : 0; }
    S.vol = bx.mst * bx.mst / 33; S.rec = REC_VOL; sleep_goes();
    if (S.asleep > 1u) S.asleep = 0; if (S.asleep) { out_goes(); for (k = 0; k < BLK * 2; k++) out[k] = 0; if (ext_out) for (k = 0; k < BLK * 2; k++) ext_out[k] = 0; for (k = 0; k < LV_N; k++) lv[k] = 0; return; }
    if (ui.undo && ui.undo != ui_is() + 1u) ui.undo = 0;
    if (own.gone) own.gone--; if (own.tipt && !--own.tipt) own.tip = 0; { const u8 ed = ui_is() == UI_OWN; if (ed && !own.ed) own.old = M.keys, own.got = 0; own.ed = ed; } if (own.ed && M.keys) ui.vt = CTL * UI_ALL_S;
    if (usb_say) { usb_say = 0; if (ui_is() != UI_ALL) { if (usb_is == UB_KEYS) label2("A KEYBOARD", usb_who); else label(usb_is == UB_NONE ? "NOT A MIDI DEVICE" : usb_is == UB_SLOW ? "DEVICE NOT SUPPORTED" : "KEYBOARD UNPLUGGED", -1); } }
    ui.down = bx.btn != 0; S.freeze = (bx.btn & 1u && ui.hp <= B_OD) | bx.hall; if (ui.rt > 0) ui.rt--;
    pw.home = (u8)(bx.btn >> B_HOME & 1u || fx_page());
    if (ui.nav) { if (!bx.btn && !(bx.pun && fx_page()) && --ui.vt <= 0) ui.nav = 0; } else if (ui.hp) { if (!bx.btn && --ui.vt <= 0) ui.hp = 0; } else if (ui.page > UI_ALONE && --ui.vt <= 0) ui.page = UI_NOW;
    if (S.thp && !--S.thp) S.thunder = CTL * 9; sky_goes(); night_goes();
    S.fx = pw_of(pw.keys); S.fxl = pw_of(bx.lat);
    score_block(); leans(); out_goes(); snd_block(out); hold();
    if (!(n++ & 7u)) lights(lit_buttons(), bx.btn);
}
