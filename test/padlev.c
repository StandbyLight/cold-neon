/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* every instrument for the chords, in every song: one chord, held, and nothing else. SONG INSTRUMENT OUT.raw CHORD (test/padlev.py) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../web/aft_web.c"
static i16 o_[BLK*2];
int main(int c,char**v){ u32 m=(u32)atoi(v[1]),s=(u32)atoi(v[2]),k,b; FILE*f=fopen(v[3],"wb"); static const u8 T[8]={0,5,9,10,7,9,8,6}; oc_t o={{0},0,0,0}; u32 r=(u32)atoi(v[4]);
 web_dm_seed(5); web_boot(); for(b=0;b<CTL*3;b++) box_block(o_); move_to(m,300); for(k=1;k<8;k++) vol_set(k,-100); bx.kn[0]=0; bx.kn[1]=0; (void)T;
 { static const u8 V[3][4]={{55,60,63,70},{57,60,64,71},{58,61,65,72}}; memcpy(o.v,V[r],4); o.b=(u8)(36+V[r][1]%12); } o.s=(u8)s; o.l=4; own.o[0]=o; own.m=1; own.sel=0; own_set(); own.wait=0; chord_to(0,900); M.len=CTL*60;
 for(b=0;b<CTL*12;b++){ M.nph=0; box_block(o_); if(b>=CTL*5) fwrite(o_,2,BLK*2,f);} fclose(f); return 0; }
