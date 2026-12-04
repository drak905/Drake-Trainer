/*
 * Guacamelee! 2 - in-game trainer (dinput8.dll proxy, x64, D3D11 + Dear ImGui overlay).
 *
 * No game file is modified on disk.  Everything is resolved at run time from byte signatures
 * and from the engine's own console-variable registry (name -> address), and degrades
 * gracefully (feature greyed out) when something is not found.  Every feature starts OFF.
 * The trainer never calls or hooks Epic Online Services.
 *
 *   God mode        console bool g_playersInvincible
 *   Infinite stamina console bool g_infiniteMana (attack costs are skipped)
 *   Unlimited jump  console bool g_debugFly ("infinite double jump")
 *   Add money       GainCurrency(amount, type)  type 0 = Gold, 1 = Platinum (cap 99,999 inside the game)
 *   Unlimited money hook of SpendCurrency(amount, type) + gold kept at the cap
 *   Speed xN        hook of Character::GetMoveSpeed (players only)
 *   One-hit kill    hook of the damage routine (hit info of non-player characters)
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdarg.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "MinHook.h"
#include "g2_trainer.h"

/* ------------------------------------------------------------------------------------------ */
/* logging                                                                                      */
/* ------------------------------------------------------------------------------------------ */
static char g_dir[MAX_PATH];
/* All file output uses plain Win32 handles, never C stdio: when the game quits, the C runtime closes its
 * streams while our threads may still run, and a stdio call on a closed stream is a fast-fail (crash). */
static HANDLE g_log = INVALID_HANDLE_VALUE;

static void file_put(const char *path, const void *data, size_t n, int append)
{
    HANDLE h = CreateFileA(path, append ? FILE_APPEND_DATA : GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, append ? OPEN_ALWAYS : CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD w;
    WriteFile(h, data, (DWORD)n, &w, NULL);
    CloseHandle(h);
}
static size_t file_get(const char *path, char *buf, size_t max)
{
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    DWORD r = 0;
    if (!ReadFile(h, buf, (DWORD)(max - 1), &r, NULL)) r = 0;
    CloseHandle(h);
    buf[r] = 0;
    return r;
}

void g2_log(const char *fmt, ...)
{
    if (g_log == INVALID_HANDLE_VALUE) return;
    char buf[700];
    int k = snprintf(buf, sizeof buf, "[%8lu] ", (unsigned long)GetTickCount());
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf + k, sizeof buf - k - 2, fmt, ap);
    va_end(ap);
    size_t n = strlen(buf);
    buf[n++] = '\n';
    DWORD w;
    WriteFile(g_log, buf, (DWORD)n, &w, NULL);      /* one WriteFile per line: atomic enough across threads */
}
#define LOG(...) g2_log(__VA_ARGS__)
const char *g2_dir(void) { return g_dir; }

/* ------------------------------------------------------------------------------------------ */
/* pattern scanner                                                                              */
/* ------------------------------------------------------------------------------------------ */
typedef struct { uint8_t *base; size_t size; char name[9]; DWORD chr; } Sect;
static Sect g_sect[16];
static int g_nsect;
static uint8_t *g_imgBase;

static void init_sections(void)
{
    g_imgBase = (uint8_t *)GetModuleHandleA(NULL);
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)g_imgBase;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(g_imgBase + dos->e_lfanew);
    IMAGE_SECTION_HEADER *sh = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections && g_nsect < 16; i++) {
        Sect *s = &g_sect[g_nsect++];
        s->base = g_imgBase + sh[i].VirtualAddress;
        s->size = sh[i].Misc.VirtualSize;
        memcpy(s->name, sh[i].Name, 8);
        s->name[8] = 0;
        s->chr = sh[i].Characteristics;
    }
}

static int in_data(const void *p)
{
    for (int i = 0; i < g_nsect; i++)
        if ((g_sect[i].chr & IMAGE_SCN_MEM_WRITE) && (uint8_t *)p >= g_sect[i].base && (uint8_t *)p < g_sect[i].base + g_sect[i].size) return 1;
    return 0;
}

static int readable(const void *p, size_t n)
{
    MEMORY_BASIC_INFORMATION mbi;
    if (!p || !VirtualQuery(p, &mbi, sizeof mbi)) return 0;
    if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS))) return 0;
    return (uint8_t *)p + n <= (uint8_t *)mbi.BaseAddress + mbi.RegionSize;
}

/* sig: "55 8B ?? EC" -> number of matches in executable sections, first match in *out */
static int sig_scan(const char *sig, uint8_t **out)
{
    uint8_t pat[128], msk[128];
    int n = 0;
    const char *p = sig;
    while (*p && n < 128) {
        while (*p == ' ') p++;
        if (!*p) break;
        if (p[0] == '?') { pat[n] = 0; msk[n++] = 0; p += (p[1] == '?') ? 2 : 1; }
        else {
            char hx[3] = {p[0], p[1], 0};
            pat[n] = (uint8_t)strtoul(hx, NULL, 16);
            msk[n++] = 1;
            p += 2;
        }
    }
    int count = 0;
    *out = NULL;
    for (int s = 0; s < g_nsect; s++) {
        if (!(g_sect[s].chr & IMAGE_SCN_MEM_EXECUTE)) continue;
        uint8_t *b = g_sect[s].base;
        size_t sz = g_sect[s].size;
        if (sz < (size_t)n) continue;
        for (size_t i = 0; i + n <= sz; i++) {
            if (b[i] != pat[0] && msk[0]) continue;
            int ok = 1;
            for (int k = 1; k < n; k++) if (msk[k] && b[i + k] != pat[k]) { ok = 0; break; }
            if (ok) { if (!count) *out = b + i; count++; }
        }
    }
    return count;
}

/* console bool by name: registration is  lea r8,[name] ; mov [rsp+20h],rax ; lea rdx,[var] ; call Add_bool */
static uint8_t *console_bool(const char *name)
{
    size_t nl = strlen(name);
    for (int s = 0; s < g_nsect; s++) {
        if (g_sect[s].chr & IMAGE_SCN_MEM_EXECUTE) continue;
        uint8_t *b = g_sect[s].base;
        for (size_t i = 1; i + nl + 1 <= g_sect[s].size; i++) {
            if (b[i - 1] != 0 || b[i] != (uint8_t)name[0] || memcmp(b + i, name, nl + 1) != 0) continue;
            uint8_t *str = b + i;
            for (int t = 0; t < g_nsect; t++) {
                if (!(g_sect[t].chr & IMAGE_SCN_MEM_EXECUTE)) continue;
                uint8_t *c = g_sect[t].base;
                for (size_t j = 0; j + 48 <= g_sect[t].size; j++) {
                    if (c[j] != 0x4C || c[j + 1] != 0x8D || c[j + 2] != 0x05) continue;
                    if (c + j + 7 + *(int32_t *)(c + j + 3) != str) continue;
                    for (int k = 7; k < 40; k++)
                        if (c[j + k] == 0x48 && c[j + k + 1] == 0x8D && c[j + k + 2] == 0x15) {
                            uint8_t *v = c + j + k + 7 + *(int32_t *)(c + j + k + 3);
                            if (in_data(v)) return v;
                        }
                }
            }
        }
    }
    return NULL;
}

/* ------------------------------------------------------------------------------------------ */
/* game bindings (all resolved at run time)                                                     */
/* ------------------------------------------------------------------------------------------ */
typedef void (*FnGain)(int amount, int type);
typedef uint64_t (*FnUpdate)(void *self, float dt);
typedef float (*FnMoveSpeed)(void *self);
typedef uint64_t (*FnDamage)(void *self, void *a, void *b, float *hit);

static volatile uint8_t *v_god, *v_mana, *v_fly, *v_dbgmenu;
static volatile int32_t *v_cur;            /* currency array: [0] gold, [1] platinum, ... */
static FnGain f_gain, o_spend;
static FnUpdate o_update;
static FnMoveSpeed o_movespeed;
static FnDamage o_damage;
static uint8_t *a_gain, *a_spend, *a_update, *a_movespeed, *a_damage, *a_fog, *a_mana;
typedef void (*FnVoid)(void);
typedef void (*FnGainMana)(int player, float amount);
static FnVoid f_clearfog;                  /* the game's own "Reveal whole map" (debug menu) routine */
static FnGainMana f_gainmana;              /* PlayerManager GainMana(player, amount): meter 1 = Intenso */
static uint32_t *p_fogCnt[2];              /* element counts of the two fog tables */
static uint8_t **p_fogTab[2];              /* -> table base: entries {uint32 *words; uint32 len(dwords)} 16 bytes each */

/* fog tables: backup before the first reveal so the toggle can be switched off again */
static uint32_t *g_fogBk[2][256];
static uint32_t  g_fogBkLen[2][256];
static uint32_t *g_fogBkPtr[2][256];
static uint32_t  g_fogBkN[2];
static volatile int g_fogHave;

static int fog_entry(int w, uint32_t i, uint32_t **words, uint32_t *len)
{
    if (!p_fogCnt[w] || !p_fogTab[w] || !readable(p_fogCnt[w], 4) || !readable(p_fogTab[w], 8)) return 0;
    uint32_t n = *p_fogCnt[w];
    uint8_t *tab = *p_fogTab[w];
    if (i >= n || n > 256 || !tab || !readable(tab + (size_t)i * 16, 16)) return 0;
    *words = *(uint32_t **)(tab + (size_t)i * 16);
    *len = *(uint32_t *)(tab + (size_t)i * 16 + 8);
    return *words && *len && *len < (1u << 24) && readable(*words, (size_t)*len * 4);
}
static uint32_t fog_count(int w) { return (p_fogCnt[w] && readable(p_fogCnt[w], 4) && *p_fogCnt[w] <= 256) ? *p_fogCnt[w] : 0; }

static int fog_backup(void)
{
    for (int w = 0; w < 2; w++)
        for (uint32_t i = 0; i < fog_count(w); i++) { uint32_t *wd, l; if (!fog_entry(w, i, &wd, &l)) return 0; }
    for (int w = 0; w < 2; w++) {
        g_fogBkN[w] = fog_count(w);
        for (uint32_t i = 0; i < g_fogBkN[w]; i++) {
            uint32_t *wd, l;
            fog_entry(w, i, &wd, &l);
            free(g_fogBk[w][i]);
            g_fogBk[w][i] = (uint32_t *)malloc((size_t)l * 4 + 4);
            memcpy(g_fogBk[w][i], wd, (size_t)l * 4);
            g_fogBkLen[w][i] = l;
            g_fogBkPtr[w][i] = wd;
        }
    }
    g_fogHave = 1;
    return 1;
}
static void fog_restore(void)
{
    if (!g_fogHave) return;
    for (int w = 0; w < 2; w++) {
        if (fog_count(w) != g_fogBkN[w]) continue;
        for (uint32_t i = 0; i < g_fogBkN[w]; i++) {
            uint32_t *wd, l;
            if (fog_entry(w, i, &wd, &l) && wd == g_fogBkPtr[w][i] && l == g_fogBkLen[w][i]) memcpy(wd, g_fogBk[w][i], (size_t)l * 4);
        }
    }
    g_fogHave = 0;
}
/* 1 = every fog word is all ones, 0 = not, -1 = unreadable (no level loaded) */
static int fog_all_set(void)
{
    uint32_t tot = 0;
    for (int w = 0; w < 2; w++)
        for (uint32_t i = 0; i < fog_count(w); i++) {
            uint32_t *wd, l;
            if (!fog_entry(w, i, &wd, &l)) return -1;
            for (uint32_t k = 0; k < l; k++) if (wd[k] != 0xFFFFFFFFu) return 0;
            tot += l;
        }
    return tot ? 1 : -1;
}
static uint32_t fog_words(void)
{
    uint32_t tot = 0;
    for (int w = 0; w < 2; w++)
        for (uint32_t i = 0; i < fog_count(w); i++) { uint32_t *wd, l; if (fog_entry(w, i, &wd, &l)) tot += l; }
    return tot;
}

#define CURRENCY_CAP 99999
#define OFF_PLAYERIDX 0x134

/* signatures (see tools/guac2/trainer/an/mksig.py); both known exes (vanilla / VI-patched) match */
static const char SIG_GAIN[]  = "48 89 5C 24 18 57 48 83 EC 40 8B D9 48 63 FA 48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? 48 8D 14 B9 8B 0C B9";
static const char SIG_SPEND[] = "48 89 5C 24 18 48 89 74 24 20 57 48 83 EC 30 8B D9 48 63 FA 48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? 8B 04 B9";
static const char SIG_SPEED[] = "40 53 48 83 EC 20 80 B9 48 10 00 00 00 48 8B D9 74 0E F3 0F 10 81 F0 00 00 00 48 83 C4 20 5B C3 48 89 7C 24 30 8B B9 34 01 00 00";
static const char SIG_UPDATE[] = "48 8B C4 55 53 56 57 41 56 48 8D A8 18 FC FF FF 48 81 EC C0 04 00 00 F3 0F 10 81 24 09 00 00 48 8B F1 0F 29 70 A8 0F 29 78 98";
static const char SIG_FOG[]   = "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 8B 35 ?? ?? ?? ?? 33 DB 8B FB 85 F6 74 2A 0F 1F 00 48 63 CF 83 CA FF";
static const char SIG_MANA[]  = "40 53 48 83 EC 30 0F 29 74 24 20 8B D9 0F 28 F1 E8 ?? ?? ?? ?? 48 8B C8 41 B9 01 00 00 00";
static const char SIG_DAMAGE[] = "48 8B C4 55 53 56 57 41 54 41 56 41 57 48 8D A8 B8 FD FF FF 48 81 EC 10 03 00 00 F3 41 0F 10 59 04 45 33 E4 0F 29 70 B8";

static const char *KNOWN_HASH[2] = {
    "06E0E9646B3B5F67A855EFBAE9CD1A6DA708176E4FD5EF634E7AB711258B1976",   /* vanilla */
    "96BC0E618D80342DE1B84C17D01B52DAA26594DC6359869B21B45EB5224174A3",   /* Vietnamese-pack exe */
};
static char g_exeHash[72];
static int g_knownExe;

/* ------------------------------------------------------------------------------------------ */
/* features                                                                                     */
/* ------------------------------------------------------------------------------------------ */
typedef struct {
    const char *id, *label;
    int vk;
    volatile int on;
    int avail;
} Feature;

static Feature g_f[G2_F_COUNT] = {
    {"God",       "God mode",           VK_F1},
    {"Stamina",   "Infinite stamina",   VK_F2},
    {"InfMoney",  "Unlimited money",    VK_F4},
    {"Jump",      "Unlimited jump",     VK_F5},
    {"Speed",     "Move speed x2",      VK_F6},
    {"Map",       "Show whole map",     VK_F7},
    {"OHK",       "One-hit kill",       VK_F8},
    {"Intenso",   "Infinite Intenso",   VK_F10},
    {"DebugMenu", "Game debug menu",    0},
};
typedef struct { const char *id, *label; int vk; int avail; } Action;
static Action g_a[G2_A_COUNT] = {
    {"AddGold",    "Add Gold",         VK_F3},
    {"AddPlat",    "Add Platinum",     VK_F11},
    {"SpeedCycle", "Cycle speed",      VK_F9},
    {"Diag",       "Write diagnostics", 0},
};
static int g_menuVk = VK_F12;
static float g_speedMult = 2.0f;
static int g_addGold = 10000, g_addPlat = 1000;
static int g_selftest;
static volatile LONG g_hooksOk;

/* ---- game-thread task queue ---------------------------------------------------------------- */
enum { T_GAIN = 1, T_FOGON, T_FOGOFF, T_REFOG, T_INTENSO };
static volatile LONG q_lock;
#define QN 32
static volatile LONG q_head, q_tail;
static struct { int type, a, b; } q_buf[QN];
static volatile DWORD g_lastUpdateTick;
static volatile LONG g_updateCalls, g_damageCalls, g_spendCalls, g_speedCalls;
static void *g_player[4];
static volatile DWORD g_playerSeen;
static volatile LONG g_ohkHits, g_spendBlocked;
static volatile int g_dryrun;      /* self-test: detours return without calling the real game function */

static void enqueue(int type, int a, int b)
{
    LONG t = q_tail;
    if (((t + 1) % QN) == q_head) return;
    q_buf[t].type = type; q_buf[t].a = a; q_buf[t].b = b;
    MemoryBarrier();
    q_tail = (t + 1) % QN;
}

static void run_tasks(void)
{
    if (q_head == q_tail) return;
    if (InterlockedCompareExchange(&q_lock, 1, 0) != 0) return;   /* update hook runs on several threads */
    while (q_head != q_tail) {
        int t = q_buf[q_head].type, a = q_buf[q_head].a, b = q_buf[q_head].b;
        q_head = (q_head + 1) % QN;
        switch (t) {
        case T_GAIN: if (f_gain) f_gain(a, b); break;
        case T_FOGON: if (f_clearfog && (g_fogHave || fog_backup())) f_clearfog(); break;
        case T_REFOG: if (f_clearfog && fog_backup()) f_clearfog(); break;
        case T_FOGOFF: fog_restore(); break;
        case T_INTENSO: if (f_gainmana && g_playerSeen) for (int p = 0; p < 4; p++) f_gainmana(p, 300.0f); break;
        }
    }
    q_lock = 0;
}

static int cur_get(int type)
{
    if (!v_cur || !readable((const void *)(v_cur + type), 4)) return -1;
    return v_cur[type];
}

/* ---- detours ------------------------------------------------------------------------------- */
static int is_player(void *self)
{
    if (!self || !readable((uint8_t *)self + OFF_PLAYERIDX, 4)) return 0;
    int idx = *(int *)((uint8_t *)self + OFF_PLAYERIDX);
    return idx >= 0 && idx < 4;
}

static uint64_t hk_update(void *self, float dt)
{
    InterlockedIncrement(&g_updateCalls);
    g_lastUpdateTick = GetTickCount();
    run_tasks();
    if (self && readable((uint8_t *)self + OFF_PLAYERIDX, 4)) {
        int idx = *(int *)((uint8_t *)self + OFF_PLAYERIDX);
        if (idx >= 0 && idx < 4) { g_player[idx] = self; g_playerSeen = GetTickCount(); }
    }
    return o_update(self, dt);
}

static float hk_movespeed(void *self)
{
    float v = g_dryrun ? 10.0f : o_movespeed(self);
    InterlockedIncrement(&g_speedCalls);
    if (g_f[G2_F_SPEED].on && is_player(self)) v *= g_speedMult;
    return v;
}

static uint64_t hk_damage(void *self, void *a, void *b, float *hit)
{
    InterlockedIncrement(&g_damageCalls);
    if (g_f[G2_F_OHK].on && hit && self && readable((uint8_t *)self + OFF_PLAYERIDX, 4) &&
        *(int *)((uint8_t *)self + OFF_PLAYERIDX) < 0 && readable(hit, 8)) {
        hit[0] *= 1000.0f;
        hit[1] *= 1000.0f;
        InterlockedIncrement(&g_ohkHits);
    }
    if (g_dryrun) return 0;
    return o_damage(self, a, b, hit);
}

static void hk_spend(int amount, int type)
{
    InterlockedIncrement(&g_spendCalls);
    if (g_f[G2_F_INFMONEY].on) { InterlockedIncrement(&g_spendBlocked); return; }
    if (g_dryrun) return;
    o_spend(amount, type);
}

/* ------------------------------------------------------------------------------------------ */
/* gate 1: resolution of everything the features need                                           */
/* ------------------------------------------------------------------------------------------ */
typedef struct { const char *name; int ok; char detail[96]; } Gate1;
static Gate1 g_gate[32];
static int g_ngate;
static void gate(const char *name, int ok, const char *fmt, ...)
{
    if (g_ngate >= 32) return;
    Gate1 *g = &g_gate[g_ngate++];
    g->name = name;
    g->ok = ok;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g->detail, sizeof g->detail, fmt, ap);
    va_end(ap);
    LOG("gate1 %-14s %s %s", name, ok ? "OK  " : "FAIL", g->detail);
}

static uint8_t *sig_unique(const char *name, const char *sig)
{
    uint8_t *p;
    int n = sig_scan(sig, &p);
    if (n != 1) { gate(name, 0, "match_count=%d", n); return NULL; }
    gate(name, 1, "rva=0x%X", (unsigned)(p - g_imgBase));
    return p;
}

static uint8_t *flag_var(const char *name)
{
    uint8_t *v = console_bool(name);
    gate(name, v != NULL, "rva=0x%X", v ? (unsigned)(v - g_imgBase) : 0);
    return v;
}

static void sha256_file(const char *path, char *hex)
{
    hex[0] = 0;
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    /* plain SHA-256 (no bcrypt.dll: keeps the start-up path free of extra system calls) */
    static const uint32_t K[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
    uint32_t s[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    static uint8_t buf[1 << 16];
    uint8_t blk[128];
    size_t blen = 0;
    uint64_t total = 0;
    DWORD n;
#define ROR(x, k) (((x) >> (k)) | ((x) << (32 - (k))))
    for (;;) {
        int last = 0;
        if (!ReadFile(f, buf, sizeof buf, &n, NULL) || n == 0) last = 1;
        size_t off = 0;
        while (!last ? off < n : 1) {
            size_t take = 0;
            if (!last) { take = 64 - blen; if (take > n - off) take = n - off; memcpy(blk + blen, buf + off, take); blen += take; off += take; total += take; }
            else {
                blk[blen++] = 0x80;
                size_t pad = (blen <= 56) ? 56 : 120;
                while (blen < pad) blk[blen++] = 0;
                uint64_t bits = total * 8;
                for (int i = 7; i >= 0; i--) blk[blen++] = (uint8_t)(bits >> (i * 8));
            }
            for (size_t b = 0; b + 64 <= blen; b += 64) {
                uint32_t w[64];
                for (int i = 0; i < 16; i++) w[i] = ((uint32_t)blk[b + i*4] << 24) | ((uint32_t)blk[b + i*4+1] << 16) | ((uint32_t)blk[b + i*4+2] << 8) | blk[b + i*4+3];
                for (int i = 16; i < 64; i++) {
                    uint32_t s0 = ROR(w[i-15], 7) ^ ROR(w[i-15], 18) ^ (w[i-15] >> 3), s1 = ROR(w[i-2], 17) ^ ROR(w[i-2], 19) ^ (w[i-2] >> 10);
                    w[i] = w[i-16] + s0 + w[i-7] + s1;
                }
                uint32_t a = s[0], bb = s[1], c = s[2], d = s[3], e = s[4], ff = s[5], g = s[6], h = s[7];
                for (int i = 0; i < 64; i++) {
                    uint32_t t1 = h + (ROR(e, 6) ^ ROR(e, 11) ^ ROR(e, 25)) + ((e & ff) ^ (~e & g)) + K[i] + w[i];
                    uint32_t t2 = (ROR(a, 2) ^ ROR(a, 13) ^ ROR(a, 22)) + ((a & bb) ^ (a & c) ^ (bb & c));
                    h = g; g = ff; ff = e; e = d + t1; d = c; c = bb; bb = a; a = t1 + t2;
                }
                s[0] += a; s[1] += bb; s[2] += c; s[3] += d; s[4] += e; s[5] += ff; s[6] += g; s[7] += h;
            }
            if (last) break;
            if (blen == 64) blen = 0;
        }
        if (last) break;
    }
#undef ROR
    for (int i = 0; i < 8; i++) sprintf(hex + i * 8, "%08X", s[i]);
    CloseHandle(f);
}

static void resolve_all(void)
{
    char exe[MAX_PATH];
    GetModuleFileNameA(NULL, exe, sizeof exe);
    sha256_file(exe, g_exeHash);
    for (int i = 0; i < 2; i++) if (!_stricmp(g_exeHash, KNOWN_HASH[i])) g_knownExe = i + 1;
    gate("exe_hash", g_knownExe != 0, "%s (%s)", g_exeHash, g_knownExe == 1 ? "vanilla" : g_knownExe == 2 ? "VI exe" : "UNKNOWN build");

    v_god = flag_var("g_playersInvincible");
    v_mana = flag_var("g_infiniteMana");
    v_fly = flag_var("g_debugFly");
    v_dbgmenu = flag_var("g_debugMenuEnabled");

    if ((a_gain = sig_unique("gain_currency", SIG_GAIN))) {
        f_gain = (FnGain)a_gain;
        /* lea rcx,[currency array] at +27 */
        if (a_gain[27] == 0x48 && a_gain[28] == 0x8D && a_gain[29] == 0x0D) {
            v_cur = (volatile int32_t *)(a_gain + 27 + 7 + *(int32_t *)(a_gain + 30));
            if (!in_data((void *)v_cur)) v_cur = NULL;
        }
        gate("currency_array", v_cur != NULL, "rva=0x%X gold=%d plat=%d", v_cur ? (unsigned)((uint8_t *)v_cur - g_imgBase) : 0, cur_get(0), cur_get(1));
    }
    a_spend = sig_unique("spend_currency", SIG_SPEND);
    a_movespeed = sig_unique("get_move_speed", SIG_SPEED);
    a_update = sig_unique("char_update", SIG_UPDATE);
    a_damage = sig_unique("damage", SIG_DAMAGE);
    if ((a_fog = sig_unique("reveal_map", SIG_FOG))) {
        /* count A @+0xF (mov esi,[rip+d]), table A @+0x2A (add rcx,[rip+d]), count B @+0x47 (mov edi,[rip+d]), table B @+0x5B */
        int ok = a_fog[0xF] == 0x8B && a_fog[0x10] == 0x35 && a_fog[0x2A] == 0x48 && a_fog[0x2B] == 0x03 && a_fog[0x2C] == 0x0D &&
                 a_fog[0x47] == 0x8B && a_fog[0x48] == 0x3D && a_fog[0x5B] == 0x48 && a_fog[0x5C] == 0x03 && a_fog[0x5D] == 0x0D;
        if (ok) {
            p_fogCnt[0] = (uint32_t *)(a_fog + 0xF + 6 + *(int32_t *)(a_fog + 0x11));
            p_fogTab[0] = (uint8_t **)(a_fog + 0x2A + 7 + *(int32_t *)(a_fog + 0x2D));
            p_fogCnt[1] = (uint32_t *)(a_fog + 0x47 + 6 + *(int32_t *)(a_fog + 0x49));
            p_fogTab[1] = (uint8_t **)(a_fog + 0x5B + 7 + *(int32_t *)(a_fog + 0x5E));
            ok = in_data(p_fogCnt[0]) && in_data(p_fogTab[0]) && in_data(p_fogCnt[1]) && in_data(p_fogTab[1]);
        }
        if (ok) f_clearfog = (FnVoid)a_fog;
        gate("fog_tables", ok, "words=%u", fog_words());
    }
    if ((a_mana = sig_unique("gain_mana", SIG_MANA))) f_gainmana = (FnGainMana)a_mana;

    g_f[G2_F_GOD].avail = v_god != NULL;
    g_f[G2_F_STAMINA].avail = v_mana != NULL;
    g_f[G2_F_JUMP].avail = v_fly != NULL;
    g_f[G2_F_DEBUGMENU].avail = 0;      /* retail default is already ON (the game gates its debug menu on its own input): not offered */
    g_f[G2_F_INFMONEY].avail = a_spend && f_gain && v_cur;
    g_f[G2_F_SPEED].avail = a_movespeed != NULL;
    g_f[G2_F_OHK].avail = a_damage != NULL;
    g_f[G2_F_MAP].avail = f_clearfog != NULL;
    g_f[G2_F_INTENSO].avail = f_gainmana != NULL;
    g_a[G2_A_ADDGOLD].avail = f_gain != NULL;
    g_a[G2_A_ADDPLAT].avail = f_gain != NULL;
    g_a[G2_A_SPEEDCYCLE].avail = a_movespeed != NULL;
    g_a[G2_A_DIAG].avail = 1;
}

static int hook_one(const char *name, void *target, void *detour, void **orig)
{
    if (!target) return 0;
    if (MH_CreateHook(target, detour, orig) != MH_OK || MH_EnableHook(target) != MH_OK) { gate(name, 0, "MinHook failed"); return 0; }
    gate(name, 1, "ok");
    InterlockedIncrement(&g_hooksOk);
    return 1;
}

static void install_hooks(void)
{
    if (MH_Initialize() != MH_OK) { LOG("MH_Initialize failed"); return; }
    if (!hook_one("hook_update", a_update, hk_update, (void **)&o_update)) {
        /* every game call goes through the Update hook or the render thread; without it tasks still run from the overlay */
    }
    if (!hook_one("hook_speed", a_movespeed, hk_movespeed, (void **)&o_movespeed)) g_f[G2_F_SPEED].avail = g_a[G2_A_SPEEDCYCLE].avail = 0;
    if (!hook_one("hook_damage", a_damage, hk_damage, (void **)&o_damage)) g_f[G2_F_OHK].avail = 0;
    if (!hook_one("hook_spend", a_spend, hk_spend, (void **)&o_spend)) g_f[G2_F_INFMONEY].avail = 0;
    g2_overlay_start();
}

/* ------------------------------------------------------------------------------------------ */
/* feature actions                                                                              */
/* ------------------------------------------------------------------------------------------ */
static void set_flag(volatile uint8_t *p, int on) { if (p) *p = on ? 1 : 0; }

static void on_toggle(int i)
{
    Feature *f = &g_f[i];
    switch (i) {
    case G2_F_GOD: set_flag(v_god, f->on); break;
    case G2_F_STAMINA: set_flag(v_mana, f->on); break;
    case G2_F_JUMP: set_flag(v_fly, f->on); break;
    case G2_F_DEBUGMENU: set_flag(v_dbgmenu, f->on); break;
    case G2_F_MAP: enqueue(f->on ? T_FOGON : T_FOGOFF, 0, 0); break;
    case G2_F_INTENSO: if (f->on) enqueue(T_INTENSO, 0, 0); break;
    case G2_F_INFMONEY: if (f->on) { int g = cur_get(0); if (g >= 0 && g < CURRENCY_CAP) enqueue(T_GAIN, CURRENCY_CAP - g, 0); } break;
    default: break;
    }
}

int g2_feature_get(int id) { return id >= 0 && id < G2_F_COUNT ? g_f[id].on : 0; }

void g2_feature_set(int id, int on)
{
    if (id < 0 || id >= G2_F_COUNT) return;
    Feature *f = &g_f[id];
    on = on ? 1 : 0;
    if (!f->avail) { g2_overlay_toast("Not available in this game build"); return; }
    if (f->on == on) return;
    f->on = on;
    on_toggle(id);
    char m[96];
    snprintf(m, sizeof m, "%s: %s", f->label, on ? "ON" : "OFF");
    g2_overlay_toast(m);
    LOG("toggle %s -> %d", f->id, on);
}

static void write_report(const char *phase);

void g2_action(int id)
{
    char m[96];
    if (id < 0 || id >= G2_A_COUNT) return;
    if (!g_a[id].avail) { g2_overlay_toast("Not available in this game build"); return; }
    switch (id) {
    case G2_A_ADDGOLD: enqueue(T_GAIN, g_addGold, 0); snprintf(m, sizeof m, "+%d Gold", g_addGold); g2_overlay_toast(m); break;
    case G2_A_ADDPLAT: enqueue(T_GAIN, g_addPlat, 1); snprintf(m, sizeof m, "+%d Platinum", g_addPlat); g2_overlay_toast(m); break;
    case G2_A_SPEEDCYCLE:
        g_speedMult = g_speedMult >= 4.0f ? 2.0f : g_speedMult + 1.0f;
        snprintf(m, sizeof m, "Move speed multiplier: x%.0f%s", g_speedMult, g_f[G2_F_SPEED].on ? "" : " (switch speed on)");
        g2_overlay_toast(m);
        break;
    case G2_A_DIAG: write_report("diag"); g2_overlay_toast("Diagnostics written to GuacTrainer.log"); break;
    }
    LOG("action %s", g_a[id].id);
}

static void keyname(int vk, char *buf, size_t n)
{
    if (vk >= VK_F1 && vk <= VK_F24) snprintf(buf, n, "F%d", vk - VK_F1 + 1);
    else if (vk >= 'A' && vk <= 'Z') snprintf(buf, n, "%c", vk);
    else if (vk == VK_INSERT) snprintf(buf, n, "Ins");
    else if (vk) snprintf(buf, n, "0x%02X", vk);
    else buf[0] = 0;
}

void g2_get_snapshot(G2Snapshot *s)
{
    memset(s, 0, sizeof *s);
    s->in_game = (GetTickCount() - g_playerSeen) < 3000 && g_playerSeen;
    s->gold = cur_get(0);
    s->platinum = cur_get(1);
    s->speed_mult = g_speedMult;
    s->add_amount = g_addGold;
    s->hooks_ok = g_hooksOk;
    s->ticks = g_updateCalls;
    for (int i = 0; i < G2_F_COUNT; i++) {
        s->avail_f[i] = g_f[i].avail;
        s->toggles[i] = g_f[i].on;
        keyname(g_f[i].vk, s->hotkey_f[i], sizeof s->hotkey_f[i]);
    }
    for (int i = 0; i < G2_A_COUNT; i++) {
        s->avail_a[i] = g_a[i].avail;
        keyname(g_a[i].vk, s->hotkey_a[i], sizeof s->hotkey_a[i]);
    }
}

/* the overlay calls this every frame: in menus no entity update runs, so tasks run here */
void g2_render_tick(void)
{
    if (GetTickCount() - g_lastUpdateTick > 1500) run_tasks();
}

/* keep the engine flags as we set them; top up gold while "unlimited money" is on */
static void maintain(void)
{
    static DWORD lastMoney, lastIntenso, lastMap;
    DWORD now = GetTickCount();
    if (g_f[G2_F_INTENSO].on && f_gainmana && now - lastIntenso > 1000) { lastIntenso = now; enqueue(T_INTENSO, 0, 0); }
    if (g_f[G2_F_MAP].on && f_clearfog && now - lastMap > 1000) {
        lastMap = now;      /* a new level has new fog tables: reveal again */
        int s = fog_all_set();
        if (!g_fogHave) enqueue(T_FOGON, 0, 0);
        else if (s == 0) enqueue(T_REFOG, 0, 0);
    }
    if (g_f[G2_F_GOD].on) set_flag(v_god, 1);
    if (g_f[G2_F_STAMINA].on) set_flag(v_mana, 1);
    if (g_f[G2_F_JUMP].on) set_flag(v_fly, 1);
    if (g_f[G2_F_DEBUGMENU].on) set_flag(v_dbgmenu, 1);
    if (g_f[G2_F_INFMONEY].on && f_gain && now - lastMoney > 1000) {
        lastMoney = now;
        int c = cur_get(0);
        if (c >= 0 && c < CURRENCY_CAP) enqueue(T_GAIN, CURRENCY_CAP - c, 0);
    }
}

/* ------------------------------------------------------------------------------------------ */
/* config                                                                                       */
/* ------------------------------------------------------------------------------------------ */
static int parse_key(const char *s, int def)
{
    if (!s || !*s) return def;
    if ((s[0] == 'F' || s[0] == 'f') && isdigit((unsigned char)s[1])) { int n = atoi(s + 1); if (n >= 1 && n <= 24) return VK_F1 + n - 1; }
    if (strlen(s) == 1 && isalnum((unsigned char)s[0])) return toupper((unsigned char)s[0]);
    if (!_stricmp(s, "INSERT")) return VK_INSERT;
    if (!_stricmp(s, "HOME")) return VK_HOME;
    if (!_stricmp(s, "END")) return VK_END;
    if (!_stricmp(s, "NONE") || !_stricmp(s, "OFF")) return 0;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) return (int)strtol(s, NULL, 16);
    return def;
}

static void load_config(void)
{
    char ini[MAX_PATH], buf[64];
    snprintf(ini, sizeof ini, "%s\\GuacTrainer.ini", g_dir);
    for (int i = 0; i < G2_F_COUNT; i++) {
        GetPrivateProfileStringA("Keys", g_f[i].id, "", buf, sizeof buf, ini);
        g_f[i].vk = parse_key(buf, g_f[i].vk);
    }
    for (int i = 0; i < G2_A_COUNT; i++) {
        GetPrivateProfileStringA("Keys", g_a[i].id, "", buf, sizeof buf, ini);
        g_a[i].vk = parse_key(buf, g_a[i].vk);
    }
    GetPrivateProfileStringA("Keys", "Menu", "", buf, sizeof buf, ini);
    g_menuVk = parse_key(buf, g_menuVk);
    g_addGold = GetPrivateProfileIntA("Options", "AddGold", 10000, ini);
    g_addPlat = GetPrivateProfileIntA("Options", "AddPlatinum", 1000, ini);
    if (g_addGold < 1 || g_addGold > CURRENCY_CAP) g_addGold = 10000;
    if (g_addPlat < 1 || g_addPlat > CURRENCY_CAP) g_addPlat = 1000;
    GetPrivateProfileStringA("Options", "SpeedMultiplier", "2", buf, sizeof buf, ini);
    g_speedMult = (float)atof(buf);
    if (g_speedMult < 1.0f || g_speedMult > 8.0f) g_speedMult = 2.0f;
}

/* ------------------------------------------------------------------------------------------ */
/* self test: trainer_selftest.flag (or TRAINER_SELFTEST=1): report + command file              */
/* ------------------------------------------------------------------------------------------ */
/* ---- unit tests that need no title screen: they drive the real detours with fake data (g_dryrun) ---- */
typedef struct { const char *name; int pass; char note[120]; } UnitRes;
static UnitRes g_units[16];
static int g_nunits;
static void unit(const char *name, int pass, const char *fmt, ...)
{
    if (g_nunits >= 16) return;
    UnitRes *u = &g_units[g_nunits++];
    u->name = name;
    u->pass = pass;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(u->note, sizeof u->note, fmt, ap);
    va_end(ap);
    LOG("unit %-18s %s %s", name, pass ? "PASS" : "FAIL", u->note);
}

static void selftest_units(void)
{
    g_nunits = 0;
    volatile uint8_t *flags[3] = {v_god, v_mana, v_fly};
    const char *fn[3] = {"flag_god", "flag_mana", "flag_fly"};
    for (int i = 0; i < 3; i++) {
        if (!flags[i]) { unit(fn[i], 0, "unresolved"); continue; }
        uint8_t o = *flags[i];
        *flags[i] = 1;
        int a = *flags[i] == 1;
        *flags[i] = o;
        unit(fn[i], a && *flags[i] == o, "write/read/restore, original=%d", o);
    }
    int c0 = cur_get(0), c1 = cur_get(1);
    unit("currency_array", c0 >= 0 && c0 <= CURRENCY_CAP && c1 >= 0 && c1 <= CURRENCY_CAP, "gold=%d platinum=%d (0..%d)", c0, c1, CURRENCY_CAP);

    static uint8_t fake[0x1200];
    memset(fake, 0, sizeof fake);
    int ohk0 = g_f[G2_F_OHK].on, sp0 = g_f[G2_F_SPEED].on, im0 = g_f[G2_F_INFMONEY].on;
    float m0 = g_speedMult;
    g_dryrun = 1;
    if (a_damage) {
        float en[4] = {5.0f, 5.0f, 0, 0}, pl[4] = {5.0f, 5.0f, 0, 0}, off[4] = {5.0f, 5.0f, 0, 0};
        *(int *)(fake + OFF_PLAYERIDX) = -1;
        g_f[G2_F_OHK].on = 1;
        hk_damage(fake, NULL, NULL, en);
        *(int *)(fake + OFF_PLAYERIDX) = 0;
        hk_damage(fake, NULL, NULL, pl);
        g_f[G2_F_OHK].on = 0;
        *(int *)(fake + OFF_PLAYERIDX) = -1;
        hk_damage(fake, NULL, NULL, off);
        unit("ohk_detour", en[0] == 5000.0f && en[1] == 5000.0f && pl[0] == 5.0f && off[0] == 5.0f, "enemy %.0f/%.0f player %.0f off %.0f", en[0], en[1], pl[0], off[0]);
        g_f[G2_F_OHK].on = ohk0;
    }
    if (a_movespeed) {
        g_speedMult = 2.0f;
        g_f[G2_F_SPEED].on = 1;
        *(int *)(fake + OFF_PLAYERIDX) = 0;
        float p = hk_movespeed(fake);
        *(int *)(fake + OFF_PLAYERIDX) = -1;
        float e = hk_movespeed(fake);
        g_f[G2_F_SPEED].on = 0;
        *(int *)(fake + OFF_PLAYERIDX) = 0;
        float o = hk_movespeed(fake);
        unit("speed_detour", p == 20.0f && e == 10.0f && o == 10.0f, "player %.1f enemy %.1f off %.1f (base 10)", p, e, o);
        g_f[G2_F_SPEED].on = sp0;
        g_speedMult = m0;
    }
    if (a_spend) {
        LONG b0 = g_spendBlocked;
        g_f[G2_F_INFMONEY].on = 1;
        hk_spend(5, 0);
        LONG b1 = g_spendBlocked;
        g_f[G2_F_INFMONEY].on = 0;
        hk_spend(5, 0);
        LONG b2 = g_spendBlocked;
        unit("spend_detour", b1 == b0 + 1 && b2 == b1, "blocked when on (%ld->%ld), passes when off (%ld)", (long)b0, (long)b1, (long)b2);
        g_f[G2_F_INFMONEY].on = im0;
    }
    g_dryrun = 0;
    g_ohkHits = 0; g_spendBlocked = 0; g_damageCalls = 0; g_spendCalls = 0; g_speedCalls = 0;
}

static void write_report(const char *phase)
{
    static char rep[12288];
    static volatile LONG busy;
    if (InterlockedCompareExchange(&busy, 1, 0)) return;
    char path[MAX_PATH];
    snprintf(path, sizeof path, "%s\\trainer_selftest_report.json", g_dir);
    int n = 0;
#define P(...) do { if (n < (int)sizeof rep - 600) n += snprintf(rep + n, sizeof rep - n, __VA_ARGS__); } while (0)
    P("{\n  \"trainer_version\": \"%s\",\n  \"phase\": \"%s\",\n  \"exe_sha256\": \"%s\",\n", G2_TRAINER_VERSION, phase, g_exeHash);
    P("  \"counters\": {\"update\": %ld, \"damage\": %ld, \"spend\": %ld, \"spend_blocked\": %ld, \"speed\": %ld, \"ohk_hits\": %ld, \"frames\": %ld},\n",
      (long)g_updateCalls, (long)g_damageCalls, (long)g_spendCalls, (long)g_spendBlocked, (long)g_speedCalls, (long)g_ohkHits, g2_overlay_frames());
    P("  \"fog\": {\"words\": %u, \"all_set\": %d, \"backup\": %d},\n", fog_words(), fog_all_set(), g_fogHave);
    P("  \"currency\": {\"gold\": %d, \"platinum\": %d},\n", cur_get(0), cur_get(1));
    P("  \"flags\": {\"god\": %d, \"mana\": %d, \"fly\": %d, \"dbgmenu\": %d},\n", v_god ? *v_god : -1, v_mana ? *v_mana : -1, v_fly ? *v_fly : -1, v_dbgmenu ? *v_dbgmenu : -1);
    P("  \"unit_tests\": [\n");
    for (int i = 0; i < g_nunits; i++)
        P("    {\"name\": \"%s\", \"pass\": %s, \"note\": \"%s\"}%s\n", g_units[i].name, g_units[i].pass ? "true" : "false", g_units[i].note, i + 1 < g_nunits ? "," : "");
    P("  ],\n");
    P("  \"gate1\": [\n");
    for (int i = 0; i < g_ngate; i++)
        P("    {\"name\": \"%s\", \"ok\": %s, \"detail\": \"%s\"}%s\n", g_gate[i].name, g_gate[i].ok ? "true" : "false", g_gate[i].detail, i + 1 < g_ngate ? "," : "");
    P("  ]\n}\n");
#undef P
    file_put(path, rep, (size_t)n, 0);
    busy = 0;
    LOG("report written (%s) gold=%d plat=%d updates=%ld", phase, cur_get(0), cur_get(1), (long)g_updateCalls);
}

static void poll_cmd_file(void)
{
    static DWORD last;
    DWORD now = GetTickCount();
    if (now - last < 400) return;
    last = now;
    char path[MAX_PATH];
    snprintf(path, sizeof path, "%s\\trainer_cmd.txt", g_dir);
    static char txt[4096];
    if (!file_get(path, txt, sizeof txt)) return;
    DeleteFileA(path);
    for (char *line = strtok(txt, "\r\n"); line; line = strtok(NULL, "\r\n")) {
        char id[40];
        if (sscanf(line, "%39s", id) != 1) continue;
        for (int i = 0; i < G2_F_COUNT; i++) if (!_stricmp(id, g_f[i].id)) { g2_feature_set(i, !g_f[i].on); LOG("cmd %s", id); }
        for (int i = 0; i < G2_A_COUNT; i++) if (!_stricmp(id, g_a[i].id)) { g2_action(i); LOG("cmd %s", id); }
        if (!_stricmp(id, "dump")) write_report("cmd");
        if (!_stricmp(id, "peek")) {      /* peek <hex rva-or-va> <n> : hex dump appended to trainer_peek.txt */
            unsigned long long a = 0; int n = 64;
            sscanf(line + 4, "%llx %d", &a, &n);
            if (a < 0x100000000ULL) a += (unsigned long long)(uintptr_t)g_imgBase;
            if (n > 1024) n = 1024;
            char out[MAX_PATH], text[8192];
            snprintf(out, sizeof out, "%s\\trainer_peek.txt", g_dir);
            int k = snprintf(text, sizeof text, "%llx:", a);
            if (readable((void *)(uintptr_t)a, (size_t)n)) for (int j = 0; j < n && k < (int)sizeof text - 8; j++) k += snprintf(text + k, sizeof text - k, " %02X", ((uint8_t *)(uintptr_t)a)[j]);
            else k += snprintf(text + k, sizeof text - k, " unreadable");
            text[k++] = '\n';
            file_put(out, text, (size_t)k, 1);
        }
        if (!_stricmp(id, "player")) {    /* raw dump of entity 0 (0x1100 bytes) */
            char out[MAX_PATH];
            snprintf(out, sizeof out, "%s\\trainer_player.bin", g_dir);
            if (g_player[0] && readable(g_player[0], 0x1100)) file_put(out, g_player[0], 0x1100, 0);
            LOG("player0=%p", g_player[0]);
        }
    }
}

static DWORD WINAPI selftest_thread(LPVOID unused)
{
    (void)unused;
    write_report("static");
    for (int i = 0; i < 300; i++) { Sleep(2000); write_report("live"); }
    return 0;
}

/* ------------------------------------------------------------------------------------------ */
/* main thread                                                                                  */
/* ------------------------------------------------------------------------------------------ */
static int game_has_focus(void)
{
    HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (!fg) return 0;
    GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}

static void load_real_dinput(void);

static LONG CALLBACK veh(EXCEPTION_POINTERS *ep)
{
    DWORD c = ep->ExceptionRecord->ExceptionCode;
    static volatile LONG nlog;
    if ((c == 0xC0000005 || c == 0xC000001D || c == 0xC0000094 || c == 0xC00000FD) && InterlockedIncrement(&nlog) <= 40) {
        HMODULE m = NULL;
        char nm[MAX_PATH] = "?";
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)ep->ExceptionRecord->ExceptionAddress, &m);
        if (m) GetModuleFileNameA(m, nm, sizeof nm);
        LOG("EXCEPTION %08lX at %p (%s+0x%llX) tid=%lu", (unsigned long)c, ep->ExceptionRecord->ExceptionAddress, nm,
            (unsigned long long)((uint8_t *)ep->ExceptionRecord->ExceptionAddress - (uint8_t *)m), (unsigned long)GetCurrentThreadId());
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static DWORD WINAPI trainer_thread(LPVOID unused)
{
    (void)unused;
    load_real_dinput();
    char logp[MAX_PATH];
    snprintf(logp, sizeof logp, "%s\\GuacTrainer.log", g_dir);
    g_log = CreateFileA(logp, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    LOG("Guacamelee 2 trainer %s starting (pid %lu)", G2_TRAINER_VERSION, (unsigned long)GetCurrentProcessId());
    init_sections();
    LOG("sections ok (%d)", g_nsect);
    load_config();
    LOG("config ok");
    AddVectoredExceptionHandler(1, veh);
    {
        char flag0[MAX_PATH];
        snprintf(flag0, sizeof flag0, "%s\\trainer_selftest.flag", g_dir);
        g_selftest = (GetEnvironmentVariableA("TRAINER_SELFTEST", NULL, 0) > 0) || GetFileAttributesA(flag0) != INVALID_FILE_ATTRIBUTES;
    }
    LOG("waiting for the engine");
    Sleep(400);    /* static initialisers have run before WinMain; everything is read from the image */
    LOG("resolving");
    resolve_all();
    LOG("resolved");
    if (g_selftest) { selftest_units(); write_report("static"); }
    install_hooks();
    int navail = 0;
    for (int i = 0; i < G2_F_COUNT; i++) navail += g_f[i].avail;
    LOG("features available: %d/%d, hooks ok=%ld", navail, G2_F_COUNT, (long)g_hooksOk);
    g2_overlay_toast("Guacamelee 2 Trainer loaded - F12 / Insert opens the menu");
    if (g_selftest) { LOG("self-test mode"); write_report("static"); CreateThread(NULL, 0, selftest_thread, NULL, 0, NULL); }

    int prevF[G2_F_COUNT] = {0}, prevA[G2_A_COUNT] = {0}, prevM = 0, prevI = 0;
    for (;;) {
        Sleep(15);
        maintain();
        if (g_selftest) poll_cmd_file();
        if (!game_has_focus()) { for (int i = 0; i < G2_F_COUNT; i++) prevF[i] = 1; for (int i = 0; i < G2_A_COUNT; i++) prevA[i] = 1; prevM = prevI = 1; continue; }
        for (int i = 0; i < G2_F_COUNT; i++) {
            if (!g_f[i].vk) continue;
            int down = (GetAsyncKeyState(g_f[i].vk) & 0x8000) != 0;
            if (down && !prevF[i]) g2_feature_set(i, !g_f[i].on);
            prevF[i] = down;
        }
        for (int i = 0; i < G2_A_COUNT; i++) {
            if (!g_a[i].vk) continue;
            int down = (GetAsyncKeyState(g_a[i].vk) & 0x8000) != 0;
            if (down && !prevA[i]) g2_action(i);
            prevA[i] = down;
        }
        int dm = g_menuVk && (GetAsyncKeyState(g_menuVk) & 0x8000) != 0;
        if (dm && !prevM) g2_overlay_toggle_menu();
        prevM = dm;
        int di = (GetAsyncKeyState(VK_INSERT) & 0x8000) != 0;
        if (di && !prevI) g2_overlay_toggle_menu();
        prevI = di;
    }
    return 0;
}

/* ------------------------------------------------------------------------------------------ */
/* dinput8 proxy                                                                                */
/* ------------------------------------------------------------------------------------------ */
typedef HRESULT(WINAPI *FnDI8Create)(HINSTANCE, DWORD, const void *, LPVOID *, void *);
static FnDI8Create real_create;
HRESULT WINAPI DirectInput8Create(HINSTANCE hinst, DWORD ver, const void *riid, LPVOID *out, void *outer);

/* Load the genuine system dinput8.dll from the worker thread, before the game calls
 * DirectInput8Create (the game calls it on a thread with a small stack). */
static void load_real_dinput(void)
{
    char sys[MAX_PATH];
    GetSystemDirectoryA(sys, sizeof sys);
    strcat(sys, "\\dinput8.dll");
    HMODULE m = LoadLibraryA(sys);
    FARPROC fp = m ? GetProcAddress(m, "DirectInput8Create") : NULL;
    if (fp && (void *)fp != (void *)DirectInput8Create) real_create = (FnDI8Create)fp;
}

HRESULT WINAPI DirectInput8Create(HINSTANCE hinst, DWORD ver, const void *riid, LPVOID *out, void *outer)
{
    if (!real_create) load_real_dinput();   /* fallback only */
    return real_create ? real_create(hinst, ver, riid, out, outer) : E_FAIL;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID res)
{
    (void)res;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        GetModuleFileNameA(h, g_dir, sizeof g_dir);
        char *s = strrchr(g_dir, '\\');
        if (s) *s = 0;
        CreateThread(NULL, 0, trainer_thread, NULL, 0, NULL);
    }
    return TRUE;
}
