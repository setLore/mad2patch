/* sprlog.h (test build only). MAD2SPR=from:to (with MAD2LOCK): sprites with a figure in them, step by step -> NAME.bin.spr: step, sprite, unseen, its note before (state +0x50 | +0x51 << 8 | info +0x154 << 16), after, figure before, after, number of animations,
 * time left of the first before, after, dt, the parent's note now, state before (+8 shown) */
static u32 spr_from, spr_to = 1; static void *spr_f; static int num(char **s); static u32 lock_n;
static void spr_log(u8 *sprite, u8 *s, u8 *info, float dt) {
    u32 r[13], w; char b[300]; int l = 0;
    if (spr_to == 1) { spr_to = 0; if (GetEnvironmentVariableA("MAD2SPR", b, 40)) { char *p = b; spr_from = num(&p); spr_to = num(&p); } }
    int on = spr_to && lock_n >= spr_from && lock_n < spr_to; u8 *list = P(sprite, 0x138), *c = list && *(int *)(list + 8) > 0 ? *(u8 **)P(list, 0x14) : 0, *par = P(sprite, 0xd0);
    r[0] = lock_n; r[1] = (u32)sprite; r[2] = unseen; r[3] = s[0x50] | s[0x51] << 8 | info[0x154] << 16; r[5] = *(u32 *)(sprite + 0x50); r[8] = c ? *(u32 *)(c + 0x14) : 0; r[11] = 0xffffffff; r[12] = s[8]; (void)par;
    u32 keep = spr_to; spr_to = 0; update(sprite, 0, dt); spr_to = keep; if (!on) return;
    list = P(sprite, 0x138); c = list && *(int *)(list + 8) > 0 ? *(u8 **)P(list, 0x14) : 0; r[4] = s[0x50] | s[0x51] << 8 | info[0x154] << 16; r[6] = *(u32 *)(sprite + 0x50); r[7] = list ? *(int *)(list + 8) : -1; r[9] = c ? *(u32 *)(c + 0x14) : 0; *(float *)(r + 10) = dt;
    if (!spr_f) { if (!GetEnvironmentVariableA("MAD2LOG", b, 290)) return; while (b[l]) l++; memcpy(b + l, ".spr", 5); spr_f = CreateFileA(b, 0x40000000, 3, 0, 2, 0, 0); }
    WriteFile(spr_f, r, 52, &w, 0);
}
