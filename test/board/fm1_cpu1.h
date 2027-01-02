/* a make-believe second core. A job is done while the first core looks after other things (after a few looks at whether it is done), or when it is waited for; now and then one is dropped (every 7th, as after a misread), and somebody else
 * has to do it; and it can get stuck (c1_stuck): then it is given up for good */
#pragma once
#include <stdint.h>
#include "fm1_time.h"
typedef void (*fm1_cpu1_fn)(uint32_t);
static int fm1_cpu1_on, c1_stuck, c1_in; static uint32_t fm1_cpu1_gave_up, c1_jobs, c1_dropped, c1_open, c1_left, c1_arg, c1_late; static fm1_cpu1_fn c1_fn;
static void (*c1_look)(void); static void fm1_cpu1_sync(void) { if (c1_look) c1_look(); } static uint32_t fm1_cpu1_stack_used(void) { return 2472; }
static void fm1_cpu1_bar_build(uint32_t b) { (void)b; }
static uint32_t c1_v; static int fm1_cpu1_start(void) { fm1_cpu1_on = 1; c1_v = v14_ * 100 + vsys_; return 0; }
static void fm1_cpu1_stop(void) { fm1_cpu1_on = 0; }
static void c1_does(void) { if (c1_fn) { fm1_cpu1_fn f = c1_fn; c1_fn = 0; c1_in = 1; f(c1_arg); c1_in = 0; } }
static int fm1_cpu1_run(fm1_cpu1_fn fn, uint32_t arg) { if (!fm1_cpu1_on) return 0; if (c1_open) { printf("  FAIL a second job before the first was waited for\n"); return 0; } c1_open = 1; c1_fn = fn; c1_arg = arg; c1_left = c1_jobs % 23u + 1u; if (++c1_jobs % 7u == 0) { c1_dropped++; c1_open = 2; c1_fn = 0; } return 1; }
static int fm1_cpu1_busy(void) { if (c1_open != 1 || !c1_fn) return 0; if (!c1_stuck && --c1_left == 0) { c1_does(); return 0; } return 1; }
static int fm1_cpu1_wait(void) { int r = c1_open == 2 ? -1 : 0; if (c1_open == 1 && c1_fn && c1_stuck) { c1_fn = 0; fm1_cpu1_on = 0; fm1_cpu1_gave_up = 2; c1_late++; r = -1; } else c1_does(); c1_open = 0; return r; }
#include "fm1_time.h"
