#include <stdio.h>
#include <stdlib.h>
#include "../web/aft_web.c"
// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Standby Light
/* song seed out.raw [key] : from 16 s before the closing chord to 40 s after it has opened; says when */
int main(int c,char**v){const u32 m=atoi(v[1]);u32 b,st=0,cl=0,op=0,n=0;i16 o[BLK*2];static i16 r[CTL*24*BLK*2];u32 w=0;FILE*q=fopen(v[3],"wb");web_dm_seed(atoi(v[2]));web_boot();for(b=0;b<CTL;b++)box_block(o);move_to(m,2600);
const int hand=c>4;u32 kb=0;for(b=0;b<CTL*400&&!(st==2&&b>op+CTL*34);b++){box_block(o);if(M.mv!=m&&!st)move_to(m,2600);
 if(!st){memcpy(r+w*BLK*2,o,sizeof o);w=(w+1)%(CTL*16);if(M.shut==1){u32 k;st=1;cl=b;for(k=0;k<CTL*16;k++)fwrite(r+((w+k)%(CTL*16))*BLK*2,4,BLK,q);n=CTL*16;}}
 else{fwrite(o,4,BLK,q);if(st==1&&hand&&b==cl+CTL*5)box_keys(1u<<8),kb=b;if(kb&&b==kb+CTL)box_keys(0);if(st==1&&M.shut!=1){st=2;op=b;}}}
printf("%u closes at 16.0 s, opens at %.1f s\n",m,16+(op-cl)/(double)CTL);fclose(q);return 0;}
