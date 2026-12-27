/* pictures of any page: look OUT.ppm, a script on stdin-less argv: t:what .. (test/look.py) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../web/aft_web.c"
static double at; static void go(double s) { u32 b, n = (u32)(s * CTL); for (b = 0; b < n; b++) tick(); at += s; }
static void shot(const char *f) { FILE *o = fopen(f, "wb"); u32 i; fprintf(o, "P6 240 240 255\n"); for (i = 0; i < 57600; i++) { const u32 v = (u16)(fb[i] >> 8 | fb[i] << 8); u8 c[3] = {(u8)((v >> 11) * 255 / 31), (u8)((v >> 5 & 63) * 255 / 63), (u8)((v & 31) * 255 / 31)}; fwrite(c, 1, 3, o); } fclose(o); }
int main(int c, char **v)
{
    int i; web_dm_seed(77); web_boot(); go(14);
    for (i = 1; i < c; i++) { char *a = v[i]; const char k = *a++; if (k == 'g') go(atof(a)); else if (k == 'b') box_buttons((u32)strtoul(a, 0, 16)); else if (k == 'k') box_keys((u32)strtoul(a, 0, 16)); else if (k == 'e') box_knob((u32)(a[0] - '0'), atoi(a + 1)); else if (k == 'c') { int x, y; sscanf(a, "%d,%d", &x, &y); web_midi(0xB0, (u32)x, (u32)y); } else if (k == 'u') usb_can = 1, usb_want = (u8)atoi(a), usb_is = 1, u_s(usb_who, "KEYSTEP 37"); else if (k == 's') shot(a); else if (k == 't') bat_ = atoi(a); }
    return 0;
}
