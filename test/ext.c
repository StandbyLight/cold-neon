/* what a computer plays through the box, and what it records of it: heard, also while the band is paused; the hall, the effects and the sleep timer act on it; no louder than it may be, and no click where it starts, stops or is turned down */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static i32 in_[BLK * 2], rec_[BLK * 2]; static u32 bad; static double ph, amp = .5, hz = 440; static int on, rec_on, music;
static double e_out, e_rec, tone_c, tone_s, jump, pk, last; static u32 nn;
static void zero(void) { e_out = e_rec = tone_c = tone_s = jump = pk = 0; nn = 0; }
static void go(double s)
{
    u32 b, k, n = (u32)(s * CTL);
    for (b = 0; b < n; b++) {
        for (k = 0; k < BLK; k++) { const double v = amp * (music ? .5 * sin(ph) + .3 * sin(ph * 1.5) + .2 * sin(ph * 5.01) : sin(ph)); ph += 2 * M_PI * hz / 44118; in_[2 * k] = in_[2 * k + 1] = (i32)(v * 8388607); }
        ext_in = on ? in_ : 0; ext_out = rec_on ? rec_ : 0; box_block(o_); if (b % 28 == 0) picture();
        for (k = 0; k < BLK; k++) { const double v = o_[2 * k] / 32768., r = rec_on ? rec_[2 * k] / 8388608. : 0; e_out += v * v; e_rec += r * r; const double p = ph - 2 * M_PI * hz / 44118 * (BLK - k); tone_c += v * cos(p); tone_s += v * sin(p); if (fabs(v - last) > jump) jump = fabs(v - last); last = v; if (fabs(v) > pk) pk = fabs(v); nn++; }
    }
}
static double rms(void) { return 20 * log10(sqrt(e_out / nn) + 1e-9); } static double rrec(void) { return 20 * log10(sqrt(e_rec / nn) + 1e-9); } static double heard(void) { return 20 * log10(2 * hypot(tone_c, tone_s) / nn + 1e-9); }
static int plays(void) { u32 k; for (k = 0; k < UI_NR; k++) if (!strcmp(uw.r[k], "COMPUTER PLAYS")) return 1; return 0; }
static void ck(int ok, const char *s) { printf("  %s %s\n", ok ? "ok  " : "FAIL", s); bad += !ok; }
static void boot(void) { u32 k; web_dm_seed(77); web_boot(); bx.btn = bx.hb = 0; bx.hall = bx.lat = 0; ui.page = ui.hp = ui.nav = 0; S.pause = 0; for (k = 0; k < 4; k++) bx.kn[k] = 0; S.vol = 32767; on = 0; rec_on = 0; amp = .5; music = 0; hz = 440; ext_set(100); go(14); }
static void press_(u32 b) { box_buttons(1u << b); go(.1); box_buttons(0); go(.1); }
int main(void)
{
    char t[160]; double a, b; u32 k, fx;
    boot(); press_(B_PLAY); go(8); zero(); go(1); a = rms(); on = 1; zero(); go(3); sprintf(t, "paused, the box is quiet (%.0f dB); a computer plays: heard at %.1f dB", a, heard()); ck(a < -50 && heard() > -19 && heard() < -6, t);
    ck(plays(), "the screen says so"); b = heard();
    ext_set(50); go(1); zero(); go(2); sprintf(t, "its volume at 50: %.1f dB less", b - heard()); ck(b - heard() > 10 && b - heard() < 14, t); ext_set(0); go(1); zero(); go(1); ck(heard() < -60, "at 0: silence"); ext_set(100); go(1);
    { const u32 cc = 43; box_midi(0xB0, cc, 85); ck(ext_vol == 100, "CC 43 at 85: as it was"); box_midi(0xB0, cc, 0); ck(!ext_vol, "at 0: off"); box_midi(0xB0, cc, 127); ck(ext_vol == 150, "at 127: as loud as it goes"); ext_set(100); go(1); }
    on = 0; go(2); ck(!plays(), "it stops: the line goes");
    jump = 0; for (k = 0; k < 12; k++) { on = !on; go(.21 + .013 * k); } { const double w = amp * .8 * 2 * M_PI * hz / 44118; sprintf(t, "started and stopped twelve times: the largest step is %.4f, the tone's own %.4f", jump, w); ck(jump < w * 1.6 + .008, t); }
    boot(); press_(B_PLAY); on = 1; go(8); on = 0; go(.4); zero(); go(1); a = rms(); bx.kn[0] = 100; on = 1; go(6); on = 0; go(.4); zero(); go(1); b = rms(); sprintf(t, "the hall rings on after it: %.0f dB, without KNOB 1 %.0f", b, a); ck(b > a + 15 && b < -10, t);
    for (fx = 0; fx < P_N; fx++) {
        boot(); music = 1; hz = 2200; press_(B_PLAY); on = 1; go(4); zero(); go(3); a = heard(); { const double e0 = rms(); box_buttons(1u << B_HOME); go(.02); box_keys(1u << (fx + P_N)); go(4); zero(); go(3); b = heard(); sprintf(t, "HOME and key %u (%s) acts on it: the tone %.1f -> %.1f dB, all of it %.1f -> %.1f", fx + 13, PNAME[fx], a, b, e0, rms()); ck(fabs(a - b) > .5 || fabs(e0 - rms()) > .5, t); }
        box_keys(0); box_buttons(0);
    }
    /* as loud as it can be, and everything else up as well */
    boot(); music = 0; amp = 1; ext_set(150); for (k = 0; k < 4; k++) bx.kn[k] = 127; on = 1; box_keys(1u << 5 | 1u << 9 | 1u << 12); zero(); go(40); sprintf(t, "all of it as loud as it goes: peak %.3f", pk); ck(pk < .999, t); box_keys(0);
    /* recording */
    boot(); rec_on = 1; go(1); zero(); go(20); { const double o = rms(), r = rrec(); sprintf(t, "what a computer records: %.1f dB, heard %.1f", r, o); ck(r > -45 && r < -12, t); } S.vol = 0;
    zero(); go(10); sprintf(t, "it does not depend on the volume knob (%.1f dB)", rrec()); ck(rrec() > -45, t);
    q_put(Q_SLEEP, 1); go(330); ck(S.asleep, "the sleep timer has run out"); zero(); go(3); ck(e_rec == 0 && e_out == 0, "then it records silence");
    /* it plays while the box sleeps: it stays dark and silent, and wakes as ever */
    on = 1; zero(); go(3); ck(S.asleep && e_out == 0, "asleep, a computer that plays doesn't wake it"); box_buttons(1u << B_PLAY); go(.1); box_buttons(0); S.vol = 32767; go(8); zero(); go(2); ck(!S.asleep && e_out > 0, "touched: it is back");
    printf("a computer's sound: %u wrong\n", bad); return bad != 0;
}
