/* race.h (test build only): forces races around sound.
 * MAD2FREE="n:us:p": in every step the main thread makes n short sounds and plays p silent ones; another thread gives the n back to FMOD (Sound::release), as the game's second thread does with every stream it closes. us: in FMOD's
 * walk through the playing channels (0x5064d) that thread stands still that long between reading where the next one is and going there, as if the processor had been taken from it. NAME.bin.free: once a second ms, made, given back.
 * MAD2PUSH="us:new": the loading thread stands still that long inside igObjectList::append between its two writes (number of entries; the entry), if the list is that of the archives' work (igCore 0x1972e4). new=1: the
 * two in the order of the fix; always so if work() has changed the places already (MAD2WORK=0: it has not). NAME.bin.push: once a second: ms, entries put in by another thread than the main one, how often the main thread and others looked into that list.
 * MAD2QUIET=0: without quiet(). MAD2EV=1: NAME.bin.ev: ms, thread, what the second thread does with sounds (stop, free) and when the main one closes FMOD. */
static int free_n, free_us, free_p, ev_on; static void *free_q[4096]; static volatile u32 free_in, free_out; static u32 free_loop, free_end, free_plays;
static void ev(const char *s, u32 v) {
    static void *h; char b[340], *o = b; u32 w; if (!ev_on) return;
    if (!h) { if (!GetEnvironmentVariableA("MAD2LOG", b, 290)) return; int l = 0; while (b[l]) l++; memcpy(b + l, ".ev", 4); h = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); }
    u32 us = (u32)((now() - ini_t) * 1e6); char d[12]; int k = 0; do d[k++] = '0' + us % 10; while (us /= 10); while (k) *o++ = d[--k]; *o++ = ' '; *o++ = GetCurrentThreadId() == main_thread ? 'M' : 'x'; hex(&o, GetCurrentThreadId()); while (*s) *o++ = *s++; *o++ = ' '; hex(&o, v); *o++ = 10; WriteFile(h, b, o - b, &w, 0);
}
static void __cdecl free_wait(void) { if (free_us && GetCurrentThreadId() != main_thread) { double t = real(); while (real() - t < free_us * 1e-6) __builtin_ia32_pause(); } }
static __attribute__((naked)) void free_walk(void) { __asm__("pusha\n call %P0\n popa\n mov %%edi, %%esi\n cmp %%ebp, %%edi\n je 1f\n jmp *%1\n 1: jmp *%2" : : "i"(free_wait), "m"(free_loop), "m"(free_end)); }
static u32 API free_thread(void *x) { int (API *rel)(void *) = (void *)((u8 *)GetModuleHandleA("fmod.dll") + 0x531e0); for (;;) { if (free_out == free_in) { Sleep(1); continue; } rel(free_q[free_out % 4096]); free_out++; } }
static void push_step(void);
static void free_step(void) { push_step();
    static u8 wav[44 + 1024]; static void *click, *h; static double next; u8 *m = GetModuleHandleA("fmod.dll"); if (!free_n || !m || t0 < 0) return;
    u8 *(__cdecl *inst)(void) = sym("igAudio.dll", "?getInstance@?$igTSingleton@VigAudioContext@Audio@Gap@@@Core@Gap@@SAPAVigAudioContext@Audio@3@XZ"), *ctx = inst ? inst() : 0; void *s = ctx ? P(ctx, 0x28) : 0, *c; if (!s) return;
    int (API *make)(void *, const void *, u32, void *, void **) = (void *)(m + 0x60e90), (API *start)(void *, int, void *, int, void **) = (void *)(m + 0x5c1c0); u32 ex[27] = { 0x6c, sizeof wav };
    if (!wav[0]) { static const u32 H[11] = { 0x46464952, 36 + 1024, 0x45564157, 0x20746d66, 16, 0x10001, 44100, 88200, 0x100002, 0x61746164, 1024 }; memcpy(wav, H, 44); make(s, wav, 0x948, ex, &click); CreateThread(0, 0, (void *)free_thread, 0, 0, 0); }
    for (int i = 0; i < free_n && free_in - free_out < 4000; i++) { void *q = 0; if (!make(s, wav, 0x948, ex, &q) && q) { free_q[free_in % 4096] = q; free_in++; } }
    for (int i = 0; click && i < free_p; i++) if (!start(s, -1, click, 0, &c)) free_plays++;
    if (now() < next) return; next = now() + 1; if (!h) { char b[300]; GetEnvironmentVariableA("MAD2LOG", b, 290); int l = 0; while (b[l]) l++; memcpy(b + l, ".free", 6); h = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); }
    char b[60], *o = b; u32 w; hex(&o, (u32)((now() - ini_t) * 1000)); hex(&o, free_in); hex(&o, free_out); hex(&o, free_plays); *o++ = 10; WriteFile(h, b, o - b, &w, 0);
}
static u32 push_back; static int push_us = -1, push_new; static volatile u32 push_n, look_main, look_other; static u8 *core_dll; static void *(__cdecl *run_look)(void *);
static void __cdecl push_wait(void *list) { if (list != P(core_dll, 0x1972e4)) return; if (GetCurrentThreadId() != main_thread) push_n++; if (push_us > 0) { double t = real(); while (real() - t < push_us * 1e-6) __builtin_ia32_pause(); } }
static __attribute__((naked)) void push_stub(void) { __asm__("cmpl $0, %1\n jne 1f\n mov %%edx, 8(%%esi)\n pusha\n push %%esi\n call %P0\n add $4, %%esp\n popa\n mov %%ebx, (%%eax,%%edi,4)\n jmp *%2\n"
    "1: mov %%ebx, (%%eax,%%edi,4)\n pusha\n push %%esi\n call %P0\n add $4, %%esp\n popa\n mov %%edx, 8(%%esi)\n jmp *%2" : : "i"(push_wait), "m"(push_new), "m"(push_back)); }
static void *__cdecl look_in(void *r) { if (GetCurrentThreadId() == main_thread) look_main++; else look_other++; return run_look(r); }
static void push_step(void) {
    static void *h; static double next; if (push_us < 0 || real() < next) return; next = real() + 1; if (!h) { char b[300]; GetEnvironmentVariableA("MAD2LOG", b, 290); int l = 0; while (b[l]) l++; memcpy(b + l, ".push", 6); h = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); }
    char b[60], *o = b; u32 w; hex(&o, (u32)((real() - ini_t) * 1000)); hex(&o, push_n); hex(&o, look_main); hex(&o, look_other); *o++ = 10; WriteFile(h, b, o - b, &w, 0);
}
static int (API *ev_stop_)(void *), (API *ev_free_)(void *), (API *ev_close_)(void *);
static int API ev_stop(void *c) { if (GetCurrentThreadId() == main_thread) return ev_stop_(c); ev("stop", (u32)c); int r = ev_stop_(c); ev("stopped", r); return r; }
static int API ev_free(void *s) { if (GetCurrentThreadId() == main_thread) return ev_free_(s); ev("free", (u32)s); int r = ev_free_(s); ev("freed", r); return r; }
static int API ev_close(void *s) { ev("close FMOD", (u32)s); int r = ev_close_(s); ev("closed", r); return r; }
static void race_init(void) {
    char b[40]; u8 *m = GetModuleHandleA("fmod.dll"); if (GetEnvironmentVariableA("MAD2FREE", b, 30)) { char *w = b; free_n = num(&w); free_us = num(&w); free_p = num(&w); }
    if (GetEnvironmentVariableA("MAD2PUSH", b, 30)) { char *w = b; push_us = num(&w); push_new = num(&w); core_dll = GetModuleHandleA("igCore.dll"); push_back = (u32)(core_dll + 0x5fd5d); if (core_dll[0x5fd58] == 0x1c) push_new = 1; hook(core_dll + 0x5fd57, push_new && core_dll[0x5fd58] == 0x1c ? "\x89\x1c\xb8\x89\x56\x08" : "\x89\x56\x08\x89\x1c\xb8", 6, (void *)push_stub); run_look = hook(core_dll + 0x40cb0, (char *)core_dll + 0x40cb0, 8, (void *)look_in); }
    if (free_us && m) { free_loop = (u32)(m + 0x50610); free_end = (u32)(m + 0x50653); hook(m + 0x5064d, "\x3b\xfd\x8b\xf7\x75\xbd", 6, (void *)free_walk); }
    if (GetEnvironmentVariableA("MAD2EV", b, 30) && b[0] != '0' && m) { ev_on = 1; ev_stop_ = hook(m + 0x1f930, "\x8b\x4c\x24\x04\x8d\x44\x24\x04", 8, (void *)ev_stop); ev_free_ = hook(m + 0x531e0, "\x8b\x4c\x24\x04\x85\xc9", 6, (void *)ev_free); ev_close_ = hook(m + 0x84430, "\x53\x55\x8b\x6c\x24\x0c", 6, (void *)ev_close); }
}
