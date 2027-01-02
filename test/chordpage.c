/* The page YOUR CHORDS, by itself (test/own.c tests the music, test/pages.c all pages, test/change.c listens for clicks).
 *   build/chordpage            1. every control, once, at every chord, with everything that KNOB 2 can pick: only what is meant to change changes, no single click deletes a chord, HOME takes back every change, nothing outside the page moves, and what the page says fits
 *                              2. what it says and when it stops saying it; what it leaves behind when it closes
 *   build/chordpage SEED       3. three minutes of somebody at it, all over MIDI channel 16 as test rigs do it: a line for every picture. test/chordpage.sh compares them with pictures that are drawn whole */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include "../web/aft_web.c"
#define own_says(h) (ownp = own, ohp = oh, own_says(h))      /* (the picture has a copy of its own, taken for each picture: here at once) */
static i16 o_[BLK * 2]; static i32 pk; static u32 bad, nr, cases;
static void go(double s) { u32 b, k, n = (u32)(s * CTL); for (b = 0; b < n; b++) { box_block(o_); for (k = 0; k < BLK * 2; k++) { const i32 a = o_[k] < 0 ? -o_[k] : o_[k]; if (a > pk) pk = a; } } }
static char at_[90]; static void ck(int ok, const char *s) { nr++; if (!ok && bad++ < 25) printf("  WRONG: %s (%s)\n", s, at_); }
static void tap(u32 b) { box_buttons(1u << b); go(.1); box_buttons(0); go(.1); }
static void open_(void) { box_buttons(1u << B_OD | 1u << B_OU); go(.12); box_buttons(0); go(.1); box_knob(0, 1); box_knob(0, 1); go(.1); }
static void start(u32 seed) { memset(&own, 0, sizeof own); memset(&oh, 0, sizeof oh); web_dm_seed(seed); web_boot(); bx.btn = bx.hb = 0; ui.nav = ui.hp = ui.page = 0; S.pause = 0; go(2); open_(); }
static void five(void)          /* a major one, one without a name, one with one note, one over another bass, one high up; two with instruments of their own, two with lengths */
{
    static const oc_t C[5] = {{{53, 57, 60, 0}, 41, 0, 2}, {{60, 61, 66, 73}, 36, 2, 0}, {{69, 0, 0, 0}, 45, 0, 0}, {{55, 60, 64, 0}, 43, -3, 5}, {{70, 74, 77, 79}, 46, 0, 0}}; u32 k; for (k = 0; k < 5; k++) own.o[k] = C[k]; own.m = 5; own.sel = own.note = 0; own_set(); go(.1); }
static u32 has_all(const char *s) { for (; *s; s++) if (!strchr(FCH, *s)) return 0; return 1; }      /* (what the lettering doesn't have is left out without a word) */
static u32 fits(void) { const char *const t = own_says(0); u32 k; for (k = 0; k < own.m; k++) if (!has_all(own.nm[k])) return 0; return t && t[0] && has_all(t) && 10 + T_S(0, 0, 1, t, 0, 0, 0) <= 231; }
static void state(u32 *w) { u32 k; for (k = 0; k < 4; k++) w[k] = (u32)bx.kn[k]; w[4] = M.inst; w[5] = (u32)M.oct; w[6] = M.mv; w[7] = own.pad | own.stay << 4 | own.off << 5; for (k = 0; k < 8; k++) w[8 + k] = ui.vol[k]; w[16] = M.more; w[17] = M.pace; w[18] = S.pause; w[19] = bx.lat; w[20] = M.spread; w[21] = M.vibr; w[22] = (u32)M.keep; w[23] = bx.hall; }
#define SW 24
static const char *const BN[14] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC", "OCT-", "OCT+"}, *const KN_[7] = {"SELECT", "ALGORITHM", "PRESETS", "KNOB 1", "KNOB 2", "KNOB 3", "KNOB 4"};
static void one(u32 what, u32 n, i32 d)          /* 0: a button, 1: a knob, 2: a key */
{
    oh_t was; u32 w0[SW], w1[SW], k, diff = 0; own_before(); was = oh.was; oh.n = 0; oh.did = 0; state(w0); const u32 sel = own.sel, note = own.note, one_note = sel < own.m && own_len(&own.o[sel]) == 1;
    if (what == 0) tap(n); else if (what == 1) box_knob(n, d), go(.1); else box_keys(1u << n), go(.1), box_keys(0), go(.1);
    diff = !oh_same(&was); state(w1); ck(fits(), "what it says doesn't fit"); ck(own.m <= 8 && own.sel <= own.m, "the cursor is nowhere");
    if (what == 0) { ck(!diff, "a button changed a chord"); if (n == B_HOME) ck(ui_is() == UI_OWN && own.tip == TIP_NONE, "HOME, nothing to undo: it says so and stays"); else ck(ui_is() == UI_OWN, "a button's tap closed the page"); }
    if (what == 1) {
        if (n < 5) ck(!diff, "this knob doesn't change a chord, not with one click");
        if (n != 2) ck(!memcmp(w0, w1, sizeof w0), "something outside the page moved"); if (n) ck(ui_is() == UI_OWN, "a knob closed the page");
        if (n == 1 && sel < was.m) ck(own.tip == TIP_SND, "ALGORITHM: it says what it is");
        if (n == 5 && sel < was.m && note != ON_LEN && note != ON_TURN && note < ON_NOTE) ck(diff, "KNOB 3 did nothing"); if (n >= 4 && sel >= was.m && !(n == 6 && d > 0)) ck(!diff, "an empty place changed");
        if (n == 6 && sel < was.m) ck(own.m == was.m, "one click deleted a chord"); if (n == 6 && sel >= was.m && d > 0) ck(own.m == was.m + 1u, "KNOB 4 on an empty place: a chord");
    }
    if (what == 2) { ck(own.m == was.m || (one_note && own.m == was.m - 1u && own.tip == TIP_GONE), "a key made or took a chord"); ck(!memcmp(w0, w1, sizeof w0), "a key moved something outside the page"); }
    if (diff && ui_is() == UI_OWN) { tap(B_HOME); ck(oh_same(&was), "HOME didn't take it back"); ck(own.tip == TIP_UNDO && ui_is() == UI_OWN, "HOME: it says so and stays"); for (k = own.m; k < 8; k++) {} }
}
static void in_child(u32 what, u32 n, i32 d) { int st = 0; const pid_t p = fork(); cases++; if (!p) { bad = 0; one(what, n, d); fflush(stdout); _exit(bad > 99 ? 99 : (int)bad); } waitpid(p, &st, 0); bad += WIFEXITED(st) ? (u32)WEXITSTATUS(st) : (printf("  WRONG: it crashed (%s)\n", at_), 1u); }
static u32 rr; static u32 luck(u32 n) { rr = rr * 1103515245u + 12345u; return (rr >> 16) % n; }
static void person(u32 seed)
{
    u32 t, n = 0, i; start(seed); rr = seed * 7919u; for (i = 36; i < 63; i++) {}
    for (t = 0; t < CTL * 180; t++) {
        static u32 up[27], bt, ks; if (bt && t >= bt) { for (i = 0; i < 12; i++) box_midi(0x9F, i, 0); bt = 0; } if (ks && t >= ks) { for (i = 0; i < 27; i++) box_midi(0x9F, 36 + i, 0); ks = 0; } (void)up;
        if (luck(CTL / 6) == 0) { const u32 w = luck(20), b = (const u8[8]){B_HOME, B_HOME, B_HOME, B_PLAY, B_SCL, B_ARP, B_EDIT, B_ENV}[luck(8)];
            if (w < 11) { const u32 k = (const u8[12]){3, 3, 4, 4, 4, 5, 5, 5, 6, 6, 1, 1}[luck(12)], m = luck(4) ? 1 : 6; const u32 d = luck(3) ? 65 : 63; for (i = 0; i < m; i++) box_midi(0xBF, 12 + k, d); }
            else if (w < 16) { const u32 m = 1 + luck(5); for (i = 0; i < m; i++) box_midi(0x9F, 36 + luck(27), 100); ks = t + CTL / 4; }
            else if (w < 19) { box_midi(0x9F, b, 100); bt = t + (luck(5) ? CTL / 10 : CTL * 7 / 10); } else if (w == 19) box_midi(0xBF, 14, 65); }
        if (ui_is() != UI_OWN && t % (CTL * 3) == 0 && !bt) { ui.nav = 0; ui.hp = 0; if (S.out) S.out = 0; nav_goes(1); while (ui_is() != UI_OWN) nav_goes(1); }
        box_block(o_); for (i = 0; i < BLK * 2; i++) { const i32 a = o_[i] < 0 ? -o_[i] : o_[i]; if (a > pk) pk = a; }
        if (own.m > 8 || own.sel > own.m || own.sel > 7 || own.note > ON_LEN) { printf("BROKEN %u\n", t); return; } for (i = 0; i < own.m; i++) { const oc_t *o = &own.o[i]; u32 k, l = own_len(o); if (!l || o->s >= PADS || o->l < -3 || o->l > 4 || o->b < 36 || o->b > 47) { printf("BROKEN CHORD %u\n", t); return; } for (k = 0; k < l; k++) if (o->v[k] < KEY_LO || o->v[k] > KEY_HI || (k && o->v[k] <= o->v[k - 1])) { printf("BROKEN NOTE %u\n", t); return; } }
        if (ui_is() == UI_OWN && !fits()) printf("TOO WIDE %s\n", own_says(0));
        if (t % 31 == 0) { u32 h = 2166136261u; pic_dt = 10u + n * 7u % 13u; picture(); for (i = 0; i < 57600; i++) h = (h ^ fb[i]) * 16777619u; if (uw.shown == UI_OWN + 1) printf("%u %u %08x\n", seed, n, h); n++; }
    }
    if (pk > 32000) printf("LOUD %d\n", pk);
}
int main(int c, char **v)
{
    u32 s, p, k, n; if (c > 1) { person((u32)atoi(v[1])); return 0; }
    start(5); five();
    for (s = 0; s < 6; s++) { const u32 P = s < 5 ? own_len(&own.o[s]) + 4u : 1u; for (p = 0; p < P; p++) {
        own.sel = (u8)s; own.note = s < 5 ? (u8)on_of(p, P - 4u) : 0; own.tip = 0; own.gone = 0; own_set(); go(.05);
        for (n = 0; n < 12; n++) { sprintf(at_, "chord %u, KNOB 2 at %u, %s tapped", s + 1, p, BN[n]); in_child(0, n, 0); }
        for (n = 0; n < 7; n++) for (k = 0; k < 2; k++) { sprintf(at_, "chord %u, KNOB 2 at %u, %s to the %s", s + 1, p, KN_[n], k ? "right" : "left"); in_child(1, n, k ? 1 : -1); }
        if (s < 5) for (n = 0; n < 27; n++) { sprintf(at_, "chord %u, KNOB 2 at %u, key %u", s + 1, p, n + 1); in_child(2, n, 0); } } }
    /* 2 */
    strcpy(at_, "what it says"); start(6); five(); own.sel = 0; box_knob(6, -1); ck(own.tip == TIP_DEL && own.m == 5, "left of major: only said"); for (k = 0; k < 30; k++) box_knob(6, -1), go(.05); ck(own.m == 5 && own.tip == TIP_DEL, "turned on without a pause: it stays"); go(.8); box_knob(6, -1); ck(own.m == 4 && own.tip == TIP_GONE, "once more after a moment: gone"); for (k = 0; k < 30; k++) box_knob(6, -1), go(.05); ck(own.m == 4, "turned on: the next one stays"); tap(B_HOME); ck(own.m == 5 && own.o[0].s == 2, "HOME: it is back, with its instrument");
    go(5); box_knob(6, -1); go(5); ck(!own.tip, "four seconds: no longer said"); box_knob(6, -1); ck(own.m == 5 && own.tip == TIP_DEL, "a click now and one much later: only said, twice");
    go(5); { const char *a; tap(B_PLAY); go(3); picture(); a = own_says(0);      /* (the picture has its own copy of what plays) */ ck(strstr(a, "BAND IS OFF") != 0, "the band is off: it says so"); tap(B_PLAY); go(3); picture(); ck(!strstr(own_says(0), "OFF"), "on again"); own.off = 1; own_make(); ck(strstr(own_says(0), "SWITCHED OFF") != 0, "switched off in the list: it says so"); own_knob(2, 1); go(5); ck(!strstr(own_says(0), "OFF"), "one changed: they are on"); }
    {   /* what a reader of the code found (12-30): each of these was wrong once */
        u32 q, z; oc_t a; strcpy(at_, "the band is on a chord that is there");
        for (q = 0; q < 3; q++) { start(20 + q); for (k = 0; k < 3; k++) { box_keys(1u << k | 1u << (k + 4) | 1u << (k + 7)); go(.1); box_keys(0); go(.1); } ck(own.m == 3 && own.sel == 3, "three played in"); own.wait = 0; chord_to(q ? 2 : 1, 300); go(.2); tap(B_HOME); ck(own.m == 2 && M.ch < 2 && M.nxt < 2, "the last one undone: it isn't played any more, and isn't the next"); }
        for (q = 0; q < 8; q++) { start(30 + q); move_to(q, 300); go(1); tap(B_PLAY); for (k = 0; k < 2; k++) box_keys(1u << k | 1u << (k + 4) | 1u << (k + 7)), go(.1), box_keys(0), go(.1); ck(own.m == 2 && M.ch < 2 && M.nxt < 2, "made while the band is off"); tap(B_PLAY); z = 0; for (k = 0; k < 60; k++) { go(.5); z |= CH()->bass < 24 || M.ch >= own.n || M.nxt >= own.n; } ck(!z, "and then on: no empty chord"); }
        start(40); for (k = 0; k < 3; k++) box_keys(1u << k | 1u << (k + 4) | 1u << (k + 7)), go(.1), box_keys(0), go(.1); own_clear(); go(.3); own_undo(); go(.1); ck(own.n == 3 && M.ch < 3 && M.nxt < 3 && CH() == &own.c[M.ch], "cleared and undone: they are heard again");
        strcpy(at_, "deleting is a step"); start(41); box_knob(6, 1); go(.1); a = own.o[0]; box_knob(6, -1); go(.8); ck(own.m == 1 && own.tip == TIP_DEL, "a new one, too, only goes when asked twice"); box_knob(6, -1); go(.1); ck(!own.m && own.tip == TIP_GONE, "then it goes"); tap(B_HOME); ck(own.m == 1 && oc_same(&a, &own.o[0]), "and HOME brings it back");
        start(42); five(); own.sel = 3; own_kind(3, 0, 4); own_set(); go(.1); for (k = 0; own.tip != TIP_DEL && k < 12; k++) box_knob(6, -1), go(.1); a = own.o[3]; go(.8); box_knob(6, -1); go(.1); ck(own.m == 4, "gone"); tap(B_HOME); ck(own.m == 5 && oc_same(&a, &own.o[3]), "back is the one that went, not what it was before");
        strcpy(at_, "keys from before"); start(43); five(); ui.nav = 0; go(.2); box_keys(7u << 9); go(.2); open_(); own_before(); { const oh_t was = oh.was; box_keys(3u << 9); go(.1); box_keys(1u << 9); go(.1); box_keys(0); go(.1); ck(ui_is() == UI_OWN && oh_same(&was), "keys that were down when the page opened change nothing"); box_keys(1u << 12); go(.1); box_keys(0); go(.1); ck(!oh_same(&was), "the next one does"); }
        strcpy(at_, "small ones"); start(44); { static const oc_t G = {{55, 67, 79, 0}, 43, 0, 0}; own.o[0] = G; own.m = 1; own.sel = own.note = 0; own_set(); for (k = 0; k < 9; k++) box_knob(5, k & 1 ? -1 : 1), box_knob(5, 1), go(.02), ck(own_len(&own.o[0]) == 3, "all of it up: no note is lost"); }
        start(45); five(); own_clear(); own_on(1); ck(own.m == 4, "four to begin with"); own_clear(); own_undo(); ck(own.m == 4, "cleared twice: the last ones come back"); own_undo(); own_undo(); ck(own.m == 5, "and then the first");
        start(46); five(); own.sel = 1; own.note = 2; own_before(); a = own.o[1]; oh.n = 0; oh.did = 0; for (k = 0; k < 6; k++) box_knob(5, 1), go(.02); ck(own.note > 2 && oh.n == 1, "one note past another: still one step"); tap(B_HOME); ck(oc_same(&a, &own.o[1]), "and back");
        start(47); five(); own.o[0].l = 4; own_set(); M.nph = 0; M.len = M.t + ms(84000); { const i32 was = M.len; q_turn(Q_PACE, 1); ck(M.len >= was, "CHORD LENGTH up: not shorter"); }
        start(48); five(); own.sel = 1; box_knob(5, 1); box_buttons(1u << B_HOME); go(.35); picture(); ck(ui.home, "HOME down: that it has to be held"); box_buttons(0); go(.1);
        start(49); five(); own.sel = 1; box_knob(5, 1); go(.1); a = own.o[1]; box_buttons(1u << B_HOME); go(.05); box_knob(1, 1); go(.05); box_buttons(0); go(.1); ck(oc_same(&a, &own.o[1]), "HOME and ALGORITHM together: nothing undone"); }
    { oh_t was; own_before(); was = oh.was; go(35); ck(ui_is() == UI_NOW, "left alone for half a minute: the city"); ck(oh_same(&was) && own.n == own.m, "and the chords are as they were"); open_(); ck(ui_is() == UI_OWN && oh_same(&was), "opened again: they are all there"); }
    for (k = 0; k < 12; k++) for (n = 0; n < KINDS; n++) { char t[14]; own_kind(0, k, n); own_make(); strcpy(t, own.nm[0]); if (strchr(t, '/')) *strchr(t, '/') = 0; ck(7 + T_S(0, 0, 0, t, 0, 0, 0) <= 49, "a name runs into the notes"); ck(own.kd[0] == n && own.rt[0] == k, "the list's own chords have their names"); }
    printf("the page YOUR CHORDS: %u cases, each control at every place; %u checks: %u wrong\n", cases, nr, bad); return bad != 0;
}
