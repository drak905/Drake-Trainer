/* Spelunky HD trainer - game memory features. Addresses are pinned to the exe SHA-256 (sp.h); preferred base 0x400000, ASLR on.
 *
 * Found offline (disassembly, see artifacts\spelunky\plan-review.md section 3) and then checked live (trainer-report.md):
 *   GS     = *(VA 0x53128c)         game object.  GS+0x44592c money (int), GS+0x4405d4 stage (int)
 *   HOLDER = *(VA 0x531330)         HOLDER+0x30 = player 1 entity, HOLDER+0/+4 camera x/y (float)
 *   entity  +0x30 x, +0x34 y (float), +0x140 hearts (int), +0x280 pointer to the player data block
 *   data block +0x10 bombs, +0x14 ropes (ints)
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <math.h>
#include "sp.h"

#define PREF_BASE      0x400000u
#define GLOBAL_GS      0x53128Cu
#define GLOBAL_HOLDER  0x531330u
#define GS_MONEY       0x44592Cu
#define GS_STAGE       0x4405D4u
#define HOLDER_PLAYER  0x30
#define E_X            0x30
#define E_Y            0x34
#define E_HP           0x140
#define E_DATA         0x280
#define E_STATE        0x134   /* 0 idle, 1 run, 2 rising, 3 falling (seen live) */
#define E_VY           0x248   /* tiles per frame, +up; a ground jump starts at 0.17, gravity -0.01 per frame (seen live) */
#define E_JTIMER       0x274
#define D_BOMBS        0x10
#define D_ROPES        0x14

static uintptr_t g_base;
static volatile LONG g_pending_money, g_pending_refill;
static int g_god_saved_hp = -1;
static void scan_treasure(void);
static int g_nmk, g_logs;
static float g_prev_x; static uint8_t *g_prev_p; static int g_prev_key, g_boosted; static float g_unboost_x;
static int jump_vk(void) { static int vk; if (!vk) { vk = sp_ini_int("trainer", "jump_key", 0x5A); if (vk < 8 || vk > 254) vk = 0x5A; } return vk; }

/* God mode, part 2: the one place that takes a heart off a hit entity ("dec dword ptr [ebx+0x140]" at VA 0x414286, 6 bytes) is NOPed while
 * god mode is on, so a hit never lowers hearts at all. The bytes are checked first; if they differ nothing is touched.
 * shortcut: this covers hits only. Kills that write 0 to the hearts directly (crush etc.) are not covered, see trainer-report.md. */
#define DMG_VA 0x414286u
static int patch_damage(int on) {
    static const unsigned char orig[6] = { 0xFF, 0x8B, 0x40, 0x01, 0x00, 0x00 }, nop[6] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
    unsigned char *a = (unsigned char *)(g_base + (DMG_VA - PREF_BASE)); DWORD old;
    const unsigned char *want = on ? orig : nop, *put = on ? nop : orig;
    if (IsBadReadPtr(a, 6) || memcmp(a, want, 6) != 0) return memcmp(a, put, 6) == 0;   /* already in the wanted state? */
    if (!VirtualProtect(a, 6, PAGE_EXECUTE_READWRITE, &old)) return 0;
    memcpy(a, put, 6); VirtualProtect(a, 6, old, &old); FlushInstructionCache(GetCurrentProcess(), a, 6);
    return 1;
}

static int game_in_front(void) {
    DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}

static uint8_t *rd_ptr(uintptr_t va) {
    uintptr_t slot = g_base + (va - PREF_BASE);
    if (IsBadReadPtr((void *)slot, 4)) return NULL;
    uint8_t *p = *(uint8_t **)slot;
    if (!p || (uintptr_t)p < 0x10000 || (uintptr_t)p > 0x7FFE0000u) return NULL;
    return p;
}

static uint8_t *gs(void) {
    uint8_t *p = rd_ptr(GLOBAL_GS);
    if (!p || IsBadReadPtr(p + GS_MONEY, 4) || IsBadWritePtr(p + GS_MONEY, 4)) return NULL;
    return p;
}

static uint8_t *player(void) {
    uint8_t *h = rd_ptr(GLOBAL_HOLDER);
    if (!h || IsBadReadPtr(h, 0x40)) return NULL;
    uint8_t *p = *(uint8_t **)(h + HOLDER_PLAYER);
    if (!p || (uintptr_t)p < 0x10000 || IsBadReadPtr(p, 0x300) || IsBadWritePtr(p + E_HP, 4)) return NULL;
    int hp = *(int *)(p + E_HP);
    if (hp < -1000 || hp > 100000) return NULL;                    /* not a sane entity */
    return p;
}

static uint8_t *pdata(uint8_t *p) {
    if (!p) return NULL;
    uint8_t *d = *(uint8_t **)(p + E_DATA);
    if (!d || (uintptr_t)d < 0x10000 || IsBadReadPtr(d, 0x100) || IsBadWritePtr(d, 0x40)) return NULL;
    return d;
}

extern "C" void sp_game_start(void) {
    g_base = (uintptr_t)GetModuleHandleA(NULL);
    sp_log("game: module base %p", (void *)g_base);
}

/* once per frame, on the game's own thread (the Present hook) */
extern "C" void sp_game_tick(void) {
    sp_dbg_frame();
    uint8_t *g = gs();
    uint8_t *p = player();
    uint8_t *d = pdata(p);
    int add = sp_ini_int("trainer", "add_money", 10000);
    if (add < 1) add = 10000; if (add > 5000000) add = 5000000;
    if (InterlockedExchange(&g_pending_money, 0) && g) {
        int m = *(int *)(g + GS_MONEY);
        long long n = (long long)m + add; if (n > 99999999) n = 99999999;
        *(int *)(g + GS_MONEY) = (int)n;
        sp_log("add money: %d -> %d", m, (int)n);
    }
    if (InterlockedExchange(&g_pending_refill, 0)) {
        if (p && *(int *)(p + E_HP) > 0) *(int *)(p + E_HP) = 20;
        if (d) { *(int *)(d + D_BOMBS) = 99; *(int *)(d + D_ROPES) = 99; }
        sp_log("refill done (player %p)", (void *)p);
    }
    {   /* damage patch follows the toggle (also when the toggle is flipped while no player exists) */
        static int applied; int want = sp_feature_get(F_GOD) ? 1 : 0;
        if (want != applied) { int ok = patch_damage(want); sp_log("god: damage patch %s %s", want ? "on" : "off", ok ? "ok" : "FAILED (bytes differ)"); applied = want; }
    }
    if (sp_feature_get(F_GOD) && p) {
        int hp = *(int *)(p + E_HP);
        if (hp > 0 && hp < 20) *(int *)(p + E_HP) = 20;
    }
    /* F5: x2 run speed. The frame's own horizontal displacement is added once more.
     * shortcut: no wall query of our own. If the game did not move us on the next frame (blocked) we undo the extra step. */
    if (p) {
        float x = *(float *)(p + E_X);
        int mode = 1;
#ifdef SP_DEBUG
        mode = sp_ini_int("dbg", "speed_mode", 1);
#endif
        if (sp_feature_get(F_SPEED) && p == g_prev_p && mode == 1) {
            float dx = x - g_prev_x;
            if (g_boosted && dx > -0.0005f && dx < 0.0005f) { x = g_unboost_x; *(float *)(p + E_X) = x; g_boosted = 0; }
            else if (dx > -0.3f && dx < 0.3f && dx != 0.0f) { g_unboost_x = x; x += dx; *(float *)(p + E_X) = x; g_boosted = 1; }
            else g_boosted = 0;
        } else g_boosted = 0;
        if (sp_feature_get(F_SPEED) && mode == 0) {
            float vx = *(float *)(p + 0x244);
            if (vx > -0.3f && vx < 0.3f) *(float *)(p + 0x244) = vx * 2.0f;
        }
        g_prev_p = p; g_prev_x = x;
    } else g_prev_p = NULL;
    /* F3: a jump press while in the air starts a new jump (edge of the game\x27s jump key, default Z, [trainer] jump_key = VK code) */
    {
        int down = game_in_front() && (GetAsyncKeyState(jump_vk()) & 0x8000) != 0;
        if (p && sp_feature_get(F_JUMP) && down && !g_prev_key) {
            int st = *(int *)(p + E_STATE);
            if (st == 2 || st == 3) { *(float *)(p + E_VY) = 0.17f; *(int *)(p + E_STATE) = 2; *(int *)(p + E_JTIMER) = 4; }
        }
        g_prev_key = down;
    }
    {   /* F6: refresh the treasure list every 6th frame */
        static int fr;
        if (sp_feature_get(F_ITEMS)) { if (++fr >= 45) { fr = 0; scan_treasure(); } } else g_nmk = 0;
    }
    if (sp_feature_get(F_UNLIM)) {
        if (g && *(int *)(g + GS_MONEY) < 9999999) *(int *)(g + GS_MONEY) = 9999999;
        if (d) { if (*(int *)(d + D_BOMBS) < 99) *(int *)(d + D_BOMBS) = 99; if (*(int *)(d + D_ROPES) < 99) *(int *)(d + D_ROPES) = 99; }
    }
}

extern "C" void sp_game_press(int id) {
    if (id == F_MONEY_ADD) InterlockedExchange(&g_pending_money, 1);
    if (id == F_HEAL) InterlockedExchange(&g_pending_refill, 1);
    if (id == F_GOD) {
        uint8_t *p = player();
        if (p) {
            if (sp_feature_get(F_GOD)) g_god_saved_hp = *(int *)(p + E_HP);
            else if (g_god_saved_hp > 0 && *(int *)(p + E_HP) > g_god_saved_hp) *(int *)(p + E_HP) = g_god_saved_hp;
        }
    }
}

/* F6 item radar. Heap scan (private read/write memory, every 45th frame, about 50 ms per scan) for objects with vtable VA 0x50350C and class 102 (gold bar), hearts >= 1.
 * Positions are given relative to player 1, in tiles (y up).
 * shortcut: only gold bars are identified; nuggets, gems, chests, crates and the exit are not. The heap scan walks all of the process's private memory
 * and may show stale copies of freed objects. */
#define MAXMK 64
static struct { float dx, dy; int kind; } g_mk[MAXMK];

static void scan_treasure(void) {
    g_nmk = 0;
    uint8_t *pl = player();
    if (!pl) return;
    float px = *(float *)(pl + E_X), py = *(float *)(pl + E_Y);
    DWORD vt0 = (DWORD)g_base + 0x10350C - 0x0;   /* VA 0x50350C: vtable of the pickup/tile objects (class 102 = gold bar, seen live in Tutorial 1) */
    DWORD t0 = GetTickCount();
    MEMORY_BASIC_INFORMATION mbi; uint8_t *a = (uint8_t *)0x10000;
    while (a < (uint8_t *)0x7FFE0000 && VirtualQuery(a, &mbi, sizeof mbi) && g_nmk < MAXMK) {
        uint8_t *b = (uint8_t *)mbi.BaseAddress, *e = b + mbi.RegionSize;
        if (mbi.State == MEM_COMMIT && mbi.Type == MEM_PRIVATE && mbi.Protect == PAGE_READWRITE) {
            for (uint8_t *q = b; q + 0x290 <= e && g_nmk < MAXMK; q += 4) {
                if (*(DWORD *)q != vt0 || *(int *)(q + 0xc) != 102 || *(int *)(q + E_HP) < 1) continue;
                float x = *(float *)(q + E_X), y = *(float *)(q + E_Y);
                if (!(x > 0 && x < 500 && y > 0 && y < 500) || x - px > 40 || px - x > 40 || y - py > 25 || py - y > 25) continue;
                g_mk[g_nmk].dx = x - px; g_mk[g_nmk].dy = y - py; g_mk[g_nmk].kind = 1; g_nmk++;
            }
        }
        a = e;
    }
    if (g_logs < 4) { g_logs++; sp_log("radar: %d gold bars near, scan %lu ms", g_nmk, (unsigned long)(GetTickCount() - t0)); }
}

extern "C" int sp_game_marker_count(void) { return g_nmk; }
extern "C" int sp_game_marker(int i, float *dx, float *dy, int *kind) {
    if (i < 0 || i >= g_nmk) return 0;
    *dx = g_mk[i].dx; *dy = g_mk[i].dy; *kind = g_mk[i].kind; return 1;
}

extern "C" void sp_game_snapshot(struct Snapshot *s) {
    uint8_t *g = gs(), *p = player(), *d = pdata(p);
    s->in_game = p != NULL;
    s->supported[F_GOD] = 1;
    s->supported[F_MONEY_ADD] = 1;
    s->supported[F_UNLIM] = 1;
    s->supported[F_HEAL] = 1;
    s->supported[F_JUMP] = 1;
    s->supported[F_SPEED] = 1;
    s->supported[F_ITEMS] = 1;
    if (g) { s->money = *(int *)(g + GS_MONEY); s->stage = *(int *)(g + GS_STAGE); }
    if (p) s->hp = *(int *)(p + E_HP);
    if (d) { s->bombs = *(int *)(d + D_BOMBS); s->ropes = *(int *)(d + D_ROPES); }
}
