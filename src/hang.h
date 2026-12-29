/* hang.h (test build only): if no step, picture or turn of the main loop came for 6 s, NAME.bin.hang says where every thread stands: id (* = main), eip, then what looks like return addresses on its stack, as DLL:offset */
static volatile u32 beat; static u32 hang_main; static int who_ms;      /* MAD2WHO=ms: the same list once at that time, with priority and start address of every thread */
static u32 API hang_watch(void *x) {
    void *(API *snap)(u32, u32) = sym("KERNEL32.dll", "CreateToolhelp32Snapshot"), *(API *opent)(u32, int, u32) = sym("KERNEL32.dll", "OpenThread"); int (API *first)(void *, u32 *) = sym("KERNEL32.dll", "Thread32First"), (API *next)(void *, u32 *) = sym("KERNEL32.dll", "Thread32Next"), (API *ctx)(void *, u32 *) = sym("KERNEL32.dll", "GetThreadContext");
    u32 (API *susp)(void *) = sym("KERNEL32.dll", "SuspendThread"), (API *resu)(void *) = sym("KERNEL32.dll", "ResumeThread"), (API *pid)(void) = sym("KERNEL32.dll", "GetCurrentProcessId"); u32 was = 0, still = 0, told = 0, w; static u32 c[0x2cc / 4 + 4], t[7], sk[900]; static char b[60000]; if (!snap || !opent || !first || !next || !ctx || !susp || !resu || !pid) return 0;
    for (;; Sleep(500)) {
        int who = who_ms && (now() - ini_t) * 1000 > who_ms; if (who) who_ms = 0; else { if (beat != was || !beat) { was = beat; still = 0; continue; } if (++still != 12 || told++ >= 3) continue; }
        char *o = b, name[300]; GetEnvironmentVariableA("MAD2LOG", name, 290); int l = 0; while (name[l]) l++; memcpy(name + l, ".hang", 6); hex(&o, (u32)((now() - ini_t) * 1000)); hex(&o, ticks); hex(&o, beat); *o++ = '\n';
        void *s = snap(4, 0); t[0] = 28; for (int k = first(s, t); k; k = next(s, t)) {
            if (t[3] != pid() || t[2] == GetCurrentThreadId()) continue; void *h = opent(0x5a, 0, t[2]); if (!h) continue; if (t[2] == hang_main) *o++ = '*'; hex(&o, t[2]);
            if (who) { int (API *pri)(void *) = sym("KERNEL32.dll", "GetThreadPriority"); int (API *inf)(void *, int, void *, u32, void *) = sym("ntdll.dll", "NtQueryInformationThread"); u32 at = 0, qq[7]; char f[300]; if (inf) inf(h, 9, &at, 4, 0); *o++ = 'p'; hex(&o, pri(h)); if (at && VirtualQuery(at, qq, 28) && qq[6] == 0x1000000) { u32 e = GetModuleFileNameA((void *)qq[1], f, 299), z = e; while (z && f[z - 1] != '\\') z--; memcpy(o, f + z, e - z); o += e - z; *o++ = ':'; hex(&o, at - qq[1]); } else hex(&o, at); }
            u32 n = 0, q[7]; susp(h); memset(c, 0, sizeof c); c[0] = 0x10007; if (ctx(h, c) && VirtualQuery(c[49], q, 28) && q[4] == 0x1000) { n = (q[0] + q[3] - c[49]) / 4; if (n > 900) n = 900; memcpy(sk, (void *)c[49], n * 4); } resu(h);      /* nothing that takes a lock while it is stopped */
            hex(&o, c[46]); *o++ = '\n';
            for (int i = -1, m = 0; i < (int)n && m < 36 && o < b + 58000; i++) { u32 a = i < 0 ? c[46] : sk[i]; if (a < 0x10000 || !VirtualQuery(a, q, 28) || q[4] != 0x1000 || !(q[5] & 0xf0) || q[6] != 0x1000000) continue; char f[300]; u32 e = GetModuleFileNameA((void *)q[1], f, 299), z = e; while (z && f[z - 1] != '\\') z--; *o++ = ' '; memcpy(o, f + z, e - z); o += e - z; *o++ = ':'; hex(&o, a - q[1]); *o++ = '\n'; m++; }
            CloseHandle(h);
        }
        CloseHandle(s); void *h = CreateFileA(name, 4, 3, 0, 4, 0, 0); WriteFile(h, b, o - b, &w, 0); CloseHandle(h);
    }
}
