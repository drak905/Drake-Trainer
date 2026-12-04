/*
 *  Down in Bermuda - Vietnamese language pack  (winmm.dll proxy, Unity 6000.3 IL2CPP x64, metadata v39)
 *
 *  Route (no game file is changed; everything is looked up BY NAME through the il2cpp C API):
 *   - The game keeps all 400 texts in a custom TextDatabase (15 languages).  Slot 55 = PlatformLanguage.FrenchCanadian.
 *     This pack turns that slot into "Tieng Viet":
 *       1. TextDatabase.GetText(category, id)   -> when the selected language is FrenchCanadian, answer from
 *                                                  BermudaVietnamese\strings_vi.tsv (category, id, text).
 *       2. SystemDataContainerBase.GetLanguage/SetLanguage (and PlatformManagerBase.GetLanguage) are watched to know the language.
 *       3. OptionsScreen.refreshLanguageButtons/refreshText -> the FrenchCanadian button label becomes "Tiếng Việt".
 *       4. UnityEngine.UI.Text.set_text -> while Vietnamese is active, Texts that use Futura (no tone marks) switch to
 *          NotoSansCJK-Regular, which the game already ships and which has all 134 Vietnamese letters.
 *  Uninstall = delete winmm.dll and the data folder: the slot is Canadian French again (nothing was changed on disk).
 *
 *  Dev switches (files next to the dll): bvi_dump.flag (class dump), bvi_force.flag (pretend the saved language is slot 55),
 *  bvi_debug.flag (status file bvi_status.txt).
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include "bvi_il2cpp.h"
#include "MinHook.h"

static char g_dir[MAX_PATH], g_datadir[MAX_PATH], g_logpath[MAX_PATH];
static CRITICAL_SECTION g_log_cs;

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
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\%s", g_dir, name);
    return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES;
}

/* ------------------------------------------------------------------ il2cpp lookup */
static int resolve_api(void) {
    HMODULE ga = GetModuleHandleW(L"GameAssembly.dll");
    if (!ga) return 0;
    int miss = 0;
#define X(ret, name, args) name = (ret (*) args)GetProcAddress(ga, #name); if (!name) { logf_("missing export: %s", #name); miss++; }
    IL2CPP_FN_LIST(X)
#undef X
    return miss == 0;
}

static Il2CppClass *find_class(const char *ns, const char *name) {
    size_t n = 0;
    const Il2CppAssembly **asms = il2cpp_domain_get_assemblies(il2cpp_domain_get(), &n);
    for (size_t k = 0; asms && k < n; k++) {
        Il2CppImage *img = il2cpp_assembly_get_image(asms[k]);
        Il2CppClass *c = img ? il2cpp_class_from_name(img, ns, name) : NULL;
        if (c) return c;
    }
    return NULL;
}

/* ------------------------------------------------------------------ translation table: (category, id) -> text */
typedef struct { int32_t cat; wchar_t *id; uint32_t idlen; wchar_t *val; uint32_t vlen; uint32_t hash; uint32_t handle; } Entry;
static Entry *g_items; static uint32_t g_count; static uint32_t *g_slots; static uint32_t g_mask;

static uint32_t fnv(int32_t cat, const uint16_t *s, uint32_t n) {
    uint32_t h = 2166136261u ^ (uint32_t)cat; h *= 16777619u;
    for (uint32_t i = 0; i < n; i++) { h ^= s[i]; h *= 16777619u; }
    return h;
}

static uint32_t unescape_w(wchar_t *s, uint32_t n) {
    uint32_t o = 0;
    for (uint32_t i = 0; i < n; i++) {
        wchar_t c = s[i];
        if (c == L'\\' && i + 1 < n) {
            wchar_t d = s[i + 1];
            if (d == L'n') { s[o++] = L'\n'; i++; continue; }
            if (d == L't') { s[o++] = L'\t'; i++; continue; }
            if (d == L'r') { s[o++] = L'\r'; i++; continue; }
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
    g_items = (Entry *)calloc(lines, sizeof(Entry));
    int i = 0;
    while (i < wn) {
        int ls = i;
        while (i < wn && w[i] != L'\n') i++;
        int le = i; if (i < wn) i++;
        if (le > ls && w[le - 1] == L'\r') le--;
        if (le <= ls) continue;
        int t1 = -1, t2 = -1;
        for (int k = ls; k < le; k++) if (w[k] == L'\t') { if (t1 < 0) t1 = k; else { t2 = k; break; } }
        if (t1 < 0 || t2 < 0) continue;
        w[t1] = 0; w[t2] = 0; w[le] = 0;
        Entry *e = &g_items[g_count];
        e->cat = _wtoi(w + ls);
        e->id = w + t1 + 1; e->idlen = (uint32_t)(t2 - t1 - 1);
        e->val = w + t2 + 1; e->vlen = unescape_w(e->val, (uint32_t)(le - t2 - 1));
        e->hash = fnv(e->cat, (const uint16_t *)e->id, e->idlen);
        g_count++;
    }
    uint32_t sizep = 16; while (sizep < g_count * 2) sizep <<= 1;
    g_slots = (uint32_t *)calloc(sizep, sizeof(uint32_t)); g_mask = sizep - 1;
    for (uint32_t k = 0; k < g_count; k++) {
        uint32_t s = g_items[k].hash & g_mask;
        while (g_slots[s]) s = (s + 1) & g_mask;
        g_slots[s] = k + 1;
    }
    logf_("loaded %s: %u entries", path, g_count);
    return g_count > 0;
}

static Entry *table_find(int32_t cat, const uint16_t *chars, uint32_t len) {
    if (!g_slots) return NULL;
    uint32_t h = fnv(cat, chars, len), s = h & g_mask;
    while (g_slots[s]) {
        Entry *e = &g_items[g_slots[s] - 1];
        if (e->hash == h && e->cat == cat && e->idlen == len && memcmp(e->id, chars, (size_t)len * 2) == 0) return e;
        s = (s + 1) & g_mask;
    }
    return NULL;
}

static Il2CppString *entry_string(Entry *e) {
    /* a fresh managed string per call: caching behind il2cpp_gchandle_get_target crashed in this Unity 6 runtime
     * and text lookups are not hot, so the GC simply owns the strings we hand out */
    return il2cpp_string_new_utf16((const uint16_t *)e->val, (int32_t)e->vlen);
}

/* ------------------------------------------------------------------ state */
static volatile LONG g_lang = -9999;        /* last PlatformLanguage value seen */
static int32_t g_frca = -1;                 /* PlatformLanguage.FrenchCanadian (= slot 55) */
static int g_force, g_trace;
static volatile LONG g_hits, g_miss, g_gettext_calls, g_settext_fixed, g_labels_set, g_lang_changes;
#define ACTIVE() (g_frca >= 0 && g_lang == g_frca)

static void *g_mi_getfont_mi, *g_mi_setfont_mi;

/* ------------------------------------------------------------------ fonts */
static Il2CppObject *g_font_noto, *g_font_futura;
static uint32_t g_font_noto_h, g_font_futura_h;
static Il2CppMethodInfo *m_get_name, *m_find_all, *m_setfont_inv, *m_settext_inv, *m_gettext_inv, *m_gcsic, *m_gcic;
static Il2CppObject *g_text_type_obj; static uint32_t g_text_type_h;
static void *(*p_text_getfont)(void *self, void *mi);
static void (*p_text_setfont)(void *self, void *font, void *mi);
static ULONGLONG g_font_next_try;

static void utf8_of(Il2CppString *s, char *out, int cap) {
    out[0] = 0; if (!s) return;
    int l = il2cpp_string_length(s); if (l > 200) l = 200;
    int nb = WideCharToMultiByte(CP_UTF8, 0, (const wchar_t *)il2cpp_string_chars(s), l, out, cap - 1, NULL, NULL);
    out[nb > 0 ? nb : 0] = 0;
}

static int find_fonts(void) {
    if (g_font_noto) return 1;
    ULONGLONG now = GetTickCount64();
    if (now < g_font_next_try) return 0;
    g_font_next_try = now + 3000;
    if (!m_find_all || !m_get_name) return 0;
    Il2CppClass *fc = find_class("UnityEngine", "Font");
    if (!fc) return 0;
    Il2CppObject *ft = il2cpp_type_get_object(il2cpp_class_get_type(fc));
    void *args[1] = { ft };
    Il2CppObject *exc = NULL;
    Il2CppObject *arr = il2cpp_runtime_invoke(m_find_all, NULL, args, &exc);
    if (!arr || exc) return 0;
    int64_t n = *(int64_t *)((char *)arr + 0x18);
    void **items = (void **)((char *)arr + 0x20);
    for (int64_t i = 0; i < n; i++) {
        Il2CppObject *f = (Il2CppObject *)items[i];
        if (!f) continue;
        Il2CppObject *e2 = NULL;
        Il2CppString *nm = (Il2CppString *)il2cpp_runtime_invoke(m_get_name, f, NULL, &e2);
        char u[256]; utf8_of(nm, u, sizeof u);
        if (!g_font_noto && strstr(u, "NotoSansCJK")) { g_font_noto = f; g_font_noto_h = il2cpp_gchandle_new(f, 0); logf_("font: Noto = '%s'", u); }
        else if (!g_font_futura && strstr(u, "Futura")) { g_font_futura = f; g_font_futura_h = il2cpp_gchandle_new(f, 0); logf_("font: Futura = '%s'", u); }
        else if (i < 12) logf_("font seen: '%s'", u);
    }
    return g_font_noto != NULL;
}

/* ------------------------------------------------------------------ hooks */
typedef int32_t (__fastcall *FnGetLang)(void *self, void *mi);
typedef void (__fastcall *FnSetLang)(void *self, int32_t v, void *mi);
typedef Il2CppString *(__fastcall *FnGetText)(void *self, int32_t cat, Il2CppString *id, void *mi);
typedef void (__fastcall *FnSetText)(void *self, Il2CppString *s, void *mi);
typedef void (__fastcall *FnVoid0)(void *self, void *mi);
typedef void (__fastcall *FnVoid1)(void *self, int32_t a, void *mi);
static FnGetLang o_getlang_sys, o_getlang_plat;
static FnSetLang o_setlang;
static FnGetText o_gettext;
static FnSetText o_settext;
static FnVoid0 o_refresh_buttons;
static FnVoid1 o_refresh_text;

static void note_lang(int32_t v) {
    LONG old = InterlockedExchange(&g_lang, v);
    if (old != v) { InterlockedIncrement(&g_lang_changes); logf_("language -> %ld (slot55=%d active=%d)", (long)v, g_frca, (int)(v == g_frca)); }
}

static int32_t __fastcall hk_getlang_sys(void *self, void *mi) { int32_t r = o_getlang_sys(self, mi); if (g_force && g_frca >= 0) r = g_frca; note_lang(r); return r; }
static int32_t __fastcall hk_getlang_plat(void *self, void *mi) { int32_t r = o_getlang_plat(self, mi); if (g_force && g_frca >= 0) r = g_frca; note_lang(r); return r; }
static void __fastcall hk_setlang(void *self, int32_t v, void *mi) { note_lang(v); /* before the original: it refreshes all texts synchronously */ o_setlang(self, v, mi); note_lang(v); }

static Il2CppString *__fastcall hk_gettext(void *self, int32_t cat, Il2CppString *id, void *mi) {
    LONG nth = InterlockedIncrement(&g_gettext_calls);
    if (g_trace && nth <= 120) { char nm[160]; utf8_of(id, nm, sizeof nm); logf_("GetText#%ld cat=%d id='%s' self=%p active=%d", nth, cat, nm, self, (int)ACTIVE()); }
    if (ACTIVE() && id) {
        Entry *e = table_find(cat, il2cpp_string_chars(id), (uint32_t)il2cpp_string_length(id));
        if (e) { Il2CppString *s = entry_string(e); if (s) { InterlockedIncrement(&g_hits); return s; } }
        LONG m = InterlockedIncrement(&g_miss);
        if (m <= 100) { char nm[200]; utf8_of(id, nm, sizeof nm); logf_("TEXT MISS #%ld: cat=%d id='%s'", m, cat, nm); }
    }
    return o_gettext(self, cat, id, mi);
}

/* the game has several Font objects named "Futura-PT-Medium": classify each pointer once by its name */
static void *g_fut_seen[32]; static char g_fut_flag[32]; static int g_fut_n;
static int is_futura(void *font) {
    if (!font) return 0;
    for (int i = 0; i < g_fut_n; i++) if (g_fut_seen[i] == font) return g_fut_flag[i];
    char u[128]; Il2CppObject *ex = NULL;
    utf8_of((Il2CppString *)il2cpp_runtime_invoke(m_get_name, font, NULL, &ex), u, sizeof u);
    int f = strstr(u, "Futura") != NULL;
    if (g_fut_n < 32) { g_fut_seen[g_fut_n] = font; g_fut_flag[g_fut_n] = (char)f; g_fut_n++; }
    return f;
}

static volatile LONG g_skip_swap;   /* set while we write the language-button label (swapping its font renders it blank) */
static void __fastcall hk_settext(void *self, Il2CppString *s, void *mi) {
    if (ACTIVE() && !g_skip_swap && self && p_text_getfont && find_fonts()) {
        void *cur = p_text_getfont(self, g_mi_getfont_mi);
        if (g_trace) {
            static volatile LONG n; LONG k = InterlockedIncrement(&n);
            if (k <= 60) {
                char fn[128] = "?", tx[100]; Il2CppObject *ex = NULL;
                if (cur && m_get_name) utf8_of((Il2CppString *)il2cpp_runtime_invoke(m_get_name, cur, NULL, &ex), fn, sizeof fn);
                utf8_of(s, tx, sizeof tx);
                logf_("set_text#%ld font=%p '%s' noto=%d futura=%d text='%s'", k, cur, fn, (int)(cur == (void *)g_font_noto), (int)(cur == (void *)g_font_futura), tx);
            }
        }
        if (cur && cur != (void *)g_font_noto && is_futura(cur)) { p_text_setfont(self, g_font_noto, g_mi_setfont_mi); InterlockedIncrement(&g_settext_fixed); }
    }
    o_settext(self, s, mi);
}

/* make the FrenchCanadian button of the options screen read "Tiếng Việt" */
static Il2CppClass *g_opt_cls;
static Il2CppFieldInfo *g_f_buttons, *g_f_languages;
static void apply_labels(void *opt) {
    if (!opt || g_frca < 0 || !m_gcsic || !g_text_type_obj) return;
    if (!g_f_buttons) {
        g_f_buttons = il2cpp_class_get_field_from_name(g_opt_cls, "languageButtons");
        g_f_languages = il2cpp_class_get_field_from_name(g_opt_cls, "languages");
        if (!g_f_buttons || !g_f_languages) { logf_("OptionsScreen fields missing"); return; }
    }
    char *btns = *(char **)((char *)opt + il2cpp_field_get_offset(g_f_buttons));
    char *langs = *(char **)((char *)opt + il2cpp_field_get_offset(g_f_languages));
    if (!btns || !langs) return;
    int64_t nb = *(int64_t *)(btns + 0x18), nl = *(int64_t *)(langs + 0x18);
    for (int64_t i = 0; i < nb && i < nl; i++) {
        if (((int32_t *)(langs + 0x20))[i] != g_frca) continue;
        void *btn = ((void **)(btns + 0x20))[i];
        if (!btn) continue;
        int incl = 1;
        void *a[2] = { g_text_type_obj, &incl };
        Il2CppObject *exc = NULL;
        Il2CppObject *arr = il2cpp_runtime_invoke(m_gcsic, btn, a, &exc);
        void *single[1]; void **items; int64_t nt;
        if (!arr || exc) {
            char sig[300] = ""; uint32_t pc = il2cpp_method_get_param_count(m_gcsic);
            for (uint32_t q = 0; q < pc; q++) { char *pt = il2cpp_type_get_name(il2cpp_method_get_param(m_gcsic, q)); snprintf(sig + strlen(sig), sizeof sig - strlen(sig) - 1, "%s;", pt ? pt : "?"); if (pt) il2cpp_free(pt); }
            logf_("language button %d: GetComponentsInChildren(%s) failed arr=%p exc=%p - using GetComponentInChildren", (int)i, sig, (void *)arr, (void *)exc);
            exc = NULL;
            single[0] = m_gcic ? il2cpp_runtime_invoke(m_gcic, btn, a, &exc) : NULL;
            if (!single[0] || exc) { logf_("language button %d: no Text found", (int)i); continue; }
            items = single; nt = 1;
        } else { nt = *(int64_t *)((char *)arr + 0x18); items = (void **)((char *)arr + 0x20); }
        static const wchar_t lab[] = L"Ti\u1EBFng Vi\u1EC7t";
        for (int64_t k = 0; k < nt; k++) {
            void *txt = items[k];
            if (!txt) continue;
            if (g_trace) {
                Il2CppString *cur = (Il2CppString *)il2cpp_runtime_invoke(m_gettext_inv, txt, NULL, &exc);
                char u[160]; utf8_of(cur, u, sizeof u);
                logf_("language button %d text[%lld] = '%s'", (int)i, (long long)k, u);
            }
            Il2CppString *s = il2cpp_string_new_utf16((const uint16_t *)lab, 10);
            void *sa[1] = { s };
            g_skip_swap = 1;
            il2cpp_runtime_invoke(m_settext_inv, txt, sa, &exc);
            g_skip_swap = 0;
            /* no explicit font: setting Noto here rendered the label blank; the set_text hook swaps Futura -> Noto while Vietnamese is active */
        }
        if (InterlockedIncrement(&g_labels_set) <= 5) logf_("language button %d label set on %lld Text(s)", (int)i, (long long)nt);
    }
}

static void __fastcall hk_refresh_buttons(void *self, void *mi) { o_refresh_buttons(self, mi); apply_labels(self); }
static void __fastcall hk_refresh_text(void *self, int32_t lang, void *mi) { o_refresh_text(self, lang, mi); apply_labels(self); }

static void *method_ptr(Il2CppClass *k, const char *name, int argc, Il2CppMethodInfo **mi_out) {
    Il2CppMethodInfo *mi = il2cpp_class_get_method_from_name(k, name, argc);
    if (mi_out) *mi_out = mi;
    return mi ? *(void **)mi : NULL;
}

static int hook_one(void *target, void *detour, void **orig, const char *what) {
    if (!target) { logf_("hook %s: method not found", what); return 0; }
    if (MH_CreateHook(target, detour, orig) != MH_OK || MH_EnableHook(target) != MH_OK) { logf_("hook %s FAILED", what); return 0; }
    logf_("hook %s ok (GameAssembly+0x%llX)", what, (unsigned long long)((unsigned char *)target - (unsigned char *)GetModuleHandleW(L"GameAssembly.dll")));
    return 1;
}

static int install_all(void) {
    int ok = 0, total = 0;
    Il2CppClass *td = find_class("", "TextDatabase");
    Il2CppClass *sysc = find_class("YakAndCo.AppCore.Data", "SystemDataContainerBase");
    Il2CppClass *plat = find_class("YakAndCo.AppCore", "PlatformManagerBase");
    Il2CppClass *textc = find_class("UnityEngine.UI", "Text");
    Il2CppClass *pl = find_class("YakAndCo.AppCore", "PlatformLanguage");
    g_opt_cls = find_class("", "OptionsScreen");
    logf_("classes: TextDatabase=%p SystemDataContainerBase=%p PlatformManagerBase=%p Text=%p PlatformLanguage=%p OptionsScreen=%p",
          (void *)td, (void *)sysc, (void *)plat, (void *)textc, (void *)pl, (void *)g_opt_cls);
    if (pl) {
        Il2CppFieldInfo *f = il2cpp_class_get_field_from_name(pl, "FrenchCanadian");
        int32_t v = -1;
        if (f) il2cpp_field_static_get_value(f, &v);
        g_frca = v;
        logf_("PlatformLanguage.FrenchCanadian = %d", v);
    }
    if (g_frca < 0) { logf_("cannot read slot value - pack disabled"); return 0; }

    /* helpers for fonts / labels */
    Il2CppClass *res = find_class("UnityEngine", "Resources"), *obj = find_class("UnityEngine", "Object"), *comp = find_class("UnityEngine", "Component");
    if (res) m_find_all = il2cpp_class_get_method_from_name(res, "FindObjectsOfTypeAll", 1);
    if (obj) m_get_name = il2cpp_class_get_method_from_name(obj, "get_name", 0);
    if (comp) { m_gcsic = il2cpp_class_get_method_from_name(comp, "GetComponentsInChildren", 2); m_gcic = il2cpp_class_get_method_from_name(comp, "GetComponentInChildren", 2); }
    if (textc) {
        g_text_type_obj = il2cpp_type_get_object(il2cpp_class_get_type(textc));
        g_text_type_h = il2cpp_gchandle_new(g_text_type_obj, 0);
        Il2CppMethodInfo *mi_gf = NULL;
        p_text_getfont = (void *(*)(void *, void *))method_ptr(textc, "get_font", 0, &mi_gf);
        p_text_setfont = (void (*)(void *, void *, void *))method_ptr(textc, "set_font", 1, &m_setfont_inv);
        g_mi_getfont_mi = mi_gf;
        g_mi_setfont_mi = m_setfont_inv;
        m_settext_inv = il2cpp_class_get_method_from_name(textc, "set_text", 1);
        m_gettext_inv = il2cpp_class_get_method_from_name(textc, "get_text", 0);
    }
    logf_("helpers: find_all=%p get_name=%p gcic=%p getfont=%p setfont=%p", (void *)m_find_all, (void *)m_get_name, (void *)m_gcsic, (void *)p_text_getfont, (void *)p_text_setfont);

    total++; if (td) ok += hook_one(method_ptr(td, "GetText", 2, NULL), (void *)hk_gettext, (void **)&o_gettext, "TextDatabase.GetText(cat,id)");
    total++; if (sysc) ok += hook_one(method_ptr(sysc, "GetLanguage", 0, NULL), (void *)hk_getlang_sys, (void **)&o_getlang_sys, "SystemDataContainerBase.GetLanguage");
    total++; if (sysc) ok += hook_one(method_ptr(sysc, "SetLanguage", 1, NULL), (void *)hk_setlang, (void **)&o_setlang, "SystemDataContainerBase.SetLanguage");
    total++; if (plat) ok += hook_one(method_ptr(plat, "GetLanguage", 0, NULL), (void *)hk_getlang_plat, (void **)&o_getlang_plat, "PlatformManagerBase.GetLanguage");
    total++; if (textc) ok += hook_one(method_ptr(textc, "set_text", 1, NULL), (void *)hk_settext, (void **)&o_settext, "Text.set_text");
    total++; if (g_opt_cls) ok += hook_one(method_ptr(g_opt_cls, "refreshLanguageButtons", 0, NULL), (void *)hk_refresh_buttons, (void **)&o_refresh_buttons, "OptionsScreen.refreshLanguageButtons");
    total++; if (g_opt_cls) ok += hook_one(method_ptr(g_opt_cls, "refreshText", 1, NULL), (void *)hk_refresh_text, (void **)&o_refresh_text, "OptionsScreen.refreshText");
    logf_("installed %d/%d hooks", ok, total);
    return ok;
}

/* ------------------------------------------------------------------ class dump (dev only) */
static void dump_all(void) {
    char path[MAX_PATH]; snprintf(path, sizeof path, "%s\\bvi_dump.txt", g_dir);
    FILE *f = fopen(path, "w");
    if (!f) return;
    unsigned char *base = (unsigned char *)GetModuleHandleW(L"GameAssembly.dll");
    size_t n = 0;
    const Il2CppAssembly **asms = il2cpp_domain_get_assemblies(il2cpp_domain_get(), &n);
    for (size_t a = 0; a < n; a++) {
        Il2CppImage *img = il2cpp_assembly_get_image(asms[a]);
        const char *iname = il2cpp_image_get_name(img);
        fprintf(f, "### image %s (%zu classes)\n", iname, il2cpp_image_get_class_count(img));
        int full = strncmp(iname, "Assembly-CSharp", 15) == 0 || (strncmp(iname, "YakAndCo.", 9) == 0 && strstr(iname, "-Epic") == NULL);
        size_t cc = il2cpp_image_get_class_count(img);
        for (size_t c = 0; c < cc; c++) {
            Il2CppClass *k = il2cpp_image_get_class(img, c);
            if (!full) {
                const char *cn = il2cpp_class_get_name(k), *ns = il2cpp_class_get_namespace(k);
                int want = (!strcmp(ns, "UnityEngine.UI") && (!strcmp(cn, "Text") || !strcmp(cn, "FontData") || !strcmp(cn, "Button")))
                        || (!strcmp(ns, "UnityEngine") && (!strcmp(cn, "Font") || !strcmp(cn, "Resources") || !strcmp(cn, "Object") || !strcmp(cn, "Component")))
                        || (!strcmp(ns, "TMPro") && !strcmp(cn, "TMP_Text"));
                if (!want) continue;
            }
            Il2CppClass *p = il2cpp_class_get_parent(k);
            fprintf(f, "class %s.%s : %s\n", il2cpp_class_get_namespace(k), il2cpp_class_get_name(k), p ? il2cpp_class_get_name(p) : "-");
            void *it = NULL; Il2CppFieldInfo *fi;
            while ((fi = il2cpp_class_get_fields(k, &it))) {
                char *tn = il2cpp_type_get_name(il2cpp_field_get_type(fi));
                fprintf(f, "  F 0x%zX %s %s%s\n", il2cpp_field_get_offset(fi), tn ? tn : "?", il2cpp_field_get_name(fi), (il2cpp_field_get_flags(fi) & 0x10) ? " [static]" : "");
                if (tn) il2cpp_free(tn);
            }
            it = NULL; Il2CppMethodInfo *mi;
            while ((mi = il2cpp_class_get_methods(k, &it))) {
                void *mp = *(void **)mi;
                uint32_t ifl = 0; uint32_t fl = il2cpp_method_get_flags(mi, &ifl);
                char *rt = il2cpp_type_get_name(il2cpp_method_get_return_type(mi));
                fprintf(f, "  M 0x%llX %s%s %s(", mp ? (unsigned long long)((unsigned char *)mp - base) : 0ull, (fl & 0x10) ? "static " : "", rt ? rt : "?", il2cpp_method_get_name(mi));
                if (rt) il2cpp_free(rt);
                uint32_t pc = il2cpp_method_get_param_count(mi);
                for (uint32_t i = 0; i < pc; i++) {
                    char *pt = il2cpp_type_get_name(il2cpp_method_get_param(mi, i));
                    fprintf(f, "%s%s %s", i ? ", " : "", pt ? pt : "?", il2cpp_method_get_param_name(mi, i));
                    if (pt) il2cpp_free(pt);
                }
                fprintf(f, ")\n");
            }
        }
    }
    fclose(f);
    logf_("dump written");
}

/* ------------------------------------------------------------------ dev status file */
static DWORD WINAPI status_thread(LPVOID unused) {
    (void)unused;
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\bvi_status.txt", g_dir);
    for (;;) {
        FILE *f = fopen(p, "w");
        if (f) {
            fprintf(f, "entries=%u slot55=%d lang=%ld active=%d force=%d gettext_calls=%ld hits=%ld miss=%ld settext_fixed=%ld labels_set=%ld lang_changes=%ld noto=%p futura=%p\n",
                    g_count, g_frca, (long)g_lang, (int)ACTIVE(), g_force, (long)g_gettext_calls, (long)g_hits, (long)g_miss, (long)g_settext_fixed, (long)g_labels_set, (long)g_lang_changes,
                    (void *)g_font_noto, (void *)g_font_futura);
            fclose(f);
        }
        Sleep(2000);
    }
    return 0;
}

/* ------------------------------------------------------------------ init */
static DWORD WINAPI init_thread(LPVOID unused) {
    (void)unused;
    logf_("--- Down in Bermuda Vietnamese pack start. dir=%s", g_dir);
    char tsv[MAX_PATH]; snprintf(tsv, sizeof tsv, "%s\\strings_vi.tsv", g_datadir);
    if (!table_load(tsv)) { logf_("no translation table - pack disabled"); return 0; }
    g_force = flag_exists("bvi_force.flag");
    g_trace = flag_exists("bvi_trace.flag");

    HMODULE ga = NULL;
    for (int i = 0; i < 60000 && !(ga = GetModuleHandleW(L"GameAssembly.dll")); i++) Sleep(1);
    if (!ga) { logf_("GameAssembly never loaded"); return 0; }
    /* Unity 6: touching the il2cpp API while the runtime boots ends in "Fatal error in GC".  Graphics init (d3d11.dll)
     * comes after il2cpp init, so wait for it, then give the engine a few more seconds. */
    for (int i = 0; i < 480 && !GetModuleHandleW(L"d3d11.dll"); i++) Sleep(250);
    char dl[16] = "6000"; GetEnvironmentVariableA("BVI_DELAY_MS", dl, sizeof dl);
    Sleep((DWORD)atoi(dl));
    int ok = 0;
    for (int i = 0; i < 480; i++) { if (resolve_api() && il2cpp_domain_get()) { ok = 1; break; } Sleep(250); }
    if (!ok) { logf_("il2cpp never up"); return 0; }
    il2cpp_thread_attach(il2cpp_domain_get());   /* the GC must know this thread before any call that allocates */
    ok = 0;
    for (int i = 0; i < 480 && !ok; i++) { if (find_class("", "TextDatabase")) ok = 1; else Sleep(250); }
    if (!ok) { logf_("game classes never appeared - pack disabled"); return 0; }
    logf_("il2cpp ready, classes found");
    if (MH_Initialize() != MH_OK) { logf_("MH_Initialize failed"); return 0; }
    if (flag_exists("bvi_dump.flag")) dump_all();
    int n = install_all();
    if (n < 7) logf_("WARNING: only %d/7 hooks installed", n);
    if (flag_exists("bvi_debug.flag")) CreateThread(NULL, 0, status_thread, NULL, 0, NULL);
    return 0;
}

#include "winmm_proxy.inc"

static void load_real_winmm(void) {
    wchar_t path[MAX_PATH];
    GetSystemDirectoryW(path, MAX_PATH);
    wcscat(path, L"\\winmm.dll");
    HMODULE real = LoadLibraryW(path);
    if (!real) return;
    for (int i = 0; i < BVI_PROXY_COUNT; i++) {
        const char *nm = bvi_proxy_names[i];
        bvi_proxy_tab[i] = (void *)GetProcAddress(real, nm ? nm : (LPCSTR)(ULONG_PTR)bvi_proxy_ords[i]);
    }
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r) {
    (void)r;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        load_real_winmm();
        GetModuleFileNameA(h, g_dir, MAX_PATH);
        char *s = strrchr(g_dir, '\\'); if (s) *s = 0;
        snprintf(g_datadir, sizeof g_datadir, "%s\\BermudaVietnamese", g_dir);
        snprintf(g_logpath, sizeof g_logpath, "%s\\bermuda_vi.log", g_dir);
        InitializeCriticalSection(&g_log_cs);
        /* only the game process runs the pack; tools that load this DLL stay inert */
        char exe[MAX_PATH]; GetModuleFileNameA(NULL, exe, MAX_PATH);
        const char *b = strrchr(exe, '\\'); b = b ? b + 1 : exe;
        if (_stricmp(b, "DowninBermuda.exe") == 0) CreateThread(NULL, 0, init_thread, NULL, 0, NULL);
    }
    return TRUE;
}
