/* YOUR CHORDS, a picture of every state it can be in, to look at: build/look/NN-name.ppm (test/chordpage.c checks what can be checked without eyes) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static u32 nr;
static void go(double s) { u32 b, n = (u32)(s * CTL); for (b = 0; b < n; b++) { box_block(o_); if (b % 28 == 0) picture(); } }
static void shot(const char *name) { char f[80]; FILE *o; int i; sprintf(f, "build/look/%02u-%s.ppm", nr++, name); o = fopen(f, "wb"); fprintf(o, "P6 240 240 255\n"); for (i = 0; i < 57600; i++) { u16 v = (u16)(fb[i] >> 8 | fb[i] << 8); unsigned char c[3] = {(unsigned char)((v >> 11) * 255 / 31), (unsigned char)((v >> 5 & 63) * 255 / 63), (unsigned char)((v & 31) * 255 / 31)}; fwrite(c, 1, 3, o); } fclose(o); }
static void tap(u32 b) { box_buttons(1u << b); go(.1); box_buttons(0); go(.15); }
static void clicks(u32 r, i32 n) { i32 k; for (k = n < 0 ? -n : n; k--;) box_knob(r, n < 0 ? -1 : 1), go(.02); }      /* (the page counts a call as one click) */
static void keys(u32 m) { box_keys(m); go(.25); box_keys(0); go(.25); }
static void open_(void) { box_buttons(1u << B_OD | 1u << B_OU); go(.15); box_buttons(0); go(.3); clicks(0, 1); go(.1); clicks(0, 1); go(.3); }
static void full(void) { static const u32 K[8] = {1 | 1 << 4 | 1 << 7, 1 << 5 | 1 << 9 | 1 << 12 | 1 << 16, 1 << 7 | 1 << 11 | 1 << 14, 1 << 9 | 1 << 12 | 1 << 16 | 1 << 19, 1 << 2 | 1 << 3 | 1 << 11, 1 << 4 | 1 << 7 | 1 << 11 | 1 << 14, 1 << 20 | 1 << 24, 1 << 8 | 1 << 12 | 1 << 15 | 1 << 19}; u32 i; for (i = 0; i < 8; i++) keys(K[i]); }
static void pick(u32 w) { static const u32 W[9] = {ON_ALL, 1, 2, 3, 4, ON_TURN, ON_LEN, ON_LEN, ON_LEN}; u32 k; for (k = 0; k < 12 && own.note != W[w > 8 ? 8 : w]; k++) clicks(4, 1); if (w == 7) clicks(4, 1); go(.2); }
int main(void)
{
    u32 k; mkdir("build/look", 0755); web_dm_seed(77); web_boot(); go(12); open_(); if (ui_is() != UI_OWN) return 1;
    shot("empty"); box_buttons(1u << B_HOME); go(.3); shot("empty-home-down"); box_buttons(0); go(.2); shot("empty-home-tapped"); go(5);
    box_keys(1 | 1 << 4 | 1 << 7); go(.3); shot("three-keys-down"); box_keys(0); go(.3); shot("one-chord-let-go"); go(5); shot("one-chord-new-place"); clicks(6, 1); go(.2); shot("knob4-new"); own_clear(); go(.1); full(); shot("eight-just-in"); go(5); shot("eight");
    clicks(3, -9); go(.2); shot("knob1-first"); for (k = 0; k < 8; k++) { static const char *const W[8] = {"all", "bass", "note1", "note2", "note3", "invert", "length", "past-end"}; char t[30]; pick(k); sprintf(t, "pick-%s", W[k]); shot(t); }
    pick(9); clicks(5, 2); go(.2); shot("length-2"); clicks(3, 1); go(.1); clicks(5, -3); go(.2); shot("length-quarter"); clicks(3, 3); go(.1); clicks(5, 4); go(.2); go(5); shot("lengths");
    for (k = 0; k < 5; k++) { clicks(3, -9); go(.05); clicks(3, (i32)k); go(.1); clicks(1, 1); go(.1); if (!k) shot("sound-first-click"); { u32 j; for (j = 0; j <= k; j++) clicks(1, 1), go(.05); } go(.2); if (k == 1) shot("sound-changed"); }
    go(5); shot("dots"); clicks(3, -3); go(.2); shot("arrive-at-one-with-sound"); own.pad = 4; clicks(3, 4); go(.1); clicks(1, 1); go(.2); shot("sound-like-the-others"); own.pad = 0; go(5);
    clicks(6, -1); go(.2); shot("knob4-to-major"); clicks(3, -9); go(.1); clicks(6, -1); go(.2); shot("knob4-left-of-major"); go(5); tap(B_HOME); shot("undone"); go(5); box_buttons(1u << B_HOME); go(.3); shot("home-down"); box_buttons(0); go(5);
    clicks(2, 1); go(.4); shot("presets-turned"); go(4); tap(B_PLAY); shot("play-tapped"); go(4); shot("band-off"); tap(B_PLAY); go(4); tap(B_OU); shot("oct-tapped"); go(4); tap(B_OD); go(4); box_buttons(1u << B_ENV); go(.6); shot("env-held"); box_buttons(0); go(.4);
    own.off = 1; own_make(); go(.2); if (ui_is() != UI_OWN) { ui.nav = 0; open_(); } shot("switched-off-in-list"); own.off = 0; own_make();
    for (k = 0; k < own.m; k++) { static const oc_t L = {{61, 65, 68, 72}, 49, 0, 0}; own.o[k] = L; own.o[k].s = 2; own.o[k].l = (i8)((i32)k % 8 - 3); } own_make(); go(.2); shot("widest-names"); for (k = 0; k < own.m; k++) { own.o[k].v[0] = (u8)(60 + k); own.o[k].v[1] = (u8)(61 + k); own.o[k].v[2] = (u8)(62 + k); own.o[k].v[3] = (u8)(63 + k); own.o[k].b = 49; } own_make(); go(.2); shot("clusters");
    box_buttons(1u << B_GLO); go(.6); box_buttons(0); go(.1); if (ui_is() != UI_OWN) { ui.nav = 0; ui.hp = 0; open_(); } shot("event-behind");
    { u32 i; ui.nav = NAV_N; for (i = 0; i < MN_N; i++) { u32 q = MN[i].q; if (q == S_PADS || q == S_OWN || q == S_OCLR || q == S_STAY) { ui.at = (u8)i; go(.3); shot(MN[i].n); } } for (i = 0; i < MN_N; i++) if (MN[i].q == S_OCLR) { ui.at = (u8)i; clicks(3, 1); go(.3); shot("cleared"); } }
    printf("%u pictures\n", nr); return 0;
}
