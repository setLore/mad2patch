/* Test build only. MAD2TICK=0: game as shipped (only log and pad). MAD2PAD="ms:buttons:lx:ly;...": the pad, ms after the player appears; the last entry
 * "ms:loop" starts over. MAD2LOG=file: binary records, see fps/run_test.py */
int API GetTempPathA(u32, char *); u32 API GetModuleFileNameA(void *, char *, u32);
struct pad { u32 packet; unsigned short buttons; u8 lt, rt; short lx, ly, rx, ry; };
static struct { int ms; u32 b; int x, y; } key[512]; static int steps, loop; static void *out; static double t0 = -1; static int jumps; static double ini_t; static u8 *actors;
/* MAD2WARP="lo:hi:n": as soon as the player is there, n logic steps per picture, each a random length of lo..hi microseconds, on a clock of their own: many jumps in a short time */
static int warp_lo, warp_hi, warp_n; static double vt; static u32 seed = 2463534242u;
static u32 rnd(u32 n) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed % n; }
static double tnow(void);      /* now(), or in step with the logic (lock.h) */
static double clk(void) { return warp_n && t0 >= 0 ? vt : tnow(); }
static void test_tick(u8 *core, float s), caps_run(void);
static int test_warp(u8 *core) {
    if (!warp_n || t0 < 0) return 0;
    for (int i = 0; i < warp_n; i++) { double d = (warp_lo + (int)rnd(warp_hi - warp_lo + 1)) * 1e-6; F(core, 0x38) = (float)(timer(P(core, 0x30)) * 3.814697265625e-6 - d); vt += d; ticks++; step(core); test_tick(core, F(core, 0x3c)); }
    return 1;
}
static struct { int n, jump, gap, stop, x, y; } go = { -1 };      /* MAD2PAD=land: every 2.6 s back to the start, run in a random direction, double jump with a random gap, stick held or let go in the air */
static u32 seed2 = 88172645u; static u32 rnc(u32 n) { seed2 ^= seed2 << 13; seed2 ^= seed2 >> 17; seed2 ^= seed2 << 5; return seed2 % n; }      /* of its own: the same jumps whatever the steps are */
static void cycle(int n) {
    static const short D[8][2] = { {0, 32767}, {23170, 23170}, {32767, 0}, {23170, -23170}, {0, -32767}, {-23170, -23170}, {-32767, 0}, {-23170, 23170} };
    if (n == go.n) return; go.n = n; int k = rnc(8); go.x = D[k][0]; go.y = D[k][1]; go.jump = 700 + rnc(200); go.gap = 180 + rnc(400); go.stop = rnc(2) ? 2600 : go.jump + go.gap + 150 + rnc(300);
}
static int land; static struct { float at[3]; int ms; } put[12]; static int puts_n, put_i;      /* MAD2HOME="x:y:z:ms;..." in centimetres, in order of time, up to 12: the player is put there at that time (for 0.15 s) */
static int num(char **s) { int v = 0, n = 0; if (**s == '-') n = 1, ++*s; while (**s >= '0' && **s <= '9') v = v * 10 + *(*s)++ - '0'; if (**s == ':') ++*s; return n ? -v : v; }
static u8 *player(void) {       /* its ActorInfo */
    static const u32 ch[] = { 0x1c, 0x20, 0x148, 8 }; u8 *a = actors ? P(actors, 0x1a030) : 0;
    for (int i = 0; i < 4 && (u32)a > 0x10000; i++) a = P(a, ch[i]);
    return (u32)a > 0x10000 && (u32)P(a, 0x160) > 0x10000 ? a : 0;
}
static int play_on; static u32 play_b, lock_n; static short play_x, play_y, play_rx, play_ry; static u8 play_lt, play_rt;      /* lock.h */
static int pad_slow; static u32 pad_asked;      /* MAD2SLOWPAD=us: an empty place takes that long, as on Windows. MAD2PADS=0: asked in every step, as shipped */
static u32 __stdcall pad_state(u32 i, struct pad *p) {
    static u32 n; if (i) { pad_asked++; if (pad_slow) { double t = real(); while (real() - t < pad_slow * 1e-6) __builtin_ia32_pause(); } return 1167; }
    memset(p, 0, sizeof *p); p->packet = ++n; if (play_on && lock_n > 60) { p->buttons = play_b; p->lx = play_x; p->ly = play_y; p->rx = play_rx; p->ry = play_ry; p->lt = play_lt; p->rt = play_rt; return 0; } if (t0 < 0) { int h = (int)(tnow() * 4); if (tnow() - ini_t > 8 && !(h & 1)) p->buttons = h & 2 ? 0x1000 : 0x10; return 0; }      /* skips the scenes at the start: A, Start */
    int ms = (int)((clk() - t0) * 1000), k = -1;
    if (land) { cycle(ms / 2600); int m = ms % 2600; if (m < go.stop && m > 150) { p->lx = go.x; p->ly = go.y; } if ((m >= go.jump && m < go.jump + 80) || (m >= go.jump + go.gap && m < go.jump + go.gap + 80)) p->buttons = 0x1000; return 0; }
    if (jumps) {       /* MAD2PAD=jump: from the same place every 2.4 s, run, jump, jump again 200..550 ms later */
        int n = ms / 2400, m = ms % 2400, gap = 200 + n * 53 % 350; p->ly = m < 2000 ? 32767 : 0; if ((m >= 700 && m < 780) || (m >= 700 + gap && m < 780 + gap)) p->buttons = 0x1000; return 0; } if (loop) ms %= loop;
    for (int j = 0; j < steps && key[j].ms <= ms; j++) k = j;
    if (k >= 0) { p->buttons = key[k].b; p->lx = key[k].x; p->ly = key[k].y; }
    return 0;
}
static char want[40];      /* MAD2ACT=part of a name: that model's place goes into the log instead of the player's; all names go to MAD2LOG.names */
static int has(const char *s, const char *w) { for (; *s; s++) { int i = 0; while (w[i] && s[i] == w[i]) i++; if (!w[i]) return 1; } return 0; }
static char *name_of(void *t) { u8 *q = P(t, 0x4c); char *n = (u32)q > 0x10000 ? (char *)P(q, 8) : 0; return (u32)n > 0x10000 ? n : ""; }
static void names(void) {
    char f[300]; GetEnvironmentVariableA("MAD2LOG", f, 290); int l = 0; while (f[l]) l++; memcpy(f + l, ".names", 7); u32 w; void *h = CreateFileA(f, 0x40000000, 3, 0, 2, 0, 0); u8 *L = P(*scene, 0x44);
    int c = L ? *(int *)(L + 8) : 0; void **o = c > 0 ? begin(L) : 0; for (int i = 0; i < c; i++) { char *n = name_of(o[i]); int k = 0; while (n[k]) k++; WriteFile(h, n, k, &w, 0); WriteFile(h, "\n", 1, &w, 0); } CloseHandle(h);
}
/* somewhere else, the player: a figure is a phantom of the physics (its place at +0xd0); a car or a golf ball is a rigid body, where +0xd0 is its motion's table of functions: writing the place there was the crash in TfbHavokLibrary 0x2327f that
 * lockrun showed, in the reference too. Those go through hkpRigidBody::setPosition (0x7bed0) */
static int put_kind;
static void put_there(u8 *p, const float *at) {
    u8 *g = P(p, 0x160), *b = g ? P(g, 0x54) : 0; if ((u32)b < 0x10000) return; int n = *(int *)(b + 0x78); u32 *q = *(u32 **)(b + 0x74); put_kind = 0; for (int i = 0; i < n && i < 8 && put_kind != 0x2004; i++) if (q[4 * i] == 0x2004 || q[4 * i] == 0x2005) put_kind = q[4 * i];      /* what the library itself asks (0xed30, 0xec10) */
    static char old = -1; if (old < 0) { char e[4]; old = GetEnvironmentVariableA("MAD2PUTOLD", e, 4) && e[0] == '1'; }
    if (put_kind == 0x2004 || old) memcpy(b + 0xd0, at, 12); else if (put_kind) { float v[4] __attribute__((aligned(16))) = { at[0], at[1], at[2], 0 }; void (__thiscall *move)(void *, const float *) = (void *)((u8 *)GetModuleHandleA("TfbHavokLibrary.dll") + 0x7bed0); move(b, v); }
    memset(g + 0x58, 0, 12);
}
static void rec(u32 kind, float a) {
    static int named; if (kind == 1 && t0 > 0 && !named && tnow() - t0 > 12) { named = 1; names(); }
    struct { u32 kind; float t, a, pos[3], vel[3], drawn[3], eye[3]; u32 buttons; float act[3]; } r = { kind, (float)(clk() - ini_t), a }; u8 *p = player(); struct pad s; u32 w;
    if (!out || !p) return; if (t0 < 0) vt = t0 = tnow(); if (warp_n && kind == 1) return;
    if (put_i < puts_n && kind == 0 && (clk() - t0) * 1000 > put[put_i].ms) { put_there(p, put[put_i].at); if ((clk() - t0) * 1000 > put[put_i].ms + 150) put_i++; }
    if (land && kind == 0 && clk() - t0 > 2) {
        static const float home[3] = { 32.45f, 2.4f, -84.43f }; int ms = (int)((clk() - t0) * 1000) % 2600; u8 *b = P(P(p, 0x160), 0x54);
        if ((u32)b > 0x10000) { if (ms < 100) { memcpy(b + 0xd0, home, 12); memset(P(p, 0x160) + 0x58, 0, 12); } } }
    if (jumps && kind == 0 && tnow() - t0 > 2) {      /* back to the start */
        static float home[3]; static int have, done; int ms = (int)((tnow() - t0) * 1000), n = ms / 2400; u8 *b = P(P(p, 0x160), 0x54);
        if ((u32)b > 0x10000) { if (!have) { have = 1; memcpy(home, b + 0xd0, 12); done = n; } if (n != done && ms % 2400 < 100) memcpy(b + 0xd0, home, 12); else done = n; } }
    pad_state(0, &s); r.buttons = s.buttons;
    memcpy(r.vel, P(p, 0x160) + 0x58, 12); u8 *b = P(P(p, 0x160), 0x54); if ((u32)b > 0x10000) memcpy(r.pos, b + 0xd0, 12);
    memcpy(r.act, p + 0x90, 12); r.drawn[0] = r.drawn[1] = r.drawn[2] = 0; u8 *v = viewport(); if (v && P(v, 0x13c)) { eye(r.eye, (float *)P(v, 0x13c)); }
    if (kind == 1 || want[0]) for (int l = 0x44; *scene && l <= 0x44; l += 4) { u8 *L = P(*scene, l); int c = L ? *(int *)(L + 8) : 0; void **o = c > 0 ? begin(L) : 0;      /* the model nearest to the player */
        float best = 4; for (int i = 0; i < c; i++) if (o[i] && P(o[i], 0x24) && (want[0] ? has(name_of(o[i]), want) : P(o[i], 0x4c) == p)) { if (want[0]) { memcpy(r.act, P(o[i], 0x4c) + 0x90, 12); float *m = (float *)P(o[i], 0x24) + 16 * *state; memcpy(r.vel, m, 12); memcpy(r.eye, m + 4, 12); } memcpy(r.drawn, P(o[i], 0x24) + 48, 12); best = 0; break; } }
    WriteFile(out, &r, sizeof r, &w, 0);
}
/* MAD2LOG.sec: once a second: ms, ticks, pictures, calls that did nothing, long steps, game time gone by in ms, mode */
/* MAD2SET="name:value:ms;...", at most 8, in order of time = that long after the player appears, every script variable of that name gets the value (value at +0x24, name at +8) */
static struct { char name[80]; u32 val; int ms; } sets[8]; static int sets_n, sets_i;
static char set_name[80]; static u32 set_val; static int set_ms = -1; static u32 *set_at[64]; static int set_n;
extern u32 API VirtualQuery(u32, void *, u32);
static void each(void (*f)(u8 *, u32)) { u32 q[7]; for (u32 a = 0x10000; a < 0xfff00000u && VirtualQuery(a, q, 28); a = q[0] + q[3]) { if (q[4] == 0x1000 && q[6] == 0x20000 && (q[5] == 4 || q[5] == 0x40)) f((u8 *)q[0], q[3]); if (q[0] + q[3] < a) break; } }
static u32 set_str[256]; static int set_s;
static void find_str(u8 *b, u32 n) { int l = 0; while (set_name[l]) l++; u32 w = *(u32 *)set_name; for (u32 i = 0; i + l + 1 < n; i++) if (*(u32 *)(b + i) == w) { int k = 4; while (k <= l && b[i + k] == (u8)set_name[k]) k++; if (k > l && b + i != (u8 *)set_name && set_s < 256) set_str[set_s++] = (u32)(b + i); } }
static void find_obj(u8 *b, u32 n) { for (u32 i = 8; i + 64 < n; i += 4) { u32 v = *(u32 *)(b + i); for (int k = 0; k < set_s; k++) if (v == set_str[k] && set_n < 64 && (void *)(b + i) != (void *)(set_str + k)) set_at[set_n++] = (u32 *)(b + i + 0x1c); } }
static void set_run(void) {
    static int state; if (sets_i >= sets_n || t0 < 0) return; int ms = (int)((clk() - t0) * 1000), i = 0; set_ms = sets[sets_i].ms; set_val = sets[sets_i].val;
    if (state == 0 && ms > set_ms - 1500) { state = 1; memcpy(set_name, sets[sets_i].name, 80); set_s = set_n = 0; each(find_str); each(find_obj); }
    if (state != 1 || ms <= set_ms) return;
    void (__thiscall *act)(void *, int) = set_ms & 1 ? (void *)GetProcAddress(GetModuleHandleA("ScriptInfoLib.dll"), "?setActivityState@AbstractPlacement@TFBScriptInfo@Gap@@QAEXW4State@123@@Z") : 0;      /* an odd time: the name is an actor's and the value its new activity state */
    for (; i < set_n; i++) if (act) { u8 *o = (u8 *)set_at[i] - 0x24; if (*(u32 *)(o + 0xa0) < 8) act(o, set_val); } else *set_at[i] = set_val;
    static void *h; char f[300], o[200], *e = o; u32 w; if (!h) { GetEnvironmentVariableA("MAD2LOG", f, 290); int l = 0; while (f[l]) l++; memcpy(f + l, ".set", 5); h = CreateFileA(f, 0x40000000, 3, 0, 2, 0, 0); }
    for (int v = set_s, k = 0; k < 2; k++, v = set_n) { *e++ = '0' + v / 100 % 10; *e++ = '0' + v / 10 % 10; *e++ = '0' + v % 10; *e++ = ' '; } for (i = 0; set_name[i]; ) *e++ = set_name[i++]; *e++ = '\n'; WriteFile(h, o, e - o, &w, 0);
    state = 0; sets_i++;
}
/* MAD2FIRST="name:value;...": as soon as a variable of that name exists (global.bld is there before the level), once: start_point:4 = the level's checkpoint 4 */
static void bink_say(const char *, int, int, int); static void *bink_h; static struct { char name[80]; u32 val; } firsts[4]; static int first_c;
static void first_run(void) {
    static int wait; if (!first_c || wait++ % 6) return;
    for (int f = first_c - 1; f >= 0; f--) { memcpy(set_name, firsts[f].name, 80); set_s = set_n = 0; each(find_str); if (set_s) each(find_obj); if (!set_n) return;
        for (int i = 0; i < set_n; i++) *set_at[i] = firsts[f].val; bink_say("first: variables set/value/tick", set_n, firsts[f].val, ticks); first_c = f; }
}
/* MAD2DUMP=ms: that long after the start every script variable in memory, name and value (whole number), goes to MAD2LOG.vars */
static int dump_ms; static u32 dump_vt; static void *dump_h;
static void dump_obj(u8 *b, u32 n) { for (u32 i = 0; i + 64 < n; i += 4) if (*(u32 *)(b + i) == dump_vt) { char *nm = *(char **)(b + i + 8), o[200], *e = o; u32 w; if ((u32)nm < 0x10000 || IsBadReadPtr(nm, 80)) continue;
    int k = 0; while (k < 80 && nm[k] >= ' ' && nm[k] < 127) *e++ = nm[k++]; if (!k || nm[k]) continue; *e++ = 9; int v = *(int *)(b + i + 0x24); u32 x = v < 0 ? -v : v; char t[12]; int c = 0; if (v < 0) *e++ = '-'; do t[c++] = '0' + x % 10; while (x /= 10); while (c) *e++ = t[--c]; *e++ = 10; WriteFile(dump_h, o, e - o, &w, 0); } }
static void dump_run(void) {
    if (!dump_ms || (tnow() - ini_t) * 1000 < dump_ms) return; dump_ms = 0; char f[300]; GetEnvironmentVariableA("MAD2LOG", f, 290); int l = 0; while (f[l]) l++; memcpy(f + l, ".vars", 6); dump_h = CreateFileA(f, 0x40000000, 3, 0, 2, 0, 0);
    static const char v[] = "Alex_Platforming_Pt"; memcpy(set_name, v, sizeof v); set_s = set_n = 0; each(find_str); each(find_obj); if (set_n) { dump_vt = *(u32 *)((u8 *)set_at[0] - 0x24); each(dump_obj); } CloseHandle(dump_h);
}
/* LOG.sec, last two: how often an eye was asked to blink (ActorRTLib 0x44a8: random > 0.992), how often it did */
static int c_ask, c_blink; static float (__cdecl *rnd_was)(float);
static float __cdecl rnd_new(float m) { float r = rnd_was(m); static u8 *a; if (!a) a = GetModuleHandleA("ActorRTLib.dll"); if ((u8 *)__builtin_return_address(0) == a + 0x44ae) { c_ask++; if (r > 0.992f) c_blink++; } return r; }
static void eyes(void) { static int done; u8 *a = done ? 0 : GetModuleHandleA("ActorRTLib.dll"); if (!a) return; u32 old; void **f = (void **)(a + 0x61a4); done = 1; VirtualProtect(f, 4, 0x40, &old); rnd_was = *f; *f = (void *)rnd_new; }
/* MAD2RACE=ms:gap = also a thread that stops a playing sound every gap ms, and the main thread stops the same one meanwhile, like the game's thread and FMOD's update do when unlucky.
 * MAD2RACE=ms: any thread but the main one waits that long inside FMOD's Channel::stop, between its check and its work (0x15b70): forces the crash that stop() is for. MAD2STOP=0: without stop() */
static int race_ms, race_n, race_gap; static u32 race_main; static void *race_go;
static void __cdecl race_wait(void) { if (race_main && GetCurrentThreadId() != race_main) { race_n++; Sleep(race_ms); } }
static __attribute__((naked)) void race(void) { __asm__("pusha\n call %P0\n popa\n jmp *%1" : : "i"(race_wait), "m"(race_go)); }
void *API CreateThread(void *, u32, void *, void *, u32, u32 *);
/* MAD2STALL="85:105:20": before every 20th FMOD update the main thread stands still for 85 to 105 ms: longer than stop() waits for it (with MAD2RACE, whose thread then stops sounds by itself just when the update begins); MAD2GATE=0 = without the gate */
static int stall_lo, stall_hi, stall_n, n_stall;
static void stall(void) { static int k; static u32 r = 12345; if (!stall_n || ++k % stall_n) return; r = r * 1103515245 + 12345; n_stall++; double t = real(), d = (stall_lo + (r >> 16) % (stall_hi - stall_lo + 1)) / 1000.0; while (real() - t < d) Sleep(0); }
static void *volatile race_ch; static int race_both;      /* the list of playing channels (from playing()) */
static u32 API race_thread(void *x) {
    int (__thiscall *st)(void *) = (void *)((u8 *)GetModuleHandleA("fmod.dll") + 0x1ea00);
    for (;;) { Sleep(race_gap); u32 **l = race_list; if (!l || t0 < 0 || *l == (u32 *)l) continue; void *c = *l; race_ch = c; st(c); race_ch = 0; }
}
static void race_main_too(void) {
    static void *was; void *c = race_ch; static double at; if (c && c != was) { at = now(); was = c; } if (!c) { was = 0; return; }
    if (at && now() - at > 0.05) { at = 0; int (__thiscall *st)(void *) = (void *)((u8 *)GetModuleHandleA("fmod.dll") + 0x1ea00); race_both++; st(c); }
}
static int since_tick; static u8 *clip; static double clip_t;
static void clip_say(const char *w) { if (clip && bink_h && now() - clip_t < 0.08) bink_say(w, (int)ticks, *(int *)(clip + 0x44) * 100 + (*(int *)(clip + 0x24) > 0), *(int *)(clip + 4) & 0x7ffff); }
static int c_tick, c_draw, c_long, c_skip, sec_ms = 1000; static float c_time;
/* NAME.bin.prof: once a second 16 numbers (P_... in mad2patch.c): nanoseconds spent in that second, or how many; the last is the length of the second in microseconds */
static void profile(void) {
    static void *h; static s64 c0; static double t0_; s64 c = __builtin_ia32_rdtsc(); double t = now(); int v[17]; u32 w; if (!h) { char f[300]; if (!GetEnvironmentVariableA("MAD2LOG", f, 290)) return; int l = 0; while (f[l]) l++; memcpy(f + l, ".prof", 6); h = CreateFileA(f, 0x40000000, 3, 0, 2, 0, 0); c0 = c; t0_ = t; return; }
    double ns = (t - t0_) * 1e9 / (double)(c - c0); for (int i = 0; i < 16; i++) { v[i] = (int)((double)prof[i] * (i < P_OBJECTS ? ns : 1)); prof[i] = 0; } v[16] = (int)((t - t0_) * 1e6); WriteFile(h, v, 68, &w, 0); c0 = c; t0_ = t;
}
static void second(void) {
    static void *h; static double next; double t = now(); u32 w; if (t < next) return; next = t + sec_ms * 0.001; profile();
    if (!h) { char f[300]; if (!GetEnvironmentVariableA("MAD2LOG", f, 290)) return; int l = 0; while (f[l]) l++; memcpy(f + l, ".sec", 5); h = CreateFileA(f, 0x40000000, 3, 0, 2, 0, 0); }
    static u8 *(__cdecl *mgr)(void); static int *gs; if (!mgr) { mgr = (void *)GetProcAddress(GetModuleHandleA("igCore.dll"), "?getInstance@?$igTSingleton@VigObjectStreamManager@Core@Gap@@@Core@Gap@@SAPAVigObjectStreamManager@23@XZ"); gs = (int *)GetProcAddress(GetModuleHandleA("AlchemyCommonLib.dll"), "?_gameState@SwitchLevelMessage@AlchemyCommonLib@Gap@@0W4gameState@123@C"); }
    u8 *l = mgr ? mgr() : 0; l = l ? P(l, 0xc) : 0; u8 *sc = *scene ? P(*scene, 0x1c) : 0;
    int v[18] = { (int)((t - ini_t) * 1000), c_tick, c_draw, c_skip, c_long, (int)(c_time * 1000), fast, l ? *(int *)(l + 8) : -1, gs ? *gs : -1, sc ? *(int *)(sc + 8) : -1, c_ask, c_blink, n_stall | n_gate << 12 | lock_flags_gate << 28, n_handed, n_gone, n_alone, n_left, (int)(n_wait * 1e6) }; WriteFile(h, v, 72, &w, 0); c_ask = c_blink = 0; c_tick = c_draw = c_long = c_skip = 0; c_time = 0;
}
/* MAD2WIN=0/1: Windowed. MAD2RES="ms:number;..." (ms from the start of the game): takes that resolution of the options menu's list, as the menu does. MAD2MIN=ms[:length]: minimized for 1.5 s, or as long as said.
 * MAD2DRAG="ms:w:h": like a window manager that insists on that size (no tries left to set it right). Then NAME.bin.win: the list, and twice a second the window, the picture, full screen flag, mouse kept in the window. */
static struct { int ms, n; } res[8]; static int res_n, res_i, min_ms, min_len = 1500, drag[3];
static void win_test(void) {
    static void *h; static double next; static int listed, step_; if (!h) { char f[300]; if (!GetEnvironmentVariableA("MAD2WIN", f, 9) || !GetEnvironmentVariableA("MAD2LOG", f, 290)) return; int l = 0; while (f[l]) l++; memcpy(f + l, ".win", 5); h = CreateFileA(f, 0x40000000, 3, 0, 2, 0, 0); }
    int (__cdecl *pr)(char *, const char *, ...) = sym("USER32.dll", "wsprintfA"); int (API *rect)(void *, int *) = sym("USER32.dll", "GetWindowRect"), (API *inside)(void *, int *) = sym("USER32.dll", "GetClientRect"), (API *front_)(void) = sym("USER32.dll", "GetForegroundWindow"), cu[5] = { 20 }; if (pointer) pointer(cu);
    u32 (API *sty)(void *, int) = sym("USER32.dll", "GetWindowLongA"), w; int (API *clip_)(int *) = sym("USER32.dll", "GetClipCursor"); int (API *siz)(void *, void *, int, int, int, int, u32) = sym("USER32.dll", "SetWindowPos");
    u8 *g = GetModuleHandleA("igDisplay.dll"), *sc = GetModuleHandleA("ScriptInfoLib.dll"), *win = game_win; char o[600]; int ms = (int)((now() - ini_t) * 1000), r[4], c[4], k[4]; if (!win && windowed) return;
    float *v = *(float **)(sc + 0xa28bc), *ve = *(float **)(sc + 0xa28c0); void *wnd = win ? P(win, 0x4c) : 0;
    if (!listed && v && ve > v) { listed = 1; for (int i = 0; v + 3 * i < ve; i++) WriteFile(h, o, pr(o, "list %d: %d x %d\r\n", i, (int)v[3 * i], (int)v[3 * i + 1]), &w, 0); }
    if (res_i < res_n && ms >= res[res_i].ms) { *(int *)(sc + 0xa2890) = res[res_i].n; WriteFile(h, o, pr(o, "%d take %d\r\n", ms, res[res_i++].n), &w, 0); ((void (__cdecl *)(void))sym("ScriptInfoLib.dll", "?changeVideoSettings@System@TFBScriptInfo@Gap@@CAXXZ"))(); next = 0; }
    if (!win) return;
    if (min_ms && step_ == 0 && ms >= min_ms) { step_ = 1; post(wnd, 0x112, 0xf020, 0); next = 0; } if (step_ == 1 && ms >= min_ms + min_len) { step_ = 2; post(wnd, 0x112, 0xf120, 0); next = 0; }
    if (drag[0] && ms >= drag[0]) { drag[0] = 0; tries = 0; siz(wnd, 0, 0, 0, drag[1], drag[2], 0x16); next = 0; }
    if (now() < next) return; next = now() + (now() - mode_at < 1 ? 0.03 : 0.5); rect(wnd, r); inside(wnd, c); clip_(k);
    WriteFile(h, o, pr(o, "%d window %d,%d %dx%d inside %dx%d game %dx%d full %d keep %d style %x chosen %d ticks %d front %d pointer %d mouse %d,%d-%d,%d\r\n", ms, r[0], r[1], r[2] - r[0], r[3] - r[1], c[2], c[3], *(int *)(win + 0x20), *(int *)(win + 0x24), win[0x46], win[0x58], sty(wnd, -16), *(int *)(sc + 0xa2890), ticks, front_() == (int)wnd, cu[1], k[0], k[1], k[2], k[3]), &w, 0);
}
/* The last 48 steps (time, number, which one of its picture, _gameState, level asked for, scene), and the script that was running: at the end of MAD2LOG.txt after a crash */
static struct { int ms, tick, nth, state; u32 level, scene; } trail[48]; static int trail_n;
static void trail_add(int nth) { int i = trail_n++ % 48; trail[i].ms = (int)((now() - ini_t) * 1000); trail[i].tick = ticks; trail[i].nth = nth; trail[i].state = game_state ? *game_state : -1; trail[i].level = level(); trail[i].scene = (u32)*scene; }
static void hex(char **o, u32 v) { for (int i = 28; i >= 0; i -= 4) *(*o)++ = "0123456789abcdef"[v >> i & 15]; *(*o)++ = ' '; }
/* MAD2TOUR="ms;filename_X;filename_Y...": one level after the other in the same game, asked for the way the scripts do it: the variable "Change Level" (value at +0x24) gets the name (a StringInfo of global.bld), and PauseController.ai
 * shows the loading screen, cleans up and loads. ms after the one before was loaded. MAD2LOG.tour: time, number, name; "-": nothing was loaded for 15 s */
static char tour[3000]; static int tour_ms, tour_c, tour_n; static struct { char *name; u32 obj; } tours[64];
static u32 tour_find(const char *n) { int k = 0; while (n[k]) k++; memcpy(set_name, n, k + 1); set_s = set_n = 0; each(find_str); each(find_obj); return set_n ? (u32)set_at[0] - 0x24 : 0; }
static void tour_run(void) {
    static double t; static void *h; static u32 change; static int wait; char b[300], *o = b; u32 n; if (!tour_n || tour_c > tour_n) return;
    if (level() || tnow() - ini_t < 12) { t = tnow(); wait = 0; return; } if ((tnow() - t) * 1000 < (wait ? 15000 : tour_ms + tour_c * 7 % 34)) return;
    if (!h) { GetEnvironmentVariableA("MAD2LOG", b, 290); int l = 0; while (b[l]) l++; memcpy(b + l, ".tour", 6); h = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); change = tour_find("Change Level"); u32 a = tour_find("filename_Waterhole"), v = a ? *(u32 *)a : 0; while (v && !IsBadReadPtr((void *)(a - 0x34), 0x34) && *(u32 *)(a - 0x34) == v) a -= 0x34;      /* they lie one after the other, 0x34 bytes each */
        for (; v && !IsBadReadPtr((void *)a, 0x34) && *(u32 *)a == v; a += 0x34) { char *q = *(char **)(a + 8); if (!IsBadReadPtr(q, 40)) for (int i = 0; i < tour_n; i++) { int k = 0; while (q[k] && q[k] == tours[i].name[k]) k++; if (!q[k] && !tours[i].name[k]) tours[i].obj = a; } }
        t = tnow(); return; }
    if (wait) { *o++ = '-'; *o++ = ' '; } hex(&o, (int)((tnow() - ini_t) * 1000)); hex(&o, tour_c); const char *c = tour_c < tour_n ? tours[tour_c].name : "END"; while (*c) *o++ = *c++; u32 x = tour_c < tour_n ? tours[tour_c].obj : 0; if (tour_c++ < tour_n && !x) *o++ = '?'; *o++ = 10; WriteFile(h, b, o - b, &n, 0);
    if (x && change) { ++*(u32 *)(x + 4); *(u32 *)(change + 0x24) = x; wait = 1; t = tnow(); }
}
/* MAD2LOG.asked: every level asked for: name, ms, step of its picture; "loaded" */
static void asked_log(void) {
    static u32 was; static void *h; u32 l = level(), n; if (l == was) return; was = l; char b[400], *o = b;
    if (!h) { GetEnvironmentVariableA("MAD2LOG", b, 290); int k = 0; while (b[k]) k++; memcpy(b + k, ".asked", 7); h = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); }
    if (l) { for (u16 *w = (u16 *)l; *w && o < b + 60; w++) *o++ = (char)*w; *o++ = ' '; *o++ = '0' + unseen; } else { memcpy(o, "loaded", 6); o += 6; } *o++ = ' '; int t = (int)((tnow() - ini_t) * 1000); char d[12]; int k = 0; do d[k++] = '0' + t % 10; while (t /= 10); while (k) *o++ = d[--k]; *o++ = 10; WriteFile(h, b, o - b, &n, 0);
}
#include "hang.h"
#include "race.h"
#include "lock.h"
/* MAD2SLIDE=0: sliders of objects that go with their level stay, as shipped. MAD2LEFT=1: at every end of a level the first slider gets the level's player as its object, and that is wiped as soon as the memory was given back. NAME.bin.slid: ms, nr, bits (target 1, anchor 2, values 4, 8, itself 16 in that memory), time left, name */
static char *put_name(char *, u8 *);
static void slide_log(u8 *s, int i, int bits, u32 left) {
    static void *f; char b[300], *o = b; u32 n; if (!f) { char m[300]; if (!GetEnvironmentVariableA("MAD2LOG", m, 280)) return; int l = 0; while (m[l]) l++; memcpy(m + l, ".slid", 6); f = CreateFileA(m, 0x40000000, 3, 0, 2, 0, 0); }
    hex(&o, (int)((now() - ini_t) * 1000)); hex(&o, i); hex(&o, bits); hex(&o, left); u8 *t = slide_wipe ? 0 : P(s, 0x38); const char *(__thiscall *mn)(void *) = sym("igCore.dll", "?getMetaName@igObject@Core@Gap@@QBEPBDXZ"); if (t && mn) { const char *c = mn(t); while (c && *c && o < b + 200) *o++ = *c++; *o++ = ' '; o = put_name(o, t); } *o++ = '\n'; WriteFile(f, b, o - b, &n, 0);
}
static u8 *slide_obj, *slide_gone, *slide_held;      /* MAD2LEFT=2: as 1, and somebody still holds the slider and gives it back after the memory is gone. MAD2SLIDE=2: only taken off the list (0690) */
 static void *slide_h; static void slide_note(const char *w, u32 a, u32 b, u32 c) { if (!slide_h) { char m[300]; if (!GetEnvironmentVariableA("MAD2LOG", m, 280)) return; int l = 0; while (m[l]) l++; memcpy(m + l, ".blocks", 8); slide_h = CreateFileA(m, 0x40000000, 3, 0, 2, 0, 0); }
    char b_[120], *o = b_; u32 n; hex(&o, (int)((now() - ini_t) * 1000)); while (*w) *o++ = *w++; *o++ = ' '; hex(&o, a); hex(&o, b); hex(&o, c); *o++ = '\n'; WriteFile(slide_h, b_, o - b_, &n, 0); }
static void slide_put(u8 *dir) {
    u8 *m = P(dir, 0x10), *l = sliders ? *sliders : 0; if (!m) return; u32 sum = 0; int k = *(int *)(m + 8); for (int i = 0; i < k; i++) sum += ((u32 *)P(m, 0x14))[2 * i] & 0x7ffffff;
    int in = slide_obj && in_file(dir, (u32)slide_obj); if (GetCurrentThreadId() != main_thread) slide_note("OTHER THREAD, blocks/bytes", k, sum, 0); slide_note(in ? "PLAYER in blocks/bytes/sliders" : "other     blocks/bytes/sliders", k, sum, l ? *(int *)(l + 8) : 0); slide_gone = 0;
    if (slide_wipe && in && l && *(int *)(l + 8) > 0) { void (__cdecl *as)(void *, void *) = sym("igCore.dll", "?igSmartPointerAssign@Gap@@YAXAAPAVigObject@Core@1@PAV231@@Z"); if (as) as((u8 *)begin(l)[0] + 0x38, slide_obj), slide_gone = slide_obj, slide_note("forced", (u32)slide_obj, 0, 0); if (slide_wipe == 2 && slide_gone) slide_held = begin(l)[0], __sync_fetch_and_add((u32 *)(slide_held + 4), 1); }
    if (in) slide_obj = 0;
}
static void slide_after(void) { u32 q[7]; if (slide_gone && VirtualQuery((u32)slide_gone, q, 28)) { slide_note("after: state/protection", q[4], q[5], *(u32 *)(*sliders + 8)); if (q[4] == 0x1000 && q[5] == 4) memset(slide_gone, 0, 0x80);
        if (slide_held) { *(u32 *)(slide_gone + 4) = 1; void (__cdecl *rel)(void *) = sym("igCore.dll", "?release@igObject@Core@Gap@@SAXPBV123@@Z"); slide_note("held slider: count/object", *(u32 *)(slide_held + 4) & 0x7ffff, (u32)P(slide_held, 0x38), 0); rel(slide_held); slide_note("held slider given back", 0, 0, 0); } }
    slide_held = 0; slide_gone = 0; }
static void hp_tick(void); static int crash_at, crash_made;      /* MAD2CRASH=ms: a crash on purpose at that time (as long as it is on the main thread), MAD2CRASH=-ms: on another thread */
static u32 API crash_now(void *x) { return *(volatile u32 *)x; }
static void test_tick(u8 *core, float s) { beat++; hp_tick(); if (run_give && !level() && ticks % 16 == 0) { u8 *p = player(); if (p) slide_obj = p; } if (crash_at && ticks * 1000 / 60 > (u32)(crash_at < 0 ? -crash_at : crash_at)) { int o = crash_at < 0; crash_at = 0; crash_made = 1; if (o) CreateThread(0, 0, crash_now, (void *)0x1234, 0, 0); else crash_now((void *)0x5c); } caps_run(); hang_main = GetCurrentThreadId(); lock_log(); play_step(); trail_add(unseen); asked_log(); tour_run(); win_test(); since_tick = 0; clip_say("    tick: nr/state,loaded/refs"); if (!race_main) race_main = GetCurrentThreadId(); race_main_too(); free_step(); eyes(); first_run(); set_run(); dump_run(); c_tick++; c_time += s; if (s > 0.02f) c_long++; second(); rec(0, s); }
static void test_draw(float a) { beat++; since_tick++; play_pics++; clip_say("    draw: tick/state,loaded/refs"); c_draw++; second(); rec(1, a); }
static char *put_name(char *o, u8 *x) { u8 *n; *o++ = '['; if (!IsBadReadPtr(x, 0x30)) { n = P(x, 8); if (!IsBadReadPtr(n, 80)) for (int i = 0; i < 79 && n[i] >= 32 && n[i] < 127; i++) *o++ = n[i]; } *o++ = ']'; *o++ = ' '; return o; }
static void crash_more(void *h) {
    char b[4096], *o = b; u32 w; u8 *m = GetModuleHandleA("ScriptInfoLib.dll"), *a = P(m, 0xa25c8); hex(&o, *(u32 *)(m + 0xa25b8)); hex(&o, (u32)a); o = put_name(o, a); hex(&o, *(u32 *)(m + 0xa26d4)); o = put_name(o, P(m, 0xa26d4)); *o++ = '\n';
    for (int k = 0; k < 48; k++) { int i = (trail_n + k) % 48; hex(&o, trail[i].ms); hex(&o, trail[i].tick); hex(&o, trail[i].nth); hex(&o, trail[i].state); hex(&o, trail[i].level); hex(&o, trail[i].scene); *o++ = '\n'; }
    WriteFile(h, b, o - b, &w, 0);
}
static int __stdcall crash(u32 **e) {       /* MAD2LOG.txt: code, address, registers, then what looks like return addresses, as DLL:offset */
    static int n; u32 *x = e[0], *c = e[1], w, at[7]; if (x[0] >> 28 != 0xc || crash_made) return 0;      /* made: run_test.py ends the game as soon as there is a crash log, and mad2patch_crash.txt would never be written */
    if (VirtualQuery(x[3], at, 28) && (at[1] == (u32)GetModuleHandleA("kernel32.dll") || at[1] == (u32)GetModuleHandleA("kernelbase.dll"))) return 0;      /* IsBadReadPtr trying a bad address: it deals with that itself (a 90 minute run was ended by this on 28 Dec) */
    { u8 *g = GetModuleHandleA("igCore.dll"), *q = GetModuleHandleA("ScriptInfoLib.dll"); u32 *p = (u32 *)c[49]; if (x[3] == (u32)g + 0x5d0ea) for (int i = 0; i < 4; i++) if (p[i] - (u32)q - 0x31740 < 0x100) return 0; }      /* the game's own at every quit once its video or controller menu was open: names kept in memory that is gone. Windows' loader deals with it */
    if (n++ > 3) return 0;
    char b[4096], *o = b, name[300]; GetEnvironmentVariableA("MAD2LOG", name, 290); int l = 0; while (name[l]) l++; memcpy(name + l, ".txt", 5);
    hex(&o, x[0]); hex(&o, x[3]); hex(&o, x[6]); for (int i = 39; i <= 49; i++) hex(&o, c[i]); *o++ = '\n';      /* edi esi ebx edx ecx eax ebp eip cs flags esp */
    u32 *sp = (u32 *)c[49];
    for (int i = -1, k = 0; i < 700 && k < 40; i++) {
        u32 a = i < 0 ? c[46] : sp[i], q[7]; if (a < 0x10000 || !VirtualQuery(a, q, 28) || q[4] != 0x1000 || !(q[5] & 0xf0) || q[6] != 0x1000000) continue;
        char f[300]; u32 m = GetModuleFileNameA((void *)q[1], f, 299), s = m; while (s && f[s - 1] != '\\') s--; memcpy(o, f + s, m - s); o += m - s; *o++ = ':'; hex(&o, a - q[1]); *o++ = '\n'; k++;
    }
    void *h = CreateFileA(name, 4, 3, 0, 4, 0, 0); WriteFile(h, b, o - b, &w, 0); if (n == 1) crash_more(h); CloseHandle(h); return 0;
}
/* MAD2BINK=1: every call to the clip decoder, in MAD2LOG.bink: ms, what, number of the picture, result. Wait and pictures: only when the result changes */
static int (__stdcall *b_open)(void *, u32), (__stdcall *b_close)(u8 *), (__stdcall *b_wait)(u8 *), (__stdcall *b_do)(u8 *), (__stdcall *b_next)(u8 *), (__stdcall *b_pause)(u8 *, int);
static void bink_say(const char *w, int a, int b, int c) {
    if (!bink_h) return;
    char s[120], *o = s; int v[4] = { (int)((now() - ini_t) * 1000), a, b, c }; u32 n;
    for (int i = 0; i < 4; i++) { u32 x = v[i] < 0 ? -v[i] : v[i]; char t[12]; int k = 0; if (v[i] < 0) *o++ = '-'; do t[k++] = '0' + x % 10; while (x /= 10); while (k) *o++ = t[--k]; *o++ = ' '; if (!i) { while (*w) *o++ = *w++; *o++ = ' '; } }
    *o++ = '\n'; WriteFile(bink_h, s, o - s, &n, 0);
}
static int bw_free, bw_busy, bk_do;
static int __stdcall t_open(void *f, u32 fl) { int r = b_open(f, fl); u8 *h = (u8 *)r; bink_say("open flags/handle/frames", fl, r, h ? *(int *)(h + 8) : 0); return r; }
static int __stdcall t_close(u8 *h) { bink_say("close at/done/busy", *(int *)(h + 0xc), bk_do, bw_busy); bk_do = bw_busy = bw_free = 0; return b_close(h); }
static int __stdcall t_wait(u8 *h) { int r = b_wait(h); if (r) bw_busy++; else bw_free++; return r; }
static int __stdcall t_do(u8 *h) { int r = b_do(h); if (bk_do++ % 30 == 0) bink_say("do at/result/busy", *(int *)(h + 0xc), r, bw_busy); return r; }
static int __stdcall t_pause(u8 *h, int on) { bink_say("pause on/at", on, *(int *)(h + 0xc), 0); return b_pause(h, on); }
static void clip_flush(u8 *s, int seen) { static int n; if (clip && bink_h && n < 400) { n++; bink_say("      flush: again/visible,scene/state", again, seen * 10 + (P(s, 0xa8) != 0), *(int *)(clip + 0x44)); } }
static void (__thiscall *c_close)(u8 *); static int (__thiscall *c_append)(void *, u8 *), (__thiscall *c_remove)(void *, u8 *); static int (__thiscall *c_opens)(u8 *);
static void __fastcall t_cclose(u8 *d, void *edx) { bink_say("  sprite closes the clip: draw/tick", since_tick, ticks, 0); c_close(d); }
static int __fastcall t_append(void *p, void *edx, u8 *i) { int r = c_append(p, i); static int n; static u8 *w; if (r || w != i || n++ < 5) bink_say("  append: info/result/draw", (int)i, r, since_tick); w = i; if (r & 255) { clip = i; clip_t = now(); } return r; }
static int __fastcall t_remove(void *p, void *edx, u8 *i) { int st = *(int *)(i + 0x44), r = c_remove(p, i); bink_say("  remove: info/state/result", (int)i, st, r); return r; }
static void bink_log(void) {
    char f[300]; if (!GetEnvironmentVariableA("MAD2BINK", f, 9) || !GetEnvironmentVariableA("MAD2LOG", f, 290)) return; int l = 0; while (f[l]) l++; memcpy(f + l, ".bink", 6); bink_h = CreateFileA(f, 0x40000000, 3, 0, 2, 0, 0);
    u8 *m = GetModuleHandleA("igBinkMovie.dll"); u32 old; if (!m) return; void **t = (void **)(m + 0xe100); VirtualProtect(t, 0x40, 4, &old);
    b_pause = t[0]; t[0] = t_pause; b_do = t[3]; t[3] = t_do; b_wait = t[4]; t[4] = t_wait; b_open = t[9]; t[9] = t_open; b_close = t[11]; t[11] = t_close; bink_say("start", (int)b_open, 0, 0);
    m = GetModuleHandleA("ViewerCommonLib.dll"); if (m) { t = (void **)(m + 0x3521c); VirtualProtect(t, 4, 4, &old); c_close = *t; *t = t_cclose; }
    m = GetModuleHandleA("igMovie.dll"); if (m) { t = (void **)(m + 0xd68c + 0x54); VirtualProtect(t, 8, 4, &old); bink_say("vtable append/remove", (u8 *)t[0] - m, (u8 *)t[1] - m, 0); c_append = t[0]; t[0] = t_append; c_remove = t[1]; t[1] = t_remove; }
}
static int (__stdcall *di_create)(void *, u32, void *, void **, void *), (__stdcall *di_enum)(void *, u32, void *, void *, u32), (__stdcall *di_device)(void *, const u32 *, void **, void *);
#include "feed.h"
static int __stdcall t_enum(void *d, u32 cls, void *cb, void *ref, u32 fl) { bink_say("DirectInput: list devices of class", cls, fl, 0); return cls == 0 || cls == 4 ? 0 : di_enum(d, cls, cb, ref, fl); }
static int __stdcall no_dinput(void *a, u32 b, void *c, void **d, void *e) {      /* keyboard and mouse only, or a real gamepad plays along */
    int r = di_create(a, b, c, d, e); if (r < 0 || !*d) return r; void **v = *(void ***)*d; u32 old;
    if (v[4] != t_enum) { VirtualProtect(v + 4, 4, 0x40, &old); di_enum = v[4]; v[4] = t_enum; if (mou_n + kbd_n) { VirtualProtect(v + 3, 4, 0x40, &old); di_device = v[3]; v[3] = t_device; } } return r;
}
#include "heap.h"
static void test_init(void) {
    AddVectoredExceptionHandler(1, crash);
    static char b[16384]; char *s = b; lock_init(); play_init(); pics_init(); snd_init(); ini_t = now(); bink_log(); actors = GetModuleHandleA("ActorInfoLib.dll");
    feed_init();
    if (GetEnvironmentVariableA("MAD2TICK", b, 9) && b[0] == '0') limit = 0;
    if (GetEnvironmentVariableA("MAD2WARP", b, 40)) { char *w = b; warp_lo = num(&w); warp_hi = num(&w); warp_n = num(&w); }
    if (GetEnvironmentVariableA("MAD2TWICE", b, 4)) { char *w = b; twice = num(&w); }
    if (GetEnvironmentVariableA("MAD2TOUR", tour, 2990)) { char *p = tour; tour_ms = num(&p); while (*p && tour_n < 64) { *p++ = 0; tours[tour_n++].name = p; while (*p && *p != ';') p++; } }
    if (GetEnvironmentVariableA("MAD2WHO", b, 20)) { char *w = b; who_ms = num(&w); }
    CreateThread(0, 0, (void *)hang_watch, 0, 0, 0);
    if (GetEnvironmentVariableA("MAD2PHOTO", b, 4) && b[0] == '0') photo_fix = 0; photo_wipe = GetEnvironmentVariableA("MAD2WIPE", b, 4) && b[0] == '1';
    if (GetEnvironmentVariableA("MAD2COPY", b, 4) && b[0] == '0') copy_fix = 0;      /* MAD2COPY=0: the screen effect's copy through memory, as shipped */
    if (GetEnvironmentVariableA("MAD2BONES", b, 4)) bones_fix = b[0] - '0'; if (GetEnvironmentVariableA("MAD2BOX", b, 4)) box_fix = b[0] - '0';      /* 0: as shipped; MAD2BOX=2: both are asked, NAME.bin.box counts what differs */
    if (GetEnvironmentVariableA("MAD2NAMES", b, 4) && b[0] == '0') name_fix = 0;      /* MAD2NAMES=0: names looked up in every draw call, as shipped */
    if (GetEnvironmentVariableA("MAD2HINT", b, 4) && b[0] == '0') hint_fix = 0;      /* MAD2HINT=0: another device in use: the picture that notes it comes late */
    if (GetEnvironmentVariableA("MAD2UPD", b, 4) && (b[0] == '0' || b[0] == '1')) { if (b[0] == '0') update_fix = 0; else update_old = 1; }      /* 1: the first version of the fix, which made figures in sprites anew */      /* MAD2UPD=0: sprites changed in a step without a picture stay as they were: empty buttons */
    if (GetEnvironmentVariableA("MAD2FILE", b, 4) && b[0] == '0') file_fix = 0;      /* MAD2FILE=0: no update of the files between two ticks */
    if (GetEnvironmentVariableA("MAD2ASK", b, 4) && b[0] == '0') ask_fix = 0;      /* MAD2ASK=0: another tick after one that asked for another level: crash after Exit Story */
    if (GetEnvironmentVariableA("MAD2RAW", b, 4)) t0 = ini_t;      /* the pad script counts from the start of the game, nothing is skipped */
    if (GetEnvironmentVariableA("MAD2STALL", b, 20)) { char *w = b; stall_lo = num(&w); stall_hi = num(&w); stall_n = num(&w); }
    if (GetEnvironmentVariableA("MAD2POSE", b, 20)) pose_fix = b[0] != '0';      /* 0: without poses() */
    if (GetEnvironmentVariableA("MAD2GATE", b, 20)) gate_fix = b[0] != '0';
    if (GetEnvironmentVariableA("MAD2RACE", b, 20)) { char *w = b; race_ms = num(&w); race_gap = num(&w); if (race_gap) CreateThread(0, 0, (void *)race_thread, 0, 0, 0); u8 *f = GetModuleHandleA("fmod.dll"); if (f) race_go = hook(f + 0x15b70, "\x51\x56\x8b\xf1\x8b\x4e\x30", 7, (void *)race); }
    race_init();
    heap_init();
    if (GetEnvironmentVariableA("MAD2SEC", b, 20)) { char *w = b; sec_ms = num(&w); }
    if (GetEnvironmentVariableA("MAD2SET", b, 600)) { char *w = b; while (*w && sets_n < 8) { int i = 0; while (*w && *w != ':') sets[sets_n].name[i++] = *w++; w++; sets[sets_n].val = num(&w); sets[sets_n++].ms = num(&w); if (*w == ';') w++; } }
    if (GetEnvironmentVariableA("MAD2DUMP", b, 20)) { char *w = b; dump_ms = num(&w); }
    if (GetEnvironmentVariableA("MAD2FIRST", b, 300)) { char *w = b; while (*w && first_c < 4) { int i = 0; while (*w && *w != ':') firsts[first_c].name[i++] = *w++; w++; firsts[first_c++].val = num(&w); if (*w == ';') w++; } }
    b[0] = 0; if (GetEnvironmentVariableA("MAD2HOME", b, 400)) for (char *w = b; *w && puts_n < 12;) { for (int i = 0; i < 3; i++) put[puts_n].at[i] = num(&w) * 0.01f; put[puts_n++].ms = num(&w); if (*w != ';') break; w++; }
    if (GetEnvironmentVariableA("MAD2SLIDE", b, 9)) slide_fix = b[0] - '0'; if (GetEnvironmentVariableA("MAD2LEFT", b, 9)) slide_wipe = b[0] - '0';
    if (GetEnvironmentVariableA("MAD2BODY", b, 9) && b[0] == '0') body_fix = 0;
    if (GetEnvironmentVariableA("MAD2CRASH", b, 9)) { char *w = b; crash_at = num(&w); }
    if (GetEnvironmentVariableA("MAD2MUTE", b, 9)) mute_fix = b[0] != '0';      /* MAD2MUTE=0: without a sound device as shipped */
    if (GetEnvironmentVariableA("MAD2PADS", b, 9)) pad_fix = b[0] != '0'; if (GetEnvironmentVariableA("MAD2SLOWPAD", b, 9)) { char *w = b; pad_slow = num(&w); }
    if (GetEnvironmentVariableA("MAD2WIN", b, 9)) windowed = b[0] != '0';
    if (GetEnvironmentVariableA("MAD2BOOST", b, 9)) boost = b[0] != '0';      /* these four like the ini's Boost, Hud, VSync, Fps */
    if (GetEnvironmentVariableA("MAD2HUD", b, 9)) hud = b[0] != '0';
    if (GetEnvironmentVariableA("MAD2REFUSE", b, 9)) refused = b[0] != '0';      /* the line in the corner painted as rectangles */
    if (GetEnvironmentVariableA("MAD2VSYNC", b, 9)) vsync = b[0] != '0';
    if (GetEnvironmentVariableA("MAD2CAP", b, 9)) { char *w = b; cap = num(&w); }
    if (GetEnvironmentVariableA("MAD2NAP", b, 9)) nap_with = b[0] != '0';      /* 0: the cap sleeps without the timer of its own */
    if (GetEnvironmentVariableA("MAD2SPEED", b, 9)) { char *w = b; int k = num(&w); if (k > 0) { qpc *= k; ini_t = base = last = now(); } }      /* the DLL's clock that many times faster: more landings in the same time (not near 60 fps, where the game uses its own clock) */
    b[0] = 0; if (GetEnvironmentVariableA("MAD2RES", b, 200)) for (char *w = b; *w && res_n < 8;) { res[res_n].ms = num(&w); res[res_n++].n = num(&w); if (*w == ';') w++; }
    if (GetEnvironmentVariableA("MAD2MIN", b, 20)) { char *w = b; min_ms = num(&w); if (*w) min_len = num(&w); }
    if (GetEnvironmentVariableA("MAD2DRAG", b, 40)) { char *w = b; for (int i = 0; i < 3; i++) drag[i] = num(&w); }
    if (GetEnvironmentVariableA("MAD2SEED", b, 20)) { char *w = b; seed2 ^= num(&w) * 7919; }
    if (GetEnvironmentVariableA("MAD2SMOOTH", b, 9)) smooth = b[0] != '0';
    if (GetEnvironmentVariableA("MAD2LOG", b, sizeof b)) out = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); if (out == (void *)-1) out = 0;
    GetEnvironmentVariableA("MAD2ACT", want, 39); b[0] = 0; GetEnvironmentVariableA("MAD2PAD", b, sizeof b);
    land = *s == 'l'; if (land) { steps = 1; b[0] = 0; } jumps = *s == 'j'; if (jumps) steps = 1; while (!jumps && *s && steps < 512) { int ms = num(&s); if (*s == 'l') { loop = ms; break; } key[steps].ms = ms; key[steps].b = num(&s); key[steps].x = num(&s); key[steps++].y = num(&s); if (*s == ';') s++; else break; }
    u8 *m = GetModuleHandleA("igDisplay.dll"); if (!m || !steps) return;       /* its import of XInputGetState (number 2) */
    for (u32 *d = (u32 *)(m + *(u32 *)(m + *(u32 *)(m + 60) + 24 + 104)); d[3]; d += 5) {
        char *n = (char *)m + d[3]; if ((n[0] | 32) == 'd' && (n[1] | 32) == 'i') { u32 old; VirtualProtect(m + d[4], 4, 0x40, &old); di_create = *(void **)(m + d[4]); *(void **)(m + d[4]) = no_dinput; continue; }      /* or a real pad plays along */
        if ((n[0] | 32) != 'x' || (n[1] | 32) != 'i') continue;
        for (u32 *o = (u32 *)(m + d[0]), *f = (u32 *)(m + d[4]); *o; o++, f++) if (*o == 0x80000002u) { u32 old; VirtualProtect(f, 4, 0x40, &old); *f = (u32)pad_state; }
    }
}

/* MAD2TEX=1: every render texture asked for, every one refused, and the device's parameters -> NAME.bin.tex */
static void *tex_f; static int (API *run_tex)(void *, u32, u32, u32, u32, u32, u32, void **, void *), (API *run_reset)(void *, u32 *); static void tex_say(const char *a, u32 *v, int n) { char b[400], *o = b; u32 w; while (*a) *o++ = *a++; for (int i = 0; i < n; i++) { *o++ = ' '; hex(&o, v[i]); } *o++ = 10; WriteFile(tex_f, b, o - b, &w, 0); }
static int API tex_new(void *d, u32 w, u32 h, u32 l, u32 use, u32 fmt, u32 pool, void **t, void *sh) { int r = run_tex(d, w, h, l, use, fmt, pool, t, sh); u32 v[7] = { w, h, l, use, fmt, pool, r }; if (r < 0 || use & 3) tex_say("texture w h levels usage format pool result", v, 7); return r; }
static int tex_fail;      /* MAD2TEX=1:n: the first n resets fail */
static int API tex_reset(void *d, u32 *p) { u32 v[15]; memcpy(v, p, 56); v[14] = tex_fail > 0 ? tex_fail--, 0x8876086c : run_reset(d, p); tex_say("reset", v, 15); return v[14]; }
static void tex_hook(void); static int (API *run_dx)(void *, u32, u32, u32, u32, u32, u32, void **); static int API dx_new(void *d, u32 w, u32 h, u32 l, u32 use, u32 fmt, u32 pool, void **t) { tex_hook(); int r = run_dx(d, w, h, l, use, fmt, pool, t); u32 v[7] = { w, h, l, use, fmt, pool, r }; if (r < 0 || use) tex_say("D3DXCreateTexture w h levels usage format pool result", v, 7);
    if (r < 0) { u32 m[4] = {0}; int q = ((int (API *)(void *, u32, u32 *))(*(void ***)d)[8])(d, 0, m); u32 z[5] = { m[0], m[1], m[2], m[3], q }; tex_say("  GetDisplayMode w h hz format result", z, 5); void *d3 = 0; ((int (API *)(void *, void **))(*(void ***)d)[6])(d, &d3);
        if (d3) { u32 c[3] = { ((int (API *)(void *, u32, u32, u32, u32, u32, u32))(*(void ***)d3)[10])(d3, 0, 1, m[3], use, 3, fmt), ((int (API *)(void *, u32, u32, u32, u32, u32, u32))(*(void ***)d3)[10])(d3, 0, 1, 22, use, 3, fmt), 0 }; int e = ((int (API *)(void *, u32, u32, u32, u32, u32, u32, void **, void *))(*(void ***)d)[23])(d, w, h, l, use, fmt, pool, t, 0); c[2] = e; tex_say("  CheckDeviceFormat with that format, with X8R8G8B8; CreateTexture directly", c, 3); } }
    return r; }
static u8 *tex_dev; static void tex_hook(void) {
    void *d = tex_dev ? P(tex_dev, 0xc) : 0; static void *seen_d; if (!d || d == seen_d) return; seen_d = d; u32 old; void **t = *(void ***)d;
    if (VirtualProtect(t, 200, 0x40, &old)) { if (t[23] != (void *)tex_new) { run_tex = t[23]; t[23] = tex_new; } if (t[16] != (void *)tex_reset) { run_reset = t[16]; t[16] = tex_reset; } tex_say("hooked", 0, 0); } }
static void setup_log(u8 *dev, void *want, int r) {
    char b[300]; if (!GetEnvironmentVariableA("MAD2TEX", b, 9)) return; if (!tex_dev) { char *q = b; num(&q); tex_fail = num(&q); } if (!tex_f && GetEnvironmentVariableA("MAD2LOG", b, 290)) { int l = 0; while (b[l]) l++; memcpy(b + l, ".tex", 5); tex_f = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); }
    u32 v[15]; memcpy(v, dev + 0x18, 56); v[14] = r; tex_say("setup: device +0x18..", v, 15); tex_dev = dev;
    if (!run_dx) { u8 *g = (u8 *)GetModuleHandleA("igGfx.dll") + 0x76db2; u32 old; if (g[0] == 0xff && g[1] == 0x25) { void **slot = *(void ***)(g + 2); if (VirtualProtect(slot, 4, 0x40, &old)) { run_dx = *slot; *slot = dx_new; } } } }
