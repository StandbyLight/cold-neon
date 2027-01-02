/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Standby Light */
/* The page USB AND MIDI is drawn by one core while the other turns the port over: two threads here. Until 1.1 it then drew a line that isn't there */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <pthread.h>
#include <unistd.h>
#include "../web/aft_web.c"
static volatile int end_; static void *turner(void *x) { while (!end_) usb_want ^= 1u; return x; }
static void fell(int s) { static const char T[] = "  FAIL a line that is not there\nthe USB page: 1 wrong\n"; (void)s; if (write(1, T, sizeof T - 1)) _exit(1); _exit(1); }
int main(void)
{
    pthread_t t; i32 y, n; static u8 on_[15]; signal(SIGSEGV, fell); web_dm_seed(3); web_boot(); for (y = 0; y < 3000; y++) tick(); usb_can = 1; memset(on_, 1, 15); trow = told = on_;
    pthread_create(&t, 0, turner, 0); for (n = 0; n < 20000; n++) for (y = 0; y < 240; y += TH) page_usb(y); end_ = 1; pthread_join(t, 0);
    printf("  ok   drawn %d times while the port is turned over\nthe USB page: 0 wrong\n", n); return 0;
}
