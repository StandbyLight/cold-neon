/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal (fm1-base lib/touch.c: MONK-1's pressure, its constants)
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments (Felucca's port: integer)
 * Changed for COLD NEON, Copyright (C) 2026 Standby Light; still MPL-2.0. */
/* How hard a key is pressed, the main loop's side (keytouch.h the scan's). The readings are on while one of the keys F3 .. C5 is held and KEY PRESSURE isn't off. Every 5 ms each of them that is held gets a pressure, as MONK-1
 * counts it: from where the key rests, not where it landed (a key goes on settling after the note), so the zero follows the driven reading down for KT_SETTLE ms, then creeps after it, and comes back up at once when the key is
 * eased. How hard: the pill's resistance below its rest on a log scale; KT_DEAD of an octave is noise, the span (KEY PRESSURE 0: 0.77 of an octave .. 100: 0.15) more is 127. Smoothed over 30 ms. Into bx.prs (src/score.c leans).
 * The converter is the scan's meanwhile: MASTER comes from it, and for the battery the readings pause for a moment. */
#define KT_DBASE 185u                    /* the driven reading with no pill resistance: the diode and the 595 */
#define KT_SETTLE 250u                   /* ms */
#define KT_DEAD 164                      /* 0.04 of an octave (Q12) */
static int32_t kt_base[KT_ROWKEYS], kt_s[KT_ROWKEYS]; static uint32_t kt_t0[KT_ROWKEYS], kt_ms; static uint8_t kt_down[KT_ROWKEYS];      /* the key's rest (the driven reading - KT_DBASE, Q16); the pressure, smoothed (Q15) */

/* log2(x) in Q12, x > 0: the exponent, and log2(1 + f) ~ f + 0.343 f (1 - f) (within 0.006 of an octave) */
static int32_t kt_lg12(uint32_t x)
{
    uint32_t n = 31u - (uint32_t)__builtin_clz(x), f;
    f = (n >= 16u ? x >> (n - 16u) : x << (16u - n)) & 0xFFFFu; f += (((f * (65536u - f)) >> 16) * 22487u) >> 16;
    return (int32_t)(n << 12) + (int32_t)(f >> 4);
}
static void kt_quiet(void)               /* until nothing is being converted any more */
{
    const uint32_t t0 = fm1_ticks(); while (fm1_an.pend && fm1_ticks() - t0 < 24000u) {}
}
static void kt_set(uint32_t on)
{
    uint32_t k; if (on == kt_on) return;
    for (k = 0; k < KT_ROWKEYS; k++) kt_dn[k] = kt_down[k] = 0, bx.prs[k] = 0;
    if (on) { fm1_an.drive = 1; fm1_an.probe = 0; fm1_an.master = 0; kt_on = 1; fm1_an.con = (uint16_t)FM1_ADC_CON(7, 2); }
    else { fm1_an.con = 0; kt_quiet(); kt_on = 0; }
}
static void kt_poll(uint32_t now)        /* the main loop, every round */
{
    const uint32_t held = fm1_in.notes; uint32_t k;
    kt_set(M.lean && (held & ((1u << KT_ROWKEYS) - 1u))); if (!kt_on || now - kt_ms < 5u) return; kt_ms = now;
    for (k = 0; k < KT_ROWKEYS; k++) {
        uint32_t d; int32_t d16, x;
        if (!(held >> k & 1u) || !kt_dn[k]) { if (!(held >> k & 1u)) kt_dn[k] = 0; kt_down[k] = 0; kt_s[k] = 0; bx.prs[k] = 0; continue; }
        d = kt_d[k]; d16 = (int32_t)((d > KT_DBASE + 1u ? d - KT_DBASE : 1u) << 16);
        if (!kt_down[k]) { kt_down[k] = 1; kt_base[k] = d16; kt_t0[k] = now; }
        if (d16 > kt_base[k]) kt_base[k] = d16; else kt_base[k] += (d16 - kt_base[k]) >> (now - kt_t0[k] < KT_SETTLE ? 2 : 10);      /* (eased off: that is the rest now) */
        x = kt_lg12((uint32_t)kt_base[k]) - kt_lg12((uint32_t)d16) - KT_DEAD; x = clampi(clampi(x, 0, 32767) * 32768 / (3154 - (int32_t)M.lean * 2540 / 100), 0, 32767);
        kt_s[k] += ((x - kt_s[k]) * 11) >> 6; bx.prs[k] = (uint8_t)((kt_s[k] * 127 + 16384) >> 15);
    }
}
static int32_t kt_master(void) { return kt_on ? fm1_an.master ? (int32_t)fm1_an.master : -1 : fm1_adc_read(FM1_ADC_MASTER); }      /* (-1: not read yet) */
static int32_t kt_batt(void)
{
    const uint16_t con = fm1_an.con; int32_t b; if (!con) return fm1_adc_read(FM1_ADC_BATT);
    fm1_an.con = 0; kt_quiet(); b = fm1_adc_read(FM1_ADC_BATT); fm1_an.con = con; return b;
}
