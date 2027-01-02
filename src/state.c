/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
#define BLK 64
#define CTL 689                          /* blocks a second */
typedef int32_t i32; typedef uint32_t u32; typedef int64_t i64; typedef uint8_t u8; typedef int16_t i16; typedef uint16_t u16; typedef int8_t i8;
/* what the box says and shows, set by the buttons and knobs (box.c), drawn by the picture (pic.c, over.c) from its copy */
enum { UI_NOW, UI_ALONE, UI_BAND, UI_CITY, UI_POWER, UI_USB, UI_OWN, UI_ALL, UI_N };
#define UI_VOL_S 10                      /* a volume page goes by itself */
#define UI_ALL_S 30                      /* .. and the one with everything on it, which takes longer to read */
static struct { u8 page; i32 vt; i8 vol[8]; u8 pwr[4], hp, row, home, down, undo, nav, at; i32 rt; u8 svol[8]; } ui = {0, 0, {0}, {50, 50, 50, 50}, .svol = {100, 100, 100, 100, 100, 100, 100, 100}};      /* hp: the button that is held and shows its page, + 1; row, rt: the value that was turned last, and for how long yet it stands out; home: HOME is held and says what the keys do.  pwr: how HOME's punches are set, 0..100 each: how much, how fast, how gradually they come and go, a blackout's steps (power.c); nav: the menu is up, and which page of it, + 1; at: the line on its last page (menu.c) */
static struct { u32 btn, held, helped, lat, eat, keys, midi, pun, down, hb, hk, mb, mk, mp, tap, mpn; i32 kn[4], mst; u8 both, tune, left, hall, prs[27], mpr[27]; } bx;      /* (hb, hk: the buttons and keys under the hands; mb, mk, mp: buttons, keys and punches that come by MIDI; pun: keys that punch and don't play; lat: those that go on without a finger; eat: a key that has just taken one back; tap: those that went down on the menu's page of effects; prs, mpr: how hard each key is pressed that is down, 0..127, under the hands and by MIDI; mpn: which of mpr may be more than 0) */
static i32 bat_ = -1;                    /* the battery, 0..100; 101: the FM-1 hangs on a computer; -1: nobody knows. The neon sign shows it (pic.c), fm1/main.c measures it */
/* the USB port: for a computer, or, when it is asked for (OCT- or OCT+ held, and FX), for a keyboard or the like that is plugged into the box. It gives no power: they need their own. Always for a computer when it is switched on */
enum { UB_LOOKS, UB_KEYS, UB_NONE, UB_SLOW };
static volatile u8 usb_can, usb_want, usb_is, usb_say; static char usb_who[25];      /* can: there is such a port (not in the browser); want: the box asks (box.c); is, who, say: what there is, and that it is new (fm1/main.c) */
static volatile u8 mid_want;             /* what is played goes out over USB as notes, for something else to play (box.c out_goes). Off when it is switched on */
static i32 extv = 4096; static u8 ext_vol = 100;      /* how loud the computer is that plays over USB, 0..150 as the other volumes; 4096: as it is mixed */
#define REC_VOL 26000                    /* and how loud it is for the computer that records */
static i32 pw_fade(u32 v) { return v < 50 ? 1 + (i32)v * 13 / 50 : 14 + ((i32)v - 50) * 46 / 50; }            /* tenths of a second until it is gone: 0.1, 1.4, 6. It comes in a third of that */
static i32 pw_step(u32 v) { return v < 50 ? 5 + (i32)v * 15 / 50 : 20 + ((i32)v - 50) * 60 / 50; }           /* a blackout, tenths from one part to the next: 0.5, 2, 8 */
static i32 pw_fast(u32 v) { return v < 50 ? 50 + (i32)v : 100 + ((i32)v - 50) * 2; }                         /* of a hundred: half, as it is, twice */
static struct { char s[30]; const char *d; i32 val, t; } lab;      /* the bottom line: a control that was touched */
static void label(const char *s, i32 v) { u32 k; for (k = 0; k < 29 && s[k]; k++) lab.s[k] = s[k]; for (; k < 30; k++) lab.s[k] = 0; lab.d = 0; lab.val = v; lab.t = 30; }
static void label2(const char *s, const char *d) { label(s, -1); lab.d = d; lab.t = 44; }      /* .. and what that is, in a smaller line under it */
