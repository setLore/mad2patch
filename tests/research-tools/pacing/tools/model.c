/* model.c: when a picture is made, which moment of the game it shows and when a button press is seen, outside the game. cc -O2 -o model model.c -lm
 * tick()'s arithmetic, draw()'s part of the way and wait() are copied from swarm/pacing/taken/mad2patch.c word for word; the clock, the sleep, the game's work, the graphics card and the screen around them are made up here.
 * model NAME=VALUE ...: one line. cap=240 vsync=0 hz=60 secs=600  tick=0.6 draw=2 (ms, the processor's work for a step and for a picture) noise=0.15 (share) spike=0.002:3 (how often: how many times as long) costs=FILE (ms per picture, from a log)
 *   gpu=1 (ms a picture on the card) queue=3 (pictures the processor may be ahead) buffers=1 (back buffers) hitch=EVERY s:FROM ms:TO ms  miss=EVERY s (VSync: a picture misses its moment)  sleep=0 proton 1 half ms timer 2 one ms 3 15.6 ms
 *   query=0 none, 1 wait for the last picture, 2 for the one before it   phase=0 as it is, 1 with the change   win=0.0148:0.0158:0.0172:0.0178   smooth=1   seed=1   dump=N first pictures */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long s64; typedef unsigned u32;
#define TICK (1.0 / 60)
static double T;                                                   /* the real time */
static double now(void) { return floor(T * 1e7) * 1e-7; }          /* QueryPerformanceCounter, 10 MHz as on Windows 10 */
static unsigned long long rs = 88172645463325252ull; static double rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (rs >> 11) * (1.0 / 9007199254740992.0); }
static double gauss(void) { return sqrt(-2 * log(1 - rnd())) * cos(6.283185307179586 * rnd()); }
static double cap = 240, hz = 60, secs = 600, c_tick = 0.6, c_draw = 2, noise = 0.15, spike_p = 0.002, spike_x = 3, gpu = 1, h_every, h_lo, h_hi, miss; static int vsync, queue = 3, buffers = 1, sleeps, query, phase, smooth = 1, dump; static double W[4] = { 0.0148, 0.0158, 0.0172, 0.0178 };
static double *costs; static int n_costs, i_costs;

/* ---- from mad2patch.c */
static int MOST = 4, orig, aim; static double est; static double base, last, avg = TICK; static int fast, drawn = 1, kept = 1, limit = 1, switches; static u32 ticks;
static double game, step_len, read_at[1 << 20], clock_was; static int n_read; static float part;
static double work(double ms) { double f = 1 + noise * gauss(); if (f < 0.4) f = 0.4; if (rnd() < spike_p) f *= spike_x; return ms * 1e-3 * f; }
static void step(double len) { if (n_read < 1 << 20) read_at[n_read++] = T; double g = len; if (g < 1 / 120.0) g = 1 / 120.0; if (g > 1 / 20.0) g = 1 / 20.0; game += g; step_len = g; T += work(c_tick); }
static double room, room_new = 1; static int room_n;      /* phase=1 */
static void tick(void) {
    double t = now(), f = t - last; last = t;
    if (est) { if (f > 0 && f < 0.25) avg += (f > avg ? 1 : -1) * est * 1e-6; } else      /* est=30: the usual length (as many longer as shorter), 30 us a picture */
    if (f > 0 && f < 0.25) avg += ((f < 0.035 ? f : 0.035) - avg) * 0.05;
    int fit = avg < (fast ? W[1] : W[0]) || (kept && avg > (fast ? W[2] : W[3])); if (fast != fit) { fast = fit; base = t - TICK; switches++; }
    if (orig) { ticks++; double c = T; step(c - clock_was); clock_was = c; fast = 0; return; }      /* the game without the DLL */
    double due = t - base; int n = (int)(due / TICK + (fast ? 0 : 0.5));
    if (!limit || !drawn || due > 0.25 || (n > 1 && !kept) || (!fast && n < 2)) { base = t; drawn = 0; ticks++; double c = T; step(c - clock_was); clock_was = c; return; }      /* the game's own clock: since the step before */
    if (n < 1) return;
    if (n > MOST) { n = MOST; base = t; } else base = fast ? base + n * TICK : t;
    drawn = 0;
    for (int i = 0; i < n; i++) { ticks++; clock_was = T; step(TICK); }
}
static void nap_for(double nap) {      /* a sleep that comes back late */
    double end = T + nap;
    if (sleeps == 0) end += 0.00005 - 0.00002 * log(1 - rnd()); else if (sleeps == 1) end = ceil(end / 0.0005) * 0.0005 + 0.00003 - 0.00002 * log(1 - rnd()); else { double g = sleeps == 2 ? 0.001 : 0.015625; end = ceil(end / g) * g + 0.00003 - 0.00002 * log(1 - rnd()); }
    if (rnd() < 0.0005) end += 0.003 * rnd(); T = end;
}
static double spun, slept;
static void wait(void) {
    static double due, slack = 0.002; double p = 1.0 / cap, t = now(), left;
    if (t - due > p || due - t > 2 * p) due = t;      /* too late to catch up */
    while ((left = due - (t = now())) > 0) {
        double nap = left - slack; if (nap < 0.0002) { spun += 1e-7; T += 1e-7; continue; }
        double a = T; nap_for(nap); slept += T - a;
        double late = now() - t - nap; if (late > slack) slack = late < 0.002 ? late : 0.002; else slack += (late - slack) * 0.02; if (slack < 0.0001) slack = 0.0001;
    }
    due += p;
    if ((phase & 1) && fast) { static int q_cap; static double q; if (q_cap != (int)cap) { int a = q_cap = (int)cap, b = 60; while (b) { int c = a % b; a = b; b = c; } q = a / (cap * 60); }      /* the change: see wait() in src/mad2patch.c */
        double x = (base - due) / q; x -= floor(x); x -= 0.1; if (x > 0.5) x -= 1; due += x * q * 0.05; }
}
/* ---- */

struct pic { double begin, given, done, shown, game, stamp; u32 ticks; float a; int mode; }; static struct pic *pics; static int n_pics;
static int cmp(const void *a, const void *b) { double x = *(double *)a - *(double *)b; return x < 0 ? -1 : x > 0; }
static double pct(double *v, int n, double p) { return n ? v[(int)(p * (n - 1))] : 0; }
int main(int argc, char **argv) {
    int seed = 1; char *file = 0; for (int i = 1; i < argc; i++) { char *v = strchr(argv[i], '='); if (!v) return 1; *v++ = 0;
#define O(n, x) if (!strcmp(argv[i], n)) x
        O("cap", cap = atof(v)); O("vsync", vsync = atoi(v)); O("hz", hz = atof(v)); O("secs", secs = atof(v)); O("tick", c_tick = atof(v)); O("draw", c_draw = atof(v)); O("noise", noise = atof(v)); O("spike", sscanf(v, "%lf:%lf", &spike_p, &spike_x)); O("gpu", gpu = atof(v)); O("queue", queue = atoi(v)); O("buffers", buffers = atoi(v));
        O("hitch", sscanf(v, "%lf:%lf:%lf", &h_every, &h_lo, &h_hi)); O("miss", miss = atof(v)); O("sleep", sleeps = atoi(v)); O("query", query = atoi(v)); O("phase", phase = atoi(v)); O("win", sscanf(v, "%lf:%lf:%lf:%lf", W, W + 1, W + 2, W + 3)); O("smooth", smooth = atoi(v)); O("seed", seed = atoi(v)); O("dump", dump = atoi(v)); O("costs", file = v); O("most", MOST = atoi(v)); O("orig", orig = atoi(v)); O("aim", aim = atoi(v)); O("est", est = atof(v)); }
    for (int i = 0; i < seed * 7; i++) rnd();
    if (file) { FILE *f = fopen(file, "r"); double x; costs = malloc(8 << 20); while (f && n_costs < 1 << 20 && fscanf(f, "%lf", &x) == 1) costs[n_costs++] = x; if (!n_costs) return 2; i_costs = (int)(rnd() * n_costs); }
    int most = (int)(secs * 4000) + 1000; pics = calloc(most, sizeof *pics); T = 10; base = last = clock_was = now(); double end = T + secs, next_h = h_every ? T + h_every * (0.5 + rnd()) : 1e18, next_m = miss ? T + miss * (0.5 + rnd()) : 1e18, gpu_free = T, flip = 0, shift = rnd() / hz, busy = 0;
    double begun = 0; ticks = 0; double t_start = T;
    while (T < end && n_pics < most) {
        struct pic *p = pics + n_pics; int k = n_pics;
        if (query && k >= query) { double d = pics[k - query].done; if (d > T) T = d; }
        double c0 = T; p->begin = T; tick();
        float a = (float)(((aim ? now() : last) - base) / TICK);      /* aim=1: the time after the ticks */
        if (a < 0) a = 0; if (a > 1 || !fast || !smooth) a = 1;      /* draw() */
        p->a = a; p->ticks = ticks; p->game = game - (1 - a) * step_len; p->stamp = (n_read ? read_at[n_read - 1] : T) - (1 - a) * step_len; p->mode = fast; double from = T; drawn = 1;
        T += costs ? costs[i_costs = (i_costs + 1) % n_costs] * 1e-3 * c_draw : work(c_draw);
        if (T > next_h) { T += (h_lo + (h_hi - h_lo) * rnd()) * 1e-3; next_h = T + h_every * (0.5 + rnd()); } if (vsync && T > next_m) { T += 1.05 / hz; next_m = T + miss * (0.5 + rnd()); }
        /* the card: starts when the first commands arrive, needs the picture before to be done, and with VSync a free buffer */
        double s = from + 0.0003 > gpu_free ? from + 0.0003 : gpu_free; if (vsync && k >= buffers && pics[k - buffers].shown > s) s = pics[k - buffers].shown;
        p->done = s + work(gpu); if (p->done < T) p->done = T; gpu_free = p->done; p->given = T;
        if (vsync) { double v = ceil((p->done - shift) * hz) / hz + shift; if (v < flip + 0.5 / hz) v = flip + 1 / hz; if (v < p->done) v += 1 / hz; p->shown = flip = v; } else p->shown = p->done;
        if (k >= queue) { double q = pics[k - queue].shown; if (q > T) T = q; }      /* Present: only so many pictures ahead */
        busy += T - c0; if (cap > 0) wait(); n_pics++;
    }
    double dur = T - t_start, age = 0, held = 0; for (int i = 60; i + 1 < n_pics; i++) { double h = pics[i + 1].shown - pics[i].shown; age += h * (pics[i].shown + h / 2 - pics[i].stamp); held += h; } age *= 1e3 / held;      /* how old is what is on the screen, on average over the time */
    int n0 = 60 < n_pics / 10 ? 60 : n_pics / 10;
    /* evenness: time of the game shown against the time on the screen; its slow part (a drift, 0.5 s) is taken out */
    double *e = malloc(8 * n_pics), *j = malloc(8 * n_pics); int nj = 0; double sum = 0, m = 0, off = 0; for (int i = n0; i < n_pics; i++) { e[i] = pics[i].game - pics[i].shown; }
    double rms = 0; m = e[n0]; for (int i = n0 + 1; i < n_pics; i++) { double d = (pics[i].game - pics[i - 1].game) - (pics[i].shown - pics[i - 1].shown); j[nj++] = fabs(d) * 1e3; rms += d * d; sum += pics[i].a; } rms = sqrt(rms / nj) * 1e3; qsort(j, nj, 8, cmp);
    /* a press at any moment: the first step that reads it, the first picture that shows any of it (5 %), the first that shows all of it */
    double *any = malloc(8 * (int)(secs * 1000 + 10)), *all = malloc(8 * (int)(secs * 1000 + 10)); int np = 0, ks = 0, ka = n0, kb = n0; double am = 0, lm = 0;
    for (double x = pics[n0].begin; x < T - 1; x += 0.00097) {
        while (ks < n_read && read_at[ks] < x) ks++; if (ks >= n_read) break; u32 K = ks + 1;
        while (ka < n_pics && !(pics[ka].ticks > K || (pics[ka].ticks == K && pics[ka].a > 0.05f))) ka++; while (kb < n_pics && !(pics[kb].ticks > K || (pics[kb].ticks == K && pics[kb].a > 0.95f))) kb++;
        if (kb >= n_pics) break; any[np] = (pics[ka].shown - x) * 1e3; all[np] = (pics[kb].shown - x) * 1e3; am += any[np]; lm += all[np++]; }
    qsort(any, np, 8, cmp); qsort(all, np, 8, cmp);
    for (int i = 0; i < dump && i < n_pics; i++) printf("%4d begin %8.4f given %8.4f shown %8.4f ticks %4u a %.3f mode %d game-shown %7.2f\n", i, (pics[i].begin - 10) * 1e3, (pics[i].given - 10) * 1e3, (pics[i].shown - 10) * 1e3, pics[i].ticks, pics[i].a, pics[i].mode, e[i > n0 ? i : n0] * 1e3);
    printf("%7.2f pict/s %8.4f steps/s game %8.5f | uneven rms %5.2f 95%% %5.2f 99%% %5.2f max %5.1f ms | mean a %.3f | press->any %5.1f (95%% %5.1f) all %5.1f (95%% %5.1f) age %5.1f ms | modes %4d | spin %4.1f%% sleep %4.1f%%\n", n_pics / dur, ticks / dur, game / dur, rms, pct(j, nj, .95), pct(j, nj, .99), pct(j, nj, 1), sum / nj, am / np, pct(any, np, .95), lm / np, pct(all, np, .95), age, switches, 100 * spun / dur, 100 * slept / dur);
    return 0;
}
