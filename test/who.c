/* which player makes a sharp moment: renders with one of them muted. who MUTE SECS SEED out script(keys t:mask,..) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../web/aft_web.c"
int main(int c, char **v)
{
    int mute = atoi(v[1]); FILE *o = fopen(v[4], "wb"); u32 b, k, N = (u32)(atof(v[2]) * CTL); char *p = c > 5 ? strtok(strdup(v[5]), ",") : 0;
    web_dm_seed((u32)atoi(v[3])); web_boot();
    for (b = 0; b < N; b++) {
        while (p && atof(p) * CTL <= b) { web_keys((u32)strtoul(strchr(p, ':') + 1, 0, 16)); p = strtok(0, ","); }
        for (k = 0; k < NV; k++) { int who = k < V_LEAD ? 0 : k == V_LEAD ? 1 : k == V_BASS ? 2 : k == V_BELL + 3 ? 5 : k < V_KEY ? 3 : 4; if (who == mute) vv[k].lev = 0; }
        if (mute == 6) S.fly = 0;
        tick(); fwrite(blk, 4, BLK, o);
    }
    return 0;
}
