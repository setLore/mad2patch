/* lock.h (test build only). MAD2LOCK="fps:seed": the game on a clock of its own, so that two runs can be compared step by step. Every picture takes 1/fps s of that clock (fps 0: a wild mix of 15..1000 with
 * stutters, by seed), whatever it really took, and the real tick()/pass()/draw() decide what to do with it. Every step is 1/60 s; random numbers, sound and pad go by steps. So every step must do the same at any fps:
 * NAME.bin.lock holds, step by step, every script value, reference and actor that changed (fps/locksteps.py compares). "ref:seed": one step, one picture, always: the original at 60 fps.
 * While a level loads (other thread, real time) no steps are made. */
static int lock_fps, lock_ref; static u32 lock_r1, lock_r2, lock_r3, lock_draws, lock_t, lock_n, lock_main, lock_flags; static double fm_due, fm_done; static void *lock_core;
u32 *lock_scene, lock_quiet;
static u32 xs32(u32 *s) { *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5; return *s; }
static double tnow(void) { return lock_on ? lock_n * TICK : now(); }
static double lock_len(void) {
    static int left; static double d; static const short F[] = { 15, 17, 20, 24, 30, 36, 45, 50, 55, 60, 72, 90, 120, 144, 240, 1000 };
    if (lock_ref) return TICK; if (lock_fps) return 1.0 / lock_fps;
    if (left-- <= 0) { left = 3 + xs32(&lock_r3) % 100; d = 1.0 / F[xs32(&lock_r3) & 15]; }
    return xs32(&lock_r3) % 50 ? d : d + (xs32(&lock_r3) % 300) * 0.001;
}
/* random numbers of the scripts and particles: igRandomNumber's method +0x50; those asked for while drawing or by other threads come from elsewhere, so that the number of pictures does not matter */
static int lock_drawing = 1; static u32 lock_rd = 77777, lock_ro = 99999;
/* MAD2RND=from:to: who asks for random numbers in those steps -> NAME.bin.rnd: step, then 7 addresses found on the stack, module number << 24 | offset (fps/lockrnd.py) */
static u32 rnd_from, rnd_to; static void *rnd_f;
static void rnd_log(u32 *sp) {
    static const char *const M[] = { "ScriptInfoLib.dll", "ActorRTLib.dll", "ParticleRTLib.dll", "SoundRTLib.dll", "ActorInfoLib.dll", "ParticleInfoLib.dll", "ViewerCommonLib.dll", "SpriteRTLib.dll", "PlacementRTLib.dll", "igInsight.dll", "ModelRTLib.dll", "ViewportRTLib.dll", "LightRTLib.dll" }; enum { MN = sizeof M / 4 };
    static u32 lo_[MN], hi[MN]; u32 r[8] = { lock_n }, w; int n = 1;
    if (!rnd_f) { for (int i = 0; i < MN; i++) if ((lo_[i] = (u32)GetModuleHandleA(M[i]))) hi[i] = lo_[i] + *(u32 *)(lo_[i] + *(u32 *)(lo_[i] + 0x3c) + 0x1c) + 0x1000; char b[300]; int l = 0; if (!GetEnvironmentVariableA("MAD2LOG", b, 290)) return; while (b[l]) l++; memcpy(b + l, ".rnd", 5); rnd_f = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); }
    for (int i = 0; i < 400 && n < 8; i++) for (int k = 0; k < MN; k++) if (sp[i] - lo_[k] - 0x1000 < hi[k] - lo_[k] - 0x1000 && lo_[k]) { u8 *c = (u8 *)sp[i]; if (c[-5] == 0xe8 || c[-6] == 0xff || c[-2] == 0xff || c[-3] == 0xff) r[n++] = k << 24 | (sp[i] - lo_[k]); }
    WriteFile(rnd_f, r, 32, &w, 0);
}
static u32 __fastcall lock_rand(void *o, void *edx) { u32 me = GetCurrentThreadId(); if (me != lock_main) { static struct { u32 id, turn, s; } th[16]; for (int i = 0; i < 16; i++) { if (th[i].turn == lock_ro && th[i].id == me) return xs32(&th[i].s); if (th[i].turn != lock_ro) { th[i].id = me; th[i].turn = lock_ro; th[i].s = 99999; return xs32(&th[i].s); } } return xs32(&lock_rd); } if (lock_drawing) return xs32(&lock_rd); lock_draws++; if (lock_n >= rnd_from && lock_n < rnd_to) rnd_log((u32 *)__builtin_frame_address(0)); return xs32(&lock_r1); }
/* the core's timer */
static u32 (__thiscall *run_timer)(void *); static u32 __fastcall lock_timer(u8 *t, void *edx) { return lock_core && (t == lock_core || GetCurrentThreadId() == lock_main) ? lock_t : run_timer(t); }      /* the others too: waves and moving textures */
/* the system clock, when ViewerCommonLib asks (waves) */
static unsigned long long (*run_ticks)(void); static u32 view_lo; static s64 view_tps;
static unsigned long long lock_ticks(void) { u32 from = (u32)__builtin_return_address(0); return lock_core && view_tps && from - view_lo < 0x100000 ? (unsigned long long)(s64)(lock_n * (double)view_tps / 60) : run_ticks(); }
/* FMOD: no output, mixed only as far as the steps have come */
static int (API *fm_init)(void *, int, u32, void *), (API *fm_update)(void *); static void *fm_sys;
static int API lock_fminit(void *s, int n, u32 fl, void *x) { int (API *out)(void *, int) = (void *)GetProcAddress(GetModuleHandleA("fmod.dll"), "?setOutput@System@FMOD@@QAG?AW4FMOD_RESULT@@W4FMOD_OUTPUTTYPE@@@Z"); lock_flags |= 1; int r = out ? out(s, 4) : 0; if (!r) lock_flags |= 2; fm_sys = s; return fm_init(s, n, fl | 1, x); }
static int (API *fm_sound)(void *, const char *, u32, void *, void **);      /* streams opened at once, not some time later by another thread */
static int API lock_fmsound(void *s, const char *n, u32 mode, void *x, void **out) { return fm_sound(s, n, mode & ~0x10000u, x, out); }
static int (API *fm_state)(void *, int *, u32 *, u8 *);      /* is the stream's buffer full? depends on real time: always, here */
static int API lock_fmstate(void *s, int *st, u32 *pc, u8 *hungry) { int a = 0, r = fm_state(s, &a, pc, hungry); if (!r && a != 2) { a = 0; if (hungry) *hungry = 0; } if (st) *st = a; return r; }
static int API lock_fmupdate(void *s) { fm_sys = s; return 0; }
static void *lock_f; static u32 lb[65536]; static int lb_n;
static void lock_put(const void *p, int words) { if (!lock_f) return; if (lb_n + words > 60000) { u32 w; WriteFile(lock_f, lb, lb_n * 4, &w, 0); lb_n = 0; } memcpy(lb + lb_n, p, words * 4); lb_n += words; }
static void lock_step(u8 *core) {      /* right before the game's step */
    { extern u32 *lock_scene; extern u32 lock_quiet; static u32 was; u32 v = lock_scene ? *lock_scene : 0; if (v != was) { was = v; lock_quiet = lock_n + 40; } if (lock_n < lock_quiet) Sleep(12); }
    lock_core = P(core, 0x30); lock_main = GetCurrentThreadId(); lock_drawing = 0; lock_n++; lock_t = (u32)(lock_n * (262144.0 / 60)); F(core, 0x38) = (float)(lock_t * 3.814697265625e-6 - TICK);
    fm_due += TICK; if (fm_sys && lock_flags & 2) while (fm_done + 1024 / 48000.0 <= fm_due) { fm_update(fm_sys); fm_done += 1024 / 48000.0; }
}
/* scenes load their animations on another thread, in real time: the first second of a level and of a scene (Cutscene State) goes at real speed */
static int lock_settled, no_jump;      /* MAD2JUMP=0: the steps are not counted on to a fixed number after loading (as before 27.12. 19:06) */
static u32 loading_turns, lock_from, lock_to;      /* MAD2ALL=from:to: the places of all actors in every one of these steps */
static int lock_turn(u8 *core) {
    beat++;
    lock_now += lock_len(); static u32 was; u32 l = level(); if (l != was) { static u32 asked_n; if (l && !was) asked_n = lock_n; was = l; loading_turns = 0; lock_settled = !l; if (l) lock_ro++; else if (lock_n < asked_n + 40 && !no_jump) { lock_n = asked_n + 40; fm_due = fm_done = lock_n * TICK; } }      /* however many steps the loading took: it goes on from the same one */ if (l) { lock_rd = 77777 + lock_n; lock_scene = 0; }
    if (l && loading_turns++ >= 12) {
        static int (API *peek)(void *, void *, u32, u32, u32), (API *give)(void *); u32 msg[8]; if (!peek) { peek = sym("USER32.dll", "PeekMessageA"); give = sym("USER32.dll", "DispatchMessageA"); } while (peek && peek(msg, 0, 0, 0, 1)) give(msg);      /* the window's size must arrive as in the game, which goes on while loading */
        asked(); Sleep(1); last = base = now(); drawn = 0; return 1; }
    if (!l && !lock_ref) return 0;
    if (windowed) hold(now()); asked(); entered++; last = base = now(); drawn = 0; ticks++; step(core); test_tick(core, F(core, 0x3c)); return 1;      /* hold: else the menus stay shifted after a change of the resolution */
}
/* what is compared: values (+0x24), references (+0x24), actors and sprites (state +0xa0; place +0x50) */
static u32 nhash(const char *q) { u32 h = 2166136261u; while (*q) h = (h ^ (u8)*q++) * 16777619u; return h; }
enum { LO = 24000 }; static struct { u8 *o; u32 kind, was[4], h, at[3], nm; } lo[LO]; static int lo_n; static u32 lock_vt[4];
static void lock_find(u8 *b, u32 n) { if (b == (u8 *)lo || b == (u8 *)lb) return; for (u32 i = 0; i + 0xa4 < n; i += 4) { u32 v = *(u32 *)(b + i); for (int k = 0; k < 4; k++) if (v == lock_vt[k] && lo_n < LO && *(u32 *)(b + i + 4) & 0x7ffff && b + i != (u8 *)&lock_vt[k]) { char *nm = *(char **)(b + i + 8); if ((u32)nm < 0x10000 || IsBadReadPtr(nm, 48)) continue; if (k == 2) { int j = 0; while (nm[j] >= 32 && nm[j] < 127) j++; if (!j || nm[j]) continue; } lo[lo_n].o = b + i; lo[lo_n].kind = k; lo[lo_n].h = nhash(nm); lo[lo_n].nm = (u32)nm; memcpy(lo[lo_n].at, b + i + 0x50, 12); lo_n++; } } }
static void lock_scan(void) {
    static const char *const N[4] = { "??_7ValueInfo@TFBScriptInfo@Gap@@6B@", "??_7ScriptReference@TFBScriptInfo@Gap@@6B@", "??_7ActorInfo@TFBActorInfo@Gap@@6B@", "??_7SpriteInfo@TFBSpriteInfo@Gap@@6B@" }, *const D[4] = { "ScriptInfoLib.dll", "ScriptInfoLib.dll", "ActorInfoLib.dll", "SpriteInfoLib.dll" };
    for (int i = 0; i < 4; i++) lock_vt[i] = (u32)sym(D[i], N[i]); lo_n = 0; each(lock_find); u32 h[16] = { 0x53000000, lock_n, lo_n, lock_flags, lock_vt[0], lock_vt[1], lock_vt[2], lock_vt[3] }; lock_put(h, 8);
    for (int i = 0; i < lo_n; i++) { u32 r[15] = { 0x4f000000 | lo[i].kind, i, (u32)lo[i].o }; char *nm = *(char **)(lo[i].o + 8); for (int k = 0; k < 47 && nm[k]; k++) ((char *)(r + 3))[k] = nm[k]; lock_put(r, 15); for (int k = 0; k < 4; k++) lo[i].was[k] = 0x7fc12345; }
}
static void play_real(void);
static u32 lock_end;      /* MAD2STEPS=n: after n steps NAME.bin.done is made, and run_test.py ends the game */
static void lock_log(void) {      /* right after the game's step */
    if (lock_end && lock_n == lock_end) { char b[300]; if (GetEnvironmentVariableA("MAD2LOG", b, 290)) { int k = 0; while (b[k]) k++; memcpy(b + k, ".done", 6); u32 w; if (lock_f) { WriteFile(lock_f, lb, lb_n * 4, &w, 0); lb_n = 0; } CloseHandle(CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0)); } }
    static u32 was; static int fresh = 1; if (!lock_on && !play_on) return; lock_drawing = 1; u32 l = level(); if (was && !l) fresh = 1; was = l; if (!lock_on) { play_real(); if (fresh && !l && now() - ini_t > 8) { fresh = 0; lock_scan(); } return; } if (!lock_f) return;
    if (fresh && !l) { fresh = 0; lock_scan(); lock_quiet = lock_n + 60; u32 h = nhash("Cutscene State"); lock_scene = 0; for (int i = 0; i < lo_n; i++) if (lo[i].kind == 0 && lo[i].h == h) { lock_scene = (u32 *)(lo[i].o + 0x24); break; } }
    u32 *h = 0, view = 0, head[6] = { 0x54000000, lock_n, 0, lock_draws, l, 0 }, place = 0; { static u32 *(__thiscall *vm)(void *); if (!vm) vm = sym("ViewportInfoLib.dll", "?logicMatrix@ViewportInfo@TFBViewportInfo@Gap@@UAEAAVigMatrix44f@Math@3@XZ"); u8 *vp = viewport(); if (vp && vm && P(vp, 0x13c)) { u32 *m = vm(vp); for (int k = 0; k < 16; k++) view = (view ^ m[k]) * 16777619u; } head[5] = view; } if (lb_n > 5000) lock_put(head, 0); static u32 ch[2 * 9000]; int n = 0;
    for (int i = 0; i < lo_n; i++) {
        u8 *o = lo[i].o; if (*(u32 *)o != lock_vt[lo[i].kind] || !(*(u32 *)(o + 4) & 0x7ffff) || *(u32 *)(o + 8) != lo[i].nm) continue;      /* gone, or its memory in use for something else */
        if (lo[i].kind < 2) { u32 v = *(u32 *)(o + 0x24); if (v != lo[i].was[0] && n < 9000) { lo[i].was[0] = v; ch[2 * n] = i; ch[2 * n++ + 1] = v; } continue; }
        u32 st = *(u32 *)(o + 0xa0); if (st != lo[i].was[0] && n < 9000) { lo[i].was[0] = st; ch[2 * n] = i; ch[2 * n++ + 1] = st; }
        if (lo[i].kind == 2) { u32 mix = lo[i].h; int moved = 0; for (int k = 0; k < 3; k++) if (*(u32 *)(o + 0x50 + 4 * k) != lo[i].at[k]) { moved = 1; lo[i].at[k] = *(u32 *)(o + 0x50 + 4 * k); } for (int k = 0; k < 3; k++) { u32 v = *(u32 *)(o + 0x50 + 4 * k); mix = (mix ^ v) * 16777619u; if ((lock_n % 15 == 0 || (lock_n >= lock_from && lock_n < lock_to)) && v != lo[i].was[1 + k] && n < 9000) { lo[i].was[1 + k] = v; ch[2 * n] = i | (k + 1) << 24; ch[2 * n++ + 1] = v; } } mix ^= mix >> 15; if (moved) place += mix * 2654435761u; }
    }
    head[0] |= n; head[2] = place; lock_put(head, 6); lock_put(ch, 2 * n);
    static u32 flushed; if (lock_n - flushed > 60) { flushed = lock_n; u32 w; WriteFile(lock_f, lb, lb_n * 4, &w, 0); lb_n = 0; }
}
static void lock_init(void) {
    char b[300]; if (!GetEnvironmentVariableA("MAD2LOCK", b, 40)) return; char *p = b; lock_on = 1; if (*p == 'r') { lock_ref = 1; while (*p && *p != ':') p++; if (*p) p++; } else lock_fps = num(&p);
    int s = num(&p) + 1; lock_r1 = s * 2654435761u | 1; lock_r2 = s * 40503u | 1; lock_r3 = s * 1103515245u | 1; base = last = 0;
    if (GetEnvironmentVariableA("MAD2LOG", b, 290)) { int l = 0; while (b[l]) l++; memcpy(b + l, ".lock", 6); lock_f = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); if (lock_f == (void *)-1) lock_f = 0; }
    if (GetEnvironmentVariableA("MAD2STEPS", b, 40)) { p = b; lock_end = num(&p); }
    if (GetEnvironmentVariableA("MAD2JUMP", b, 40)) no_jump = b[0] == '0';
    if (GetEnvironmentVariableA("MAD2RND", b, 40)) { p = b; rnd_from = num(&p); rnd_to = num(&p); }
    if (GetEnvironmentVariableA("MAD2ALL", b, 40)) { p = b; lock_from = num(&p); lock_to = num(&p); }
    u32 old; u8 *u = GetModuleHandleA("igUtils.dll"), *f = GetModuleHandleA("fmod.dll"), *c = GetProcAddress(GetModuleHandleA("igCore.dll"), "?getElapsedTicks@igTimer@Core@Gap@@QBEIXZ");
static const char *const RN[] = { "??_7igRandomNumber@Utils@Gap@@6B@", "??_7igMersenneTwisterRandomNumber@Utils@Gap@@6B@" };      /* the second is the one in use */
    for (int i = 0; i < 2; i++) { void **v = u ? (void *)GetProcAddress(u, RN[i]) : 0; if (v) { VirtualProtect(v + 20, 4, 0x40, &old); v[20] = lock_rand; lock_flags |= 4 << 8 * i; } }
    { u8 *g = GetProcAddress(GetModuleHandleA("igCore.dll"), "?getSystemTicks@igTimer@Core@Gap@@SA_KXZ"); s64 *ps = (s64 *)GetProcAddress(GetModuleHandleA("igCore.dll"), "?_systemTicksPerSecond@igTimer@Core@Gap@@2_KA"); view_lo = (u32)GetModuleHandleA("ViewerCommonLib.dll"); if (ps) view_tps = *ps; if (g && (run_ticks = hook(g, (char *)g, 6, (void *)lock_ticks))) lock_flags |= 0x1000; }
    if ((run_timer = hook(c, "\x53\x56\x8b\xf1\x80\x7e\x08\x00", 8, (void *)lock_timer))) lock_flags |= 8;
    if (f) { fm_init = hook(f + 0x63780, "\x8b\x4c\x24\x04\x85\xc9", 6, (void *)lock_fminit); fm_update = hook(f + 0x621a0, "\x8b\x4c\x24\x04\x85\xc9", 6, (void *)lock_fmupdate); fm_state = hook(f + 0x53790, "\x8b\x4c\x24\x04\x85\xc9", 6, (void *)lock_fmstate); if (fm_state) lock_flags |= 128; fm_sound = hook(f + 0x60e90, "\x8b\x4c\x24\x04\x85\xc9", 6, (void *)lock_fmsound); if (fm_sound) lock_flags |= 64; if (fm_init) lock_flags |= 16; if (fm_update) lock_flags |= 32; }
}
/* MAD2PLAY="seed:what" (with MAD2LOCK): a player that never gets tired, the same one in every run, since all it does goes by steps. what, added up: 1 jumps to things in the level (a trigger, a figure ...), 2 falls out of the level, 4 goals complete or
 * fail, 8 pause menu, 16 cheats, 32 another level at any of its checkpoints, 64 hurt, 128 no running and fighting at all. 512 never quits the game. NAME.bin.play: what it did beyond running about */
static char play_at[40];      /* the level */
static u32 play_seed; static int play_what, play_until, play_next, play_menu; static void *play_f;
static int rn(int n) { return xs32(&lock_r2) % n; }
static void play_say(const char *a, const char *b, int v) { char s[200], *o = s; hex(&o, lock_n); while (*a) *o++ = *a++; *o++ = ' '; for (int i = 0; b && b[i] && i < 60; i++) *o++ = b[i]; *o++ = ' '; hex(&o, v); *o++ = 10; u32 w; if (play_f) WriteFile(play_f, s, o - s, &w, 0); }
static int alive(int i) { return *(u32 *)lo[i].o == lock_vt[lo[i].kind] && *(u32 *)(lo[i].o + 8) == lo[i].nm && *(u32 *)(lo[i].o + 4) & 0x7ffff; }      /* the level throws things away while it runs */
static u32 *play_var(const char *n) { u32 h = nhash(n); for (int i = 0; i < lo_n; i++) if (lo[i].kind == 0 && lo[i].h == h && alive(i)) return (u32 *)(lo[i].o + 0x24); return 0; }
static int play_loads;
static int play_quits(void) {      /* the title menu asks "Quit?": a reference of its script points to the text SG_quit_confirmation_PC then, so more things refer to that than just after loading. With 512 the player says no, or a run of 90 minutes ends early */
    static int at = -1; static u32 q, rest; if (at != play_loads) { at = play_loads; q = tour_find("SG_quit_confirmation_PC"); rest = q ? *(u32 *)(q + 4) & 0x7ffff : 0; play_say("quit text", "", rest); }
    if (!q || IsBadReadPtr((void *)q, 12) || (*(u32 *)(q + 4) & 0x7ffff) <= rest) return 0; play_say("quit asked: no", 0, 0); return 1;
}
static u8 *play_actor(u32 r) {      /* one with a name of its own, the same in every run */
    u8 *best = 0; u32 bh = ~0u; for (int i = 0; i < lo_n; i++) if (lo[i].kind == 2 && alive(i)) { u32 h = lo[i].h, x = (h ^ r) * 2654435761u; x ^= x >> 15; float *p = &F(lo[i].o, 0x50); if (x == bh) { best = 0; continue; } if (x < bh && dot(p, p) > 1 && dot(p, p) < 1e8f) { bh = x; best = lo[i].o; } } return best;
}
static void put_there(u8 *, const float *); static void play_put(const float *at) { u8 *p = player(); if (p && (u32)P(p, 0x160) > 0x10000) put_there(p, at); }
static const char *const CHEATS[] = { "DF_Alex_Fast_Mango", "DF_Giant_Frogs", "DF_Gloria_Buttbounce", "DF_Gloria_Pepper_Charge", "DF_Gloria_swims_backwards", "DF_Invincible_Alex", "DF_Invincible_Gloria", "DF_Invincible_Marty", "DF_Invisible_Zooster", "Cheat_GiantMangoes", "Cheat_Heads", "Cheat_Marty_SprintJuice", "Cheat_Penguin_Mangoes", "Cheat_Supercheat" };
static struct { char *name; u32 obj; } files[64]; static int files_n; static u32 file_var;
static void play_files(void) {      /* the levels' names, see tour_run */
    file_var = tour_find("Change Level"); u32 a = tour_find("filename_Waterhole"), v = a ? *(u32 *)a : 0; while (v && !IsBadReadPtr((void *)(a - 0x34), 0x34) && *(u32 *)(a - 0x34) == v) a -= 0x34; files_n = 0;
    for (; v && files_n < 64 && !IsBadReadPtr((void *)a, 0x34) && *(u32 *)a == v; a += 0x34) { char *q = *(char **)(a + 8); if (IsBadReadPtr(q, 40) || q[0] != 'f' || q[8] != '_') continue; if (has(q, "Demo") || has(q, "enchanted") || has(q, "pinball") || (has(q, "_diving") && !has(q, "loc"))) continue; files[files_n].name = q; files[files_n++].obj = a; }
}
static void play_step(void) {      /* after each step */
    static float put[3]; static int putting; static u32 *paused; static int scan_was = -1; static u32 seen; if (!play_on) return; if (seen != lo[0].was[1] + (u32)lo_n) seen = lo[0].was[1] + lo_n;
    static int loads, late = 1; if (level()) { u16 *w = (u16 *)level(); int k = 0; for (; w[k] && k < 39; k++) play_at[k] = (char)w[k]; play_at[k] = 0; play_b = 0; play_x = play_y = 0; if (!late) loads++; late = 1; putting = 0; scan_was = -1; play_menu = 0; return; }
    if (late && lock_on && !lock_settled && !no_jump) return;
    if (late) { late = 0; play_loads++; if (play_what & 512 && (play_at[0] | 32) == 't' && (play_at[1] | 32) == 'i') play_quits(); if (lock_on) { lock_r2 = (play_seed + loads * 7919) | 1; lock_r1 = (play_seed * 31 + loads * 104729) | 1; } play_until = lock_n + 30; play_next = lock_n + 200 + rn(300); }
    if (scan_was != lo_n) { scan_was = lo_n; paused = play_var("pause state"); if (!files_n && play_what & 32) play_files(); }
    if (putting > 0) { putting--; play_put(put); }
    if (play_what & 512 && putting <= 0) {      /* out of the level where nothing catches it: after 95 s, 2890 m down, the physics end and place and camera are no numbers any more (in the original too) */
        u8 *p = player(), *b = p && (u32)P(p, 0x160) > 0x10000 ? P(P(p, 0x160), 0x54) : 0, *a; if ((u32)b > 0x10000 && F(b, 0xd4) < -300 && (a = play_actor(xs32(&lock_r2)))) { memcpy(put, &F(a, 0x50), 12); put[1] += 1; putting = 6; play_say("fell 300 m, to", *(char **)(a + 8), 0); }
    }
    if ((int)lock_n >= play_next) {
        play_next = lock_n + 90 + rn(500); int k = rn(100); u8 *a;
        if (k < 45 && play_what & 1 && (play_at[0] | 32) != 'g' && (play_at[0] | 32) != 'c' && !has(play_at, "golf") && !has(play_at, "olf_mini")) { if ((a = play_actor(xs32(&lock_r2)))) { memcpy(put, &F(a, 0x50), 12); put[1] += 1; putting = 6; play_say("to", *(char **)(a + 8), 0); } }
        else if (k < 52 && play_what & 2 && (play_at[0] | 32) != 'g' && (play_at[0] | 32) != 'c') { u8 *p = player(); if (p) { memcpy(put, &F(p, 0x50), 12); put[1] -= 60; putting = 4; play_say("falls", 0, 0); } }
        else if (k < 60 && play_what & 4) { const char *n = rn(3) ? "Goal Complete" : "Goal Failed"; u32 *v = play_var(n); if (v) { *v = 1; play_say("goal", n, 1); } }
        else if (k < 75 && play_what & 8) { play_b = 16; play_x = play_y = 0; play_until = lock_n + 6; play_menu = 4 + rn(12); play_say("pause", 0, 0); return; }
        else if (k < 85 && play_what & 16) { const char *n = CHEATS[rn(14)]; u32 *v = play_var(n); int x = rn(3); if (v) { *v = x; play_say("cheat", n, x); } }
        else if (k < 88 && play_what & 64) { u32 *v = play_var("PlayerHealth"); if (v) { *v = 0; play_say("health 0", 0, 0); } }
        else if (k < 95 && play_what & 32 && files_n && file_var) { int i = rn(files_n), s = rn(3) ? rn(12) : 0; u32 *v = play_var("start_point"); if (v) *v = s; ++*(u32 *)(files[i].obj + 4); *(u32 *)(file_var + 0x24) = files[i].obj; play_say("level", files[i].name, s); play_next += 600; }
    }
    if ((int)lock_n < play_until) return;
    play_x = play_y = play_rx = play_ry = 0; play_lt = play_rt = 0;
    int menus = (play_at[0] | 32) == 't' && (play_at[1] | 32) == 'i';      /* title */
    if (play_menu > 0 || menus || (paused && *paused)) {      /* in a menu: a button, then none */
        static int up; if ((up = !up)) { play_b = 0; play_until = lock_n + 8 + rn(25); return; } if (play_menu) play_menu--; int k = rn(100); play_b = k < 40 ? 0x1000 : k < 50 ? 0x2000 : k < 53 ? 16 : k < 55 ? 0x100 << rn(2) : k < 57 ? 0x4000 << rn(2) : 1 << rn(4); if (play_what & 512 && menus && play_b == 0x1000 && play_quits()) play_b = 0x2000; play_until = lock_n + 5; return; }
    if (play_what & 128) { play_b = 0; play_until = lock_n + 60; return; }
    static const short D[8][2] = { {0, 32767}, {23170, 23170}, {32767, 0}, {23170, -23170}, {0, -32767}, {-23170, -23170}, {-32767, 0}, {-23170, 23170} }; static int d; if (rn(3) == 0) d = rn(8);
    play_b = 0; if (rn(12)) { play_x = D[d][0]; play_y = D[d][1]; } int k = rn(100); play_until = lock_n + 6 + rn(40);
    if (k < 35) { play_b = 0x1000; play_until = lock_n + 4 + rn(14); } else if (k < 50) { play_b = 0x4000; play_until = lock_n + 4 + rn(10); } else if (k < 58) { play_b = 0x2000; play_until = lock_n + 4 + rn(30); } else if (k < 66) { play_b = 0x8000; play_until = lock_n + 4 + rn(10); }
    else if (k < 70) play_b = 0x100; else if (k < 74) play_b = 0x200; else if (k < 77) play_lt = 255; else if (k < 80) play_rt = 255; else if (k < 84) { play_rx = D[rn(8)][0]; play_ry = D[rn(8)][1] / 2; } else if (k < 85) play_b = 1 << rn(4);
}
/* MAD2PLAY without MAD2LOCK: in real time. what + 256: another cap every few seconds (15 .. none) and stutters; every 5 s a line "alive": pictures and steps since the last, the level, the player's place (cm) */
static u32 play_pics;
static void play_real(void) {
    static double next, cap_t; static u32 pics, st; double t = now(); lock_n++; lock_main = GetCurrentThreadId();
    if (play_what & 256 && t > cap_t) { static const short C[] = { 15, 20, 24, 30, 45, 60, 75, 120, 144, 240, 0 }; cap_t = t + 3 + rn(9); cap = C[rn(11)]; }
    if (play_what & 256 && rn(400) == 0) Sleep(30 + rn(rn(4) ? 200 : 900));
    if (t < next) return; next = t + 5; char s[200], *o = s; u32 l = level(), w; u8 *p = player(); hex(&o, lock_n); memcpy(o, "alive ", 6); o += 6; hex(&o, lock_n - st); st = lock_n; hex(&o, cap); hex(&o, play_pics - pics); pics = play_pics;
    for (int k = 0; k < 3; k++) hex(&o, p ? (int)F(p, 0x50 + 4 * k) : 0x7fffffff); if (l) for (u16 *c = (u16 *)l; *c && o < s + 180; c++) *o++ = (char)*c; *o++ = 10; if (play_f) WriteFile(play_f, s, o - s, &w, 0);
}
static void play_init(void) {
    char b[300]; if (!GetEnvironmentVariableA("MAD2PLAY", b, 40)) return; char *p = b; play_on = 1; play_seed = lock_r2 = (num(&p) + 1) * 2246822519u | 1; play_what = num(&p); { char e[40]; if (GetEnvironmentVariableA("MAD2FROM", e, 39)) memcpy(play_at, e, 40); }
    if (GetEnvironmentVariableA("MAD2LOG", b, 290)) { int l = 0; while (b[l]) l++; memcpy(b + l, ".play", 6); play_f = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); if (play_f == (void *)-1) play_f = 0; }
}
#define DCALL(o, i, ...) ((int (API *)(void *, ##__VA_ARGS__))(*(void ***)(o))[i])
/* MAD2SND=1: every sound the game starts or stops -> NAME.bin.snd: step (ms in real time), +/-, name, result */
static void *snd_f; static int (__thiscall *snd_play)(void *, u8 *); static void (__thiscall *snd_stop)(void *, u8 *);
static int snd_who(char *b) {      /* in the steps of MAD2RND: what called it, module:offset */
    static const char *const M[] = { "ScriptInfoLib.dll", "ActorRTLib.dll", "ActorInfoLib.dll", "ParticleRTLib.dll", "ModelRTLib.dll", "PlacementRTLib.dll", "TfbHavokLibrary.dll", "SpriteRTLib.dll", "igAnim.dll", "igSg.dll", "ViewerCommonLib.dll", "havokLinkInfoLib.dll", "ScriptRTLib.dll", "Mad2.exe" }; int l = 0; u32 *sp = (u32 *)__builtin_frame_address(0);
    for (int i = 0, n = 0; i < 1500 && n < 34; i++) for (int k = 0; k < (int)(sizeof M / 4); k++) { u32 m = (u32)GetModuleHandleA(M[k]); if (!m || sp[i] - m - 0x1000 >= 0xc0000) continue; u8 *c = (u8 *)sp[i]; if (IsBadReadPtr(c - 6, 6) || (c[-5] != 0xe8 && c[-6] != 0xff && c[-2] != 0xff && c[-3] != 0xff)) continue;
        b[l++] = ' '; for (int j = 0; j < 8 && M[k][j] != '.'; j++) b[l++] = M[k][j]; b[l++] = ':'; for (int j = 4; j >= 0; j--) b[l++] = "0123456789abcdef"[(sp[i] - m) >> 4 * j & 15]; n++; }
    return l;
}
static void snd_say(char c, u8 *i, int r) { char b[1200]; u32 w; int l = 0; const char *n = i ? *(const char **)(i + 8) : 0; u32 at = lock_on ? lock_n : (u32)((now() - ini_t) * 1000); for (int k = 7; k >= 0; k--) b[l++] = "0123456789abcdef"[at >> 4 * k & 15]; b[l++] = ' '; b[l++] = c; b[l++] = ' '; for (int k = 0; n && k < 100 && !IsBadReadPtr(n + k, 1) && n[k]; k++) b[l++] = n[k]; b[l++] = ' '; if (r < 0) b[l++] = '-', r = -r; b[l++] = '0' + r % 10; if (lock_n >= rnd_from && lock_n < rnd_to && c == '+') l += snd_who(b + l); b[l++] = 10; WriteFile(snd_f, b, l, &w, 0); }
static int __fastcall snd_play_(void *m, void *edx, u8 *i) { int r = snd_play(m, i); snd_say('+', i, r); return r; }
static void __fastcall snd_stop_(void *m, void *edx, u8 *i) { snd_say('-', i, 0); snd_stop(m, i); }
static void snd_init(void) { char b[300]; int l = 0; u8 *m = (u8 *)GetModuleHandleA("SoundRTLib.dll"); if (!m || !GetEnvironmentVariableA("MAD2SND", b, 9) || !GetEnvironmentVariableA("MAD2LOG", b, 290)) return; while (b[l]) l++; memcpy(b + l, ".snd", 5); snd_f = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); snd_play = hook(m + 0x21a0, "\x83\xec\x50\x55\x56", 5, (void *)snd_play_); snd_stop = hook(m + 0x27d0, "\xd9\xee\x53\x56\x57", 5, (void *)snd_stop_); }
/* MAD2PICS=n (with MAD2LOCK, Smooth=0): the picture after steps n*k, n*k+1, n*k+2 in small, 256 x 144, in NAME.bin.pics: step, number of the picture since that step, points. fps/lockpics.py compares: at the same step they must look the same */
static int pics_every; static u32 pics_from, pics_to; static void *pics_f;      /* n:from:to = also every picture of those steps */
static void lock_pic(void *d) {
    static u32 at; static int nth; if (!pics_every || level()) return; if (at != lock_n) { at = lock_n; nth = 0; } else nth++;
    if (!(lock_n >= pics_from && lock_n < pics_to && !nth) && (lock_n % pics_every > 2 || nth > 2 || nth == 1 || lock_n < 20)) return;
    void *back = 0, *sm = 0; struct { int pitch; u8 *p; } lr; u32 w, h[2] = { lock_n, nth }; static u8 px[256 * 144 * 4];
    if (DCALL(d, 18, u32, u32, int, void **)(d, 0, 0, 0, &back) || !back) return;
    if (!DCALL(d, 28, u32, u32, u32, u32, u32, int, void **, void *)(d, 256, 144, 22, 0, 0, 1, &sm, 0) && sm) {
        if (!DCALL(d, 34, void *, void *, void *, void *, u32)(d, back, 0, sm, 0, 2) && !DCALL(sm, 13, void *, void *, u32)(sm, &lr, 0, 0x10)) { for (int y = 0; y < 144; y++) memcpy(px + y * 1024, lr.p + y * lr.pitch, 1024); DCALL(sm, 14)(sm); WriteFile(pics_f, h, 8, &w, 0); WriteFile(pics_f, px, sizeof px, &w, 0); }
        DCALL(sm, 2)(sm); }
    DCALL(back, 2)(back);
}
static void pics_init(void) {
    char b[300], *p = b; if (!lock_on || !GetEnvironmentVariableA("MAD2PICS", b, 40)) return; pics_every = num(&p); pics_from = num(&p); pics_to = num(&p); smooth = 0; hud = 0;
    if (GetEnvironmentVariableA("MAD2LOG", b, 290)) { int l = 0; while (b[l]) l++; memcpy(b + l, ".pics", 6); pics_f = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); if (pics_f == (void *)-1) pics_every = 0; }
}
