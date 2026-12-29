/* boxtest: the game's own box test (bytes of igSg.dll 0x1a750, put at its own address) against ours (change2.txt), outside the game. Linux, 32 bit, no libraries.
 * boxtest MILLIONS SEED: that many boxes of each kind; prints answers, differences and the time per question */
typedef unsigned u32; typedef unsigned short u16; typedef unsigned char u8; typedef unsigned long long u64;
#include "image.h"      /* made by make.sh: the sections of igSg.dll and igMath's subtract / igVec4f() */
void *memcpy(void *d, const void *s, u32 n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int v, u32 n) { u8 *a = d; while (n--) *a++ = v; return d; }
#include "box.h"
static int sys(int n, int a, int b, int c, int d, int e, int f) { int r; __asm__ volatile("push %%ebp\n mov %7, %%ebp\n int $0x80\n pop %%ebp" : "=a"(r) : "a"(n), "b"(a), "c"(b), "d"(c), "S"(d), "D"(e), "m"(f) : "memory"); return r; }
static int map6(u32 at, u32 n) { u32 v[6] = { at, n, 7, 0x32, -1, 0 }; int r; __asm__ volatile("int $0x80" : "=a"(r) : "a"(90), "b"(v) : "memory"); return r; }
static void put(const char *s) { int n = 0; while (s[n]) n++; int r; __asm__ volatile("int $0x80" : "=a"(r) : "a"(4), "b"(1), "c"(s), "d"(n) : "memory"); }
static void num(u32 x) { char d[12]; int k = 11; d[k] = 0; do d[--k] = '0' + x % 10, x /= 10; while (x); put(d + k); }
static void end(int c) { __asm__ volatile("int $0x80" : : "a"(1), "b"(c)); for (;;); }
static int old(const float *m, const float *lo, const float *hi) { int r; const void *h = hi, *f = (void *)0x1001a750; __asm__ volatile("push %1\n call *%2\n add $4, %%esp" : "=a"(r), "+c"(h), "+d"(f) : "S"(m), "D"(lo) : "memory", "cc", "xmm0"); return r; }
static u64 tick(void) { u32 a, d; __asm__ volatile("lfence\n rdtsc" : "=a"(a), "=d"(d)); return (u64)d << 32 | a; }
static u32 r = 2463534242u; static u32 rnd(void) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }
static float x[4096][24] __attribute__((aligned(16)));
static const float V[] = { 0, -0.0f, 1, -1, 0.5f, -0.5f, 2, -2, 1e-45f, -1e-45f, 3e38f, -3e38f, 1e-20f, 1e20f, 3, 0.1f };
static float unit(void) { return (int)rnd() * (1 / 2147483648.0f); }
static void fill(float *q, int kind, u32 n) {
    for (int i = 0; i < 22; i++) { u32 k = rnd(); if (kind == 1) q[i] = V[k >> 28]; else if (kind == 2) *(u32 *)&q[i] = k; else if (kind == 3) q[i] = (int)(k >> 28) - 8; else if (kind == 4) { q[i] = (int)(k >> 28) - 8; if ((k & 31) == 0) q[i] = V[(k >> 5) & 15]; } else q[i] = unit(); }
    if (kind == 0 || kind == 5) {      /* like the game's: camera with a perspective, boxes of 0.1 .. 30 m at 0 .. 100 m, scaled by 100 */
        float a = unit() * 3.14f, s = a - a * a * a / 6 + a * a * a * a * a / 120, c = 1 - a * a / 2 + a * a * a * a / 24, fx = 1.3f, fy = 1.8f, zn = 10, zf = 60000; const float M[16] = { c * fx, 0, s * zf / (zf - zn), s, 0, fy, 0, 0, -s * fx, 0, c * zf / (zf - zn), c, unit() * 3000, unit() * 500, unit() * 9000, unit() * 9000 }; for (int i = 0; i < 16; i++) q[i] = M[i];
        for (int i = 0; i < 3; i++) { q[16 + i] = unit() * 10000; float d = unit(); q[19 + i] = q[16 + i] + (d < 0 ? -d : d) * (n & 7 ? 300 : 9000); }
    }
    if (kind == 5) {      /* one corner lies nearly on one edge of the picture or of the wider frame: off by at most 1e-5 .. 1e-8 of the sizes added up */
        u32 k = rnd(); int j = k % 3, up = k >> 8 & 1; double v[4], T = 0; for (int c = 0; c < 4; c++) { v[c] = q[12 + c]; for (int i = 0; i < 3; i++) { double e = (k >> (10 + i) & 1) ? q[19 + i] : q[16 + i], g = q[4 * i + c] * e; v[c] += g; if (c == 3 || c == j) T += g < 0 ? -g : g; } }
        double e2 = k >> 17 & 1 ? 1 / (double)*margin : 1, d = unit() * T * (k >> 14 & 1 ? 1e-5 : k >> 15 & 1 ? 1e-6 : k >> 16 & 1 ? 1e-7 : 1e-8); if (up) q[12 + j] -= v[3] * e2 + v[j] + d; else q[12 + j] += v[3] * e2 - v[j] + d;
    }
}

static void behind(void) {
    static float t[24] __attribute__((aligned(16))); u32 n = 0, d = 0, z[6] = { 0 }, o[7] = { 0 }; int shown = 0;
    for (u32 k = 0; k < 4000000; k++) {
        for (int i = 0; i < 16; i++) t[i] = unit() * 8;
        t[3] *= 0.02f; t[7] *= 0.02f; t[11] *= 0.02f; t[15] = -1 - 3 * (unit() < 0 ? 0 : unit());
        for (int i = 0; i < 3; i++) { t[16 + i] = unit() * 5 - 5; t[19 + i] = t[16 + i] + 10 + unit() * 5; }
        int bad = 0; for (int c = 0; c < 8; c++) { double w = t[15]; for (int i = 0; i < 3; i++) w += t[4 * i + 3] * (double)(c >> i & 1 ? t[19 + i] : t[16 + i]); if (w > -0.01) bad = 1; }
        if (bad) continue;
        int a = old(t, t + 16, t + 19), b = box(t, t + 16, t + 19); n++; z[a]++; o[b + 1]++; if (b >= 0 && a != b) d++;
    }
    put("all corners behind the camera (w < 0), any matrix: "); num(n); put(" boxes, original says 0/1/2/5: "); num(z[0]); put(" "); num(z[1]); put(" "); num(z[2]); put(" "); num(z[5]); put(", ours -1/0/1/2: "); num(o[0]); put(" "); num(o[1]); put(" "); num(o[2]); put(" "); num(o[3]); put(", different "); num(d); put("\n");
}
__attribute__((force_align_arg_pointer, used)) static void go(int argc, char **argv) {
    u32 mil = 1; if (argc > 1) { mil = 0; for (char *c = argv[1]; *c; c++) mil = mil * 10 + *c - '0'; } if (argc > 2) { for (char *c = argv[2]; *c; c++) r = r * 10 + *c - '0'; }
    int only = argc > 3 ? argv[3][0] - '0' : -1;      /* a third number: only this kind, only the margin the game has */
    if (map6(0x10000000, 0xd0000) != 0x10000000) { put("no room at 0x10000000\n"); end(2); }
    for (u32 i = 0; i < sizeof S / sizeof *S; i++) memcpy((void *)(0x10000000 + S[i].at), S[i].b, S[i].n);
    u8 *code = (u8 *)0x100c8000; memcpy(code, SUB, sizeof SUB); memcpy(code + 128, VEC4, sizeof VEC4); *(void **)0x1003eabc = code; *(void **)0x1003eaa0 = code + 128;
    margin = (const float *)0x100b53f4; u16 cw = 0x27f; __asm__("fninit\n fldcw %0" : : "m"(cw)); u32 bad = 0;
    behind();
    static const char *const K[] = { "like the game's", "few values, zeros, tiny, huge", "any bits", "small whole numbers", "whole numbers, a few odd ones", "a corner nearly on an edge" };
    static const float MM[] = { 1 / 1.1f, 1, 0.5f, 2, 1.1f, 0.99999994f, 0.9999995f, 0.999999f, 0, -1 }; for (int s = 0; s < (only < 0 ? 10 : 1); s++) { *(float *)0x100b53f4 = MM[s]; put("["); num(s); put("] ");
        for (int kind = 0; kind < 6; kind++) { if (only >= 0 && kind != only) continue; u32 is[6] = { 0 }, diff = 0, odd = 0; u64 to = 0, tn = 0; static signed char A[4096], B[4096];
            for (u32 n = 0; n < (kind == 1 || kind == 2 || kind == 4 ? 1 + mil / 10 : mil) * 1000000 / 4096 + 1; n++) {
                for (int i = 0; i < 4096; i++) fill(x[i], kind, i);
                u64 t0 = tick(); for (int i = 0; i < 4096; i++) A[i] = old(x[i], x[i] + 16, x[i] + 19); u64 t1 = tick(); for (int i = 0; i < 4096; i++) B[i] = box(x[i], x[i] + 16, x[i] + 19); u64 t2 = tick(); to += t1 - t0; tn += t2 - t1;
                for (int i = 0; i < 4096; i++) { is[(int)A[i]]++; if (B[i] < 0) odd++; else if (A[i] != B[i]) diff++; }
            }
            u32 N = is[0] + is[1] + is[2] + is[5]; put("margin "); put(s == 0 ? "1/1.1" : s == 1 ? "1    " : "0.5  "); put("  "); num(N); put(" boxes: 0/1/2/5 "); num(is[0]); put(" "); num(is[1]); put(" "); num(is[2]); put(" "); num(is[5]); put(", left to the original "); num(odd); put(", DIFFERENT "); num(diff);
            u32 lo = to / 1000, ln = tn / 1000; put(", ticks each "); num(lo / (N / 1000)); put(" -> "); num(ln / (N / 1000)); put("  ("); put(K[kind]); put(")\n"); bad += diff; } }
    end(bad ? 1 : 0);
}
__attribute__((naked, used)) void _start(void) { __asm__("mov (%esp), %eax\n lea 4(%esp), %ecx\n push %ecx\n push %eax\n call go"); }
