/* heap.h (test build only). MAD2HEAP="what:fill": every block of memory the game takes gets pages of its own: its end lies at the end of a page, the page behind it is closed, and a block that was given back is closed as a whole
 * until its place is needed again (the oldest first). Reading or writing past the end and using memory that was given back stop at the very instruction; NAME.bin.heap tells who, what, how far, who made the block and who gave it back,
 * the first 3 times for every place in the code, and then the instruction is let through (one step, then closed again), as in the real game. what: 1 igCore's pools, 2 HeapAlloc of the game's DLLs and their runtimes, 3 both, +4 a few mistakes on purpose first, +8 Havok's small blocks too (its own lists of spare ones off).
 * fill=1: new memory is filled with 0xcd (who reads what was never written?). Also noted: the few bytes between the end and the closed page written to, given back twice, given back at a wrong address. fps/heapnames.py puts names to it. */
struct hblk { u8 *p; u32 size, first, pages, state; void *owner; u32 made[7], freed[7], tid, ftid; };      /* state 1 in use, 2 given back */
enum { HB = 420000 }; static struct hblk *hb; static u32 hb_n, hb_free[2], *hp_map, hp_pages, hp_at, hp_what, hp_fill, hp_live, hp_made, hp_round; static u8 *hp_base, *hp_code; static volatile int hp_lock; static void *hp_out; static u32 hp_seen[600][2], hp_seen_n;
static void *(API *os_alloc)(void *, u32, u32), *(API *os_realloc)(void *, u32, void *, u32); static int (API *os_free)(void *, u32, void *); static u32 (API *os_size)(void *, u32, const void *);
static void *(__thiscall *run_common)(u8 *, void *, u32, u32, u32, u32), *(__thiscall *run_owner)(u8 *, void *);
static void hp_in(void) { for (int i = 0; __sync_lock_test_and_set(&hp_lock, 1); i++) if (i > 100) Sleep(i > 5000); } static void hp_go(void) { __sync_lock_release(&hp_lock); }
static const char *const HM[] = { "igCore.dll", "igSg.dll", "igGfx.dll", "igAttrs.dll", "igAnim.dll", "igAudio.dll", "igBinkMovie.dll", "igDisplay.dll", "igGui.dll", "igInsight.dll", "igMath.dll", "igMovie.dll", "igUtils.dll", "igViewer.dll", "fmod.dll", "binkw32.dll", "AWL.dll", "MSVCR80.dll", "MSVCP80.dll", 0,
    "ActorInfoLib.dll", "AlchemyCommonLib.dll", "AlchemyUtils.dll", "animalChessInfoLib.dll", "havokLinkInfoLib.dll", "LightInfoLib.dll", "ModelInfoLib.dll", "ParticleInfoLib.dll", "ScriptInfoLib.dll", "SoundInfoLib.dll", "SpriteInfoLib.dll", "TfbHavokLibrary.dll", "ViewerCommonLib.dll", "ViewportInfoLib.dll", "Win32Utils.dll",
    "ActorRTLib.dll", "animalChessRTLib.dll", "LightRTLib.dll", "PlacementRTLib.dll", "SpriteRTLib.dll", "ViewportRTLib.dll", "ModelRTLib.dll", "ParticleRTLib.dll", "SoundRTLib.dll", "PlacementInfoLib.dll" };
enum { HMN = sizeof HM / sizeof *HM }; static u32 hm_done[HMN];
static void hp_trace(u32 *sp, u32 *o, int n) { u32 *top; __asm__("movl %%fs:4, %0" : "=r"(top)); int k = 0; for (int i = 0; i < 420 && sp + i < top && k < n; i++) { u32 a = sp[i]; if (!hp_code[a >> 12]) continue; u8 *c = (u8 *)a; if (!hp_code[(a - 7) >> 12]) continue; if (c[-5] == 0xe8 || c[-2] == 0xff || c[-3] == 0xff || c[-6] == 0xff || c[-4] == 0xff || c[-7] == 0xff) o[k++] = a; } while (k < n) o[k++] = 0; }
static char *hp_place(char *o, u32 a) { u32 q[7]; *o++ = ' '; if (a > 0x10000 && VirtualQuery(a, q, 28) && q[6] == 0x1000000) { char f[300]; u32 m = GetModuleFileNameA((void *)q[1], f, 299), s = m; while (s && f[s - 1] != '\\') s--; memcpy(o, f + s, m - s); o += m - s; *o++ = ':'; a -= q[1]; } hex(&o, a); o--; return o; }
static char *hp_text(char *o, const char *s) { while (*s) *o++ = *s++; return o; }
static void hp_note(const char *what, u32 eip, u32 *sp, struct hblk *b, int off) {
    u32 i, w, at[10]; for (i = 0; i < hp_seen_n && hp_seen[i][0] != eip; i++) {} if (i == hp_seen_n) { if (i == 600) return; hp_seen_n++; hp_seen[i][0] = eip; } if (hp_seen[i][1]++ >= 3) return;
    static char t[6000]; char *o = t; o = hp_text(o, "== "); o = hp_text(o, what); o = hp_text(o, " step "); hex(&o, lock_on ? lock_n : ticks); o = hp_text(o, GetCurrentThreadId() == main_thread ? "main" : "other thread"); o = hp_place(o, eip);
    if (b) { o = hp_text(o, " at "); if (off < 0) { *o++ = '-'; off = -off; } hex(&o, off); o = hp_text(o, "of block "); hex(&o, (u32)b->p); o = hp_text(o, "size "); hex(&o, b->size); }
    o = hp_text(o, "\n  now:"); hp_trace(sp, at, 10); for (i = 0; i < 10 && at[i]; i++) o = hp_place(o, at[i]);
    if (b) { o = hp_text(o, b->tid == main_thread ? "\n  made (main):" : "\n  made (other):"); for (i = 0; i < 7 && b->made[i]; i++) o = hp_place(o, b->made[i]); if (b->state != 1) { o = hp_text(o, b->ftid == main_thread ? "\n  given back (main):" : "\n  given back (other):"); for (i = 0; i < 7 && b->freed[i]; i++) o = hp_place(o, b->freed[i]); } }
    *o++ = '\n'; if (hp_out) WriteFile(hp_out, t, o - t, &w, 0);
}
static struct hblk *hp_find(void *p) { u32 k = ((u8 *)p - hp_base) >> 12; if (k >= hp_pages || !hp_map[k]) return 0; return hb + hp_map[k]; }
static u8 *hp_make(u32 size, u32 align, void *owner, int zero, u32 *sp) {
    u32 room = (size + align - 1) & ~(align - 1); if (!room) room = align; u32 n = (room + 4095) / 4096 + 1, old, tr[7]; hp_trace(sp, tr, 7); hp_in();
    for (u32 k = 0, tried = 0; k < n;) {      /* a run of n pages none of which is in use, from where the last one ended */
        if (hp_at + n > hp_pages) { tried += hp_pages - hp_at + 1; hp_at = 0; k = 0; hp_round++; } if (tried > 2 * hp_pages) { hp_go(); return 0; }
        u32 m = hp_map[hp_at + k]; if (m && hb[m].state == 1) { tried += hb[m].first + hb[m].pages - hp_at; hp_at = hb[m].first + hb[m].pages; k = 0; } else k++;
    }
    for (u32 k = 0; k < n; k++) { u32 m = hp_map[hp_at + k]; if (!m) continue; struct hblk *b = hb + m; for (u32 j = b->first; j < b->first + b->pages; j++) hp_map[j] = 0; b->state = 0; b->first = hb_free[0]; hb_free[0] = m; }
    u32 id = hb_free[0]; if (id) hb_free[0] = hb[id].first; else if (hb_n < HB - 1) id = ++hb_n; else { hp_go(); return 0; }
    struct hblk *b = hb + id; b->first = hp_at; b->pages = n; b->size = size; b->owner = owner; b->state = 1; b->tid = GetCurrentThreadId(); b->ftid = 0; memcpy(b->made, tr, 28); for (u32 k = 0; k < n; k++) hp_map[hp_at + k] = id;
    u8 *at = hp_base + hp_at * 4096; hp_at += n; b->p = at + (n - 1) * 4096 - room; hp_live++; hp_made++; hp_go(); VirtualProtect(at, (n - 1) * 4096, 4, &old);
    if (zero) memset(b->p, 0, size); else if (hp_fill) memset(b->p, 0xcd, size); memset(b->p + size, 0xe7, room - size); return b->p;
}
static void hp_give(struct hblk *b, void *p, u32 *sp) {
    u32 old, me = (u32)__builtin_return_address(0); if (b->state != 1) { hp_note("GIVEN BACK TWICE", me, sp, b, 0); return; } if (p != b->p) { hp_note("GIVEN BACK AT A WRONG ADDRESS", me, sp, b, (u8 *)p - b->p); return; }
    u32 end = (u32)hp_base + (b->first + b->pages - 1) * 4096; for (u8 *q = b->p + b->size; (u32)q < end; q++) if (*q != 0xe7) { hp_note("WRITTEN JUST PAST THE END (seen when given back)", me, sp, b, q - b->p); break; }
    u32 tr[7]; hp_trace(sp, tr, 7); hp_in(); memcpy(b->freed, tr, 28); b->ftid = GetCurrentThreadId(); b->state = 2; hp_live--; hp_go(); VirtualProtect(hp_base + b->first * 4096, (b->pages - 1) * 4096, 1, &old);
}
#define HSP ((u32 *)__builtin_frame_address(0) + 1)
static void *__fastcall hp_common(u8 *pool, void *edx, void *p, u32 size, u32 align, u32 tracked, u32 was) {
    struct hblk *b = p ? hp_find(p) : 0; if (p && !b) return run_common(pool, p, size, align, tracked, was); if (!pool[8]) return 0;
    if (!size) { if (b) hp_give(b, p, HSP); return 0; } if (align & (align - 1)) return 0; if (align < *(u32 *)(pool + 0x18)) align = *(u32 *)(pool + 0x18); if (align < 4) align = 4; if (align > 4096 || size > 0x3000000) return b ? 0 : run_common(pool, p, size, align, tracked, was);
    *(u32 *)(pool + 0x44) += 1; u8 *n = hp_make(size, align, pool, 0, HSP); if (!n) return b ? 0 : run_common(pool, p, size, align, tracked, was);
    if (b) { memcpy(n, b->p, b->size < size ? b->size : size); hp_give(b, p, HSP); } return n;
}
static void *__fastcall hp_owner(u8 *ctx, void *edx, void *p) { struct hblk *b = p ? hp_find(p) : 0; return b ? b->owner : run_owner(ctx, p); }
static void *API hp_alloc(void *h, u32 f, u32 size) { u8 *p = size < 0x3000000 ? hp_make(size, 8, h, f & 8, HSP) : 0; return p ? p : os_alloc(h, f, size); }
static int API hp_free(void *h, u32 f, void *p) { struct hblk *b = p ? hp_find(p) : 0; if (!b) return os_free(h, f, p); hp_give(b, p, HSP); return 1; }
static u32 API hp_size(void *h, u32 f, const void *p) { struct hblk *b = p ? hp_find((void *)p) : 0; return b ? b->size : os_size(h, f, p); }
static void *API hp_realloc(void *h, u32 f, void *p, u32 size) { struct hblk *b = p ? hp_find(p) : 0; if (!b) return os_realloc(h, f, p, size); if (f & 16) { if (size > b->size) return 0; return p; } u8 *n = hp_make(size, 8, h, f & 8, HSP); if (!n) return 0; memcpy(n, p, b->size < size ? b->size : size); hp_give(b, p, HSP); return n; }
static struct { u32 tid, page, n; } hp_step[16];      /* a closed place opened for one instruction */
static int API hp_fault(u32 **e) {
    u32 *x = e[0], *c = e[1], old, me = GetCurrentThreadId();
    if (x[0] == 0x80000004) { int hit = 0; for (int i = 0; i < 16; i++) if (hp_step[i].tid == me) { struct hblk *b = hp_map[hp_step[i].page] ? hb + hp_map[hp_step[i].page] : 0; if (b && b->state == 1 && hp_step[i].page < b->first + b->pages - 1) {} else VirtualProtect(hp_base + hp_step[i].page * 4096, hp_step[i].n * 4096, 1, &old); hp_step[i].tid = 0; hit = 1; } if (hit) { c[48] &= ~0x100u; return -1; } return 0; }
    if (x[0] != 0xc0000005 || !hp_base) return 0; u32 a = x[6], k = (a - (u32)hp_base) >> 12; if (k >= hp_pages) return 0; struct hblk *b = hp_map[k] ? hb + hp_map[k] : 0; u32 from = k, n = 1;
    u32 q[7]; if (VirtualQuery(x[3], q, 28) && (q[1] == (u32)GetModuleHandleA("kernel32.dll") || q[1] == (u32)GetModuleHandleA("kernelbase.dll"))) return 0;      /* IsBadReadPtr */
    if (!b) hp_note(x[5] ? "WRITE to closed memory" : "READ of closed memory", x[3], (u32 *)c[49], 0, 0); else if (b->state == 1) hp_note(x[5] ? "WRITE PAST THE END" : "READ PAST THE END", x[3], (u32 *)c[49], b, a - (u32)b->p); else { hp_note(x[5] == 8 ? "RUNS memory given back" : x[5] ? "WRITE AFTER IT WAS GIVEN BACK" : "READ AFTER IT WAS GIVEN BACK", x[3], (u32 *)c[49], b, a - (u32)b->p); }
    int i = 0; while (i < 16 && !__sync_bool_compare_and_swap(&hp_step[i].tid, 0, me)) i++; if (i == 16) return 0; hp_step[i].page = from; hp_step[i].n = n; VirtualProtect(hp_base + from * 4096, n * 4096, 4, &old); c[48] |= 0x100; return -1;
}
static void *(__thiscall *run_row)(u8 *, int), *(__thiscall *run_chunk)(void *, int, int); static void (__thiscall *run_unchunk)(void *, void *, int, int);      /* hkThreadMemory::onRowEmpty (0x36880), hkPoolMemory's allocateChunk and deallocateChunk */
static void *__fastcall hp_row(u8 *m, void *edx, int row) { *(int *)(m + 0x34) = 0; return run_row(m, row); }
static void *__fastcall hp_chunk(void *m, void *edx, int n, int c) { u8 *p = n > 0 && n < 0x3000000 ? hp_make(n, 16, m, 0, HSP) : 0; return p ? p : run_chunk(m, n, c); }
static void __fastcall hp_unchunk(void *m, void *edx, void *p, int n, int c) { struct hblk *b = p ? hp_find(p) : 0; if (b) { if (b->state == 1 && b->size != (u32)n) hp_note("GIVEN BACK WITH ANOTHER SIZE", (u32)__builtin_return_address(0), HSP, b, n); hp_give(b, p, HSP); } else run_unchunk(m, p, n, c); }
static void hp_havok(void) {
    static int done; u8 *m; if (done || !(hp_what & 8) || !(m = GetModuleHandleA("TfbHavokLibrary.dll"))) return; done = 1; void **t = (void **)(m + 0x2f0ba4); u32 old; if (t[3] != m + 0x3e490 || t[4] != m + 0x3ebc0) return;
    run_row = hook(m + 0x36880, "\x83\xec\x10\x53\x56\x8b\xf1", 7, (void *)hp_row); if (!run_row) return; run_chunk = (void *)t[3]; run_unchunk = (void *)t[4]; VirtualProtect(t + 3, 8, 4, &old); t[3] = (void *)hp_chunk; t[4] = (void *)hp_unchunk; VirtualProtect(t + 3, 8, old, &old);
}
static void hp_modules(void) {      /* new DLLs: their code, and their HeapAlloc & co */
    static const char *const W[4] = { "HeapAlloc", "HeapFree", "HeapReAlloc", "HeapSize" }; void *const T[4] = { (void *)hp_alloc, (void *)hp_free, (void *)hp_realloc, (void *)hp_size };
    for (int i = 0; i < HMN; i++) { u8 *m = GetModuleHandleA(HM[i]); if (!m || hm_done[i]) continue; hm_done[i] = 1; u8 *pe = m + *(u32 *)(m + 60); u32 lo = *(u32 *)(pe + 0x2c), len = *(u32 *)(pe + 0x1c); for (u32 a = (u32)m + lo; a < (u32)m + lo + len; a += 4096) hp_code[a >> 12] = 1;
        if (!(hp_what & 2) || !*(u32 *)(pe + 128)) continue; for (u32 *d = (u32 *)(m + *(u32 *)(pe + 128)); d[3]; d += 5) { u32 *o = (u32 *)(m + (d[0] ? d[0] : d[4])), *f = (u32 *)(m + d[4]); for (; *o; o++, f++) { if (*o >> 31) continue; char *s = (char *)m + *o + 2; for (int k = 0; k < 4; k++) { int j = 0; while (W[k][j] && s[j] == W[k][j]) j++; if (!W[k][j] && !s[j]) { u32 old; VirtualProtect(f, 4, 4, &old); *f = (u32)T[k]; VirtualProtect(f, 4, old, &old); } } } } }
}
static void hp_tick(void) { static u32 n; if (!hp_base) return; if (n++ < 900) hp_modules(), hp_havok(); if (n % 600 == 0 && hp_out) { char t[120], *o = t; u32 w; o = hp_text(o, "-- step "); hex(&o, lock_on ? lock_n : ticks); o = hp_text(o, "blocks in use "); hex(&o, hp_live); o = hp_text(o, "made "); hex(&o, hp_made); o = hp_text(o, "rounds "); hex(&o, hp_round); *o++ = '\n'; WriteFile(hp_out, t, o - t, &w, 0); } }
static void heap_init(void) {
    char b[300]; if (!GetEnvironmentVariableA("MAD2HEAP", b, 30)) return; char *w = b; hp_what = num(&w); hp_fill = num(&w); if (!hp_what) return; u8 *k32 = GetModuleHandleA("KERNEL32.dll"), *core_ = GetModuleHandleA("igCore.dll");
    os_alloc = (void *)GetProcAddress(k32, "HeapAlloc"); os_free = (void *)GetProcAddress(k32, "HeapFree"); os_realloc = (void *)GetProcAddress(k32, "HeapReAlloc"); os_size = (void *)GetProcAddress(k32, "HeapSize"); hb = VirtualAlloc(0, HB * sizeof *hb, 0x3000, 4); hp_code = VirtualAlloc(0, 1 << 20, 0x3000, 4);
    for (u32 mb = 1500; mb >= 200 && !hp_base; mb -= 50) { hp_base = VirtualAlloc(0, mb << 20, 0x3000, 1); hp_pages = mb << 8; } hp_map = VirtualAlloc(0, hp_pages * 4, 0x3000, 4); if (!hp_base || !hb || !hp_code || !hp_map) { hp_base = 0; return; }
    if (GetEnvironmentVariableA("MAD2LOG", b, 290)) { int l = 0; while (b[l]) l++; memcpy(b + l, ".heap", 6); hp_out = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); } char *o = b; u32 n; o = hp_text(o, "-- room "); hex(&o, (u32)hp_base); hex(&o, hp_pages); *o++ = '\n'; WriteFile(hp_out, b, o - b, &n, 0);
    AddVectoredExceptionHandler(1, hp_fault); hp_modules(); hp_havok();
    if (hp_what & 4) { void *(__cdecl *mal)(u32) = (void *)GetProcAddress(GetModuleHandleA("MSVCR80.dll"), "malloc"); void (__cdecl *fre)(void *) = (void *)GetProcAddress(GetModuleHandleA("MSVCR80.dll"), "free"); volatile u8 *p = mal(10), x = p[9]; p[12] = 1; x += p[16]; p[17] = 2; fre((void *)p); x += p[3]; p[4] = 5; fre((void *)p); }      /* 4: does it notice mistakes made on purpose? */
    if (hp_what & 1) { run_common = hook(core_ + 0x746b0, "\x83\xec\x30\x56\x8b\xf1", 6, (void *)hp_common); run_owner = hook(core_ + 0x743a0, "\x83\xec\x10\x56\x8b\xf1", 6, (void *)hp_owner); }
}
