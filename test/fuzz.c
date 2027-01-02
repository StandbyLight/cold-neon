/* everything at once and in no order, then hands off: does it get too loud, does anything stay on?  fuzz MODE SEED ROUNDS */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
typedef unsigned int zu; static int zz_out(zu p);
#define MIDI_OUT(p) zz_out(p)
#define MIDI_LINK() 1u
static unsigned amiss; static int amiss_at;
#define AMISS amiss++, amiss_at = __LINE__;
#include "../web/aft_web.c"
#define JACK_N 128u
static zu jst, jneed, jgot, jd0;
static void jack(zu b) { if (b >= 0xF8u) return; if (b & 0x80u) { jst = b < 0xF0u ? b : 0; jneed = (b & 0xE0u) == 0xC0u ? 1 : 2; jgot = 0; return; } if (!jst) return; if (jneed == 2 && !jgot) { jd0 = b; jgot = 1; return; } if (jneed == 2) box_midi(jst, jd0, b); else box_midi(jst, b, 0); jgot = 0; }
#define Q 4096
static zu q_[Q], qt[Q], qw, qr, now_, sent; static int zz_out(zu p) { q_[qw % Q] = p; qt[qw % Q] = now_; qw++; sent++; return 1; }
static i16 o_[BLK * 2]; static i32 in_[BLK * 2], rec_[BLK * 2], ring[8192 * 2]; static zu rw; static int snd, mloop; static double sgain;
static double h1, x1, e1, e2, pk, worst, w10; static zu c1, c2, bad; static char log_[64][80]; static zu nl;
static zu z_ = 1; static zu R(zu n) { z_ ^= z_ << 13; z_ ^= z_ >> 17; z_ ^= z_ << 5; return z_ % n; }
static void note_(const char *f, zu a, zu b, zu c) { snprintf(log_[nl++ % 64], 80, f, a, b, c); }
static void go(double s)
{
    zu b, k, n = (zu)(s * CTL);
    for (b = 0; b < n; b++) {
        if (mloop) while (qr != qw && now_ - qt[qr % Q] > 12) { const zu p = q_[qr++ % Q]; zu st = p >> 8 & 255u; if (mloop == 2) st &= 0xF0u; if (mloop == 3) st = (st & 0xF0u) | 9u; box_midi(st, p >> 16 & 127u, p >> 24); } else qr = qw;
        if (snd) for (k = 0; k < BLK; k++) { const zu r = (rw + k + 8192 - 900) % 8192; if (snd == 1) { in_[k * 2] = ring[r * 2] * sgain; in_[k * 2 + 1] = ring[r * 2 + 1] * sgain; } else in_[k * 2] = in_[k * 2 + 1] = (i32)((sin((rw + k) * .031) * .6 + (R(2000) / 1000. - 1) * .3) * 8388607 * sgain); }
        ext_in = snd ? in_ : 0; ext_out = rec_; bx.mst = 1000; box_block(o_); if (now_ % 28 == 0) picture(); now_++;
        for (k = 0; k < BLK; k++) { double y, x = (o_[k * 2] + o_[k * 2 + 1]) / 65536.; ring[((rw + k) % 8192) * 2] = rec_[k * 2]; ring[((rw + k) % 8192) * 2 + 1] = rec_[k * 2 + 1]; h1 = .98 * (h1 + x - x1); x1 = x; y = h1; e1 += y * y; e2 += y * y; if (fabs(x) > pk) pk = fabs(x); c1++; c2++;
            if (c1 == 44118) { const double l = 10 * log10(e1 / c1 + 1e-9); if (l > worst) worst = l; e1 = c1 = 0; } if (c2 == 4412) { const double l = 10 * log10(e2 / c2 + 1e-9); if (l > w10) w10 = l; e2 = c2 = 0; } }
        rw = (rw + BLK) % 8192;
    }
}
static void state(void) { printf("      volumes chords %d tune %d bass %d keys %d rain %d city %d bells %d traffic %d; own %d %d %d %d %d %d %d %d %d %d %d; pause %d sound %d arp %d come %d stay %d pace %d; voices", vgt[0], vgt[1], vgt[2], vgt[3], vgt[4], vgt[5], vgt[6], vgt[7], 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, S.pause, M.inst, M.spread, M.come, M.stay, M.pace); for (zu k = 0; k < NV + NG; k++) if (vv[k].on) printf(" %u:k%u,n%d,l%d", k, vv[k].kind, vv[k].to >> 12, vv[k].lev); printf("; levels"); for (zu k = 0; k < 8; k++) printf(" %u", S.lev[k]); printf("\n"); }
static void act(int mode)
{
    static zu bt, ky; zu a = R(100), k; if (mode == 1) a = a % 60; if (mode == 2) a = 60 + a % 30; if (mode == 3) a = 90 + a % 6;
    if (a < 18) { if (R(3)) { k = R(14); bt ^= 1u << k; } else bt = 0; if ((bt >> B_OD & 3u) == 3u && !R(3)) bt &= ~(3u << B_OD); note_("buttons %x", bt, 0, 0); box_buttons(bt); }
    else if (a < 42) { ky = R(4) ? ky ^ 1u << R(27) : R(2) ? 0 : 1u << R(27) | 1u << R(27) | 1u << R(27); note_("keys %x", ky, 0, 0); box_keys(ky); }
    else if (a < 58) { k = R(7); const int n = (int)R(17) - 8; note_("knob %u by %d", k, (zu)n, 0); box_knob(k, n); }
    else if (a < 60) { for (k = 0; k < 20; k++) bx.prs[k] = R(3) ? 0 : R(128); note_("pressure", 0, 0, 0); }
    else if (a < 75) { const zu st = (R(3) ? 0x90u : 0x80u) | R(16), n = R(128), v = R(128); if ((st & 15u) == 15u && (n == 14 || n == 15) && R(2)) return; note_("midi %x %u %u", st, n, v); box_midi(st, n, v); }
    else if (a < 86) { static const zu C[] = {1, 7, 11, 64, 120, 123, 12, 13, 14, 15, 16, 17, 18}; const zu st = 0xB0u | R(16), n = R(4) ? 20 + R(26) : R(2) ? 102 + R(12) : C[R(13)], v = R(128); note_("midi %x %u %u", st, n, v); box_midi(st, n, v); }
    else if (a < 90) { const zu st = (R(2) ? 0xD0u : R(2) ? 0xA0u : R(2) ? 0xE0u : 0xC0u) | R(16), n = R(128), v = R(128); note_("midi %x %u %u", st, n, v); box_midi(st, n, v); }
    else if (a < 96) { const zu n = 1 + R(40); note_("noise at the jack, %u bytes", n, 0, 0); for (k = 0; k < n; k++) jack(R(256)); }
    else if (a < 97) { mid_want ^= 1; note_("midi out %u", mid_want, 0, 0); }
    else if (a < 98) { mloop = R(4); note_("midi loop %u", mloop, 0, 0); }
    else if (a < 99) { snd = R(3); sgain = R(3) ? 1 : .3; note_("sound over usb %u, gain x10 %u", snd, (zu)(sgain * 10), 0); }
    else { note_("cable out", 0, 0, 0); snd = mloop = 0; box_midi(0xB0, 123, 0); }
}
int main(int c, char **v)
{
    const int mode = atoi(v[1]), rounds = atoi(v[3]); int r; zu k; static double tw = -90, tp, t10 = -90; double qmax = -90, qmin = 0; (void)c;
    z_ = atoi(v[2]) * 2654435761u | 1u; web_dm_seed(atoi(v[2])); web_boot(); go(14);
    for (r = 0; r < rounds; r++) {
        nl = 0; worst = w10 = -90; pk = 0; e1 = e2 = c1 = c2 = 0; if (mode == 4) snd = 1, sgain = 1; if (mode == 5) mid_want = 1, mloop = 1 + r % 3;
        for (k = 0; k < 220; k++) { act(mode == 4 || mode == 5 ? 1 : mode); go(R(4) ? R(300) / 1000. : R(20) / 1000.); }
        if (worst > tw) tw = worst; if (w10 > t10) t10 = w10; if (pk > tp) tp = pk;
        if (worst > -9 || pk >= .999) { bad++; printf("LOUD mode %d seed %s round %d: second %.1f dB, tenth %.1f, peak %.3f; sound loop %d, midi loop %d; knobs %d %d %d %d, effects %x frozen %d\n", mode, v[2], r, worst, w10, pk, snd, mloop, bx.kn[0], bx.kn[1], bx.kn[2], bx.kn[3], pw.keys, bx.hall); state(); if (bad < 3) for (k = nl > 12 ? nl - 12 : 0; k < nl; k++) printf("      %s\n", log_[k % 64]); }
        /* hands off, as somebody would who has had enough: all let go, HOME, and what the menu's reset does for the knobs */
        snd = mloop = 0; mid_want = 0; jst = 0; box_buttons(0); act(0) ; box_buttons(0); box_keys(0); for (k = 0; k < 20; k++) bx.prs[k] = 0; for (k = 0; k < 128; k++) for (zu ch = 0; ch < 16; ch++) box_midi(0x80u | ch, k, 0); snd = mloop = 0; mid_want = 0;
        if (S.asleep) sleep_ends(); ui.nav = ui.hp = ui.page = 0; fx_none(); for (k = 0; k < 4; k++) bx.kn[k] = 0; if (S.pause) band_off(0); go(16);
        for (k = V_KEY; k < NV; k++) if (vv[k].on && vv[k].gate && !vv[k].mine) { static zu once; if (once++ < 6) printf("STUCK? mode %d seed %s round %d: voice %u kind %u note %d still held; M.keys %x bx.keys %x midi %x mk %x mp %x lat %x\n", mode, v[2], r, k, vv[k].kind, vv[k].to >> 12, M.keys, bx.keys, bx.midi, bx.mk, bx.mp, bx.lat); bad++; break; }
        if (bx.midi | bx.mk | bx.keys | bx.pun) { static zu o2; if (o2++ < 6) printf("HELD mode %d seed %s round %d: keys %x midi %x mk %x mp %x pun %x\n", mode, v[2], r, bx.keys, bx.midi, bx.mk, bx.mp, bx.pun); bad++; box_midi(0xB0, 123, 0); }
        worst = -90; e1 = c1 = 0; pk = 0; go(12); if (worst > qmax) qmax = worst; if (worst < qmin) qmin = worst; if (worst > -13) { bad++; printf("STILL LOUD mode %d seed %s round %d: %.1f dB after 16 s\n", mode, v[2], r, worst); state(); }
    }
    printf("mode %d seed %-3s %4d rounds: loudest second %6.1f dB, tenth of a second %6.1f, peak %.3f; after letting go %.1f to %.1f; %u to look at\n", mode, v[2], rounds, tw, t10, tp, qmin, qmax, bad); if (amiss) printf("HELD: a bound was touched %u times with nothing wrong, src/snd.c:%d\n", amiss, amiss_at); return 0;
}
