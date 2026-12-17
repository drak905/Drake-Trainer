/*
 *  Disco Elysium - macOS Vietnamese language pack (UnityPlayer.dylib proxy, Unity 2020.3.12f1 IL2CPP)
 *
 *  - Coexists cleanly with GameAssembly.dylib Trainer proxy in any install/uninstall order.
 *  - Hooks I2.Loc.LanguageSourceData.TryGetTranslation + I2.Loc.LocalizationManager.TryGetTranslation
 *    for full UI translation (ui_vi.tsv) + drop-in community .po and .tsv packs (custom folder).
 *  - Creates dynamic Vietnamese TextMeshPro SDF fallback fonts (Georgia + Arial, 134/134 diacritics)
 *    via UnityEngine.Font + TMP_FontAsset.CreateFontAsset(Font) and attaches to TMP_Settings + loaded fonts.
 *  - Supports live F10 / Cmd+Shift+V toggle between Tiếng Việt and English.
 */
#include <dispatch/dispatch.h>
#include <dlfcn.h>
#include <limits.h>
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

#include "dvi_dict.h"
#include "dvi_il2cpp.h"
#include "de_hook_mac.h"

#define DVI_VERSION "1.0.0"

__attribute__((used, visibility("default")))
const char DVI_MAC_MARKER[] = "DVI-MAC-DYLIB-MARKER/" DVI_VERSION;

extern void dvi_install_hotkey_monitor(void);

static char g_fwdir[PATH_MAX], g_app_root[PATH_MAX], g_datadir[PATH_MAX],
            g_logdir[PATH_MAX], g_logpath[PATH_MAX], g_ga_path[PATH_MAX], g_ini[PATH_MAX];
static void *g_ga_handle;
static pthread_mutex_t g_log_mtx = PTHREAD_MUTEX_INITIALIZER;
static int g_ctor_once;

static int32_t g_vi_enabled = 1;
static int     g_selftest_mode = 0;
static char    g_dump_path[PATH_MAX];
static int     g_dumped = 0;

static long g_hits = 0;
static long g_misses = 0;
static long g_custom_hits = 0;
static int  g_hooks_ok = 0;
static int  g_hooks_total = 0;

static void init_paths(void);
__attribute__((constructor)) static void dvi_ctor(void);

static int mkdir_p(const char *path) {
    char tmp[PATH_MAX];
    size_t len;
    if (!path || !path[0]) return -1;
    snprintf(tmp, sizeof tmp, "%s", path);
    len = strlen(tmp);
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

static void init_paths(void) {
    Dl_info info;
    char dylib_path[PATH_MAX], resolved[PATH_MAX];
    dylib_path[0] = '\0';
    if (dladdr((void *)dvi_ctor, &info) && info.dli_fname) {
        if (realpath(info.dli_fname, resolved))
            snprintf(dylib_path, sizeof dylib_path, "%s", resolved);
        else
            snprintf(dylib_path, sizeof dylib_path, "%s", info.dli_fname);
    }

    snprintf(g_fwdir, sizeof g_fwdir, "%s", dylib_path);
    char *slash = strrchr(g_fwdir, '/');
    if (slash) *slash = '\0';
    else snprintf(g_fwdir, sizeof g_fwdir, ".");

    snprintf(g_ga_path, sizeof g_ga_path, "%s/GameAssembly.dylib", g_fwdir);

    snprintf(g_app_root, sizeof g_app_root, "%s", g_fwdir);
    static const char kFwSuffix[] = "/Contents/Frameworks";
    size_t rlen = strlen(g_app_root), slen = sizeof(kFwSuffix) - 1;
    if (rlen > slen && strcmp(g_app_root + rlen - slen, kFwSuffix) == 0) {
        g_app_root[rlen - slen] = '\0';
    } else {
        char *contents = strstr(g_app_root, "/Contents/");
        if (contents && contents != g_app_root) *contents = '\0';
    }

    snprintf(g_datadir, sizeof g_datadir, "%s/Contents/Resources/Data/DiscoElysiumVI", g_app_root);

    const char *home = getenv("HOME");
    if (home && home[0]) {
        snprintf(g_logdir, sizeof g_logdir, "%s/Library/Application Support/com.zaumstudio.discoelysium/DiscoElysiumVI", home);
    } else {
        snprintf(g_logdir, sizeof g_logdir, "/tmp/DiscoElysiumVI");
    }
    mkdir_p(g_logdir);
    snprintf(g_logpath, sizeof g_logpath, "%s/disco_vi.log", g_logdir);
    snprintf(g_ini, sizeof g_ini, "%s/disco_vi.ini", g_logdir);
}

static void logf_(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    pthread_mutex_lock(&g_log_mtx);
    FILE *f = fopen(g_logpath, "a");
    if (f) {
        struct timeval tv;
        struct tm tm_now;
        gettimeofday(&tv, NULL);
        localtime_r(&tv.tv_sec, &tm_now);
        fprintf(f, "[%02d:%02d:%02d.%03d] ",
                tm_now.tm_hour, tm_now.tm_min, tm_now.tm_sec, (int)(tv.tv_usec / 1000));
        vfprintf(f, fmt, ap);
        fputc('\n', f);
        fclose(f);
    }
    pthread_mutex_unlock(&g_log_mtx);
    va_end(ap);
}

static void load_ini(void) {
    FILE *f = fopen(g_ini, "r");
    if (!f) return;
    char line[128];
    while (fgets(line, sizeof line, f)) {
        int v = 1;
        if (sscanf(line, "enabled=%d", &v) == 1) g_vi_enabled = v ? 1 : 0;
    }
    fclose(f);
}

static void save_ini(void) {
    FILE *f = fopen(g_ini, "w");
    if (!f) return;
    fprintf(f, "enabled=%d\n", g_vi_enabled ? 1 : 0);
    fclose(f);
}

/* ------------------------------------------------------------------ il2cpp helpers */
static int resolve_api(void) {
    if (!g_ga_handle) {
        g_ga_handle = dlopen(g_ga_path, RTLD_NOLOAD | RTLD_LAZY);
        if (!g_ga_handle) return 0;
    }
    int miss = 0;
#define X(ret, name, args) \
    name = (ret (*) args)dlsym(g_ga_handle, #name); \
    if (!name) { logf_("missing export: %s", #name); miss++; }
    DVI_IL2CPP_FN_LIST(X)
#undef X
    return miss == 0;
}

static Il2CppClass *find_class_in(const char *image_name, const char *ns, const char *name) {
    size_t n = 0;
    Il2CppDomain *dom = il2cpp_domain_get();
    if (!dom) return NULL;
    const Il2CppAssembly **asms = il2cpp_domain_get_assemblies(dom, &n);
    for (size_t k = 0; asms && k < n; k++) {
        Il2CppImage *img = il2cpp_assembly_get_image(asms[k]);
        if (!img) continue;
        const char *in = il2cpp_image_get_name(img);
        if (image_name && (!in || strcmp(in, image_name) != 0)) continue;
        Il2CppClass *c = il2cpp_class_from_name(img, ns ? ns : "", name);
        if (c) return c;
    }
    return NULL;
}

static Il2CppMethodInfo *find_method_exact(Il2CppClass *c, const char *name, int argc, const char *p0_sub) {
    if (!c) return NULL;
    void *it = NULL;
    Il2CppMethodInfo *mi;
    while ((mi = il2cpp_class_get_methods(c, &it)) != NULL) {
        const char *mn = il2cpp_method_get_name(mi);
        if (!mn || strcmp(mn, name) != 0) continue;
        if (il2cpp_method_get_param_count(mi) != (uint32_t)argc) continue;
        if (p0_sub && argc > 0) {
            char *tn = il2cpp_type_get_name(il2cpp_method_get_param(mi, 0));
            int ok = (tn && strstr(tn, p0_sub) != NULL);
            if (tn && il2cpp_free) il2cpp_free(tn);
            if (!ok) continue;
        }
        return mi;
    }
    return il2cpp_class_get_method_from_name(c, name, argc);
}

static int il2cpp_str_equals_ascii(Il2CppString *s, const char *ascii) {
    if (!s || !ascii) return 0;
    int32_t l = il2cpp_string_length(s);
    size_t al = strlen(ascii);
    if ((size_t)l != al) return 0;
    const uint16_t *ch = il2cpp_string_chars(s);
    for (int32_t i = 0; i < l; i++) {
        if (ch[i] != (uint16_t)(unsigned char)ascii[i]) return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------ Dynamic VI TMP Fonts */
static Il2CppClass *c_Font, *c_TMPFontAsset, *c_TMPSettings, *c_Resources, *c_UnityObj;
static Il2CppMethodInfo *m_FontCtor, *m_FontInternalCreate, *m_CreateFontAsset;
static Il2CppMethodInfo *m_SettingsGetFallback, *m_DontDestroyOnLoad, *m_ResFindAll, *m_ObjGetName;
static Il2CppMethodInfo *m_FontGetFallbackList, *m_FontHasChar, *m_LocalizeAll;

static Il2CppObject *g_tmp_georgia = NULL;
static Il2CppObject *g_tmp_arial   = NULL;
static int g_fonts_ready = 0;
static int g_vi_glyph_ok = 0;

static Il2CppObject *make_dynamic_tmp_font(const char *family_or_path, int try_path_icall) {
    if (!c_Font || !m_FontCtor || !m_CreateFontAsset) return NULL;
    Il2CppObject *u_font = il2cpp_object_new(c_Font);
    if (!u_font) return NULL;
    il2cpp_gchandle_new(u_font, 1);

    Il2CppObject *exc = NULL;
    il2cpp_runtime_invoke(m_FontCtor, u_font, NULL, &exc);

    if (try_path_icall) {
        typedef void (*PathFn)(Il2CppObject *, Il2CppString *);
        PathFn fn = (PathFn)il2cpp_resolve_icall("UnityEngine.Font::Internal_CreateFontFromPath");
        if (!fn) return NULL;
        fn(u_font, il2cpp_string_new(family_or_path));
    } else {
        if (!m_FontInternalCreate) return NULL;
        void *args[2] = { u_font, il2cpp_string_new(family_or_path) };
        exc = NULL;
        il2cpp_runtime_invoke(m_FontInternalCreate, NULL, args, &exc);
        if (exc) return NULL;
    }

    if (m_DontDestroyOnLoad) {
        void *da[1] = { u_font };
        exc = NULL;
        il2cpp_runtime_invoke(m_DontDestroyOnLoad, NULL, da, &exc);
    }

    void *ca[1] = { u_font };
    exc = NULL;
    Il2CppObject *tmp = il2cpp_runtime_invoke(m_CreateFontAsset, NULL, ca, &exc);
    if (!tmp || exc) {
        logf_("CreateFontAsset(%s) failed exc=%p", family_or_path, (void *)exc);
        return NULL;
    }
    il2cpp_gchandle_new(tmp, 1);
    if (m_DontDestroyOnLoad) {
        void *da[1] = { tmp };
        exc = NULL;
        il2cpp_runtime_invoke(m_DontDestroyOnLoad, NULL, da, &exc);
    }
    return tmp;
}

static int list_contains_ptr(Il2CppObject *list, void *target) {
    Il2CppClass *lc = il2cpp_object_get_class(list);
    Il2CppFieldInfo *fi = lc ? il2cpp_class_get_field_from_name(lc, "_items") : NULL;
    Il2CppFieldInfo *fs = lc ? il2cpp_class_get_field_from_name(lc, "_size") : NULL;
    if (!fi || !fs) return 0;
    Il2CppArray *arr = NULL;
    int32_t sz = 0;
    il2cpp_field_get_value(list, fi, &arr);
    il2cpp_field_get_value(list, fs, &sz);
    if (!arr || sz <= 0) return 0;
    void **elems = (void **)((char *)arr + DVI_ARRAY_DATA_OFFSET);
    for (int32_t i = 0; i < sz; i++) {
        if (elems[i] == target) return 1;
    }
    return 0;
}

static void list_add_unique(Il2CppObject *list, Il2CppObject *item) {
    if (!list || !item) return;
    if ((void *)list == (void *)item) return;
    if (list_contains_ptr(list, item)) return;
    Il2CppClass *lc = il2cpp_object_get_class(list);
    Il2CppMethodInfo *m_add = lc ? il2cpp_class_get_method_from_name(lc, "Add", 1) : NULL;
    if (!m_add) return;
    void *args[1] = { item };
    Il2CppObject *exc = NULL;
    il2cpp_runtime_invoke(m_add, list, args, &exc);
}

static void attach_fallbacks_to_font(Il2CppObject *font_asset) {
    if (!font_asset || !g_fonts_ready || !m_FontGetFallbackList) return;
    if (font_asset == g_tmp_georgia || font_asset == g_tmp_arial) return;
    Il2CppObject *exc = NULL;
    Il2CppObject *list = il2cpp_runtime_invoke(m_FontGetFallbackList, font_asset, NULL, &exc);
    if (!list || exc) return;
    if (g_tmp_georgia) list_add_unique(list, g_tmp_georgia);
    if (g_tmp_arial)   list_add_unique(list, g_tmp_arial);
}

static void ensure_tmp_fonts_ready(void) {
    if (!g_fonts_ready) {
        g_tmp_georgia = make_dynamic_tmp_font("/System/Library/Fonts/Supplemental/Georgia.ttf", 1);
        if (!g_tmp_georgia) g_tmp_georgia = make_dynamic_tmp_font("Georgia", 0);

        g_tmp_arial = make_dynamic_tmp_font("/System/Library/Fonts/Supplemental/Arial.ttf", 1);
        if (!g_tmp_arial) g_tmp_arial = make_dynamic_tmp_font("Arial", 0);

        /* Verify Vietnamese glyph support deterministically via TMP_FontAsset.HasCharacter */
        Il2CppObject *probe = g_tmp_georgia ? g_tmp_georgia : g_tmp_arial;
        if (probe && m_FontHasChar) {
            static const uint16_t kTestChars[] = { 0x1EC7, 0x1ED9, 0x1EBF, 0x0110, 0x01B0 }; /* ệ ộ ế Đ ư */
            int ok_cnt = 0;
            for (int i = 0; i < 5; i++) {
                uint16_t ch = kTestChars[i];
                uint8_t sf = 0, tryadd = 1;
                void *args[3] = { &ch, &sf, &tryadd };
                Il2CppObject *exc = NULL;
                Il2CppObject *r = il2cpp_runtime_invoke(m_FontHasChar, probe, args, &exc);
                if (r && !exc && (*(uint8_t *)il2cpp_object_unbox(r))) ok_cnt++;
            }
            g_vi_glyph_ok = (ok_cnt == 5) ? 1 : 0;
            logf_("dynamic VI TMP font check: georgia=%p arial=%p glyph_test=%d/5",
                  (void *)g_tmp_georgia, (void *)g_tmp_arial, ok_cnt);
        }
        g_fonts_ready = (g_tmp_georgia != NULL || g_tmp_arial != NULL);
    }

    if (g_fonts_ready && m_SettingsGetFallback) {
        Il2CppObject *exc = NULL;
        Il2CppObject *fb = il2cpp_runtime_invoke(m_SettingsGetFallback, NULL, NULL, &exc);
        if (fb && !exc) {
            if (g_tmp_georgia) list_add_unique(fb, g_tmp_georgia);
            if (g_tmp_arial)   list_add_unique(fb, g_tmp_arial);
        }
    }

    if (g_fonts_ready && m_ResFindAll && c_TMPFontAsset) {
        Il2CppObject *to = il2cpp_type_get_object(il2cpp_class_get_type(c_TMPFontAsset));
        if (to) {
            void *args[1] = { to };
            Il2CppObject *exc = NULL;
            Il2CppObject *arr = il2cpp_runtime_invoke(m_ResFindAll, NULL, args, &exc);
            if (arr && !exc) {
                uint32_t n = *(uint32_t *)((char *)arr + DVI_ARRAY_LEN_OFFSET);
                void **items = (void **)((char *)arr + DVI_ARRAY_DATA_OFFSET);
                for (uint32_t i = 0; i < n; i++) attach_fallbacks_to_font((Il2CppObject *)items[i]);
            }
        }
    }
}

/* ------------------------------------------------------------------ Term Dumper (env-gated) */
static void try_dump_lockits(void) {
    if (!g_dump_path[0] || g_dumped) return;
    Il2CppClass *c_LM = find_class_in("l2Localization.dll", "I2.Loc", "LocalizationManager");
    Il2CppClass *c_LSD = find_class_in("l2Localization.dll", "I2.Loc", "LanguageSourceData");
    Il2CppClass *c_TD = find_class_in("l2Localization.dll", "I2.Loc", "TermData");
    if (!c_LM || !c_LSD || !c_TD) return;

    Il2CppFieldInfo *f_sources = il2cpp_class_get_field_from_name(c_LM, "Sources");
    Il2CppFieldInfo *f_mTerms = il2cpp_class_get_field_from_name(c_LSD, "mTerms");
    Il2CppFieldInfo *f_term = il2cpp_class_get_field_from_name(c_TD, "Term");
    Il2CppFieldInfo *f_langs = il2cpp_class_get_field_from_name(c_TD, "Languages");
    if (!f_sources || !f_mTerms || !f_term || !f_langs) return;

    Il2CppObject *src_list = NULL;
    il2cpp_field_static_get_value(f_sources, &src_list);
    if (!src_list) return;

    Il2CppClass *slc = il2cpp_object_get_class(src_list);
    Il2CppFieldInfo *f_sitems = il2cpp_class_get_field_from_name(slc, "_items");
    Il2CppFieldInfo *f_ssize  = il2cpp_class_get_field_from_name(slc, "_size");
    if (!f_sitems || !f_ssize) return;
    Il2CppArray *sarr = NULL;
    int32_t ssz = 0;
    il2cpp_field_get_value(src_list, f_sitems, &sarr);
    il2cpp_field_get_value(src_list, f_ssize, &ssz);
    if (!sarr || ssz <= 0) return;

    /* Wait until at least one source has populated terms (e.g. >= 500 terms) */
    long total_terms = 0;
    void **sources = (void **)((char *)sarr + DVI_ARRAY_DATA_OFFSET);
    for (int32_t si = 0; si < ssz; si++) {
        Il2CppObject *src = (Il2CppObject *)sources[si];
        if (!src) continue;
        Il2CppObject *tlist = NULL;
        il2cpp_field_get_value(src, f_mTerms, &tlist);
        if (!tlist) continue;
        Il2CppClass *tlc = il2cpp_object_get_class(tlist);
        Il2CppFieldInfo *f_ts = il2cpp_class_get_field_from_name(tlc, "_size");
        int32_t tsz = 0;
        if (f_ts) il2cpp_field_get_value(tlist, f_ts, &tsz);
        total_terms += tsz;
    }
    if (total_terms < 500) return;

    g_dumped = 1;
    FILE *out = fopen(g_dump_path, "wb");
    if (!out) return;
    char sname[128], term_buf[1024], en_buf[8192];
    Il2CppFieldInfo *f_owner = il2cpp_class_get_field_from_name(c_LSD, "owner");

    for (int32_t si = 0; si < ssz; si++) {
        Il2CppObject *src = (Il2CppObject *)sources[si];
        if (!src) continue;
        snprintf(sname, sizeof sname, "Source%d", si);
        if (f_owner && m_ObjGetName) {
            Il2CppObject *ow = NULL;
            il2cpp_field_get_value(src, f_owner, &ow);
            if (ow) {
                Il2CppObject *exc = NULL;
                Il2CppString *ns = (Il2CppString *)il2cpp_runtime_invoke(m_ObjGetName, ow, NULL, &exc);
                if (ns && !exc) dvi_utf16_to_utf8(il2cpp_string_chars(ns), il2cpp_string_length(ns), sname, sizeof sname);
            }
        }
        Il2CppObject *tlist = NULL;
        il2cpp_field_get_value(src, f_mTerms, &tlist);
        if (!tlist) continue;
        Il2CppClass *tlc = il2cpp_object_get_class(tlist);
        Il2CppFieldInfo *f_ti = il2cpp_class_get_field_from_name(tlc, "_items");
        Il2CppFieldInfo *f_ts = il2cpp_class_get_field_from_name(tlc, "_size");
        Il2CppArray *tarr = NULL;
        int32_t tsz = 0;
        il2cpp_field_get_value(tlist, f_ti, &tarr);
        il2cpp_field_get_value(tlist, f_ts, &tsz);
        if (!tarr || tsz <= 0) continue;

        logf_("dumping lockit '%s': %d terms", sname, tsz);
        void **terms = (void **)((char *)tarr + DVI_ARRAY_DATA_OFFSET);
        for (int32_t ti = 0; ti < tsz; ti++) {
            Il2CppObject *td = (Il2CppObject *)terms[ti];
            if (!td) continue;
            Il2CppString *tstr = NULL;
            Il2CppArray *larr = NULL;
            il2cpp_field_get_value(td, f_term, &tstr);
            il2cpp_field_get_value(td, f_langs, &larr);
            term_buf[0] = '\0'; en_buf[0] = '\0';
            if (tstr) dvi_utf16_to_utf8(il2cpp_string_chars(tstr), il2cpp_string_length(tstr), term_buf, sizeof term_buf);
            if (larr && *(uint32_t *)((char *)larr + DVI_ARRAY_LEN_OFFSET) > 0) {
                Il2CppString *l0 = ((Il2CppString **)((char *)larr + DVI_ARRAY_DATA_OFFSET))[0];
                if (l0) dvi_utf16_to_utf8(il2cpp_string_chars(l0), il2cpp_string_length(l0), en_buf, sizeof en_buf);
            }
            fprintf(out, "%s\t%s\t", sname, term_buf);
            for (const char *c = en_buf; *c; c++) {
                if (*c == '\n') fputs("\\n", out);
                else if (*c == '\r') {}
                else if (*c == '\t') fputs("\\t", out);
                else if (*c == '\\') fputs("\\\\", out);
                else fputc(*c, out);
            }
            fputc('\n', out);
        }
    }
    fclose(out);
    logf_("lockit dump written to %s (total=%ld)", g_dump_path, total_terms);
}

/* ------------------------------------------------------------------ Hooks */
static __thread int g_lm_depth = 0;
static __thread int g_lsd_replaced = 0;

static uint8_t (*o_LSD_TryGetTranslation)(void *self, Il2CppString *term, Il2CppString **out_trans,
                                          Il2CppString *overrideLang, Il2CppString *overrideSpec,
                                          uint8_t skipDisabled, uint8_t allowCat, const void *mi);
static uint8_t (*o_LM_TryGetTranslation)(Il2CppString *term, Il2CppString **out_trans,
                                         uint8_t fixRTL, int32_t maxRTL, uint8_t ignRTLNum,
                                         uint8_t applyParams, void *localRoot,
                                         Il2CppString *overrideLang, uint8_t allowLocParams, const void *mi);
static void (*o_FontAwake)(void *self, const void *mi);
static void *(*o_GetLocalizedTMPFont)(Il2CppString *term, const void *mi);

static char g_sample_en[3][128];
static char g_sample_vi[3][128];
static int  g_sample_n = 0;

static void record_hit_sample(Il2CppString *en, const uint16_t *vi, uint32_t vlen) {
    if (g_sample_n >= 3) return;
    if (en) dvi_utf16_to_utf8(il2cpp_string_chars(en), il2cpp_string_length(en), g_sample_en[g_sample_n], 128);
    else snprintf(g_sample_en[g_sample_n], 128, "(key)");
    dvi_utf16_to_utf8(vi, (int32_t)vlen, g_sample_vi[g_sample_n], 128);
    g_sample_n++;
}

static int allow_override_lang(Il2CppString *overrideLang) {
    if (!overrideLang || il2cpp_string_length(overrideLang) == 0) return 1;
    if (il2cpp_str_equals_ascii(overrideLang, "English")) return 1;
    return 0;
}

static uint8_t hk_LSD_TryGetTranslation(void *self, Il2CppString *term, Il2CppString **out_trans,
                                        Il2CppString *overrideLang, Il2CppString *overrideSpec,
                                        uint8_t skipDisabled, uint8_t allowCat, const void *mi) {
    uint8_t ok = o_LSD_TryGetTranslation
        ? o_LSD_TryGetTranslation(self, term, out_trans, overrideLang, overrideSpec, skipDisabled, allowCat, mi)
        : 0;

    if (ok && __atomic_load_n(&g_vi_enabled, __ATOMIC_ACQUIRE) && out_trans && allow_override_lang(overrideLang)) {
        const uint16_t *tc = term ? il2cpp_string_chars(term) : NULL;
        uint32_t tl = term ? (uint32_t)il2cpp_string_length(term) : 0;
        const uint16_t *ec = (*out_trans) ? il2cpp_string_chars(*out_trans) : NULL;
        uint32_t el = (*out_trans) ? (uint32_t)il2cpp_string_length(*out_trans) : 0;

        uint32_t vlen = 0;
        int from_custom = 0;
        const uint16_t *vi = dvi_dict_lookup(tc, tl, ec, el, &vlen, &from_custom);
        if (vi && vlen > 0) {
            Il2CppString *old_en = *out_trans;
            Il2CppString *ns = il2cpp_string_new_utf16(vi, (int32_t)vlen);
            if (ns) {
                *out_trans = ns;
                g_lsd_replaced = 1;
                __atomic_add_fetch(&g_hits, 1, __ATOMIC_RELAXED);
                if (from_custom) __atomic_add_fetch(&g_custom_hits, 1, __ATOMIC_RELAXED);
                record_hit_sample(old_en, vi, vlen);
            }
        } else {
            __atomic_add_fetch(&g_misses, 1, __ATOMIC_RELAXED);
        }
    }
    return ok;
}

static uint8_t hk_LM_TryGetTranslation(Il2CppString *term, Il2CppString **out_trans,
                                       uint8_t fixRTL, int32_t maxRTL, uint8_t ignRTLNum,
                                       uint8_t applyParams, void *localRoot,
                                       Il2CppString *overrideLang, uint8_t allowLocParams, const void *mi) {
    if (g_dump_path[0] && !g_dumped) try_dump_lockits();
    if (!g_fonts_ready) ensure_tmp_fonts_ready();

    int top = (g_lm_depth == 0);
    if (top) g_lsd_replaced = 0;
    g_lm_depth++;
    uint8_t ok = o_LM_TryGetTranslation
        ? o_LM_TryGetTranslation(term, out_trans, fixRTL, maxRTL, ignRTLNum, applyParams, localRoot, overrideLang, allowLocParams, mi)
        : 0;
    g_lm_depth--;

    if (top && __atomic_load_n(&g_vi_enabled, __ATOMIC_ACQUIRE) && !g_lsd_replaced &&
        out_trans && allow_override_lang(overrideLang)) {
        const uint16_t *tc = term ? il2cpp_string_chars(term) : NULL;
        uint32_t tl = term ? (uint32_t)il2cpp_string_length(term) : 0;
        const uint16_t *ec = (*out_trans) ? il2cpp_string_chars(*out_trans) : NULL;
        uint32_t el = (*out_trans) ? (uint32_t)il2cpp_string_length(*out_trans) : 0;
        uint32_t vlen = 0;
        int from_custom = 0;
        const uint16_t *vi = dvi_dict_lookup(tc, tl, ec, el, &vlen, &from_custom);
        if (vi && vlen > 0) {
            Il2CppString *ns = il2cpp_string_new_utf16(vi, (int32_t)vlen);
            if (ns) {
                *out_trans = ns;
                ok = 1;
                __atomic_add_fetch(&g_hits, 1, __ATOMIC_RELAXED);
                if (from_custom) __atomic_add_fetch(&g_custom_hits, 1, __ATOMIC_RELAXED);
                record_hit_sample(NULL, vi, vlen);
            }
        }
    }
    return ok;
}

static void hk_FontAwake(void *self, const void *mi) {
    if (o_FontAwake) o_FontAwake(self, mi);
    if (self) attach_fallbacks_to_font((Il2CppObject *)self);
}

static void *hk_GetLocalizedTMPFont(Il2CppString *term, const void *mi) {
    void *f = o_GetLocalizedTMPFont ? o_GetLocalizedTMPFont(term, mi) : NULL;
    if (f) attach_fallbacks_to_font((Il2CppObject *)f);
    return f;
}

void dvi_on_toggle_hotkey(void) {
    int prev = __atomic_load_n(&g_vi_enabled, __ATOMIC_ACQUIRE);
    int next = prev ? 0 : 1;
    __atomic_store_n(&g_vi_enabled, next, __ATOMIC_RELEASE);
    save_ini();
    logf_("hotkey toggle: Vietnamese -> %s", next ? "ON" : "OFF");
    if (m_LocalizeAll) {
        uint8_t force = 1;
        void *args[1] = { &force };
        Il2CppObject *exc = NULL;
        il2cpp_runtime_invoke(m_LocalizeAll, NULL, args, &exc);
    }
}

static void write_selftest_json(void) {
    DviDictStats ds;
    dvi_dict_stats(&ds);
    char p[PATH_MAX];
    snprintf(p, sizeof p, "%s/disco_vi_selftest.json", g_logdir);
    FILE *f = fopen(p, "w");
    if (!f) return;
    fprintf(f,
        "{\n"
        "  \"version\": \"%s\",\n"
        "  \"vi_enabled\": %d,\n"
        "  \"hooks_ok\": %d,\n"
        "  \"hooks_total\": %d,\n"
        "  \"fonts_ready\": %d,\n"
        "  \"vi_glyph_test_5of5\": %d,\n"
        "  \"dict\": { \"builtin_key\": %u, \"builtin_en\": %u, \"custom_key\": %u, \"custom_en\": %u, \"custom_files\": %u },\n"
        "  \"counters\": { \"hits\": %ld, \"misses\": %ld, \"custom_hits\": %ld },\n"
        "  \"dumped_lockits\": %d\n"
        "}\n",
        DVI_VERSION, __atomic_load_n(&g_vi_enabled, __ATOMIC_ACQUIRE),
        g_hooks_ok, g_hooks_total, g_fonts_ready, g_vi_glyph_ok,
        ds.builtin_key_count, ds.builtin_en_count, ds.custom_key_count, ds.custom_en_count, ds.custom_files_loaded,
        __atomic_load_n(&g_hits, __ATOMIC_RELAXED),
        __atomic_load_n(&g_misses, __ATOMIC_RELAXED),
        __atomic_load_n(&g_custom_hits, __ATOMIC_RELAXED),
        g_dumped);
    fclose(f);
    logf_("wrote %s (fonts=%d glyph=%d hits=%ld)", p, g_fonts_ready, g_vi_glyph_ok, __atomic_load_n(&g_hits, __ATOMIC_RELAXED));
}

/* ------------------------------------------------------------------ Setup */
static int install_hook_m(Il2CppMethodInfo *mi, const char *label, void *detour, void **orig_out) {
    g_hooks_total++;
    if (!mi) {
        logf_("hook skip (null MethodInfo): %s", label);
        return 0;
    }
    void *ptr = *(void **)((char *)mi + DVI_METHOD_PTR_OFFSET);
    if (!ptr) {
        logf_("hook skip (null ptr): %s", label);
        return 0;
    }
    const char *err = NULL;
    int ok = de_hook_install(ptr, detour, orig_out, &err);
    if (ok) {
        g_hooks_ok++;
        logf_("hook OK: %s @ %p", label, ptr);
    } else {
        logf_("hook FAIL: %s (%s) @ %p", label, err ? err : "?", ptr);
    }
    return ok;
}

static void setup_on_main(void *ctx) {
    (void)ctx;
    Il2CppClass *c_LSD = find_class_in("l2Localization.dll", "I2.Loc", "LanguageSourceData");
    Il2CppClass *c_LM  = find_class_in("l2Localization.dll", "I2.Loc", "LocalizationManager");
    Il2CppClass *c_LU  = find_class_in("Assembly-CSharp.dll", "LocalizationCustomSystem", "LocalizationUtils");

    c_Font         = find_class_in("UnityEngine.TextRenderingModule.dll", "UnityEngine", "Font");
    c_TMPFontAsset = find_class_in("Unity.TextMeshPro.dll", "TMPro", "TMP_FontAsset");
    c_TMPSettings  = find_class_in("Unity.TextMeshPro.dll", "TMPro", "TMP_Settings");
    c_Resources    = find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Resources");
    c_UnityObj     = find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Object");

    m_FontCtor            = find_method_exact(c_Font, ".ctor", 0, NULL);
    m_FontInternalCreate  = find_method_exact(c_Font, "Internal_CreateFont", 2, NULL);
    m_CreateFontAsset     = find_method_exact(c_TMPFontAsset, "CreateFontAsset", 1, NULL);
    m_SettingsGetFallback = find_method_exact(c_TMPSettings, "get_fallbackFontAssets", 0, NULL);
    m_DontDestroyOnLoad   = find_method_exact(c_UnityObj, "DontDestroyOnLoad", 1, NULL);
    m_ResFindAll          = find_method_exact(c_Resources, "FindObjectsOfTypeAll", 1, "System.Type");
    m_ObjGetName          = find_method_exact(c_UnityObj, "get_name", 0, NULL);
    m_FontGetFallbackList = find_method_exact(c_TMPFontAsset, "get_fallbackFontAssetTable", 0, NULL);
    m_FontHasChar         = find_method_exact(c_TMPFontAsset, "HasCharacter", 3, NULL);
    m_LocalizeAll         = find_method_exact(c_LM, "LocalizeAll", 1, NULL);

    Il2CppMethodInfo *mi_lsd = find_method_exact(c_LSD, "TryGetTranslation", 6, NULL);
    Il2CppMethodInfo *mi_lm  = find_method_exact(c_LM, "TryGetTranslation", 9, NULL);
    Il2CppMethodInfo *mi_fa  = find_method_exact(c_TMPFontAsset, "Awake", 0, NULL);
    Il2CppMethodInfo *mi_lu  = find_method_exact(c_LU, "GetLocalizedTMPFont", 1, NULL);

    install_hook_m(mi_lsd, "I2.Loc.LanguageSourceData.TryGetTranslation", (void *)hk_LSD_TryGetTranslation, (void **)&o_LSD_TryGetTranslation);
    install_hook_m(mi_lm,  "I2.Loc.LocalizationManager.TryGetTranslation", (void *)hk_LM_TryGetTranslation, (void **)&o_LM_TryGetTranslation);
    install_hook_m(mi_fa,  "TMPro.TMP_FontAsset.Awake", (void *)hk_FontAwake, (void **)&o_FontAwake);
    install_hook_m(mi_lu,  "LocalizationUtils.GetLocalizedTMPFont", (void *)hk_GetLocalizedTMPFont, (void **)&o_GetLocalizedTMPFont);

    ensure_tmp_fonts_ready();
    try_dump_lockits();
    dvi_install_hotkey_monitor();

    if (m_LocalizeAll && __atomic_load_n(&g_vi_enabled, __ATOMIC_ACQUIRE)) {
        uint8_t force = 1;
        void *args[1] = { &force };
        Il2CppObject *exc = NULL;
        il2cpp_runtime_invoke(m_LocalizeAll, NULL, args, &exc);
    }

    logf_("Vietnamese pack hooks ready: %d/%d", g_hooks_ok, g_hooks_total);
    if (g_selftest_mode) write_selftest_json();
}

static int g_poll_tries = 0;
static int g_late_ticks = 0;

static void late_poll_main(void *ctx) {
    (void)ctx;
    g_late_ticks++;
    if (g_dump_path[0] && !g_dumped) try_dump_lockits();
    ensure_tmp_fonts_ready();
    if (g_selftest_mode && (g_late_ticks == 3 || g_late_ticks == 7 || g_late_ticks == 11)) {
        write_selftest_json();
    }
    if (g_late_ticks < 12) {
        dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(1000 * NSEC_PER_MSEC)),
                         dispatch_get_main_queue(), NULL, late_poll_main);
    }
}

static void poll_il2cpp_main(void *ctx) {
    (void)ctx;
    g_poll_tries++;
    if (resolve_api() && il2cpp_thread_current() != NULL) {
        Il2CppDomain *dom = il2cpp_domain_get();
        if (dom && find_class_in("l2Localization.dll", "I2.Loc", "LocalizationManager") &&
            find_class_in("Assembly-CSharp.dll", "LocalizationCustomSystem", "LocalizationUtils")) {
            logf_("il2cpp ready on main thread (try=%d); installing Vietnamese pack hooks", g_poll_tries);
            setup_on_main(NULL);
            if (g_selftest_mode || g_dump_path[0]) {
                dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(1000 * NSEC_PER_MSEC)),
                                 dispatch_get_main_queue(), NULL, late_poll_main);
            }
            return;
        }
    }
    if (g_poll_tries < 150) {
        dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(200 * NSEC_PER_MSEC)),
                         dispatch_get_main_queue(), NULL, poll_il2cpp_main);
    } else {
        logf_("timeout waiting for GameAssembly.dylib / I2.Loc");
    }
}

__attribute__((constructor))
static void dvi_ctor(void) {
    if (__atomic_exchange_n(&g_ctor_once, 1, __ATOMIC_ACQ_REL)) return;
    init_paths();
    FILE *f = fopen(g_logpath, "w");
    if (f) fclose(f);
    load_ini();

    const char *dp = getenv("DISCO_VI_DUMP_LOCKIT");
    if (dp && dp[0]) snprintf(g_dump_path, sizeof g_dump_path, "%s", dp);
    const char *st = getenv("DISCO_VI_SELFTEST");
    g_selftest_mode = (st && (st[0] == '1' || st[0] == 't' || st[0] == 'T')) ? 1 : 0;

    dvi_dict_init();
    char builtin_tsv[PATH_MAX], app_custom[PATH_MAX], user_custom[PATH_MAX];
    snprintf(builtin_tsv, sizeof builtin_tsv, "%s/ui_vi.tsv", g_datadir);
    snprintf(app_custom, sizeof app_custom, "%s/custom", g_datadir);
    snprintf(user_custom, sizeof user_custom, "%s/custom", g_logdir);
    mkdir_p(user_custom);

    dvi_dict_load_tsv_file(builtin_tsv, 0);
    dvi_dict_load_custom_dir(app_custom);
    dvi_dict_load_custom_dir(user_custom);

    DviDictStats ds;
    dvi_dict_stats(&ds);
    logf_("Disco Elysium macOS Vietnamese Pack v%s loaded (enabled=%d, builtin=%u/%u, custom=%u/%u from %u files)",
          DVI_VERSION, g_vi_enabled, ds.builtin_key_count, ds.builtin_en_count,
          ds.custom_key_count, ds.custom_en_count, ds.custom_files_loaded);

    dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(200 * NSEC_PER_MSEC)),
                     dispatch_get_main_queue(), NULL, poll_il2cpp_main);
}
