/*
 *  Midnight Fight Express - Vietnamese language pack  (winmm.dll proxy, Unity 2020.3.32f1 IL2CPP x64, metadata v27)
 *
 *  Route V1 (no game file is changed, no language is removed):
 *   The game keeps every text in LocalizationManager.Dictionary : Dictionary<language, Dictionary<key, text>> (9 languages).
 *   This pack adds a 10th entry "Vietnamese" to that dictionary at run time (built from MidnightFightExpress\strings_vi.tsv),
 *   so AllLanguagesNames, Localize, HasKey and the language menu all see it like any other language.  It also adds
 *   the key "Languages.Vietnamese" ("Tiếng Việt") to every language so the menu can name it.
 *   Hooks (MinHook, by RVA of the known GameAssembly.dll build; the prologue bytes are checked first, else the pack stays inert):
 *     LocalizationManager.Read / Initialize (after the original)   -> inject
 *     LocalizationManager.get_AllLanguagesNames / set_Language / Localize(string) (before the original) -> inject if not done yet
 *   All il2cpp API calls run on the game's own (already attached) thread inside these hooks.
 *  Uninstall = delete winmm.dll and the data folder.
 *
 *  Dev switches (files next to the dll): mvi_trace.flag (verbose log), mvi_fontdump.flag.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include "mvi_il2cpp.h"
#include "MinHook.h"

static char g_dir[MAX_PATH], g_datadir[MAX_PATH], g_logpath[MAX_PATH];
static CRITICAL_SECTION g_log_cs;
static int g_trace;

static void logf_(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    EnterCriticalSection(&g_log_cs);
    FILE *f = fopen(g_logpath, "a");
    if (f) {
        SYSTEMTIME t; GetLocalTime(&t);
        fprintf(f, "[%02d:%02d:%02d.%03d] ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
        vfprintf(f, fmt, ap); fputc('\n', f); fclose(f);
    }
    LeaveCriticalSection(&g_log_cs);
    va_end(ap);
}

static int flag_exists(const char *name) {
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\%s", g_datadir, name);
    return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES;
}

/* ------------------------------------------------------------------ translation table: key -> text */
typedef struct { wchar_t *key; uint32_t klen; wchar_t *val; uint32_t vlen; } Row;
static Row *g_rows; static uint32_t g_nrows;

static uint32_t unescape_w(wchar_t *s, uint32_t n) {
    uint32_t o = 0;
    for (uint32_t i = 0; i < n; i++) {
        wchar_t c = s[i];
        if (c == L'\\' && i + 1 < n) {
            wchar_t d = s[i + 1];
            if (d == L'n') { s[o++] = L'\n'; i++; continue; }
            if (d == L'\\') { s[o++] = L'\\'; i++; continue; }
        }
        s[o++] = c;
    }
    s[o] = 0;
    return o;
}

static int table_load(const char *path) {
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) { logf_("cannot open %s (err %lu)", path, GetLastError()); return 0; }
    DWORD sz = GetFileSize(h, NULL), rd = 0;
    char *raw = (char *)malloc(sz + 1);
    if (!raw || !ReadFile(h, raw, sz, &rd, NULL) || rd != sz) { CloseHandle(h); free(raw); return 0; }
    CloseHandle(h);
    char *p = raw; DWORD n = sz;
    if (n >= 3 && (unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) { p += 3; n -= 3; }
    int wn = MultiByteToWideChar(CP_UTF8, 0, p, (int)n, NULL, 0);
    wchar_t *w = (wchar_t *)malloc(((size_t)wn + 2) * sizeof(wchar_t));
    if (!w) { free(raw); return 0; }
    MultiByteToWideChar(CP_UTF8, 0, p, (int)n, w, wn);
    w[wn] = 0; free(raw);
    uint32_t lines = 1;
    for (int i = 0; i < wn; i++) if (w[i] == L'\n') lines++;
    g_rows = (Row *)calloc(lines, sizeof(Row));
    int i = 0;
    while (i < wn) {
        int ls = i;
        while (i < wn && w[i] != L'\n') i++;
        int le = i; if (i < wn) i++;
        if (le > ls && w[le - 1] == L'\r') le--;
        if (le <= ls) continue;
        int t1 = -1;
        for (int k = ls; k < le; k++) if (w[k] == L'\t') { t1 = k; break; }
        if (t1 <= ls) continue;
        w[t1] = 0; w[le] = 0;
        Row *r = &g_rows[g_nrows++];
        r->key = w + ls; r->klen = (uint32_t)(t1 - ls);
        r->val = w + t1 + 1; r->vlen = unescape_w(r->val, (uint32_t)(le - t1 - 1));
    }
    logf_("loaded %s: %u rows", path, g_nrows);
    return g_nrows > 0;
}

/* ------------------------------------------------------------------ il2cpp helpers */
static int resolve_api(void) {
    HMODULE ga = GetModuleHandleW(L"GameAssembly.dll");
    if (!ga) return 0;
    int miss = 0;
#define X(ret, name, args) name = (ret (*) args)GetProcAddress(ga, #name); if (!name) { logf_("missing export: %s", #name); miss++; }
    IL2CPP_FN_LIST(X)
#undef X
    return miss == 0;
}

static LONG g_inv_err;
static Il2CppObject *inv(Il2CppMethodInfo *m, void *obj, void **args, const char *what) {
    Il2CppObject *exc = NULL;
    Il2CppObject *r = il2cpp_runtime_invoke(m, obj, args, &exc);
    if (exc) {
        if (InterlockedIncrement(&g_inv_err) <= 10) {
            char *tn = NULL; (void)tn;
            logf_("invoke %s raised a managed exception (%p)", what, (void *)exc);
        }
        return NULL;
    }
    return r;
}

static void utf8_of(Il2CppString *s, char *out, int cap) {
    out[0] = 0; if (!s) return;
    int l = il2cpp_string_length(s); if (l > 200) l = 200;
    int nb = WideCharToMultiByte(CP_UTF8, 0, (const wchar_t *)il2cpp_string_chars(s), l, out, cap - 1, NULL, NULL);
    out[nb > 0 ? nb : 0] = 0;
}

/* ------------------------------------------------------------------ injection */
static volatile LONG g_done, g_busy, g_api_ok;
static Il2CppMethodInfo *m_contains, *m_getitem, *m_setitem, *m_ctor;
static Il2CppFieldInfo *f_dict;
static size_t g_dict_off = 0x20;
static void *g_mi_all;                 /* MethodInfo* last seen for get_AllLanguagesNames */
typedef Il2CppObject *(__fastcall *FnGetAll)(void *self, void *mi);
static FnGetAll o_get_all;

static int dict_contains(Il2CppObject *d, Il2CppString *k) {
    void *a[1] = { k };
    Il2CppObject *r = inv(m_contains, d, a, "ContainsKey");
    return r ? (*(uint8_t *)il2cpp_object_unbox(r) != 0) : 0;
}
static void dict_set(Il2CppObject *d, Il2CppString *k, Il2CppObject *v) {
    void *a[2] = { k, v };
    inv(m_setitem, d, a, "set_Item");
}
static Il2CppObject *dict_get(Il2CppObject *d, Il2CppString *k) {
    void *a[1] = { k };
    return inv(m_getitem, d, a, "get_Item");
}
static Il2CppString *S16(const wchar_t *w, uint32_t n) { return il2cpp_string_new_utf16((const uint16_t *)w, (int32_t)n); }
static Il2CppString *SA(const char *a) {
    wchar_t w[128]; int n = MultiByteToWideChar(CP_UTF8, 0, a, -1, w, 128) - 1; if (n < 0) n = 0;
    return S16(w, (uint32_t)n);
}

static void log_all_languages(void *self) {
    if (!o_get_all) return;
    Il2CppObject *arr = o_get_all(self, g_mi_all);
    if (!arr) { logf_("AllLanguagesNames = null"); return; }
    int64_t n = *(int64_t *)((char *)arr + 0x18);
    char line[512] = ""; 
    for (int64_t i = 0; i < n && i < 20; i++) {
        char u[64]; utf8_of(((Il2CppString **)((char *)arr + 0x20))[i], u, sizeof u);
        snprintf(line + strlen(line), sizeof line - strlen(line) - 1, "%s%s", i ? ", " : "", u);
    }
    logf_("AllLanguagesNames (%lld): %s", (long long)n, line);
}

static void ensure_injected(void *self) {
    if (g_done || !self || !g_api_ok) return;
    if (InterlockedCompareExchange(&g_busy, 1, 0) != 0) return;
    do {
        Il2CppClass *mc = il2cpp_object_get_class((Il2CppObject *)self);
        if (!f_dict) {
            f_dict = il2cpp_class_get_field_from_name(mc, "Dictionary");
            if (f_dict) g_dict_off = il2cpp_field_get_offset(f_dict);
            logf_("LocalizationManager.Dictionary field offset 0x%zX (%s)", g_dict_off, f_dict ? "by name" : "default");
        }
        Il2CppObject *D = *(Il2CppObject **)((char *)self + g_dict_off);
        if (!D) break;                              /* not read yet */
        Il2CppClass *dc = il2cpp_object_get_class(D);
        if (!m_contains) {
            m_contains = il2cpp_class_get_method_from_name(dc, "ContainsKey", 1);
            m_getitem = il2cpp_class_get_method_from_name(dc, "get_Item", 1);
            m_setitem = il2cpp_class_get_method_from_name(dc, "set_Item", 2);
            logf_("Dictionary methods: ContainsKey=%p get_Item=%p set_Item=%p", (void *)m_contains, (void *)m_getitem, (void *)m_setitem);
            if (!m_contains || !m_getitem || !m_setitem) { g_done = 2; break; }
        }
        Il2CppString *kEn = SA("English"), *kVi = SA("Vietnamese");
        if (!dict_contains(D, kEn)) break;          /* dictionary not filled yet */
        if (dict_contains(D, kVi)) { logf_("Vietnamese already present"); g_done = 1; break; }
        Il2CppObject *en = dict_get(D, kEn);
        if (!en) { logf_("English inner dictionary not readable"); g_done = 2; break; }
        Il2CppClass *ic = il2cpp_object_get_class(en);
        m_ctor = il2cpp_class_get_method_from_name(ic, ".ctor", 0);
        if (!m_ctor) { logf_("inner Dictionary .ctor not found"); g_done = 2; break; }
        Il2CppObject *nd = il2cpp_object_new(ic);
        if (!nd) { logf_("object_new failed"); g_done = 2; break; }
        { Il2CppObject *exc = NULL; il2cpp_runtime_invoke(m_ctor, nd, NULL, &exc); if (exc) { logf_(".ctor raised"); g_done = 2; break; } }
        DWORD t0 = GetTickCount();
        LONG before = g_inv_err;
        for (uint32_t i = 0; i < g_nrows; i++) dict_set(nd, S16(g_rows[i].key, g_rows[i].klen), (Il2CppObject *)S16(g_rows[i].val, g_rows[i].vlen));
        dict_set(D, kVi, nd);
        logf_("INJECTED Vietnamese: %u rows in %lu ms, invoke errors %ld", g_nrows, GetTickCount() - t0, (long)(g_inv_err - before));
        g_done = 1;
        log_all_languages(self);
    } while (0);
    InterlockedExchange(&g_busy, 0);
}

/* The other languages are filled lazily by the game (an empty inner dictionary means "not loaded yet"), so the key
 * "Languages.Vietnamese" is added to a language only after the game has loaded it (Count > 0). */
static const char *const g_lang_names[] = { "English", "French", "German", "Japanese", "Chinese", "Spanish", "Polish", "Russian", "BrazilianPortuguese" };
#define NLANG 9
static char g_named[NLANG];
static Il2CppMethodInfo *m_count;
static ULONGLONG g_next_name_pass;
static void name_pass(void *self) {
    if (g_done != 1 || !self) return;
    ULONGLONG now = GetTickCount64();
    if (now < g_next_name_pass) return;
    g_next_name_pass = now + 150;
    if (InterlockedCompareExchange(&g_busy, 1, 0) != 0) return;
    Il2CppObject *D = *(Il2CppObject **)((char *)self + g_dict_off);
    if (D) {
        static const wchar_t lab[] = L"Ti\u1EBFng Vi\u1EC7t";
        for (int i = 0; i < NLANG; i++) {
            if (g_named[i]) continue;
            Il2CppString *k = SA(g_lang_names[i]);
            if (!dict_contains(D, k)) continue;
            Il2CppObject *inner = dict_get(D, k);
            if (!inner) continue;
            if (!m_count) m_count = il2cpp_class_get_method_from_name(il2cpp_object_get_class(inner), "get_Count", 0);
            Il2CppObject *cr = m_count ? inv(m_count, inner, NULL, "get_Count") : NULL;
            int cnt = cr ? *(int32_t *)il2cpp_object_unbox(cr) : -1;
            if (cnt > 100) {
                dict_set(inner, SA("Languages.Vietnamese"), (Il2CppObject *)S16(lab, 10));
                g_named[i] = 1;
                logf_("named Vietnamese in language %s (Count was %d)", g_lang_names[i], cnt);
            } else if (g_trace) {
                static volatile LONG n; if (InterlockedIncrement(&n) <= 30) logf_("language %s Count=%d (not loaded)", g_lang_names[i], cnt);
            }
        }
    }
    InterlockedExchange(&g_busy, 0);
}

/* ------------------------------------------------------------------ hooks */
typedef void (__fastcall *FnRead)(void *self, Il2CppString *path, void *mi);
typedef void (__fastcall *FnVoid0)(void *self, void *mi);
typedef void (__fastcall *FnSetLang)(void *self, Il2CppString *v, void *mi);
typedef Il2CppString *(__fastcall *FnLoc)(void *self, Il2CppString *key, void *mi);
static FnRead o_read; static FnVoid0 o_init; static FnSetLang o_setlang; static FnLoc o_loc;
static volatile LONG g_n_loc;

static void __fastcall hk_read(void *self, Il2CppString *path, void *mi) {
    char u[200]; if (g_api_ok) utf8_of(path, u, sizeof u); else u[0] = 0;
    logf_("Read('%s') enter", u);
    o_read(self, path, mi);
    logf_("Read exit");
    ensure_injected(self);
}
static void __fastcall hk_init(void *self, void *mi) {
    logf_("Initialize enter");
    o_init(self, mi);
    logf_("Initialize exit");
    ensure_injected(self);
}
static Il2CppObject *__fastcall hk_all(void *self, void *mi) {
    g_mi_all = mi;
    ensure_injected(self);
    return o_get_all(self, mi);
}
static void __fastcall hk_setlang(void *self, Il2CppString *v, void *mi) {
    ensure_injected(self);
    char u[100]; utf8_of(v, u, sizeof u);
    logf_("set_Language('%s') done=%ld", u, (long)g_done);
    o_setlang(self, v, mi);
}
static Il2CppString *__fastcall hk_loc(void *self, Il2CppString *key, void *mi) {
    ensure_injected(self);
    name_pass(self);
    Il2CppString *r = o_loc(self, key, mi);
    if (g_trace) {
        LONG n = InterlockedIncrement(&g_n_loc);
        if (n <= 80) { char k[160], v[160]; utf8_of(key, k, sizeof k); utf8_of(r, v, sizeof v); logf_("Localize#%ld '%s' -> '%s'", (long)n, k, v); }
    }
    return r;
}

typedef struct { const char *name; uint32_t rva; void *detour; void **orig; unsigned char pro[16]; } HookDef;
static HookDef g_hooks[] = {
    { "LocalizationManager.Read",               0x882F50, (void *)hk_read,    (void **)&o_read,    {0x48,0x89,0x5C,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x4C,0x24,0x08,0x57} },
    { "LocalizationManager.Initialize",         0x882790, (void *)hk_init,    (void **)&o_init,    {0x48,0x89,0x5C,0x24,0x10,0x56,0x48,0x83,0xEC,0x30,0x80,0x3D,0x03,0x16,0x71,0x02} },
    { "LocalizationManager.get_AllLanguagesNames", 0x882250, (void *)hk_all,  (void **)&o_get_all, {0x40,0x53,0x48,0x83,0xEC,0x40,0x80,0x3D,0x43,0x1B,0x71,0x02,0x00,0x48,0x8B,0xD9} },
    { "LocalizationManager.set_Language",       0x882320, (void *)hk_setlang, (void **)&o_setlang, {0x48,0x89,0x5C,0x24,0x08,0x57,0x48,0x83,0xEC,0x20,0x80,0x3D,0x70,0x1A,0x71,0x02} },
    { "LocalizationManager.Localize(string)",   0x883E40, (void *)hk_loc,     (void **)&o_loc,     {0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xEC,0x20,0x80,0x3D,0x58,0xFF,0x70,0x02} },
};

static int install_hooks(void) {
    unsigned char *base = (unsigned char *)GetModuleHandleW(L"GameAssembly.dll");
    if (!base) return 0;
    for (size_t i = 0; i < sizeof g_hooks / sizeof g_hooks[0]; i++) {
        if (memcmp(base + g_hooks[i].rva, g_hooks[i].pro, 16) != 0) {
            logf_("prologue mismatch at %s (RVA 0x%X): this is not the supported GameAssembly.dll build - pack stays inert", g_hooks[i].name, g_hooks[i].rva);
            return 0;
        }
    }
    if (MH_Initialize() != MH_OK) { logf_("MH_Initialize failed"); return 0; }
    int ok = 0;
    for (size_t i = 0; i < sizeof g_hooks / sizeof g_hooks[0]; i++) {
        void *t = base + g_hooks[i].rva;
        if (MH_CreateHook(t, g_hooks[i].detour, g_hooks[i].orig) == MH_OK && MH_EnableHook(t) == MH_OK) { ok++; logf_("hook %s ok (GameAssembly+0x%X)", g_hooks[i].name, g_hooks[i].rva); }
        else logf_("hook %s FAILED", g_hooks[i].name);
    }
    logf_("installed %d/%d hooks", ok, (int)(sizeof g_hooks / sizeof g_hooks[0]));
    return ok;
}

/* ------------------------------------------------------------------ init */
static DWORD WINAPI init_thread(LPVOID unused) {
    (void)unused;
    logf_("--- Midnight Fight Express Vietnamese pack start. dir=%s", g_dir);
    char tsv[MAX_PATH]; snprintf(tsv, sizeof tsv, "%s\\strings_vi.tsv", g_datadir);
    if (!table_load(tsv)) { logf_("no translation table - pack disabled"); return 0; }
    g_trace = flag_exists("mvi_trace.flag");
    HMODULE ga = NULL;
    for (int i = 0; i < 120000 && !(ga = GetModuleHandleW(L"GameAssembly.dll")); i++) Sleep(1);
    if (!ga) { logf_("GameAssembly never loaded"); return 0; }
    /* the hooks only run when the game calls LocalizationManager, which happens in the booting scene, long after graphics init */
    for (int i = 0; i < 240 && !GetModuleHandleW(L"d3d11.dll") && !GetModuleHandleW(L"opengl32.dll"); i++) Sleep(250);
    Sleep(1500);
    if (!resolve_api()) { logf_("il2cpp exports missing - pack disabled"); return 0; }
    g_api_ok = 1;
    install_hooks();
    return 0;
}

#include "winmm_proxy.inc"

static void load_real_winmm(void) {
    wchar_t path[MAX_PATH];
    GetSystemDirectoryW(path, MAX_PATH);
    wcscat(path, L"\\winmm.dll");
    HMODULE real = LoadLibraryW(path);
    if (!real) return;
    for (int i = 0; i < MVI_PROXY_COUNT; i++) {
        const char *nm = mvi_proxy_names[i];
        mvi_proxy_tab[i] = (void *)GetProcAddress(real, nm ? nm : (LPCSTR)(ULONG_PTR)mvi_proxy_ords[i]);
    }
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r) {
    (void)r;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        load_real_winmm();
        GetModuleFileNameA(h, g_dir, MAX_PATH);
        char *s = strrchr(g_dir, '\\'); if (s) *s = 0;
        snprintf(g_datadir, sizeof g_datadir, "%s\\MFEVietnamese", g_dir);
        snprintf(g_logpath, sizeof g_logpath, "%s\\MFEVietnamese\\mfe_vi.log", g_dir);
        InitializeCriticalSection(&g_log_cs);
        /* only the game process runs the pack; tools that load this DLL stay inert */
        char exe[MAX_PATH]; GetModuleFileNameA(NULL, exe, MAX_PATH);
        const char *b = strrchr(exe, '\\'); b = b ? b + 1 : exe;
        if (_stricmp(b, "MidnightFightExpress.exe") == 0) CreateThread(NULL, 0, init_thread, NULL, 0, NULL);
    }
    return TRUE;
}
