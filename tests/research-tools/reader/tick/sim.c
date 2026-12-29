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
int main(void) {
    struct R r; speed = 700;
#define ROW(name) printf("%-44s time x%.4f steps/s %6.2f pics/s %6.2f | no step %5.2f%% 2+ %5.2f%% | step %4.1f..%4.1f ms | uneven rms %5.2f worst %5.1f ms | mouse %.4f\n", name, r.ratio, r.sps, r.pps, 100. * zero / 60000, 100. * two / 60000, minlen * 1000, maxlen * 1000, r.jerk, r.worst, given ? got / given : 0)
    struct { const char *n; double m, s, h; int d; } S[] = {{"60, even", 1 / 60., 0, 0, 0}, {"60, jitter 1 ms", 1 / 60., .001, 0, 0}, {"60, jitter 3 ms", 1 / 60., .003, 0, 0}, {"60, 5 % stutters, limiter catches up", 1 / 60., .001, .05, 1}, {"60, 5 % stutters, not made up", 1 / 60., .001, .05, 0}, {"59.94", 1 / 59.94, .0002, 0, 0}, {"57.5", 1 / 57.5, .001, 0, 0}, {"56.5 (rule changes)", 1 / 56.5, .002, 0, 0}, {"66", 1 / 66., .001, 0, 0}, {"67.5 (rule changes)", 1 / 67.5, .002, 0, 0}, {"240", 1 / 240., .0003, 0, 0}, {"75", 1 / 75., .0005, 0, 0}, {"30", 1 / 30., .001, 0, 0}, {"45, jitter 3 ms", 1 / 45., .003, 0, 0}};
    for (unsigned i = 0; i < sizeof S / sizeof *S; i++) { srand(1); mean = S[i].m; sigma = S[i].s; hic = S[i].h; r = run(S[i].d ? jitter : nodebt, 300, 60000, 50); ROW(S[i].n); }
    srand(1); r = run(swing, 300, 60000, 50); ROW("60 and 56 in turns, 120 pictures each"); srand(1); r = run(loadlen, 0, 60000, 50); ROW("240 with loads (60 pictures/s, avg frozen)"); lev = 0;
    refuse = 5; srand(1); mean = 1 / 60.; sigma = .001; hic = .05; r = run(jitter, 300, 60000, 50); ROW("60, 5 % stutters, pass() says -1 one in 5"); mean = 1 / 30.; hic = 0; r = run(nodebt, 300, 60000, 50); ROW("30, pass() says -1 one in 5"); refuse = 0;
    kept = 0; srand(1); mean = 1 / 60.; sigma = .001; hic = .05; r = run(jitter, 300, 60000, 50); ROW("60, 5 % stutters, kept = 0"); kept = 1;
    double H[] = {3000, 7000, 9000, 15900}; for (int i = 0; i < 4; i++) { char b[60]; srand(1); mean = 1 / 60.; sigma = .0003; hic = .01; r = run(jitter, 300, 60000, H[i]); snprintf(b, 60, "60, after %.0f s of play%s", H[i], i == 3 ? " (clock wraps)" : ""); ROW(b); sigma = 0; hic = 0; r = run(jitter, 300, 60000, H[i]); snprintf(b, 60, "60 even, after %.0f s", H[i]); ROW(b); }
    /* on purpose: the best of many repeated patterns */
    speed = 0; double bt = 0, bs = 0, wt = 9; double pt[8], ps[8], pw[8]; int nt = 0, ns = 0, nw = 0; struct R rt = {0}, rs = {0}, rw = {0}; srand(7);
    for (int i = 0; i < 400000; i++) {
        np = 2 + rand() % 5; double sum = 0; for (int k = 0; k < np; k++) sum += pat[k] = .001 + (rand() % 3 ? .034 : .060) * rnd(); if (rand() % 4) { double want = (.0149 + .0028 * rnd()) * np; for (int k = 0; k < np; k++) pat[k] *= want / sum; }
        int bad = 0; for (int k = 0; k < np; k++) if (pat[k] > .066) bad = 1; if (bad) continue; r = run(periodic, 120, 600, 50); double st = r.sps / (r.pps > 60 ? r.pps < 67.6 ? r.pps : 60 : 60);
        if (r.ratio > bt) { bt = r.ratio; memcpy(pt, pat, sizeof pt); nt = np; rt = r; } if (st > bs) { bs = st; memcpy(ps, pat, sizeof ps); ns = np; rs = r; } if (r.ratio < wt) { wt = r.ratio; memcpy(pw, pat, sizeof pw); nw = np; rw = r; }
    }
    printf("on purpose, 400000 patterns: most time x%.4f (%.1f steps/s, %.1f pics/s):", bt, rt.sps, rt.pps); for (int k = 0; k < nt; k++) printf(" %.1f", pt[k] * 1000); printf("\n  most steps %.3f of what is due (%.1f steps/s, %.1f pics/s, time x%.4f):", bs, rs.sps, rs.pps, rs.ratio); for (int k = 0; k < ns; k++) printf(" %.1f", ps[k] * 1000); printf("\n  least time x%.4f (%.1f pics/s):", wt, rw.pps); for (int k = 0; k < nw; k++) printf(" %.1f", pw[k] * 1000); printf("\n");
}
