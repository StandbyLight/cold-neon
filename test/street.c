// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Standby Light
/* the street by itself for two hours: how often a car and the train pass, how loud they are against the rest of it, how they begin and end; and that nothing is left of them when STREET is all the way down */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../web/aft_web.c"
static u32 bad; static void ck(int ok, const char *s) { if (!ok) printf("  FAIL %s\n", s); bad += !ok; }
int main(int c, char **v)
{
    const u32 seed = c > 1 ? (u32)atoi(v[1]) : 1; i16 o[BLK * 2]; u32 b, k, n[3] = {0, 0, 0}, was = 0, last = 0; i32 pl = 0, pr = 0, z; double e[3] = {0, 0, 0}, w = 0, top[3] = {0, 0, 0}, st[2] = {0, 0}; u32 en[3] = {0, 0, 0}, near_ = 1 << 30, far = 0;
    web_dm_seed(seed); web_boot(); for (b = 0; b < CTL * 4; b++) box_block(o); S.town = S.townt = 0;
    for (b = 0; b < CTL * 7200; b++) {
        for (z = 0; z < 8; z++) if (z != 5) vol_set(z, -100); S.fly = 0; S.snow = S.snat = 0; box_block(o); S.townt = 0;
        if (by.on && !was) { if (n[1] + n[2]) { if (b - last < near_) near_ = b - last; if (b - last > far) far = b - last; } last = b; n[by.on]++; }
        for (k = 0; k < BLK; k++) { const i32 l = o[k * 2], r = o[k * 2 + 1], d = abs(l - pl) > abs(r - pr) ? abs(l - pl) : abs(r - pr); if (b > CTL * 8 && d > st[by.on != was]) st[by.on != was] = d; pl = l; pr = r; w += l * (double)l + r * (double)r; }
        if (b % CTL == CTL - 1) { w = sqrt(w / (CTL * BLK * 2.)); if (b > CTL * 8) { e[was] += w * w; en[was]++; if (w > top[was]) top[was] = w; } w = 0; } was = by.on;
    }
    printf("  two hours: %u cars, %u trains, %.0f to %.0f s apart; loudest second against the street's usual: car %.1f dB, train %.1f dB; largest step %.0f, where they begin and end %.0f\n", n[1], n[2], near_ / (double)CTL, far / (double)CTL, 20 * log10(top[1] / sqrt(e[0] / en[0])), 20 * log10(top[2] / sqrt(e[0] / en[0])), st[0], st[1]);
    ck(n[1] >= 10 && n[2] >= 5, "both pass"); ck(near_ >= CTL * 85 && far <= CTL * 280, "minutes apart"); ck(st[1] <= st[0], "no click"); { const double a = 20 * log10(top[1] / sqrt(e[0] / en[0])), t = 20 * log10(top[2] / sqrt(e[0] / en[0])); ck(a > 3 && a < 11 && t > 5 && t < 14, "heard, and not in front"); }
    ui.vol[5] = -100; for (b = 0; b < CTL * 5; b++) { box_block(o); for (z = 0; z < 8; z++) if (z != 5) vol_set(z, -100); } by.on = 0; by.wait = 1; for (k = b = 0; b < CTL * 9; b++) { for (z = 0; z < 8; z++) vol_set(z, -100); box_block(o); if (b > CTL * 7) for (z = 0; z < BLK * 2; z++) if (abs(o[z]) > k) k = abs(o[z]); } printf("  street off: %u of 32767 left\n", k); ck(k < 40, "silent when it is turned down");
    printf("street: %u wrong\n", bad); return bad != 0;
}
