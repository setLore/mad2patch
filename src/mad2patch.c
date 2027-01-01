/* mad2patch.dll: Madagascar Escape 2 Africa (PC, 2008) at any frame rate, played like at 60 fps. Goes into the game's
 * rtplugins folder; the game loads every DLL there. No file of the game is changed.
 *
 * The main loop calls igInsightCore::handleEvents (clock, input, then every manager: scripts, characters, physics,
 * camera, sprites) and then drawFrame.
 * - tick(): handleEvents runs 60 times a second, with a step of 1/60 s: not in every picture above 60 fps, several
 * times in one below. Everything counted or rolled per frame is what it is at 60 fps.
 * - draw(): in between, moving objects and the camera are shown part of the way from the tick before to the last one,
 * and put back after drawing. Also: fades() keeps the goal flash from flickering, step() takes out the landing boost
 * (Boost=0), finish() caps the fps and writes them in the corner, setup() turns VSync off. mad2patch.ini next to the
 * DLL (made at the first start), [mad2patch]: Fps=240 (0: no limit), VSync=0, Windowed=1 (a window as large as the
 * resolution chosen in the options), Hud=1, Boost=1, Smooth=1, Language=en (empty: the one in the registry). Near 60
 * fps (56 to 67) the game runs as shipped. Loading: loads() reads a level with all processor cores, and the pictures
 * while the old level is cleared away have no limit. Below 15 fps it gets slower (as shipped: below 20).  Build:
 * build.sh.  -DTEST: scripted pad and a log. */
typedef unsigned u32;
typedef unsigned short u16;
typedef unsigned char u8;
typedef long long s64;
#define API __stdcall
void *API GetModuleHandleA(const char *);
void *API GetProcAddress(void *, const char *);
int API VirtualProtect(void *, u32, u32, u32 *);
void *API VirtualAlloc(void *, u32, u32, u32);
int API QueryPerformanceCounter(s64 *);
int API QueryPerformanceFrequency(s64 *);
void *API CreateFileA(const char *, u32, u32, void *, u32, u32, void *);
int API WriteFile(void *, const void *, u32, u32 *, void *);
int API CloseHandle(void *);
u32 API GetEnvironmentVariableA(const char *, char *, u32);
void *API CreateFileW(const u16 *, u32, u32, void *, u32, u32, void *);
int API ReadFile(void *, void *, u32, u32 *, void *);
u32 API GetModuleFileNameW(void *, u16 *, u32);
int API FlushInstructionCache(void *, void *, u32);
void *API GetCurrentProcess(void);
u32 API VirtualQuery(u32, void *, u32);
void *API AddVectoredExceptionHandler(u32, void *);
int API IsBadReadPtr(const void *, u32);
u32 API GetCurrentThreadId(void);
void API Sleep(u32);
int _fltused;

void *__cdecl memcpy(void *d, const void *s, u32 n) {
    u8 *a = d;
    const u8 *b = s;
    __asm__ volatile("rep movsb" : "+D"(a), "+S"(b), "+c"(n) : : "memory");
    return d;
}
void *__cdecl memset(void *d, int v, u32 n) {
    u8 *a = d;
    __asm__ volatile("rep stosb" : "+D"(a), "+c"(n) : "a"(v) : "memory");
    return d;
}

#define F(p, o) (*(float *)((u8 *)(p) + (o)))
#define P(p, o) (*(u8 **)((u8 *)(p) + (o)))
typedef void(__thiscall *Method)(void *);
typedef u32(__thiscall *Ticks)(void *);
typedef void **(__thiscall *Begin)(void *);
typedef void *(__cdecl *Viewport)(void);
#define TICK (1.0 / 60)
static Method run_tick, run_draw;
static Ticks timer;
static Begin begin;
static Viewport viewport;
static u8 **scene;
static int *state; /* sceneState::_curScene, _traverseStateVec */
static double qpc; /* seconds per count */
static int clearing;
static double base, last, avg = TICK; /* the moment the game has been played up to, last call, usual time of a frame */
static int sounds(void), clips(void), saves(void), cameras(void), again, drawing, held;
static void *sym(const char *, const char *), *hook(void *, const char *, u32, void *);
static void notes(void);
static char note_level[40];
static void asked(void), hold(double t);
static int fast, drawn = 1, smooth = 1, limit = 1, boost = 1, windowed = 1, cap = 240, vsync, hud = 1;
static u32 ticks;
static double real(void) {
    s64 c;
    QueryPerformanceCounter(&c);
    return c * qpc;
}
#ifdef TEST
static int lock_on, pose_fix = 1;
static double lock_now; /* lock.h: a clock of its own */
static double now(void) { return lock_on ? lock_now : real(); }
static int lock_turn(u8 *core);
static void lock_step(u8 *core), lock_pic(void *d);
#else
#define now real
#endif
static float dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static float root(float x) {
    __asm__("sqrtss %1, %0" : "=x"(x) : "x"(x));
    return x;
}
#ifdef TEST
enum {
    P_BLEND,
    P_REMEMBER,
    P_GAME_DRAW,
    P_BACK,
    P_HOLD,
    P_ASKED,
    P_CORNER,
    P_SHOW,
    P_WAIT,
    P_SPIN,
    P_GAME_TICK,
    P_OBJECTS,
    P_MOVED,
    P_PICTURES,
    P_TICKS,
    P_CALLS
};
static s64 prof[16]; /* where the time goes: NAME.bin.prof */
#define TIME(k, code)                                                                                                  \
    {                                                                                                                  \
        s64 c_ = __builtin_ia32_rdtsc();                                                                               \
        code;                                                                                                          \
        prof[k] += __builtin_ia32_rdtsc() - c_;                                                                        \
    }
#define ADD(k, n) prof[k] += (n)
static void tex_hook(void);
static int bones_fix = 1, box_fix = 1, phase_fix = 1, ahead = 1, aim_fix = 1, back_n, copy_fix = 1, name_fix = 1,
           hint_fix = 1, ask_fix = 1, file_fix = 1, update_fix = 1, update_old;
static void test_tick(u8 *core, float step), test_draw(float a), test_init(void);
static void clip_flush(u8 *, int);
static int twice, clip_fix = 1, c_skip, test_warp(u8 *core);
#else
#define TIME(k, code)                                                                                                  \
    { code; }
#define ADD(k, n)
#endif

/* The landing boost, a bug of the original: when a step ends exactly at the ground, the next one turns the whole fall
 * into speed forward (9 m/s become 20) and the player shoots forward. Seen from outside: falling before, not after,
 * faster sideways, and as fast in all as before. Then the speed sideways is put back. Only with Boost=0 in the ini. */
static float *speed(
    void) { /* of the player: ActorInfoLib's current level -> ... -> its ActorInfo -> body in the game */
    static u8 *m;
    static const u32 way[] = {0x1a030, 0x1c, 0x20, 0x148, 8, 0x160};
    if (!m && !(m = GetModuleHandleA("ActorInfoLib.dll"))) return 0;
    u8 *a = m;
    for (int i = 0; i < 6; i++) {
        if (IsBadReadPtr(a + way[i], 4)) return 0;
        a = P(a, way[i]);
        if ((u32)a < 0x10000) return 0;
    }
    return IsBadReadPtr(a + 0x58, 12) ? 0 : &F(a, 0x58);
}
static void step(u8 *core) {
    float *v = boost || !limit ? 0 : speed(), w[3];
    if (v) memcpy(w, v, 12);
#ifdef TEST
    if (lock_on) lock_step(core);
#endif
    TIME(P_GAME_TICK, run_tick(core)) ADD(P_TICKS, 1);
    if (!v || !(w[1] < -6) || speed() != v || !(v[1] > 0.4f * w[1] && v[1] < 4)) return;
    float h = root(w[0] * w[0] + w[2] * w[2]), g = root(v[0] * v[0] + v[2] * v[2]);
    if (g > h + 1 && dot(v, v) > 0.6f * dot(w, w)) {
        h /= g;
        v[0] *= h;
        v[1] *= h;
        v[2] *= h;
    }
}

/* Between two ticks of one picture: what the game's main loop does there (Mad2.exe 0x4034e2..0x4035b7), without the
 * picture. Things to be taken out of the scene and put into it wait in lists for this, and those to be taken out come
 * first: without it, something put in by one tick and taken out by the next would stay for ever. 0: no more ticks: that
 * tick asked for another level (SwitchLevelMessage +8), the window is closed, or that tick ran a loop of its own. -1:
 * the picture first, then the rest. Another level: the main loop clears the old one away before the next tick
 * (0x4033b5). With one more tick before that, the music script keeps a thing of the old level, and the game crashes
 * when the new one starts. */
enum { MOST = 4 };
static int kept, unseen, shot;
static u32 shown;
static void (*after[3])(void);
static int *game_state;
static u8 **level_message;
static u32 entered, asked_level;
static void *(*file_ctx)(void);
static void(__thiscall *file_update)(void *);
static u32 level(void) {
    return *level_message ? *(u32 *)(*level_message + 8) : 0;
} /* the name of the level asked for; stays until it is loaded, then -1 until the next step */
static void remember(void);
/* Footsteps (sound and print): a character's update (ActorRTLib 0x3b60) compares its feet before and after. The pose
 * "before" is the one of the last picture; without a picture in between it was made only now, after the scripts had
 * already begun the next movement, and a jump gave two steps too many. So pass() makes it at the right moment, for
 * whoever was in the last picture (combiner +0x20: 0 = drawn, 0x80000000 = to be made). */
static u8 *cast;
static void(__thiscall *run_cast)(u8 *);
static void __fastcall cast_update(u8 *manager, void *edx) {
    cast = manager;
    run_cast(manager);
}
static void poses(int note) {
    static u8 *shown[256];
    static int n_shown;
    u8 *l = cast ? P(cast, 0x14) : 0, **a = l && *(int *)(l + 8) > 0 ? (u8 **)begin(l) : 0;
    if (note) n_shown = 0;
#ifdef TEST
    if (!pose_fix) return;
#endif
    for (int i = 0; a && i < *(int *)(l + 8); i++) {
        u8 *c = a[i], *b = c && P(c, 0x88) ? P(c, 0x6c) : 0;
        if (!b) continue;
        if (note) {
            if (!P(b, 0x20) && n_shown < 256) shown[n_shown++] = c;
        } else if (P(b, 0x20) == (u8 *)0x80000000)
            for (int k = 0; k < n_shown; k++)
                if (shown[k] == c) {
                    (*(void(__thiscall **)(void *, u32))(P(b, 0) + 0x58))(b, 0x80000000);
                    break;
                }
    }
}
/* Another device in use (keyboard, pad): "hints need updating" (igWin32ControllerManager +0x14). The next picture
 * (SpriteRenderer::traverse) marks every sprite as changed for the step after it, for the button pictures; that also
 * starts the figures of the goal display again. So there the picture comes first too; if it leaves the flag as it is,
 * go on. */
static u8 *(*pads)(void);
static int pass(u8 *core, u32 id, int final) {
    u8 *w = P(core, 0x18);
    if (entered != id || *game_state || (*(int(__thiscall **)(void *))(P(w, 0) + 0x224))(w))
        return 0; /* the last: drawFrame's own question */
    u32 l = level();
    if (l && l != asked_level
#ifdef TEST
        && ask_fix
#endif
    )
        return 0;
    if (shot && ticks - shown > 8) {
        shown = ticks;
        return -1;
    }
    static int waited;
    int h = pads && pads() && pads()[0x14];
    if (h && !waited
#ifdef TEST
        && hint_fix
#endif
    ) {
        waited = 1;
        return -1;
    }
    if (!h) waited = 0;
    after[0]();
    poses(0);
    if (final && fast && smooth) remember();
    after[1]();
    after[2]();
#ifdef TEST
    if (file_fix)
#endif
        file_update(file_ctx()); /* files read on another thread are handed out here: without it scenes started 1-2
                                    steps late */
    asked();
    return 1;
}
/* The mouse: each step asks how far it moved since the step before (igWin32KeyboardMouseController +0x18c, numbers 6
 * and 7) and turns the camera by that. But the steps do not come evenly: several to a picture below 60 fps (the first
 * got all of the movement, the others none, and in those the camera went its own way again: up to 20 % slower), every
 * second or third picture above (75, 144: it jerked). So each step gets the movement of its own 1/60 s; what came later
 * waits for the next one. */
static void(__thiscall *run_mouse)(u8 *, void *);
static float share = 1;
static int mouse_fix = 1; /* share: how many steps' worth of movement there is */
static void __fastcall mouse(u8 *c, void *edx, void *to) {
    static float rest[2];
    run_mouse(c, to);
    u8 *l = P(c, 0x18c);
    if (!l || *(int *)(l + 8) < 8 || !mouse_fix) return;
    float *v = (float *)P(l, 0x14) + 6;
    for (int i = 0; i < 2; i++) {
        rest[i] += v[i];
        v[i] = (int)(rest[i] / share);
        rest[i] -= v[i];
    } /* whole numbers, as from a mouse: the camera takes no notice of 5 or less */
}
/* The game's clock starts again from 0 after 4 h 33 min (32 bits). The game knows, but reckons with 16383 s instead of
 * 16384 (igInsight 0x5ef7): that step is 0.98 s long, backwards. */
static void new_hour(u8 *core) {
    if (F(core, 0x38) - timer(P(core, 0x30)) * 3.814697265625e-6 > 8192) F(core, 0x38) -= 16384;
}
static void __fastcall tick(u8 *core, void *edx) {
#ifdef TEST
    if (test_warp(core) || (lock_on && lock_turn(core))) return;
#endif
    if (ticks < 600) {
        sounds(), clips(), saves(), cameras();
        if (!ticks) notes();
        static int on;
        if (!on && GetModuleHandleA("ActorRTLib.dll"))
            on = 1, run_cast = hook(sym("ActorRTLib.dll", "?update@ActorRTInfoManager@TFBActor@Gap@@UAEXXZ"),
                        "\x83\xec\x14\x56\x57", 5, (void *)cast_update);
    }
    ADD(P_CALLS, 1);
    TIME(P_ASKED, asked())
    double t = now(), f = t - last;
    last = t;
    u32 id = ++entered;
    if (windowed) TIME(P_HOLD, hold(t))
    if (f > 0 && f < 0.25 && !level())
        avg += ((f < 0.035 ? f : 0.035) - avg) * 0.05; /* not while loading: that says nothing about the game */
    fast = avg < (fast ? 0.0158 : 0.0148) || (kept && avg > (fast ? 0.0172 : 0.0178));
    double due = t - base, len = TICK;
    int n = (int)(due / TICK + (fast ? 0 : 0.5));
    static u32 was;
    u32 l = level();
    int early = n < 1 && l && l != was;
    if (l != was && l + 1 > 1)
        for (int i = 0; i < 39 && (note_level[i] = ((u16 *)l)[i]); i++) {}
    if (l != was) clearing = l + 1 > 1 ? 12 : 0;
    was = l;
    if (clearing) clearing--, early |= n < 1;
    if (early)
        n = 1; /* the main loop has just cleared a level away or loaded one: no picture before the next step, as
shipped. Clearing takes 12 rounds, each with a step (as at 60 fps), however fast the pictures are */
    if (!limit || !drawn || due > 0.25 || (n > 1 && !kept)) {
        base = t;
        drawn = 0;
        ticks++;
        new_hour(core);
        step(core); /* as shipped: loading */
#ifdef TEST
        test_tick(core, F(core, 0x3c));
#endif
        return;
    }
    if (n < 1) {
#ifdef TEST
        c_skip++;
#endif
        return;
    }
    if (n > MOST) {
        n = MOST;
        base = t;
    } else if (fast || n > 1 || early)
        base += n * TICK;
    else {
        len = due;
        base = t;
    } /* near 60 fps: one step as long as the picture took, as shipped. What a step was too long
or too short the next one makes up for, else stutters made on purpose (every second picture 26 ms) would let the game
run a quarter too fast */
    drawn = 0;
    asked_level = level();
    if (n > 1) poses(1);
    for (int i = 0; i < n; i++) {
        int go = i ? pass(core, id, i == n - 1) : 1;
        if (go < 0) base -= (n - i) * TICK;
        if (go < 1) break;
        unseen = i > 0;
        static double owed;
        double want = len + owed;
        F(core, 0x38) = (float)(timer(P(core, 0x30)) * 3.814697265625e-6 -
                                want); /* the game takes the time since this as the length of the frame */
        share = (float)(n - i + (t - base) / TICK);
        if (share < 1) share = 1;
        ticks++;
        step(core);
        owed = want - F(core, 0x3c);
        if (owed > 0.002 || owed < -0.002)
            owed = 0; /* its clock is a 32-bit float, after an hour 0.5 ms coarse: what a step was too short or too long
goes into the next one. As shipped one step ends where the next begins, so there the errors do not add up either */
#ifdef TEST
        test_tick(core, F(core, 0x3c));
#endif
    }
    unseen = 0;
    share = 1;
}

/* The matrices of the last tick and the one before, by object */
struct seen {
    void *obj;
    u32 mesh, tick;
    float was[16], is[16];
}; /* tick: when it was written; older ones count as empty, so the table need not be cleared (1 MB, 60 times a second)
    */
enum { N = 8192 };
static struct seen tab[2][N];
static int cur;
static u32 seen_tick;
static struct seen cam;
static float fov_was, fov_is;
static struct seen *find(struct seen *t, void *o, u32 tick, int add) {
    u32 h = ((u32)o >> 4) * 2654435761u >> 19;
    for (int i = 0; i < 64; i++, h = (h + 1) & (N - 1)) {
        if (t[h].tick != tick) {
            if (!add) return 0;
            t[h].obj = o;
            t[h].tick = tick;
            return t + h;
        }
        if (t[h].obj == o) return t + h;
    }
    return 0;
}
typedef float four __attribute__((vector_size(16), aligned(4), may_alias));
static void copy(void *to, const void *from) {
    four *a = to;
    const four *b = from;
    four x = b[0], y = b[1], z = b[2], w = b[3];
    a[0] = x;
    a[1] = y;
    a[2] = z;
    a[3] = w;
} /* a matrix */
static int same(const float *a, const float *b) {
    for (int i = 0; i < 16; i++)
        if (((u32 *)a)[i] != ((u32 *)b)[i]) return 0;
    return 1;
}
static int far(const float *a, const float *b) {
    float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return !(dot(d, d) < 9);
} /* 3 m in a tick: put somewhere else */
static int axes(float *o, const float *p, const float *q,
    float a) { /* the three axes part of the way, lengths kept; 0: turned too far */
    for (int r = 0; r < 12; r += 4) {
        float lp = root(dot(p + r, p + r)), lq = root(dot(q + r, q + r)), v[3], l;
        if (!(dot(p + r, q + r) >= 0.5f * lp * lq)) return 0;
        for (int i = 0; i < 3; i++) v[i] = p[r + i] + (q[r + i] - p[r + i]) * a;
        l = root(dot(v, v));
        l = l > 1e-9f ? (lp + (lq - lp) * a) / l : 1;
        for (int i = 0; i < 3; i++) o[r + i] = v[i] * l;
    }
    return 1;
}
static void between(float *o, const float *p, const float *q, float a) { /* o holds q */
    float m[12];
    if (far(p + 12, q + 12)) return;
    if (axes(m, p, q, a))
        for (int r = 0; r < 12; r += 4)
            for (int i = 0; i < 3; i++) o[r + i] = m[r + i]; /* turned too far: as they are now */
    for (int i = 12; i < 15; i++) o[i] = p[i] + (q[i] - p[i]) * a;
}
static void eye(float *c, const float *m) {
    for (int i = 0; i < 3; i++) c[i] = -dot(m + 12, m + 4 * i);
} /* where the camera is: -t * R^T. m[4i..] = image of axis i */
static int between_view(float *o, const float *p, const float *q, float a) { /* 0: a cut, nothing changed */
    float c[3], d[3], m[16];
    for (int i = 0; i < 12; i += 4)
        if (!(root(dot(q + i, q + i)) > 0.99f && root(dot(q + i, q + i)) < 1.01f && root(dot(p + i, p + i)) > 0.99f &&
                root(dot(p + i, p + i)) < 1.01f))
            return 0;
    eye(c, p);
    eye(d, q);
    if (far(c, d) || !axes(m, p, q, a) || dot(p, q) < 0.9f || dot(p + 4, q + 4) < 0.9f || dot(p + 8, q + 8) < 0.9f)
        return 0;
    for (int i = 0; i < 3; i++) c[i] += (d[i] - c[i]) * a;
    float s = dot(m, m + 4);
    for (int i = 0; i < 3; i++) m[4 + i] -= s * m[i]; /* right angles again */
    s = 1 / root(dot(m + 4, m + 4));
    for (int i = 0; i < 3; i++) m[4 + i] *= s;
    float x[3] = {m[1] * m[6] - m[2] * m[5], m[2] * m[4] - m[0] * m[6], m[0] * m[5] - m[1] * m[4]};
    s = dot(x, m + 8) < 0 ? -1 : 1;
    for (int i = 0; i < 3; i++) m[8 + i] = s * x[i];
    for (int r = 0; r < 12; r += 4)
        for (int i = 0; i < 3; i++) o[r + i] = m[r + i];
    for (int i = 0; i < 3; i++) o[12 + i] = -(c[0] * m[i] + c[1] * m[4 + i] + c[2] * m[8 + i]);
    return 1;
}

/* A white fade (the flash of a reached goal) is drawn only if its strength is not the one drawn last (ViewerCommonLib
 * 0xcae3): with several pictures to a tick the white was missing in all but the first. So for the others the strength
 * drawn last is put back to what it was before the first. */
static float *white, white_was;
static void fades(int fresh) {
    static int looked;
    if (!white) {
        u8 *m = looked > 600 ? 0 : GetModuleHandleA("ViewerCommonLib.dll");
        looked++;
        if (!m) return;
        looked = 601;
        if (*(unsigned short *)(m + 0xcae3) != 0x05d9 || *(u32 *)(m + 0xcae5) != (u32)(m + 0xb1f44)) return;
        white = (float *)(m + 0xb1f44);
        white_was = *white;
    }
    if (fresh)
        white_was = *white;
    else
        *white = white_was;
}

static void remember(void) { /* what the last tick made: "is"; what the one before it made: "was" */
    if (!*scene || seen_tick == ticks) return;
    int next = seen_tick + 1 == ticks;
    struct seen *old = tab[cur], *t = tab[cur ^ 1];
    u32 before = seen_tick;
    cur ^= 1;
    seen_tick = ticks;
    for (int l = 0x44; l <= 0x48; l += 4) { /* the scene's objects with a model; particles */
        u8 *list = P(*scene, l);
        if (!list) continue;
        int c = *(int *)(list + 8);
        void **o = c > 0 ? begin(list) : 0;
        for (int i = 0; i < c; i++) {
            if (!o[i] || !P(o[i], 0x24)) continue;
            float *m = (float *)P(o[i], 0x24) + 16 * *state;
            struct seen *s = find(t, o[i], ticks, 1), *b = next ? find(old, o[i], before, 0) : 0;
            if (!s) continue;
            s->mesh = *(u32 *)((u8 *)o[i] + 0x28 + 20 * *state) & 4;
            copy(s->is, m);
            copy(s->was, b ? b->is : m);
        }
    }
    u8 *v = viewport();
    if (!v || !P(v, 0x13c)) return;
    float *view = (float *)P(v, 0x13c) + 16 * *state, *f = &F(v, 0x140 + 20 * *state + 8);
    int k = next && cam.obj == v;
    copy(cam.was, k ? cam.is : view);
    fov_was = k ? fov_is : *f;
    copy(cam.is, view);
    fov_is = *f;
    cam.obj = v;
}
/* The poses of the figures: the game makes a figure's matrices (one for each bone) when it draws it for the first time
 * in a tick, and hands them to the drawing (igSg pushBlendMatrixPalette, called by igAnim 0xd166), which copies them
 * for the graphics card while the figure's parts are drawn. The logic never reads these (feet and held things: combiner
 * +0x14). So in between the drawing is handed matrices of ours, part of the way from those of the tick before; nothing
 * of the game is changed. In a straight line: at 20 degrees in a tick a limb is 1.5 % too short half way. A figure not
 * drawn in the tick before, or in quite another pose, is shown as the last tick left it. */
static void(__thiscall *run_palette)(void *, float *, int);
static float part = 1; /* part: draw()'s a, 1 outside of it */
static int jumped(const float *p, const float *q,
    int n) { /* a bone put 3 m away, or a quarter of them turned by more than 60 degrees (or changed in size) */
    int turned = 0;
    for (int i = 0; i < n; i++, p += 16, q += 16) {
        if (far(p + 12, q + 12)) return 1;
        turned += dot(p, q) + dot(p + 4, q + 4) + dot(p + 8, q + 8) <
                  (dot(q, q) + dot(q + 4, q + 4) + dot(q + 8, q + 8)) * (2.0f / 3);
    }
    return turned * 4 >= n;
}
static void __fastcall palette(void *trav, void *edx, float *m, int n) {
    enum { FIGURES = 256, BONES = 4096 };
    static struct figure {
        float *m;
        int n, at, was;
    } fig[2][FIGURES];
    static int figs[2], c;
    static u32 when; /* was: where its pose of the tick before is, or -1 */
    static float pose[2][BONES][16], mid[BONES][16] __attribute__((aligned(16)));
    if (limit && fast && smooth && n > 0) {
#ifdef TEST
        s64 c0 = __builtin_ia32_rdtsc();
#endif
        if (when != ticks) {
            c ^= 1;
            figs[c] = 0;
            if (when + 1 != ticks) figs[c ^ 1] = 0;
            when = ticks;
        }
        struct figure *f = fig[c], *e = f + figs[c], *g = fig[c ^ 1], *h = g + figs[c ^ 1];
        int end = figs[c] ? e[-1].at + e[-1].n : 0;
        while (f < e && (f->m != m || f->n != n)) f++;
        if (f == e && figs[c] < FIGURES && n <= BONES - end) { /* the first time in this tick */
            while (g < h && (g->m != m || g->n != n)) g++;
            f->m = m;
            f->n = n;
            f->at = end;
            f->was = g < h && !jumped(pose[c ^ 1][g->at], m, n) ? g->at : -1;
            memcpy(pose[c][end], m, n * 64);
            figs[c]++;
            e++;
        }
        if (part < 1 && f < e && f->was >= 0 &&
            same(pose[c][f->at + n - 1], m + 16 * n - 16)) { /* the last: still the pose of this tick, not another
                                                                figure's in the same place (never seen) */
            four a = {part, part, part, part}, *o = (four *)mid[f->at];
            const four *p = (four *)pose[c ^ 1][f->was], *q = (four *)m;
            for (int i = 0; i < n * 4; i++) o[i] = p[i] + (q[i] - p[i]) * a;
            m = mid[f->at];
        }
        ADD(P_BLEND, __builtin_ia32_rdtsc() - c0);
    }
    run_palette(trav, m, n);
}
#ifdef TEST
static double pace_ticked; /* pace.h: when draw() began */
#endif
static void __fastcall draw(u8 *core, void *edx) {
#ifdef TEST
    pace_ticked = now();
    tex_hook();
    s64 c0 = __builtin_ia32_rdtsc();
#endif
    static float *put[N];
    static float keep[N][16];
    int n = 0, fresh = seen_tick != ticks;
    float a = (float)(((vsync || held
#ifdef TEST
                                   || !aim_fix
#endif
                               ? last
                               : now()) -
                          base) /
                      TICK),
          fov = 0; /* the moment this picture is seen (but for a constant): a picture with a tick in it is ready later
                      by as long as that took; if the screen or the graphics card sets the pace, pictures are seen as
                      evenly as they are begun (last) */
    float *view = 0;
    if (a < 0) a = 0;
    if (a > 1 || !fast || !smooth) a = 1;
    drawing = 1;
    static u32 faded;
    if (limit) {
        again = faded == ticks;
        fades(!again);
        faded = ticks;
    }
    if (limit && *scene) {
        if (fresh) TIME(P_REMEMBER, remember())
        u8 *v = viewport(); /* the camera first: after a cut everything belongs to the new view and is shown as the last
                               tick left it */
        if (v && P(v, 0x13c)) {
            view = (float *)P(v, 0x13c) + 16 * *state;
            float *f = &F(v, 0x140 + 20 * *state + 8);
            if (a < 1 && cam.obj == v && same(view, cam.is)) {
                put[n] = view;
                copy(keep[n++], view);
                if (!between_view(view, cam.was, cam.is, a))
                    a = 1;
                else if (fov_was - fov_is < 3 && fov_is - fov_was < 3) {
                    fov = *f;
                    *f = fov_was + (fov_is - fov_was) * a;
                }
            }
        }
        struct seen *t = tab[cur];
        for (int l = 0x44; l <= 0x48; l += 4) {
            u8 *list = P(*scene, l);
            if (!list || (fresh && a >= 1)) continue;
            int c = *(int *)(list + 8);
            void **o = c > 0 ? begin(list) : 0;
            for (int i = 0; i < c; i++) {
                ADD(P_OBJECTS, 1);
                if (!o[i] || !P(o[i], 0x24)) continue;
                float *m = (float *)P(o[i], 0x24) + 16 * *state;
                struct seen *s = find(t, o[i], seen_tick, 0);
                if (!s) continue;
                if (!fresh)
                    *(u32 *)((u8 *)o[i] + 0x28 + 20 * *state) |=
                        s->mesh; /* 4 = "build the particles' mesh": set by every tick, used up by drawing, and without
                                    it the mesh is gone */
                if (a >= 1 || n >= N || same(s->was, s->is) || !same(m, s->is)) continue;
                put[n] = m;
                copy(keep[n++], m);
                between(m, s->was, s->is, a);
            }
        }
        part = a;
        ADD(P_BLEND, __builtin_ia32_rdtsc() - c0);
        ADD(P_MOVED, n);
        ADD(P_PICTURES, 1);
        if (fov) {
            TIME(P_GAME_DRAW, run_draw(core)) F(v, 0x140 + 20 * *state + 8) = fov;
            goto back;
        }
    }
    TIME(P_GAME_DRAW, run_draw(core))
#ifdef TEST
    if (!again)
        for (int i = 0; i < twice; i++) {
            again = 1;
            run_draw(core);
        } /* more pictures in every tick, whatever the time */
#endif
back:
#ifdef TEST
    test_draw(a);
#endif
    part = 1;
    TIME(
        P_BACK, while (n) {
            n--;
            copy(put[n], keep[n]);
        })
    drawing = 0;
    drawn = 1;
    shot = 0;
}

#ifdef TEST
static void load_marks(void);
static int load_cap = 60;
#endif
static void *hook(
    void *at, const char *want, u32 n, void *to) { /* the first n bytes (whole instructions, at least 5, nothing
                                                      relative) move into a stub, which is returned */
    static u8 *room;
    static u32 used = 4096;
    u8 *f = at, *s;
    u32 old;
    union {
        u8 b[8];
        s64 all;
    } was, now_;
    if (!f) return 0;
    for (u32 i = 0; i < n; i++)
        if (f[i] != (u8)want[i]) return 0;
    if (used > 4096 - 16) {
        if (!(room = VirtualAlloc(0, 4096, 0x3000, 0x40))) return 0;
        used = 0;
    } /* all stubs side by side: 16 bytes each, so n is at most 11 */
    if (!VirtualProtect(f, 8, 0x40, &old)) return 0;
    s = room + used;
    used += 16;
    memcpy(s, f, n);
    s[n] = 0xe9;
    *(u32 *)(s + n + 1) = (u32)(f + n) - (u32)(s + n + 5);
    memcpy(&was, f, 8);
    now_ = was;
    now_.b[0] = 0xe9;
    *(u32 *)(now_.b + 1) = (u32)to - (u32)(f + 5);
    __sync_val_compare_and_swap(
        (s64 *)f, was.all, now_.all); /* the jump in one go: other threads of the game exist already */
    VirtualProtect(f, 8, old, &old);
    FlushInstructionCache(GetCurrentProcess(), f, 8);
    return s;
}

/* The random crash of the original (fmod.dll 0x15b78, reading 0x5c): the game stops sounds on a thread of its own
 * (SoundRTLib 0x16e0), while the main thread runs FMOD's update, which ends finished ones (0x1bc20) and looks into all
 * others (0x21aa0). If both had the same channel, one used what the other had just emptied. Now another thread hands
 * Channel::stop (0x1ea00) to the main thread, which does it in the next tick() call, and waits for it. If the main
 * thread is busy for long (loading), the other thread does it itself, as shipped; then a channel is at least never
 * stopped by two at a time: the second gets 0, FMOD's own answer for that. */
static int(__thiscall *run_stop)(void *);
static volatile int stop_lock;
static struct {
    void *ch;
    u32 who;
    int deep;
} stops[16];
enum { FREE, ASKED, RUNNING, DONE, LEFT };
static struct {
    void *ch;
    u32 id;
    volatile int is, r;
} ask;
static volatile u32 main_thread;
static volatile double main_seen;
static __attribute__((noinline)) void claim(
    void) { /* held for a moment only. 1 ms after a while: Sleep(0) may not let a thread of lower priority run. When the
               process ends, Windows kills all threads but one, perhaps the one that held it: then nobody waits */
    static int(API * over)(void);
    if (!over) over = sym("ntdll.dll", "RtlDllShutdownInProgress");
    for (int i = 0; __sync_lock_test_and_set(&stop_lock, 1) && !(i > 20 && over && over()); i++) Sleep(i > 20);
}
static void unclaim(void) { __sync_lock_release(&stop_lock); }
static int turn(int from, int to) {
    claim();
    int ok = ask.is == from;
    if (ok) ask.is = to;
    unclaim();
    return ok;
}
#ifdef TEST
static int n_handed, n_alone, n_left, n_gone;
static double n_wait;
#define COUNT(x) x
#else
#define COUNT(x)
#endif
static int stop_here(void *ch) {
    u32 me = GetCurrentThreadId();
    int at = -1;
    claim();
    for (int i = 0; i < 16; i++) {
        if (!stops[i].deep) {
            if (at < 0) at = i;
        } else if (stops[i].ch == ch) {
            if (stops[i].who != me) {
                unclaim();
                return 0;
            }
            at = i;
            break;
        }
    }
    if (at >= 0) {
        stops[at].ch = ch;
        stops[at].who = me;
        stops[at].deep++;
    }
    unclaim();
    int r = run_stop(ch);
    if (at >= 0) {
        claim();
        stops[at].deep--;
        unclaim();
    }
    return r;
}
/* Nobody else in FMOD's lists while the main thread is, and the other way round: when the main thread woke up from a
 * break of 0.1 s just while the other thread stopped a sound by itself, FMOD's update met an entry that was taken out
 * of the list of playing channels in that moment (fmod.dll 0x4e337, reading 0x13c). Both wait for a limited time only:
 * the one may hold something the other needs. */
static volatile int busy, alone;
static volatile u32 alone_by;
#ifdef TEST
static int gate_fix = 1, n_gate, lock_flags_gate;
static void stall(void);
#endif
static int main_in(double most) { /* 0: another thread was still at it after that time */
#ifdef TEST
    if (!gate_fix) return 1;
#endif
    for (double t = real();; Sleep(1)) {
        claim();
        int ok = !alone || busy;
        if (ok) busy++;
        unclaim();
        if (ok) return 1;
        COUNT(n_gate++;) if (real() - t > most) return 0;
    }
}
static void main_out(void) {
#ifdef TEST
    if (!gate_fix) return;
#endif
    claim();
    busy--;
    unclaim();
}
static int alone_in(void) {
    claim();
    int ok = !busy;
    if (ok) alone++, alone_by = GetCurrentThreadId();
    unclaim();
    return ok;
}
static void alone_out(void) {
    claim();
    if (!--alone) alone_by = 0;
    unclaim();
}
static int main_stop(void *ch) {
    int in = main_in(0.05), r = stop_here(ch);
    if (in) main_out();
    return r;
}
/* The same kind of hole in Sound::release, which the second thread does to every stream after stopping it: it looks
 * through the list of playing channels for that sound (0x50420), without a lock. If the main thread took out the one it
 * was just going to, it went on through the list of free channels, whose end it does not know: for ever, with the mixer
 * locked, and the main thread stood still at its next sound. */
static int(__thiscall *run_silence)(void *, void *);
#ifdef TEST
static int silence_fix = 1;
#endif
static int __fastcall silence(void *system, void *edx, void *sound) {
#ifdef TEST
    if (!silence_fix) return run_silence(system, sound);
#endif
    int mine = GetCurrentThreadId() == main_thread, in = mine && main_in(0.05);
    if (!mine)
        for (double t = real(); !(in = alone_in()) && real() - t < 0.5;) Sleep(1);
    int r = run_silence(system, sound);
    if (in) {
        if (mine)
            main_out();
        else
            alone_out();
    }
    return r;
}
static int(__thiscall *run_sys)(void *);
static int(API *run_events)(void *), (API * run_play)(void *, int, void *, int, void **);
static int __fastcall sys_update(void *s, void *edx) {
    if (GetCurrentThreadId() != main_thread) return run_sys(s);
    COUNT(stall();) if (!main_in(0.02)) return 0;
    int r = run_sys(s);
    main_out();
    return r;
} /* 0: in the next picture, then */
static int API events_update(void *s) {
    if (GetCurrentThreadId() != main_thread) return run_events(s);
    if (!main_in(0.02)) return 0;
    int r = run_events(s);
    main_out();
    return r;
}
static int API play(void *s, int at, void *sound, int paused, void **ch) {
    if (GetCurrentThreadId() != main_thread) return run_play(s, at, sound, paused, ch);
    int in = main_in(0.05), r = run_play(s, at, sound, paused, ch);
    if (in) main_out();
    return r;
}
static int __fastcall stop(void *ch, void *edx) {
    COUNT(double t0_ = real();)
    u32 id = *(u32 *)((u8 *)ch + 0x70); /* the number of the sound in it: another one once it has ended */
    if (GetCurrentThreadId() == alone_by)
        return stop_here(ch); /* from silence(): the main thread is kept out already */
    if (GetCurrentThreadId() == main_thread || !main_thread) return main_stop(ch);
again:
    for (int i = 0; real() - main_seen < 0.1; i++) {
        claim();
        int mine = ask.is == FREE;
        if (mine) {
            ask.ch = ch;
            ask.id = id;
            ask.is = ASKED;
        }
        unclaim();
        if (!mine) {
            Sleep(1);
            continue;
        }
        while (ask.is == ASKED && real() - main_seen < 0.1) Sleep(1);
        if (turn(ASKED, FREE)) break;
        for (double t = real(); ask.is == RUNNING && real() - t < 0.5;) Sleep(1);
        if (turn(RUNNING, LEFT)) { COUNT(n_left++;) return 0; } /* it waits for something this thread holds */
        int r = ask.r;
        turn(DONE, FREE);
        COUNT(n_handed++; if (r) n_gone++; if (real() - t0_ > n_wait) n_wait = real() - t0_;) return r;
    }
    int in = 1;
#ifdef TEST
    if (!gate_fix)
        in = 0;
    else
#endif
        for (double t = real(); !alone_in(); Sleep(1)) {
            if (real() - main_seen < 0.1) goto again;
            if (real() - t > 0.5) {
                in = 0;
                break;
            }
        }
    COUNT(n_alone++;) int r = *(u32 *)((u8 *)ch + 0x70) == id ? stop_here(ch) : 0x24;
    if (in) alone_out();
    return r;
}
static void asked(void) { /* the main thread, every frame */
    main_thread = GetCurrentThreadId();
    main_seen = real();
    if (alone && main_in(0.05))
        main_out(); /* back from a break: first let the other thread finish what it does by itself */
    if (ask.is != ASKED || !turn(ASKED, RUNNING)) return;
    ask.r =
        *(u32 *)((u8 *)ask.ch + 0x70) == ask.id ? main_stop(ask.ch) : 0x24; /* 0x24: FMOD's "no such sound any more" */
    if (!turn(RUNNING, DONE)) turn(LEFT, FREE);
}
/* A freeze when dialogue ends: FMOD's update (0x4e390) walks the list of playing channels and keeps the next one while
 * it stops the current one. The game's sound thread can stop that next one at the same moment; it is in the list of
 * free channels then, whose end the walk does not know. Now the walk ends if the kept one is not playing any more; the
 * rest has its turn in the next frame. */
static u32 walk_on, walk_end;
#ifdef TEST
static u32 **race_list;
#endif
static int __cdecl playing(u32 **head, u32 *next) {
#ifdef TEST
    race_list = head;
#endif
    u32 *n = *head;
    for (int k = 0; k < 8192 && n != (u32 *)head; k++, n = (u32 *)*n)
        if (n == next) return 1;
    return 0;
}
static __attribute__((naked)) void walk(void) { /* instead of: cmp edi, ebp; mov esi, edi; jne 0x4e3b0 */
    __asm__(
        "push %%edi\n push %%ebp\n call %P0\n add $8, %%esp\n test %%eax, %%eax\n jz 1f\n mov %%edi, %%esi\n jmp *%1\n 1: mov %%ebp, %%edi\n mov %%ebp, %%esi\n jmp *%2"
        :
        : "i"(playing), "m"(walk_on), "m"(walk_end));
}
/* The camera when nothing is under the player. A figure without ground below says that the ground is at -1.7e38
 * (ActorRTLib 0x2e89). While it falls the camera does not use that. But a fall that nothing stops ends where the
 * level's physics end (IslandFever: after 95 s, 2890 m down): there the figure stands in the air, the camera reckons
 * with -1.7e38 (ViewportRTLib 0x21d3: infinite minus infinite) and is no number any more, in the next levels too; soon
 * the player's place and the sounds are none either, and FMOD crashes. Then the height of the figure itself is taken,
 * as for something that is no figure (0x2565). */
static void(__thiscall *run_height)(u8 *, int, float *, float *);
static void __fastcall height(u8 *m, void *edx, int fresh, float *at,
    float *was) { /* ViewportRTManager::jumpTargetCorrection; at: what the camera looks at (was: gets a copy of it); m
                     +0x64: the figure's own height */
    if (at[1] < -1e30f) {
        u8 *(__thiscall * info)(
            void *) =
            sym("ViewportInfoLib.dll", "?getCameraInfo@ViewportInfo@TFBViewportInfo@Gap@@QBEPAVCameraInfo@23@XZ"),
                 *(__thiscall * look)(void *) = sym("ViewportInfoLib.dll",
                     "?getLookAt@CameraInfo@TFBViewportInfo@Gap@@QBEPAVMatrixMeasurement@TFBScriptInfo@3@XZ"),
                 *(__thiscall * actor)(void *) =
                     sym("ActorInfoLib.dll", "?getGameActor@ActorInfo@TFBActorInfo@Gap@@QBEPAVgameActor@23@XZ"),
                 *o = viewport();
        o = o && info ? info(o) : 0;
        o = o && look ? look(o) : 0;
        o = o && actor ? actor(o) : 0; /* only a figure gives such a height, so it is one */
        if (o && !(*(u32 *)(o + 0x68) & 0x200)) at[1] = F(m, 0x64); /* 0x200: in the air */
    }
    run_height(m, fresh, at, was);
}
/* When a level is over, its file's memory is given back as a whole (igObjectDirectory::reset). Just before, the game
 * brings all sliders of its scripts (OpSlideValue: a value that changes over some time) to their end (PlacementRTLib
 * 0x1caf), but one that lasts for ever, like those of the camera, has no end: it stayed, reading and writing memory in
 * which the next level is being loaded, and now and then the game crashed in the first step after (igCore 0x56772; two
 * such cases in two 90 minute runs). So those end here. What a slider holds in that memory (+0x30 who started it, +0x34
 * where the value is, +0x38 whose, +0x40 seen from where) is forgotten, not released: nobody ends the objects of a file
 * one by one, and a script may keep the slider (OpSlideValue +0x3c) and give it back much later. */
static void(__thiscall *run_give)(void *), (__thiscall * list_remove)(void *, int);
static u8 **sliders;
#ifdef TEST
static int slide_fix = 1, slide_wipe;
static void slide_log(u8 *, int, int, u32), slide_after(void), slide_put(u8 *);
#endif
static int in_file(u8 *dir, u32 a) { /* the blocks that are given back now: +8 how many, +0x14 size (27 bits; the top
                                        bit: not its own) and place */
    u8 *l = P(dir, 0x10);
    if (l && a)
        for (int i = *(int *)(l + 8); i-- > 0;) {
            u32 *b = (u32 *)P(l, 0x14) + 2 * i;
            if ((int)b[0] >= 0 && a - b[1] < (b[0] & 0x7ffffff)) return 1;
        }
    return 0;
}
static void __fastcall directory(u8 *dir, void *edx) {
#ifdef TEST
    slide_put(dir);
#endif
    u8 *l = sliders && GetCurrentThreadId() == main_thread ? *sliders : 0;
    if (l && P(dir, 0x10))
        for (int i = *(int *)(l + 8); i-- > 0;) {
            u8 *s = begin(l)[i];
#ifdef TEST
            slide_log(s, i,
                in_file(dir, (u32)P(s, 0x38)) | in_file(dir, (u32)P(s, 0x40)) << 1 |
                    in_file(dir, (u32)P(s, 0x34)) << 2 | in_file(dir, (u32)P(s, 0x30)) << 3 | in_file(dir, (u32)s) << 4,
                *(u32 *)(s + 0x60));
            if (!slide_fix) continue;
#endif
#ifdef TEST
            if (slide_fix == 2) {
                if (in_file(dir, (u32)P(s, 0x38))) list_remove(l, i);
                continue;
            }
#endif
            int gone = in_file(dir, (u32)s);
            for (int k = 0x30; k <= 0x40; k += 4)
                if (k != 0x3c && in_file(dir, (u32)P(s, k))) P(s, k) = 0, gone = 1;
            if (gone) *(float *)(s + 0x60) = 0, list_remove(l, i);
        }
    run_give(dir);
#ifdef TEST
    slide_after();
#endif
}
static int cameras(void) {
    static int kept;
    if (!kept &&
        (sliders = sym("ScriptInfoLib.dll",
             "?_sliderList@Slider@OpSlideValue@TFBScriptInfo@Gap@@0V?$igSmartPointer@VSliderList@TFBScriptInfo@Gap@@@4@A"))) {
        kept = 1;
        list_remove = sym("igCore.dll", "?remove@igObjectList@Core@Gap@@QAEXH@Z");
        if (list_remove)
            run_give = hook(sym("igCore.dll", "?reset@igObjectDirectory@Core@Gap@@QAEXXZ"), "\x51\x53\x55\x8b\xe9", 5,
                (void *)directory);
    }
    static int done;
    if (!done && GetModuleHandleA("ViewportRTLib.dll"))
        done = 1,
        run_height = hook(sym("ViewportRTLib.dll",
                              "?jumpTargetCorrection@ViewportRTManager@TFBViewport@Gap@@QAEX_NAAVigVec3f@Math@3@1@Z"),
            "\x83\xec\x20\x8b\x44\x24\x2c", 7, (void *)height);
    return done;
}
static int number(const void *p, int n) {
    for (int i = 0; p && i < n; i++)
        if ((((const u32 *)p)[i] & 0x7f800000) == 0x7f800000) return 0;
    return 1;
}
/* A place that is no number (NaN, infinite) ends in a division by zero in FMOD (0x7d20: the direction of a sound as
 * whole numbers): crash. So the listener and the sounds keep their last good place and speed then. */
static int(API *run_ears)(void *, int, const float *, const float *, const float *, const float *),
    (API * run_from)(void *, const float *, const float *);
static int API ears(void *s, int n, const float *at, const float *speed, const float *ahead, const float *up) {
    return number(at, 3) && number(speed, 3) && number(ahead, 3) && number(up, 3) ? run_ears(s, n, at, speed, ahead, up)
                                                                                  : 0;
}
static int API from(void *ch, const float *at, const float *speed) {
    return number(at, 3) && number(speed, 3) ? run_from(ch, at, speed) : 0;
}
static int sounds(void) {
    static int done;
    u8 *m = done ? 0 : GetModuleHandleA("fmod.dll");
    if (!m) return done;
    done = 1;
    static const char W[] = "\x3b\xfd\x8b\xf7\x75\xaa";
    walk_on = (u32)(m + 0x4e3b0);
    walk_end = (u32)(m + 0x4e406);
    hook(m + 0x4e400, W, 6, (void *)walk);
    run_ears = hook(sym("fmod.dll", "?set3DListenerAttributes@System@FMOD@@QAG?AW4FMOD_RESULT@@HPBUFMOD_VECTOR@@000@Z"),
        "\x8b\x4c\x24\x04\x85\xc9", 6, (void *)ears),
    run_from = hook(sym("fmod.dll", "?set3DAttributes@Channel@FMOD@@QAG?AW4FMOD_RESULT@@PBUFMOD_VECTOR@@0@Z"),
        "\x8b\x4c\x24\x04\x8d\x44\x24\x04", 8, (void *)from);
#ifdef TEST
    char e[4];
    if (GetEnvironmentVariableA("MAD2STOP", e, 4) && e[0] == '0') return 1;
    if (GetEnvironmentVariableA("MAD2QUIET", e, 4) && e[0] == '0') silence_fix = 0;
#endif
    run_stop = hook(m + 0x1ea00, "\x83\xec\x44\x53\x55", 5, (void *)stop);
    run_sys = hook(m + 0x61ca0, "\x83\xec\x08\x53\x56", 5, (void *)sys_update);
    run_silence = hook(m + 0x50420, "\x83\xec\x08\x53\x55", 5, (void *)silence);
    run_events = hook(m + 0x863a0, "\x51\x57\x8b\x7c\x24\x0c", 6, (void *)events_update);
    run_play = hook(m + 0x5c1c0, "\x8b\x4c\x24\x04\x85\xc9", 6, (void *)play);
#ifdef TEST
    lock_flags_gate = !!run_sys | !!run_events << 1 | !!run_play << 2;
#endif
    return 1;
}
/* igObjectList::append (igCore 0x5fd57) counts a new entry before it writes it. The loading thread puts what it wants
 * to read into the archives' list of work without any lock, and the main thread looks through that list with every
 * picture and step: now and then it met an entry that was counted but not there yet: crash while loading (igCore
 * 0x40923). Now the entry is written first, then counted: the two instructions change places. */
static void work(void) {
#ifdef TEST
    char b[8];
    if (GetEnvironmentVariableA("MAD2WORK", b, 8) && b[0] == '0') return;
#endif
    u8 *a = sym("igCore.dll", "?append@igObjectList@Core@Gap@@QAEXPAVigObject@23@@Z");
    u32 old;
    if (!a || *(u32 *)(a + 0x27) != 0x89085689 || *(u32 *)(a + 0x2b) != 0x5e5fb81c ||
        !VirtualProtect(a + 0x27, 8, 0x40, &old))
        return;
    __sync_val_compare_and_swap((s64 *)(a + 0x27), 0x5e5fb81c89085689ll, 0x5e5f085689b81c89ll);
    VirtualProtect(a + 0x27, 8, old, &old);
    FlushInstructionCache(GetCurrentProcess(), a + 0x27, 8);
}
/* Loading. A level is up to 130 MB in one file, packed in pieces of 32 KB. The game reads them one by one, past
 * Windows' file cache, and hands each to another thread: two thirds of every load. Here a big blocking read
 * (igArchive::addWork) is shared out: up to 8 threads take 8 pieces each, read them in one go and unpack them to where
 * they belong. The bytes are the same. Whatever is odd (a file that cannot be read, a piece that does not come out
 * right) is left to the game's own way, as if nobody had tried. */
#ifdef TEST
static int big_test = 1;
static void big_log(u8 *item, int ok, double t);
#define TEST_BIG(x)                                                                                                    \
    double t_ = now();                                                                                                 \
    big.archive = archive;                                                                                             \
    big.file = 0;                                                                                                      \
    if (big_test == 3) {                                                                                               \
        if (*(u32 *)(item + 0x10) & 0x10000) x;                                                                        \
    } else                                                                                                             \
        x;                                                                                                             \
    if (big_test == 4) ok = 0;                                                                                         \
    big_log(item, ok, now() - t_);
#else
#define TEST_BIG(x) x;
#endif
enum { PIECE = 0x8000, PIECES = 8, HANDS = 7 };
typedef long long bytes16 __attribute__((vector_size(16), aligned(1), may_alias));
struct unzip {
    u32 lit[1024 + 4608], dist[256 + 32 * 128];
    u8 len[320];
};
/* Table for one set of code lengths: length of the code | extra bits << 4 | kind << 8 | value << 16. Kind 1: a byte, 2:
 * a length or distance, 3: the end, 4: go on in a second table (length: its bits). 0: no such code */
static int codes(const u8 *len, u32 n, u32 *t, u32 bits, u32 room, int kind) {
    static const u16 lb[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115,
        131, 163, 195, 227, 258};
    static const u8 le[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
    u32 count[16] = {0}, next[16], code = 0, max = 0, used = 1u << bits, any = 0;
    int left = 1;
    for (u32 i = 0; i < n; i++) count[len[i]]++;
    for (u32 l = 1; l < 16; l++) {
        left = left * 2 - (int)count[l];
        if (left < 0) return 0;
        if (count[l]) max = l;
        any += count[l];
        next[l] = code;
        code = (code + count[l]) << 1;
    }
    if (left > 0 && (kind != 2 || any > 1)) return 0; /* only a single distance may stand alone */
    for (u32 i = 0; i < used; i++) t[i] = 0;
    for (u32 s = 0; s < n; s++) {
        u32 l = len[s], c, r = 0, e;
        if (!l) continue;
        c = next[l]++;
        for (u32 i = 0; i < l; i++) r = r << 1 | (c >> i & 1);
        if (kind == 1) {
            if (s < 256)
                e = 1 << 8 | s << 16;
            else if (s == 256)
                e = 3 << 8;
            else if (s < 286)
                e = 2 << 8 | le[s - 257] << 4 | (u32)lb[s - 257] << 16;
            else
                e = 0;
        } else if (kind == 2) {
            if (s < 4)
                e = 2 << 8 | (s + 1) << 16;
            else if (s < 30) {
                u32 x = s / 2 - 1;
                e = 2 << 8 | x << 4 | (((2 + (s & 1)) << x) + 1) << 16;
            } else
                e = 0;
        } else
            e = 1 << 8 | s << 16;
        if (e) e |= l;
        if (l <= bits) {
            for (u32 i = r; i < 1u << bits; i += 1u << l) t[i] = e;
            continue;
        }
        u32 *head = t + (r & ((1u << bits) - 1)), sub = max - bits;
        if (!*head) {
            if (used + (1u << sub) > room) return 0;
            *head = sub | 4 << 8 | used << 16;
            for (u32 i = 0; i < 1u << sub; i++) t[used + i] = 0;
            used += 1u << sub;
        }
        for (u32 i = r >> bits; i < 1u << sub; i += 1u << (l - bits)) t[(*head >> 16) + i] = e;
    }
    return 1;
}
/* Unpacks one piece (zlib). 1: exactly `size` bytes came out. Reads up to 8 bytes past the end of the input, never
 * writes past the end of the output */
static int unzip(struct unzip *z, const u8 *in, u32 packed, u8 *out, u32 size) {
    const u8 *end = in + packed;
    u8 *o = out, *stop = out + size;
    u32 b = 0, n = 0, last;
#define MORE()                                                                                                         \
    do {                                                                                                               \
        b |= *(const u32 *)in << n;                                                                                    \
        in += (31 - n) >> 3;                                                                                           \
        n |= 24;                                                                                                       \
    } while (0)
#define DROP(k)                                                                                                        \
    do {                                                                                                               \
        u32 k_ = (k);                                                                                                  \
        b >>= k_;                                                                                                      \
        n -= k_;                                                                                                       \
    } while (0)
    if (packed < 6 || (in[0] & 15) != 8 || (in[0] * 256 + in[1]) % 31 || in[1] & 32) return 0;
    in += 2;
    do {
        if (in > end + 4) return 0;
        MORE();
        last = b & 1;
        u32 how = b >> 1 & 3;
        DROP(3);
        if (how == 0) { /* not packed */
            DROP(n & 7);
            in -= n >> 3;
            b = n = 0;
            if (in + 4 > end) return 0;
            u32 k = in[0] | in[1] << 8;
            if ((k ^ 0xffff) != (u32)(in[2] | in[3] << 8)) return 0;
            in += 4;
            if (k > (u32)(end - in) || k > (u32)(stop - o)) return 0;
            memcpy(o, in, k);
            o += k;
            in += k;
            continue;
        }
        if (how == 3) return 0;
        if (how == 1) {
            for (u32 i = 0; i < 288; i++) z->len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            for (u32 i = 0; i < 32; i++) z->len[288 + i] = 5;
            if (!codes(z->len, 288, z->lit, 10, 1024 + 4608, 1) ||
                !codes(z->len + 288, 32, z->dist, 8, 256 + 32 * 128, 2))
                return 0;
        } else {
            static const u8 order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
            u8 l[19] = {0};
            MORE();
            u32 nl = (b & 31) + 257, nd = (b >> 5 & 31) + 1, nc = (b >> 10 & 15) + 4, i;
            DROP(14);
            if (nl > 286 || nd > 30) return 0;
            for (i = 0; i < nc; i++) {
                MORE();
                l[order[i]] = b & 7;
                DROP(3);
            }
            if (!codes(l, 19, z->dist, 7, 256, 3)) return 0;
            for (i = 0; i < nl + nd;) {
                MORE();
                u32 e = z->dist[b & 127], s = e >> 16, k, v = 0;
                if (!e) return 0;
                DROP(e & 15);
                if (s < 16) {
                    z->len[i++] = s;
                    continue;
                }
                if (s == 16) {
                    if (!i) return 0;
                    v = z->len[i - 1];
                    k = 3 + (b & 3);
                    DROP(2);
                } else if (s == 17) {
                    k = 3 + (b & 7);
                    DROP(3);
                } else {
                    k = 11 + (b & 127);
                    DROP(7);
                }
                if (i + k > nl + nd) return 0;
                while (k--) z->len[i++] = v;
            }
            if (!z->len[256] || !codes(z->len + nl, nd, z->dist, 8, 256 + 32 * 128, 2) ||
                !codes(z->len, nl, z->lit, 10, 1024 + 4608, 1))
                return 0;
        }
        for (;;) {
            if (in > end + 4) return 0;
            MORE();
            u32 e = z->lit[b & 1023];
            if ((e >> 8 & 7) == 4) e = z->lit[(e >> 16) + (b >> 10 & ((1u << (e & 15)) - 1))];
            DROP(e & 15);
            u32 kind = e >> 8 & 7;
            if (kind == 1) {
                if (o >= stop) return 0;
                *o++ = e >> 16;
                if (n < 15) continue;
                e = z->lit[b & 1023];
                if ((e >> 8 & 7) != 1) continue;
                DROP(e & 15);
                if (o >= stop) return 0;
                *o++ = e >> 16;
                continue;
            }
            if (kind != 2) {
                if (kind == 3) break;
                return 0;
            }
            u32 k = e >> 4 & 15, len = (e >> 16) + (b & ((1u << k) - 1));
            DROP(k);
            MORE();
            e = z->dist[b & 255];
            if ((e >> 8 & 7) == 4) e = z->dist[(e >> 16) + (b >> 8 & ((1u << (e & 15)) - 1))];
            if ((e >> 8 & 7) != 2) return 0;
            DROP(e & 15);
            MORE();
            k = e >> 4 & 15;
            u32 far = (e >> 16) + (b & ((1u << k) - 1));
            DROP(k);
            if (far > (u32)(o - out) || len > (u32)(stop - o)) return 0;
            const u8 *from = o - far;
            if (far >= 16 && (u32)(stop - o) >= len + 16) {
                u8 *to = o;
                o += len;
                do {
                    *(bytes16 *)to = *(const bytes16 *)from;
                    to += 16, from += 16;
                } while (to < o);
            } else
                while (len--) *o++ = *from++;
        }
    } while (!last);
    return o == stop;
}
struct hand {
    u8 raw[PIECE * (PIECES + 1)], one[PIECE];
    struct unzip z;
    void *event;
};
static struct {
    u8 *archive, *file, *to;
    u32 from, size, whole, first, last;
    volatile u32 next, bad, busy;
    void *f, *go, *done;
    struct hand *mine;
    int hands;
} big;
static volatile int big_lock;
static void(__thiscall *run_work)(u8 *, u8 *, int);
static u8 *(__thiscall *big_find)(u8 *, u32);
static void(__cdecl *big_piece)(u8 *, u8 *, u32, u8 *, u32 *, u32 *);
static u32(API *big_wait)(void *, u32);
static int(API *big_more)(void *, int, void *), (API * big_wake)(void *), (API * big_got)(void *, void *, u32 *, int);
static int big_some(struct hand *h, u32 at) {
    u32 where[PIECES], n = 0, got = 0;
    u8 packed[PIECES];
    for (; n < PIECES && at + n <= big.last; n++) {
        u32 k;
        packed[n] = 0;
        big_piece(big.archive, big.file, at + n, &packed[n], &where[n], &k);
        if (n && (where[n] <= where[n - 1] || where[n] - where[0] > PIECE * PIECES)) return 0;
    }
    u32 want = where[n - 1] - where[0] + PIECE, base_ = *(u32 *)big.file + where[0];
    if (want > sizeof h->raw - 16) want = sizeof h->raw - 16;
    want = (want + 0x7ff) & ~0x7ffu;
    if (want > sizeof h->raw) return 0;
    struct {
        u32 a, b, at, high;
        void *event;
    } o = {0, 0, base_, 0, h->event};
    ReadFile(big.f, h->raw, want, 0, &o);
    if (!big_got(big.f, &o, &got, 1)) return 0;
    for (u32 i = 0; i < n; i++) {
        u32 start = (at + i) * PIECE, full = big.whole - start < PIECE ? big.whole - start : PIECE,
            a = start < big.from ? big.from - start : 0,
            e = big.from + big.size - start < full ? big.from + big.size - start : full, pos = where[i] - where[0],
            len = full;
        u8 *in = h->raw + pos, *to = big.to + (start + a - big.from), *out = a || e < full ? h->one : to;
        if (pos + 2 > got) return 0;
        if (packed[i]) {
            len = in[0] << 8 | in[1];
            in += 2;
            pos += 2;
        }
        if (pos + len > got || (packed[i] && pos + len + 16 > sizeof h->raw)) return 0;
        if (packed[i]) {
            if (!unzip(&h->z, in, len, out, full)) return 0;
        } else
            out = in;
        if (out != to) memcpy(to, out + a, e - a);
    }
    return 1;
}
static void big_do(struct hand *h) {
    for (;;) {
        u32 at = big.first + __sync_fetch_and_add(&big.next, 1) * PIECES;
        if (at > big.last || big.bad) return;
        if (!big_some(h, at)) big.bad = 1;
    }
}
static u32 API big_hand(void *h) {
    for (;;) {
        big_wait(big.go, ~0u);
        big_do(h);
        if (!__sync_sub_and_fetch(&big.busy, 1)) big_wake(big.done);
    }
}
void *API CreateThread(void *, u32, void *, void *, u32, u32 *);
static struct hand *big_new(void *(API *event)(void *, int, int, void *)) {
    struct hand *h = VirtualAlloc(0, sizeof *h, 0x3000, 4);
    if (h && !(h->event = event(0, 1, 0, 0))) h = 0;
    return h;
}
static void big_start(void) { /* with the first big read: the helpers, which sleep from then on until there is work. One
                                 processor stays free for the main thread */
    void *(API * event)(void *, int, int, void *) = sym("KERNEL32.dll", "CreateEventA"),
                                               *(API * pile)(void *, int, int, void *) =
                                                   sym("KERNEL32.dll", "CreateSemaphoreA");
    void(API * info)(u32 *) = sym("KERNEL32.dll", "GetSystemInfo");
    u32 s[9] = {0};
    big_wait = sym("KERNEL32.dll", "WaitForSingleObject");
    big_more = sym("KERNEL32.dll", "ReleaseSemaphore");
    big_wake = sym("KERNEL32.dll", "SetEvent");
    big_got = sym("KERNEL32.dll", "GetOverlappedResult");
    if (!event || !pile || !info || !big_wait || !big_more || !big_wake || !big_got) return;
    info(s);
    int n = (int)s[5] - 2;
    if (n < 1) n = s[5] > 1;
    if (n > HANDS) n = HANDS;
#ifdef TEST
    char e[4];
    if (GetEnvironmentVariableA("MAD2HANDS", e, 4)) n = e[0] - '0';
#endif
    big.go = pile(0, 0, 1000, 0);
    big.done = event(0, 0, 0, 0);
    if (!big.go || !big.done || !(big.mine = big_new(event))) return;
    for (int i = 0; i < n; i++) {
        struct hand *h = big_new(event);
        void *t = h ? CreateThread(0, 0, (void *)big_hand, h, 0, 0) : 0;
        if (!t) break;
        CloseHandle(t);
        big.hands++;
    }
}
static int big_read(u8 *archive, u8 *item) {
    u8 *f = big_find(archive, *(u32 *)(P(item, 8) + 0xc)), *a = P(archive, 0xc);
    u32 from = *(u32 *)(item + 0x10), size = *(u32 *)(item + 0x18);
    if (!f || !a || !P(a, 8) || *(int *)(f + 8) == -1 || *(u32 *)(item + 0x14) || from + size < from ||
        from + size > *(u32 *)(f + 4))
        return 0;
    static int begun;
    if (!begun) begun = 1, big_start();
    if (!big.mine) return 0;
    big.f = CreateFileA((char *)P(a, 8), 0x80000000, 1, 0, 3, 0x48000080, 0);
    if (big.f == (void *)-1)
        return 0; /* OVERLAPPED, SEQUENTIAL_SCAN; through the file cache: a level played again comes from memory */
    big.archive = archive;
    big.file = f;
    big.to = P(item, 0xc);
    big.from = from;
    big.size = size;
    big.whole = *(u32 *)(f + 4);
    big.first = from / PIECE;
    big.last = (from + size - 1) / PIECE;
    big.next = big.bad = 0;
    big.busy = big.hands;
    if (big.hands) big_more(big.go, big.hands, 0);
    big_do(big.mine);
    if (big.hands) big_wait(big.done, ~0u);
    CloseHandle(big.f);
    return !big.bad;
}
static void __fastcall big_work(u8 *archive, void *edx, u8 *item, int wait) {
    int ok = 0;
    if (wait == 1 && item[0x20] == 3 && *(u32 *)(item + 0x18) > 2 * PIECE &&
        __sync_bool_compare_and_swap(&big_lock, 0, 1)) {
        TEST_BIG(ok = big_read(archive, item)) big_lock = 0;
    }
    if (ok) {
        *(u32 *)(item + 0x1c) = *(u32 *)(item + 0x18);
        __sync_synchronize();
        item[0x23] = 2;
    } else
        run_work(archive, item, wait); /* 2: done */
}
static void loads(void) {
    big_find = sym("igCore.dll", "?findFile@igArchive@Core@Gap@@QBEPAVFile@123@I@Z");
    big_piece = sym("igCore.dll", "?getBlockProperties@igArchive@Core@Gap@@SAXPBV123@PBVFile@123@IAA_NAAI3@Z");
#ifdef TEST
    char b[8];
    if (GetEnvironmentVariableA("MAD2BIG", b, 8)) big_test = b[0] - '0';
    if (!big_test) return;
#endif
    if (big_find && big_piece)
        run_work =
            hook(sym("igCore.dll", "?addWork@igArchive@Core@Gap@@QAEXPAVigFileWorkItem@23@W4igBlockingType@23@@Z"),
                "\x51\x53\x55\x56\x8b\x74\x24\x14", 8, (void *)big_work);
}
/* The black intro clips: drawing a clip that is not loaded yet hides its sprite until the next tick (ViewerCommonLib
 * 0x1dc73), and drawing a hidden sprite closes its clip (flushSprite, 0x1d8fd). The game draws once per tick, so by
 * then the clip is loaded. With a second picture in the same tick it was closed again before it could load, over and
 * over: black. So the pictures after the first leave a hidden sprite alone; whatever a tick hides is closed by the
 * first, as shipped. (Addresses: international version. Czech, Polish, Russian: 0x40 lower, so it is found by name.) */
static void(__thiscall *run_flush)(u8 *, int);
static u32 flush_from;
static void __fastcall flush(u8 *sprite, void *edx, int n) {
#ifdef TEST
    if (P(sprite, 0x130)) clip_flush(sprite, sprite[0x54 * n + 0xe0]);
    if (!clip_fix) {
        run_flush(sprite, n);
        return;
    }
#endif
    if (again && !sprite[0x54 * n + 0xe0] && (u32)__builtin_return_address(0) == flush_from) return;
    run_flush(sprite, n);
}
static void *sym(const char *dll, const char *name) {
    void *m = GetModuleHandleA(dll);
    return m ? GetProcAddress(m, name) : 0;
}
/* Sprites (menus, texts, scores): each tick writes down whether something about one changed in that tick (+0x50 of its
 * state; SpriteInfo +0x154 until then), and only then drawing makes its shape or text anew. With a second tick before
 * the picture that was lost: empty buttons, old scores. So what no picture has shown yet is written down once more, in
 * a byte nobody uses (+0x51), and traverse() hands it to the drawing. Not by telling the tick itself: for a sprite with
 * a figure in it, "changed" also means "make the figure anew", and its animation (the penguins of the goal display)
 * began a step too late. The same for "take a picture of the screen now" (0x200 of the flags), and there pass() lets
 * the picture come first. */
enum { UNSEEN = 0x5a };
static void(__thiscall *run_update)(u8 *, float);
static int *logic;
static int(__cdecl *run_traverse)(void *, u8 *);
static u8 *sprite_kind;
#ifdef TEST
static void __fastcall update(u8 *sprite, void *edx, float dt);
#include "sprlog.h"
#endif
static void __fastcall update(u8 *sprite, void *edx, float dt) {
    u8 *s = sprite + 0xd8 + 0x54 * *logic, *info = P(sprite, 0x4c);
    int wait = unseen && (s[0x50] || s[0x51] == UNSEEN);
#ifdef TEST
    if (spr_to && P(sprite, 0x134) && *(int *)(info + 0x10c) == 2) {
        spr_log(sprite, s, info, dt);
        return;
    }
    if (!update_fix) {
        run_update(sprite, dt);
        return;
    }
    if (update_old) {
        if (unseen && s[0x50]) info[0x154] = 1;
        wait = 0;
    }
#endif
    if (unseen && *(u32 *)(s + 4) & 0x200) *(u32 *)(info + 0x100) |= 0x200;
    sprite_kind = P(sprite, 0);
    run_update(sprite, dt);
    s[0x51] = wait ? UNSEEN : 0;
    if (*(u32 *)(s + 4) & 0x200) shot = 1;
}
static int __cdecl traverse(void *t, u8 *sprite) {
    u8 *s = P(sprite, 0) == sprite_kind ? sprite + 0xd8 + 0x54 * *logic : 0;
    int r, late = s && s[0x51] == UNSEEN;
    if (late) {
        s[0x51] = 0;
        if (!s[0x50]) s[0x50] = 2;
    }
    r = run_traverse(t, sprite);
    if (late && s[0x50] == 2) s[0x50] = 0;
    return r; /* taken back (a clip writes 1 there itself, that stays): in the next step the sprites inside this one
                 would take it over */
}
static int clips(void) {
    static int done;
    u8 *m = done ? 0 : GetModuleHandleA("ViewerCommonLib.dll"),
       *f = m ? GetProcAddress(m, "?flushSprite@SpriteGeo@ViewerCommon@Gap@@QAEXH@Z") : 0;
    if (!m) return done;
    done = 1;
    if (!f) return 1;
#ifdef TEST
    char e[4];
    if (GetEnvironmentVariableA("MAD2CLIP", e, 4) && e[0] == '0') clip_fix = 0;
#endif
    u8 *u = GetProcAddress(m, "?updateFromTransform@SpriteGeo@ViewerCommon@Gap@@QAEXM@Z");
    logic = sym("AlchemyCommonLib.dll", "?_logicStateVec@sceneState@AlchemyCommonLib@Gap@@0HA");
    run_traverse = hook(
        sym("ViewerCommonLib.dll",
            "?commonTraverse@SpriteGeo@ViewerCommon@Gap@@SA?AW4IG_TRAVERSAL_RETURN@Sg@3@PAVigTraversal@53@PAVigObject@Core@3@@Z"),
        "\x55\x8b\xec\x83\xe4\xf0", 6, (void *)traverse);
    if (run_traverse && u && logic && (run_update = hook(u, "\x55\x8b\xec\x83\xe4\xf0", 6, (void *)update))) kept = 1;
    run_mouse = hook(
        sym("igDisplay.dll", "?getEvents@igWin32KeyboardMouseController@Display@Gap@@UAEXPAVigInterfaceManager@23@@Z"),
        "\x81\xec\x50\x01\x00\x00", 6, (void *)mouse);
    if (*(u32 *)(f + 1) != 0x2d8b5553 || *(u32 *)(f + 5) != (u32)(m + 0x35598) || *(u32 *)(f + 0x1c7f) != 0xffffe37d)
        return 1;
    flush_from = (u32)(f + 0x1c83);
    run_flush = hook(f, (char *)f, 9, (void *)flush);
    return 1;
}
/* Saving. If a save cannot be written or read, the original stands still for ever:
 * 1. late(): a file that fails while it is read or written (disk full, a stick or a network folder gone) keeps the
 * state "under way" (igWin32StorageDevice::update, igCore 0x72e30, returns the failure and does nothing else), so it
 *    stays the first in that drive's list, and nothing behind it is ever done, saves or level files. Now it gets its
 * error, as when opening it or starting to read it fails.
 * 2. saving(): the scripts wait for states that never come. New Game stands at "Saving..." after any error (only a key
 * helps that is named nowhere), and then black, because the own slot, which is not there, does not load. After a failed
 * autosave its request stays set, and Exit Story waits for it. Without a fault every error is taken in the next step
 * (5, no file: an empty slot). One that stays for a second means that somebody waits: it is tried twice more, then it
 * becomes 0 after saving or deleting (what that key does), and 18 after loading: the game's own question, "damaged ...
 * continue without saving?". */
static void *(__thiscall *run_late)(void *, void *, u8 *, int);
static int(__thiscall *os_error)(void *, u32);
static u32(API *last_error)(void);
static void (*run_save)(void);
static int *save_state;
#ifdef TEST
static int save_fix = 7, late_type;
static u32 late_code;
static int is_save(const char *); /* MAD2SAVES=n: 1 late(), 2 saving(), 4 real_names(). MAD2LATE=TYPE:CODE: every save's
                                     item of that type (2 write, 3 read) ends with this NTSTATUS */
#endif
static void *__fastcall late(void *dev, void *edx, void *result, u8 *item, int wait) {
    int was = item[0x23];
    u32 e;
#ifdef TEST
    if (late_code && was == 1 && item[0x20] == late_type && is_save((char *)P(P(item, 8), 8)) &&
        *(u32 *)((u8 *)dev + 0x3c) != 0x103)
        *(u32 *)((u8 *)dev + 0x3c) =
            late_code; /* what Windows would have written there: the original's own code does the rest */
    if (!(save_fix & 1)) return run_late(dev, result, item, wait);
#endif
    void *r = run_late(dev, result, item, wait);
    if (was == 1 && item[0x23] == 1 && (e = last_error()) != 996) item[0x23] = os_error(dev, e);
    return r; /* 996: still under way */
}
static void saving(void) {
    static int what, age, tries, mine;
    int is = *save_state;
    if (!mine && (is == 1 || is == 2 || is == 23)) what = is, tries = 0; /* a script asks: load, save, delete */
    mine = 0;
    run_save();
    is = *save_state;
    if (is < 5 || is > 19 || is == 18) {
        age = 0;
        return;
    }
    if (++age <= 60) return;
    age = 0; /* steps, 60 a second */
    mine = tries++ < 2 && (what != 1 || is > 10);
    *save_state = mine        ? what
                  : what == 1 ? 18
                              : 0; /* twice more by itself first (another program may have had the file open), unless
                                      there is nothing to load (5, 6) */
}
/* Saves by their real name. The game opens files by names of one byte a letter, so a user name with letters the
 * system's language does not have (a Russian or Polish one on an English Windows) becomes C:\Users\ and question marks:
 * "Saving..." for ever. Only when the original has failed by itself, and only if the folder's name has a letter beyond
 * ASCII: the same file again by its Unicode name. The same place, so there is never a second save. */
typedef void *(__thiscall *Storage)(void *, void *, u8 *);
static Storage run_open, run_unlink;
static u16 *(__cdecl *in_docs)(u16 *, u32);
static int(API *file_size)(void *, void *), (API * delete_file)(const u16 *);
static u16 *real_name(const char *name) { /* 0: not a save, or a folder with plain letters only */
    static u16 p[300];
    static const char S[] = "save_game";
    const char *e = name;
    int n = 0, odd = 0;
    while (*e) e++;
    if (e - name < 11) return 0;
    e -= 10;
    for (int i = 0; i < 9; i++)
        if ((e[i] | 32) != (S[i] | 32)) return 0;
    p[0] = 0;
    in_docs(p, 260);
    for (; p[n]; n++) odd |= p[n] > 127;
    if (!odd) return 0;
    p[n++] = '\\';
    for (int i = 0; i < 10; i++) p[n++] = (u8)e[i];
    p[n] = 0;
    return p;
}
static void *__fastcall open_save(void *dev, void *edx, void *result,
    u8 *item) { /* as the original does (0x72a70), but with a Unicode name and through Windows' buffers */
    void *r = run_open(dev, result, item), *h;
    u8 *f = P(item, 8);
    int w = item[0x22] & 2;
    u16 *p;
    if (item[0x23] == 2 || !(p = real_name((char *)P(f, 8)))) return r;
    if ((h = CreateFileW(p, w ? 0x40000000 : 0x80000000, 1, 0, w ? 2 : 3, 0x40000080, 0)) == (void *)-1) {
        if (last_error() == 2) item[0x23] = 3;
        return r;
    } /* an empty slot: "missing" as in any folder; after "invalid path" the scripts make a save in every slot */
    P(f, 0x20) = h;
    file_size(h, f + 0x18);
    item[0x23] = 2;
    run_late(dev, result, item, 0);
    return r; /* run_late: only writes "fine" into the result, as this item is finished */
}
static void *__fastcall unlink_save(void *dev, void *edx, void *result, u8 *item) {
    void *r = run_unlink(dev, result, item);
    u16 *p;
    if (item[0x23] != 2 && (p = real_name((char *)P(item, 0x24))) && delete_file(p))
        item[0x23] = 2, run_late(dev, result, item, 0);
    return r;
}
static void real_names(void) {
    in_docs = sym("AWL.dll", "?GetPathUserVisible@Win@Aspyr@@YAPA_WPA_WI@Z");
    file_size = sym("KERNEL32.dll", "GetFileSizeEx");
    delete_file = sym("KERNEL32.dll", "DeleteFileW");
    u8 *u = sym("igCore.dll", "?unlink@igWin32StorageDevice@Core@Gap@@UAE?AVigResult@3@PAVigFileWorkItem@23@@Z");
    if (!run_late || !in_docs || !file_size || !delete_file) return;
    run_open = hook(sym("igCore.dll", "?open@igWin32StorageDevice@Core@Gap@@UAE?AVigResult@3@PAVigFileWorkItem@23@@Z"),
        "\x83\xec\x08\x53\x55\x56", 6, (void *)open_save);
    if (u && *u == 0xa1 && *(u32 *)(u + 5) == 0x748b5653 && *(u32 *)(u + 9) == 0x8b570c24)
        run_unlink = hook(u, (char *)u, 5, (void *)unlink_save);
}
static int saves(void) {
    static int done;
    u8 *s = done ? 0 : sym("ScriptInfoLib.dll", "?tickSaveGame@System@TFBScriptInfo@Gap@@SAXXZ"),
       *u = sym("igCore.dll",
           "?update@igWin32StorageDevice@Core@Gap@@UAE?AVigResult@3@PAVigFileWorkItem@23@W4igBlockingType@23@@Z");
    if (!s) return done;
    done = 1;
#ifdef TEST
    char e[40];
    if (GetEnvironmentVariableA("MAD2SAVES", e, 4)) save_fix = e[0] - '0';
    if (GetEnvironmentVariableA("MAD2LATE", e, 20)) {
        late_type = e[0] - '0';
        for (char *c = e + 2; *c; c++) late_code = late_code * 16 + (*c > '9' ? (*c | 32) - 'a' + 10 : *c - '0');
    }
#endif
    os_error = sym("igCore.dll", "?getOSError@igWin32StorageDevice@Core@Gap@@AAE?AW4Status@igFileWorkItem@23@I@Z");
    last_error = sym("KERNEL32.dll", "GetLastError");
    save_state = sym("ScriptInfoLib.dll", "?_saveGameMirror@System@TFBScriptInfo@Gap@@0HA");
    if (u && os_error && last_error && *u == 0xa1 && *(u32 *)(u + 5) == 0x24748b56 && *(u32 *)(u + 9) == 0x237e800c)
        run_late = hook(u, (char *)u, 5, (void *)late);
#ifdef TEST
    if (save_fix & 4) real_names();
    if (!(save_fix & 2)) return 1;
#else
    real_names();
#endif
    if (save_state && *(u16 *)s == 0xec81) run_save = hook(s, (char *)s, 6, (void *)saving);
    return 1;
}
#ifdef TEST
static int is_save(const char *n) {
    const char *e = n;
    while (*e) e++;
    return e - n > 10 && e[-10] == 's' && e[-6] == '_' && e[-5] == 'g';
}
#endif
/* finish(): the end of every picture (igDxVisualContext::endDraw, which shows it). First the line in the corner
 * (Hud=1): pictures per second, and whether the landing boost is in, always at the same place, white with a dark edge.
 * Then the wait for the next picture (Fps=): after showing one, so that the input for the next is fresh. */
static void(__thiscall *list)(u8 *, u32);
static int(__thiscall *run_setup)(u8 *, void *);
#ifdef TEST
static void setup_log(u8 *dev, void *want, int r), tex_hook(void);
#endif
/* Real full screen (Windowed=0): of the screen's modes (dev +0x8c: width, height, Hz, format; sorted by width only) the
 * game takes the first one with the chosen size, 24, 50 or 60 Hz on a 144 Hz screen, and keeps that rate for a size
 * chosen later. Better the one nearest to the desktop's rate (+0xa4 before the first full screen), out of those the
 * screen has at this size. */
static void rate(u8 *dev) {
    static int desk;
    if (!desk) desk = *(int *)(dev + 0xa4);
    u8 *l = P(dev, 0x8c);
    int off = 1 << 30, *m = l ? *(int **)(l + 0x14) : 0;
    if (*(int *)(dev + 0x38) || !m || !desk) return;
    for (int i = *(int *)(l + 8); i > 0; i--, m += 4) {
        int d = m[2] > desk ? m[2] - desk : desk - m[2];
        if (m[0] == *(int *)(dev + 0x18) && m[1] == *(int *)(dev + 0x1c) && d < off)
            off = d, *(int *)(dev + 0x48) = m[2];
    }
}
static int __fastcall setup(u8 *dev, void *edx, void *want) {
    if (windowed && list && !P(dev, 0x8c)) list(dev, 22); /* 22: D3DFMT_X8R8G8B8, as in full screen */
    int r = run_setup(dev, want);
    rate(dev);
#ifdef TEST
    if (back_n) *(int *)(dev + 0x24) = back_n;
#endif
#ifdef TEST
    setup_log(dev, want, r);
#endif
    *(u32 *)(dev + 0x4c) = vsync ? 1 : 0x80000000;
    return r; /* D3DPRESENT_PARAMETERS.PresentationInterval; whatever alchemy.xml says */
}
#define CALL(o, at, ...)                                                                                               \
    ((int(API *)(void *, ##__VA_ARGS__))(                                                                              \
        *(void ***)(o))[(at) / 4]) /* a method of a Direct3D object, by its place in the table, and what it takes */
#include "font.h"
enum { TW = 512, TH = 64, ZMAX = 32, RIM = 3 }; /* the texture; highest digits, widest edge */
enum { LETTERS = sizeof glyphs - 1 };
static u8 cover[LETTERS][TH][ZMAX + 4], dark[LETTERS][TH][ZMAX + 4 + 2 * RIM], text[TH][TW], edge[TH][TW];
static int wide_g[LETTERS], z, line_w, line_h, number_w, refused;
static int(__thiscall *run_finish)(u8 *);
static void letters(void) { /* all letters with digits z dots high: how much of each dot is covered, 0..255, and the
                               same with every letter r dots thicker (the dark edge) */
    static u8 col[(ZMAX + 4) * 8], row[TH * 8];
    int r = (z + 6) / 12;
    if (r < 1) r = 1;
    line_h = z / 2 + z + z / 3 + r + 1;
    if (line_h > TH) line_h = TH;
    for (int i = 0; i < (ZMAX + 4) * 8; i++) {
        int u = (2 * i + 1) * 48 / (16 * z);
        col[i] = u < 48 ? u : 255;
    } /* 8 x 8 points in a dot: where each lies in the drawn letter */
    for (int i = 0; i < TH * 8; i++) {
        int v = 3 + ((2 * (i - z / 2 * 8) + 1) * 48 + 768 * z) / (16 * z) - 48;
        row[i] = v >= 0 && v < 68 ? v : 255;
    } /* row 3 = top of the digits, z / 2 rows of the line above them */
    memset(cover, 0, sizeof cover);
    memset(dark, 0, sizeof dark);
    for (int g = 0; g < LETTERS; g++) {
        wide_g[g] = (advance[g] * z + 24) / 48;
        for (int y = 0; y < line_h; y++)
            for (int x = 0; x < ZMAX + 4; x++) {
                int n = 0;
                for (int k = 0; k < 8; k++) {
                    int v = row[y * 8 + k];
                    if (v < 255)
                        for (int i = x * 8; i < x * 8 + 8 && col[i] < 255; i++)
                            n += font[g][v * 6 + (col[i] >> 3)] >> (7 - (col[i] & 7)) & 1;
                }
                if (!(cover[g][y][x] = n = n * 255 / 64)) continue;
                for (int v = -r; v <= r; v++)
                    for (int u = -r; u <= r; u++)
                        if (u * u + v * v <= r * r + 1 && y + v >= 0 && y + v < line_h &&
                            dark[g][y + v][x + u + RIM] < n)
                            dark[g][y + v][x + u + RIM] = n;
            }
    }
}
static int put_text(int x, const char *s) {
    for (; *s; s++) {
        int g = 0;
        while (glyphs[g] && glyphs[g] != *s) g++;
        if (!glyphs[g]) {
            x += z * 2 / 5;
            continue;
        }
        for (int y = 0; y < line_h; y++) {
            for (int i = 0; i < ZMAX + 4 && x + i < TW; i++)
                if (cover[g][y][i] > text[y][x + i]) text[y][x + i] = cover[g][y][i];
            for (int i = 0, e = x - RIM; i < ZMAX + 4 + 2 * RIM && e < TW; i++, e++)
                if (e >= 0 && dark[g][y][i] > edge[y][e]) edge[y][e] = dark[g][y][i];
        }
        x += wide_g[g];
    }
    return x;
}
static int width(const char *s) {
    int x = 0;
    for (; *s; s++) {
        int g = 0;
        while (glyphs[g] && glyphs[g] != *s) g++;
        x += glyphs[g] ? wide_g[g] : z * 2 / 5;
    }
    return x;
}
static void write_line(
    int n, int all) { /* "240 fps   boost on": the second part starts where "9999 fps" would leave a gap, whatever the
                         number, so a new number changes only the first number_w dots */
    char d[12];
    int i = 0, k = 0, r = (z + 6) / 12;
    char b[12];
    if (n > 9999) n = 9999;
    if (r < 1) r = 1;
    int m = z / 3 + r;
    do b[i++] = '0' + n % 10;
    while (n /= 10);
    while (i) d[k++] = b[--i];
    memcpy(d + k, " fps", 5);
    int second = m + width("9999 fps") + z;
    number_w = all ? TW : second - z / 2;
    for (int y = 0; y < (all ? TH : line_h); y++) {
        memset(text[y], 0, number_w);
        memset(edge[y], 0, number_w);
    }
    put_text(m, d);
    if (all) {
        line_w = put_text(second, boost ? "boost on" : "boost off") + r + 1;
        if (line_w > TW) line_w = TW;
    }
}
static void *was, *ours;
static void(__thiscall *run_release)(
    u8 *); /* state blocks: the game's values of what is changed here, and the ones needed */
static void forget(void) {
    if (was) CALL(was, 8)(was);
    if (ours) CALL(ours, 8)(ours);
    was = ours = 0;
}
static void unmark(void);
#ifdef TEST
static void pace_free(void), pace_drawn(void *), pace_given(void), pace_back(void), pace_next(void), pace_init(void);
#define PACE(x) x;
#else
#define PACE(x)
#endif
static void __fastcall release(u8 *ctx, void *edx) {
    forget();
    unmark();
    PACE(pace_free()) run_release(ctx);
} /* igDxVisualContext::releaseVolatileResources, before every reset of the device, which fails if a state block is left
   */
static void *record(void *d, void *tex, void *decl, u32 w, u32 h) {
    static const u16 set[][2] = {{7, 0}, {8, 3}, {9, 2}, {14, 0}, {15, 0}, {19, 5}, {20, 6}, {22, 1}, {27, 1}, {28, 0},
        {29, 0}, {52, 0}, {128, 0}, {136, 1}, {137, 0}, {152, 0}, {168, 15}, {171, 1}, {174, 0}, {194, 0},
        {206, 0}}; /* D3DRS_ */
    static const u8 stage[][3] = {{0, 1, 2}, {0, 2, 2}, {0, 4, 2}, {0, 5, 2}, {0, 11, 0}, {0, 24, 0}, {1, 1, 1},
        {1, 4, 1}},
                    sampler[][2] = {{1, 3}, {2, 3}, {5, 1}, {6, 1}, {7, 0}, {11, 0}};
    void *b = 0;
    struct {
        u32 x, y, w, h;
        float n, f;
    } port = {0, 0, w, h, 0, 1};
    if (CALL(d, 0xf0)(d) < 0) return 0; /* BeginStateBlock: what follows is only written down */
    CALL(d, 0xbc, void *)(d, &port);
    CALL(d, 0x1ac, void *)(d, 0);
    CALL(d, 0x170, void *)(d, 0);
    CALL(d, 0x15c, void *)(d, decl);
    CALL(d, 0x104, u32, void *)(d, 0, tex); /* viewport; no shaders */
    CALL(d, 0x190, u32, void *, u32, u32)(d, 0, 0, 0, 0);
    CALL(d, 0x198, u32, u32)(d, 0, 1); /* stream 0, which DrawPrimitiveUP empties */
    for (u32 i = 0; i < sizeof set / 4; i++) CALL(d, 0xe4, u32, u32)(d, set[i][0], set[i][1]);
    for (u32 i = 0; i < sizeof stage / 3; i++) CALL(d, 0x10c, u32, u32, u32)(d, stage[i][0], stage[i][1], stage[i][2]);
    for (u32 i = 0; i < sizeof sampler / 2; i++) CALL(d, 0x114, u32, u32, u32)(d, 0, sampler[i][0], sampler[i][1]);
    return CALL(d, 0xf4, void **)(d, &b) < 0 ? 0 : b; /* EndStateBlock */
}
static int overlay(void *d, void *b, int fresh, u32 sw,
    u32 sh) { /* a picture with see-through parts. State blocks, because a "pure" device does not tell its state */
    static const struct {
        short stream, at;
        u8 type, method, use, n;
    } parts[] = {{0, 0, 3, 0, 9, 0}, {0, 16, 1, 0, 5, 0}, {0xff, 0, 17, 0, 0, 0}}; /* x y z w on the screen, u v */
    static void *tex, *decl, *of;
    static u32 pw, ph;
    void *rt = 0;
    int ok;
    struct {
        int pitch;
        u8 *to;
    } at;
    if (of != d) {
        tex = decl = was = ours = 0;
        of = d;
    }
    if (!decl && CALL(d, 0x158, const void *, void **)(d, parts, &decl) < 0) {
        decl = 0;
        return 0;
    } /* CreateVertexDeclaration */
    if (!tex) {
        if (CALL(d, 0x5c, u32, u32, u32, u32, u32, u32, void **, void *)(d, TW, TH, 1, 0, 21, 1, &tex, 0) < 0 || !tex) {
            tex = 0;
            return 0;
        }
        fresh = 2;
    } /* CreateTexture: A8R8G8B8, D3DPOOL_MANAGED (survives a reset) */
    if (fresh) {
        int part[4] = {0, 0, fresh > 1 ? TW : number_w, fresh > 1 ? TH : line_h};
        if (CALL(tex, 0x4c, u32, void *, void *, u32)(tex, 0, &at, part, 0) < 0) return 0; /* LockRect */
        for (int y = 0; y < part[3]; y++)
            for (int x = 0; x < part[2]; x++) {
                u32 o = edge[y][x], c = o ? text[y][x] * 255 / o : 0;
                ((u32 *)(at.to + y * at.pitch))[x] = o << 24 | c * 0x10101;
            }
        CALL(tex, 0x50, u32)(tex, 0);
    }
    if (pw != sw || ph != sh) {
        forget();
        pw = sw;
        ph = sh;
    }
    if (!was && !(was = record(d, tex, decl, sw, sh))) return 0;
    if (!ours && !(ours = record(d, tex, decl, sw, sh))) return 0;
    if (CALL(was, 0x10)(was) < 0) return 0; /* Capture: the game's values of all that */
    CALL(d, 0x98, u32, void **)(d, 0, &rt);
    if (rt != b) CALL(d, 0x94, u32, void *)(d, 0, b); /* GetRenderTarget, SetRenderTarget */
    CALL(ours, 0x14)(ours);                           /* Apply */
    float w = line_w, h = line_h, u = w / TW, v = h / TH,
          q[4][6] = {{-0.5f, -0.5f, 0, 1, 0, 0}, {w - 0.5f, -0.5f, 0, 1, u, 0}, {-0.5f, h - 0.5f, 0, 1, 0, v},
              {w - 0.5f, h - 0.5f, 0, 1, u, v}};
    ok = CALL(d, 0x14c, u32, u32, void *, u32)(d, 5, 2, q, 24) >= 0; /* DrawPrimitiveUP, a strip of two triangles */
    if (rt != b) CALL(d, 0x94, u32, void *)(d, 0, rt);
    if (rt) CALL(rt, 8)(rt);
    CALL(was, 0x14)(was);
    return ok;
}
static void rectangles(void *d, void *b) { /* the same without smooth edges, needs no state at all: ColorFill */
    for (int k = 0; k < 2; k++) {
        u8(*m)[TW] = k ? text : edge;
        for (int y = 0; y < line_h; y++)
            for (int x = 0; x < line_w; x++)
                if (m[y][x] > 127) {
                    int e = x, f = y + 1;
                    while (e < line_w && m[y][e] > 127) e++;
#define RUN(v)                                                                                                         \
    ({                                                                                                                 \
        int r_ = (x == 0 || m[v][x - 1] < 128) && (e >= line_w || m[v][e] < 128);                                      \
        for (int i_ = x; r_ && i_ < e; i_++) r_ = m[v][i_] > 127;                                                      \
        r_;                                                                                                            \
    })
                    if (!y || !RUN(y - 1)) {
                        while (f < line_h && RUN(f)) f++;
                        int r[4] = {x, y, e, f};
                        CALL(d, 0x8c, void *, int *, u32)(d, b, r, k ? 0xffffffff : 0xff000000);
                    }
                    x = e;
                }
    }
}
static void corner(void *d) {
    static int frames, shown = -1;
    static double from;
    double t = now();
    int fresh = 0;
    frames++;
    if (!from || level()) from = t, frames = 0; /* not while loading: hundreds a second */

    if (t - from >= 0.5) {
        int v = (int)(frames / (t - from) + 0.5);
        fresh = v != shown;
        shown = v;
        from = t;
        frames = 0;
    }
    void *b = 0;
    u32 desc[8];
    if (CALL(d, 0x48, u32, u32, u32, void **)(d, 0, 0, 0, &b) < 0 || !b) return; /* GetBackBuffer */
    if (CALL(b, 0x30, u32 *)(b, desc) >= 0 && desc[6] >= 320) {                  /* GetDesc: ..., width, height */
        int want = ((int)desc[7] + 36) / 72;
        if (want < 10) want = 10;
        if (want > ZMAX) want = ZMAX;
        if (want != z) {
            z = want;
            letters();
            fresh = 2;
        }
        if (fresh) write_line(shown < 0 ? 0 : shown, fresh > 1); /* 1: only the number, 2: everything */
        if (!refused && !overlay(d, b, fresh, desc[6], desc[7])) {
            forget();
            refused = 1;
        }
        if (refused) rectangles(d, b);
    }
    CALL(b, 8)(b);
}
static int nap_with = 1;
static void nap(double s) { /* comes back a little late */
    static void *fine;
    static int once;
    static int(API * set)(void *, s64 *, int, void *, void *, int), (API * until)(void *, u32),
        (API * delay)(int, s64 *);
    if (!once) {
        once = 1;
        int(API * finer)(u32) = sym("WINMM.dll", "timeBeginPeriod");
        if (finer) finer(1); /* or sleeping takes up to 16 ms */
        void *(API * make)(void *, void *, u32, u32) = sym("KERNEL32.dll", "CreateWaitableTimerExW");
        set = sym("KERNEL32.dll", "SetWaitableTimer");
        until = sym("KERNEL32.dll", "WaitForSingleObject");
        delay = sym("ntdll.dll", "NtDelayExecution");
        if (make && set && until && nap_with) fine = make(0, 0, 2, 0x1f0003);
    } /* 2: CREATE_WAITABLE_TIMER_HIGH_RESOLUTION (Windows 10 1803 and later; 0 before) */
    s64 n = -(int)(s * 1e7);
    if (fine && set(fine, &n, 0, 0, 0, 0))
        until(fine, 1000);
    else if (delay)
        delay(0, &n);
    else
        Sleep(1);
}
static void wait(int most) { /* sleeps nearly to the end and spins only for as long as sleeping lately came back late
                                (slack), so no processor core is kept busy for nothing */
    static double due, slack = 0.002;
    double p = 1.0 / most, t = now(), left;
    if (t - due > p || due - t > 2 * p) due = t; /* too late to catch up */
    while ((left = due - (t = now())) > 0) {
        double s = left - slack;
        if (s < 0.0002) { TIME(P_SPIN, __builtin_ia32_pause()) continue; }
        nap(s);
        double late = now() - t - s;
        if (late > slack)
            slack = late < 0.002 ? late : 0.002;
        else
            slack += (late - slack) * 0.02;
        if (slack < 0.0001) slack = 0.0001;
    }
    due += p;
    /* With a cap like 240, 120 or 30 the ticks always fall at the same place between two pictures, wherever that was at
     * first. The best place is just after a picture: that one then shows nearly all of the last tick, and the next one
     * begins to show the new tick at once. At the worst place everything is seen a whole picture later. So the pictures
     * (never the ticks) are moved there little by little. q: how far apart the places are that the ticks fall on */
    static double q;
    static int of;
    if (!fast || most < 20)
        return; /* at 15 every picture needs all of the 4 ticks it may have: a late one would lose time */
#ifdef TEST
    if (!phase_fix) return;
#endif
    if (of != most) {
        int a = of = most, b = 60;
        while (b) {
            int c = a % b;
            a = b;
            b = c;
        }
        q = a / (most * 60.0);
    }
    double x = (base - due) / q - 0.1;
    x -= (int)x;
    if (x > 0.5) x -= 1;
    if (x < -0.5) x += 1;
    due += x * q * 0.05;
}
/* The graphics card may be up to three pictures behind: Direct3D 9 lets the processor run ahead that far. When the card
 * sets the pace, whatever the player does is seen only after all of those: 30 ms later at 100 fps, 60 ms at 50. So no
 * picture is begun before the card has finished the one before the last. It always has one to go on with, so that costs
 * (nearly) no fps. If the card cannot tell, or never answers, it stays as shipped. */
static void *mark[2];
static u32 marks;
static int slow;
static void unmark(void) {
    for (int i = 0; i < 2; i++) {
        if (mark[i]) CALL(mark[i], 8)(mark[i]);
        mark[i] = 0;
    }
}
static void set_mark(void *d) { /* at the end of a picture */
    static void *of;
    if (of != d) {
        of = d;
        mark[0] = mark[1] = 0;
    }
    void **m = mark + (++marks & 1);
    if (slow > 20) return;
#ifdef TEST
    if (!ahead) return;
    if (ahead == 3) {
        slow = 99;
        return;
    } /* 3: as if the card refused the query */
#endif
    if (!*m && (CALL(d, 0x1d8, u32, void **)(d, 8, m) < 0 || !*m)) {
        *m = 0;
        slow++;
    }
    if (*m) CALL(*m, 0x18, u32)(*m, 1); /* CreateQuery: D3DQUERYTYPE_EVENT; Issue */
}
static void follow(
    void) { /* until the card has come to the mark of the picture before; held: that took a while (or nobody knows) */
    void *m = mark[~marks & 1];
    int r;
    double t = real();
    held = slow > 20;
    if (!m) return;
    while (((r = CALL(m, 0x1c, void *, u32, u32)(m, 0, 0, 1)) == 1
#ifdef TEST
               || (ahead == 4 && (r = 1)) /* 4: as if the card never answered */
#endif
               ) &&
           real() - t < 0.1) {
        held = 1;
        nap(0.0003);
    } /* GetData; 1: not yet */
    slow = r == 1 ? slow + 1 : 0;
    if (r < 0 || slow > 20) unmark(); /* device lost: made anew */
}
/* Photos (quests, album): SpriteGeo::captureImage (ViewerCommonLib 0x1cca0) ends the picture by endDraw, which SHOWS
 * it, and only then copies it out of the back buffer. After Present its contents are undefined (D3DSWAPEFFECT_DISCARD):
 * black or an older picture in real full screen on Windows, else ours with the corner line in it. Now it only ends the
 * scene there; the picture is shown when it is finished. (The Russian/Polish/Czech build copies before showing by
 * itself.) */
static void(__thiscall *run_photo)(void *, u8 *);
static int photo;
#ifdef TEST
static int photo_fix = 1, photo_wipe; /* MAD2PHOTO=0: as shipped. MAD2WIPE=1: the back buffer is painted pink after it
                                         was shown (what the debug version of Direct3D does for DISCARD) */
#endif
static void __fastcall take_photo(void *sprite, void *edx, u8 *ctx) {
    photo = 1;
    run_photo(sprite, ctx);
    photo = 0;
}
static int __fastcall finish(u8 *ctx, void *edx) {
    u8 *dev = P(ctx, 0x35a4);
    void *d = dev && !ctx[0x35ae] ? P(dev, 0xc) : 0; /* 0x35ae: device lost */
    if (photo) return d ? CALL(d, 0xa8)(d) : 0;      /* EndScene; captureImage begins the next scene itself */
#ifdef TEST
    if (d && lock_on) lock_pic(d);
    if (d) pace_drawn(d);
#endif
    if (d && hud) TIME(P_CORNER, corner(d)) if (d) set_mark(d);
    PACE(pace_given()) int r;
    TIME(P_SHOW, r = run_finish(ctx); PACE(pace_back()) follow())
#ifdef TEST
    if (d && photo_wipe) {
        void *s = 0;
        if (CALL(d, 0x48, u32, u32, u32, void **)(d, 0, 0, 0, &s) >= 0 && s)
            CALL(d, 0x8c, void *, void *, u32)(d, s, 0, 0xffff00ff), CALL(s, 8)(s);
    } /* GetBackBuffer, ColorFill, Release */
#endif
    int most = !level()   ? cap
               : clearing ? 0
               : cap > 0 && cap <= 60
                   ? 60
                   : 240; /* clearing a level away takes 12 pictures, however long they are (0.2 s at 60): no limit
                             there. After that the main loop looks once per picture whether the level is loaded */
#ifdef TEST
    if (level() && load_cap != 60) most = load_cap;
    if (lock_on) most = 0; /* its clock stands still in here */
#endif
    if (most > 0) TIME(P_WAIT, wait(most)) PACE(pace_next()) return r;
}
/* The screen effect (blur: many cutscenes, being put back after a fall) works on a copy of the picture, made anew in
 * every picture: igDxVisualContext::copyD3DSurfaces reads it back from the graphics card (waits until the card has
 * finished everything), into memory allocated just for that, and sends it up again: 3 of 3.5 ms a picture at 1280 x
 * 720, 7 of 7.5 at 1920 x 1080. Both ends are render targets of the same size and format on the card, so the card can
 * copy it by itself. Only for the whole picture; anything else, or if the card refuses, as shipped. (It gives both
 * surfaces back, like the original.) */
static int(__thiscall *run_copy)(u8 *, void *, void *, int, int, int, int, int, int);
static int __fastcall copy_screen(u8 *ctx, void *edx, void *from, void *to, int x, int y, int w, int h, int u, int v) {
    u32 a[8], b[8];
    u8 *dev = P(ctx, 0x35a4);
    void *d = dev ? P(dev, 0xc) : 0; /* a, b: format, type, usage, pool, samples, quality, width, height */
    if (d && from && to && from != to && !(x | y | u | v) && CALL(from, 0x30, u32 *)(from, a) >= 0 &&
        CALL(to, 0x30, u32 *)(to, b) >= 0 && a[0] == b[0] && a[2] == 1 && b[2] == 1 && !(a[3] | b[3] | a[4] | b[4]) &&
        a[6] == b[6] && a[7] == b[7] && w >= (int)a[6] && h >= (int)a[7]
#ifdef TEST
        && copy_fix
#endif
        && CALL(d, 0x88, void *, void *, void *, void *, u32)(d, from, 0, to, 0, 0) >= 0) {
        CALL(from, 8)(from);
        CALL(to, 8)(to);
        return 1;
    } /* StretchRect; Release */
    return run_copy(ctx, from, to, x, y, w, h, u, v);
}
/* Does the camera see a box (igSg 0x1a750; corners lo and hi, m = the way to the screen)? 0 no, 1 partly, 2 all of it,
 * 5 all of it within a frame somewhat larger than the picture (margin: 1 / its size). Asked for every node and part in
 * every pass, and as shipped all 8 corners are worked out, one number after the other: about a tenth of the time of a
 * picture. Here: the middle of the box and how far it reaches past each edge (a: -w < x, y, z, b: x, y, z < w), four at
 * a time, all of it doubled. err is more than both ways of rounding together can be off: only what is certain is
 * answered here, for anything nearer to an edge (or no number at all) the original is asked (-1). So the answers are
 * always the original's. */
#include <emmintrin.h>
static const float *margin;
static void *run_box;
static inline int edges(const __m128 *h, __m128 mid, __m128 err) {
    const __m128 sign = _mm_set1_ps(-0.0f), not_w = _mm_setr_ps(-0.0f, -0.0f, -0.0f, 0);
    __m128 a = _mm_setzero_ps(), b = a, w, p, q, most, least, less = _mm_xor_ps(err, sign);
    for (int i = 0; i < 3; i++) {
        w = _mm_shuffle_ps(h[i], h[i], 0xff);
        a += _mm_andnot_ps(sign, w + h[i]);
        b += _mm_andnot_ps(sign, w + _mm_xor_ps(h[i], not_w));
    }
    w = _mm_shuffle_ps(mid, mid, 0xff);
    p = w + mid;
    q = w + _mm_xor_ps(mid, not_w);
    most = _mm_min_ps(p + a, q + b);
    least = _mm_min_ps(p - a, q - b);
    if (_mm_movemask_ps(_mm_cmplt_ps(most, less))) return 0;
    if (_mm_movemask_ps(_mm_cmpgt_ps(least, err)) == 15) return 2;
    return _mm_movemask_ps(_mm_cmpgt_ps(most, err)) == 15 && _mm_movemask_ps(_mm_cmplt_ps(least, less)) ? 1 : -1;
}
static int __cdecl box(const float *m, const float *lo, const float *hi) {
    const __m128 sign = _mm_set1_ps(-0.0f);
    __m128 h[3], mid = _mm_loadu_ps(m + 12) * 2, all = _mm_andnot_ps(sign, mid);
    for (int i = 0; i < 3; i++) {
        __m128 row = _mm_loadu_ps(m + 4 * i), t = row * _mm_set1_ps(lo[i] + lo[i]);
        h[i] = row * _mm_set1_ps(hi[i] - lo[i]);
        mid += t + h[i];
        all += _mm_andnot_ps(sign, t) + _mm_andnot_ps(sign, h[i]);
    }
    __m128 err = (all + _mm_shuffle_ps(all, all, 0xff)) * _mm_set1_ps(2e-6f) + _mm_set1_ps(1e-30f),
           s = _mm_setr_ps(*margin, *margin, *margin, 1);
    int in = edges(h, mid, err);
    if (in != 1) return in;
    for (int i = 0; i < 3; i++) h[i] *= s;
    in = edges(h, mid * s, err);
    return in == 2 ? 5 : in < 0 ? in : 1;
}
static __attribute__((naked)) void box_in(void) { /* m in esi, lo in edi, hi on the stack (stays there), the answer in
                                                     eax; nothing else of the caller's changes, as with the original */
    __asm__(
        "push 4(%%esp)\n push %%edi\n push %%esi\n call %P0\n add $12, %%esp\n test %%eax, %%eax\n js 1f\n ret\n 1: jmp *%1"
        :
        : "i"(box), "m"(run_box));
}
#ifdef TEST
/* MAD2BONES=0: the bones' palette as shipped. MAD2BOX=0: the box test as shipped; 2: every question goes to both;
 * NAME.bin.box: how many, the answers, how many differ, settings of the FPU and of SSE seen */
static u32 box_n, box_bad, box_odd, box_is[6], box_cw, box_mx;
static u8 *box_first;
static int box_old(const float *m, const float *lo, const float *hi) {
    int r;
    const void *h = hi, *f = run_box;
    __asm__ volatile("push %1\n call *%2\n add $4, %%esp"
        : "=a"(r), "+c"(h), "+d"(f)
        : "S"(m), "D"(lo)
        : "memory", "cc", "xmm0");
    return r;
}
static void box_say(const char *what) {
    static void *h;
    char f[300], *c = f;
    u32 w;
    if (!h) {
        if (!GetEnvironmentVariableA("MAD2LOG", f, 290)) return;
        int l = 0;
        while (f[l]) l++;
        memcpy(f + l, ".box", 5);
        h = CreateFileA(f, 0x40000000, 3, 0, 2, 0, 0);
    }
    while (*what) *c++ = *what++;
    u32 v[] = {box_n, box_bad, box_odd, box_is[0], box_is[1], box_is[2], box_is[5], *(u32 *)margin, box_cw, box_mx};
    static const char *const N[] = {" asked ", " DIFFERENT ", " left to the original ",
        " answers 0: ", " 1: ", " 2: ", " 5: ", " outer (bits) ", " fpu ", " sse "};
    for (int i = 0; i < 10; i++) {
        const char *s = N[i];
        while (*s) *c++ = *s++;
        char d[12];
        int k = 0;
        u32 x = v[i];
        do d[k++] = "0123456789abcdef"[x % (i > 6 ? 16 : 10)], x /= i > 6 ? 16 : 10;
        while (x);
        while (k) *c++ = d[--k];
    }
    *c++ = '\n';
    WriteFile(h, f, c - f, &w, 0);
}
static int __cdecl box_both(const float *m, const float *lo, const float *hi) {
    int a = box(m, lo, hi), b = box_old(m, lo, hi);
    u16 cw;
    u32 mx = _mm_getcsr() & 0xffc0;
    __asm__("fnstcw %0" : "=m"(cw));
    box_cw |= cw;
    box_mx |= mx;
    box_n++;
    if (a < 0)
        box_odd++;
    else if (a != b)
        box_bad++;
    if (b < 6) box_is[b]++;
    if (!(box_n & 0x3ffff)) box_say("game:");
    return b;
}
static __attribute__((naked)) void box_in_both(void) {
    __asm__("push 4(%%esp)\n push %%edi\n push %%esi\n call %P0\n add $12, %%esp\n ret" : : "i"(box_both));
}
#endif
/* For every single draw call the game looks its names up by their text ("..." -> the one copy of that text in igCore's
 * pool): a lock of the system, i.e. two calls into the kernel, a hash, a comparison: 7-11 % of the time to draw a
 * picture. The answer is always the same, so while drawing the main thread remembers it by the place of the text. Each
 * entry holds a reference, so its text stays; compared again every time. */
static const char *(__thiscall *run_word)(void *, const char *);
static struct {
    void *pool;
    const char *ask, *is;
} words[256];
static const char *__fastcall word_of(void *pool, void *edx, const char *s) {
    if (!drawing || !s || GetCurrentThreadId() != main_thread) return run_word(pool, s);
    u32 k = ((u32)s >> 2 ^ (u32)s >> 10) & 255;
    const char *r = words[k].is;
    if (r && words[k].ask == s && words[k].pool == pool) {
        u32 i = 0;
        while (s[i] == r[i] && s[i]) i++;
        if (s[i] == r[i]) {
            __sync_fetch_and_add((int *)(r - 8), 1);
            return r;
        }
    } /* -8: the count of references */
    const char *q = run_word(pool, s);
    if (q && !r) {
        __sync_fetch_and_add((int *)(q - 8), 1);
        words[k].pool = pool;
        words[k].ask = s;
        words[k].is = q;
    }
    return q;
}
/* Every new start of the graphics device (another resolution, device lost). In a window the game asks for a picture of
 * 0 x 0, "as large as the window is": some Direct3D 9 wrappers refuse that, and the window may have another size for a
 * moment. So it names the chosen size. And when it is refused, the game draws on with textures it has already thrown
 * away and crashes: now that counts as "device lost" (+0x35ae), for which the game tries again five times a second and
 * draws nothing until then. */
static int wide, high;
static int(__thiscall *run_restart)(u8 *), (__thiscall * run_fit)(u8 *);
static int __fastcall restart(u8 *ctx, void *edx) {
    u8 *dev = P(ctx, 0x35a4);
    if (windowed && wide && *(int *)(dev + 0x38)) {
        *(int *)(dev + 0x18) = wide;
        *(int *)(dev + 0x1c) = high;
    }
    if (run_fit && !*(int *)(dev + 0x38)) { /* full screen: the size asked for last, also if that was while the device
                                               was lost (the menu's "Revert in 14 seconds") */
        u8 *all = P(ctx, 0x35bc);
        u32 i = *(u32 *)(ctx + 0x35dc) & 0xffff;
        int *to = (int *)(P(all, 0x14) + i * 0x160);
        if (i < *(u32 *)(all + 0xc) && to[1] > 0 && to[2] > 0) {
            *(int *)(dev + 0x18) = to[1];
            *(int *)(dev + 0x1c) = to[2];
        }
    }
    rate(dev);
    int r = run_restart(ctx) & 255;
    if (!r && !*(int *)(dev + 0x38) && *(int *)(dev + 0x48)) {
        *(int *)(dev + 0x48) = 0;
        r = run_restart(ctx) & 255;
    } /* full screen refused: once more, and the driver picks the rate. For the menu goes on at once with buffers
that are gone until a reset works: crash (igGfx 0x129ae) */
    if (!r) ctx[0x35ae] = 1;
    return r;
}
/* updateMatrixPalette (igGfx 0x5ced0) inverts every bone of a figure again for each part of it that is drawn: 3 to 7 %
 * of the time of a picture. Only blending on the processor reads the result (blendVertexArray; softwareBlending in
 * alchemy.xml, "false" as shipped, kept at +0x68). Without it only the count goes on. */
static void(__thiscall *run_bones)(u8 *, int);
static void __fastcall bones(u8 *ctx, void *edx, int own) {
    if (ctx[0x68])
        run_bones(ctx, own);
    else
        ++*(u32 *)(ctx + 0x70);
}
static void picture(void) {
#ifdef TEST
    if (name_fix)
#endif
        run_word = hook(sym("igCore.dll", "?setString@igInternalStringPool@Core@Gap@@QAEPBDPBD@Z"),
            "\x8b\x54\x24\x04\x33\xc0", 6, (void *)word_of);
    run_copy =
        hook(sym("igGfx.dll", "?copyD3DSurfaces@igDxVisualContext@Gfx@Gap@@IAE_NPAUIDirect3DSurface9@@0HHHHHH@Z"),
            "\x83\xec\x60\x8b\x44\x24\x64", 7, (void *)copy_screen);
    u8 *b = sym("igSg.dll",
        "?testBox@igFrustCullTraversal@Sg@Gap@@SA?AW4IG_MATH_CONTAINMENT_RESULTS@Math@3@AAVigVec3f@53@0AAVigMatrix44f@53@@Z"); /* it calls the one meant */
#ifdef TEST
    if (!box_fix) b = 0;
#define box_in (box_fix > 1 ? box_in_both : box_in)
#endif
    if (b && b[15] == 0xe8 && (b += 20 + *(int *)(b + 16), *(u16 *)(b + 0xa9d) == 0x5d9)) {
        margin = *(float **)(b + 0xa9f);
        run_box = hook(b, "\x55\x8b\xec\x83\xe4\xf0", 6, (void *)box_in);
    }
    u8 *q = sym("igGfx.dll", "?resetDevice@igDxVisualContext@Gfx@Gap@@QAE_NXZ");
    if (q && *(u32 *)q == 0xe8f18b56 && (run_restart = hook(q, (char *)q, 8, (void *)restart)))
        *(u32 *)((u8 *)run_restart + 4) += (u32)q - (u32)run_restart; /* the moved part ends with a relative call */
    u8 *e = sym("igGfx.dll", "?endDraw@igDxVisualContext@Gfx@Gap@@UAEXXZ"),
       *p = sym("igGfx.dll", "?setDeviceParameters@igDxDevice@Gfx@Gap@@QAE_NAAUigRenderDestinationFormat@23@@Z");
    u8 *v = sym("igGfx.dll", "?releaseVolatileResources@igDxVisualContext@Gfx@Gap@@IAEXXZ");
    if (!v || !(run_release = hook(v, "\x83\xec\x28\x53\x55\x56\x8b\xe9", 8, (void *)release))) refused = 1, slow = 99;
    list = sym("igGfx.dll", "?enumDisplayModes@igDxDevice@Gfx@Gap@@IAEXW4_D3DFORMAT@@@Z");
    if (p) run_setup = hook(p, "\x83\xec\x14\x53\x55\x56\x57", 7, (void *)setup);
    if (e && *(u32 *)(e + 9) == 0x35ae) run_finish = hook(e, "\x51\x53\x56\x8b\xf1\x33\xdb", 7, (void *)finish);
#ifdef TEST
    if (photo_fix)
#endif
        if (run_finish)
            run_photo = hook(
                sym("ViewerCommonLib.dll", "?captureImage@SpriteGeo@ViewerCommon@Gap@@QAEXPAVigVisualContext@Gfx@3@@Z"),
                "\x83\xec\x40\x53\x55\x56", 6, (void *)take_photo);
#ifdef TEST
    if (bones_fix)
#endif
        run_bones = hook(sym("igGfx.dll", "?updateMatrixPalette@igDxVisualContext@Gfx@Gap@@IAEX_N@Z"),
            "\x83\xec\x0c\x56\x8b\xf1", 6, (void *)bones);
}
/* Windowed=1: the game in a window as large as the resolution chosen in its options. The game itself can do that only
 * at 640x480 (alchemy.xml, Aspyr/@window) and with that menu dead. mode(): igWin32Window::setVideoMode, called at the
 * start and by the options menu: a window in the middle of the screen, without a frame if it is as large as the screen.
 * setup(): igDxDevice::setDeviceParameters. In a window the game never asks for the list of resolutions, which the menu
 * needs: done here once. screen(): the menu takes the screen's size as the resolution in use and for 4:3 or 16:9; it
 * gets the window's. event(): the window's messages. The frame (none, or one of fixed size) is set when the window is
 * made; a minimized window keeps its picture size (0 x 0 otherwise). client(), event(): some window managers and Wine
 * versions (GE-Proton 10) give the window another size a moment later, and the game laid its menus out for that one:
 * cut off. So it is always told the chosen size (GetClientRect in igDisplay, WM_SIZE). watch() sets the window right
 * again; if that does not help, the picture is only stretched. It also sends WM_SIZE once more: the first one lays the
 * menus out with the shape of the size before (full screen gets a second message by itself). hold(): while the game
 * hides the mouse pointer (playing, not in menus), it stays inside the window, or a click could land beside it. Full
 * screen does that by itself. */
static int bare, small;
static u8 *game_win;
static int(__thiscall *run_mode)(u8 *, int, int, int, int);
static int(API *run_event)(void *, u32, u32, u32);
static int(API *metrics)(int), (API * style)(void *, int, u32), (API * place)(void *, void *, int, int, int, int, u32),
    (API * post)(void *, u32, u32, u32);
static int left, top, tries, told;
static double look, mode_at;
static int(API *inner)(void *, int *), (API * outer)(void *, int *);
static int(API *run_screen)(const char *, u32, u8 *);
static int API screen(const char *dev, u32 n, u8 *m) {
    int r = run_screen(dev, n, m);
    if (n == 0xffffffffu && wide) {
        *(int *)(m + 0x6c) = wide;
        *(int *)(m + 0x70) = high;
    }
    return r;
}
static void menu(const char *name, u32 at) { /* "not full screen: nothing to choose" -> choose */
    u8 *f = sym("ScriptInfoLib.dll", name);
    u32 old;
    if (!f || f[at] != 0x75 || (*(u32 *)(f + at - 7) != 0x98 && *(u32 *)(f + at - 6) != 0x98)) return;
    if (f[0x28] == 0xff && f[0x29] == 0x15) {
        void **p = *(void ***)(f + 0x2a);
        if (VirtualProtect(p, 4, 0x40, &old)) {
            run_screen = *p;
            *p = (void *)screen;
            VirtualProtect(p, 4, old, &old);
        }
    } /* EnumDisplaySettingsA */
    if (VirtualProtect(f + at, 1, 0x40, &old)) {
        f[at] = 0xeb;
        VirtualProtect(f + at, 1, old, &old);
        FlushInstructionCache(GetCurrentProcess(), f + at, 1);
    }
}
static int __fastcall mode(u8 *win, void *edx, int full, int w, int h, int bits) {
    game_win = win;
    static int done;
    if (!done && run_setup) {
        done = 1;
        menu("?changeVideoSettings@System@TFBScriptInfo@Gap@@CAXXZ", 0x3f);
        menu("?setVideoSettings@System@TFBScriptInfo@Gap@@CAXXZ", 0xae);
    }
    if (w > 0 && h > w) {
        int t = w;
        w = h;
        h = t;
    } /* very first start: the game saves the screen's size the wrong way round (Mad2.exe 0x402799: 1080 x 1920); its
         list has no upright sizes */
    if (w > 0 && h > 0) {
        wide = w;
        high = h;
        int x = metrics(0), y = metrics(1);
        void *wnd = P(win, 0x4c);
        bare = w >= x || h >= y;
        if (wnd) {
            style(wnd, -16, bare ? 0x96000000 : 0x16ca0000);
            place(wnd, 0, 0, 0, 0, 0, 0x37);
        }
        x = (x - w) / 2;
        y = (y - h) / 2 - (bare ? 0 : 15);
        *(int *)(win + 0x30) = left = x > 0 ? x : 0;
        *(int *)(win + 0x34) = top = y > 0 ? y : 0;
    }
    told = 0;
    tries = 20;
    look = 0;
    mode_at = now();
    return run_mode(win, 0, w, h, bits);
}
static int API event(void *wnd, u32 msg, u32 w, u32 l) {
    if (msg == 0x81) style(wnd, -16, bare ? 0x86000000 : 0x06ca0000);
    if (msg == 5) {
        if ((small = w == 1)) return 0;
        if (wide) l = wide | high << 16;
    }
    return run_event(wnd, msg, w, l);
}
static void *(API *front)(void);
static int(API *pointer)(int *);
static void(__thiscall *keep_in)(u8 *, int);
static void watch(void *wnd, double t) { /* ten times a second */
    int c[4], o[4];
    if (small || !wide || t < look) return;
    look = t + 0.1;
    if (!told) {
        told = 1;
        post(wnd, 5, 0, wide | high << 16);
    }
    if (!inner(wnd, c) || !outer(wnd, o) || c[2] <= 0 || c[3] <= 0) return;
    if (c[2] == wide && c[3] == high)
        tries = 20;
    else if (tries > 0) {
        tries--;
        place(wnd, 0, left, top, o[2] - o[0] - c[2] + wide, o[3] - o[1] - c[3] + high, t < mode_at + 3 ? 0x14 : 0x16);
    }
}
static int API client(void *wnd, int *r) {
    int ok = inner(wnd, r);
    if (ok && wide && !small && game_win && wnd == P(game_win, 0x4c)) {
        r[2] = wide;
        r[3] = high;
    }
    return ok;
}
static void hold(double t) { /* 60 times a second is enough */
    static double next;
    if (t < next) return;
    next = t + TICK;
    static int held;
    int c[5] = {20};
    void *wnd = game_win && front && pointer && keep_in ? P(game_win, 0x4c) : 0;
    if (wnd) watch(wnd, t);
    int want = wnd && !small && front() == wnd && pointer(c) && !(c[1] & 1);
    if (want != held && wnd) {
        held = want;
        keep_in(game_win, want);
    }
}
/* Real full screen (Windowed=0), for coming back by Alt+Tab on Windows. At WM_SIZE the game gives the picture the
 * window's size and sets the graphics device up anew, in the middle of the message. In full screen
 * igWin32Window::setVideoMode has done all of that, so here it can only go wrong: at 125 or 150 % scaling Windows names
 * another size than the screen's. The picture then ends up small in a corner, or, if the device works again before the
 * message comes, that size is refused and the game crashes on its buffers, gone by then. So in full screen only the
 * mouse is kept in the window, as there; and real pixels as in window(), for the menu and the mouse. */
static void(__thiscall *mouse_in)(u8 *);
static int __fastcall fit(u8 *win, void *edx) {
    if (!win[0x46]) return run_fit(win);
    if (win[0x58]) mouse_in(win);
    return 1;
} /* igWin32Window::setRenderDestinationSize; +0x46: full screen, +0x58: the mouse is kept in */
static void screen_only(void) {
    int(API * aware)(void) = sym("USER32.dll", "SetProcessDPIAware");
    mouse_in = sym("igDisplay.dll", "?setClipCursorRect@igWin32Window@Display@Gap@@AAEXXZ");
    if (mouse_in &&
        (run_fit = hook(sym("igDisplay.dll", "?setRenderDestinationSize@igWin32Window@Display@Gap@@IAE_NXZ"),
             "\x83\xec\x10\x53\x56\x57\x8b\xf1", 8, (void *)fit)) &&
        aware)
        aware();
}
static void window(void) {
    u8 *m = sym("igDisplay.dll", "?setVideoMode@igWin32Window@Display@Gap@@UAE_N_NHHH@Z"),
       *e = sym("igDisplay.dll", "?dispatchEvent@igWin32Window@Display@Gap@@SGJPAUHWND__@@IIJ@Z");
    metrics = sym("USER32.dll", "GetSystemMetrics");
    style = sym("USER32.dll", "SetWindowLongA");
    place = sym("USER32.dll", "SetWindowPos");
    if (!m || !e || !metrics || !style || !place || *(u32 *)e != 0x5608ec83 || *(unsigned short *)(e + 4) != 0x358b ||
        *(u32 *)(m + 4) != 0x24245c8a)
        return;
    int(API * aware)(void) = sym("USER32.dll", "SetProcessDPIAware");
    if (aware) aware(); /* scaling of 125, 150 % ...: real pixels, or Windows enlarges the window beyond the screen */
    post = sym("USER32.dll", "PostMessageA");
    outer = sym("USER32.dll", "GetWindowRect");
    u8 *g = sym("igDisplay.dll", "?setRenderDestinationSize@igWin32Window@Display@Gap@@IAE_NXZ");
    u32 old;
    if (!post || !outer || !g || g[0x11] != 0xff || g[0x12] != 0x15) return;
    void **slot = *(void ***)(g + 0x13); /* its call of GetClientRect */
    front = sym("USER32.dll", "GetForegroundWindow");
    pointer = sym("USER32.dll", "GetCursorInfo");
    keep_in = sym("igDisplay.dll", "?setClipCursorState@igWin32Window@Display@Gap@@QAEX_N@Z");
    if ((run_mode = hook(m, "\x83\xec\x1c\x53\x8a\x5c\x24\x24", 8, (void *)mode))) {
        run_event = hook(e, (char *)e, 10, (void *)event);
        inner = *slot;
        if (VirtualProtect(slot, 4, 0x40, &old)) {
            *slot = (void *)client;
            VirtualProtect(slot, 4, old, &old);
        }
    }
}
/* mad2patch.ini next to the DLL. Not by GetPrivateProfileInt, because people write it by hand: Notepad may put an
 * invisible mark at the front, which hides a first line "[mad2patch]", or they leave that line out; Windows hides that
 * the file is called mad2patch.ini.txt; "Boost=on" would count as 0; and the folder may have a name in letters the
 * system's language does not have. Without one, mad2patch.ini is made with the defaults (its text: mad2patch.ini beside
 * this source). mad2patch.ini.txt counts first: that one somebody wrote. In a folder that cannot be written: no file,
 * the defaults. */
static const char *value(
    const char *t, const char *name) { /* what comes after "name =" in the first line with it, wherever that is */
    for (int start = 1; *t; start = *t == '\n' || *t == '\r', t++) {
        if (!start) continue;
        const char *p = t, *n = name;
        while (*p == ' ' || *p == '\t' || (u8)*p >= 0x80) p++;
        while (*n && (*p | 32) == (*n | 32)) p++, n++;
        while (*p == ' ' || *p == '\t') p++;
        if (*n || *p++ != '=') continue;
        while (*p == ' ' || *p == '\t') p++;
        return p;
    }
    return 0;
}
static void setting(const char *t, const char *name, int *to) { /* a number, or on, off */
    const char *p = value(t, name);
    int v = 0, minus = p && *p == '-';
    if (!p) return;
    if (minus) p++;
    if ((*p | 32) == 'o') {
        *to = (p[1] | 32) == 'n';
        return;
    }
    if (*p < '0' || *p > '9') return;
    while (*p >= '0' && *p <= '9' && v < 100000) v = v * 10 + *p++ - '0';
    *to = minus ? -v : v;
}
static u16 note_path[600];
static double began;
static char *settings(void *self) { /* the text of the file */
    static char t[4001];
    u16 *path = note_path;
    static const char *const N[] = {"mad2patch.ini.txt", "mad2patch.ini"};
    u32 k = GetModuleFileNameW(self, path, 560), n = 0;
    int none = 1;
    u32(API * error)(void) = sym("KERNEL32.dll", "GetLastError");
    void *f;
    while (k && path[k - 1] != '\\') k--;
    for (int i = 0; k && !n && i < 2; i++) {
        for (int j = 0; j < 18; j++)
            if (!(path[k + j] = N[i][j])) break;
        f = CreateFileW(path, 0x80000000, 7, 0, 3, 0, 0);
        if (f == (void *)-1) {
            if (!error || error() != 2) none = 0;
            continue;
        }
        none = 0;
        ReadFile(f, t, 4000, &n, 0);
        CloseHandle(f);
        if (n > 1 && (u8)t[0] == 0xff && (u8)t[1] == 0xfe) {
            n = n / 2 - 1;
            for (u32 j = 0; j < n; j++) t[j] = t[2 * j + 2];
        }
        t[n] = 0; /* Notepad's "Unicode": two bytes a letter */
    }
    static const char ini[] =
#include "ini.h"
        ;
    if (k && none && (f = CreateFileW(path, 0x40000000, 1, 0, 1, 0x80, 0)) != (void *)-1)
        WriteFile(f, ini, sizeof ini - 1, &n, 0),
            CloseHandle(f); /* neither is there: mad2patch.ini with the defaults. 1: only if new, never over another */
    for (int j = 0; k && j < 20; j++) path[k + j] = "mad2patch_crash.txt"[j];
    return t;
}
#define SMALL static __attribute__((noinline, minsize))
/* Language. The game takes it from the registry (HKCU, then HKLM, Software\Activision\Madagascar 2, Language), one
 * value for all copies on the PC, and loads LANGUAGE.pak out of every level file without looking whether it is there.
 * After the Russian version was installed, the normal one had no text, its next loading never ended, and closing it
 * crashed (igCore 0x5c280, from Mad2.exe 0x4036a2); other mixtures crash at the start. Now a language this copy does
 * not have is never asked for: first comes Language= in mad2patch.ini (each copy has its own; en by default), then, if
 * that is empty or not in this copy, the registry, then English, then whatever there is. The registry stays as it is.
 */
static const char *const LANGS[] = {"en", "english", "fr", "french", "it", "italian", "de", "german", "es", "spanish",
    "nl", "dutch", "sv", "swedish", "pl", "polish", "ru", "russian", "cs", "czech"};
static int ini_lang;
static u16 *(*run_language)(u16 *, u32);
SMALL int which(const char *s) { /* "de", "German", "GERMAN.pak": 3 */
    for (int i = 0; s && i < 20; i++) {
        const char *a = s, *b = LANGS[i];
        while (*b && (*a | 32) == *b) a++, b++;
        if (!*b && !((*a | 32) >= 'a' && (*a | 32) <= 'z')) return i / 2;
    }
    return -1;
}
SMALL u32 languages(void) { /* those in global.bld (the level files have the same): a list of names, place and size at
                               +0x18 and +0x1c, first the offsets */
    static const char G[] = "Content\\Streams\\win\\global.bld";
    u16 path[600];
    u32 h[12], t[513], n = 0, have = 0, k = GetModuleFileNameW(0, path, 560);
    while (k && path[k - 1] != '\\') k--;
    for (int i = 0; i < (int)sizeof G; i++) path[k + i] = G[i];
    void *f = CreateFileW(path, 0x80000000, 7, 0, 3, 0, 0);
    if (f == (void *)-1) return 0;
    if (ReadFile(f, h, 48, &n, 0) && n == 48 && h[0] == 0x1a414749 && h[3] <= 64) {
        u32 at[5] = {0, 0, h[6], 0, 0}, size = h[7] < 2048 ? h[7] : 2048;
        if (ReadFile(f, t, size, &n, at) && n == size) {
            ((char *)t)[n] = 0;
            for (u32 i = 0; i < h[3] && 4 * i + 4 <= n; i++) {
                int l = t[i] < n ? which((char *)t + t[i]) : -1;
                if (l >= 0) have |= 1u << l;
            }
        }
    }
    CloseHandle(f);
    return have;
}
static u16 *language(u16 *to, u32 n) { /* Aspyr::Win::GetLanguage of AWL.dll: everybody asks here */
    static int pick = -2;
    u16 *r = run_language(to, n);
    if (n < 3) return r;
    if (pick == -2) {
        u32 have = languages();
        char c[3] = {(char)to[0], (char)to[1], to[1] ? (char)to[2] : 0};
        int set = which(c);
        pick = -1;
        if (ini_lang >= 0 && have >> ini_lang & 1)
            pick = ini_lang;
        else if (have && !(set >= 0 && have >> set & 1))
            for (pick = 0; !(have >> pick & 1);) pick++;
    }
    if (pick >= 0)
        for (int i = 0; i < 3; i++) to[i] = LANGS[2 * pick][i];
    return r;
}
/* No sound device (headphones pulled out, a monitor with speakers switched off), or one that refuses the number of
 * speakers: FMOD does not start, the game never looks whether it did and crashes with the first step (igAudio 0x2273).
 * Now it is started once more in stereo, and then without output: all goes on as usual, only silent. */
static void *(__thiscall *run_audio)(u8 *, u32 *);
static int mute_fix = 1;
static void *__fastcall audio(
    u8 *c, void *edx, u32 *result) { /* igWin32AudioContext::init: +0x24 the event system, +0x28 the system, +0x2c
                                        channels, +0x41 right handed, +0x44 extra */
    u8 *f = sym("igAudio.dll", "?init@igWin32AudioContext@Audio@Gap@@MAE?AVigResult@3@XZ");
    void *r = run_audio(c, result), *events = P(c, 0x24), *system = P(c, 0x28);
    u32 good = **(u32 **)(f + 0x49); /* mov eax, offset of "success" */
    int(API * output)(
        void *, int) = sym("fmod.dll", "?setOutput@System@FMOD@@QAG?AW4FMOD_RESULT@@W4FMOD_OUTPUTTYPE@@@Z"),
                (API * speakers)(void *, int) =
                    sym("fmod.dll", "?setSpeakerMode@System@FMOD@@QAG?AW4FMOD_RESULT@@W4FMOD_SPEAKERMODE@@@Z");
    for (int i = 0; i < 2 && *result != good && mute_fix && events && system && output && speakers; i++) {
        speakers(system, 2);
        output(system, i ? 2 : 6); /* stereo; DirectSound, as in the game, then "no sound" */
        if (!(**(int(API ***)(void *, int, u32, void *, u32))events)(
                events, *(int *)(c + 0x2c), c[0x41] ? 2 : 0xb0000, P(c, 0x44), 0))
            *result = good;
    }
    return r;
}
/* Pads: in every step the game asks Windows for all four Xbox pads (igXenonController::getEvents), whether they are
 * there or not. For a place without one that can take milliseconds (Microsoft: do not ask in every frame, only every
 * few seconds), so whoever plays without a pad had a late picture 60 times a second. Now a place found empty is asked
 * again 2 s later, one that has lost its pad after 1/4 s. */
static u32(API *run_pad)(u32, void *);
static int pad_fix = 1;
static u32 API pad_ask(u32 i, void *to) {
    static double again[4];
    static u8 had[4];
    double t = now();
    if (i < 4 && pad_fix && t < again[i]) return 1167; /* ERROR_DEVICE_NOT_CONNECTED */
    u32 r = run_pad(i, to);
    if (i < 4) {
        if (!r) had[i] = 1;
        again[i] = r == 1167 ? t + (had[i] ? 0.25 : 2 + i * 0.1) : 0;
    }
    return r;
}
static void empty_pads(void) { /* igDisplay's import of XInputGetState, found through a function that calls it */
    u8 *g = sym("igDisplay.dll", "?getConnectionState@igXenonController@Display@Gap@@UBE_NXZ"), *j;
    u32 old;
    if (!g || g[0xe] != 0xe8) return;
    j = g + 0x13 + *(int *)(g + 0xf);
    if (j[0] != 0xff || j[1] != 0x25) return;
    void **at = *(void ***)(j + 2);
    if (!VirtualProtect(at, 4, 4, &old)) return;
    run_pad = *at;
    *at = (void *)pad_ask;
    VirtualProtect(at, 4, old, &old);
}
/* If the game crashes all the same, mad2patch_crash.txt next to this DLL says when and where (DLLs and places in them),
 * so that it can be found and put right. Nothing else is different: Windows' own message comes as before. */
static u32(API *note_next)(void *);
static u8 *own;
SMALL char *say(char *o, const char *s) {
    while (*s) *o++ = *s++;
    return o;
}
SMALL char *say_hex(char *o, u32 v, int n) {
    while (n--) *o++ = "0123456789abcdef"[v >> 4 * n & 15];
    return o;
}
SMALL char *say_num(char *o, u32 v, int n) {
    char b[12];
    int i = 0;
    do b[i++] = '0' + v % 10, v /= 10;
    while (v || i < n);
    while (i) *o++ = b[--i];
    return o;
}
SMALL char *say_place(
    char *o, u32 a, int call) { /* " fmod.dll+04e337"; the name from the DLL's own table: asks Windows for nothing that
                                   another thread may hold. call: only what looks like a return address */
    u32 q[7];
    int code = a > 0x10000 && VirtualQuery(a, q, 28) && q[4] == 0x1000 && (q[5] & 0xf0) && !(q[5] & 0x100) &&
               q[6] == 0x1000000;
    u8 *c = (u8 *)a, *m;
    if (call && (!code || a - 7 < q[0] ||
                    !(c[-5] == 0xe8 || (c[-6] == 0xff && c[-5] == 0x15) || (c[-2] == 0xff && (c[-1] & 0x38) == 0x10) ||
                        (c[-3] == 0xff && (c[-2] & 0x38) == 0x10))))
        return o;
    *o++ = ' ';
    if (!code) return say_hex(o, a, 8);
    m = (u8 *)q[1];
    u32 x = *(u32 *)(m + *(u32 *)(m + 60) + 0x78);
    o = say(o, x ? (char *)m + *(u32 *)(m + x + 12) : m == own ? "mad2patch.dll" : "Mad2.exe");
    *o++ = '+';
    return say_hex(o, a - q[1], 6);
}
SMALL u32 API note(u32 **e) {
    static int done;
    static char t[3000];
    static const char *const R[] = {" edi ", " esi ", " ebx ", " edx ", " ecx ", " eax ", " ebp ", 0, 0, 0, " esp "};
    u32 *x = e[0], *c = e[1], q[7], w;
    u16 d[8];
    char *o = t;
    void *f;
    if (done++) goto next;
    void(API * clock)(u16 *) = sym("KERNEL32.dll", "GetLocalTime");
    if (clock)
        clock(d), o = say_num(o, d[0], 4), *o++ = '-', o = say_num(o, d[1], 2), *o++ = '-', o = say_num(o, d[3], 2),
                  *o++ = ' ', o = say_num(o, d[4], 2), *o++ = ':', o = say_num(o, d[5], 2);
    o = say(o, "  Madagascar 2 crashed ");
    o = say_num(o, real() - began, 1);
    o = say(o, " s after the start. Level: ");
    o = say(o, note_level);
    o = say(o, "  Build of mad2patch.dll: ");
    o = say_hex(o, *(u32 *)(own + *(u32 *)(own + 60) + 8), 8);
    o = say(o, "\r\n");
    o = say_hex(o, x[0], 8);
    o = say(o, " at");
    o = say_place(o, x[3], 0);
    if (x[0] == 0xc0000005) {
        o = say(o, x[5] ? ", writing to " : ", reading ");
        o = say_hex(o, x[6], 8);
    }
    o = say(o, GetCurrentThreadId() == main_thread ? ", main thread" : ", another thread");
    o = say(o, "\r\n");
    for (int i = 0; i < 11; i++)
        if (R[i]) o = say(o, R[i]), o = say_hex(o, c[39 + i], 8);
    o = say(o, "\r\n");
    if (VirtualQuery(c[49], q, 28) && q[4] == 0x1000)
        for (u32 *sp = (u32 *)c[49], n = (q[0] + q[3] - c[49]) / 4, i = 0; i < n && i < 1500 && o < t + 2600; i++)
            o = say_place(o, sp[i], 1);
    o = say(o, "\r\n\r\n");
    f = CreateFileW(note_path, 4, 3, 0, 4, 0, 0);
    if (f != (void *)-1) WriteFile(f, t, o - t, &w, 0), CloseHandle(f);
next:
    return note_next ? note_next(e) : 0;
}
SMALL void notes(void) {
    u32(API * (API * set)(void *))(void *) = sym("KERNEL32.dll", "SetUnhandledExceptionFilter"),
                                        (API * was)(void *) = set ? set((void *)note) : 0;
    if (was != (void *)note) note_next = was;
} /* again with the first steps: a DLL loaded later may have put its own there */
int __stdcall DllMain(void *, u32, void *);
int __stdcall DllMain(void *self, u32 why, void *r) {
    if (why != 1) return 1;
    void *here;
    int(API * pin)(u32, const void *, void **) = sym("KERNEL32.dll", "GetModuleHandleExA");
    if (pin)
        pin(5, (const void *)DllMain, &here); /* never unloaded (5: PIN, FROM_ADDRESS): at its end the game unloads its
plugins (Mad2.exe 0x40370a), then makes one more string (0x403725), and word_of() was gone by then: crash at every end
of the game */
    static const char T[] = "\x83\xec\x08\x56\x8b\xf1", D[] = "\x83\xec\x0c\x56\x8b\xf1";
    s64 fr;
    char *ini = settings(self);
    setting(ini, "Fps", &cap);
    setting(ini, "VSync", &vsync);
    setting(ini, "Windowed", &windowed);
    setting(ini, "Hud", &hud);
    setting(ini, "Boost", &boost);
    setting(ini, "Smooth", &smooth);
    const char *lang = value(ini, "Language");
    if (lang) ini_lang = which(lang); /* English if there is no such line */

    if (cap > 60 && cap < 68) cap = 60;
    if (cap > 0 && cap < 20)
        cap = 20; /* no cap that gives an advantage: near 60 fps there is one step to a picture, so up to 67 a second;
                     below 15 the game gets slower */
    if (GetModuleHandleA("dxwrapper.dll")) windowed = 0; /* it makes a window of its own */
    QueryPerformanceFrequency(&fr);
    qpc = 1.0 / fr;
    base = last = now();
    began = real();
    own = self;
    notes();
    u8 *t = sym("igInsight.dll", "?handleEvents@igInsightCore@Insight@Gap@@QAEXXZ"),
       *d = sym("igInsight.dll", "?drawFrame@igInsightCore@Insight@Gap@@QAEXXZ");
    timer = (Ticks)sym("igCore.dll", "?getElapsedTicks@igTimer@Core@Gap@@QBEIXZ");
    begin = (Begin)sym("igCore.dll", "?begin@igObjectList@Core@Gap@@QAEPAPAVigObject@23@XZ");
    scene = sym("AlchemyCommonLib.dll", "?_curScene@sceneState@AlchemyCommonLib@Gap@@0PAV123@A");
    state = sym("AlchemyCommonLib.dll", "?_traverseStateVec@sceneState@AlchemyCommonLib@Gap@@0HA");
    viewport =
        (Viewport)sym("ViewportInfoLib.dll", "?getDefaultViewport@ViewportInfo@TFBViewportInfo@Gap@@SAPAV123@XZ");
    sounds();
    clips();
    saves();
    work();
    loads();
    static const char *const A[] = {"?advanceTraverseState@sceneState@AlchemyCommonLib@Gap@@SAXXZ",
        "?advanceDrawState@sceneState@AlchemyCommonLib@Gap@@SAXXZ",
        "?advanceLogicState@sceneState@AlchemyCommonLib@Gap@@SAXXZ"};
    file_ctx = (void *(*)(void))sym(
        "igCore.dll", "?getInstance@?$igTSingleton@VigFileContext@Core@Gap@@@Core@Gap@@SAPAVigFileContext@23@XZ");
    file_update = (void(__thiscall *)(void *))sym("igCore.dll", "?update@igFileContext@Core@Gap@@QAEXXZ");
    if (!file_ctx || !file_update) return 1;
    for (int i = 0; i < 3; i++)
        if (!(after[i] = (void (*)(void))sym("AlchemyCommonLib.dll", A[i]))) return 1;
    game_state = sym("AlchemyCommonLib.dll", "?_gameState@SwitchLevelMessage@AlchemyCommonLib@Gap@@0W4gameState@123@C");
    level_message = sym("AlchemyCommonLib.dll", "?_instance@SwitchLevelMessage@AlchemyCommonLib@Gap@@0PAV123@A");
    pads = sym("igDisplay.dll", "?getControllerManager@igWin32ControllerManager@Display@Gap@@SAPAV123@XZ");
    if (!t || !d || !timer || !begin || !scene || !state || !viewport || !game_state || !level_message) return 1;
    for (int i = 0; i < 6; i++)
        if (t[i] != (u8)T[i] || d[i] != (u8)D[i])
            return 1; /* another version of the game, or hooked by something else: leave it alone */
    run_palette = hook(sym("igSg.dll", "?pushBlendMatrixPalette@igTraversal@Sg@Gap@@QAEXPAVigMatrix44f@Math@3@H@Z"),
        "\x56\x8b\xf1\x8b\x4e\x28", 6, (void *)palette);
#ifdef TEST
    test_init();
    pace_init();
    load_marks();
#endif
    u8 *l = sym("AWL.dll", "?GetLanguage@Win@Aspyr@@YAPA_WPA_WI@Z");
    if (l && l[0] == 0x51 && l[1] == 0x83 && l[2] == 0x3d && l[8] == 0x8b)
        run_language = hook(l, (char *)l, 8, (void *)language); /* push ecx; cmp [...], 8 */
    run_audio = hook(sym("igAudio.dll", "?init@igWin32AudioContext@Audio@Gap@@MAE?AVigResult@3@XZ"),
        "\x56\x8b\xf1\x8b\x46\x4c", 6, (void *)audio);
    empty_pads();
    picture();
    if (windowed)
        window();
    else if (!GetModuleHandleA("dxwrapper.dll"))
        screen_only();
    if ((run_tick = hook(t, T, 6, (void *)tick)))
        run_draw = hook(d, D, 6, (void *)draw); /* without draw() every step is as shipped; draw() alone would leave the
                                                   clips of hidden sprites open */
    return 1;
}
#ifdef TEST
#include "test.h"
#include "pace.h"
#include "loadt.h"
#endif
