/* the night: it gets light and dark again, and there is less of the band by then; snow, by itself and by hand; the battery: she goes home, the sign goes out, she comes back; what goes out as notes; the volumes by MIDI; the tape's page at its own pace */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned q_[4096], qn, qroom = 1, link_;
static int out_(unsigned p) { if (!qroom) return 0; q_[qn++ & 4095] = p; return 1; }
#define MIDI_OUT(p) out_(p)
#define MIDI_LINK() link_
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static u32 bad; static double sum; static u32 sn, ons; static i32 step_, last_, pk;
static void go(double s) { u32 b, k, n = (u32)(s * CTL); sum = 0; sn = 0; for (b = 0; b < n; b++) { box_block(o_); for (k = 0; k < BLK; k++) { i32 v = o_[k * 2], d = v - last_; last_ = v; if (d < 0) d = -d; if (d > step_) step_ = d; if (v < 0) v = -v; if (v > pk) pk = v; sum += (double)v * v; sn++; } if (b % 28 == 0) picture(); } }
static double rms(void) { return __builtin_sqrt(sum / (sn + 1)); }
static void ck(int ok, const char *s) { if (!ok) printf("  FAIL %s\n", s); bad += !ok; }
static u32 lum(void) { u32 k, s = 0; for (k = 0; k < 57600; k++) { u16 v = (u16)(fb[k] >> 8 | fb[k] << 8); s += (v >> 11) + (v >> 6 & 31) + (v & 31); } return s / 576; }
static u8 dn[16][128]; static u32 ups, twice, wrong_;
static void take(void) { static u32 r; for (; r != qn; r++) { u32 p = q_[r & 4095], st = p >> 8 & 255, a = p >> 16 & 127, v = p >> 24, c = st & 15; if ((p & 15) != st >> 4 || (st >> 4 != 8 && st >> 4 != 9) || c > 4 || v > 127 || (p & 0x800000)) wrong_++; if (st >> 4 == 9) { ons++; dn[c][a]++; if (!v) wrong_++; } else { if (!dn[c][a]) ups++; else dn[c][a]--; } } }
static u32 down(void) { u32 c, a, n = 0; for (c = 0; c < 16; c++) for (a = 0; a < 128; a++) n += dn[c][a]; return n; }
static double en; static u32 enn;      /* how loud all of it was: one minute may be the one where the band closes down, or opens */
static void notes(double s) { u32 b, j, n = (u32)(s * CTL); for (b = 0; b < n; b++) { box_block(o_); take(); for (j = 0; j < BLK * 2; j++) en += o_[j] * (double)o_[j]; enn += BLK * 2; } }
int main(void)
{
    double dark, light, thick, thin; u32 a, b, k, i; static const i32 AT[7] = {0, 3500, 5700, 7900, 9000, 9600, 10190}; i32 dw[7];
    web_dm_seed(5); web_boot(); S.snat = 0; go(20); a = lum();
    for (i = 0; i < 7; i++) { M.age = AT[i] * CTL; go(.2); S.snat = 0; S.dawn = 0; { u32 n; for (n = 0; n < 33000; n++) { night_goes(); M.age = AT[i] * CTL; } } dw[i] = S.dawn; }
    printf("  the sky at 2:11, 3:09, 3:46, 4:22, 4:41, 4:51, 5:00: %d %d %d %d %d %d %d of 32767\n", dw[0], dw[1], dw[2], dw[3], dw[4], dw[5], dw[6]); ck(!dw[0] && !dw[1] && dw[2] > 14000 && dw[2] < 18000 && dw[3] == 32767 && dw[4] > 32000 && dw[5] < dw[4] && dw[5] > 8000 && dw[6] < 500, "the way the night goes");
    { char t[20]; M.age = NIGHT_ - 3; ck(minute_(M.age) == 300, "5:00"); M.age = NIGHT_ + 5; ck(minute_(M.age) == 131, "and 2:11"); (void)t; M.age = 60 * CTL; }
    /* as much of the band */
    for (i = 0; i < 2; i++) { u32 n = 0, t; web_dm_seed(9); web_boot(); go(5); S.snat = 0; if (i) S.early = CTL * 4000, S.dawn = 32767; mid_want = 1; notes(1); ons = 0; en = enn = 0; for (t = 0; t < 10; t++) notes(60); n = ons; { const double l_ = __builtin_sqrt(en / enn); if (i) light = l_; else dark = l_; } mid_want = 0; notes(.1); if (i) thin = n; else thick = n; go(60); if (i) b = lum(); }
    printf("  ten minutes: %.0f notes at night, %.0f at dawn; as loud as %.0f and %.0f; the picture %u and %u\n", thick, thin, dark, light, a, b); ck(thin < thick * .62 && thin > thick * .15, "there is less of the band at dawn, but there is a band"); ck(light > dark * .3 && light < dark * 1.15, "not louder, nor gone"); ck(b > a * 1.12, "it is lighter");
    ck(!wrong_ && !ups && !down(), "every note that goes out is let go, and none twice");
    /* by hand */
    web_dm_seed(3); web_boot(); S.early = S.dawn = 0; go(12); S.snat = 0; box_buttons(1u << B_GLO); go(.6); for (i = 0; i < 5; i++) box_knob(0, 1); ck(S.sky == 5, "DAWN is on the list"); box_buttons(0); go(.1); ck(S.early > 0, "GLO: dawn"); go(60); ck(S.dawn == 32767, "it takes less than a minute"); box_buttons(1u << B_GLO); go(.1); box_buttons(0); go(60); ck(!S.dawn && !S.early, "GLO again: it is night");
    S.sky = 4; bx.kn[1] = 60; go(5); go(8); dark = rms(); step_ = 0; box_buttons(1u << B_GLO); go(.1); box_buttons(0); go(110); ck(S.snw == 256 && S.lie == 256, "GLO: snow, and it lies"); ck(step_ < 9000, "no click"); go(8); light = rms(); printf("  KNOB 2 at 60: %.0f with rain, %.0f when it snows\n", dark, light); go(260); ck(!S.snow && !S.snw && !S.lie, "it stops by itself, and melts"); bx.kn[1] = 0; go(5);
    for (i = a = 0; i < 40; i++) { S.snat = 0; dice = dice * 69069u + 7u; M.age = NIGHT_ - 64; { u32 n; for (n = 0; n < 200; n++) { night_goes(); M.age++; } } a += S.snat != 0; if (S.snat) ck(S.snat >= 25 && S.snat < 145, "when"); } printf("  forty nights: it snows in %u\n", a); ck(a > 8 && a < 32, "one night in two"); S.snat = 30; M.age = 30 * 60 * CTL - 100; go(1); ck(S.snow > 0 && !S.snat, "by itself"); S.snow = S.snw = S.lie = 0;
    /* the battery */
    bat_ = 40; go(2); ck(!S.bye, "40 %: all as it is"); bat_ = 8; go(40); ck(S.bye == 1 && gone_ && !npts + 1, "8 %: she has gone home"); { u32 h = 0; for (k = 0; k < 225; k++) h |= her_[k]; go(1); for (h = k = 0; k < 225; k++) h |= her_[k]; ck(!h, "nothing of her is left"); } bat_ = 10; go(1); ck(S.bye == 1, "10 %: she doesn't come and go"); S.sky = 3; box_buttons(1u << B_GLO); go(.1); box_buttons(0); go(30); ck(gone_, "nobody to bend down"); bat_ = 3; go(1); ck(S.bye == 2 && sign_out() == SG_B, "3 %: the sign goes out"); bat_ = 5; go(1); ck(S.bye == 2, "it doesn't flicker"); bat_ = 101; go(40); ck(!S.bye && !gone_ && wk.x > -60 * 256, "plugged in: she is back"); bat_ = -1; go(1); ck(!S.bye, "nobody knows");
    /* notes out */
    web_dm_seed(4); web_boot(); go(10); memset(dn, 0, sizeof dn); ups = wrong_ = 0; mid_want = 0; notes(5); ck(!down(), "nothing goes out until it is asked for"); box_buttons(1u << B_OD); go(.6); box_buttons(1u << B_OD | 1u << B_SCL); go(.1); box_buttons(0); ck(mid_want, "OCT and SEL"); ck(M.oct == 0, "and no octave"); ons = 0; notes(60); ck(ons > 10 && down(), "it plays"); { u32 c; for (c = 0; c < 4; c++) { u32 x = 0; for (k = 0; k < qn && k < 4096; k++) x += (q_[k] >> 8 & 0xFF) == (0x90 | c); if (c != 3) ck(x > 0, "chords, tune, bass"); } }
    S.pause = 1; notes(.1); ck(!down(), "the band off lets everything go"); S.pause = 0; notes(2); ck(down(), "PLAY"); S.sl = 5; S.slT = CTL * 300; notes(1); ck(S.asleep && !down(), "asleep: nothing hangs"); box_keys(1); box_keys(0); notes(20); ck(down(), "awake");
    qroom = 0; notes(10); qroom = 1; notes(1); { u32 c, n = 0; for (c = 0; c < NV; c++) n += outn[c] != 0; ck(down() == n && !ups, "a queue that was full: what it says is what is"); }
    link_++; memset(dn, 0, sizeof dn); notes(20); ck(down() && !ups, "another cable: from the beginning");
    for (k = 0; k < NV && !outn[k]; k++) {} a = M.keys; box_midi(0x90 | out_ch(k), outn[k] - 1u, 90); ck(M.keys == a, "its own note comes back: not played"); box_midi(0x90 | 9, 60, 90); ck(M.keys, "somebody else's is"); notes(.5); { u32 n = 0; for (k = 0; k < 128; k++) n += dn[4][k]; ck(!n, "and doesn't go out again"); } box_midi(0x89, 60, 0); notes(1);
    box_keys(1u << 12); notes(.3); { u32 n = 0; for (k = 0; k < 128; k++) n += dn[4][k]; ck(n, "a key on the box does"); } box_keys(0); notes(8); box_buttons(1u << B_OD); notes(.6); box_buttons(1u << B_OD | 1u << B_SCL); notes(.1); box_buttons(0); notes(.1); ck(!mid_want && !down(), "OCT and SEL again: all let go"); ck(!wrong_ && !ups, "every one of them a proper note");
    /* the volumes */
    for (i = 0; i < 8; i++) { box_midi(0xB0, 35 + i, 0); ck(ui.vol[i] == -100, "CC 35..42: off"); box_midi(0xB0, 35 + i, 127); ck(ui.vol[i] == 50, "all the way"); box_midi(0xB0, 35 + i, 85); ck(ui.vol[i] == 0, "85: as it is mixed"); }
    printf("the night: %u wrong\n", bad); return bad != 0;
}
