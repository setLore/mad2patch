/* pace.h, test build only. MAD2PACE=1: when each picture was begun, handed over and finished by the graphics card -> NAME.bin.pace (tools/pace.py).
 * MAD2PHASE=0: without moving the pictures to the best place between two ticks. MAD2AHEAD=0: the card may be as far behind as Direct3D allows (3: as if the card refused the query, 4: as if it never answered). MAD2AIM=0: the moment shown is the one the picture was begun at. MAD2BACK=n: n back buffers (DXVK lets the processor get n + 1 pictures ahead, 3 at most: 2 = as on Windows).
 * MAD2LOAD=n[:from:to ms]: n copies of a 1920 x 1080 picture on the card more in every picture, so that the card is the limit. MAD2HITCH=ms:every ms: such a pause in the drawing every so often */
int API GetTempPathA(u32, char *);
static int pace_on, pace_load, load_lo, load_hi, hitch_ms, hitch_gap; static struct pace { double begin, ticked, drawn, given, back, next; s64 card; float a; u32 ticks; int fast, n; } pace_ring[16]; static u32 pace_k; static void *pace_ts[16], *pace_of, *pace_s[2]; static double pace_freq;
static void pace_init(void) { char b[40]; char *w = b; if (GetEnvironmentVariableA("MAD2PACE", b, 9)) pace_on = b[0] != '0'; if (GetEnvironmentVariableA("MAD2PHASE", b, 9)) phase_fix = b[0] != '0'; if (GetEnvironmentVariableA("MAD2AHEAD", b, 9)) ahead = b[0] - '0'; if (GetEnvironmentVariableA("MAD2AIM", b, 9)) aim_fix = b[0] != '0'; if (GetEnvironmentVariableA("MAD2BACK", b, 9)) back_n = b[0] - '0'; b[0] = 0; if (GetEnvironmentVariableA("MAD2LOAD", b, 30)) { pace_load = num(&w); load_lo = num(&w); load_hi = num(&w); } w = b; b[0] = 0; if (GetEnvironmentVariableA("MAD2HITCH", b, 30)) { hitch_ms = num(&w); hitch_gap = num(&w); } }
static void pace_free(void) { for (int i = 0; i < 16; i++) { if (pace_ts[i]) CALL(pace_ts[i], 8)(pace_ts[i]); pace_ts[i] = 0; } for (int i = 0; i < 2; i++) { if (pace_s[i]) CALL(pace_s[i], 8)(pace_s[i]); pace_s[i] = 0; } }
static void pace_out(struct pace *p) { static void *h; u32 w; if (!h) { char f[300]; if (!GetEnvironmentVariableA("MAD2LOG", f, 290)) return; int l = 0; while (f[l]) l++; memcpy(f + l, ".pace", 6); h = CreateFileA(f, 0x40000000, 3, 0, 2, 0, 0); } WriteFile(h, p, sizeof *p, &w, 0); }
static void pace_drawn(void *d) {      /* the picture is drawn, not yet handed over */
    if (hitch_ms) { static double at; double t = real(); if (!at) at = t + 8; if (t > at) { at = t + hitch_gap * 1e-3; while (real() < t + hitch_ms * 1e-3) __builtin_ia32_pause(); } }
    if (!pace_on && !pace_load) return; if (pace_of != d) { pace_of = d; for (int i = 0; i < 16; i++) pace_ts[i] = 0; pace_s[0] = pace_s[1] = 0; }
    if (pace_load) { if (!pace_s[0]) for (int i = 0; i < 2; i++) CALL(d, 0x70, u32, u32, u32, u32, u32, int, void **, void *)(d, 1920, 1080, 22, 0, 0, 0, pace_s + i, 0);      /* CreateRenderTarget */
        static double t0_; double t = real(); if (!t0_) t0_ = t; int ms = (int)((t - t0_) * 1000);
        if (!load_hi || (ms >= load_lo && ms < load_hi)) for (int i = 0; i < pace_load && pace_s[0] && pace_s[1]; i++) CALL(d, 0x88, void *, void *, void *, void *, u32)(d, pace_s[i & 1], 0, pace_s[~i & 1], 0, 0); }
    if (!pace_on) return; struct pace *p = pace_ring + (pace_k & 15); void **q = pace_ts + (pace_k & 15);
    if (!*q) CALL(d, 0x1d8, u32, void **)(d, 10, q); else if (pace_k > 15) { p->card = 0; CALL(*q, 0x1c, void *, u32, u32)(*q, &p->card, 8, 0); pace_out(p); }      /* CreateQuery: time stamp; GetData of 16 pictures ago */
    static int once; if (!once) { once = 1; void *f = 0; s64 hz = 0; if (CALL(d, 0x1d8, u32, void **)(d, 12, &f) >= 0 && f) { CALL(f, 0x18, u32)(f, 1); for (int i = 0; i < 100 && CALL(f, 0x1c, void *, u32, u32)(f, &hz, 8, 1) == 1; i++) Sleep(1); CALL(f, 8)(f); } struct pace z = { 0 }; z.card = hz; z.n = -1; pace_out(&z); }
    p->begin = last; p->ticked = pace_ticked; p->drawn = now(); p->a = part; p->ticks = ticks; p->fast = fast; p->n = pace_k; if (*q) CALL(*q, 0x18, u32)(*q, 1);      /* Issue: END */
}
static void pace_given(void) { pace_ring[pace_k & 15].given = now(); }
static void pace_back(void) { pace_ring[pace_k & 15].back = now(); }
static void pace_next(void) { pace_ring[pace_k & 15].next = now(); pace_k++; }
