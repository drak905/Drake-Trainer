/*
 *  Crashlands trainer - winmm.dll proxy (x64).
 *
 *  Crashlands 1 (v100.0.164.0, GameMaker YYC) keeps all GML code inside Crashlands.exe.  The exe contains a table of
 *  (name pointer, function pointer, data) triples for every gml_Script_*; this DLL finds the functions by NAME at run time
 *  and hooks / calls them with MinHook.  Nothing is written to disk besides cl_trainer.log / cl_trainer.ini.
 *
 *  YYC script signature:  RValue *fn(CInstance *self, CInstance *other, RValue *result, int argc, RValue **args)
 *
 *  Game-thread rule: every GML call happens inside the hook of gml_Script_status_speedmod (runs once per frame for the
 *  player and for other creatures).  We only act when `self` is the player instance, taken from gml_Script_update_playerstats.
 *
 *  Never called: rumpus_*, eos_*, cloudsave_*.  Hardcore saves (campaign_is_hardcore) lock every feature.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "MinHook.h"
#include "cl_trainer.h"

typedef struct RValue { union { double d; int64_t i; void *p; }; uint32_t flags; uint32_t kind; } RValue;
typedef RValue *(*GmlFn)(void *self, void *other, RValue *res, int argc, RValue **args);
typedef RValue *(*GetVarFn)(void *inst, int id);

/* pinned to Crashlands.exe v100.0.164.0 (PE timestamp / SizeOfImage); the by-name hooks work on other builds, the RVA below does not */
#define PIN_TIMESTAMP   0x68dd7742u
#define PIN_IMAGESIZE   0x28a4000u
#define RVA_GOD_VARID   0x2451cb0u        /* int: variable id of the "invincible" flag that db_god_mode toggles on the player */

static char g_dir[MAX_PATH], g_logpath[MAX_PATH];
static CRITICAL_SECTION g_log_cs;
static HMODULE g_main;

void cl_log(const char *fmt, ...) {
    EnterCriticalSection(&g_log_cs);
    FILE *f = fopen(g_logpath, "a");
    if (f) {
        SYSTEMTIME t; GetLocalTime(&t);
        fprintf(f, "%02d:%02d:%02d.%03d ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
        va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap);
        fputc('\n', f); fclose(f);
    }
    LeaveCriticalSection(&g_log_cs);
}
const char *cl_dir(void) { return g_dir; }

/* ------------------------------------------------------------------ name table */
typedef struct { const char *name; void *fn; } NameEnt;
static NameEnt *g_all; static int g_nall;
static int g_pinned;

static void *find_fn(const char *nm) {
    for (int i = 0; i < g_nall; i++) if (strcmp(g_all[i].name, nm) == 0) return g_all[i].fn;
    return NULL;
}
static void scan_table(void) {
    char *base = (char *)g_main;
    IMAGE_DOS_HEADER *dh = (IMAGE_DOS_HEADER *)base;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + dh->e_lfanew);
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    size_t imgsz = nt->OptionalHeader.SizeOfImage;
    g_pinned = nt->FileHeader.TimeDateStamp == PIN_TIMESTAMP && imgsz == PIN_IMAGESIZE;
    g_all = (NameEnt *)calloc(20000, sizeof(NameEnt));
    for (int s = 0; s < nt->FileHeader.NumberOfSections; s++) {
        if (memcmp(sec[s].Name, ".data", 5) != 0) continue;
        uint64_t *q = (uint64_t *)(base + sec[s].VirtualAddress);
        size_t cnt = sec[s].Misc.VirtualSize / 8;
        for (size_t i = 0; i + 2 < cnt && g_nall < 20000; i++) {
            uint64_t np = q[i], fp = q[i + 1];
            if (np < (uint64_t)base || np >= (uint64_t)base + imgsz) continue;
            if (fp < (uint64_t)base || fp >= (uint64_t)base + imgsz) continue;
            const char *nm = (const char *)np;
            if (memcmp(nm, "gml_Script_", 11) != 0) continue;
            g_all[g_nall].name = nm + 11; g_all[g_nall].fn = (void *)fp; g_nall++;
        }
    }
}

/* ------------------------------------------------------------------ state */
static volatile LONG g_feat[CL_F_COUNT];
static volatile LONG g_pend;                       /* bit mask of CL_A_* */
static volatile LONG g_ticks, g_hardcore, g_hooks_ok;
static volatile DWORD g_last_tick;
static volatile LONG g_item_id = 15, g_item_amount = 99;
static void *volatile g_player;                    /* self of the last update_playerstats call */
static int g_in_tick;

static GmlFn o_speedmod, o_ups, o_cooldown, o_remove;
static GmlFn f_god, f_heal, f_gain, f_reveal, f_recipes, f_teleport, f_hardcore;
static void *g_hookaddr[4];

void cl_get_snapshot(ClSnapshot *s) {
    memset(s, 0, sizeof *s);
    s->have_player = g_last_tick && (GetTickCount() - g_last_tick) < 1500;
    s->hardcore = g_hardcore != 0;
    for (int i = 0; i < CL_F_COUNT; i++) s->toggles[i] = g_feat[i] != 0;
    s->hooks_ok = g_hooks_ok; s->hooks_total = 4; s->ticks = g_ticks;
    s->item_id = g_item_id; s->item_amount = g_item_amount;
}
int cl_feature_get(int id) { return (id >= 0 && id < CL_F_COUNT) ? g_feat[id] != 0 : 0; }
void cl_set_item(int id, int amount) { g_item_id = id; g_item_amount = amount; }

static const char *const k_fname_en[CL_F_COUNT] = { "God mode", "Unlimited items", "No cooldown", "Move speed x2" };
static const char *const k_fname_vi[CL_F_COUNT] = { "Bất tử", "Vật phẩm vô hạn", "Không hồi chiêu", "Tốc độ x2" };

void cl_feature_set(int id, int on) {
    if (id < 0 || id >= CL_F_COUNT) return;
    if (g_hardcore) { cl_overlay_toast("Locked: Hardcore save", "Bị khóa: save Hardcore"); return; }
    InterlockedExchange(&g_feat[id], on ? 1 : 0);
    char en[96], vi[96];
    snprintf(en, sizeof en, "%s: %s", k_fname_en[id], on ? "ON" : "OFF");
    snprintf(vi, sizeof vi, "%s: %s", k_fname_vi[id], on ? "BẬT" : "TẮT");
    cl_overlay_toast(en, vi);
    cl_log("feature %d -> %d", id, on);
}
void cl_feature_toggle(int id) { cl_feature_set(id, !cl_feature_get(id)); }
void cl_action(int id) {
    if (id < 0 || id >= CL_A_COUNT) return;
    if (g_hardcore) { cl_overlay_toast("Locked: Hardcore save", "Bị khóa: save Hardcore"); return; }
    if (!(g_last_tick && (GetTickCount() - g_last_tick) < 1500)) { cl_overlay_toast("Start or load a game first", "Hãy vào game trước"); return; }
    InterlockedOr(&g_pend, 1L << id);
}

/* ------------------------------------------------------------------ GML calls (game thread only) */
static RValue *call_gml(GmlFn fn, void *self, void *other, int argc, const double *nums) {
    static RValue res;                              /* only used from the game thread, inside tick() */
    RValue av[4]; RValue *ap[4];
    for (int i = 0; i < argc && i < 4; i++) { memset(&av[i], 0, sizeof av[i]); av[i].d = nums[i]; av[i].kind = 0; ap[i] = &av[i]; }
    memset(&res, 0, sizeof res); res.kind = 5;
    fn(self, other, &res, argc, ap);
    return &res;
}
static int read_god_flag(void *self) {              /* 1 / 0, -1 unknown */
    if (!g_pinned) return -1;
    int id = *(int *)((char *)g_main + RVA_GOD_VARID);
    void **vt = *(void ***)self;
    if (!vt) return -1;
    RValue *v = ((GetVarFn)vt[1])(self, id);
    if (!v || (v->kind & 0xffffff) != 13) return -1;
    return v->d != 0.0;
}

static void tick(void *self, void *other) {
    static DWORD last_hc_check, last_god_try;
    static int god_known = 0;                       /* state we believe the flag has when it cannot be read */
    InterlockedIncrement(&g_ticks);
    g_last_tick = GetTickCount();
    DWORD now = g_last_tick;

    if (f_hardcore && (!last_hc_check || now - last_hc_check > 1000)) {
        last_hc_check = now;
        RValue *r = call_gml(f_hardcore, self, other, 0, NULL);
        int hc = ((r->kind & 0xffffff) == 13 || (r->kind & 0xffffff) == 0) && r->d != 0.0;
        if (hc != g_hardcore) { g_hardcore = hc; cl_log("hardcore=%d", hc); }
    }
    if (g_hardcore) {
        for (int i = 0; i < CL_F_COUNT; i++) g_feat[i] = 0;
        g_pend = 0;
    }

    /* god mode: keep the game's own invincibility flag equal to the switch */
    if (f_god && (!last_god_try || now - last_god_try > 400)) {
        int want = g_feat[CL_F_GOD] != 0;
        int have = read_god_flag(self);
        if (have < 0) have = god_known;
        if (have != want) {
            last_god_try = now;
            call_gml(f_god, self, other, 0, NULL);
            god_known = !have;
            cl_log("god flag %d -> toggled (now %d)", have, god_known);
        }
    }

    LONG pend = InterlockedExchange(&g_pend, 0);
    if (!pend) return;
    if (pend & (1L << CL_A_HEAL)) {
        if (f_heal) { double a[2] = { 1000000.0, 0.0 }; call_gml(f_heal, self, other, 2, a); }
        cl_overlay_toast("Healed", "Đã hồi máu"); cl_log("action heal");
    }
    if (pend & (1L << CL_A_RESOURCES)) {
        if (f_gain) { double a[3] = { (double)g_item_id, (double)g_item_amount, 0.0 }; call_gml(f_gain, self, other, 3, a); }   /* 3rd arg 0 as the game's own callers pass; a missing 3rd arg breaks the save */
        cl_log("action resources id=%ld x%ld", g_item_id, g_item_amount);
    }
    if (pend & (1L << CL_A_REVEAL)) {
        if (f_reveal) call_gml(f_reveal, self, other, 0, NULL);
        cl_overlay_toast("Map revealed", "Đã hiện bản đồ"); cl_log("action reveal");
    }
    if (pend & (1L << CL_A_RECIPES)) {
        if (f_recipes) call_gml(f_recipes, self, other, 0, NULL);
        cl_overlay_toast("All recipes unlocked", "Đã mở khóa mọi công thức"); cl_log("action recipes");
    }
    if (pend & (1L << CL_A_TELEPORT)) {
        if (f_teleport) call_gml(f_teleport, self, other, 0, NULL);
        cl_log("action teleport");
    }
}

/* ------------------------------------------------------------------ detours */
static RValue *hk_speedmod(void *self, void *other, RValue *res, int argc, RValue **args) {
    int is_player = self && self == g_player;
    if (is_player && !g_in_tick) { g_in_tick = 1; tick(self, other); g_in_tick = 0; }
    RValue *r = o_speedmod(self, other, res, argc, args);
    if (is_player && g_feat[CL_F_SPEED2] && res && (res->kind & 0xffffff) == 0) res->d *= 2.0;
    return r;
}
static RValue *hk_ups(void *self, void *other, RValue *res, int argc, RValue **args) {
    g_player = self;
    return o_ups(self, other, res, argc, args);
}
static RValue *hk_cooldown(void *self, void *other, RValue *res, int argc, RValue **args) {
    if (g_feat[CL_F_NOCD] && !g_hardcore) { if (res) { res->d = 0.0; res->flags = 0; res->kind = 5; } return res; }
    return o_cooldown(self, other, res, argc, args);
}
static RValue *hk_remove(void *self, void *other, RValue *res, int argc, RValue **args) {
    if (g_feat[CL_F_UNLIM] && !g_hardcore) { if (res) { res->d = 1.0; res->flags = 0; res->kind = 0; } return res; }
    return o_remove(self, other, res, argc, args);
}

/* ------------------------------------------------------------------ hotkeys */
static int fg_is_game(void) {
    HWND h = GetForegroundWindow(); DWORD pid = 0;
    if (!h) return 0;
    GetWindowThreadProcessId(h, &pid);
    return pid == GetCurrentProcessId();
}
static DWORD WINAPI hotkey_thread(LPVOID p) {
    (void)p;
    static const int keys[] = { VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, VK_F6, VK_F7, VK_F8, VK_F9, VK_F10, VK_INSERT };
    int prev[11] = {0};
    for (;;) {
        int fg = fg_is_game() && !(GetAsyncKeyState(VK_MENU) & 0x8000);
        for (int i = 0; i < 11; i++) {
            int down = fg && (GetAsyncKeyState(keys[i]) & 0x8000) != 0;
            if (down && !prev[i]) {
                switch (i) {
                case 0: cl_feature_toggle(CL_F_GOD); break;
                case 1: cl_action(CL_A_HEAL); break;
                case 2: cl_action(CL_A_RESOURCES); break;
                case 3: cl_feature_toggle(CL_F_UNLIM); break;
                case 4: cl_feature_toggle(CL_F_NOCD); break;
                case 5: cl_feature_toggle(CL_F_SPEED2); break;
                case 6: cl_action(CL_A_REVEAL); break;
                case 7: cl_action(CL_A_RECIPES); break;
                case 8: cl_action(CL_A_TELEPORT); break;
                default: cl_overlay_toggle_menu(); break;
                }
            }
            prev[i] = down;
        }
        Sleep(15);
    }
    return 0;
}

/* ------------------------------------------------------------------ init */
static int hook_one(const char *name, void *det, void **orig, int slot) {
    void *a = find_fn(name);
    if (!a) { cl_log("hook %s: NOT FOUND", name); return 0; }
    if (MH_CreateHook(a, det, orig) != MH_OK || MH_EnableHook(a) != MH_OK) { cl_log("hook %s: MinHook failed", name); return 0; }
    g_hookaddr[slot] = a;
    cl_log("hook %s at %p (rva %llx)", name, a, (unsigned long long)((char *)a - (char *)g_main));
    return 1;
}

static DWORD WINAPI init_thread(LPVOID p) {
    (void)p;
    Sleep(1500);                                      /* let the game start its own threads first */
    cl_log("Crashlands trainer v%s, base=%p", CL_TRAINER_VERSION, (void *)g_main);
    scan_table();
    cl_log("name table: %d scripts, pinned build %s", g_nall, g_pinned ? "yes" : "NO (god-mode flag read disabled)");
    f_god = (GmlFn)find_fn("db_god_mode");
    f_heal = (GmlFn)find_fn("heal");
    f_gain = (GmlFn)find_fn("gain_item");
    f_reveal = (GmlFn)find_fn("db_revealmap");
    f_recipes = (GmlFn)find_fn("db_unlock_all_recipes");
    f_teleport = (GmlFn)find_fn("db_teleport");
    f_hardcore = (GmlFn)find_fn("campaign_is_hardcore");
    cl_log("functions: god=%p heal=%p gain=%p reveal=%p recipes=%p teleport=%p hardcore=%p", (void *)f_god, (void *)f_heal, (void *)f_gain,
           (void *)f_reveal, (void *)f_recipes, (void *)f_teleport, (void *)f_hardcore);
    if (MH_Initialize() != MH_OK) { cl_log("MH_Initialize failed"); return 0; }
    g_hooks_ok += hook_one("update_playerstats", (void *)hk_ups, (void **)&o_ups, 0);
    g_hooks_ok += hook_one("status_speedmod", (void *)hk_speedmod, (void **)&o_speedmod, 1);
    g_hooks_ok += hook_one("put_item_on_cooldown", (void *)hk_cooldown, (void **)&o_cooldown, 2);
    g_hooks_ok += hook_one("remove_item_from_inventory", (void *)hk_remove, (void **)&o_remove, 3);
    cl_overlay_start();
    CreateThread(NULL, 0, hotkey_thread, NULL, 0, NULL);
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r) {
    (void)r;
    if (why == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        InitializeCriticalSection(&g_log_cs);
        g_main = GetModuleHandleW(NULL);
        GetModuleFileNameA(NULL, g_dir, MAX_PATH);
        char *s = strrchr(g_dir, '\\'); if (s) *s = 0;
        snprintf(g_logpath, sizeof g_logpath, "%s\\cl_trainer.log", g_dir);
        DeleteFileA(g_logpath);
        CreateThread(NULL, 0, init_thread, NULL, 0, NULL);
    }
    return TRUE;
}
