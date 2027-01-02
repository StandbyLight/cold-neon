/* the same night twice, one control changed: controls SEED out.raw ref.fb [t:what:arg,..]  (ref.fb is written when the script is missing or starts with "=")
 * The score has its own dice here, so what differs is what the control did, not other luck.
 * what: n (knob * 1000 + value) e (role * 100 + 50 + clicks) b (button mask, let go 60 ms later) h (button mask, held) k (keys, hex) v (only these volumes, a mask) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../web/aft_web.c"
static u32 sr_ = 77, nr_;
#define DICE(x) do { nr_ = dice; dice = sr_; x; sr_ = dice; dice = nr_; } while (0)
int main(int c, char **v)
{
    static u16 ref[240 * 240]; static i32 *const to[4] = {&S.hall, &S.rain, &S.glow, &S.drift};
    char *s = c > 4 ? strdup(v[4]) : strdup("="), *p; int w = *s == '=', nd = 0; FILE *o = fopen(v[2], "wb"), *f = fopen(v[3], w ? "wb" : "rb"); u32 b, k, rel = 0; double df = 0, mx = 0;
    if (w) s++;
    p = strtok(s, ",");
    web_dm_seed((u32)atoi(v[1])); web_boot(); sr_ += (u32)atoi(v[1]) * 7919u;
    for (b = 0; b < CTL * 80; b++) {
        double t = b / (double)CTL;
        if (rel && b >= rel) { DICE(web_buttons(0)); rel = 0; }
        while (p && atof(p) <= t && !rel) {
            char *a = strchr(p, ':') + 1, *q = strchr(a, ':') + 1; int z = atoi(q);
            if (*a == 'n') { bx.kn[z / 1000 - 1] = z % 1000; label("KNOB", z % 1000); }
            if (*a == 'e') DICE(web_enc((u32)(z / 100), z % 100 - 50));
            if (*a == 'v') { for (k = 0; k < 8; k++) if (!(z >> k & 1)) vol_set(k, -100), vg[k] = 0; }
            if (*a == 'k') DICE(keys_now((u32)strtoul(q, 0, 16)));
            if (*a == 'b' || *a == 'h') { DICE(web_buttons((u32)strtoul(q, 0, 16))); if (*a == 'b') rel = b + CTL * 6 / 100; }
            p = strtok(0, ",");
        }
        for (k = 0; k < 4; k++) { i32 d = bx.kn[k] * 256 - *to[k]; *to[k] += d / 90 ? d / 90 : d > 0 ? 1 : d < 0 ? -1 : 0; }
        S.vol = 14848; S.freeze = bx.btn & 1u; if (S.thp && !--S.thp) S.thunder = CTL * 7;
        DICE(score_block()); snd_block(blk); fwrite(blk, 4, BLK, o);
        if (b % 40 == 0) {
            DICE(picture());
            if (b % 200 == 0 && b >= CTL * 20) {
                if (w) fwrite(fb, 2, 57600, f);
                else if (fread(ref, 2, 57600, f) == 57600) { u32 i, n = 0; for (i = 0; i < 57600; i++) n += ref[i] != fb[i]; df += n / 576.; if (n / 576. > mx) mx = n / 576.; nd++; }
            }
        }
    }
    if (!w) printf("%.1f %.1f\n", df / nd, mx);
    return 0;
}
