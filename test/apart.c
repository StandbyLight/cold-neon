// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Standby Light
/* one song by itself, raw: apart SONG SEED FILE SECONDS (test/apart.py) */
#include <stdio.h>
#include <stdlib.h>
#include "../web/aft_web.c"
int main(int c, char **v)
{
    const u32 m = (u32)atoi(v[1]); const int sec = atoi(v[4]); u32 b; i16 o[BLK * 2]; FILE *q = fopen(v[3], "wb");
    web_dm_seed(atoi(v[2])); web_boot(); for (b = 0; b < CTL; b++) box_block(o); move_to(m, 2600);
    for (b = 0; b < CTL * (6 + sec); b++) { box_block(o); if (M.mv != m) move_to(m, 2600); if (b >= CTL * 6) fwrite(o, 4, BLK, q); }
    fclose(q); return 0;
}
