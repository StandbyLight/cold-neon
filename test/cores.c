/* two cores: what is handed to the FM-1's second core runs on a thread here, truly at the same time, and then late, and then not at all: is every picture the same as with one? cores SEED SECONDS
 * (with -fsanitize=thread: do the two ever touch the same thing? Only touch[], where both only ever write a 1) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdint.h>
typedef void (*job_t)(void *); static job_t jf; static void *ja; static sem_t go_s, done_s; static int how; static unsigned jobs;
static void *second(void *x) { for (;;) { sem_wait(&go_s); jf(ja); sem_post(&done_s); } return x; }
static int job_run(job_t f, void *a) { jobs++; if (how == 0 || (how == 3 && jobs % 3 == 0)) return 0; jf = f; ja = a; if (how != 2) sem_post(&go_s); return 1; }
static int job_wait(void) { if (how == 2) { jf(ja); return 0; } sem_wait(&done_s); return 0; }
#define JOB_RUN(fn, arg) job_run(fn, arg)
#define JOB_WAIT() job_wait()
#include "../web/aft_web.c"
static u32 fnv(u32 h, const void *p, u32 n) { const u32 *q = p; for (n /= 4; n--;) h = (h ^ *q++) * 16777619u; return h; }
int main(int c, char **v) { const u32 seed = atoi(v[1]), S_ = atoi(v[2]); u32 b, g = 2166136261u, d = 0, r; pthread_t t; how = c > 3 ? atoi(v[3]) : 1; sem_init(&go_s, 0, 0); sem_init(&done_s, 0, 0); pthread_create(&t, 0, second, 0); r = seed * 7919u + 1;
 web_dm_seed(seed); web_boot();
 for (b = 0; b < CTL * S_; b++) { if (b > CTL * 3 && b % 40 == 0) { r = r * 1664525u + 1013904223u; const u32 k = r >> 28; if (k < 4) web_buttons(1u << (r >> 8) % 20u); else if (k < 8) web_buttons(0); else if (k == 8) web_keys(1u << (r >> 8) % 24u); else if (k == 9) web_keys(0); else if (k < 14) web_enc((r >> 8) % 6u, (i32)(r >> 12) % 40); if (k == 15) S.point++; }
  tick(); if (draws != d) { d = draws; g = fnv(g, fb, sizeof fb); } }
 printf("seed %u: %u pictures %08x\n", seed, d, g); return 0; }
