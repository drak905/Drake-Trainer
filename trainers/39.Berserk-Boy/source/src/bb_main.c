/*
 *  Berserk Boy trainer - winmm.dll proxy (x64).
 *
 *  Berserk Boy (GOG build, exe 0.0.6.3, GameMaker YYC) keeps all GML code inside "BERSERK BOY.exe".  The exe holds a table of
 *  (name pointer, function pointer, data) triples for every gml_Script_* and gml_Object_*_<Event>; this DLL finds the functions
 *  by NAME at run time and hooks them with MinHook.  Nothing is written to disk besides bb_trainer.log / bb_trainer.ini / bb_trainer_ui.ini.
 *
 *  YYC script signature:  RValue *fn(CInstance *self, CInstance *other, RValue *result, int argc, RValue **args)
 *  YYC event signature:   void fn(CInstance *self, CInstance *other)
 *
 *  The game's state (hp, mp, ep, lives, money, ...) is one GML ds_map, global._data_map.  It is read and written with the game's own
 *  ds_map_find_value / ds_map_set, called through the runner's legacy-call helper (rva pinned below).
 *
 *  Game-thread rule: every GML call happens inside the hook of gml_Object_PlayerObj_Step_0 (once per frame while a player exists)
 *  or inside the kinematic move hook.  The overlay thread and the hotkey thread only flip flags.
 *  Never called: anything about saving, achievements, Steam / GOG, debug menu, GMLive.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "MinHook.h"
#include "bb_trainer.h"

typedef struct RValue { union { double d; int64_t i; void *p; }; uint32_t flags; uint32_t kind; } RValue;
typedef RValue *(*GmlFn)(void *self, void *other, RValue *res, int argc, RValue **args);
typedef RValue *(*VarFn)(void *inst, int id);
typedef RValue *(*LegacyFn)(void *self, void *other, RValue *res, int argc, int id, RValue **args);

/* pinned to BERSERK BOY.exe 0.0.6.3 (PE timestamp / SizeOfImage); the by-name hooks work on other builds, the RVAs below do not */
#define PIN_TIMESTAMP    0x66b5eca8u
#define PIN_IMAGESIZE    0x249c000u
#define RVA_GLOBAL_INST  0x2080690u       /* g_pGlobal: the "global" instance */
#define RVA_CALL_LEGACY  0x14b6080u       /* call_legacy(self, other, result, argc, fn_id, RValue **args) for built-in GML functions */

#define MONEY_CAP 9999999

static char g_dir[MAX_PATH], g_logpath[MAX_PATH];
static CRITICAL_SECTION g_log_cs;
static char *g_base; static size_t g_imgsz;
static int g_supported;

void bb_log(const char *fmt, ...) {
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
const char *bb_dir(void) { return g_dir; }

/* ------------------------------------------------------------------ name + variable tables */
typedef struct { const char *name; void *fn; } NameEnt;
static NameEnt *g_all; static int g_nall;

static void *find_fn(const char *nm) {
    for (int i = 0; i < g_nall; i++) if (strcmp(g_all[i].name, nm) == 0) return g_all[i].fn;
    return NULL;
}
static void scan_names(void) {
    IMAGE_DOS_HEADER *dh = (IMAGE_DOS_HEADER *)g_base;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(g_base + dh->e_lfanew);
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    g_imgsz = nt->OptionalHeader.SizeOfImage;
    g_supported = nt->FileHeader.TimeDateStamp == PIN_TIMESTAMP && g_imgsz == PIN_IMAGESIZE;
    g_all = (NameEnt *)calloc(20000, sizeof(NameEnt));
    for (int s = 0; s < nt->FileHeader.NumberOfSections; s++) {
        if (memcmp(sec[s].Name, ".data", 5) != 0) continue;
        uint64_t *q = (uint64_t *)(g_base + sec[s].VirtualAddress);
        size_t cnt = sec[s].Misc.VirtualSize / 8;
        for (size_t i = 0; i + 2 < cnt && g_nall < 20000; i++) {
            uint64_t np = q[i], fp = q[i + 1];
            if (np < (uint64_t)g_base || np >= (uint64_t)g_base + g_imgsz) continue;
            if (fp < (uint64_t)g_base || fp >= (uint64_t)g_base + g_imgsz) continue;
            const char *nm = (const char *)np;
            if (memcmp(nm, "gml_Script_", 11) != 0 && memcmp(nm, "gml_Object_", 11) != 0) continue;
            g_all[g_nall].name = nm; g_all[g_nall].fn = (void *)fp; g_nall++;
        }
    }
}
/* id slots: 16-byte entries { const char *name; int32 id; pad } in .data (id == -1 until the runner assigns it).
 * Used for instance / global variable ids and for built-in function ids. Results are cached. */
static int *find_slot(const char *name) {
    IMAGE_DOS_HEADER *dh = (IMAGE_DOS_HEADER *)g_base;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(g_base + dh->e_lfanew);
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (int s = 0; s < nt->FileHeader.NumberOfSections; s++) {
        if (memcmp(sec[s].Name, ".data", 5) != 0) continue;
        uint64_t *q = (uint64_t *)(g_base + sec[s].VirtualAddress);
        size_t cnt = sec[s].Misc.VirtualSize / 8;
        for (size_t i = 0; i + 1 < cnt; i++) {
            uint64_t np = q[i];
            if (np < (uint64_t)g_base || np >= (uint64_t)g_base + g_imgsz) continue;
            uint64_t nx = q[i + 1];
            if ((nx >> 32) != 0) continue;
            if ((uint32_t)nx != 0xffffffffu && (uint32_t)nx > 0x100000u) continue;
            if (strcmp((const char *)np, name) != 0) continue;
            return (int *)&q[i + 1];
        }
    }
    return NULL;
}
typedef struct { const char *name; int *slot; } SlotCache;
static SlotCache g_sc[48]; static int g_nsc;
static int slot_id(const char *name) {                       /* -1 = not known (yet) */
    for (int i = 0; i < g_nsc; i++) if (g_sc[i].name == name) return g_sc[i].slot ? *g_sc[i].slot : -1;
    int *s = find_slot(name);
    if (g_nsc < 48) { g_sc[g_nsc].name = name; g_sc[g_nsc].slot = s; g_nsc++; }   /* name literals only: pointer compare */
    return s ? *s : -1;
}

static int rd(const void *p, void *buf, size_t n) {
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), p, buf, n, &got) && got == n;
}
static void *global_inst(void) { return g_supported ? *(void **)(g_base + RVA_GLOBAL_INST) : NULL; }
static RValue *get_var(void *inst, int id, int create) {
    void **vt = NULL;
    if (!inst || id < 0 || !rd(inst, &vt, 8) || !vt) return NULL;
    void *fn = NULL; if (!rd(vt + (create ? 2 : 1), &fn, 8) || !fn) return NULL;
    return ((VarFn)fn)(inst, id);
}
static int rv_num(const RValue *v, double *out) {          /* 1 when the RValue holds a number or bool */
    if (!v) return 0;
    unsigned k = v->kind & 0xffffff;
    if (k == 0 || k == 13) { *out = v->d; return 1; }
    if (k == 7 || k == 10) { *out = (double)v->i; return 1; }
    return 0;
}
static int var_num(void *inst, const char *name, double *out) {
    int id = slot_id(name); if (id < 0) return 0;
    RValue *v = get_var(inst, id, 0);
    return rv_num(v, out);
}
static int var_set_num(void *inst, const char *name, double val) {   /* keeps the variable's kind */
    int id = slot_id(name); if (id < 0) return 0;
    RValue *v = get_var(inst, id, 0);
    double dummy; if (!rv_num(v, &dummy)) return 0;
    unsigned k = v->kind & 0xffffff;
    if (k == 7 || k == 10) v->i = (int64_t)val; else v->d = val;
    return 1;
}

/* ------------------------------------------------------------------ built-in GML functions (ds_map_*) */
static RValue make_real(double d) { RValue v; memset(&v, 0, sizeof v); v.d = d; v.kind = 0; return v; }
typedef struct { char *key; RValue rv; } StrCache;
static StrCache g_strc[24]; static int g_nstrc;
static RValue key_str(const char *s) {                       /* ref-counted so the game never frees it; cached so nothing leaks per call */
    for (int i = 0; i < g_nstrc; i++) if (strcmp(g_strc[i].key, s) == 0) return g_strc[i].rv;
    RValue v; memset(&v, 0, sizeof v);
    size_t n = strlen(s);
    char *t = (char *)malloc(n + 1); memcpy(t, s, n + 1);
    struct { char *text; int ref; int len; } *rs = calloc(1, 16);
    rs->text = t; rs->ref = 0x40000000; rs->len = (int)n | 0x80000000;
    v.p = rs; v.kind = 1;
    if (g_nstrc < 24) { g_strc[g_nstrc].key = _strdup(s); g_strc[g_nstrc].rv = v; g_nstrc++; }
    return v;
}
static RValue bi_call(void *self, const char *fname, int argc, RValue *vals) {
    RValue res; memset(&res, 0, sizeof res); res.kind = 5;
    int id = slot_id(fname);
    if (id < 0 || !g_supported) return res;
    RValue *ap[4]; for (int i = 0; i < argc && i < 4; i++) ap[i] = &vals[i];
    ((LegacyFn)(g_base + RVA_CALL_LEGACY))(self, self, &res, argc, id, ap);
    return res;
}
static double datamap_id(void) {
    double d;
    if (!var_num(global_inst(), "_data_map", &d)) return -1;
    return d;
}
static int ds_get(void *self, double map, const char *key, double *out) {
    if (map < 0) return 0;
    RValue a[2] = { make_real(map), key_str(key) };
    RValue r = bi_call(self, "ds_map_find_value", 2, a);
    return rv_num(&r, out);
}
static double ds_get_map(void *self, double map, const char *key) {      /* nested map id, -1 if absent */
    double d; return ds_get(self, map, key, &d) ? d : -1;
}
static void ds_set(void *self, double map, const char *key, double val) {
    if (map < 0) return;
    RValue a[3] = { make_real(map), key_str(key), make_real(val) };
    bi_call(self, "ds_map_set", 3, a);
}
static void ds_set_realkey(void *self, double map, double key, double val) {
    if (map < 0) return;
    RValue a[3] = { make_real(map), make_real(key), make_real(val) };
    bi_call(self, "ds_map_set", 3, a);
}

/* ------------------------------------------------------------------ state */
static volatile LONG g_feat[BB_F_COUNT];
static volatile LONG g_pend;                       /* bit mask of BB_A_* */
static volatile LONG g_ticks, g_hooks_ok, g_money_step = 10000;
static volatile DWORD g_last_tick;
static void *volatile g_player;                    /* self of PlayerObj_Step_0 */
static volatile LONG g_hp = -1, g_mp = -1, g_ep = -1, g_lives = -1, g_money = -1;

static void (*o_pstep)(void *, void *);
static GmlFn o_harm, o_move;
static GmlFn f_heal, f_mpfull;
#define NHOOK 3
static void *g_hookaddr[NHOOK];

void bb_get_snapshot(BbSnapshot *s) {
    memset(s, 0, sizeof *s);
    s->have_player = g_last_tick && (GetTickCount() - g_last_tick) < 1500;
    s->supported = g_supported;
    for (int i = 0; i < BB_F_COUNT; i++) s->toggles[i] = g_feat[i] != 0;
    s->hooks_ok = g_hooks_ok; s->hooks_total = NHOOK; s->ticks = g_ticks;
    s->hp = g_hp; s->mp = g_mp; s->ep = g_ep; s->lives = g_lives; s->money = g_money; s->money_step = g_money_step;
}
int bb_feature_get(int id) { return (id >= 0 && id < BB_F_COUNT) ? g_feat[id] != 0 : 0; }
void bb_set_money_step(int n) { if (n < 1) n = 1; if (n > MONEY_CAP) n = MONEY_CAP; g_money_step = n; }

static const char *const k_fname_en[BB_F_COUNT] = { "God mode", "Unlimited money", "Move speed x2", "Unlimited jump", "Unlimited lives / energy / berserk" };
static const char *const k_fname_vi[BB_F_COUNT] = { "Bất tử", "Tiền vô hạn", "Tốc độ chạy x2", "Nhảy vô hạn", "Mạng / năng lượng / berserk vô hạn" };

void bb_feature_set(int id, int on) {
    if (id < 0 || id >= BB_F_COUNT) return;
    InterlockedExchange(&g_feat[id], on ? 1 : 0);
    char en[96], vi[96];
    snprintf(en, sizeof en, "%s: %s", k_fname_en[id], on ? "ON" : "OFF");
    snprintf(vi, sizeof vi, "%s: %s", k_fname_vi[id], on ? "BẬT" : "TẮT");
    bb_overlay_toast(en, vi);
    bb_log("feature %d -> %d", id, on);
}
void bb_feature_toggle(int id) { bb_feature_set(id, !bb_feature_get(id)); }
void bb_action(int id) {
    if (id < 0 || id >= BB_A_COUNT) return;
    if (!(g_last_tick && (GetTickCount() - g_last_tick) < 1500)) { bb_overlay_toast("Start or load a game first", "Hãy vào game trước"); return; }
    InterlockedOr(&g_pend, 1L << id);
}

/* ------------------------------------------------------------------ GML calls (game thread only) */
static void call_script(GmlFn fn, void *self) {
    if (!fn) return;
    RValue res; memset(&res, 0, sizeof res); res.kind = 5;
    fn(self, self, &res, 0, NULL);
}

#ifdef BB_DEV
/* dev build only (never shipped): bb_cmd.txt lines, executed on the game thread once per frame:
 *   call NAME [num ...]    call a script by name (with or without gml_Script_) on the player
 *   get NAME | set NAME V  player variable;  gget / gset NAME [V]  global variable;  dsget KEY | dsset KEY V  save-map entry */
static void dev_cmds(void *self) {
    static char path[MAX_PATH];
    if (!path[0]) snprintf(path, sizeof path, "%s\\bb_cmd.txt", g_dir);
    FILE *f = fopen(path, "rb"); if (!f) return;
    char buf[4096]; size_t nr = fread(buf, 1, sizeof buf - 1, f); fclose(f); buf[nr] = 0; DeleteFileA(path);
    char *lsv = NULL;
    for (char *line = strtok_s(buf, "\r\n", &lsv); line; line = strtok_s(NULL, "\r\n", &lsv)) {
        char *tok[10]; int nt = 0; char *sv = NULL;
        for (char *t = strtok_s(line, " ", &sv); t && nt < 10; t = strtok_s(NULL, " ", &sv)) tok[nt++] = t;
        if (!nt) continue;
        double d = 0;
        if (!strcmp(tok[0], "call") && nt >= 2) {
            char full[300]; snprintf(full, sizeof full, "gml_Script_%s", tok[1]);
            GmlFn fn = (GmlFn)find_fn(full); if (!fn) fn = (GmlFn)find_fn(tok[1]);
            if (!fn) { bb_log("DEV call %s: unknown", tok[1]); continue; }
            RValue av[6]; RValue *ap[6]; int ac = 0;
            for (int i = 2; i < nt && ac < 6; i++) { memset(&av[ac], 0, sizeof(RValue)); av[ac].d = atof(tok[i]); ap[ac] = &av[ac]; ac++; }
            RValue res; memset(&res, 0, sizeof res); res.kind = 5;
            fn(self, self, &res, ac, ap);
            bb_log("DEV call %s argc=%d -> kind %u val %g", tok[1], ac, res.kind & 0xffffff, res.d);
        } else if (!strcmp(tok[0], "pos")) { float xy[2] = {0, 0}; rd((char *)self + 0xE8, xy, 8); bb_log("DEV pos x %.2f y %.2f", xy[0], xy[1]); }
        else if (!strcmp(tok[0], "get") && nt >= 2) { bb_log("DEV get %s = %s %g", tok[1], var_num(self, tok[1], &d) ? "num" : "n/a", d); }
        else if (!strcmp(tok[0], "set") && nt >= 3) { bb_log("DEV set %s = %s", tok[1], var_set_num(self, tok[1], atof(tok[2])) ? "ok" : "failed"); }
        else if (!strcmp(tok[0], "gget") && nt >= 2) { bb_log("DEV gget %s = %s %g", tok[1], var_num(global_inst(), tok[1], &d) ? "num" : "n/a", d); }
        else if (!strcmp(tok[0], "gset") && nt >= 3) { bb_log("DEV gset %s = %s", tok[1], var_set_num(global_inst(), tok[1], atof(tok[2])) ? "ok" : "failed"); }
        else if (!strcmp(tok[0], "dsget") && nt >= 2) { double mp = datamap_id(); bb_log("DEV dsget %s = %s %g (map %g)", tok[1], ds_get(self, mp, tok[1], &d) ? "num" : "n/a", d, mp); }
        else if (!strcmp(tok[0], "dsset") && nt >= 3) { ds_set(self, datamap_id(), tok[1], atof(tok[2])); bb_log("DEV dsset %s = %s", tok[1], tok[2]); }
    }
}
#endif

static void tick(void *self) {
    static int n;
#ifdef BB_DEV
    dev_cmds(self);
#endif
    InterlockedIncrement(&g_ticks);
    g_last_tick = GetTickCount();
    if (!g_supported) return;
    n++;
    double map = datamap_id();
    if (map < 0) return;                           /* no save loaded yet (menus) */

    if (n % 6 == 0) {                              /* snapshot for the overlay */
        double d;
        g_hp    = ds_get(self, map, "hp", &d)    ? (LONG)d : -1;
        g_mp    = ds_get(self, map, "mp", &d)    ? (LONG)d : -1;
        g_ep    = ds_get(self, map, "ep", &d)    ? (LONG)d : -1;
        g_lives = ds_get(self, map, "lives", &d) ? (LONG)d : -1;
        g_money = ds_get(self, map, "bank_money", &d) ? (LONG)d : -1;
    }
    if (g_feat[BB_F_UNLIM_MONEY] && n % 15 == 0 && g_money >= 0 && g_money < MONEY_CAP) ds_set(self, map, "bank_money", MONEY_CAP);
    if (g_feat[BB_F_UNLIM_LIVES] && n % 15 == 0) {
        if (g_lives >= 0 && g_lives < 99) ds_set(self, map, "lives", 99);
        if (g_ep >= 0 && g_ep < 100) ds_set(self, map, "ep", 100);
        call_script(f_mpfull, self);
    }

    LONG pend = InterlockedExchange(&g_pend, 0);
    if (!pend) return;
    if (pend & (1L << BB_A_REFILL)) {
        call_script(f_heal, self); call_script(f_mpfull, self); ds_set(self, map, "ep", 100);
        bb_overlay_toast("Health, energy and berserk refilled", "Đã hồi đầy máu, năng lượng và berserk"); bb_log("action refill");
    }
    if (pend & (1L << BB_A_MONEY)) {
        double m = 0; ds_get(self, map, "bank_money", &m);
        m += g_money_step; if (m > MONEY_CAP) m = MONEY_CAP;
        ds_set(self, map, "bank_money", m);
        char en[64], vi[64]; snprintf(en, sizeof en, "Money +%ld", (long)g_money_step); snprintf(vi, sizeof vi, "Tiền +%ld", (long)g_money_step);
        bb_overlay_toast(en, vi); bb_log("action money -> %g", m);
    }
    if (pend & (1L << BB_A_WORLDS)) {
        double gp = ds_get_map(self, map, "game_progress");
        double wu = gp >= 0 ? ds_get_map(self, gp, "worlds_unlocked") : -1;
        if (wu >= 0) { for (int w = 1; w <= 5; w++) ds_set_realkey(self, wu, w, 1); bb_overlay_toast("All worlds unlocked (save)", "Đã mở khóa mọi thế giới (save)"); }
        else bb_overlay_toast("Worlds table not found", "Không tìm thấy bảng thế giới");
        bb_log("action worlds gp=%g wu=%g", gp, wu);
    }
}

/* ------------------------------------------------------------------ detours */
static void hk_pstep(void *self, void *other) {
    g_player = self;
    tick(self);
    o_pstep(self, other);
}
/* god mode: the player takes no damage (enemy hits, spikes, projectiles all go through player_harm) */
static RValue *hk_harm(void *self, void *other, RValue *res, int argc, RValue **args) {
    if (g_feat[BB_F_GOD] && self == g_player && g_player) {
        static int dbg_harm;
        if (dbg_harm < 12) { bb_log("god mode: player_harm blocked (argc %d)", argc); dbg_harm++; }
        if (res) { res->d = 0.0; res->flags = 0; res->kind = 5; }
        return res;
    }
    return o_harm(self, other, res, argc, args);
}
/* plat_phys_kinematic_do_movement(hspd, vspd, resolver): the player's move step.  speed x2 and unlimited jump act here. */
static RValue *hk_move(void *self, void *other, RValue *res, int argc, RValue **args) {
    if (self && self == g_player && argc >= 2 && g_supported && (g_feat[BB_F_SPEED2] || g_feat[BB_F_JUMP])) {
        RValue *a0 = NULL, *a1 = NULL;
        if (rd(args, &a0, 8) && rd(args + 1, &a1, 8) && a0 && a1 && (a0->kind & 0xffffff) == 0 && (a1->kind & 0xffffff) == 0) {
            static int dbg_move, dbg_jump;
            double st = -1, jp = 0, js = 0, hs = 0;
            var_num(self, "plat_state", &st);
            if (g_feat[BB_F_SPEED2] && (st == 0 || st == 1)) {
                if (a0->d != 0.0 && dbg_move < 8) { var_num(self, "plat_phys_hspd", &hs); bb_log("move: state %g arg0 %g (hspd var %g) arg1 %g -> arg0 x2", st, a0->d, hs, a1->d); dbg_move++; }
                a0->d *= 2.0;
            }
            if (g_feat[BB_F_JUMP] && st == 1 && var_num(self, "plat_input_jump_pressed", &jp) && jp != 0.0 && var_num(self, "plat_character_jump_speed", &js) && js > 0.0) {
                if (dbg_jump < 8) { bb_log("air jump: vspd arg %g -> %g", a1->d, -js); dbg_jump++; }
                a1->d = -js;
                var_set_num(self, "plat_phys_vspd", -js);
            }
        }
    }
    return o_move(self, other, res, argc, args);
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
    static const int keys[] = { VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, VK_F6, VK_F7, VK_F8, VK_F10, VK_INSERT };
    int prev[10] = {0};
    for (;;) {
        int fg = fg_is_game() && !(GetAsyncKeyState(VK_MENU) & 0x8000);
        for (int i = 0; i < 10; i++) {
            int down = fg && (GetAsyncKeyState(keys[i]) & 0x8000) != 0;
            if (down && !prev[i]) {
                switch (i) {
                case 0: bb_feature_toggle(BB_F_GOD); break;
                case 1: bb_action(BB_A_REFILL); break;
                case 2: bb_action(BB_A_MONEY); break;
                case 3: bb_feature_toggle(BB_F_UNLIM_MONEY); break;
                case 4: bb_feature_toggle(BB_F_SPEED2); break;
                case 5: bb_feature_toggle(BB_F_JUMP); break;
                case 6: bb_feature_toggle(BB_F_UNLIM_LIVES); break;
                case 7: bb_action(BB_A_WORLDS); break;
                default: bb_overlay_toggle_menu(); break;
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
    if (!a) { bb_log("hook %s: NOT FOUND", name); return 0; }
    if (MH_CreateHook(a, det, orig) != MH_OK || MH_EnableHook(a) != MH_OK) { bb_log("hook %s: MinHook failed", name); return 0; }
    g_hookaddr[slot] = a;
    bb_log("hook %s at %p (rva %llx)", name, a, (unsigned long long)((char *)a - g_base));
    return 1;
}

static DWORD WINAPI init_thread(LPVOID p) {
    (void)p;
    Sleep(1500);                                      /* let the game start its own threads first */
    g_base = (char *)GetModuleHandleW(NULL);
    bb_log("Berserk Boy trainer v%s, base=%p", BB_TRAINER_VERSION, (void *)g_base);
    scan_names();
    bb_log("name table: %d functions, pinned build %s", g_nall, g_supported ? "yes" : "NO (hooks and features disabled)");
    f_heal   = (GmlFn)find_fn("gml_Script_player_heal_full");
    f_mpfull = (GmlFn)find_fn("gml_Script_player_mp_full");
    bb_log("functions: heal=%p mp_full=%p", (void *)f_heal, (void *)f_mpfull);
    if (MH_Initialize() != MH_OK) { bb_log("MH_Initialize failed"); return 0; }
    if (g_supported) {
        g_hooks_ok += hook_one("gml_Object_PlayerObj_Step_0", (void *)hk_pstep, (void **)&o_pstep, 0);
        g_hooks_ok += hook_one("gml_Script_player_harm", (void *)hk_harm, (void **)&o_harm, 1);
        g_hooks_ok += hook_one("gml_Script_plat_phys_kinematic_do_movement", (void *)hk_move, (void **)&o_move, 2);
    }
    bb_overlay_start();
    CreateThread(NULL, 0, hotkey_thread, NULL, 0, NULL);
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r) {
    (void)r;
    if (why == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        InitializeCriticalSection(&g_log_cs);
        GetModuleFileNameA(NULL, g_dir, MAX_PATH);
        char *s = strrchr(g_dir, '\\'); if (s) *s = 0;
        snprintf(g_logpath, sizeof g_logpath, "%s\\bb_trainer.log", g_dir);
        DeleteFileA(g_logpath);
        CreateThread(NULL, 0, init_thread, NULL, 0, NULL);
    }
    return TRUE;
}
