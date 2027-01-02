/* the firmware's plain screens (fm1/main.c words()), as the FM-1 shows them -> build/words-*.ppm */
#include <stdio.h>
#include "../web/aft_web.c"
static void shot(const char *f) { FILE *o = fopen(f, "wb"); int i; fprintf(o, "P6 240 240 255\n"); for (i = 0; i < 57600; i++) { u16 v = (u16)(fb[i] >> 8 | fb[i] << 8); unsigned char c[3] = {(unsigned char)((v >> 11) * 255 / 31), (unsigned char)((v >> 5 & 63) * 255 / 63), (unsigned char)((v & 31) * 255 / 31)}; fwrite(c, 1, 3, o); } fclose(o); }
static void lcd_flush(void) {} static void drawn_out(void) {} static void lamp(u32 on) {}
#include "../build/words.h"
int main(void)
{
    words("RESCUE MODE IN 3", "SOUND 41%, 100% AT MOST", "PICTURES 19.8 A SECOND", "LATE 0, SHED 12, CRASHES 1", -1, 0); shot("build/words-1.ppm");
    words("UPDATE", "LEAVE IT PLUGGED IN", 0, 0, 3, 0); shot("build/words-2.ppm");
    words("IT CRASHED", "AT 02001234", "WHY 00000008", "FROM 0200ABCD", -1, 0x3000); shot("build/words-3.ppm");
    words("RESCUE MODE", "TO LEAVE: UNPLUG THE CABLE,", "THEN SWITCH OFF AND ON", 0, -1, 0); shot("build/words-4.ppm"); return 0;
}
