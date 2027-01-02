/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* A voice's way to where it is heard (src/snd.c, give), against the plain way to write it: what is left of the note before must run out just so, above all where the new one happens to begin exactly where that was. Small numbers, so that this comes up often. */
#include <stdio.h>
#include <string.h>
#include "../web/aft_web.c"
static i32 A[2][4][BLK];
static void plain(voice_t *v, i32 *l, i32 *r, i32 *sl, i32 *sr, i32 gl, i32 gr)
{
    u32 n; for (n = 0; n < BLK; n++) {
        i32 a = mq15(v_o[n], gl), b = mq15(v_o[n], gr); if (v->cut) { v->dl = v->ll - a; v->dr = v->lr - b; v->cut = 0; }
        if (v->dl) v->dl -= (v->dl >> 8) + (v->dl > 0); if (v->dr) v->dr -= (v->dr >> 8) + (v->dr > 0); a += v->dl; b += v->dr;
        l[n] += a; r[n] += b; sl[n] += mq15(a, v->send); sr[n] += mq15(b, v->send); v->ll = a; v->lr = b;
    }
}
int main(void)
{
    u32 t, n, bad = 0, same = 0; voice_t a, b; memset(&a, 0, sizeof a); b = a; dice = 77;
    for (t = 0; t < 2000000; t++) {
        const i32 top = 1 << rnd() % 20, gl = (i32)(rnd() % 4 ? rnd() % 32768 : 0), gr = (i32)(rnd() % 4 ? rnd() % 32768 : 0);
        for (n = 0; n < BLK; n++) v_o[n] = (i32)(rnd() % (u32)(2 * top)) - top;
        if (rnd() % 3 == 0) { a.cut = b.cut = 1; if (rnd() & 1) a.ll = b.ll = mq15(v_o[0], gl), a.lr = b.lr = mq15(v_o[0], gr); same += a.ll == mq15(v_o[0], gl) && a.lr == mq15(v_o[0], gr) && (a.dl | a.dr); } a.send = b.send = (i32)(rnd() % 32768);
        memset(A[0], 0, sizeof A[0]); memset(sndl, 0, sizeof sndl); memset(sndr, 0, sizeof sndr); memset(busl, 0, sizeof busl); memset(busr, 0, sizeof busr);
        plain(&a, A[0][0], A[0][1], A[0][2], A[0][3], gl, gr); give(&b, busl, busr, gl, gr);
        if (memcmp(A[0][0], busl, sizeof busl) || memcmp(A[0][1], busr, sizeof busr) || memcmp(A[0][2], sndl, sizeof sndl) || memcmp(A[0][3], sndr, sizeof sndr) || memcmp(&a, &b, sizeof a)) { bad++; b = a; }
    }
    printf("%s a voice's way out, %u blocks (%u began exactly where the last one was): %u wrong\n", bad ? "FAIL" : "ok  ", t, same, bad); return bad != 0;
}
