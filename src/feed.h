/* Test build only: keyboard and mouse, and a cap that changes by itself. All in real time, ms after the player appears.
MAD2MOUSE="ms:vx:vy;..."  from then on the mouse moves by so many counts a second, like a real one: whoever asks gets what came since it was last asked (DirectInput, igDisplay 0xa720)
MAD2KEYS="ms:key:key;..." keys held from then on (DirectInput's numbers: 17 W, 30 A, 31 S, 32 D, 57 space; 0 none). With either, the real keyboard and mouse are shut out
MAD2HITCHF="every:length" a stutter of that many ms again and again (after a step); MAD2MOUSEFIX=0 without mouse()
MAD2CAPS="ms:cap;..."     the cap from then on; at the end it begins again with the first */
static struct { int ms, a, b; } mou[32], kbd[32], cps[64]; static int mou_n, kbd_n, cps_n;
static int (__stdcall *di_poll)(void *), (__stdcall *di_state)(void *, u32, void *);
static int __stdcall t_poll(void *d) { di_poll(d); return 0; }
static int __stdcall t_state(void *d, u32 n, u8 *o) {
    double ms = t0 < 0 ? -1 : (now() - t0) * 1000; memset(o, 0, n);
    if (n == 256) { int i = kbd_n - 1; while (i >= 0 && kbd[i].ms > ms) i--; if (i >= 0) { o[kbd[i].a & 255] = o[kbd[i].b & 255] = 0x80; o[0] = 0; } return 0; }
    static int had[2]; double all[2] = { 0, 0 };
    for (int i = 0; i < mou_n && mou[i].ms < ms; i++) { double e = i + 1 < mou_n && mou[i + 1].ms < ms ? mou[i + 1].ms : ms; all[0] += mou[i].a * (e - mou[i].ms) / 1000; all[1] += mou[i].b * (e - mou[i].ms) / 1000; }
    for (int k = 0; k < 2; k++) { ((int *)o)[k] = (int)all[k] - had[k]; had[k] = (int)all[k]; }
    return 0;
}
static int __stdcall t_device(void *di, const u32 *id, void **d, void *x) {
    int r = di_device(di, id, d, x); if (r < 0 || !*d || !(mou_n + kbd_n)) return r; void **v = *(void ***)*d; u32 old;
    if (v[9] != t_state) { VirtualProtect(v + 9, 68, 0x40, &old); di_state = v[9]; v[9] = t_state; di_poll = v[25]; v[25] = t_poll; } return r;
}
static int hit_every, hit_ms;
static void caps_run(void) {
    static double next; double t = now(); if (hit_every && t0 >= 0 && t - t0 > 3 && t > next) { if (next) while (now() < t + hit_ms * 0.001); next = t + hit_every * 0.001; }
    static int i; static double from; if (t0 < 0 || !cps_n || (now() - t0 - from) * 1000 < cps[i].ms) return; cap = cps[i].a; if (++i == cps_n) { from += (cps[i - 1].ms - cps[0].ms) * 0.001; i = 0; } }
static void feed_init(void) {
    static char b[600]; char *w;
    if (GetEnvironmentVariableA("MAD2MOUSEFIX", b, 9)) mouse_fix = b[0] != '0';
    if (GetEnvironmentVariableA("MAD2HITCHF", b, 40)) { w = b; hit_every = num(&w); hit_ms = num(&w); }
    if (GetEnvironmentVariableA("MAD2MOUSE", b, 600)) for (w = b; *w && mou_n < 32;) { mou[mou_n].ms = num(&w); mou[mou_n].a = num(&w); mou[mou_n++].b = num(&w); if (*w++ != ';') break; }
    if (GetEnvironmentVariableA("MAD2KEYS", b, 600)) for (w = b; *w && kbd_n < 32;) { kbd[kbd_n].ms = num(&w); kbd[kbd_n].a = num(&w); kbd[kbd_n++].b = num(&w); if (*w++ != ';') break; }
    if (GetEnvironmentVariableA("MAD2CAPS", b, 600)) for (w = b; *w && cps_n < 64;) { cps[cps_n].ms = num(&w); cps[cps_n++].a = num(&w); if (*w++ != ';') break; }
}
