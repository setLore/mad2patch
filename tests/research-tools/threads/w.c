/* w.c: how long is an entry visible as "there" but still empty? The same two writes as igObjectList::append (igCore 0x5fd57: number, 0x5fd5a: entry) on one core, the main thread's look (0x40901, 0x4091d, 0x40920) on another, at random
 * moments about 1 us apart. Prints the chance per look and push, as a time in ns (that times looks per second = chance per push). arg: order (0 the game's, 1 the fix), seconds */
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <x86intrin.h>
#include <time.h>
struct list { unsigned pad[2]; volatile unsigned n; unsigned cap, x; void *volatile *volatile data; char fill[232]; } __attribute__((aligned(256))); static struct list L; static void *volatile items[64] __attribute__((aligned(256)));
static volatile int stop; static int order; static unsigned long pushes, looks, empty, seen; static double ghz;
static void pin(int c) { cpu_set_t s; CPU_ZERO(&s); CPU_SET(c, &s); pthread_setaffinity_np(pthread_self(), sizeof s, &s); }
static void spin(unsigned long c) { unsigned long t = __rdtsc(); while (__rdtsc() - t < c) _mm_pause(); }
static void *look(void *x) { pin(4); unsigned r = 1; while (!stop) { r = r * 1103515245 + 12345; spin(ghz * (500 + (r >> 16) % 1000)); looks++;
    if (L.n > 0) { void *p = L.data[0]; seen++; if (!p) empty++; } } return 0; }
int main(int c, char **v) {
    order = atoi(v[1]); double secs = atof(v[2]); struct timespec a, b; unsigned long t = __rdtsc(); clock_gettime(CLOCK_MONOTONIC, &a); do clock_gettime(CLOCK_MONOTONIC, &b); while (b.tv_nsec - a.tv_nsec + 1e9 * (b.tv_sec - a.tv_sec) < 1e8); ghz = (__rdtsc() - t) / 1e8;
    L.data = items; pin(2); pthread_t p; pthread_create(&p, 0, look, 0); unsigned r = 7; t = __rdtsc();
    while (__rdtsc() - t < secs * ghz * 1e9) { r = r * 1103515245 + 12345; spin(ghz * (3000 + (r >> 16) % 3000));
        if (order) __asm__ volatile("mov %2, (%1)\n movl $1, (%0)" : : "r"(&L.n), "r"(items), "r"((void *)&L) : "memory"); else __asm__ volatile("movl $1, (%0)\n mov %2, (%1)" : : "r"(&L.n), "r"(items), "r"((void *)&L) : "memory");
        pushes++; spin(ghz * 2000); L.n = 0; spin(ghz * 1500); items[0] = 0; }
    stop = 1; pthread_join(p, 0); printf("order %d: %lu pushes, %lu looks, %lu saw an entry, %lu saw an EMPTY one -> open for %.2f ns per push\n", order, pushes, looks, seen, empty, empty / (double)pushes * (secs * 1e9 / looks)); }
