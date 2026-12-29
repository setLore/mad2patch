/* loadt.h (test build only): NAME.bin.loads: ms and name of every part of a level's load, by the thread that enters it (M main, L other). MAD2MARK=1 */
static void *mk_file; static void *mk_go[16]; static const char *mk_name[16] = {"clear", "thread", "archive-open", "igz-load", "sections", "parse(fixup)", "postread", "archive-close", "after-join", "addwork"};
static void __cdecl mk(int k, u32 *regs) {
    char b[300], *o = b; u32 w; const char *n = mk_name[k]; if (!mk_file) { if (!GetEnvironmentVariableA("MAD2LOG", b, 280)) return; int l = 0; while (b[l]) l++; memcpy(b + l, ".loads", 7); mk_file = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); }
    u32 us = (u32)((real() - ini_t) * 1e6); char d[12]; int i = 0; do d[i++] = '0' + us % 10; while (us /= 10); while (i) *o++ = d[--i]; *o++ = ' '; *o++ = GetCurrentThreadId() == main_thread ? 'M' : 'L'; *o++ = ' '; while (*n) *o++ = *n++; *o++ = ' ';
    if (k == 9) { u8 *item = P((u8 *)regs, 32 + 4 + 0); hex(&o, item ? item[0x20] : 0); hex(&o, item ? *(u32 *)(item + 0x10) : 0); hex(&o, item ? *(u32 *)(item + 0x18) : 0); } *o++ = '\n'; WriteFile(mk_file, b, o - b, &w, 0);
}
#define MK(k) static __attribute__((naked)) void mk##k(void) { __asm__("pusha\n mov %%esp, %%eax\n push %%eax\n push $" #k "\n call %P0\n add $8, %%esp\n popa\n jmp *%1" : : "i"(mk), "m"(mk_go[k])); }
MK(0) MK(1) MK(2) MK(3) MK(4) MK(5) MK(6) MK(7) MK(8) MK(9)
static void load_marks(void) {
    char e[9]; if (GetEnvironmentVariableA("MAD2MOST", e, 9)) { char *w = e; load_cap = num(&w); } if (!GetEnvironmentVariableA("MAD2MARK", e, 4)) return; u8 *c = (u8 *)GetModuleHandleA("igCore.dll"), *x = (u8 *)GetModuleHandleA(0); static void (*const f[10])(void) = {mk0, mk1, mk2, mk3, mk4, mk5, mk6, mk7, mk8, mk9};
    static const struct { u32 at; int n, exe; } T_[10] = {{0x1b10, 6, 1}, {0x15f0, 6, 1}, {0x3f710, 5, 0}, {0x512e0, 6, 0}, {0x483d0, 6, 0}, {0x51000, 5, 0}, {0x49250, 6, 0}, {0x39a30, 5, 0}, {0x1400, 6, 1}, {0x40d10, 8, 0}};
    for (int i = 0; i < 9 + !run_work; i++) { u8 *a = (T_[i].exe ? x : c) + T_[i].at; mk_go[i] = hook(a, (char *)a, T_[i].n, (void *)f[i]); }
}
/* NAME.bin.big: every big read: archive's file, from, size, crc32 of what arrived, done by us (1) or left to the game, us. MAD2BIG=0: off, 2: with the crc, 3: only some, the rest left to the game, 4: all done by us and then by the game once more, as if ours had failed. MAD2HANDS=n: helpers */
static void big_log(u8 *item, int ok, double t) {
    static void *f; char b[300], *o = b; u32 w, c = 0; if (!f) { if (!GetEnvironmentVariableA("MAD2LOG", b, 280)) return; int l = 0; while (b[l]) l++; memcpy(b + l, ".big", 5); f = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); }
    if (!big.archive) return;
    if (ok && big_test > 1) { static u32 T_[256]; if (!T_[1]) for (u32 i = 0; i < 256; i++) { u32 x = i; for (int k = 0; k < 8; k++) x = x >> 1 ^ (x & 1 ? 0xedb88320 : 0); T_[i] = x; } u8 *p = P(item, 0xc); c = ~0u; for (u32 n = *(u32 *)(item + 0x18); n--;) c = c >> 8 ^ T_[(u8)(c ^ *p++)]; c = ~c; }
    const char *n = (const char *)P(P(big.archive, 0xc), 8); while (*n) *o++ = *n++; *o++ = ' '; hex(&o, *(u32 *)(big.file ? big.file : (u8 *)item)); hex(&o, *(u32 *)(item + 0x10)); hex(&o, *(u32 *)(item + 0x18)); hex(&o, c); hex(&o, ok); hex(&o, (u32)(t * 1e6)); hex(&o, big.hands); *o++ = '\n'; WriteFile(f, b, o - b, &w, 0);
}
