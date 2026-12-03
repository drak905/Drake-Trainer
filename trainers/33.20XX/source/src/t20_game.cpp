/* 20XX trainer - game memory features (addresses are pinned to the exe SHA-256 in t20.h).
 *
 * Player entity: pointer stored in the exe global at preferred VA 0x4BB88B8 (found live, refs ~15 code sites).
 *   +0xE8  int64  max health  (units of 1/1000 hp; 8000 = 8 pips)
 *   +0xF0  int64  health      (6000 = 6 pips)
 * Found by: pause-menu pip count vs. int32 value scans, a write watchpoint on the HUD mirror (RVA 0x370541),
 * then a write watchpoint on the entity field (damage function RVA 0x333190 writes it). Writing 8000 refilled
 * the bar at once.
 * shortcut: god mode / heal write the field at 100 Hz; a hit bigger than one tick of health can still kill in a
 * single frame. Upgrade: hook the damage function at VA 0x733190 if that shows up in testing. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include "t20.h"

#define PREF_BASE      0x400000u
#define GLOBAL_PLAYER  0x4BB88B8u   /* pointer to player entity */
#define OFF_HP_MAX     0xE8
#define OFF_HP         0xF0
#define OFF_NRG        0x118   /* int64 energy (getter 0x7340D0), 8000 = 8 pips */
#define OFF_NRG_MAX    0x120   /* int64 max energy (getter 0x734140) */

/* Box2D body of the player: entity+0xC8 -> b2Body. Found from the getter 0x4053E0 (calls b2Body::GetPosition) and live:
 * body+0x0C = position.x, +0x10 = position.y, (sweep c0 at +0x24, c at +0x2C), +0x40 = linear velocity.x, +0x44 = velocity.y.
 * Jump launch velocity seen live: vy = +31.35 (y up). */
#define OFF_BODY       0xC8
#define B_PX           0x0C
#define B_SWEEP_C0X    0x24
#define B_SWEEP_CX     0x2C
#define B_VY           0x44

static uintptr_t g_base;

static uint8_t *player(void) {
    uintptr_t slot = g_base + (GLOBAL_PLAYER - PREF_BASE);
    if (IsBadReadPtr((void *)slot, 4)) return NULL;
    uint8_t *p = *(uint8_t **)slot;
    if (!p || (uintptr_t)p < 0x10000 || IsBadReadPtr(p, 0x100) || IsBadWritePtr(p + OFF_HP_MAX, 16)) return NULL;
    int64_t mx = *(int64_t *)(p + OFF_HP_MAX), hp = *(int64_t *)(p + OFF_HP);
    if (mx < 1000 || mx > 1000000 || hp < -100000 || hp > 2 * mx) return NULL;   /* not a sane player entity */
    return p;
}

extern "C" void t20_game_start(void) {
    g_base = (uintptr_t)GetModuleHandleA(NULL);
    t20_log("game: module base %p", (void *)g_base);
}

static void refill_nrg(uint8_t *p) {
    int64_t mx = *(int64_t *)(p + OFF_NRG_MAX);
    if (mx >= 1000 && mx <= 1000000 && *(int64_t *)(p + OFF_NRG) < mx) *(int64_t *)(p + OFF_NRG) = mx;
}

static void refill_hp(void) {
    uint8_t *p = player();
    if (!p) return;
    int64_t mx = *(int64_t *)(p + OFF_HP_MAX);
    if (*(int64_t *)(p + OFF_HP) < mx) *(int64_t *)(p + OFF_HP) = mx;
}

static uint8_t *body_of(uint8_t *p) {
    if (!p) return NULL;
    uint8_t *b = *(uint8_t **)(p + OFF_BODY);
    if (!b || (uintptr_t)b < 0x10000 || IsBadReadPtr(b, 0x50) || IsBadWritePtr(b, 0x50)) return NULL;
    float x = *(float *)(b + B_PX);
    if (!(x > -1e6f && x < 1e6f)) return NULL;
    return b;
}

static int own_window_active(void) {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}

/* F5: every physics step the body moved, move it once more by the same amount (x2 horizontal speed).
 * shortcut: also doubles conveyor belts and knock-back; steps larger than 2 units (teleports) are ignored. */
static void do_speed(uint8_t *b) {
    static float last_x; static uint8_t *last_b; static int have;
    float x = *(float *)(b + B_PX);
    if (b == last_b && have) {
        float dx = x - last_x;
        if (dx > 0.0001f || dx < -0.0001f) {
            if (dx < 2.0f && dx > -2.0f) {
                *(float *)(b + B_PX) += dx; *(float *)(b + B_SWEEP_C0X) += dx; *(float *)(b + B_SWEEP_CX) += dx;
                x += dx;
            }
        }
    }
    last_b = b; last_x = x; have = 1;
}

/* F4: on every new press of Space, make sure the body gets the upward launch speed of the last real jump.
 * Waits ~30 ms so the game's own ground jump (which sets vy itself) is not doubled. */
static void do_jump(uint8_t *b) {
    static int was_down, wait; static float launch = 31.35f, prev_vy;
    float vy = *(float *)(b + B_VY);
    if (prev_vy < 1.0f && vy > 20.0f && vy < 80.0f) launch = vy;   /* learn the character's jump speed */
    prev_vy = vy;
    int down = own_window_active() && (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
    if (down && !was_down) wait = 3;
    was_down = down;
    if (wait > 0 && --wait == 0 && vy < 10.0f) *(float *)(b + B_VY) = launch;
}

extern "C" void t20_game_tick(void) {
    if (t20_feature_get(F_GOD)) {
        uint8_t *p = player();
        if (p && *(int64_t *)(p + OFF_HP) > 0) refill_hp();   /* do not resurrect: only keep a living player topped up */
    }
    if (t20_feature_get(F_UNLIM)) {
        uint8_t *p = player();
        if (p) refill_nrg(p);
    }
    if (t20_feature_get(F_SPEED) || t20_feature_get(F_JUMP)) {
        uint8_t *b = body_of(player());
        if (b) { if (t20_feature_get(F_SPEED)) do_speed(b); if (t20_feature_get(F_JUMP)) do_jump(b); }
    }
}

extern "C" void t20_game_press(int id) {
    if (id == F_HEAL) { uint8_t *p = player(); refill_hp(); if (p) refill_nrg(p); t20_log("heal: health and energy refilled"); }
}

extern "C" int t20_game_marker_count(void) { return 0; }
extern "C" int t20_game_marker(int, float *, float *, int *) { return 0; }

extern "C" void t20_game_snapshot(struct Snapshot *s) {
    uint8_t *p = player();
    s->ok = 1;
    s->in_game = p != NULL;
    s->supported[F_GOD] = 1;
    s->supported[F_HEAL] = 1;
    s->supported[F_UNLIM] = 1;
    s->supported[F_JUMP] = 1;
    s->supported[F_SPEED] = 1;
    if (p) {
        s->hp = (int)(*(int64_t *)(p + OFF_HP) / 1000);
        s->hp_max = (int)(*(int64_t *)(p + OFF_HP_MAX) / 1000);
    }
}
