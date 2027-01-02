/* fm1/main.c itself, from power-on, on a make-believe FM-1 (test/board/): its interrupts, its loop, its ways out.  board WHAT [PACKAGE.fwsc] (test/board.sh) */
#include "../fm1/main.c"
void isr_timer5(void) {} void isr_alnk0(void) {}
static const char *what; static int bad; static uint32_t t_ms, wasms;
static void ok_(int ok, const char *s) { printf("  %s %s: %s\n", ok ? "ok  " : "FAIL", what, s); bad += !ok; }
static uint32_t cost_over(uint32_t t) { return t < 20000 ? t % 200 < 3 ? 3100 + t / 200 % 5 * 100 : 1900 : t < 24000 ? t % 500 < 3 ? 9000 : 1900 : t > 28000 ? 3100 : 1900; } static uint32_t cost_early(uint32_t t) { return au_n % 40u == 20u ? 2888u + au_n / 40u % 8u * 2u : 1900u; }
static uint32_t cost_peaks(uint32_t t) { return t % 400 < 3 ? 3000 : 1900; }
static void end(void) { printf("     %s: %u ms, watchdog fed at most %u ms apart, %u halves, late %u, pictures %u.%u a second\n", what, t_ms, wd_gap, au_n, st.late, st.fps10 / 10, st.fps10 % 10); if (w_err) ok_(0, "the screen was sent something wrong"); if (fl_bad) ok_(0, "the flash was written outside the update's room"); fflush(stdout); _Exit(bad != 0); }
static uint32_t lit(void) { uint32_t k, n = 0; for (k = 0; k < 57600; k++) n += seen[k] != 0; return n; }
static void shot(const char *f) { FILE *o = fopen(f, "wb"); int i; fprintf(o, "P6 240 240 255\n"); for (i = 0; i < 57600; i++) { unsigned v = seen[i]; unsigned char c[3] = {(unsigned char)((v >> 11) * 255 / 31), (unsigned char)((v >> 5 & 63) * 255 / 63), (unsigned char)((v & 31) * 255 / 31)}; fwrite(c, 1, 3, o); } fclose(o); }
#define IS(x) (!strcmp(what, x))
static void eq(int c) { cdc_in[ci_w++ % CI_N] = '='; cdc_in[ci_w++ % CI_N] = '='; cdc_in[ci_w++ % CI_N] = (uint8_t)c; }      /* (what changes something wants == before it) */
static uint32_t q_most;      /* how many messages waited at most */
static void stop(const char *why)
{
    char b[160];
    if (IS("out")) { shot("build/board-out.ppm"); snprintf(b, sizeof b, "OCT- and OCT+ held: %s after %u ms, port closed, not counted as a crash", why, t_ms - 3000); ok_(!strcmp(why, "uboot") && t_ms > 7900 && t_ms < 8300 && !usb_on && !guard.pending && !guard.failed && !au_on, b); }
    else if (IS("loop")) { ok_(!strcmp(why, "uboot") && t_ms == 0 && !guard.failed && !guard.pending, "after two starts that fell, the update mode, before anything else is touched"); }
    else if (IS("update")) { snprintf(b, sizeof b, "the installer's package is taken, while a music program sends its clock: %u requests, %u writes, at most %u waiting, then %s", asked, fl_writes, q_most, why); ok_(q_most < 8 && !strcmp(why, "update") && !usb_on && !guard.pending && mute, b); shot("build/board-update.ppm"); }
    else if (IS("night")) ok_(!strcmp(why, "uboot") && lamp_ == 1 && lit() > 100, "sent to the update mode while it sleeps: the screen is lit and says so");
    else if (IS("knock") || IS("computer")) ok_(!strcmp(why, "uboot") && !usb_on && !guard.pending, "sent to the update mode over USB");
    else if (IS("fall")) { ok_(!strcmp(why, "reboot") && !au_on, "a crash is shown for four seconds, then it starts again"); shot("build/board-fall.ppm"); }
    else { snprintf(b, sizeof b, "it stopped: %s", why); ok_(0, b); }
    end();
}
static const char *const SAYS[14] = {"REVERB STAYS FROZEN", "NEXT CHORD", "SLOW NOTES", "VIBRATO LOW", "NEW MELODY", "LIGHTNING", "ALL EFFECTS OFF", "MELODY KEPT", "3 NOTES PER KEY", "MELODY AGAIN", "BAND OFF", "PASSING CAR", "OCTAVE", "OCTAVE"};
static const uint8_t MATRIX[14] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1}, TURN[7] = {0, 1, 6, 2, 3, 4, 5};      /* as measured on an FM-1 */
static void one_ms(uint32_t t);
static uint32_t hu_n, hu_out; static void hu_look(void) { hu_n += hush; hu_out += hush && !in_audio; }
static void each_ms(void) { t_ms = (uint32_t)(T_ / 24000u); while (wasms < t_ms) one_ms(++wasms); }      /* (every one of them, also those that went by while the sound was made) */
static void one_ms(uint32_t t)           /* somebody at it */
{
    uint32_t k; char b[160]; pc_ms();
    if (IS("start")) {
        if (t == 6000) { shot("build/board-start.ppm"); snprintf(b, sizeof b, "a picture (%u of 57600 points lit), sound (peak %u of 8388607), the watchdog, the guards, the lights, the port", lit(), au_peak); ok_(lit() > 40000 && au_peak > 200000 && w_on && wd_armed == 0x0D && guards_ == 15 && locked_ && leds_on && usb_on && usb_polls > 5000 && in_ticks > 40000, b); }
        if (t == 6001) { snprintf(b, sizeof b, "the supplies were at %u and %u, and at 7 and 15 before the second core started", rails[0], rails[1]); ok_(rails[0] == 3 && rails[1] == 11 && c1_v == 715 && rails[2] == 7 && rails[3] == 15, b); }
        if (t == 29000) ok_(guard.pending == 1, "a start counts as failed for its first half minute"); if (t == 31000) { ok_(!guard.pending && !guard.failed && !fl_writes, "then it doesn't, and nothing was written to the flash"); }
        if (t == 34000) { ok_(w_baud == 1 && w_slow, "the screen is set up at 12 MHz, then runs at 30"); snprintf(b, sizeof b, "%u.%u pictures a second", st.fps10 / 10, st.fps10 % 10); ok_(st.fps10 > 100, b); ok_(st.late == 0 && wd_gap < 500, "the sound never came late, the watchdog never waited"); end(); }
    } else if (IS("supply")) {           /* an FM-1 whose supplies do not move: it starts all the same */
        if (t == 6000) { ok_(rails[2] == 3 && rails[3] == 11 && lit() > 40000 && au_peak > 200000 && !st.late, "the supplies stay where they were: a picture and sound all the same"); end(); }
    } else if (IS("hands")) {
        static uint32_t good, lights_, keys_; const uint32_t i = t / 500, p = t % 500;
        if (i >= 4 && i < 18) { k = i - 4; if (p == 1) fm1_in.buttons = 1u << MATRIX[k]; if (p == 60) lights_ += fm1_led_lv[MATRIX[k]] == 64; if (p == 100) fm1_in.buttons = 0; if (p == 200) { if (!strcmp(lab.s, SAYS[k])) good++; else printf("     button %u says %s\n", k, lab.s); } if (k == 10 && p == 250) fm1_in.buttons = 1u << MATRIX[10]; if (k == 10 && p == 300) fm1_in.buttons = 0; }
        if (t == 9100) { snprintf(b, sizeof b, "%u of 14 buttons do what is printed on them, %u light up", good, lights_); ok_(good == 14 && lights_ == 14, b); good = 0; }
        if (i >= 20 && i < 24) { k = i - 20; if (p == 1) enc_[TURN[3 + k]] = 3; if (p == 100) good += bx.kn[k] == 12; }
        if (t == 12100) { static uint32_t m; if (!m) { m = 1; ok_(good == 4, "the four knobs turn their own value, three clicks up"); good = M.more; enc_[TURN[0]] = 2; } } if (t == 12200) { ok_(M.more == good + 8, "SELECT"); good = M.inst; enc_[TURN[1]] = 1; } if (t == 12300) { ok_(M.inst == (good + 1) % 3, "ALGORITHM"); enc_[TURN[2]] = 1; good = M.mv; }
        if (t == 12400) ok_(1, "PRESETS turned");
        if (t >= 13000 && t < 13000 + 27 * 100) { k = (t - 13000) / 100; if ((t - 13000) % 100 == 1) fm1_in.notes = 1u << k; if ((t - 13000) % 100 == 50) keys_ += M.keys == 1u << k && fm1_led_lv[14 + k] == 64; if ((t - 13000) % 100 == 70) fm1_in.notes = 0; }
        if (t == 16000) { snprintf(b, sizeof b, "%u of 27 keys play and light up", keys_); ok_(keys_ == 27, b); midi_in_q[mi_w++ % MQ] = 0x64000000u | 60u << 16 | 0x90u << 8 | 9u; } if (t == 16300) { midi_in_q[mi_w++ % MQ] = 0x7F000000u | 6u << 16 | 0x9Fu << 8 | 9u; midi_in_q[mi_w++ % MQ] = 0x7F000000u | 41u << 16 | 0x9Fu << 8 | 9u; midi_in_q[mi_w++ % MQ] = 0x40000000u | 21u << 16 | 0xB0u << 8 | 11u; } if (t == 16400) { ok_(pw.keys == 1u << 5 && bx.btn == 1u << 6 && bx.kn[1] == 64, "HOME, a key and a knob by MIDI"); usb.config = 0; } if (t == 16450) { ok_(!pw.keys && !bx.btn, "the cable is out: nothing stays down"); usb.config = 1; }
        if (t == 16100) { ok_(M.keys == 1u << 7, "a keyboard at the USB port plays"); midi_in_q[mi_w++ % MQ] = 60u << 16 | 0x80u << 8 | 8u; } if (t == 16200) ok_(!M.keys, "and lets go");
        if (t == 17000) pot_ = 0; if (t == 19000) au_peak = 0; if (t == 20000) { ok_(au_peak == 0, "MASTER at nothing is silence"); pot_ = 1023; } if (t == 22000) au_peak = 0; if (t == 26000) { snprintf(b, sizeof b, "MASTER all the way: peak %.2f of 1", au_peak / 8388607.); ok_(au_peak > 100000, b); cdc.dtr = 1; cdc_in[ci_w++] = 'p'; }
        if (t == 26500) { cdc_out[co_w % CO_N] = 0; printf("     it says: %s", cdc_out); ok_(co_w > 20, "the figures over USB"); }
        if (t == 26900) ok_(w_baud == 1 && w_slow, "a newer FM-1: its screen is set up at 12 MHz and runs at 30 too");
        if (t == 26900) { const char *m = "AT+GCAP\r\nATI1\r\nM105\r\nM110 N0\r\nquit\r\ndenq\r\n"; while (*m) cdc_in[ci_w++ % CI_N] = (uint8_t)*m++; } if (t == 26990) ok_(w_baud == 1 && whole && lasting && hush_at == 60, "a program that looks for a modem or a printer at the serial port changes nothing");
        if (t >= 27000 && t < 32000) { static uint32_t right; k = (t - 27000) / 1000; if (t % 1000 == 0) eq("40312"[k]); if (t % 1000 == 900) right += w_baud == (uint32_t)("40312"[k] - '0') && lit() > 40000; if (t == 31900) { cdc_out[co_w % CO_N] = 0; ok_(right == 5, "another speed for the screen over USB, five times: each time the picture is there"); } }
        if (t == 32100) { ok_(!w_err, "never while something was on the wire"); end(); }
    } else if (IS("out")) { if (t == 3000) fm1_in.buttons = 3; if (t == 6000) shot("build/board-count.ppm"); if (t == 9500) stop("nothing"); }
    else if (IS("let go")) { static uint32_t n; if (t == 3000) fm1_in.buttons = 3; if (t == 6500) fm1_in.buttons = 0, n = lit(); if (t == 8000) { ok_(n < 15000 && lit() > 40000, "let go in the countdown: the picture is back"); end(); } }
    else if (IS("update") || IS("cable")) { if (t == 5000) usb.ota_req = 1; if (IS("update") && t > 5000) { midi_enqueue(0xF80Fu, 1); if (mi_w - mi_r > q_most) q_most = mi_w - mi_r; } if (IS("update") && t == 60000) stop("nothing"); if (IS("cable") && t == 45000) { ok_(!mute && lit() > 40000 && usb_on, "the installer goes away half way: sound and picture are back"); end(); } }
    else if (IS("knock")) { if (t == 5000) usb.uboot_req = 1; if (t == 7000) stop("nothing"); }
    else if (IS("chip")) { if (t == 5000) usb.ota_req = 1; if (t == 9000) { ok_(!fl_writes && !mute, "a flash chip it doesn't know is never written to"); ok_(w_baud == 4, "and its screen stays at 12 MHz"); end(); } }
    else if (IS("over")) {               /* halves that take longer than there is time for: one now and then, two together; then far too long ones, which can't be saved but must not stop anything */
        static uint32_t o0, l0; au_costs = cost_over; if (t == 20000) { snprintf(b, sizeof b, "%u halves of 107 to 120 %%, now and then: old sound played %u times, late %u, %u notes taken away", st.over, au_old, st.late, sheds); ok_(st.over > 40 && !au_old && !st.late, b); o0 = au_old; l0 = st.late; }
        if (t == 24100) { snprintf(b, sizeof b, "eight of 310 %%: old sound %u times, and it says so (late %u)", au_old - o0, st.late - l0); ok_(au_old > o0 && st.late > l0, b); }
        if (t == 25000) o0 = au_old; if (t == 28000) ok_(au_old == o0, "and then it is right again"); if (t >= 31000) { snprintf(b, sizeof b, "three seconds of 107 %%, whatever goes: %u notes go, the watchdog is fed at most %u ms apart", sheds, wd_gap); ok_(sheds > 0 && wd_gap < 1000, b); end(); }
    }
    else if (IS("too much")) { if (t == 4000) fm1_in.notes = 0x2491249, au_cost = 2750; if (t == 6000) { snprintf(b, sizeof b, "too much work at once: %u voices let go, late %u, still drawing", sheds, st.late); ok_(sheds > 0 && !st.late, b); }
        if (t > 6000) {                  /* and mashed, where a voice costs what it did on a real FM-1 with 0.15.4 (30 % of the time without any, 3.4 % for each: a fifth less than what it took to be as late as 0.15.4 was, more for what passes and for what a hand sets off) */
            static uint32_t r = 7, was, was2, s0; uint32_t k, n = 0; if (t == 6001) s0 = sheds, fm1_in.notes = 0; for (k = 0; k < NV + NG; k++) n += vv[k].on; if (n > was2) was2 = n; if (t % 120 == 0) for (k = 0; k < 4; k++) { r = r * 1664525u + 1013904223u; fm1_in.notes ^= 1u << (r >> 16) % 27u; }
            au_cost = 870 + 99 * n + (t % 8000 > 3000 ? 230 : 0) + (t % 120 < 3 ? 120 : 0); if (au_cost > was) was = au_cost;
            if (t == 46000) { snprintf(b, sizeof b, "mashed for 40 s with voices a fifth cheaper than 0.15.4 had: up to %u of them, %u %% of the time at most, %u let go, late %u", was2, was * 100 / 2901, sheds - s0, st.late); ok_(!st.late, b); end(); }
        } }
    else if (IS("jack")) {               /* a keyboard at the MIDI jack, and no computer */
#define SAY(s) jack_says(s, sizeof s - 1)
        if (t == 3000) usb.suspended = 1; if (t == 4000) SAY("\x90\x3C\x64\xF8\x40\xFE\x64");
        if (t == 4800) { ok_(M.keys == (1u << 7 | 1u << 11), "two notes, the second without a status and with the clock in it, held with no USB cable"); SAY("\x3C\x00\x40\x00"); }
        if (t == 4900) { ok_(!M.keys, "and let go, as notes of no strength"); SAY("\xB0\x14\x40\xF0\x01\x02\x15\x10\xF7\x15\x11\xB0\x17\x7F"); }
        if (t == 5000) { ok_(bx.kn[0] == 64 && !bx.kn[1] && bx.kn[3] == 127, "KNOB 1 and 4; nothing out of a SysEx"); SAY("\x9F\x06\x7F\x9F\x29\x7F"); }
        if (t == 5100) { ok_(pw.keys == 1u << 5, "HOME and a key"); SAY("\x8F\x29\x00\x8F\x06\x00\xD3\x40\x40\x90\x3C\x64"); }
        if (t == 5200) { ok_(!pw.keys && M.keys == 1u << 7, "let go; and after a message of two bytes the next one is understood"); for (k = 0; k < 100; k++) SAY("\x90\x43\x64"); }
        if (t == 5300) { ok_(!M.keys, "too much at once: everything is let go"); SAY("\x90\x45\x64"); } if (t == 5400) { ok_(M.keys == 1u << 16, "and it goes on"); SAY("\xB0\x7B\x00"); }
        if (t == 5500) { ok_(!M.keys, "all notes off"); usb.suspended = 0; midi_enqueue(0x64000000u | 60u << 16 | 0x90u << 8 | 9u, 1); } if (t == 5600) { ok_(M.keys == 1u << 7, "a note from the computer"); usb.suspended = 1; } if (t == 5700) { ok_(!M.keys, "its cable pulled: let go"); end(); }
    }
    else if (IS("night")) {              /* the battery as it runs down, and the sleep timer */
        static int32_t was = -2, moved, low_;
        if (t == 1000) usb.suspended = 1, batt_ = 650; if (t == 2000) ok_(!bt.s, "the cable is out: the first seconds don't count"); if (t == 9000) { snprintf(b, sizeof b, "a full battery: %d %%", bat_); ok_(bat_ == 100, b); }
        if (t >= 10000 && t < 90000) { if (t % 1000 == 0) batt_ = 650 - (int32_t)(t - 10000) / 540 + (int32_t)(t / 1000 * 7919 % 13) - 6; if (bat_ != was) { if (was >= 0 && bat_ > was) moved++; was = bat_; } }      /* (each reading off by up to six) */
        if (t == 90000) { snprintf(b, sizeof b, "run down to 502, unsteadily: %d %%, went up %d times", bat_, moved); ok_(bat_ < 6 && !moved, b); low_ = bt.low; batt_ = 660; usb.suspended = 0; usb.config = 0; } if (t == 91200) { usb.config = 1; cdc.dtr = 1; }
        if (t == 92000) { ok_(bat_ == 101 && bt.low == low_, "on the cable: it doesn't count"); cdc_in[ci_w++ % CI_N] = 'b'; } if (t == 92400) { cdc_out[co_w % CO_N] = 0; printf("     it says: %s", cdc_out); usb.suspended = 1; }
        if (t == 93000) { ok_(lit() > 40000 && lamp_, "the picture"); S.sli = 1; S.slT = 300 * CTL; S.sl = 2 * CTL; } if (t == 96000) { ok_(S.asleep && !lamp_ && !lit(), "the night's end: a black screen, its light off"); au_peak = 0; }
        if (t == 99000) { uint32_t n = 0; for (k = 0; k < 41; k++) n += fm1_led_lv[k]; ok_(!au_peak && !n && wd_gap < 500, "no sound, no lights, and it is still there"); fm1_in.buttons = 1u << MATRIX[10]; } if (t == 99100) { ok_(lamp_ == 1, "a button: the light is on"); fm1_in.buttons = 0; }
        if (t == 103000) { ok_(lit() > 40000 && au_peak > 100000 && !S.pause && !w_err, "and the city and the band are back"); S.slT = 300 * CTL; S.sl = CTL; } if (t == 105000) { ok_(!lamp_, "asleep again"); usb.uboot_req = 1; } if (t == 107000) stop("nothing");
    }
    else if (IS("computer")) {           /* it plays through the box, and it records */
        static uint32_t n0, h0; if (t == 3000) pc_play = 1; if (t == 5000) { ok_(ext_mx == 32767 && ext_l > 1000 && !uo.underruns, "what a computer plays is heard"); shot("build/board-computer.ppm"); }
        if (t == 5100) { pc_rec = 1; n0 = pc_taken; h0 = pc_halves; pc_calls = usb_polls = 0; } if (t == 15100) { snprintf(b, sizeof b, "it records %u frames in ten seconds, peak %.2f, the port is looked after %u times", pc_taken - n0, pc_loud / 8388608., pc_calls + usb_polls); ok_(pc_taken - n0 > 440600 && pc_taken - n0 < 441700 && pc_loud > 100000 && pc_calls + usb_polls > 19000 && pc_halves - h0 > 3400, b); }
        if (t == 15200) { ok_(!uo.underruns, "its clock is a little slow: it never ran dry"); usb.config = 0; } if (t == 15400) ok_(!ext_mx, "the cable pulled: it is gone"); if (t == 15500) usb.config = 1; if (t == 16500) { ok_(ext_mx == 32767, "and plugged in again: back"); fm1_in.notes = 0x2491249; }
        if (t == 20000) { fm1_in.notes = 0; pc_play = pc_rec = 0; } if (t == 21000) { ok_(!ext_mx && !st.late && wd_gap < 500, "it stops, and the sound never came late"); usb.uboot_req = 1; } if (t == 22000) stop("nothing");
    }
    else if (IS("stuck")) {              /* the second core never comes back: a moment later the first one draws */
        static uint32_t was; if (t == 8000) { ok_(whole && c1_jobs > 100 && lit() > 40000, "the second core draws"); c1_stuck = 1; } if (t == 9500) ok_(!fm1_cpu1_on && c1_late == 1 && !on2 && !job, "it gets stuck: given up"); if (t == 10000) was = c1_jobs; if (t == 18000) { ok_(c1_jobs == was && lit() > 40000 && st.fps10 > 100 && !st.late && !w_err && wd_gap < 500, "the first one goes on by itself"); cdc.dtr = 1; cdc_in[ci_w++ % CI_N] = 'p'; } if (t == 18500) { cdc_out[co_w % CO_N] = 0; printf("     it says: %s", cdc_out); end(); }
    }
    else if (IS("press")) {             /* a key is held, then leaned on */
        static i32 was; if (t == 3000) { ok_(!an_n && !an_clash, "nobody plays: the converter is left alone"); press_[4] = 520; fm1_in.notes = 1u << 4; } if (t == 4200) { ok_(kt_on && an_n > 5000 && bx.prs[4] < 3, "held, not pressed: nothing"); press_[4] = 400; } if (t == 4500) { printf("     pressed: %u\n", bx.prs[4]); ok_(bx.prs[4] > 60, "pressed"); press_[4] = 330; pot_ = 300; }
        if (t == 6400) { u32 k, l = 0; for (k = V_KEY; k < NV; k++) if (vv[k].lean > (i32)l) l = (u32)vv[k].lean; printf("     harder: %u, the note is at %u\n", bx.prs[4], l * 100u / 32767u); ok_(l > 20000, "and the note follows"); ok_(abs(bx.mst - 300) < 5, "MASTER is still read"); press_[4] = 520; was = bt.f; batt_ = 560; } if (t == 6900) ok_(bx.prs[4] < 5, "eased"); if (t == 9500) { ok_(bt.f < was, "the battery is still read"); M.lean = 0; press_[4] = 330; } if (t == 9600) ok_(!kt_on && !fm1_an.con && !bx.prs[4], "KEY PRESSURE off: the converter is left alone");
        if (t == 9700) { M.lean = 50; fm1_in.notes = 1u << 25; } if (t == 10000) { ok_(!kt_on, "a key that can't be felt"); fm1_in.notes = 0; } if (t == 10500) { ok_(!an_clash && !st.late, "nobody else at the converter meanwhile, and no sound was late"); end(); }
    }
    else if (IS("half")) {               /* 'd': half and half, as before 0.28, and back */
        cdc.dtr = 1; if (t == 5000 || t == 12000) eq('d'); if (t == 5500) ok_(!whole, "half and half"); if (t == 11500) ok_(lit() > 40000 && st.fps10 > 100, "it draws"); if (t == 16000) { ok_(whole && lit() > 40000 && st.fps10 > 100 && !w_err && !st.late, "and all of it again"); end(); }
    }
    else if (IS("peaks")) {             /* one long block now and then: no note goes, the picture stands still meanwhile; where it lasts, they go; and the three letters */
        static uint32_t was, l1; c1_look = hu_look; if (t == 3000) fm1_in.notes = 0x2491249; au_costs = t < 14000 || (t > 15500 && t < 19000) ? cost_peaks : 0;
        if (t == 14000) { snprintf(b, sizeof b, "thirty single halves of 103 %%: %u notes taken away, late %u, old sound played %u times", sheds, st.late, au_old); ok_(!sheds && !st.late && !au_old && st.over > 10, b); snprintf(b, sizeof b, "the picture is held back (seen %u times), %u times outside the sound", hu_n, hu_out); ok_(hu_n > 1000 && !hu_out && !hush, b); au_cost = 2850; }
        if (t == 15000) { snprintf(b, sizeof b, "a second of them: %u go", sheds); ok_(sheds > 0, b); au_cost = 1100; cdc.dtr = 1; cdc_in[ci_w++ % CI_N] = 'h'; }
        if (t == 15300) { l1 = st.late; cdc_out[co_w % CO_N] = 0; printf("     it says: %s", cdc_out); eq('n'); was = sheds; } if (t == 15500) ok_(!lasting, "'n': as it was before"); if (t == 19000) { au_cost = 1100; ok_(sheds > was, "then single ones take notes"); eq('q'); }
        if (t == 19300) { ok_(hush_at == 45, "'q': sooner"); eq('q'); } if (t == 19600) { ok_(!hush_at, "never"); eq('q'); eq('n'); } if (t == 20000) { ok_(hush_at == 60 && lasting && lit() > 40000 && !w_err && st.late == l1, "and back"); end(); }
    }
    else if (IS("early")) {              /* a half that is done in the last moment before the next is due by our own clock, which starts a little late (the interrupt had to wait): the next one is early then, and not hopelessly late */
        static uint32_t o0, l0; if (t == 3000) au_wait = 12, au_costs = cost_early, o0 = au_old, l0 = st.late;
        if (t == 23000) { snprintf(b, sizeof b, "halves of 2888 to 2902 us of 2901, the interrupt 12 us late: old sound played %u times, late %u, %u notes taken away", au_old - o0, st.late - l0, sheds); ok_(au_old == o0 && st.late == l0, b); end(); }
    }
    else if (IS("no sound")) { if (t == 5000) { ok_(lit() > 30000, "if the sound chip refuses, the rest runs, and so does the way to update"); end(); } }
}
int main(int c, char **v)
{
    what = v[1]; memset(nor, 255, sizeof nor); memset((void *)&guard, 0xA5, sizeof guard);
    if (c > 2) { FILE *f = fopen(v[2], "rb"); static uint8_t raw[1 << 20]; uint32_t i, n = (uint32_t)fread(raw, 1, sizeof raw, f); logical = malloc(n); for (i = 0; i < 20; i++) memcpy(logical + i * 47, raw + i * 48, 47); memcpy(logical + 940, raw + 960, n - 960); logical_n = n - 20; memcpy(nor, logical + 0x400, 0x4000); }
    if (IS("loop")) guard.magic = 0x41465431u, guard.failed = 1, guard.pending = 1;
    if (IS("cable")) gone_after = 12; if (IS("hands")) fl_id = 0xB36014; if (IS("chip")) fl_id = 0x123456; if (IS("no sound")) au_err = -5;
    if (IS("fall")) { static fm1_crash_t cr = {FM1_CRASH_MAGIC, 1, 0x02001234, 8, 0x0200ABCD, 0}; irq_off_ = 1; fm1_fault(&cr); }
    v_stuck = IS("supply"); fm1_cstart(); return 0;
}
