/* a keyboard plugged into the box: fm1/main.c, from power-on, on the make-believe FM-1 (test/board/), with felucca-bsp's real chip/usb.c and usb_host.c, and at the other end of the cable the keyboard, the hub and the memory stick of that project's own test (tests/usb_host_test.c, MPL-2.0; test/keyboard.sh takes them out of it) */
#include "../fm1/main.c"
void isr_timer5(void) {} void isr_alnk0(void) {}
static int bad; static uint32_t t_ms, wasms, froze, much, m0, m1; static const char *over_;
static void ok_(int ok, const char *s) { printf("  %s a keyboard: %s\n", ok ? "ok  " : "FAIL", s); bad += !ok; }
static void end(void) { printf("     %u ms, watchdog fed at most %u ms apart, sound late %u, the longest the screen stood still %u ms\n", t_ms, wd_gap, st.late, much); ok_(!st.late && wd_gap < 500 && !w_err, "the sound never came late, the watchdog never waited"); fflush(stdout); _Exit(bad != 0); }
static void stop(const char *why) { if (over_) { ok_(!strcmp(why, over_), "OCT- and OCT+ held for five seconds still lead to the update mode"); end(); } printf("it stopped: %s\n", why); bad++; end(); }
static void says(uint32_t st_, uint32_t a, uint32_t b) { uint8_t *q = rx_q[rx_head % 8]; q[0] = (uint8_t)(st_ >> 4); q[1] = (uint8_t)st_; q[2] = (uint8_t)a; q[3] = (uint8_t)b; rx_n[rx_head % 8] = 4; rx_head++; }
static void plug(int d) { root = d; line_state = d >= 0; if (d < 0) { rx_tail = rx_head; dflt = 0; for (int i = 0; i < NDEV; i++) dev[i].addr = 0, dev[i].in_default = 0; } }
#define OCT 1u
#define FX (1u << 2)
static void shot(const char *f) { FILE *o = fopen(f, "wb"); int i; fprintf(o, "P6 240 240 255\n"); for (i = 0; i < 57600; i++) { unsigned v = seen[i]; unsigned char c[3] = {(unsigned char)((v >> 11) * 255 / 31), (unsigned char)((v >> 5 & 63) * 255 / 63), (unsigned char)((v & 31) * 255 / 31)}; fwrite(c, 1, 3, o); } fclose(o); }
static void one_ms(uint32_t t)
{
    static uint32_t r = 5, froze_n, held; char b[160]; if (t > 1500) { static uint32_t n, at; if (F.n != n) { if (at && t - at > much) much = t - at; n = F.n; at = t; } }
    if (S.freeze) froze++;
    if (uh.run) deliver_rx();                                          /* (the wire: what is waiting goes over when the box has asked for it) */
    if (t == 1500) st.late = 0;                                       /* (one while it starts: the port is set up before the first sound) */
    if (t == 2000) { ok_(!uh.on && usb.up && !usb_want, "switched on, the port is for a computer"); fm1_in.buttons = OCT; } if (t == 2700) { ok_(ui_is() == UI_ALL, "OCT- held: everything as it is set"); fm1_in.buttons = OCT | FX; } if (t == 2800) fm1_in.buttons = OCT; if (t == 3100) shot("build/keys-looking.ppm");
    if (t == 3200) fm1_in.buttons = 0; if (t == 3400) { ok_(uh.on && !usb.up && usb_want && !M.oct && !froze && !bx.hall, "and FX: now it is for a keyboard; no octave, no held hall by the way"); }
    if (t == 4000) str_on = 1, plug(KBD); if (t == 5000) { snprintf(b, sizeof b, "plugged in: %s, %s", lab.s, usb_who); ok_(usb_is == UB_KEYS && uh.run && !strcmp(usb_who, "TEST KEYS 25") && !strcmp(lab.s, "A KEYBOARD"), b); says(0x90, 60, 100); says(0x90, 64, 90); }
    if (t == 5060) { ok_(M.keys == (1u << 7 | 1u << 11), "two notes play"); says(0x80, 60, 0); says(0x90, 64, 0); } if (t == 5120) { ok_(!M.keys, "and are let go"); says(0xB0, 20, 64); says(0xF8, 0, 0); } if (t == 5180) { ok_(bx.kn[0] == 64, "its controllers turn the knobs"); bx.kn[0] = 0; says(0x90, 67, 80); }
    if (t == 5300) { ok_(M.keys == 1u << 14, "a key is held"); fm1_in.notes = 1; } if (t == 5400) plug(-1); if (t == 5500) { ok_(M.keys == 1u && !uh.run && usb_is == UB_LOOKS && !strcmp(lab.s, "KEYBOARD UNPLUGGED"), "the cable pulled: that key is let go, the box's own is not"); fm1_in.notes = 0; }
    if (t == 6500) { dev[HUB].port_dev[2] = KBD + 1; plug(HUB); } if (t == 8500) { ok_(uh.run && usb_is == UB_KEYS, "behind a hub"); m0 = 0; }
    if (t >= 8600 && t < 12600 && t % 2 == 0 && rx_head - rx_tail < 7) { const uint32_t k = (r = r * 1664525u + 1013904223u) >> 16 & 31u; held ^= 1u << k; says(held >> k & 1u ? 0x90 : 0x80, 40 + k, 100); m0++; }
    if (t >= 12600 && t < 12900 && t % 8 == 0 && held) { const uint32_t k = (uint32_t)__builtin_ctz(held); held &= held - 1u; says(0x80, 40 + k, 0); } if (t == 13000) { snprintf(b, sizeof b, "%u notes in four seconds: none lost, none left over", m0); ok_(!held && !M.keys && !bx.midi && uh.run && m0 > 1500, b); plug(-1); }
    if (t == 14000) plug(STICK); if (t == 15500) { ok_(usb_is == UB_NONE && !strcmp(lab.s, "NOT A MIDI DEVICE"), "a memory stick: it says that this doesn't play"); plug(-1); } if (t == 16000) ok_(usb_is == UB_LOOKS, "pulled out: it looks again");
    if (t == 16500) devctl_ls = 1, plug(KBD); if (t == 17200) { ok_(usb_is == UB_SLOW, "one of the slow kind: it says that it can't take it"); plug(-1); devctl_ls = 0; }
    if (t == 18000) { m1 = much; much = 0; au_peak = 0; bus_dead = 1; plug(KBD); } if (t == 23500) { snprintf(b, sizeof b, "one that never answers: the picture stands still for %u ms, the sound goes on", much); ok_(usb_is == UB_NONE && au_peak > 100000 && much < 4000, b); bus_dead = 0; plug(-1); }
    if (t == 24500) plug(KBD); if (t == 25500) { ok_(usb_is == UB_KEYS, "and after that the keyboard again"); says(0x90, 60, 100); }
    if (t == 25600) fm1_in.buttons = OCT; if (t == 26200) { ok_(M.keys == 1u << 7, "a key is held"); fm1_in.buttons = OCT | FX; } if (t == 26190) shot("build/keys-page.ppm"); if (t == 26300) fm1_in.buttons = OCT; if (t == 26400) fm1_in.buttons = 0; if (t == 26600) { ok_(!uh.on && usb.up && !M.keys && !usb_want, "OCT and FX again: let go, and for a computer"); plug(-1); }
    if (t == 28000) fm1_in.buttons = OCT; if (t == 28600) fm1_in.buttons = OCT | FX; if (t == 28700) fm1_in.buttons = OCT; if (t == 28800) fm1_in.buttons = 0, plug(KBD); if (t == 29900) shot("build/keys-there.ppm"); if (t == 30000) { ok_(usb_is == UB_KEYS, "and back"); over_ = "uboot"; fm1_in.buttons = 3; } if (t == 36000) stop("nothing");
}
static void each_ms(void) { t_ms = (uint32_t)(T_ / 24000u); while (wasms < t_ms) one_ms(++wasms); }
int main(void) { memset(nor, 255, sizeof nor); memset((void *)&guard, 0xA5, sizeof guard); devices_init(); fm1_cstart(); return 0; }
