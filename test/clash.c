/* hours of the score, hands and all, without the sound: is anything held a semitone from the chord? are there tunes, rests, answers? */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../web/aft_web.c"
int main(void)
{
    u32 s, tot = 0, bad = 0, lead = 0, replies = 0, calls = 0, press = 0, leadbad = 0, mvs = 0, b, k; double secs = 0;
    for (s = 1; s <= 12; s++) {
        u32 was = 0, ch0 = 0;
        memset(&M, 0, sizeof M); memset(vv, 0, sizeof vv); memset(&S, 0, sizeof S);
        web_dm_seed(s * 7919u); web_boot();
        for (b = 0; b < (u32)CTL * 900u; b++) {
            u32 c, x = 0;
            if (s > 6 && b % (CTL * 23) == CTL) { u32 h = 1u << rand() % 27; if (rand() % 3 == 0) h |= 1u << rand() % 27; ch0 = M.ch; keys_now(h); press++; calls += M.ch != ch0; }
            if (s > 6 && b % (CTL * 23) == CTL * 4) keys_now(0);
            score_block();
            if (M.reply && !was) replies++;
            was = M.reply; mvs |= 1u << M.mv; c = cmask(CH());
            for (k = V_LEAD; k < NV; k++) if (k != V_BASS && vv[k].on && vv[k].gate && !STRUCK(vv[k].kind) && vv[k].age > CTL) { u32 m = 1u << (vv[k].to >> 12) % 12; if ((rubs(c) & m) && !(c & m)) { x = 1; leadbad += k == V_LEAD; } }
            bad += x; tot++; lead += vv[V_LEAD].on && vv[V_LEAD].gate;
            for (k = 0; k < NV; k++) if (vv[k].on) {       /* only their loudness goes on */
                voice_t *v = &vv[k]; v->age++;
                if (STRUCK(v->kind)) { v->ix = mq15(v->ix, 32750); if (v->ix < 40) v->on = 0; } else if (v->kind == DRUM) v->on = 0;
                else if (v->gate) { v->e += v->atk; if (v->e > 1 << 20) v->e = 1 << 20; } else { v->e -= v->rel; if (v->e <= 0) { v->e = 0; v->on = 0; } }
            }
        }
        secs += 900;
    }
    printf("%.1f hours: held notes that rub %.4f %% of the time (the tune's: %u blocks); the tune sounds %.0f %% of the time; %u presses, %u brought another chord, %u answers; movements seen %x\n", secs / 3600, 100. * bad / tot, leadbad, 100. * lead / tot, press, calls, replies, mvs);
    return 0;
}
