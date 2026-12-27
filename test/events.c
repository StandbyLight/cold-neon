/* what GLO and REC bring, by itself: in the hall as they are played: is each heard, is none louder than the music, does none begin or end with an edge? events [DIR]: also writes them there, 16 bit stereo raw */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../web/aft_web.c"
static double L_[44100 * 37], R_[44100 * 37];
int main(int c, char **v)
{
    static const char *NM[10] = {"thunder, near", "thunder, middling", "thunder, far", "a sign goes bad", "a searchlight", "a car", "the metro", "a siren", "an airship", "the music itself"}; u32 k, bad = 0; double mus = 0;
    for (k = 10; k--;) {
        u32 b, i, n = 0, N = (k < 3 ? 18 : k == 3 ? 16 : k == 4 ? 24 : 36) * 44100u / BLK; double pk = 0, e = 0, top = 0, lr = 0, l2 = 0, r2 = 0, edge = 0, lo = 0, mi = 0, hi = 0, a = 0, a2 = 0, b2 = 0; i16 o[BLK * 2];
        web_dm_seed(11); web_boot(); for (b = 0; b < CTL * 30; b++) box_block(o);
        if (k < 9) { for (i = 0; i < NV + NG; i++) vv[i].on = 0; memset(hbh_, 0, sizeof hbh_); memset(hbl_, 0, sizeof hbl_); memset(ecl, 0, sizeof ecl); memset(ecr, 0, sizeof ecr); for (b = 0; b < CTL; b++) { memset(busl, 0, sizeof busl); memset(busr, 0, sizeof busr); memset(sndl, 0, sizeof sndl); memset(sndr, 0, sizeof sndr); hall(); } } if (k < 3) { S.ld = (i32)k * 110; S.thunder = CTL * 9; } else if (k == 3) S.sign = CTL * 6; else if (k == 4) S.beam = CTL * 14; else if (k < 9) { S.fly = 0; passes(k - 5, 1); }
        for (b = 0; b < N; b++) { if (k == 9) { box_block(o); for (i = 0; i < BLK; i++) L_[n] = o[i * 2], R_[n++] = o[i * 2 + 1]; } else { memset(busl, 0, sizeof busl); memset(busr, 0, sizeof busr); memset(sndl, 0, sizeof sndl); memset(sndr, 0, sizeof sndr); sky_goes(); thunder(); passing(); sky_sounds(); hall(); for (i = 0; i < BLK; i++) L_[n] = busl[i], R_[n++] = busr[i]; } }
        for (i = 0; i < n; i++) { const double x = L_[i], y = R_[i]; e += x * x + y * y; l2 += x * x; r2 += y * y; lr += x * y; if (fabs(x) > pk) pk = fabs(x); if (fabs(y) > pk) pk = fabs(y); if (i > 1) { const double d = fabs(x - 2 * L_[i - 1] + L_[i - 2]); if (d > edge) edge = d; }
            a += (x - a) * .028; a2 += (x - a2) * .13; lo += a * a; mi += (a2 - a) * (a2 - a); hi += (x - a2) * (x - a2); if (i % 13230 == 13229) { double z = 0; u32 j; for (j = i - 13229; j <= i; j++) z += L_[j] * L_[j] + R_[j] * R_[j]; z = sqrt(z / 26460); if (z > top) top = z; } }
        e = sqrt(e / n / 2); if (k == 9) mus = e; { const double w = lo + mi + hi + 1; printf("%-18s all %6.1f dB, loudest third of a second %6.1f, beside the music; peak %6.0f; below 200 Hz %2.0f %%, to 1 kHz %2.0f %%, above %2.0f %%; left like right %5.2f; corner %5.0f; ends at %.0f\n", NM[k], 20 * log10(e / mus), 20 * log10(top / mus), pk, 100 * lo / w, 100 * mi / w, 100 * hi / w, lr / sqrt(l2 * r2 + 1), edge, fabs(L_[n - 1])); 
        if (k < 9 && (20 * log10(top / mus) > (k < 3 ? 7 : k == 5 ? 2 : 0) || 20 * log10(top / mus) < (k == 7 ? -18 : -12) || fabs(L_[n - 1]) > 90)) bad++, puts("   ^ wrong"); }
        if (c > 1) { char f[200]; FILE *q; snprintf(f, 200, "%s/ev%u.raw", v[1], k); q = fopen(f, "wb"); for (i = 0; i < n; i++) { i16 s[2] = {(i16)clampi((i32)L_[i], -32768, 32767), (i16)clampi((i32)R_[i], -32768, 32767)}; fwrite(s, 4, 1, q); } fclose(q); }
    }
    printf("events: %u wrong\n", bad); return bad != 0;
}
