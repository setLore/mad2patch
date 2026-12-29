/* the real text of tick() (cut out of the source by cut.py) in a make-believe game: the game's own clock arithmetic (igInsight 0x5eb0), its lower limit of 1/120 s, the drawing's a, the mouse's shares */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
typedef unsigned char u8; typedef uint32_t u32; typedef int64_t s64;
#define __fastcall
#define F(p,o) (*(float *)((u8 *)(p) + (o)))
#define P(p,o) (*(u8 **)((u8 *)(p) + (o)))
#define ADD(a,b)
#define TIME(a,...) { __VA_ARGS__; }
#define TICK (1 / 60.0)
enum { MOST = 4 };
static double T, T0, base, last, avg = 1 / 60.0; static int limit = 1, drawn, kept = 1, fast, windowed, unseen; static u32 ticks, entered, asked_level, lev;
static u32 level(void) { return lev; } static void asked(void) {} static void hold(double t) { (void)t; } static int sounds(void) { return 1; } static int clips(void) { return 1; }
static void *GetModuleHandleA(const char *n) { (void)n; return 0; } static void *sym(const char *a, const char *b) { (void)a; (void)b; return 0; } static void *hook(void *a, const char *b, int n, void *f) { (void)a; (void)b; (void)n; (void)f; return 0; }
static void (*run_cast)(u8 *); static void cast_update(u8 *a, void *b) { (void)a; (void)b; } static float share = 1;
static u32 timer(void *x) { (void)x; return (u32)(uint64_t)floor((T + T0) * 262144.0); } static double now(void) { return T; }
static double G, Was, Is, lo = 1 / 120.0; static long steps, zero, two, clampd; static u32 seen; static int refuse, refused; static int n_pic;
static void rem(void) { if (seen == ticks) return; Was = seen + 1 == ticks ? Is : G; Is = G; seen = ticks; }
static int pass(u8 *c, u32 id, int final) { (void)c; (void)id; if (refuse && rand() % refuse == 0) { refused++; return -1; } if (final && fast) rem(); return 1; }
static void poses(int n) { (void)n; }
static double speed; static double cnt; static float rest; static double got, given; static double minlen, maxlen;
static void step(u8 *core) {
    T += 1e-6; float nw = (float)(timer(0) * 3.814697265625e-6), old = F(core, 0x38), dt = old > nw ? (float)(16383.999996 - old + nw) : nw - old;
    F(core, 0x38) = nw; F(core, 0x3c) = dt; double d = dt; if (d < lo) { d = lo; clampd++; } G += d; steps++; n_pic++; if (d < minlen) minlen = d; if (d > maxlen) maxlen = d;
    double c = floor(T * speed); float v = (float)(c - cnt); given += v; cnt = c; rest += v; v = (int)(rest / share); rest -= v; got += v; T += 2e-5;
}
#include TICKFILE
static u8 core[256];
struct R { double ratio, sps, pps, jerk, worst; };
static double rnd(void) { return rand() / (RAND_MAX + 1.0); }
static struct R run(double (*len)(int), int warm, int pics, double t0) {
    struct R r = {0}; T = 100; T0 = t0 - 100; base = last = T; avg = 1 / 60.0; fast = 0; drawn = 0; ticks = 1000; seen = 0; G = Was = Is = 0; steps = zero = two = clampd = 0; refused = 0; rest = 0; got = given = 0; cnt = floor(T * speed); minlen = 9; maxlen = 0;
    F(core, 0x38) = (float)(timer(0) * 3.814697265625e-6); double at = T, g0 = 0, tt = 0, sh = 0, J = 0; long s0 = 0;
    for (int k = 0; k < warm + pics; k++) {
        double f = len(k); at += f; if (T < at) T = at; else at = T; n_pic = 0; double t = T; tick(core, 0);
        if (seen != ticks) rem(); double a = (last - base) / TICK; if (a < 0) a = 0; if (a > 1 || !fast) a = 1; double s = a >= 1 ? G : Was + (Is - Was) * a; drawn = 1;
        if (k == warm) { g0 = G; tt = t; s0 = steps; J = 0; zero = two = clampd = 0; minlen = 9; maxlen = 0; } if (k > warm) { double j = (s - sh) - f; J += j * j; if (fabs(j) > r.worst) r.worst = fabs(j); if (!n_pic) zero++; if (n_pic > 1) two++; }
        sh = s; if (k == warm + pics - 1) { r.ratio = (G - g0) / (t - tt); r.sps = (steps - s0) / (t - tt); r.pps = (pics - 1) / (t - tt); r.jerk = sqrt(J / pics) * 1000; r.worst *= 1000; }
    }
    return r;
}
static double pat[8]; static int np; static double periodic(int k) { return pat[k % np]; }
static double gauss(void) { return sqrt(-2 * log(1 - rnd())) * cos(6.283185307 * rnd()); }
static double mean, sigma, hic; static double jitter(int k) { (void)k; static double debt; double f = mean + sigma * gauss() - debt; debt = 0; if (rnd() < hic) { double x = 0.008 + 0.009 * rnd(); f += x; debt = x; } if (f < 0.001) f = 0.001; return f; }
static double nodebt(int k) { (void)k; double f = mean + sigma * gauss(); if (rnd() < hic) f += 0.008 + 0.009 * rnd(); return f < 0.001 ? 0.001 : f; }
static double loadlen(int k) { int m = k % 1400; lev = m >= 1000 && m < 1120; return lev ? 1 / 60.0 + 0.0008 * gauss() : m == 1120 ? 0.12 : 1 / 240.0; }
static double swing(int k) { return (k / 120) & 1 ? 1 / 56.0 : 1 / 60.0; }

int main(void) { /* the same search; whatever looks odd in 600 pictures is measured again over 30000 */
    speed = 0; double pt[8], ps[8]; int nt = 0, ns = 0, again_ = 0; struct R rt = {0}, rs = {0}, r; double bs = 0; srand(11); struct R x; 
    np = 2; pat[0] = .0011; pat[1] = .0013; x = run(periodic, 120, 600, 50); printf("1.1 1.3 ms: 600 pictures (%.2f s) time x%.4f", 600 * .0012, x.ratio); x = run(periodic, 120, 200000, 50); printf(", 200000 pictures (240 s) x%.4f, %.2f steps/s\n", x.ratio, x.sps);
    for (int i = 0; i < 300000; i++) {
        np = 2 + rand() % 5; double sum = 0; for (int k = 0; k < np; k++) sum += pat[k] = .001 + (rand() % 3 ? .034 : .060) * rnd(); if (rand() % 4) { double want = (.0149 + .0028 * rnd()) * np; for (int k = 0; k < np; k++) pat[k] *= want / sum; }
        int bad = 0; for (int k = 0; k < np; k++) if (pat[k] > .066) bad = 1; if (bad) continue; r = run(periodic, 120, 600, 50); double st = r.sps / (r.pps > 60 && r.pps < 67.6 ? r.pps : 60);
        if (r.ratio > 1.002 || st > bs) { r = run(periodic, 120, 30000, 50); again_++; st = r.sps / (r.pps > 60 && r.pps < 67.6 ? r.pps : 60); }
        else continue;
        if (r.ratio > rt.ratio) { rt = r; nt = np; memcpy(pt, pat, sizeof pt); } if (st > bs) { bs = st; rs = r; ns = np; memcpy(ps, pat, sizeof ps); }
    }
    printf("300000 patterns, %d measured again: most time x%.5f (%.1f pics/s):", again_, rt.ratio, rt.pps); for (int k = 0; k < nt; k++) printf(" %.1f", pt[k] * 1000); printf("\nmost steps %.3f of what is due (%.1f steps/s, %.1f pics/s, time x%.4f):", bs, rs.sps, rs.pps, rs.ratio); for (int k = 0; k < ns; k++) printf(" %.1f", ps[k] * 1000); printf("\n");
}
