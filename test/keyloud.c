/* the eight sounds of the keys as they are heard, one note at a time: the band off, the rain, the street and the bells at nothing, the hall as it is at KNOB 1 = 0. keyloud OUT.raw [MASTER, 0..1023]
 * writes, one after the other, INSTS x NOTES x HOLDS takes of 5 s, 44.1 kHz stereo 16 bit; test/keyloud.py says how loud each is to an ear */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../web/aft_web.c"
int main(int c, char **v)
{
    static const int KEY[3] = {2, 14, 26}, HOLD[5] = {60, 120, 250, 600, 2000}; FILE *f = fopen(v[1], "wb"); i16 o[BLK * 2]; u32 m, n, h, b, k; int oc;
    for (m = 0; m < INSTS; m++) for (oc = -1; oc <= 1; oc++) for (n = 0; n < 2; n++) for (h = 0; h < 5; h++) {
        memset(vv, 0, sizeof vv); web_dm_seed(5); web_boot(); bx.mst = c > 2 ? atoi(v[2]) : 1023; S.pause = 1; for (k = 0; k < 8; k++) if (k != 3) vol_set(k, -100);
        for (b = 0; b < CTL * 3; b++) box_block(o);      /* the band goes, the volume settles */
        M.inst = (u8)m; M.oct = (i8)oc;
        for (b = 0; b < CTL * 5; b++) { if (b == 0) box_keys(1u << KEY[n]); if (b == (u32)HOLD[h] * CTL / 1000) box_keys(0); box_block(o); fwrite(o, 4, BLK, f); }
    }
    fclose(f); return 0;
}
