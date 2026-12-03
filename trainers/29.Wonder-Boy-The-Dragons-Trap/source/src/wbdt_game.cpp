/*
 * Wonder Boy: The Dragon's Trap trainer - game logic.
 *
 * The game (Lizardcube engine, wb.exe 1.03g) runs the original Master System ROM in an emulator:
 *   hero life, gold, items and objects live in emulated Z80 RAM (8 KB at Z80 0xC000-0xDFFF);
 *   the ROM image sits in a heap buffer.  Everything the player owns is also mirrored in a C++
 *   "savegame slot" object (stones, visited locations).
 * Addresses below are RVAs inside wb.exe, found with the game's own debug code:
 *   - "Copy Slot to EmuRam" (RVA 0xC3900) writes slot fields to Z80 RAM through the memory-write
 *     helper RVA 0x7BD80(emu = RVA 0x369C60, z80 address, value); that helper shows the RAM pointer
 *     at emu+0x18100 and the ROM pointer in the global at RVA 0x40DEE0.
 *   - the ImGui "Savegame Tool Window" (RVA 0xC3F70, object at RVA 0x48D1E0) has the cheats
 *     "[Cheat] Set all locations visited" and "[Cheat] Get all 6 stones" (slot+0x68/+0x58 array, slot+0x44).
 *   - the Settings object (HackNoDamage +0x27D; TimeScale +0x2A4 is only a sanity check).
 * The build is checked (PE timestamp + SizeOfImage); another build disables the trainer.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "wbdt.h"

/* ---- wb.exe 1.03g (build Feb 16 2022) ---- */
#define PE_TIMESTAMP     0x620CF1D2u
#define PE_SIZEOFIMAGE   0x692000u
#define RVA_EMU          0x369C60u     /* emulator object */
#define OFF_EMU_RAMPTR   0x18100u      /* uint8_t * to the 8 KB Z80 RAM */
#define RVA_ROMPTR       0x40DEE0u     /* uint8_t * to the ROM image */
#define RVA_SAVEMGR      0x48D1E0u     /* savegame manager */
#define OFF_SM_BOUND     0x1E4u        /* int: bound slot, -1 = live slot */
#define OFF_SM_LIVE      0x3E0u        /* live slot (when unbound) */
#define OFF_SM_SLOTS     0x1F8u        /* pointer to slot array, stride 0xA0 */
#define SLOT_STRIDE      0xA0u
#define OFF_SLOT_STONES  0x44u
#define OFF_SLOT_LOCCNT  0x58u
#define OFF_SLOT_LOCPTR  0x68u
#define RVA_SETTINGS     0x35CB80u     /* Settings object (loaded by RVA 0x5B630) */
#define OFF_SET_NODMG    0x27Du        /* byte  HackNoDamage */
#define OFF_SET_TIMESC   0x2A4u        /* float TimeScale */

/* ---- Z80 RAM addresses (processed.sym) ---- */
#define Z_LIFE      0xCF52   /* word, 1/16 heart */
#define Z_LIFEMX    0xCF54   /* byte */
#define Z_GOLD      0xCF55   /* 6 digits, one per byte, least significant first */
#define Z_ITEM_A    0xCF48   /* 3 consumable counters (binary) */
#define Z_ITEM_B    0xCF49
#define Z_POTION    0xCF4A
#define Z_JY1_NEW   0xCF90
#define Z_HERO      0xC240   /* hero object (SPR_CB[0]) */
#define H_STATE     0x20     /* hero state, bit 7 = state initialised */
#define H_FLAGS3    0x1B     /* bit 0 = on ground */
#define H_TYPE      0x0F     /* hero form */
#define H_X         0x02     /* hero X: 24 bit at +2..+4 (sub-pixel, pixel lo, pixel hi) */

static unsigned char *g_base;
static int  g_ok, g_slot_ok, g_settings_ok;
static volatile LONG g_feat[F_COUNT];
static volatile LONG g_add_amount = 10000;
static volatile LONG g_action_req[A_COUNT];
static volatile LONG g_patch_mask;
static volatile long g_ticks;
static CRITICAL_SECTION g_cs;
static unsigned char g_nodmg_saved;
static int   g_nodmg_forced;
#ifdef WBDT_DEBUG
static volatile DWORD g_trace_until;   /* debug: log hero fields every 16 ms until this tick */
#endif
static char  g_dir[MAX_PATH];
static char  g_logpath[MAX_PATH];

/* ------------------------------------------------------------------ log */
extern "C" const char *wbdt_dir(void) { return g_dir; }
extern "C" void wbdt_log(const char *fmt, ...) {
    if (!g_logpath[0]) return;
    FILE *f = fopen(g_logpath, "a");
    if (!f) return;
    SYSTEMTIME st; GetLocalTime(&st);
    fprintf(f, "%02d:%02d:%02d.%03d ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap);
    fputc('\n', f); fclose(f);
}

static bool readable(const void *p, size_t n) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!p || !VirtualQuery(p, &mbi, sizeof mbi)) return false;
    if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
    return (const char *)p + n <= (const char *)mbi.BaseAddress + mbi.RegionSize;
}
static bool writable(const void *p, size_t n) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!p || !VirtualQuery(p, &mbi, sizeof mbi)) return false;
    if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD | PAGE_READONLY | PAGE_EXECUTE_READ))) return false;
    return (const char *)p + n <= (const char *)mbi.BaseAddress + mbi.RegionSize;
}

/* ------------------------------------------------------------------ emulator access */
static uint8_t *get_ram(void) {
    uint8_t **pp = (uint8_t **)(g_base + RVA_EMU + OFF_EMU_RAMPTR);
    if (!readable(pp, 8)) return NULL;
    uint8_t *r = *pp;
    if (!r || !writable(r, 0x2000)) return NULL;
    return r;
}
static uint8_t *get_rom(void) {
    uint8_t **pp = (uint8_t **)(g_base + RVA_ROMPTR);
    if (!readable(pp, 8)) return NULL;
    uint8_t *r = *pp;
    if (!r || !readable(r, 0x8000)) return NULL;
    return r;
}
/* the game keeps TWO ROM images (array at RVA_ROMPTR+0x18, 8 bytes each; the global pointer picks one by the
   emulator field +0xA4268).  Patches go into every distinct image. */
static int get_roms(uint8_t **out) {
    int n = 0;
    uint8_t **arr = (uint8_t **)(g_base + RVA_ROMPTR + 0x18);
    uint8_t *cand[3] = { get_rom(), NULL, NULL };
    if (readable(arr, 16)) { cand[1] = arr[0]; cand[2] = arr[1]; }
    for (int i = 0; i < 3; i++) {
        if (!cand[i] || !readable(cand[i], 0x8000)) continue;
        bool dup = false;
        for (int k = 0; k < n; k++) if (out[k] == cand[i]) dup = true;
        if (!dup) out[n++] = cand[i];
    }
    return n;
}
#define RM(a) (r[(a) - 0xC000])

static uint8_t *get_slot(void) {
    uint8_t *m = g_base + RVA_SAVEMGR;
    if (!readable(m, 0x500)) return NULL;
    int idx = *(int *)(m + OFF_SM_BOUND);
    if (idx == -1) return m + OFF_SM_LIVE;
    if (idx < 0 || idx > 8) return NULL;
    uint8_t *arr = *(uint8_t **)(m + OFF_SM_SLOTS);
    if (!arr || !readable(arr + (size_t)idx * SLOT_STRIDE, SLOT_STRIDE)) return NULL;
    return arr + (size_t)idx * SLOT_STRIDE;
}

static int gold_get(const uint8_t *r) {
    int v = 0, m = 1;
    for (int i = 0; i < 6; i++) { v += (RM(Z_GOLD + i) & 15) * m; m *= 10; }
    return v;
}
static void gold_set(uint8_t *r, int v) {
    if (v < 0) v = 0;
    if (v > 999999) v = 999999;
    for (int i = 0; i < 6; i++) { RM(Z_GOLD + i) = (uint8_t)(v % 10); v /= 10; }
}

/* ------------------------------------------------------------------ ROM patches (copy of the ROM in memory only) */
struct Patch { const char *name; uint32_t off; uint8_t orig, neu; };
/* each patch is ONE byte, so it can never be seen half written by the emulator thread */
static const Patch P_GOD[]   = { { "LIFE_SUB -> RET", 0x2506, 0x2A, 0xC9 } };               /* damage does nothing */
static const Patch P_GOLD[]  = { { "GOLD_SUB -> RET", 0x24A3, 0x0E, 0xC9 } };               /* spending costs nothing */
#define BIT_GOD 1
#define BIT_GOLD 2
static bool rom_write(uint8_t *rom, uint32_t off, uint8_t v) {
    DWORD old;
    if (!VirtualProtect(rom + off, 1, PAGE_READWRITE, &old)) {
        if (!VirtualProtect(rom + off, 1, PAGE_EXECUTE_READWRITE, &old)) return false;
    }
    rom[off] = v;
    VirtualProtect(rom + off, 1, old, &old);
    return true;
}
/* returns 1 when every byte of the set is in the wanted state */
static int patch_set(uint8_t *rom, const Patch *p, int n, int on, const char *what) {
    int good = 0;
    for (int k = 0; k < n; k++) {
        int i = on ? k : n - 1 - k;     /* off: opcode first, then operand */
        uint8_t want = on ? p[i].neu : p[i].orig, other = on ? p[i].orig : p[i].neu;
        uint8_t cur = rom[p[i].off];
        if (cur == want) { good++; continue; }
        if (cur != other) { static int logged; if (logged++ < 10) wbdt_log("patch %s: %s @%04X has unexpected byte %02X (expected %02X) - skipped", what, p[i].name, p[i].off, cur, other); continue; }
        if (rom_write(rom, p[i].off, want)) good++;
        else wbdt_log("patch %s: VirtualProtect failed @%04X", what, p[i].off);
    }
    return good == n;
}

static void ensure_patch_one(uint8_t *rom, uint8_t *r, int bit, int on, int *all_ok);
static void ensure_patch(uint8_t **roms, int nr, uint8_t *r, int bit, int on) {
    int all_ok = 1;
    bool had = (g_patch_mask & bit) != 0;
    for (int i = 0; i < nr; i++) ensure_patch_one(roms[i], r, bit, on, &all_ok);
    if (on) { if (all_ok && nr) { if (!had) wbdt_log("patch bit %d: on in %d ROM image(s)", bit, nr); InterlockedOr(&g_patch_mask, bit); } }
    else if (all_ok) { if (had) wbdt_log("patch bit %d: off", bit); InterlockedAnd(&g_patch_mask, ~bit); }
}
static void ensure_patch_one(uint8_t *rom, uint8_t *r, int bit, int on, int *all_ok) {
    (void)r;
    const Patch *p; int n; const char *nm;
    if (bit == BIT_GOD) { p = P_GOD; n = 1; nm = "god"; }
    else if (bit == BIT_GOLD) { p = P_GOLD; n = 1; nm = "gold"; }
    else return;
    if (on) {
        if (!patch_set(rom, p, n, 1, nm)) *all_ok = 0;
    } else {
        if (!patch_set(rom, p, n, 0, nm)) *all_ok = 0;
    }
}

/* ------------------------------------------------------------------ settings object (TimeScale, HackNoDamage) */
static uint8_t *get_settings(void) {
    uint8_t *s = g_base + RVA_SETTINGS;
    if (!readable(s, 0x400)) return NULL;
    float ts = *(float *)(s + OFF_SET_TIMESC);
    if (!(ts > 0.01f && ts < 20.0f)) return NULL;
    if (*(s + OFF_SET_NODMG) > 1) return NULL;
    return s;
}

/* ------------------------------------------------------------------ actions */
static void do_reveal(void) {
    uint8_t *slot = get_slot();
    if (!slot) { wbdt_overlay_toast("Locations: no savegame slot yet", "Địa điểm: chưa có file save"); return; }
    uint32_t *arr = *(uint32_t **)(slot + OFF_SLOT_LOCPTR);
    long long cnt = *(long long *)(slot + OFF_SLOT_LOCCNT);
    if (cnt <= 0 || cnt > 4096 || !writable(arr, (size_t)cnt * 4)) {
        wbdt_log("reveal: bad location array (ptr %p count %lld)", (void *)arr, cnt);
        wbdt_overlay_toast("Locations: not ready (load a game first)", "Địa điểm: chưa sẵn sàng (hãy vào game trước)");
        return;
    }
    for (long long i = 0; i < cnt; i++) arr[i] = 0x63;
    wbdt_log("reveal: %lld locations set to visited", cnt);
    wbdt_overlay_toast("All locations revealed", "Đã mở toàn bộ địa điểm");
}
static void do_stones(void) {
    uint8_t *slot = get_slot();
    if (!slot) { wbdt_overlay_toast("Stones: no savegame slot yet", "Đá: chưa có file save"); return; }
    *(uint32_t *)(slot + OFF_SLOT_STONES) = 0x3F;
    wbdt_log("stones: slot+0x44 = 0x3F");
    wbdt_overlay_toast("All 6 stones given", "Đã nhận đủ 6 viên đá");
}
static void do_addgold(void) {
    uint8_t *r = get_ram();
    if (!r || RM(Z_LIFEMX) == 0) { wbdt_overlay_toast("Gold: start or load a game first", "Vàng: hãy vào game trước"); return; }
    int before = gold_get(r);
    gold_set(r, before + (int)g_add_amount);
    wbdt_log("addgold: %d -> %d", before, gold_get(r));
    wbdt_overlay_toast("Gold added", "Đã cộng vàng");
}

extern "C" void wbdt_action(int id) {
    if (id >= 0 && id < A_COUNT) InterlockedExchange(&g_action_req[id], 1);
}
extern "C" int wbdt_feature_get(int id) { return (id >= 0 && id < F_COUNT) ? (int)g_feat[id] : 0; }
extern "C" void wbdt_feature_set(int id, int on) {
    if (id < 0 || id >= F_COUNT) return;
    InterlockedExchange(&g_feat[id], on ? 1 : 0);
    wbdt_log("feature %d = %d", id, on ? 1 : 0);
}
extern "C" void wbdt_feature_toggle(int id) { wbdt_feature_set(id, !wbdt_feature_get(id)); }
extern "C" void wbdt_set_add_amount(int a) { if (a < 1) a = 1; if (a > 999999) a = 999999; g_add_amount = a; }
extern "C" int wbdt_get_add_amount(void) { return (int)g_add_amount; }

extern "C" void wbdt_get_snapshot(struct Snapshot *s) {
    memset(s, 0, sizeof *s);
    s->ok = g_ok; s->slot_ok = g_slot_ok; s->settings_ok = g_settings_ok;
    s->ticks = g_ticks; s->patches_ok = (int)g_patch_mask;
    for (int i = 0; i < F_COUNT; i++) s->toggles[i] = (int)g_feat[i];
    if (!g_ok) return;
    uint8_t *r = get_ram();
    if (!r) return;
    s->life = RM(Z_LIFE) | (RM(Z_LIFE + 1) << 8);
    s->life_max = RM(Z_LIFEMX);
    s->in_game = s->life_max > 0;
    s->gold = gold_get(r);
    s->form = RM(Z_HERO + H_TYPE);
    s->hero_state = RM(Z_HERO + H_STATE);
}

/* ------------------------------------------------------------------ the worker */
static void apply_all(void) {
    uint8_t *r = get_ram();
    uint8_t *rom = get_rom();
    if (!r || !rom) return;
    int in_game = RM(Z_LIFEMX) > 0;

    /* ROM patches (idempotent) */
    uint8_t *roms[3]; int nr = get_roms(roms);
    ensure_patch(roms, nr, r, BIT_GOD, g_feat[F_GOD]);
    ensure_patch(roms, nr, r, BIT_GOLD, g_feat[F_UNLIM]);

    /* settings flags */
    uint8_t *set = get_settings();
    g_settings_ok = set != NULL;
    if (set) {
        if (g_feat[F_GOD]) {
            if (!g_nodmg_forced) { g_nodmg_saved = set[OFF_SET_NODMG]; g_nodmg_forced = 1; }
            set[OFF_SET_NODMG] = 1;
        } else if (g_nodmg_forced) { set[OFF_SET_NODMG] = g_nodmg_saved; g_nodmg_forced = 0; }
    }

    if (in_game) {
        /* god mode: keep life full (not while dead) */
        if (g_feat[F_GOD]) {
            int mx = RM(Z_LIFEMX) * 16, cur = RM(Z_LIFE) | (RM(Z_LIFE + 1) << 8);
            if (cur > 0 && cur < mx) { RM(Z_LIFE) = (uint8_t)(mx & 255); RM(Z_LIFE + 1) = (uint8_t)(mx >> 8); }
        }
        /* one-hit kill: every living normal monster (object class 2) gets 1 HP, so any hit finishes it.
           shortcut: bosses keep their own life counter (BOSS_CB) and are not touched. */
        if (g_feat[F_ONEHIT]) {
            for (int i = 1; i < 16; i++) {
                unsigned o = 0xC240 + 0x40 * i;
                if ((RM(o) & 0x80) && RM(o + 0x0E) == 2 && RM(o + 0x1C) > 1) RM(o + 0x1C) = 1;
            }
        }
        /* unlimited gold and items */
        if (g_feat[F_UNLIM]) {
            if (gold_get(r) < 999999) gold_set(r, 999999);
            RM(Z_ITEM_A) = 99; RM(Z_ITEM_B) = 99; RM(Z_POTION) = 99;
        }
        /* hero move speed x2: whatever moves the hero (the game's own movement), the same step is added once more.
           shortcut: done from outside the Z80 (a 1 ms poll), so it follows the walking, running and air movement of every
           form without knowing each movement routine; it is skipped while the hero touches a wall or when the step
           is large (door, scroll, knock-back). The game's own wall check pushes the hero back out of a wall. */
        {
            static uint32_t last_x; static int have, was_on;
            if (g_feat[F_SPEED]) {
                unsigned o = Z_HERO + H_X;
                uint32_t x1 = RM(o) | (RM(o + 1) << 8) | ((uint32_t)RM(o + 2) << 16);
                uint32_t x2 = RM(o) | (RM(o + 1) << 8) | ((uint32_t)RM(o + 2) << 16);
                if (x1 == x2) {
                    int32_t d = (int32_t)((x2 - last_x) << 8) >> 8;     /* signed 24 bit */
                    if (have && d != 0 && d > -0x3000 && d < 0x3000 && !(RM(Z_HERO + H_FLAGS3) & 0x0C)) {
                        uint32_t nx = (x2 + (uint32_t)d) & 0xFFFFFF;
                        RM(o) = (uint8_t)nx; RM(o + 1) = (uint8_t)(nx >> 8); RM(o + 2) = (uint8_t)(nx >> 16);
                        last_x = nx;
                    } else last_x = x2;
                    have = 1;
                }
                was_on = 1;
            } else { have = 0; (void)was_on; }
        }        /* unlimited jump: pressing jump while the hero is in the air restarts the jump state.
           State 0x83 = jump state with "initialised" bit = airborne; writing 0x03 makes the game run the
           jump start again (the same thing the ground check does). */
        if (g_feat[F_JUMP]) {
            static uint8_t prev_jump;
            uint8_t pressed = (uint8_t)(RM(Z_JY1_NEW) & 0x20);
            if (pressed && !prev_jump && RM(Z_HERO + H_STATE) == 0x83 && !(RM(Z_HERO + H_FLAGS3) & 1)) {
                RM(Z_HERO + H_STATE) = 0x03;
            }
            prev_jump = pressed;
        }
    }

    /* one-shot actions */
    if (InterlockedExchange(&g_action_req[A_ADDGOLD], 0)) do_addgold();
    if (InterlockedExchange(&g_action_req[A_REVEAL], 0)) do_reveal();
    if (InterlockedExchange(&g_action_req[A_STONES], 0)) do_stones();
}

#ifdef WBDT_DEBUG
/* debug channel (debug build only, python build.py --debug): only when wbdt_debug.flag exists next to winmm.dll. wbdt_cmd.txt lines:
 *   dumpram | peek AAAA N | poke AAAA VV | set <0-5> <0|1> | act <0-2> */
static void debug_commands(void) {
    char flag[MAX_PATH], cmd[MAX_PATH];
    snprintf(flag, sizeof flag, "%s\\wbdt_debug.flag", g_dir);
    if (GetFileAttributesA(flag) == INVALID_FILE_ATTRIBUTES) return;
    snprintf(cmd, sizeof cmd, "%s\\wbdt_cmd.txt", g_dir);
    FILE *f = fopen(cmd, "r");
    if (!f) return;
    char lines[32][96]; int n = 0;
    while (n < 32 && fgets(lines[n], sizeof lines[n], f)) n++;
    fclose(f);
    DeleteFileA(cmd);
    uint8_t *r = get_ram();
    for (int i = 0; i < n; i++) {
        unsigned a = 0, v = 0, len = 0; int id = 0, on = 0;
        char *l = lines[i];
        if (!strncmp(l, "dumpram", 7) && r) {
            char out[MAX_PATH]; snprintf(out, sizeof out, "%s\\wbdt_ram.bin", g_dir);
            FILE *o = fopen(out, "wb"); if (o) { fwrite(r, 1, 0x2000, o); fclose(o); }
            wbdt_log("debug: dumped RAM to wbdt_ram.bin");
        } else if (sscanf(l, "peek %x %u", &a, &len) == 2 && r && a >= 0xC000 && len > 0 && len <= 64) {
            char b[400]; int p = 0;
            for (unsigned k = 0; k < len && p < 380; k++) p += snprintf(b + p, sizeof b - p, "%02X ", RM(a + k));
            wbdt_log("debug: peek %04X: %s", a, b);
        } else if (sscanf(l, "poke %x %x", &a, &v) == 2 && r && a >= 0xC000 && a <= 0xDFFF) {
            RM(a) = (uint8_t)v; wbdt_log("debug: poke %04X = %02X", a, v);
        } else if (sscanf(l, "set %d %d", &id, &on) == 2) wbdt_feature_set(id, on);
        else if (sscanf(l, "act %d", &id) == 1) wbdt_action(id);
        else if (!strncmp(l, "slotinfo", 8)) {
            uint8_t *slot = get_slot();
            if (!slot) wbdt_log("debug: slotinfo: no slot");
            else {
                uint32_t *arr = *(uint32_t **)(slot + OFF_SLOT_LOCPTR);
                long long cnt = *(long long *)(slot + OFF_SLOT_LOCCNT);
                int n99 = 0, nz = 0;
                if (cnt > 0 && cnt < 4096 && readable(arr, (size_t)cnt * 4)) for (long long q = 0; q < cnt; q++) { if (arr[q] == 0x63) n99++; if (arr[q]) nz++; }
                wbdt_log("debug: slotinfo: slot %p bound %d stones %08X locations %lld (nonzero %d, ==99 %d)", (void *)slot,
                         *(int *)(g_base + RVA_SAVEMGR + OFF_SM_BOUND), *(uint32_t *)(slot + OFF_SLOT_STONES), cnt, nz, n99);
            }
        }
        else if (sscanf(l, "trace %u", &v) == 1) g_trace_until = GetTickCount() + v;
        else if (sscanf(l, "rompeek %x %u", &a, &len) == 2 && a < 0x8000 && len > 0 && len <= 32) {
            uint8_t *roms[3]; int nr = get_roms(roms);
            for (int k = 0; k < nr; k++) {
                char b[200]; int p = 0;
                for (unsigned q = 0; q < len; q++) p += snprintf(b + p, sizeof b - p, "%02X ", roms[k][a + q]);
                wbdt_log("debug: rompeek image %d @%04X: %s", k, a, b);
            }
        }
        else if (sscanf(l, "rompoke %x %x", &a, &v) == 2 && a < 0x8000) {
            uint8_t *roms[3]; int nr = get_roms(roms);
            for (int k = 0; k < nr; k++) rom_write(roms[k], a, (uint8_t)v);
            wbdt_log("debug: rompoke %04X = %02X in %d image(s)", a, v, nr);
        }
    }
}

#endif /* WBDT_DEBUG */

static DWORD WINAPI worker(LPVOID p) {
    (void)p;
    HANDLE timer = CreateWaitableTimerExW(NULL, NULL, 0x2 /* HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
    if (!timer) timer = CreateWaitableTimerW(NULL, FALSE, NULL);
    DWORD last_state_log = 0;
#ifdef WBDT_DEBUG
    DWORD last_dbg = 0;
#endif
    for (;;) {
        apply_all();
        InterlockedIncrement(&g_ticks);
        DWORD now = GetTickCount();
#ifdef WBDT_DEBUG
        if (now - last_dbg > 500) { last_dbg = now; debug_commands(); }
#endif
#ifdef WBDT_DEBUG
        if ((int)(g_trace_until - now) > 0) {
            static DWORD last_tr;
            if (now - last_tr >= 16) {
                last_tr = now;
                uint8_t *r = get_ram();
                if (r) wbdt_log("T st=%02X f1=%02X f2=%02X f3=%02X x=%02X%02X%02X y=%02X%02X%02X vx=%02X%02X vy=%02X%02X life=%d joy=%02X inv=%02X emu=%u rom=%p sync=%02X",
                    RM(0xC260), RM(0xC240), RM(0xC241), RM(0xC25B), RM(0xC244), RM(0xC243), RM(0xC242), RM(0xC247), RM(0xC246), RM(0xC245),
                    RM(0xC249), RM(0xC248), RM(0xC24B), RM(0xC24A), RM(Z_LIFE) | (RM(Z_LIFE + 1) << 8), RM(Z_JY1_NEW), RM(0xC268), *(unsigned *)(g_base + RVA_EMU + 0xA4268), (void *)get_rom(), RM(0xCF83));
            }
        }
#endif
        if (now - last_state_log > 5000) {
            last_state_log = now;
            uint8_t *r = get_ram();
            if (r) wbdt_log("state: lifemx=%d life=%d gold=%d form=%d hstate=%02X patches=%ld", RM(Z_LIFEMX), RM(Z_LIFE) | (RM(Z_LIFE + 1) << 8), gold_get(r), RM(Z_HERO + H_TYPE), RM(Z_HERO + H_STATE), g_patch_mask);
        }
        if (timer) {
            LARGE_INTEGER due; due.QuadPart = -10000LL;       /* 1 ms */
            SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE);
            WaitForSingleObject(timer, 5);
        } else Sleep(1);
    }
}

static DWORD WINAPI init_thread(LPVOID p) {
    (void)p;
    g_base = (unsigned char *)GetModuleHandleA(NULL);
    IMAGE_DOS_HEADER *dh = (IMAGE_DOS_HEADER *)g_base;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(g_base + dh->e_lfanew);
    wbdt_log("--- wbdt trainer %s start. module base %p, timestamp %08lX, SizeOfImage %lX", WBDT_VERSION, (void *)g_base,
             (unsigned long)nt->FileHeader.TimeDateStamp, (unsigned long)nt->OptionalHeader.SizeOfImage);
    if (nt->FileHeader.TimeDateStamp != PE_TIMESTAMP || nt->OptionalHeader.SizeOfImage != PE_SIZEOFIMAGE) {
        wbdt_log("unknown exe build (expected Dragon's Trap 1.03g wb.exe, DX11) - trainer disabled");
        return 0;
    }
    /* wait for the emulator to exist */
    for (int i = 0; i < 1200; i++) {
        uint8_t *r = get_ram(), *rom = get_rom();
        if (r && rom && rom[0x2506] != 0 && (rom[0x2506] == 0x2A || rom[0x2506] == 0xC9)) break;
        Sleep(250);
    }
    uint8_t *r = get_ram(), *rom = get_rom();
    if (!r || !rom) { wbdt_log("emulator RAM/ROM not found - trainer disabled"); return 0; }
    /* verify the ROM image is the one we know (bytes at known routines) */
    bool rom_ok = (rom[0x2506] == 0x2A || rom[0x2506] == 0xC9) && rom[0x12D8] == 0xDD && rom[0x1462] == 0xCD && rom[0x148B] == 0xCD
                  && rom[0x24A3] != 0 && rom[0x2441] == 0x0E;
    if (!rom_ok) { wbdt_log("ROM bytes differ from the expected wb3.sms - trainer disabled"); return 0; }
    { uint8_t *roms[3]; int nr = get_roms(roms);
      for (int i = 0; i < nr; i++) wbdt_log("rom image %d at %p (same bytes as image 0: %d)", i, (void *)roms[i], i ? !memcmp(roms[0], roms[i], 0x8000) : 1); }
    g_slot_ok = get_slot() != NULL;
    g_ok = 1;
    CreateThread(NULL, 0, worker, NULL, 0, NULL);
    return 0;
}

extern "C" void wbdt_game_start(void) {
    InitializeCriticalSection(&g_cs);
    HMODULE self = NULL;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)wbdt_game_start, &self);
    GetModuleFileNameA(self, g_dir, MAX_PATH);
    char *s = strrchr(g_dir, '\\'); if (s) *s = 0;
    snprintf(g_logpath, sizeof g_logpath, "%s\\wbdt_trainer.log", g_dir);
    DeleteFileA(g_logpath);
    CreateThread(NULL, 0, init_thread, NULL, 0, NULL);
}
