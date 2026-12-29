/* pattern.c: tick() of mad2patch.c (rule copied by hand, state 05:24) and the original (one step per picture, 1/120..1/20 s) on made-up picture times. No game.
 * pattern search MAXPERIOD [LOFPS HIFPS]   : which repeating pattern of picture times makes the game fastest, per rule
 * pattern show ms ms ms ...                : one pattern, all rules
 * pattern noise MEAN_MS P LATE_LO LATE_HI  : 60 fps with a limiter that catches up; with chance P a picture is late, its work taking LATE_LO..LATE_HI ms
 * Rules: 0 original, 1 DLL now, 2 DLL with "honest base" near 60 (proposal) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define TICK (1.0/60)
struct st { double last, avg, base, core, game; long steps, sw; int fast, longest; };
static double clampd(double x) { return x < 1.0/120 ? 1.0/120 : x > .05 ? .05 : x; }
static void turn(struct st *s, double t, int rule) {
    if (!rule) { s->game += clampd(t - s->core); s->core = t; s->steps++; return; }
    double f = t - s->last; s->last = t;
    if (f > 0 && f < .25) s->avg += ((f < .035 ? f : .035) - s->avg) * .05;
    int fit = s->avg < (s->fast ? .0158 : .0148) || s->avg > (s->fast ? .0172 : .0178);
    if (s->fast != fit) { s->fast = fit; s->sw++; if (rule == 1) s->base = t - TICK; }
    double due = t - s->base; int n = (int)floor(due / TICK + (s->fast ? 0 : .5) + 1e-9);
    if (rule == 1) {
        if (due > .25 || (!s->fast && n < 2)) { s->base = t; s->game += clampd(t - s->core); s->core = t; s->steps++; return; }
        if (n < 1) return;
        if (n > 4) { n = 4; s->base = t; } else s->base = s->fast ? s->base + n * TICK : t;
        s->game += n * TICK; s->steps += n; s->core = t; return;
    }
    /* rule 2: base = the moment up to which the game has been played; it never runs ahead of the clock by more than the rounding of one picture, and the next step makes up for it */
    if (due > .25) { s->base = t; s->game += .05; s->core = t; s->steps++; return; }
    if (!s->fast && n < 2) { if (due < 1.0/120 - 1e-4) return; s->base = t; s->game += clampd(due); s->core = t; s->steps++; return; }
    if (n < 1) return;
    if (n > 4) { n = 4; s->base = t; } else if (s->fast || n * TICK > due) s->base += n * TICK; else s->base = t;
    s->game += n * TICK; s->steps += n; s->core = t;
}
static double run(const double *p, int k, int rule, double *steps, long *sw, int *mode) {
    struct st s = { .avg = TICK, .base = 0 }; double t = 0, t1 = 0, g1 = 0; long n1 = 0, w1 = 0; int fast = 0, all = 0;
    for (int i = 0; i < 1200; i++) { t += p[i % k]; turn(&s, t, rule); if (i == 599 / k * k) { t1 = t; g1 = s.game; n1 = s.steps; w1 = s.sw; } else if (i > 600) { all++; fast += s.fast; } }
    if (steps) *steps = (s.steps - n1) / (t - t1); if (sw) *sw = s.sw - w1; if (mode) *mode = 100 * fast / all; return (s.game - g1) / (t - t1);
}
static void show(const double *p, int k) {
    double sum = 0; for (int i = 0; i < k; i++) sum += p[i];
    printf("pictures of"); for (int i = 0; i < k; i++) printf(" %.1f", p[i] * 1000); printf(" ms = %.1f fps:", k / sum);
    for (int r = 0; r < 3; r++) { double st; long sw; int m; double g = run(p, k, r, &st, &sw, &m); printf("  %s x%.3f (%.1f steps/s%s)", r == 0 ? "original" : r == 1 ? "| DLL now" : "| proposal", g, st, r ? m > 90 ? ", 60 steps/s rule" : m < 10 ? ", near-60 rule" : ", changing" : ""); } puts("");
}
int main(int c, char **v) {
    if (c > 2 && !strcmp(v[1], "show")) { double p[40]; int k = 0; for (int i = 2; i < c && k < 40; i++) p[k++] = atof(v[i]) / 1000; show(p, k); return 0; }
    if (c > 2 && !strcmp(v[1], "search")) {
        static const double G[] = { 1, 3, 5, 7, 8.4, 10, 12, 14, 16.7, 20, 24.8, 25.2, 27, 30, 33, 35, 41.8, 46, 50.2, 58.5, 66.7, 80 }; enum { N = sizeof G / sizeof *G };
        double lo = c > 3 ? atof(v[3]) : 0, hi = c > 4 ? atof(v[4]) : 1e9;
        for (int k = 1; k <= atoi(v[2]); k++) for (int r = 0; r < 3; r++) {
            double best = 0, bp[8] = { 0 }; long all = 1; for (int i = 0; i < k; i++) all *= N;
            for (long q = 0; q < all; q++) { double p[8], sum = 0; long x = q; for (int i = 0; i < k; i++) { p[i] = G[x % N] / 1000; sum += p[i]; x /= N; } if (k / sum < lo || k / sum > hi || (k > 1 && p[0] < p[1])) continue; double g = run(p, k, r, 0, 0, 0); if (g > best) { best = g; memcpy(bp, p, sizeof bp); } }
            if (best) { printf("period %d, fastest for %s: ", k, r == 0 ? "the original" : r == 1 ? "the DLL now" : "the proposal"); show(bp, k); }
        }
        return 0;
    }
    if (c > 5 && !strcmp(v[1], "noise")) {      /* a limiter at MEAN ms that catches up (as wait() and DXVK's do) */
        double p = atof(v[2]) / 1000, P = atof(v[3]), lo = atof(v[4]) / 1000, hi = atof(v[5]) / 1000;
        for (int r = 0; r < 3; r++) { struct st s = { .avg = TICK }; srand(7); double t = 0, due = 0, real0 = 0; for (long i = 0; i < 400000; i++) { double work = rand() / (RAND_MAX + 1.0) < P ? lo + (hi - lo) * (rand() / (RAND_MAX + 1.0)) : .003; t += work; if (t - due > p || due - t > 2 * p) due = t; if (t < due) t = due; due += p; turn(&s, t, r); }
            printf("%s: game x%.4f, %.2f steps/s, %ld changes of rule\n", r == 0 ? "original" : r == 1 ? "DLL now " : "proposal", s.game / (t - real0), s.steps / t, s.sw); }
        return 0;
    }
    return 1;
}
