/* plays what chordsets.py wrote into the box, as a hand would, checks that the chords are there exactly, and records them: build/chordsets EVENTS OUT.raw SECONDS [CC C V]... */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../web/aft_web.c"
static i16 o_[BLK * 2]; static i32 pk; static u32 loud;
static void run(double s, FILE *f) { u32 b, k, n = (u32)(s * CTL + .5); for (b = 0; b < n; b++) { box_block(o_); if (f) { fwrite(o_, 2, BLK * 2, f); for (k = 0; k < BLK * 2; k++) { const i32 a = o_[k] < 0 ? -o_[k] : o_[k]; if (a > pk) pk = a; if (a > 32000) loud++; } } } }
int main(int c, char **v)
{
    char l[400]; FILE *e = fopen(v[1], "r"), *f; u32 w, st, a, b, i, k, n = 0, bad = 0, seen = 0, was = 99, rounds = 0; i32 x; double t; web_dm_seed(77); web_boot(); run(9, 0);
    while (fgets(l, sizeof l, e)) {
        if (l[0] != '#') { sscanf(l, "%u %u %u %u", &w, &st, &a, &b); run(w / 1000., 0); box_midi(st, a, b); continue; }
        { char *p = strtok(l + 1, " "); n = (u32)atoi(p); run(.8, 0); bad += own.m != n || ui_is() != UI_NOW; for (i = 0; i < n; i++) { for (k = 0; k < 4; k++) { p = strtok(0, " "); bad += own.o[i].v[k] != (u32)atoi(p); } p = strtok(0, " "); bad += own.o[i].s != (u32)atoi(p); p = strtok(0, " "); x = atoi(p); bad += own.o[i].l != x; p = strtok(0, " "); bad += own.o[i].b != (u32)atoi(p) || strchr(own.nm[i], '/') || strchr(own.nm[i], '?'); } }
    }
    if (!n) { printf("no chords in it\n"); return 1; }
    for (i = 4; i + 2 < (u32)c; i += 3) box_midi((u32)strtoul(v[i], 0, 16), (u32)atoi(v[i + 1]), (u32)atoi(v[i + 2]));
    if (M.nph) M.nph = 0; own.wait = 0; chord_to(0, 900); M.t = 0; run(.05, 0); f = fopen(v[2], "wb"); for (t = 0; t < atof(v[3]); t += .05) { run(.05, f); if (M.ch != was) { was = M.ch; if (seen++ && !was) rounds++; printf("%.1f:%s ", t, own.nm[was]); } } fclose(f);
    printf("\n%u wrong, peak %.2f, %u rounds\n", bad, pk / 32768., rounds); return bad != 0;
}
