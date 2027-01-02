/* somebody at it without a plan, and a list of what made an edge in the sound.  hunt SEED MINUTES */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static u32 q_; static u32 z(u32 n) { q_ ^= q_ << 13; q_ ^= q_ >> 17; q_ ^= q_ << 5; return q_ % n; }
int main(int c, char **v)
{
    static const char *const BN[14] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC", "OCT-", "OCT+"}, *const KN[7] = {"SELECT", "ALGORITHM", "PRESETS", "K1", "K2", "K3", "K4"};
    u32 b, k, btn = 0, keys = 0, seed = (u32)atoi(v[1]), n = (u32)(atof(v[2]) * 60 * CTL), last = 0, edges = 0, clip = 0; i32 h1[2] = {0}, h2[2] = {0}, pk = 0; char log[8][40]; u32 lt[8] = {0}, ln = 0; double e2 = 0; memset(log, 0, sizeof log);
    q_ = seed * 7919u + 1u; web_dm_seed(seed); web_boot(); vol_set(4, -100);                      /* (rain is made of edges: it is left out) */
#define LOG(...) do { snprintf(log[ln & 7], 40, __VA_ARGS__); lt[ln++ & 7] = b; } while (0)
    for (b = 0; b < n; b++) {
        if (b > CTL * 10 && z(260) == 0) switch (z(5)) {
            case 0: k = z(14); if (k == 10 && z(3)) break; btn ^= 1u << k; box_buttons(btn); LOG("%s %s", BN[k], btn >> k & 1 ? "down" : "up"); if (z(3)) { btn = 0; box_buttons(0); LOG("all up"); } break;
            case 1: k = z(7); { i32 d = (i32)z(17) - 8; if (d) box_knob(k, d); LOG("%s %d", KN[k], d); } break;
            default: k = z(27); keys ^= 1u << k; if (z(4) == 0) keys = 0; box_keys(keys); LOG("keys %x", keys); }
        if (S.pause && z(3000) == 0) { box_buttons(1u << B_PLAY); box_buttons(0); btn = 0; } vol_set(4, -100);
        if (ui.page == UI_CITY && 0) {}
        box_block(o_);
        for (k = 0; k < BLK * 2; k++) { i32 x = o_[k], d = x - 2 * h1[k & 1] + h2[k & 1], a = x < 0 ? -x : x; if (d < 0) d = -d; if (a > pk) pk = a; if (a > 31000) clip++; h2[k & 1] = h1[k & 1]; h1[k & 1] = x; e2 += (double)x * x;
            { static double m[2]; const double was = m[k & 1]; m[k & 1] += (d - was) / 150; if (d > 500 && d > was * 11 + 150 && b > last + CTL / 4) { u32 i; { static const char *const NO = "-"; u32 e, any = 0; for (e = P_WATER; e < P_N; e++) if (pw.e[e] > 300) any |= 1u << e; edges++; last = b; printf("[tape: %s, tone: %s%s%s%s%s] ", pw.mode ? ((const char *const []){NO, "at a speed", "backwards", "round", "warped"})[pw.mode] : NO, any >> P_WATER & 1 ? "water " : "", any >> P_RADIO & 1 ? "radio " : "", any >> P_LINE & 1 ? "line " : "", any >> P_BREATH & 1 ? "breath " : "", any >> P_HALL & 1 ? "hall" : ""); } printf("%.3f at %.1f s:", d / 32768., b / (double)CTL); for (i = 0; i < 8; i++) { u32 j = (ln + i) & 7; if (lt[j] && b - lt[j] < CTL) printf(" [%.0f ms %s]", (b - lt[j]) * 1000. / CTL, log[j]); } printf(" inst %u, %.0f times what is round it\n", M.inst, d / (was + 1)); } } }
        if (b % 35 == 0) picture();
    }
    printf("seed %u: %u edges, peak %.2f, %u frames near the top, %.1f dB\n", seed, edges, pk / 32768., clip, 10 * log10(e2 / (n * BLK * 2.) / 1073741824.)); return 0;
}
