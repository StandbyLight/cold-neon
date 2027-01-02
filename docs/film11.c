/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* The box, filmed: the firmware's own code, played by a script on stdin, at the pace of a real FM-1 (web/aft_web.c's tick). A line is "seconds what a b":
 *   V percent 0 the battery   P n 0 what GLO (0 to 5) or REC (6 to 9) does when it is tapped
 *   G q percent: a volume of the band (0 chords, 1 melody, 2 bass, 3 keys, 4 rain, 5 city, 6 bells, 7 traffic), as MIDI CC 35 to 42 sets it
 *   B mask 0 the buttons that are down   K mask 0 the keys   E role clicks a knob   M value 0 the volume   S seed 0 (first line)   Q 0 0 the end
 * out: film.rgb (240 x 240, 25 a second), film.pcm (44100, 16 bit, stereo), film.txt (what was down, where the knobs are, a line per picture) in argv[1]; argv[2]: seconds before the camera runs */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../web/aft_web.c"
int main(int n, char **v)
{
    static struct { double t; char c; long a, b; } e[4096]; u32 ne = 0, i = 0, k; char p[512]; FILE *r, *s, *t; const double from = n > 2 ? atof(v[2]) : 0; double now; unsigned long long smp = 0, shot = 0; const int dry = n > 3; int hush = 0;
    while (ne < 4096 && scanf("%lf %c %ld %ld", &e[ne].t, &e[ne].c, &e[ne].a, &e[ne].b) == 4) ne++;
    snprintf(p, 512, "%s.rgb", v[1]); r = fopen(p, "wb"); snprintf(p, 512, "%s.pcm", v[1]); s = fopen(p, "wb"); snprintf(p, 512, "%s.txt", v[1]); t = fopen(p, "w");
    web_dm_seed(ne && e[0].c == 'S' ? (u32)e[0].a : 1u); web_boot(); bx.mst = 760; S.snat = 0;
    for (;; ) {
        now = (double)smp / 44100.;
        for (; i < ne && e[i].t <= now; i++) switch (e[i].c) { case 'B': box_buttons((u32)e[i].a); break; case 'K': box_keys((u32)e[i].a); break; case 'E': box_knob((u32)e[i].a, (i32)e[i].b); break; case 'M': bx.mst = (i32)e[i].a; break; case 'N': hush = 1; break; case 'V': bat_ = (i32)e[i].a; break; case 'P': if (e[i].a < 6) S.sky = (u8)e[i].a; else S.pas = (u8)(e[i].a - 6); break; case 'O': pad_pick((u32)e[i].a); break; case 'L': label("", -1); lab.t = 0; break; case 'G': { const u32 u_ = ui.undo; q_put(Q_VOL + (u32)e[i].a, (i32)e[i].b); ui.undo = (u8)u_; break; }
            case 'Q': fclose(r); fclose(s); fclose(t); return 0; default: break; }
        if (hush && !(bx.btn >> B_HOME & 1)) lab.t = 0; tick(); smp += BLK; if (now < from) { shot = smp; continue; }
        fwrite(blk, 4, BLK, s);
        if (smp >= shot + 1764u) { static u8 o[240 * 240 * 3]; shot += 1764u;
            if (!dry) { for (k = 0; k < 57600; k++) { const u16 c = (u16)(fb[k] >> 8 | fb[k] << 8); o[k * 3] = (u8)((c >> 11) * 255 / 31); o[k * 3 + 1] = (u8)((c >> 5 & 63) * 255 / 63); o[k * 3 + 2] = (u8)((c & 31) * 255 / 31); } fwrite(o, 1, sizeof o, r); }
            fprintf(t, "%.2f %u %u %d %d %d %d %d %d %d %d %d %d %d", now, bx.hb, bx.hk, bx.kn[0], bx.kn[1], bx.kn[2], bx.kn[3], M.more, M.inst, M.mv, wk.x >> 8, wk.bend, S.snw, M.ch); for (k = 0; k < NV; k++) if (vv[k].on && vv[k].kind != DRUM) { const i32 l_ = STRUCK(vv[k].kind) ? vv[k].ix : vv[k].e >> 5; fprintf(t, " %u:%d:%d", k, (vv[k].to + 2048) >> 12, l_); } fputc(10, t); }
    }
}
