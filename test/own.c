/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* the player's own chords: every root and kind in every song. Do they come in their order and go round? do the lowest keys bring them, and does a held one stay? does anything rub, the tune's notes and the player's? does a song stay when it should? */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../web/aft_web.c"
static u32 bad, n_; static void ck(u32 ok, const char *s) { n_++; if (!ok && bad++ < 20) printf("  WRONG: %s (song %u, chord %u of %u)\n", s, M.mv, M.ch, own.n); }
static void boot(u32 s) { memset(&M, 0, sizeof M); memset(vv, 0, sizeof vv); memset(&S, 0, sizeof S); web_dm_seed(s * 7919u); web_boot(); memset(&own, 0, sizeof own); memset(&oh, 0, sizeof oh); }
static void rest(void) { u32 k; own.gone = 0; for (k = 0; k < 3; k++) score_block(); }
static i32 span(const oc_t *o) { return o->v[own_len(o) - 1] - o->v[0]; }
static void voices(void)       /* only their loudness goes on */
{
    u32 k; for (k = 0; k < NV; k++) if (vv[k].on) { voice_t *v = &vv[k]; v->age++;
        if (STRUCK(v->kind)) { v->ix = mq15(v->ix, 32750); if (v->ix < 40) v->on = 0; } else if (v->kind == DRUM) v->on = 0;
        else if (v->gate) { v->e += v->atk; if (v->e > 1 << 20) v->e = 1 << 20; } else { v->e -= v->rel; if (v->e <= 0) { v->e = 0; v->on = 0; } } }
}
int main(void)
{
    u32 r, k, m, b, rub = 0, tot = 0, steps = 0, lead = 0, lo = 200, hi = 0, wide = 0; double mins = 0;
    for (r = 0; r < 12; r++) for (k = 0; k < KINDS; k++) {        /* the chords of the list */
        u32 j, i, want = 0; const chord_t *c = &own.c[0]; own.m = 1; own_kind(0, r, k); own_make(); ck(own.rt[0] == r, "the root"); own.o[0].b = (u8)(36 + (r + 7) % 12); own_make(); if (own.kd[0] == k) ck(own.rt[0] == r, "the root, over another bass"); own_kind(0, r, k); own_make(); for (j = 0; j < 4; j++) want |= 1u << (r + KD[k].i[j]) % 12;
        ck(cmask(c) == want, "it has its own notes and no other"); ck(c->bass % 12 == r && c->bass >= 36 && c->bass < 48, "its root is in the bass"); ck(own.kd[0] == k && !strchr(own.nm[0], '/'), "it knows its name");
        for (j = 0; j < 4; j++) { ck(c->v[j] >= KEY_LO && c->v[j] <= KEY_HI, "on the keys"); if (c->v[j] < lo) lo = c->v[j]; if (c->v[j] > hi) hi = c->v[j]; for (i = 0; i < j; i++) { ck(c->v[i] != c->v[j], "four different notes"); ck(abs(c->v[i] - c->v[j]) != 1, "two of them a semitone apart"); } }
    }
    {   u32 q; boot(77); own.ed = 1; for (b = 0; b < CTL; b++) score_block(), voices();      /* by hand */
        keys_now(1); keys_now(1 | 1 << 4); ck(!own.m, "not before the keys are let go"); keys_now(1 << 4 | 1 << 7); keys_now(0); ck(own.m == 1 && own_len(&own.o[0]) == 3 && !strcmp(own.nm[0], "F") && own.sel == 1, "F, A, C: F, and on to the next place");
        keys_now(1 << 4 | 1 << 7 | 1 << 12); keys_now(0); ck(own.m == 2 && !strcmp(own.nm[1], "F/A"), "the lowest is the bass"); own.sel = 1; keys_now(1 << 10); keys_now(0); ck(own.m == 2 && !strcmp(own.nm[1], "F7/A") && own.sel == 1, "one key: its note goes in"); keys_now(1 << 10); keys_now(0); ck(!strcmp(own.nm[1], "F/A"), "and out");
        for (q = 0; q < 200000; q++) { const u32 x = (u32)rand(); u32 p, a, z; if (x & 1) own_knob(x >> 3 & 3, x & 4 ? 1 : -1); else keys_now(x & 2 ? 0 : (u32)rand() & (u32)rand() & (u32)rand() & 0x7FFFFFF); if (q % 5000 == 0) own_clear(), own_undo(); if (q % 7 == 0) own_undo(); if (q % 9 == 0) score_block(), voices();
            ck(own.m <= 8 && own.sel <= own.m && own.sel < 8 && M.ch < 8, "the cursor"); for (p = 0; p < own.m; p++) { const u32 l = own_len(&own.o[p]); ck(l > 0 && own.o[p].b >= 36 && own.o[p].b < 48, "a chord has a note and a bass"); for (a = 0; a < l; a++) { ck(own.o[p].v[a] >= KEY_LO && own.o[p].v[a] <= KEY_HI, "a note is on the keys"); for (z = 0; z < a; z++) ck(own.o[p].v[z] < own.o[p].v[a], "in their order, none twice"); } ck(strlen(own.nm[p]) < 12, "a name fits"); } }
        printf("200000 random keys and knobs\n"); }
    printf("96 chords, from note %u to %u\n", lo, hi);
    {   /* one step back, whatever it was; and a chord that was played in comes back when KNOB 4 does */
        oc_t a, o[12][8]; u8 mm[12]; u32 q, z; boot(5); own.ed = 1; keys_now(1u << 4 | 1u << 11 | 1u << 16 | 1u << 19); keys_now(0); own.sel = 0; a = own.o[0]; ck(own.kd[0] == 1, "A minor, wide");
        own_knob(3, 1); ck(own.kd[0] == 2 && !oc_same(&a, &own.o[0]), "KNOB 4: another kind"); own_knob(3, 1); own_knob(3, 1); own_knob(3, -1); own_knob(3, -1); own_knob(3, -1); ck(oc_same(&a, &own.o[0]), "and back: as it was played"); own_knob(3, -1); ck(own.kd[0] == 0, "the other way"); own_knob(3, 1); ck(oc_same(&a, &own.o[0]), "and back");
        own_knob(3, 1); own_undo(); ck(oc_same(&a, &own.o[0]), "HOME: as it was played"); own_undo(); ck(!own.m, "and once more: none"); own_undo(); ck(!own.m && own.tip == TIP_NONE, "nothing to undo");
        keys_now(1 | 2 | 4); keys_now(0); own.sel = 0; a = own.o[0]; ck(own.kd[0] == 255, "one without a name"); own_knob(3, 1); ck(own.m == 1 && own.kd[0] == 0, "to the right: major"); own_knob(3, -1); ck(own.m == 1 && oc_same(&a, &own.o[0]), "back: it is there"); own_knob(3, -1); ck(own.m == 1 && own.tip == TIP_DEL, "further: it only says so"); own_knob(3, -1); ck(own.m == 1, "turned on: still there"); rest(); own_knob(3, -1); ck(!own.m && own.tip == TIP_GONE, "and once more: it goes"); own_undo(); ck(own.m == 1 && oc_same(&a, &own.o[0]), "HOME: it is back");
        boot(6); own.ed = 1; own_on(1); own.sel = 1; for (k = 0; k < 40; k++) own_knob(3, -1), score_block(); ck(own.m == 4 && own.tip == TIP_DEL, "KNOB 4 turned fast to the left: none goes"); rest(); for (k = 0; k < 40; k++) own_knob(3, -1), score_block(); ck(own.m == 3 && own.tip == TIP_GONE, "and again: one, not all"); own_knob(3, 1); ck(own.tip == TIP_KIND && !own.gone, "to the right: what KNOB 4 does"); own_undo(); rest(); own_undo();
        own.sel = 0; own.note = ON_ALL; a = own.o[0]; for (k = 0; k < 5; k++) own_knob(2, 1); own_undo(); ck(oc_same(&a, &own.o[0]), "one knob, five clicks: one step"); own_knob(2, 1); own_knob(1, 1); own_knob(1, -1); own_knob(2, 1); own_undo(); own_undo(); ck(oc_same(&a, &own.o[0]), "with another knob between them: two");
        boot(8); own.ed = 1; keys_now(1 << 2 | 1 << 7 | 1 << 11); keys_now(0); ck(!strcmp(own.nm[0], "C/G"), "G, C, E: C/G"); own_knob(3, 1); ck(!strcmp(own.nm[1], "C"), "a new one begins on the root of the one before, not on its bass"); own.sel = 0; own_knob(3, 1); ck(!strcmp(own.nm[0], "Cm"), "C/G, KNOB 4: C minor, not G minor");
        boot(9); own.ed = 1; own_on(1); own.sel = 1; keys_now(1 << 2 | 1 << 6 | 1 << 9); keys_now(0); ck(own.m == 4 && own.sel == 1 && !strcmp(own.nm[1], "G"), "keys over a chord that is there: it is another now, and the cursor stays");
        own_on(0); ck(!own.n && own.m == 4, "off"); own.sel = 2; own_knob(0, 1); own_knob(1, 1); ck(!own.n, "to look at them does not switch them on"); own_knob(2, 1); ck(own.n == 4, "to change one does"); own_on(0); own.sel = 1; own_knob(3, 1); ck(own.n == 4, "its kind too"); own_on(0); own.sel = 1; keys_now(1 << 3); keys_now(0); ck(own.n == 4, "and a key");
        {   u32 z, y, q; boot(11); own.ed = 1; own_on(1); own.sel = 1; own_sound(1); own_sound(1); own_sound(1); ck(own.o[1].s == 2 && !own.o[0].s, "one chord has its own instrument"); own.ed = 0;      /* a chord, half a second to four, for three rounds: is it played on what it has, all four notes, and the others on theirs? */
            for (q = 0; q < 12; q++) { next_chord(q & 1 ? 500 : 3000); for (z = 0; z < CTL * 13 / 10; z++) score_block(), voices(); for (y = z = 0; z < V_LEAD; z++) y += vv[z].on && vv[z].gate && vv[z].kind == (M.ch == 1 ? PK[2].k : BD->pad); ck(y + (u32)__builtin_popcount(BD->mask ? 15u & ~(u32)BD->mask : 0) == 4 && !own.pn, "every chord on its own instrument"); for (y = z = 0; z < V_LEAD; z++) y += vv[z].on && vv[z].kind != (M.ch == 1 ? PK[2].k : BD->pad); ck(!y, "and nothing left of the one before"); }
            for (q = 0; q < 400; q++) { chord_to((u32)rand() % 4, 350); for (z = 0; z < (u32)rand() % 90; z++) score_block(), voices(); } for (z = 0; z < CTL * 2; z++) score_block(), voices(); ck(!own.pn, "however fast they come: no note is left waiting");
            own.sel = 1; own.ed = 1; own_gone(); own_make(); ck(!own.o[1].s, "deleted: its instrument goes with it"); own_clear(); own_on(1); for (z = 0; z < 4; z++) ck(!own.o[z].s, "new ones: none"); }
        {   i32 at, len; u32 nx, z, y = 0; boot(10); rest(); at = M.t; len = M.len; nx = M.nxt; s_turn(S_PADS, -1); for (z = 0; z < CTL / 2; z++) score_block(), voices(); for (z = 0; z < V_LEAD; z++) y += vv[z].on && vv[z].gate && vv[z].kind == PK[PADS - 1].k; ck(own.pad == PADS - 1 && y >= 2, "CHORD SOUND is heard right away"); ck(M.t == at + CTL / 2 && M.len == len && M.nxt == nx, "and the chord ends when it would have"); }
        boot(7); own.ed = 1; own_on(1); own.sel = 4; for (k = 1; k < 4; k++) { own.tip = 5; own_knob(k, k == 3 ? -1 : 1); ck(own.m == 4 && !own.tip, "an empty place: no word about a knob that does nothing there"); } own.sel = 1; for (k = 1; k < 4; k++) { own_knob(k, 1); ck(own.tip == (k == 3 ? TIP_KIND : 1 + own.note), "what the knob does now"); }
        boot(7); own.ed = 1; own_knob(3, 1); own_knob(3, 1); own_knob(3, -1); ck(own.m == 1 && own.kd[0] == 0 && own_len(&own.o[0]) == 4, "made by KNOB 4: major"); own_knob(3, -1); ck(own.m == 1 && own.tip == TIP_DEL, "and to the left again: only said"); rest(); own_knob(3, -1); ck(!own.m && own.tip == TIP_GONE, "once more: gone"); own_undo(); ck(own.m == 1 && own.kd[0] == 0, "HOME: it is back"); own_undo(); own_undo(); ck(!own.m, "nothing before it"); own_on(1); own_knob(3, 1); own_undo(); a = own.o[0];
        own_clear(); ck(!own.m, "all gone"); own_undo(); ck(own.m == 4 && oc_same(&a, &own.o[0]), "and back");
        for (r = 0; r < 4000; r++) { boot(r % 8 + 1); own.ed = 1; for (q = 0; q < 8; q++) { memcpy(o[q], own.o, sizeof own.o); mm[q] = own.m; do { const u32 x = (u32)rand() >> 3; own.gone = 0; oh.did = 0; own_before(); switch (x % 4) { case 0: own_knob(3, x & 16 ? 1 : -1); break; case 1: own.note = own.sel < own.m ? (u8)on_of(x / 16 % (own_len(&own.o[own.sel]) + 4u), own_len(&own.o[own.sel])) : 0; own_knob(2, x & 8 ? 1 : -1); break; case 2: keys_now(1u << x / 16 % 27 | 1u << x / 512 % 27 | 1u << x / 16384 % 27); keys_now(0); break; default: own_knob(0, 1); } for (z = own.m == mm[q], k = 0; k < own.m && z; k++) z = oc_same(&o[q][k], &own.o[k]); } while (z); }
            for (q = 8; q--;) { own_undo(); ck(own.m == mm[q], "a step back: as many as there were"); for (k = 0; k < own.m; k++) ck(oc_same(&o[q][k], &own.o[k]), "a step back: as they were"); } }
        printf("32000 steps, all of them taken back\n");
    }
    {   /* turned over: the same notes, as far apart, there and back, and round at the ends */
        u32 n, at, few = 99, many = 0, two = 0; for (r = 0; r < 12; r++) for (k = 0; k < KINDS; k++) { oc_t a; u32 q, m0; boot(1); own.ed = 1; own.m = 1; own_kind(0, r, k); own_make(); own.o[0].l = 1; a = own.o[0]; m0 = omask(&a); n = oc_turns(&a, &at); if (n < few) few = n; if (n > many) many = n; two += n; own.note = ON_TURN;
            for (q = 0; q < n; q++) { ck(omask(&own.o[0]) == m0 && own.o[0].b == a.b && own.o[0].l == 1 && own.kd[0] == k, "the same chord"); own_knob(2, 1); ck(n < 2 || q == n - 1 || !oc_same(&a, &own.o[0]), "another way"); } ck(oc_same(&a, &own.o[0]), "round, and as it was"); own_knob(2, -1); own_knob(2, 1); ck(oc_same(&a, &own.o[0]), "there and back");  { u32 z = at, y; for (q = 0; q < n; q++) { own_knob(2, 1); oc_turns(&own.o[0], &y); ck(y == z % n + 1, "the number on the screen goes up by one, and round"); z = y; } } }
        ck(few > 1, "every chord of the list can be turned over"); printf("inversions: %u to %u for a chord, %.1f on average\n", few, many, two / 96.); }
    for (m = 0; m < MOVES; m++) for (r = 0; r < 2; r++) {         /* a length for each: as long as it says beside the others, and a hand on the keys changes nothing in that */
        static const i8 L[4] = {0, -1, 1, 2}; double s[4] = {0}; u32 n[4] = {0}, was = 0, t = 0; boot(m * 3 + r + 200); move_to(m, 100); own_on(1); own.wait = 0; for (k = 0; k < 4; k++) own.o[k].l = r ? L[k] : (i8)((i32)k - 3 + (k == 3) * 4); own_make(); ck(own.tm, "it has lengths"); chord_to(0, 100);
        for (b = 0; b < (u32)CTL * 400u; b++) { if (b % (CTL * 7) == CTL) keys_now(1u << (8 + rand() % 19)); if (b % (CTL * 7) == CTL * 2) keys_now(0); score_block(); voices(); t++; if (M.ch != was) { if (!(S.dawn)) s[was] += t, n[was]++; was = M.ch; t = 0; } ck(M.mv == m, "the song stays"); }
        for (k = 1; k < 4; k++) { const double want = (double)LQ[own.o[k].l + 3] / LQ[own.o[0].l + 3], is = s[k] / n[k] / (s[0] / n[0]); if (n[0] && n[k] && (is < want * .97 || is > want * 1.03)) printf("  song %u: %.2f times, not %.2f\n", m, is, want), ck(0, "its length"); }
        if (!m) printf("lengths in song 0: %.1f %.1f %.1f %.1f s\n", s[0] / n[0] / CTL, s[1] / n[1] / CTL, s[2] / n[2] / CTL, s[3] / n[3] / CTL); }
    for (m = 0; m < MOVES; m++) for (r = 0; r < 6; r++) {         /* the band on them, a hand now and then */
        u32 was; boot(m * 6 + r + 1); move_to(m, 100); own.m = (u8)(3 + r); for (k = 0; k < 8; k++) { if (r & 1) own_kind(k, rand() % 12, rand() % KINDS); else { oc_t *o = &own.o[k]; u32 z; memset(o, 0, sizeof *o); for (z = 0; z < 2 + k % 3; z++) o->v[z] = (u8)(KEY_LO + z * 7 + rand() % 6); o->b = (u8)(36 + rand() % 12); } } if (r % 3 == 2) for (k = 0; k < 8; k++) own.o[k].l = (i8)(rand() % 8 - 3); own.sel = 0; own_on(1); ck(M.ch == 0, "it begins with the first"); was = 0;
        for (b = 0; b < (u32)CTL * 300u; b++) {
            u32 c, x = 0; if (r > 2 && b % (CTL * 23) == CTL) keys_now(1u << (8 + rand() % 19)); if (r > 2 && b % (CTL * 23) == CTL * 4) keys_now(0);
            score_block(); if (M.ch != was) { steps++; ck(M.ch == (was + 1) % own.n, "one after the other, and round"); was = M.ch; } ck(M.mv == m, "the song stays");
            c = cmask(CH()); for (k = V_LEAD; k < NV; k++) if (k != V_BASS && vv[k].on && vv[k].gate && !STRUCK(vv[k].kind) && vv[k].age > CTL) { const u32 q = 1u << (vv[k].to >> 12) % 12; if ((rubs(c) & q) && !(c & q)) x = 1; }
            rub += x; tot++; lead += vv[V_LEAD].on && vv[V_LEAD].gate; voices();
        }
        mins += 5;
    }
    for (m = 0; m < MOVES; m++) {                                /* the lowest keys */
        boot(m + 90); move_to(m, 100); own.m = 4; for (k = 0; k < 4; k++) own_kind(k, k * 5 % 12, k); own_on(1); for (b = 0; b < CTL; b++) score_block(), voices();
        for (k = 0; k < 4; k++) { const u32 to = (k * 3 + 2) % 4; keys_now(1u << to); ck(M.ch == to, "a low key brings its chord"); for (b = 0; b < (u32)CTL * 60u; b++) { score_block(); voices(); } ck(M.ch == to, "it stays while the key is held"); keys_now(0); for (b = 0; b < (u32)CTL * 3; b++) score_block(), voices(); ck(M.ch == (to + 1) % 4, "and then the next one comes"); }
        keys_now(1u << 5); for (b = 0; b < 3; b++) score_block(); ck(M.kkey[V_KEY] == 6 || M.kkey[V_KEY + 1] == 6 || M.kkey[V_KEY + 2] == 6 || M.kkey[V_KEY + 3] == 6 || M.kkey[V_KEY + 4] == 6, "a key above them plays a note"); keys_now(0);
        own_on(0); ck(CH() == &MV[M.mv].c[0], "off: the song's own chords"); for (b = 0; b < (u32)CTL * 400u; b++) score_block(), voices(); ck(M.mv != m, "and it goes on to the next song"); }
    for (m = 0; m < MOVES; m++) { boot(m + 50); move_to(m, 100); own.stay = 1; for (b = 0; b < (u32)CTL * 1200u; b++) { score_block(); voices(); if (M.mv != m) break; } ck(M.mv == m, "STAY IN THIS SONG: twenty minutes"); }
    printf("own chords: %u checks, %.0f minutes, %u chord changes; held notes that rub %.4f %% of the time; the tune sounds %.0f %% of the time: %u wrong\n", n_, mins, steps, 100. * rub / tot, 100. * lead / tot, bad); return bad != 0;
}
