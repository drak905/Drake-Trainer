/*
 *  Turmoil - macOS 100% Vietnamese Language Pack
 *  Unity 2020.3.47f1 Mono Universal (arm64 + x86_64) via UnityPlayer.dylib proxy.
 *
 *  Coexists cleanly with the libmonobdwgc-2.0.dylib Trainer proxy in any install/uninstall order:
 *  - UnityPlayer.dylib re-exports @loader_path/UnityPlayer.dylib.orig.
 *  - Hooks mono_runtime_invoke + mono_runtime_invoke_array inside libmonobdwgc-2.0.dylib.orig
 *    (if loaded) else libmonobdwgc-2.0.dylib via mach_vm_remap / HDE64.
 *
 *  Architecture:
 *  - Loads TurmoilVietnamese/strings_vi.tsv (2,011 entries) into O(1) FNV-1a hash table (~1ms).
 *  - Builds 2 crisp SIL OFL 1.1 Spectral TMP_FontAssets (2048x2048 56pt SDFAA, HideFlags=61,
 *    pre-warmed with ASCII + all 134 Vietnamese diacritics) + UnityEngine.Font for legacy UI.Text.
 *  - Creates a native 16th LocalizationLanguage ("Vietnamese", parent=English, fontOverride=Spectral)
 *    registered in LanguageSettings.localizationMap + cloned 16th "Tiếng Việt" ToggleButton in the
 *    4x4 LanguageSettingsMenu.AllLanguages grid (slot #16 was empty!).
 *  - Persists choice via PlayerPrefs("TurmoilVI.Enabled") so uninstall never triggers
 *    KeyNotFoundException on vanilla startup.
 *  - Sweeps active TMP_Text & legacy UI.Text fonts cleanly (preserving CJK/Cyrillic language buttons
 *    and restoring exact original (Font, Material) when switching back to English/other languages).
 *  - Supports live F10 / Cmd+Shift+V EN <-> VI toggle.
 */
#include <dispatch/dispatch.h>
#include <dlfcn.h>
#include <limits.h>
#include <mach-o/dyld.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include "tvi_mono.h"
#include "tvi_hook_mac.h"

__attribute__((used, visibility("default")))
const char TVI_MAC_MARKER[] = "TVI-MAC-DYLIB-MARKER/1.0.0";

extern void tvi_install_hotkey_monitor(void);

/* ------------------------------------------------------------------ paths & logging */
static char g_fwdir[PATH_MAX], g_datadir[PATH_MAX], g_logdir[PATH_MAX], g_logpath[PATH_MAX];
static void *g_mono_handle;
static pthread_mutex_t g_log_mtx = PTHREAD_MUTEX_INITIALIZER;
static int g_ctor_once;

static int mkdir_p(const char *path) {
    char tmp[PATH_MAX];
    if (!path || !path[0]) return -1;
    snprintf(tmp, sizeof tmp, "%s", path);
    size_t len = strlen(tmp);
    if (len > 1 && tmp[len - 1] == '/') tmp[len - 1] = '\0';
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            mkdir(tmp, 0755);
            *p = '/';
        }
    }
    return mkdir(tmp, 0755);
}

static uint64_t now_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000ull + (uint64_t)(tv.tv_usec / 1000);
}

static void logf_(const char *fmt, ...) {
    if (!g_logpath[0]) return;
    pthread_mutex_lock(&g_log_mtx);
    FILE *f = fopen(g_logpath, "a");
    if (f) {
        struct timeval tv;
        gettimeofday(&tv, NULL);
        struct tm tm_;
        localtime_r(&tv.tv_sec, &tm_);
        fprintf(f, "[%02d:%02d:%02d.%03d] ",
                tm_.tm_hour, tm_.tm_min, tm_.tm_sec, (int)(tv.tv_usec / 1000));
        va_list ap;
        va_start(ap, fmt);
        vfprintf(f, fmt, ap);
        va_end(ap);
        fputc('\n', f);
        fclose(f);
    }
    pthread_mutex_unlock(&g_log_mtx);
}

static void init_paths(void) {
    char exe[PATH_MAX], real_exe[PATH_MAX];
    uint32_t sz = sizeof exe;
    if (_NSGetExecutablePath(exe, &sz) != 0) return;
    if (!realpath(exe, real_exe)) snprintf(real_exe, sizeof real_exe, "%s", exe);

    /* real_exe = .../Turmoil.app/Contents/MacOS/Turmoil */
    snprintf(g_fwdir, sizeof g_fwdir, "%s", real_exe);
    char *slash = strrchr(g_fwdir, '/'); if (slash) *slash = '\0';
    slash = strrchr(g_fwdir, '/'); if (slash) *slash = '\0';
    size_t l = strlen(g_fwdir);
    snprintf(g_fwdir + l, sizeof g_fwdir - l, "/Frameworks");

    snprintf(g_datadir, sizeof g_datadir, "%s/TurmoilVietnamese", g_fwdir);
    const char *home = getenv("HOME");
    if (home && home[0]) {
        snprintf(g_logdir, sizeof g_logdir,
                 "%s/Library/Application Support/com.Gamious.Turmoil/TurmoilVietnamese", home);
        mkdir_p(g_logdir);
    } else {
        snprintf(g_logdir, sizeof g_logdir, "%s", g_datadir);
    }
    snprintf(g_logpath, sizeof g_logpath, "%s/turmoil_vi.log", g_logdir);
}

/* ------------------------------------------------------------------ UTF-8 / UTF-16 & FNV-1a key->VI table */
typedef struct {
    char *key;
    uint32_t key_len;
    uint16_t *vi_u16;
    uint32_t vi_u16_len;
    char *vi_utf8;
    uint32_t hash;
} Entry;

static char *g_blob;
static Entry *g_items;
static uint32_t *g_slots;
static uint32_t g_count, g_mask;

static uint32_t fnv1a_bytes(const char *s, uint32_t len) {
    uint32_t h = 2166136261u;
    for (uint32_t i = 0; i < len; i++) {
        h ^= (uint8_t)s[i];
        h *= 16777619u;
    }
    return h ? h : 1u;
}

static size_t unescape_utf8(char *s, size_t len) {
    size_t r = 0, w = 0;
    while (r < len) {
        if (s[r] == '\\' && r + 1 < len) {
            char c = s[r + 1];
            if (c == 'n') { s[w++] = '\n'; r += 2; continue; }
            if (c == 't') { s[w++] = '\t'; r += 2; continue; }
            if (c == 'r') { s[w++] = '\r'; r += 2; continue; }
            if (c == '\\') { s[w++] = '\\'; r += 2; continue; }
        }
        s[w++] = s[r++];
    }
    s[w] = '\0';
    return w;
}

static uint32_t utf8_to_utf16(const char *src, size_t srclen, uint16_t *dst, uint32_t cap) {
    const uint8_t *s = (const uint8_t *)src;
    uint32_t o = 0;
    size_t i = 0;
    while (i < srclen) {
        uint32_t cp = 0xFFFD;
        uint8_t b0 = s[i];
        if (b0 < 0x80) { cp = b0; i += 1; }
        else if ((b0 & 0xE0) == 0xC0 && i + 1 < srclen && (s[i + 1] & 0xC0) == 0x80) {
            cp = ((uint32_t)(b0 & 0x1F) << 6) | (uint32_t)(s[i + 1] & 0x3F);
            if (cp < 0x80) cp = 0xFFFD;
            i += 2;
        } else if ((b0 & 0xF0) == 0xE0 && i + 2 < srclen &&
                   (s[i + 1] & 0xC0) == 0x80 && (s[i + 2] & 0xC0) == 0x80) {
            cp = ((uint32_t)(b0 & 0x0F) << 12) | ((uint32_t)(s[i + 1] & 0x3F) << 6) | (uint32_t)(s[i + 2] & 0x3F);
            if (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF)) cp = 0xFFFD;
            i += 3;
        } else if ((b0 & 0xF8) == 0xF0 && i + 3 < srclen &&
                   (s[i + 1] & 0xC0) == 0x80 && (s[i + 2] & 0xC0) == 0x80 && (s[i + 3] & 0xC0) == 0x80) {
            cp = ((uint32_t)(b0 & 0x07) << 18) | ((uint32_t)(s[i + 1] & 0x3F) << 12) |
                 ((uint32_t)(s[i + 2] & 0x3F) << 6) | (uint32_t)(s[i + 3] & 0x3F);
            if (cp < 0x10000 || cp > 0x10FFFF) cp = 0xFFFD;
            i += 4;
        } else { i += 1; }
        if (cp <= 0xFFFF) {
            if (dst && o < cap) dst[o] = (uint16_t)cp;
            o += 1;
        } else {
            cp -= 0x10000;
            if (dst && o + 1 < cap) {
                dst[o] = (uint16_t)(0xD800 + (cp >> 10));
                dst[o + 1] = (uint16_t)(0xDC00 + (cp & 0x3FF));
            }
            o += 2;
        }
    }
    return o;
}

static int table_load(const char *path) {
    uint64_t t0 = now_ms();
    FILE *f = fopen(path, "rb");
    if (!f) { logf_("missing strings file: %s", path); return 0; }
    fseek(f, 0, SEEK_END);
    long fsz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (fsz <= 0 || fsz > 32 * 1024 * 1024) { fclose(f); return 0; }
    g_blob = (char *)malloc((size_t)fsz + 2);
    if (!g_blob) { fclose(f); return 0; }
    size_t n = fread(g_blob, 1, (size_t)fsz, f);
    fclose(f);
    g_blob[n] = '\0';

    uint32_t lines = 0;
    for (size_t i = 0; i < n; i++) if (g_blob[i] == '\n') lines++;
    g_items = (Entry *)calloc(lines + 2, sizeof(Entry));
    if (!g_items) return 0;

    size_t p = 0;
    if (n >= 3 && (uint8_t)g_blob[0] == 0xEF && (uint8_t)g_blob[1] == 0xBB && (uint8_t)g_blob[2] == 0xBF) p = 3;
    while (p < n) {
        size_t eol = p;
        while (eol < n && g_blob[eol] != '\n') eol++;
        size_t le = eol;
        if (le > p && g_blob[le - 1] == '\r') le--;
        char *line = g_blob + p;
        size_t llen = le - p;
        p = eol + 1;
        if (llen == 0) continue;

        char *tab = (char *)memchr(line, '\t', llen);
        if (!tab) continue;
        size_t klen = (size_t)(tab - line);
        char *vraw = tab + 1;
        size_t vlen = llen - klen - 1;
        line[klen] = '\0';
        size_t kl2 = unescape_utf8(line, klen);
        size_t vl2 = unescape_utf8(vraw, vlen);
        if (kl2 == 0 || vl2 == 0) continue;

        uint32_t u16l = utf8_to_utf16(vraw, vl2, NULL, 0);
        uint16_t *u16 = (uint16_t *)malloc(((size_t)u16l + 1) * sizeof(uint16_t));
        if (!u16) continue;
        utf8_to_utf16(vraw, vl2, u16, u16l);
        u16[u16l] = 0;

        Entry *e = &g_items[g_count++];
        e->key = line;
        e->key_len = (uint32_t)kl2;
        e->vi_u16 = u16;
        e->vi_u16_len = u16l;
        e->vi_utf8 = vraw;
        e->hash = fnv1a_bytes(e->key, e->key_len);
    }

    uint32_t cap = 16;
    while (cap < g_count * 2) cap <<= 1;
    g_slots = (uint32_t *)calloc(cap, sizeof(uint32_t));
    if (!g_slots) return 0;
    g_mask = cap - 1;
    for (uint32_t i = 0; i < g_count; i++) {
        uint32_t s = g_items[i].hash & g_mask;
        while (g_slots[s]) s = (s + 1) & g_mask;
        g_slots[s] = i + 1;
    }
    logf_("loaded %s: %u entries in %llums", path, g_count, (unsigned long long)(now_ms() - t0));
    return g_count > 0;
}

static Entry *table_find(const char *key) {
    if (!g_slots || !key || !key[0]) return NULL;
    uint32_t len = (uint32_t)strlen(key);
    uint32_t h = fnv1a_bytes(key, len), s = h & g_mask;
    while (g_slots[s]) {
        Entry *e = &g_items[g_slots[s] - 1];
        if (e->hash == h && e->key_len == len && memcmp(e->key, key, len) == 0) return e;
        s = (s + 1) & g_mask;
    }
    return NULL;
}

/* ------------------------------------------------------------------ Mono helpers */
typedef MonoObject *(*FnMonoInvoke)(MonoMethod *, void *, void **, MonoObject **);
typedef MonoObject *(*FnMonoInvokeArr)(MonoMethod *, void *, MonoArray *, MonoObject **);

static FnMonoInvoke o_invoke;
static FnMonoInvokeArr o_invoke_arr;
static __thread int t_in_tvi;
static MonoDomain *g_dom;

static MonoObject *call_m(MonoMethod *m, void *obj, void **params, MonoObject **exc_out) {
    if (!m) return NULL;
    MonoObject *exc = NULL;
    FnMonoInvoke fn = o_invoke ? o_invoke : mono_runtime_invoke;
    if (!fn) return NULL;
    t_in_tvi++;
    MonoObject *r = fn(m, obj, params, &exc);
    t_in_tvi--;
    if (exc_out) *exc_out = exc;
    return exc ? NULL : r;
}

static MonoMethod *find_method_walk(MonoClass *k, const char *name, int argc) {
    for (MonoClass *c = k; c; c = mono_class_get_parent(c)) {
        MonoMethod *m = mono_class_get_method_from_name(c, name, argc);
        if (m) return m;
    }
    return NULL;
}

static MonoMethod *find_method_sig(MonoClass *k, const char *name, int argc, const char *p0_sub, const char *p1_sub) {
    for (MonoClass *c = k; c; c = mono_class_get_parent(c)) {
        void *it = NULL;
        MonoMethod *m;
        while ((m = mono_class_get_methods(c, &it)) != NULL) {
            const char *mn = mono_method_get_name(m);
            if (!mn || strcmp(mn, name) != 0) continue;
            MonoMethodSignature *sig = mono_method_signature(m);
            if (!sig || (int)mono_signature_get_param_count(sig) != argc) continue;
            void *pit = NULL;
            MonoType *pt0 = argc > 0 ? mono_signature_get_params(sig, &pit) : NULL;
            MonoType *pt1 = argc > 1 ? mono_signature_get_params(sig, &pit) : NULL;
            int ok = 1;
            if (p0_sub) {
                char *t0 = pt0 ? mono_type_get_name(pt0) : NULL;
                if (!t0 || !strstr(t0, p0_sub)) ok = 0;
                if (t0) mono_free(t0);
            }
            if (ok && p1_sub) {
                char *t1 = pt1 ? mono_type_get_name(pt1) : NULL;
                if (!t1 || !strstr(t1, p1_sub)) ok = 0;
                if (t1) mono_free(t1);
            }
            if (ok) return m;
        }
    }
    return NULL;
}

static MonoClassField *find_field_walk(MonoClass *k, const char *name) {
    for (MonoClass *c = k; c; c = mono_class_get_parent(c)) {
        MonoClassField *f = mono_class_get_field_from_name(c, name);
        if (f) return f;
    }
    return NULL;
}

static int resolve_mono_api(void) {
    if (!g_mono_handle) return 0;
#define TVI_LOAD(ret, name, args) \
    if (!name) name = (ret (*) args)dlsym(g_mono_handle, #name); \
    if (!name) return 0;
    TVI_MONO_FN_LIST(TVI_LOAD)
#undef TVI_LOAD
    return 1;
}

static void str_to_utf8(MonoString *ms, char *buf, size_t cap) {
    if (!buf || cap == 0) return;
    buf[0] = '\0';
    if (!ms) return;
    char *u = mono_string_to_utf8(ms);
    if (!u) return;
    snprintf(buf, cap, "%s", u);
    mono_free(u);
}

/* ------------------------------------------------------------------ Cached Mono refs */
static MonoImage *img_cs, *img_core, *img_tmp, *img_ui, *img_tr, *img_mscorlib;
static MonoClass *c_loc, *c_loc_lang, *c_entries, *c_lang_set, *c_lsm, *c_tbtn, *c_tgrp;
static MonoClass *c_font, *c_tmp_fa, *c_tmp_text, *c_ui_text, *c_obj, *c_go, *c_comp;
static MonoClass *c_so, *c_pp, *c_ue_base, *c_pcg;
static MonoClass *c_gum, *c_mainstreet, *c_levelscript, *c_lfl, *c_tl;

static MonoClassField *f_loc_cur;
static MonoClassField *f_ll_set, *f_ll_font_ovr, *f_ll_dys_font, *f_ll_parent, *f_ll_entries, *f_ll_name;
static MonoClassField *f_ls_map;
static MonoClassField *f_lsm_grp, *f_lsm_btns;
static MonoClassField *f_tb_text, *f_tb_sel, *f_tb_obs, *f_tb_obns;
static MonoClassField *f_ue_pc;
static MonoClassField *f_ta_material;

static MonoMethod *m_loc_setlang, *m_loc_getstr1;
static MonoMethod *m_ls_awake, *m_lsm_awake;
static MonoMethod *m_lfl_awake, *m_tl_start, *m_gum_upd, *m_ms_upd, *m_lv_upd;
static MonoMethod *m_so_create, *m_obj_find_all, *m_obj_find_one, *m_obj_find_one2, *m_obj_inst2;
static MonoMethod *m_obj_set_name, *m_obj_get_name, *m_obj_set_hideflags, *m_obj_get_inst_id;
static MonoMethod *m_go_active_hier, *m_comp_get_go, *m_comp_get_tr, *m_comp_gcic;
static MonoMethod *m_font_ctor1, *m_ui_text_get_font, *m_ui_text_set_font;
static MonoMethod *m_fa_create8, *m_fa_tryadd2, *m_tmp_get_font, *m_tmp_set_font, *m_tmp_get_mat, *m_tmp_set_mat;
static MonoMethod *m_tmp_get_text, *m_tmp_set_text, *m_entries_ctor;
static MonoMethod *m_pp_get_int, *m_pp_set_int, *m_pp_save, *m_tb_upd_img, *m_tgrp_add, *m_tgrp_set_act;
static MonoMethod *m_ue_rem_all, *m_pcg_clear;

static MonoObject *t_ll, *t_ls, *t_lsm, *t_tmp_text, *t_ui_text, *t_btn;
static int g_selftest_done;

typedef struct {
    MonoClass *klass;
    MonoMethod *m_set;
    MonoMethod *m_get;
    MonoMethod *m_count;
} DictMethods;
static DictMethods g_dict_cache[8];
static int g_dict_cache_n;

static DictMethods *get_dict_methods(MonoObject *dict) {
    if (!dict) return NULL;
    MonoClass *k = mono_object_get_class(dict);
    for (int i = 0; i < g_dict_cache_n; i++) {
        if (g_dict_cache[i].klass == k) return &g_dict_cache[i];
    }
    if (g_dict_cache_n >= 8) return NULL;
    DictMethods *dm = &g_dict_cache[g_dict_cache_n++];
    dm->klass   = k;
    dm->m_set   = find_method_walk(k, "set_Item", 2);
    dm->m_get   = find_method_walk(k, "get_Item", 1);
    dm->m_count = find_method_walk(k, "get_Count", 0);
    return dm;
}

static int dict_set(MonoObject *dict, MonoString *k, MonoObject *v) {
    DictMethods *dm = get_dict_methods(dict);
    if (!dm || !dm->m_set) return 0;
    MonoObject *exc = NULL;
    call_m(dm->m_set, dict, (void *[2]){ k, v }, &exc);
    return exc == NULL;
}

static MonoObject *dict_get(MonoObject *dict, MonoString *k) {
    DictMethods *dm = get_dict_methods(dict);
    if (!dm || !dm->m_get) return NULL;
    MonoObject *exc = NULL;
    return call_m(dm->m_get, dict, (void *[1]){ k }, &exc);
}

static int dict_count(MonoObject *dict) {
    DictMethods *dm = get_dict_methods(dict);
    if (!dm || !dm->m_count) return 0;
    MonoObject *exc = NULL;
    MonoObject *r = call_m(dm->m_count, dict, NULL, &exc);
    return r ? *(int32_t *)mono_object_unbox(r) : 0;
}

static MonoObject *type_obj(MonoClass *c) {
    if (!c) return NULL;
    MonoObject *t = mono_type_get_object(g_dom, mono_class_get_type(c));
    if (t) mono_gchandle_new(t, 1);
    return t;
}

static int resolve_game_refs(void) {
    if (m_loc_setlang) return 1;
    g_dom = mono_get_root_domain();
    if (!g_dom) return 0;

    MonoAssembly *a_cs   = mono_domain_assembly_open(g_dom, "Assembly-CSharp");
    MonoAssembly *a_core = mono_domain_assembly_open(g_dom, "UnityEngine.CoreModule");
    MonoAssembly *a_tmp  = mono_domain_assembly_open(g_dom, "Unity.TextMeshPro");
    MonoAssembly *a_ui   = mono_domain_assembly_open(g_dom, "UnityEngine.UI");
    MonoAssembly *a_tr   = mono_domain_assembly_open(g_dom, "UnityEngine.TextRenderingModule");
    MonoAssembly *a_msc  = mono_domain_assembly_open(g_dom, "mscorlib");
    if (!a_cs || !a_core || !a_tmp || !a_ui || !a_tr || !a_msc) return 0;

    img_cs       = mono_assembly_get_image(a_cs);
    img_core     = mono_assembly_get_image(a_core);
    img_tmp      = mono_assembly_get_image(a_tmp);
    img_ui       = mono_assembly_get_image(a_ui);
    img_tr       = mono_assembly_get_image(a_tr);
    img_mscorlib = mono_assembly_get_image(a_msc);
    if (!img_cs || !img_core || !img_tmp || !img_ui || !img_tr || !img_mscorlib) return 0;

    c_loc        = mono_class_from_name(img_cs, "", "Localization");
    c_loc_lang   = mono_class_from_name(img_cs, "", "LocalizationLanguage");
    c_entries    = mono_class_from_name(img_cs, "", "LocalizationLanguage/Entries");
    if (!c_entries) {
        /* Fallback scan nested class Entries on LocalizationLanguage */
        c_entries = mono_class_from_name(img_cs, "", "Entries");
    }
    c_lang_set   = mono_class_from_name(img_cs, "", "LanguageSettings");
    c_lsm        = mono_class_from_name(img_cs, "", "LanguageSettingsMenu");
    c_tbtn       = mono_class_from_name(img_cs, "", "ToggleButton");
    c_tgrp       = mono_class_from_name(img_cs, "", "ToggleButtonGroup");
    c_gum        = mono_class_from_name(img_cs, "", "GameUpdateManager");
    c_mainstreet = mono_class_from_name(img_cs, "", "MainStreet");
    c_levelscript= mono_class_from_name(img_cs, "", "LevelScript");
    c_lfl        = mono_class_from_name(img_cs, "", "LocalizedFontLoader");
    c_tl         = mono_class_from_name(img_cs, "", "TextLocalizer");

    c_obj        = mono_class_from_name(img_core, "UnityEngine", "Object");
    c_go         = mono_class_from_name(img_core, "UnityEngine", "GameObject");
    c_comp       = mono_class_from_name(img_core, "UnityEngine", "Component");
    c_so         = mono_class_from_name(img_core, "UnityEngine", "ScriptableObject");
    c_pp         = mono_class_from_name(img_core, "UnityEngine", "PlayerPrefs");
    c_ue_base    = mono_class_from_name(img_core, "UnityEngine.Events", "UnityEventBase");
    c_pcg        = mono_class_from_name(img_core, "UnityEngine.Events", "PersistentCallGroup");

    c_font       = mono_class_from_name(img_tr, "UnityEngine", "Font");
    c_ui_text    = mono_class_from_name(img_ui, "UnityEngine.UI", "Text");
    c_tmp_fa     = mono_class_from_name(img_tmp, "TMPro", "TMP_FontAsset");
    c_tmp_text   = mono_class_from_name(img_tmp, "TMPro", "TMP_Text");

    if (!c_loc || !c_loc_lang || !c_lang_set || !c_lsm || !c_tbtn || !c_tgrp ||
        !c_obj || !c_so || !c_font || !c_tmp_fa || !c_tmp_text || !c_ui_text) {
        return 0;
    }

    f_loc_cur     = find_field_walk(c_loc, "CurrentLanguage");
    m_loc_setlang = find_method_walk(c_loc, "SetLanguage", 1);
    m_loc_getstr1 = find_method_sig(c_loc, "GetString", 1, "String", NULL);

    f_ll_set      = find_field_walk(c_loc_lang, "LanguageSet");
    f_ll_font_ovr = find_field_walk(c_loc_lang, "fontOverride");
    f_ll_dys_font = find_field_walk(c_loc_lang, "dyslexicFriendlyFont");
    f_ll_parent   = find_field_walk(c_loc_lang, "parentLanguage");
    f_ll_entries  = find_field_walk(c_loc_lang, "entries");
    f_ll_name     = find_field_walk(c_loc_lang, "languageName");

    f_ls_map      = find_field_walk(c_lang_set, "localizationMap");
    m_ls_awake    = find_method_walk(c_lang_set, "Awake", 0);

    f_lsm_grp     = find_field_walk(c_lsm, "toggleButtonGroup");
    f_lsm_btns    = find_field_walk(c_lsm, "buttons");
    m_lsm_awake   = find_method_walk(c_lsm, "Awake", 0);

    f_tb_text     = find_field_walk(c_tbtn, "text");
    f_tb_sel      = find_field_walk(c_tbtn, "_isSelected");
    f_tb_obs      = find_field_walk(c_tbtn, "OnBecomeSelected");
    f_tb_obns     = find_field_walk(c_tbtn, "OnBecomeNotSelected");
    m_tb_upd_img  = find_method_walk(c_tbtn, "UpdateImages", 0);

    m_tgrp_add    = find_method_walk(c_tgrp, "AddButton", 1);
    m_tgrp_set_act= find_method_walk(c_tgrp, "SetActiveButton", 1);

    m_lfl_awake   = c_lfl ? find_method_walk(c_lfl, "Awake", 0) : NULL;
    m_tl_start    = c_tl  ? find_method_walk(c_tl, "Start", 0) : NULL;
    m_gum_upd     = c_gum ? find_method_walk(c_gum, "Update", 0) : NULL;
    m_ms_upd      = c_mainstreet ? find_method_walk(c_mainstreet, "Update", 0) : NULL;
    m_lv_upd      = c_levelscript ? find_method_walk(c_levelscript, "Update", 0) : NULL;

    m_so_create   = find_method_sig(c_so, "CreateInstance", 1, "System.Type", NULL);
    m_obj_find_all= find_method_sig(c_obj, "FindObjectsOfTypeAll", 1, "System.Type", NULL);
    m_obj_find_one= find_method_sig(c_obj, "FindObjectOfType", 1, "System.Type", NULL);
    m_obj_find_one2= find_method_sig(c_obj, "FindObjectOfType", 2, "System.Type", "Boolean");
    m_obj_inst2   = find_method_sig(c_obj, "Instantiate", 2, "UnityEngine.Object", "Transform");
    m_obj_set_name= find_method_walk(c_obj, "set_name", 1);
    m_obj_get_name= find_method_walk(c_obj, "get_name", 0);
    m_obj_set_hideflags = find_method_walk(c_obj, "set_hideFlags", 1);
    m_obj_get_inst_id   = find_method_walk(c_obj, "GetInstanceID", 0);

    m_go_active_hier = find_method_walk(c_go, "get_activeInHierarchy", 0);
    m_comp_get_go = find_method_walk(c_comp, "get_gameObject", 0);
    m_comp_get_tr = find_method_walk(c_comp, "get_transform", 0);
    m_comp_gcic   = find_method_sig(c_comp, "GetComponentInChildren", 2, "System.Type", "Boolean");

    m_font_ctor1  = find_method_sig(c_font, ".ctor", 1, "System.String", NULL);
    m_ui_text_get_font = find_method_walk(c_ui_text, "get_font", 0);
    m_ui_text_set_font = find_method_walk(c_ui_text, "set_font", 1);

    m_fa_create8  = find_method_walk(c_tmp_fa, "CreateFontAsset", 8);
    m_fa_tryadd2  = find_method_sig(c_tmp_fa, "TryAddCharacters", 2, "System.String", "Boolean");
    f_ta_material = find_field_walk(c_tmp_fa, "material");

    m_tmp_get_font= find_method_walk(c_tmp_text, "get_font", 0);
    m_tmp_set_font= find_method_walk(c_tmp_text, "set_font", 1);
    m_tmp_get_mat = find_method_walk(c_tmp_text, "get_fontSharedMaterial", 0);
    m_tmp_set_mat = find_method_walk(c_tmp_text, "set_fontSharedMaterial", 1);
    m_tmp_get_text= find_method_walk(c_tmp_text, "get_text", 0);
    m_tmp_set_text= find_method_walk(c_tmp_text, "set_text", 1);

    m_pp_get_int  = find_method_sig(c_pp, "GetInt", 2, "String", "Int32");
    m_pp_set_int  = find_method_sig(c_pp, "SetInt", 2, "String", "Int32");
    m_pp_save     = find_method_walk(c_pp, "Save", 0);

    if (c_ue_base) {
        f_ue_pc     = find_field_walk(c_ue_base, "m_PersistentCalls");
        m_ue_rem_all= find_method_walk(c_ue_base, "RemoveAllListeners", 0);
    }
    if (c_pcg) m_pcg_clear = find_method_walk(c_pcg, "Clear", 0);

    t_ll       = type_obj(c_loc_lang);
    t_ls       = type_obj(c_lang_set);
    t_lsm      = type_obj(c_lsm);
    t_tmp_text = type_obj(c_tmp_text);
    t_ui_text  = type_obj(c_ui_text);
    t_btn      = type_obj(c_tbtn);

    if (c_entries) m_entries_ctor = find_method_walk(c_entries, ".ctor", 0);

    logf_("mono refs ok (entries=%p create8=%p tryadd=%p setlang=%p lsm=%p)",
          (void *)c_entries, (void *)m_fa_create8, (void *)m_fa_tryadd2,
          (void *)m_loc_setlang, (void *)t_lsm);
    return m_loc_setlang && m_so_create && m_fa_create8 && m_font_ctor1;
}

/* ------------------------------------------------------------------ Fonts & LocalizationLanguage assets */
static MonoObject *g_font_reg, *g_font_bold;
static MonoObject *g_sdf_reg, *g_sdf_bold, *g_mat_reg, *g_mat_bold;
static MonoObject *g_vi_lang, *g_en_lang;
static int g_assets_built;
static int g_vi_active;
static uint32_t g_last_ls_id, g_last_lsm_id, g_vi_btn_id;
static MonoObject *g_vi_btn_obj, *g_vi_btn_txt;
static int g_prev_lsm_open, g_prev_btn_sel;

static const char *PREWARM_UTF8 =
    " !\"#$%&'()*+,-./0123456789:;<=>?@"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`"
    "abcdefghijklmnopqrstuvwxyz{|}~"
    "\xC3\x80\xC3\x81\xC3\x82\xC3\x83\xC3\x88\xC3\x89\xC3\x8A\xC3\x8C\xC3\x8D\xC3\x92\xC3\x93\xC3\x94\xC3\x95\xC3\x99\xC3\x9A\xC3\x9D"
    "\xC3\xA0\xC3\xA1\xC3\xA2\xC3\xA3\xC3\xA8\xC3\xA9\xC3\xAA\xC3\xAC\xC3\xAD\xC3\xB2\xC3\xB3\xC3\xB4\xC3\xB5\xC3\xB9\xC3\xBA\xC3\xBD"
    "\xC4\x82\xC4\x83\xC4\x90\xC4\x91\xC4\xA8\xC4\xA9\xC5\xA8\xC5\xA9\xC6\xA0\xC6\xA1\xC6\xAF\xC6\xB0"
    "\xE1\xBA\xA0\xE1\xBA\xA1\xE1\xBA\xA2\xE1\xBA\xA3\xE1\xBA\xA4\xE1\xBA\xA5\xE1\xBA\xA6\xE1\xBA\xA7\xE1\xBA\xA8\xE1\xBA\xA9\xE1\xBA\xAA\xE1\xBA\xAB\xE1\xBA\xAC\xE1\xBA\xAD\xE1\xBA\xAE\xE1\xBA\xAF\xE1\xBA\xB0\xE1\xBA\xB1\xE1\xBA\xB2\xE1\xBA\xB3\xE1\xBA\xB4\xE1\xBA\xB5\xE1\xBA\xB6\xE1\xBA\xB7"
    "\xE1\xBA\xB8\xE1\xBA\xB9\xE1\xBA\xBA\xE1\xBA\xBB\xE1\xBA\xBC\xE1\xBA\xBD\xE1\xBA\xBE\xE1\xBA\xBF\xE1\xBB\x80\xE1\xBB\x81\xE1\xBB\x82\xE1\xBB\x83\xE1\xBB\x84\xE1\xBB\x85\xE1\xBB\x86\xE1\xBB\x87"
    "\xE1\xBB\x88\xE1\xBB\x89\xE1\xBB\x8A\xE1\xBB\x8B\xE1\xBB\x8C\xE1\xBB\x8D\xE1\xBB\x8E\xE1\xBB\x8F\xE1\xBB\x90\xE1\xBB\x91\xE1\xBB\x92\xE1\xBB\x93\xE1\xBB\x94\xE1\xBB\x95\xE1\xBB\x96\xE1\xBB\x97\xE1\xBB\x98\xE1\xBB\x99\xE1\xBB\x9A\xE1\xBB\x9B\xE1\xBB\x9C\xE1\xBB\x9D\xE1\xBB\x9E\xE1\xBB\x9F\xE1\xBB\xA0\xE1\xBB\xA1\xE1\xBB\xA2\xE1\xBB\xA3"
    "\xE1\xBB\xA4\xE1\xBB\xA5\xE1\xBB\xA6\xE1\xBB\xA7\xE1\xBB\xA8\xE1\xBB\xA9\xE1\xBB\xAA\xE1\xBB\xAB\xE1\xBB\xAC\xE1\xBB\xAD\xE1\xBB\xAE\xE1\xBB\xAF\xE1\xBB\xB0\xE1\xBB\xB1\xE1\xBB\xB2\xE1\xBB\xB3\xE1\xBB\xB4\xE1\xBB\xB5\xE1\xBB\xB6\xE1\xBB\xB7\xE1\xBB\xB8\xE1\xBB\xB9"
    "\xE2\x80\x98\xE2\x80\x99\xE2\x80\x9C\xE2\x80\x9D\xE2\x80\x93\xE2\x80\x94\xE2\x80\xA6\xE2\x80\xA2";

static int32_t get_inst_id(MonoObject *obj) {
    if (!obj || !m_obj_get_inst_id) return 0;
    MonoObject *r = call_m(m_obj_get_inst_id, obj, NULL, NULL);
    return r ? *(int32_t *)mono_object_unbox(r) : 0;
}

static void protect_obj(MonoObject *obj, const char *name) {
    if (!obj) return;
    mono_gchandle_new(obj, 1);
    if (name && m_obj_set_name) {
        MonoString *ms = mono_string_new(g_dom, name);
        void *a[1] = { ms };
        call_m(m_obj_set_name, obj, a, NULL);
    }
    if (m_obj_set_hideflags) {
        int32_t hf = 61; /* HideAndDontSave */
        void *a[1] = { &hf };
        call_m(m_obj_set_hideflags, obj, a, NULL);
    }
}

static MonoObject *create_tmp_sdf(const char *ttf_path, const char *obj_name, MonoObject **out_font, MonoObject **out_mat) {
    MonoObject *font = mono_object_new(g_dom, c_font);
    if (!font) return NULL;
    MonoString *sp = mono_string_new(g_dom, ttf_path);
    void *ca[1] = { sp };
    MonoObject *exc = NULL;
    call_m(m_font_ctor1, font, ca, &exc);
    if (exc) return NULL;
    protect_obj(font, obj_name);
    *out_font = font;

    int32_t pt = 56, pad = 6, rmode = 4165 /* SDFAA */, aw = 2048, ah = 2048, pop = 1 /* Dynamic */;
    uint8_t multi = 1;
    void *args[8] = { font, &pt, &pad, &rmode, &aw, &ah, &pop, &multi };
    MonoObject *sdf = call_m(m_fa_create8, NULL, args, &exc);
    if (!sdf || exc) return NULL;
    protect_obj(sdf, obj_name);

    if (m_fa_tryadd2) {
        MonoString *pw = mono_string_new(g_dom, PREWARM_UTF8);
        uint8_t inc = 1;
        void *ta[2] = { pw, &inc };
        call_m(m_fa_tryadd2, sdf, ta, NULL);
    }
    if (f_ta_material) {
        MonoObject *mat = NULL;
        mono_field_get_value(sdf, f_ta_material, &mat);
        if (mat) {
            protect_obj(mat, NULL);
            *out_mat = mat;
        }
    }
    return sdf;
}

static void find_english_language(void) {
    if (g_en_lang) return;
    if (f_loc_cur) {
        MonoVTable *vt = mono_class_vtable(g_dom, c_loc);
        MonoObject *cur = NULL;
        if (vt) mono_field_static_get_value(vt, f_loc_cur, &cur);
        if (cur && m_obj_get_name) {
            char nm[128];
            str_to_utf8((MonoString *)call_m(m_obj_get_name, cur, NULL, NULL), nm, sizeof nm);
            if (strcmp(nm, "English") == 0) {
                g_en_lang = cur;
                mono_gchandle_new(g_en_lang, 1);
                return;
            }
        }
    }
    if (m_obj_find_all && t_ll) {
        void *a[1] = { t_ll };
        MonoArray *arr = (MonoArray *)call_m(m_obj_find_all, NULL, a, NULL);
        if (arr) {
            uintptr_t n = mono_array_length(arr);
            for (uintptr_t i = 0; i < n; i++) {
                MonoObject *o = *(MonoObject **)mono_array_addr_with_size(arr, sizeof(void *), i);
                if (!o || !m_obj_get_name) continue;
                char nm[128];
                str_to_utf8((MonoString *)call_m(m_obj_get_name, o, NULL, NULL), nm, sizeof nm);
                if (strcmp(nm, "English") == 0) {
                    g_en_lang = o;
                    mono_gchandle_new(g_en_lang, 1);
                    return;
                }
            }
        }
    }
}

static int ensure_vi_assets(void) {
    if (g_assets_built) return 1;
    if (!resolve_game_refs()) return 0;

    find_english_language();

    char reg_ttf[PATH_MAX], bold_ttf[PATH_MAX];
    snprintf(reg_ttf, sizeof reg_ttf, "%s/fonts/Spectral-Regular.ttf", g_datadir);
    snprintf(bold_ttf, sizeof bold_ttf, "%s/fonts/Spectral-Bold.ttf", g_datadir);

    g_sdf_reg  = create_tmp_sdf(reg_ttf,  "Spectral-Regular-VI SDF", &g_font_reg,  &g_mat_reg);
    g_sdf_bold = create_tmp_sdf(bold_ttf, "Spectral-Bold-VI SDF",    &g_font_bold, &g_mat_bold);
    if (!g_sdf_reg || !g_sdf_bold) {
        logf_("failed to create Spectral SDF fonts (reg=%p bold=%p)", (void *)g_sdf_reg, (void *)g_sdf_bold);
        return 0;
    }

    void *ca[1] = { t_ll };
    g_vi_lang = call_m(m_so_create, NULL, ca, NULL);
    if (!g_vi_lang) { logf_("ScriptableObject.CreateInstance(LocalizationLanguage) failed"); return 0; }
    protect_obj(g_vi_lang, "Vietnamese");

    int32_t lset = 0; /* Western */
    if (f_ll_set) mono_field_set_value(g_vi_lang, f_ll_set, &lset);
    if (f_ll_font_ovr) mono_field_set_value(g_vi_lang, f_ll_font_ovr, g_sdf_reg);
    void *nullp = NULL;
    if (f_ll_dys_font) mono_field_set_value(g_vi_lang, f_ll_dys_font, nullp);
    if (f_ll_parent && g_en_lang) mono_field_set_value(g_vi_lang, f_ll_parent, g_en_lang);
    if (f_ll_name) {
        MonoString *ln = mono_string_new(g_dom, "vietnamese");
        mono_field_set_value(g_vi_lang, f_ll_name, ln);
    }

    /* Create and populate Entries dictionary (skipping __HARDCODED_* pseudo keys) */
    MonoObject *en_entries = NULL;
    if (g_en_lang && f_ll_entries) mono_field_get_value(g_en_lang, f_ll_entries, &en_entries);
    if (!c_entries && en_entries) c_entries = mono_object_get_class(en_entries);

    if (c_entries && f_ll_entries) {
        MonoObject *vi_dict = mono_object_new(g_dom, c_entries);
        if (vi_dict) {
            if (!m_entries_ctor) m_entries_ctor = find_method_walk(mono_object_get_class(vi_dict), ".ctor", 0);
            if (m_entries_ctor) call_m(m_entries_ctor, vi_dict, NULL, NULL);
            DictMethods *dm = get_dict_methods(vi_dict);
            if (dm && dm->m_set) {
                uint32_t added = 0;
                for (uint32_t i = 0; i < g_count; i++) {
                    if (strncmp(g_items[i].key, "__HARDCODED_", 12) == 0) continue;
                    MonoString *ks = mono_string_new(g_dom, g_items[i].key);
                    MonoString *vs = mono_string_new_utf16(g_dom, g_items[i].vi_u16, (int32_t)g_items[i].vi_u16_len);
                    call_m(dm->m_set, vi_dict, (void *[2]){ ks, vs }, NULL);
                    added++;
                }
                mono_field_set_value(g_vi_lang, f_ll_entries, vi_dict);
                logf_("built Spectral VI SDF (reg=%p bold=%p) + LocalizationLanguage 'Vietnamese' (%u keys)",
                      (void *)g_sdf_reg, (void *)g_sdf_bold, added);
            }
        }
    }
    g_assets_built = 1;
    return 1;
}

/* ------------------------------------------------------------------ Font & Hardcoded UI Swap Cache */
typedef struct {
    int32_t inst_id;
    MonoObject *orig_font;
    MonoObject *orig_mat;
    uint32_t font_handle;
    uint32_t mat_handle;
    int8_t is_display; /* 0 = body, 1 = display, -1 = skip CJK/Cyrillic */
} TmpCacheSlot;

typedef struct {
    int32_t inst_id;
    MonoObject *orig_font;
    uint32_t font_handle;
    int8_t swap_to_spectral;
} UiTextCacheSlot;

static TmpCacheSlot g_tmp_cache[4096];
static int g_tmp_cache_n;
static UiTextCacheSlot g_ui_cache[256];
static int g_ui_cache_n;
static long g_swaps, g_restores, g_hardcoded_fixes;

static TmpCacheSlot *find_tmp_cache(int32_t id) {
    for (int i = 0; i < g_tmp_cache_n; i++) if (g_tmp_cache[i].inst_id == id) return &g_tmp_cache[i];
    return NULL;
}

static int classify_tmp_font(const char *nm) {
    if (!nm || !nm[0]) return 0;
    if (strstr(nm, "Spectral")) return 0; /* already ours */
    if (strstr(nm, "SourceHan") || strstr(nm, "NotoSans") || strstr(nm, "Ubuntu")) return -1; /* keep CJK/Cyrillic button labels intact */
    if (strstr(nm, "Rio Oro") || strstr(nm, "barbaro") || strstr(nm, "rancho")) return 1; /* Western display */
    return 0; /* duality, LiberationSans, JetBrainsMono, Capriola, OpenDyslexic3 -> Spectral-Regular */
}

static void sync_all_fonts_and_hardcoded(void) {
    if (!g_assets_built || !t_tmp_text || !m_obj_find_all) return;
    int32_t vi_btn_txt_id = g_vi_btn_txt ? get_inst_id(g_vi_btn_txt) : 0;

    void *args[1] = { t_tmp_text };
    MonoArray *arr = (MonoArray *)call_m(m_obj_find_all, NULL, args, NULL);
    if (arr) {
        uintptr_t n = mono_array_length(arr);
        for (uintptr_t i = 0; i < n; i++) {
            MonoObject *tt = *(MonoObject **)mono_array_addr_with_size(arr, sizeof(void *), i);
            if (!tt) continue;
            int32_t id = get_inst_id(tt);
            if (id == 0 || id == vi_btn_txt_id) continue;

            MonoObject *cur_f = call_m(m_tmp_get_font, tt, NULL, NULL);
            if (!cur_f) continue;

            TmpCacheSlot *slot = find_tmp_cache(id);
            if (!slot) {
                char fnm[128] = "";
                if (m_obj_get_name) str_to_utf8((MonoString *)call_m(m_obj_get_name, cur_f, NULL, NULL), fnm, sizeof fnm);
                int8_t cls = (int8_t)classify_tmp_font(fnm);
                if (g_tmp_cache_n < 4096) {
                    slot = &g_tmp_cache[g_tmp_cache_n++];
                    slot->inst_id = id;
                    slot->is_display = cls;
                    slot->orig_font = cur_f;
                    slot->orig_mat  = m_tmp_get_mat ? call_m(m_tmp_get_mat, tt, NULL, NULL) : NULL;
                    slot->font_handle = mono_gchandle_new(cur_f, 0);
                    slot->mat_handle  = slot->orig_mat ? mono_gchandle_new(slot->orig_mat, 0) : 0;
                }
            }
            if (!slot || slot->is_display < 0) continue;

            if (g_vi_active) {
                MonoObject *want_f = slot->is_display ? g_sdf_bold : g_sdf_reg;
                MonoObject *want_m = slot->is_display ? g_mat_bold : g_mat_reg;
                if (cur_f != want_f) {
                    void *fa[1] = { want_f };
                    call_m(m_tmp_set_font, tt, fa, NULL);
                    if (want_m && m_tmp_set_mat) {
                        void *ma[1] = { want_m };
                        call_m(m_tmp_set_mat, tt, ma, NULL);
                    }
                    g_swaps++;
                }
                /* Hardcoded UI check: QA & Game design / DepthReached */
                if (m_tmp_get_text && m_tmp_set_text) {
                    MonoString *ms = (MonoString *)call_m(m_tmp_get_text, tt, NULL, NULL);
                    if (ms) {
                        char tb[256];
                        str_to_utf8(ms, tb, sizeof tb);
                        if (strcmp(tb, "QA & Game design") == 0) {
                            Entry *e = table_find("__HARDCODED_CREDITS_QA__");
                            if (e) {
                                void *sa[1] = { mono_string_new_utf16(g_dom, e->vi_u16, (int32_t)e->vi_u16_len) };
                                call_m(m_tmp_set_text, tt, sa, NULL);
                                g_hardcoded_fixes++;
                            }
                        } else if (strncmp(tb, "Checkpoint at every ", 20) == 0 && strstr(tb, "Depth goal: ")) {
                            char *m1 = tb + 20;
                            char *dg = strstr(tb, "Depth goal: -");
                            if (dg) {
                                int d1 = atoi(m1), d2 = atoi(dg + 13);
                                Entry *e1 = table_find("__HARDCODED_DEPTH_CHECKPOINT__");
                                Entry *e2 = table_find("__HARDCODED_DEPTH_GOAL__");
                                if (e1 && e2) {
                                    char fmt[256], out[256];
                                    /* Replace {0} cleanly in UTF-8 copies */
                                    const char *p1 = strstr(e1->vi_utf8, "{0}");
                                    const char *p2 = strstr(e2->vi_utf8, "{0}");
                                    if (p1 && p2) {
                                        size_t pre1 = (size_t)(p1 - e1->vi_utf8);
                                        size_t pre2 = (size_t)(p2 - e2->vi_utf8);
                                        snprintf(fmt, sizeof fmt, "%.*s%d%s%.*s%d%s",
                                                 (int)pre1, e1->vi_utf8, d1, p1 + 3,
                                                 (int)pre2, e2->vi_utf8, d2, p2 + 3);
                                        (void)out;
                                        void *sa[1] = { mono_string_new(g_dom, fmt) };
                                        call_m(m_tmp_set_text, tt, sa, NULL);
                                        g_hardcoded_fixes++;
                                    }
                                }
                            }
                        }
                    }
                }
            } else if (slot->orig_font && cur_f != slot->orig_font) {
                void *fa[1] = { slot->orig_font };
                call_m(m_tmp_set_font, tt, fa, NULL);
                if (slot->orig_mat && m_tmp_set_mat) {
                    void *ma[1] = { slot->orig_mat };
                    call_m(m_tmp_set_mat, tt, ma, NULL);
                }
                g_restores++;
            }
        }
    }

    /* Also handle legacy UnityEngine.UI.Text (14 Rio Oro CursorTooltips) */
    if (t_ui_text && g_font_reg) {
        void *ua[1] = { t_ui_text };
        MonoArray *uarr = (MonoArray *)call_m(m_obj_find_all, NULL, ua, NULL);
        if (uarr) {
            uintptr_t n = mono_array_length(uarr);
            for (uintptr_t i = 0; i < n; i++) {
                MonoObject *ut = *(MonoObject **)mono_array_addr_with_size(uarr, sizeof(void *), i);
                if (!ut) continue;
                int32_t id = get_inst_id(ut);
                if (id == 0) continue;
                MonoObject *cf = call_m(m_ui_text_get_font, ut, NULL, NULL);
                if (!cf) continue;
                UiTextCacheSlot *us = NULL;
                for (int k = 0; k < g_ui_cache_n; k++) if (g_ui_cache[k].inst_id == id) { us = &g_ui_cache[k]; break; }
                if (!us && g_ui_cache_n < 256) {
                    char fnm[128] = "";
                    if (m_obj_get_name) str_to_utf8((MonoString *)call_m(m_obj_get_name, cf, NULL, NULL), fnm, sizeof fnm);
                    us = &g_ui_cache[g_ui_cache_n++];
                    us->inst_id = id;
                    us->orig_font = cf;
                    us->font_handle = mono_gchandle_new(cf, 0);
                    us->swap_to_spectral = strstr(fnm, "Rio Oro") ? 1 : 0;
                }
                if (!us || !us->swap_to_spectral) continue;
                if (g_vi_active && cf != g_font_reg) {
                    void *fa[1] = { g_font_reg };
                    call_m(m_ui_text_set_font, ut, fa, NULL);
                    g_swaps++;
                } else if (!g_vi_active && cf != us->orig_font) {
                    void *fa[1] = { us->orig_font };
                    call_m(m_ui_text_set_font, ut, fa, NULL);
                    g_restores++;
                }
            }
        }
    }
}

/* ------------------------------------------------------------------ LanguageSettings & 16th Button Sync */
static void register_in_language_settings(void) {
    if (!g_vi_lang || !t_ls || !f_ls_map) return;
    MonoObject *ls = call_m(m_obj_find_one, NULL, (void *[1]){ t_ls }, NULL);
    if (!ls) return;
    uint32_t id = (uint32_t)get_inst_id(ls);
    MonoObject *map = NULL;
    mono_field_get_value(ls, f_ls_map, &map);
    if (!map) return;

    if (id != g_last_ls_id) {
        g_last_ls_id = id;
        MonoString *vk = mono_string_new(g_dom, "vietnamese");
        dict_set(map, vk, g_vi_lang);
        logf_("registered 'vietnamese' in LanguageSettings (inst=%u)", id);
    }
}

static void save_vi_pref(int val) {
    if (!m_pp_set_int) return;
    MonoString *k = mono_string_new(g_dom, "TurmoilVI.Enabled");
    void *a[2] = { k, &val };
    call_m(m_pp_set_int, NULL, a, NULL);
    if (m_pp_save) call_m(m_pp_save, NULL, NULL, NULL);
}

static int read_vi_pref(void) {
    if (!m_pp_get_int) return 1;
    MonoString *k = mono_string_new(g_dom, "TurmoilVI.Enabled");
    int32_t def = 1; /* Default to Tiếng Việt on first launch */
    void *a[2] = { k, &def };
    MonoObject *r = call_m(m_pp_get_int, NULL, a, NULL);
    return r ? *(int32_t *)mono_object_unbox(r) : 1;
}

static void activate_vietnamese(int save_pref) {
    if (!ensure_vi_assets()) return;
    register_in_language_settings();
    g_vi_active = 1;
    if (save_pref) save_vi_pref(1);
    void *a[1] = { g_vi_lang };
    call_m(m_loc_setlang, NULL, a, NULL);
    sync_all_fonts_and_hardcoded();
    logf_("language -> Tiếng Việt");
}

static void restore_english(int save_pref) {
    find_english_language();
    g_vi_active = 0;
    if (save_pref) save_vi_pref(0);
    if (g_en_lang) {
        void *a[1] = { g_en_lang };
        call_m(m_loc_setlang, NULL, a, NULL);
    }
    sync_all_fonts_and_hardcoded();
    logf_("language -> English");
}

static void sync_language_menu_button(int *out_is_open) {
    if (out_is_open) *out_is_open = 0;
    if (!g_assets_built || !t_lsm) return;
    MonoObject *lsm = NULL;
    if (m_obj_find_one2) {
        uint8_t inc = 1;
        lsm = call_m(m_obj_find_one2, NULL, (void *[2]){ t_lsm, &inc }, NULL);
    } else if (m_obj_find_one) {
        lsm = call_m(m_obj_find_one, NULL, (void *[1]){ t_lsm }, NULL);
    }
    if (!lsm) return;

    uint32_t lsm_id = (uint32_t)get_inst_id(lsm);
    if (lsm_id != g_last_lsm_id) {
        g_last_lsm_id = lsm_id;
        g_vi_btn_obj = NULL;
        g_vi_btn_txt = NULL;
        g_vi_btn_id = 0;
        g_prev_lsm_open = 0;
        g_prev_btn_sel = 0;

        MonoObject *grp = NULL, *btns = NULL;
        if (f_lsm_grp) mono_field_get_value(lsm, f_lsm_grp, &grp);
        if (f_lsm_btns) mono_field_get_value(lsm, f_lsm_btns, &btns);
        if (grp && btns) {
            MonoString *ek = mono_string_new(g_dom, "english");
            MonoObject *ebtn = dict_get(btns, ek);
            if (ebtn && m_comp_get_tr && m_obj_inst2) {
                MonoObject *ebtn_tr = call_m(m_comp_get_tr, ebtn, NULL, NULL);
                MonoMethod *m_tr_par = ebtn_tr ? find_method_walk(mono_object_get_class(ebtn_tr), "get_parent", 0) : NULL;
                MonoObject *parent_tr = m_tr_par ? call_m(m_tr_par, ebtn_tr, NULL, NULL) : NULL;
                MonoObject *ebtn_go = call_m(m_comp_get_go, ebtn, NULL, NULL);
                MonoObject *vgo = (ebtn_go && parent_tr) ? call_m(m_obj_inst2, NULL, (void *[2]){ ebtn_go, parent_tr }, NULL) : NULL;
                if (vgo) {
                    if (m_obj_set_name) call_m(m_obj_set_name, vgo, (void *[1]){ mono_string_new(g_dom, "Vietnamese") }, NULL);
                    MonoMethod *m_gc = find_method_sig(c_go, "GetComponent", 1, "System.Type", NULL);
                    MonoObject *vbtn = (m_gc && t_btn) ? call_m(m_gc, vgo, (void *[1]){ t_btn }, NULL) : NULL;
                    if (vbtn) {
                        g_vi_btn_obj = vbtn;
                        mono_gchandle_new(g_vi_btn_obj, 1);
                        g_vi_btn_id = (uint32_t)get_inst_id(g_vi_btn_obj);

                        /* Strip cloned 'english' listener so clicking Tiếng Việt never triggers English */
                        MonoObject *obs = NULL, *obns = NULL;
                        if (f_tb_obs)  mono_field_get_value(vbtn, f_tb_obs, &obs);
                        if (f_tb_obns) mono_field_get_value(vbtn, f_tb_obns, &obns);
                        for (int idx = 0; idx < 2; idx++) {
                            MonoObject *ev = idx == 0 ? obs : obns;
                            if (!ev) continue;
                            if (m_ue_rem_all) call_m(m_ue_rem_all, ev, NULL, NULL);
                            if (f_ue_pc && m_pcg_clear) {
                                MonoObject *pcg = NULL;
                                mono_field_get_value(ev, f_ue_pc, &pcg);
                                if (pcg) call_m(m_pcg_clear, pcg, NULL, NULL);
                            }
                        }

                        /* Label button 'Tiếng Việt' with Spectral-Bold SDF */
                        MonoObject *txt = NULL;
                        if (f_tb_text) mono_field_get_value(vbtn, f_tb_text, &txt);
                        if (!txt && m_comp_gcic && t_tmp_text) {
                            uint8_t incl = 1;
                            txt = call_m(m_comp_gcic, vbtn, (void *[2]){ t_tmp_text, &incl }, NULL);
                        }
                        if (txt) {
                            g_vi_btn_txt = txt;
                            mono_gchandle_new(g_vi_btn_txt, 1);
                            static const uint16_t LAB[] = { 'T','i', 0x1EBF, 'n','g',' ','V','i', 0x1EC7, 't', 0 };
                            if (g_sdf_bold) {
                                call_m(m_tmp_set_font, txt, (void *[1]){ g_sdf_bold }, NULL);
                                if (g_mat_bold && m_tmp_set_mat) call_m(m_tmp_set_mat, txt, (void *[1]){ g_mat_bold }, NULL);
                            }
                            call_m(m_tmp_set_text, txt, (void *[1]){ mono_string_new_utf16(g_dom, LAB, 10) }, NULL);
                        }

                        /* Register into ToggleButtonGroup + LanguageSettingsMenu.buttons */
                        if (m_tgrp_add) call_m(m_tgrp_add, grp, (void *[1]){ vbtn }, NULL);
                        dict_set(btns, mono_string_new(g_dom, "vietnamese"), vbtn);

                        uint8_t sel = g_vi_active ? 1 : 0;
                        if (f_tb_sel) mono_field_set_value(vbtn, f_tb_sel, &sel);
                        if (m_tb_upd_img) call_m(m_tb_upd_img, vbtn, NULL, NULL);
                        if (sel && m_tgrp_set_act) call_m(m_tgrp_set_act, grp, (void *[1]){ vbtn }, NULL);
                        g_prev_btn_sel = sel;
                        logf_("cloned 16th 'Tiếng Việt' button into AllLanguages (btn_id=%u)", g_vi_btn_id);
                    }
                }
            }
        }
    }

    if (!g_vi_btn_obj) return;
    MonoObject *lsm_go = m_comp_get_go ? call_m(m_comp_get_go, lsm, NULL, NULL) : NULL;
    int is_open = 0;
    if (lsm_go && m_go_active_hier) {
        MonoObject *r = call_m(m_go_active_hier, lsm_go, NULL, NULL);
        if (r) is_open = (*(uint8_t *)mono_object_unbox(r)) ? 1 : 0;
    }
    if (is_open && !g_prev_lsm_open && g_vi_active) {
        MonoObject *grp = NULL;
        if (f_lsm_grp) mono_field_get_value(lsm, f_lsm_grp, &grp);
        if (grp && m_tgrp_set_act) call_m(m_tgrp_set_act, grp, (void *[1]){ g_vi_btn_obj }, NULL);
    }
    g_prev_lsm_open = is_open;
    if (out_is_open) *out_is_open = is_open;

    uint8_t cur_sel = 0;
    if (f_tb_sel) mono_field_get_value(g_vi_btn_obj, f_tb_sel, &cur_sel);
    if (cur_sel && !g_prev_btn_sel && !g_vi_active) {
        activate_vietnamese(1);
    }
    g_prev_btn_sel = cur_sel ? 1 : 0;
}

/* ------------------------------------------------------------------ Per-frame main-thread tick */
static uint64_t g_last_sweep_ms;
static int g_boot_applied;

static void run_selftest_now(int main_menu_ready) {
    if (g_selftest_done) return;
    const char *st = getenv("TURMOIL_VI_SELFTEST");
    if (!st || (st[0] != '1' && st[0] != 't' && st[0] != 'T')) return;
    /* Wait until LanguageSettingsMenu is present (MainMenuScene) unless fallback timer triggers */
    if (!main_menu_ready && !g_vi_btn_obj) return;
    g_selftest_done = 1;

    if (!ensure_vi_assets()) return;
    activate_vietnamese(0);
    int dummy_open = 0;
    sync_language_menu_button(&dummy_open);

    char s_start[128] = "", s_saloon[128] = "", s_offer[128] = "";
    if (m_loc_getstr1) {
        str_to_utf8((MonoString *)call_m(m_loc_getstr1, NULL, (void *[1]){ mono_string_new(g_dom, "start_game") }, NULL), s_start, sizeof s_start);
        str_to_utf8((MonoString *)call_m(m_loc_getstr1, NULL, (void *[1]){ mono_string_new(g_dom, "saloon") }, NULL), s_saloon, sizeof s_saloon);
        str_to_utf8((MonoString *)call_m(m_loc_getstr1, NULL, (void *[1]){ mono_string_new(g_dom, "offer_saloon_left") }, NULL), s_offer, sizeof s_offer);
    }

    long swaps_after_vi = g_swaps;
    restore_english(0);
    long restores_after_en = g_restores;
    activate_vietnamese(0);

    int btn_cnt = 0;
    MonoObject *lsm = NULL;
    if (m_obj_find_one2 && t_lsm) {
        uint8_t inc = 1;
        lsm = call_m(m_obj_find_one2, NULL, (void *[2]){ t_lsm, &inc }, NULL);
    }
    if (lsm && f_lsm_btns) {
        MonoObject *btns = NULL;
        mono_field_get_value(lsm, f_lsm_btns, &btns);
        if (btns) btn_cnt = dict_count(btns);
    }
    logf_("TVI_SELFTEST entries=%u sdf_reg=%p sdf_bold=%p vi_lang=%p btns=%d swaps=%ld restores=%ld hardcoded=%ld start='%s' saloon='%s' offer='%s'",
          g_count, (void *)g_sdf_reg, (void *)g_sdf_bold, (void *)g_vi_lang, btn_cnt,
          swaps_after_vi, restores_after_en, g_hardcoded_fixes, s_start, s_saloon, s_offer);
}

static void on_unity_main_tick(void) {
    if (!resolve_game_refs()) return;
    if (!ensure_vi_assets()) return;

    uint32_t prev_ls = g_last_ls_id;
    register_in_language_settings();

    if (!g_boot_applied) {
        g_boot_applied = 1;
        if (read_vi_pref()) {
            activate_vietnamese(0);
        }
    } else if (g_last_ls_id != prev_ls && g_vi_active) {
        /* LanguageSettings.Awake / AwakeRoutine runs on new scene load and resets to PlayerPrefs Settings.Language: re-apply Vietnamese */
        activate_vietnamese(0);
    }

    int is_lsm_open = 0;
    sync_language_menu_button(&is_lsm_open);

    /* If Localization.CurrentLanguage changed away from g_vi_lang:
     * only treat it as user leaving VI when LanguageSettingsMenu is open;
     * otherwise AwakeRoutine/LocalizationLoader reset it on scene load -> re-apply VI! */
    if (f_loc_cur) {
        MonoVTable *vt = mono_class_vtable(g_dom, c_loc);
        MonoObject *cur = NULL;
        if (vt) mono_field_static_get_value(vt, f_loc_cur, &cur);
        if (cur && cur != g_vi_lang && g_vi_active) {
            if (is_lsm_open) {
                g_vi_active = 0;
                save_vi_pref(0);
                sync_all_fonts_and_hardcoded();
                logf_("user selected non-Vietnamese language in menu; restored original fonts");
            } else {
                void *a[1] = { g_vi_lang };
                call_m(m_loc_setlang, NULL, a, NULL);
                sync_all_fonts_and_hardcoded();
            }
        } else if (cur == g_vi_lang && !g_vi_active && is_lsm_open) {
            g_vi_active = 1;
            save_vi_pref(1);
            sync_all_fonts_and_hardcoded();
        }
    }

    uint64_t now = now_ms();
    if (now - g_last_sweep_ms >= 80 || g_vi_btn_obj) {
        if (now - g_last_sweep_ms >= 80) {
            g_last_sweep_ms = now;
            sync_all_fonts_and_hardcoded();
        }
        run_selftest_now(g_vi_btn_obj != NULL);
    }
}

static MonoObject *hk_mono_runtime_invoke(MonoMethod *method, void *obj, void **params, MonoObject **exc) {
    if (t_in_tvi) return o_invoke(method, obj, params, exc);
    MonoObject *ret = o_invoke(method, obj, params, exc);
    if (!method) return ret;

    if (m_gum_upd && (method == m_gum_upd || method == m_ms_upd || method == m_lv_upd)) {
        t_in_tvi++;
        on_unity_main_tick();
        t_in_tvi--;
    } else if (method == m_ls_awake || method == m_lsm_awake || method == m_lfl_awake || method == m_tl_start) {
        t_in_tvi++;
        on_unity_main_tick();
        t_in_tvi--;
    } else if (!g_assets_built) {
        const char *mn = mono_method_get_name ? mono_method_get_name(method) : NULL;
        if (mn && (strcmp(mn, "Awake") == 0 || strcmp(mn, "Update") == 0 || strcmp(mn, "Start") == 0)) {
            t_in_tvi++;
            on_unity_main_tick();
            t_in_tvi--;
        }
    }
    return ret;
}

static MonoObject *hk_mono_runtime_invoke_array(MonoMethod *method, void *obj, MonoArray *params, MonoObject **exc) {
    if (t_in_tvi) return o_invoke_arr(method, obj, params, exc);
    return o_invoke_arr(method, obj, params, exc);
}

/* ------------------------------------------------------------------ Hotkey F10 / Cmd+Shift+V */
static void toggle_on_main(void *unused) {
    (void)unused;
    if (!g_assets_built) return;
    t_in_tvi++;
    if (g_vi_active) {
        restore_english(1);
    } else {
        activate_vietnamese(1);
    }
    int dummy = 0;
    sync_language_menu_button(&dummy);
    t_in_tvi--;
}

void tvi_on_toggle_hotkey(void) {
    dispatch_async_f(dispatch_get_main_queue(), NULL, toggle_on_main);
}

/* ------------------------------------------------------------------ Init thread */
static int dyld_has_image(const char *substr, const char *exclude) {
    uint32_t n = _dyld_image_count();
    for (uint32_t i = 0; i < n; i++) {
        const char *nm = _dyld_get_image_name(i);
        if (!nm) continue;
        if (strstr(nm, substr) && (!exclude || !strstr(nm, exclude))) return 1;
    }
    return 0;
}

static void *init_thread(void *unused) {
    (void)unused;
#if defined(__aarch64__)
    const char *arch = "arm64";
#elif defined(__x86_64__)
    const char *arch = "x86_64";
#else
    const char *arch = "unknown";
#endif
    logf_("--- Turmoil macOS Vietnamese pack v1.0.0 (%s) start pid=%d", arch, (int)getpid());
    char tsv[PATH_MAX];
    snprintf(tsv, sizeof tsv, "%s/strings_vi.tsv", g_datadir);
    if (!table_load(tsv)) {
        logf_("no translation table - pack disabled");
        return NULL;
    }

    char orig_mono[PATH_MAX], base_mono[PATH_MAX];
    snprintf(orig_mono, sizeof orig_mono, "%s/libmonobdwgc-2.0.dylib.orig", g_fwdir);
    snprintf(base_mono, sizeof base_mono, "%s/libmonobdwgc-2.0.dylib", g_fwdir);

    for (int i = 0; i < 600; i++) {
        if (dyld_has_image("libmonobdwgc-2.0.dylib.orig", NULL)) {
            g_mono_handle = dlopen(orig_mono, RTLD_NOLOAD | RTLD_LAZY);
            if (g_mono_handle) {
                logf_("trainer coexisting: attaching Mono hooks to libmonobdwgc-2.0.dylib.orig");
                break;
            }
        } else if (dyld_has_image("libmonobdwgc-2.0.dylib", ".orig") && access(orig_mono, F_OK) != 0) {
            g_mono_handle = dlopen(base_mono, RTLD_NOLOAD | RTLD_LAZY);
            if (g_mono_handle) {
                logf_("vanilla Mono: attaching Mono hooks to libmonobdwgc-2.0.dylib");
                break;
            }
        }
        usleep(10000);
    }
    if (!g_mono_handle || !resolve_mono_api()) {
        logf_("failed to resolve Mono runtime");
        return NULL;
    }

    for (int i = 0; i < 600; i++) {
        if (mono_get_root_domain()) break;
        usleep(10000);
    }
    if (!mono_get_root_domain()) {
        logf_("mono_get_root_domain never initialized");
        return NULL;
    }

    const char *err1 = NULL, *err2 = NULL;
    void *target_inv = dlsym(g_mono_handle, "mono_runtime_invoke");
    void *target_arr = dlsym(g_mono_handle, "mono_runtime_invoke_array");
    int h1 = tvi_hook_install(target_inv, (void *)hk_mono_runtime_invoke, (void **)&o_invoke, &err1);
    int h2 = tvi_hook_install(target_arr, (void *)hk_mono_runtime_invoke_array, (void **)&o_invoke_arr, &err2);
    logf_("Mono hooks installed: invoke=%s (%s) invoke_array=%s (%s)",
          h1 ? "ok" : "FAIL", err1 ? err1 : "0",
          h2 ? "ok" : "FAIL", err2 ? err2 : "0");

    tvi_install_hotkey_monitor();
    return NULL;
}

__attribute__((constructor))
static void tvi_ctor(void) {
    if (__atomic_exchange_n(&g_ctor_once, 1, __ATOMIC_ACQ_REL) != 0) return;
    char exe[PATH_MAX];
    uint32_t sz = sizeof exe;
    if (_NSGetExecutablePath(exe, &sz) != 0) return;
    const char *base = strrchr(exe, '/');
    base = base ? base + 1 : exe;
    if (strcmp(base, "Turmoil") != 0) return;

    init_paths();
    FILE *f = fopen(g_logpath, "w");
    if (f) fclose(f);

    pthread_t th;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    pthread_create(&th, &attr, init_thread, NULL);
    pthread_attr_destroy(&attr);
}
