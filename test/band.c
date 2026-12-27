/* PLAY switches the band off: quiet within seconds, the keys are their own notes and as loud as before, the arpeggio plays all its notes, the frozen chord stays away, and the band comes back */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static u32 bad, n_; static double e_; static u32 c_; static i32 last_, step_;
static void ck(int ok, const char *s) { n_++; if (!ok) bad++; printf("%s %s\n", ok ? "ok  " : "FAIL", s); }
static void go(double s) { u32 k, i; e_ = 0; c_ = 0; step_ = 0; for (k = 0; k < (u32)(s * CTL); k++) { box_block(o_); if (k % 28 == 0) picture(); for (i = 0; i < BLK; i++) { const i32 x = o_[i * 2], d = abs(x - last_); last_ = x; if (d > step_) step_ = d; e_ += (double)x * x; c_++; } } }
static double db(void) { return 10 * log10(e_ / (c_ + 1) + 1e-3) - 90.3; }
static void tap(u32 b) { box_buttons(1u << b); go(.06); box_buttons(0); go(.05); }
int main(void)
{
    char t[200]; u32 k, i, wrong = 0, in = 0; double a, b, c; web_dm_seed(77); web_boot(); go(30);
    go(6); a = db(); tap(B_PLAY); i32 st = step_; go(1.2); if (step_ > st) st = step_; ck(S.pause && st < 5000, "PLAY tapped: no click"); go(5); go(2); b = db(); sprintf(t, "the band %.0f dB, off %.0f dB", a, b); ck(a > -40 && b < -60, t);
    for (k = 0; k < 27; k++) { box_keys(1u << k); go(.12); for (i = V_KEY; i < NV; i++) if (M.kkey[i] == k + 1) { in++; if (vv[i].to >> 12 != 53 + (i32)k + 12 * M.oct || (i32)M.knote[i] != 53 + (i32)k + 12 * M.oct) wrong++; } box_keys(0); go(.05); }
    sprintf(t, "27 keys, %u sound, %u not their own note", in, wrong); ck(in == 27 && !wrong, t);
    go(8); box_keys(1u << 12); go(1.5); c = db(); { i32 pad = 0; for (k = 0; k < 8; k++) if (k == 0 || k == 2 || k == 1 || k == 6) pad += vg[k]; sprintf(t, "a key: %.0f dB, and the band stays at %d", c, pad); ck(c > -38 && pad == 0, t); } box_keys(0); go(4);
    M.spread = 3; box_keys(1u << 7); go(.02); { u32 m = 0; for (k = 0; k < CTL * 2; k++) { box_block(o_); u32 on = 0; for (i = 0; i < M.nph; i++) on += M.ph[i].on > 0; if (on > m) m = on; } sprintf(t, "ARP, 3 more notes: %u came", m); ck(m == 3, t); } box_keys(0); M.spread = 0; go(3);
    tap(B_SEQ); go(5); ck(db() > -55 && S.solo, "SEQ: the melody by itself"); { u32 ch = M.ch; tap(B_SCL); go(.2); ck(M.ch != ch || M.count == 0, "SEL: another chord for ARP"); }
    { const u32 ch = M.ch; const i32 l = M.len - M.t; go(20); ck(M.ch == ch && M.len - M.t == l, "its chord waits"); } bx.kn[1] = 90; go(6); go(3); sprintf(t, "KNOB 2 still brings rain: %.0f dB", db()); ck(db() > -60, t); bx.kn[1] = 0; go(5);
    tap(B_PLAY); st = step_; go(1.5); if (step_ > st) st = step_; go(5); go(4); sprintf(t, "PLAY: the band is back, %.0f dB", db()); ck(!S.pause && st < 5000 && db() > a - 9, t); go(60); ck(db() > -40, "and goes on");
    printf("band: %u checks, %u wrong\n", n_, bad); return bad != 0;
}
