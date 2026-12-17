/*
 *  Disco Elysium - macOS Vietnamese language pack (UnityPlayer.dylib proxy, Unity 2020.3.12f1 IL2CPP)
 *
 *  v1.1.0:
 *  - Coexists cleanly with GameAssembly.dylib Trainer proxy in any install/uninstall order.
 *  - Injects "Tiếng Việt" ("Vietnamese", code "vi") natively into Lockits/LanguagesNamesLockit
 *    so it appears directly inside Options -> Settings -> Language (and Secondary Language)
 *    with persistent save index and English AssetBundle redirection (never unloading English bundles).
 *  - Hooks I2.Loc.LanguageSourceData.TryGetTranslation + I2.Loc.LocalizationManager.TryGetTranslation
 *    for full UI translation (ui_vi.tsv) + drop-in community .po and .tsv packs (custom folder).
 *  - Builds 4 dynamic Vietnamese TextMeshPro SDF fallback fonts (Arial, Arial Bold, Georgia,
 *    Georgia Bold), pre-warmed with all 134 Vietnamese diacritics, hardened with
 *    HideFlags.HideAndDontSave (61) on Font + TMP_FontAsset + Material + Atlas Textures,
 *    matched by font family (Serif/Sans/Bold) and attached to TMP_Settings + all loaded TMP_FontAssets.
 *  - Supports synchronized F10 / Cmd+Shift+V live toggle between Tiếng Việt and English.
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
#include <strings.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include "dvi_dict.h"
#include "dvi_il2cpp.h"
#include "de_hook_mac.h"

#define DVI_VERSION "1.1.0"

__attribute__((used, visibility("default")))
const char DVI_MAC_MARKER[] = "DVI-MAC-DYLIB-MARKER/" DVI_VERSION;

extern void dvi_install_hotkey_monitor(void);

static char g_fwdir[PATH_MAX], g_app_root[PATH_MAX], g_datadir[PATH_MAX],
            g_logdir[PATH_MAX], g_logpath[PATH_MAX], g_ga_path[PATH_MAX], g_ini[PATH_MAX];
static void *g_ga_handle;
static pthread_mutex_t g_log_mtx = PTHREAD_MUTEX_INITIALIZER;
static int g_ctor_once;

static int32_t g_vi_enabled     = 1; /* legacy fallback toggle mirror */
static int32_t g_first_init_done = 0; /* 1 once first-install default to Vietnamese ran */
static int32_t g_vi_lang_index   = -1;
static int32_t g_inject_logged   = 0;
static int32_t g_inject_err_logged = 0;
static int     g_selftest_mode  = 0;
static int     g_selftest_ui    = 0;
static char    g_dump_path[PATH_MAX];
static int     g_dumped         = 0;
static int     g_dd_count       = 0;
static int     g_dd_value       = -1;
static int     g_dd_has_vi      = 0;

static long g_hits        = 0;
static long g_misses      = 0;
static long g_custom_hits = 0;
static int  g_hooks_ok    = 0;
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
        int v = 0;
        if (sscanf(line, "enabled=%d", &v) == 1) g_vi_enabled = v ? 1 : 0;
        else if (sscanf(line, "initialized=%d", &v) == 1) g_first_init_done = v ? 1 : 0;
    }
    fclose(f);
}

static void save_ini(void) {
    FILE *f = fopen(g_ini, "w");
    if (!f) return;
    fprintf(f, "enabled=%d\ninitialized=%d\n", g_vi_enabled ? 1 : 0, g_first_init_done ? 1 : 0);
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
    return p0_sub ? NULL : il2cpp_class_get_method_from_name(c, name, argc);
}

static Il2CppString *make_pinned_str(const char *utf8) {
    Il2CppString *s = il2cpp_string_new(utf8);
    if (s) il2cpp_gchandle_new((Il2CppObject *)s, 1);
    return s;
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

static int il2cpp_str_equals_ci(Il2CppString *s, const char *ascii) {
    if (!s || !ascii) return 0;
    int32_t l = il2cpp_string_length(s);
    size_t al = strlen(ascii);
    if ((size_t)l != al) return 0;
    const uint16_t *ch = il2cpp_string_chars(s);
    for (int32_t i = 0; i < l; i++) {
        unsigned char a = (unsigned char)ascii[i];
        uint16_t b = ch[i];
        if (a >= 'A' && a <= 'Z') a = (unsigned char)(a + 32);
        if (b >= 'A' && b <= 'Z') b = (uint16_t)(b + 32);
        if (b != (uint16_t)a) return 0;
    }
    return 1;
}

static int is_vietnamese_name(Il2CppString *s) {
    return il2cpp_str_equals_ci(s, "Vietnamese") || il2cpp_str_equals_ci(s, "vi");
}

/* ------------------------------------------------------------------ Cached classes, fields, methods, strings */
static Il2CppClass *c_Font, *c_TMPFontAsset, *c_TMPAsset, *c_TMPSettings, *c_TMPText;
static Il2CppClass *c_Resources, *c_UnityObj, *c_Texture, *c_Material;
static Il2CppClass *c_I2LM, *c_I2LSD, *c_I2LSA, *c_I2TD, *c_I2RM, *c_I2LD, *c_I2ABM;
static Il2CppClass *c_LLP, *c_CustLM, *c_LocSettingsOpt, *c_SwitchLocOpt, *c_SettingsPersister;
static Il2CppClass *c_String;

static Il2CppFieldInfo *f_AssetMaterial, *f_FontFallbackTable, *f_SettingsFallback;
static Il2CppFieldInfo *f_TMPText_fontAsset, *f_LocalizeTarget_UGUI, *f_LocalizeTarget_Label;
static Il2CppFieldInfo *f_I2LM_CurrentLang, *f_I2LM_Sources;
static Il2CppFieldInfo *f_LSD_owner, *f_LSD_mTerms, *f_LSD_mLanguages, *f_LSD_langCache;
static Il2CppFieldInfo *f_TD_Term, *f_TD_Languages, *f_LD_Flags, *f_LD_Name;
static Il2CppFieldInfo *f_LLP_allLangs, *f_LLP_availLangs, *f_LLP_locOpts;

static Il2CppMethodInfo *m_FontCtor, *m_FontInternalCreate, *m_CreateFontAsset;
static Il2CppMethodInfo *m_TMPSettingsGetInstance, *m_SettingsGetFallback;
static Il2CppMethodInfo *m_DontDestroyOnLoad, *m_ObjSetHideFlags, *m_ObjGetHideFlags, *m_ObjIsAlive, *m_ObjGetName;
static Il2CppMethodInfo *m_ResFindAll, *m_ResLoad, *m_MatGetShader, *m_TexGetWidth, *m_TexGetHeight;
static Il2CppMethodInfo *m_FontGetFallbackList, *m_FontSetFallbackList, *m_FontGetAtlasTextures;
static Il2CppMethodInfo *m_FontHasChar, *m_FontTryAddChars;
static Il2CppMethodInfo *m_LSD_AddLanguage, *m_LSD_UpdateDict;
static Il2CppMethodInfo *m_LSA_GetSourceData;
static Il2CppMethodInfo *m_LLP_SaveLang, *m_LLP_GetSavedLang;
static Il2CppMethodInfo *m_CustLM_SetLang, *m_I2LM_LocalizeAll;
static Il2CppMethodInfo *m_LSO_InitDropdown, *m_LSO_UpdateSel;
static Il2CppMethodInfo *m_SP_GetLangIdx, *m_SP_ImmediateSave;

static Il2CppString *g_str_Vietnamese, *g_str_English, *g_str_vi, *g_str_TiengViet, *g_str_Language;

/* ------------------------------------------------------------------ Dynamic VI TMP Fonts */
static Il2CppObject *g_tmp_sans       = NULL;
static Il2CppObject *g_tmp_sans_bold  = NULL;
static Il2CppObject *g_tmp_serif      = NULL;
static Il2CppObject *g_tmp_serif_bold = NULL;
static int g_fonts_ready = 0;
static int g_vi_glyph_ok = 0;
static int g_fonts_logged = 0;

/* Pre-warm ASCII + all 134 Vietnamese upper+lower diacritics, plus optional punctuation */
static const char kPrewarmChars[] =
    " !\"#$%&'()*+,-./0123456789:;<=>?@"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`"
    "abcdefghijklmnopqrstuvwxyz{|}~"
    "ÀÁÂÃÈÉÊÌÍÒÓÔÕÙÚÝàáâãèéêìíòóôõùúý"
    "ĂăĐđĨĩŨũƠơƯư"
    "ẠạẢảẤấẦầẨẩẪẫẬậẮắẰằẲẳẴẵẶặ"
    "ẸẹẺẻẼẽẾếỀềỂểỄễỆệỈỉỊị"
    "ỌọỎỏỐốỒồỔổỖỗỘộỚớỜờỞởỠỡỢợ"
    "ỤụỦủỨứỪừỬửỮữỰựỲỳỴỵỶỷỸỹ";

static const char kExtraPunctChars[] = "—–…“”‘’«»•·©™°×÷±≥≤→←↑↓";

static int is_unity_alive(Il2CppObject *o) {
    if (!o) return 0;
    if (m_ObjIsAlive) {
        void *args[1] = { o };
        Il2CppObject *exc = NULL;
        Il2CppObject *r = il2cpp_runtime_invoke(m_ObjIsAlive, NULL, args, &exc);
        if (r && !exc) return (*(uint8_t *)il2cpp_object_unbox(r)) ? 1 : 0;
    }
    return (*(void **)((char *)o + 0x10)) != NULL;
}

static void set_hide_flags(Il2CppObject *o, int32_t flags) {
    if (!is_unity_alive(o) || !m_ObjSetHideFlags) return;
    void *args[1] = { &flags };
    Il2CppObject *exc = NULL;
    il2cpp_runtime_invoke(m_ObjSetHideFlags, o, args, &exc);
}

static void protect_unity_asset(Il2CppObject *o) {
    if (!is_unity_alive(o)) return;
    il2cpp_gchandle_new(o, 1);
    /* HideFlags.HideAndDontSave = 61 (DontUnloadUnusedAsset = 32 included) */
    set_hide_flags(o, 61);
}

static void get_obj_name_utf8(Il2CppObject *o, char *buf, size_t cap) {
    buf[0] = '\0';
    if (!is_unity_alive(o) || !m_ObjGetName) return;
    Il2CppObject *exc = NULL;
    Il2CppString *s = (Il2CppString *)il2cpp_runtime_invoke(m_ObjGetName, o, NULL, &exc);
    if (s && !exc) dvi_utf16_to_utf8(il2cpp_string_chars(s), il2cpp_string_length(s), buf, cap);
}

static void protect_font_subassets(Il2CppObject *tmp) {
    if (!is_unity_alive(tmp)) return;
    if (f_AssetMaterial) {
        Il2CppObject *mat = NULL;
        il2cpp_field_get_value(tmp, f_AssetMaterial, &mat);
        if (is_unity_alive(mat)) protect_unity_asset(mat);
    }
    if (m_FontGetAtlasTextures) {
        Il2CppObject *exc = NULL;
        Il2CppObject *arr = il2cpp_runtime_invoke(m_FontGetAtlasTextures, tmp, NULL, &exc);
        if (arr && !exc) {
            uint32_t n = *(uint32_t *)((char *)arr + DVI_ARRAY_LEN_OFFSET);
            void **items = (void **)((char *)arr + DVI_ARRAY_DATA_OFFSET);
            for (uint32_t i = 0; i < n; i++) {
                if (is_unity_alive((Il2CppObject *)items[i])) protect_unity_asset((Il2CppObject *)items[i]);
            }
        }
    }
}

static int font_is_fully_alive(Il2CppObject *tmp) {
    if (!is_unity_alive(tmp)) return 0;
    if (f_AssetMaterial) {
        Il2CppObject *mat = NULL;
        il2cpp_field_get_value(tmp, f_AssetMaterial, &mat);
        if (!is_unity_alive(mat)) return 0;
    }
    if (m_FontGetAtlasTextures) {
        Il2CppObject *exc = NULL;
        Il2CppObject *arr = il2cpp_runtime_invoke(m_FontGetAtlasTextures, tmp, NULL, &exc);
        if (!arr || exc) return 0;
        uint32_t n = *(uint32_t *)((char *)arr + DVI_ARRAY_LEN_OFFSET);
        void **items = (void **)((char *)arr + DVI_ARRAY_DATA_OFFSET);
        if (n == 0 || !is_unity_alive((Il2CppObject *)items[0])) return 0;
    }
    return 1;
}

static Il2CppObject *alloc_list_for_field(Il2CppFieldInfo *list_field) {
    if (!list_field) return NULL;
    const Il2CppType *ft = il2cpp_field_get_type(list_field);
    Il2CppClass *lc = ft ? il2cpp_class_from_type(ft) : NULL;
    if (!lc) return NULL;
    Il2CppObject *list = il2cpp_object_new(lc);
    if (!list) return NULL;
    Il2CppMethodInfo *ctor = find_method_exact(lc, ".ctor", 0, NULL);
    if (!ctor) return NULL;
    Il2CppObject *exc = NULL;
    il2cpp_runtime_invoke(ctor, list, NULL, &exc);
    return exc ? NULL : list;
}

static Il2CppObject *make_dynamic_tmp_font(const char *path, const char *fallback_family) {
    if (!c_Font || !m_FontCtor || !m_CreateFontAsset) return NULL;
    Il2CppObject *u_font = il2cpp_object_new(c_Font);
    if (!u_font) return NULL;
    il2cpp_gchandle_new(u_font, 1);

    Il2CppObject *exc = NULL;
    il2cpp_runtime_invoke(m_FontCtor, u_font, NULL, &exc);

    int loaded = 0;
    if (path && access(path, R_OK) == 0) {
        typedef void (*PathFn)(Il2CppObject *, Il2CppString *);
        PathFn fn = (PathFn)il2cpp_resolve_icall("UnityEngine.Font::Internal_CreateFontFromPath");
        if (fn) {
            fn(u_font, il2cpp_string_new(path));
            loaded = 1;
        }
    }
    if (!loaded && fallback_family && m_FontInternalCreate) {
        void *args[2] = { u_font, il2cpp_string_new(fallback_family) };
        exc = NULL;
        il2cpp_runtime_invoke(m_FontInternalCreate, NULL, args, &exc);
        if (!exc) loaded = 1;
    }
    if (!loaded) return NULL;

    protect_unity_asset(u_font);
    if (m_DontDestroyOnLoad) {
        void *da[1] = { u_font };
        exc = NULL;
        il2cpp_runtime_invoke(m_DontDestroyOnLoad, NULL, da, &exc);
    }

    void *ca[1] = { u_font };
    exc = NULL;
    Il2CppObject *tmp = il2cpp_runtime_invoke(m_CreateFontAsset, NULL, ca, &exc);
    if (!tmp || exc) {
        logf_("CreateFontAsset(%s) failed exc=%p", path ? path : fallback_family, (void *)exc);
        return NULL;
    }
    protect_unity_asset(tmp);
    if (m_DontDestroyOnLoad) {
        void *da[1] = { tmp };
        exc = NULL;
        il2cpp_runtime_invoke(m_DontDestroyOnLoad, NULL, da, &exc);
    }

    uint8_t add_ok = 0;
    if (m_FontTryAddChars) {
        uint8_t inc_feat = 0;
        void *aa[2] = { il2cpp_string_new(kPrewarmChars), &inc_feat };
        exc = NULL;
        Il2CppObject *r = il2cpp_runtime_invoke(m_FontTryAddChars, tmp, aa, &exc);
        if (r && !exc) add_ok = *(uint8_t *)il2cpp_object_unbox(r);
        void *pa[2] = { il2cpp_string_new(kExtraPunctChars), &inc_feat };
        exc = NULL;
        il2cpp_runtime_invoke(m_FontTryAddChars, tmp, pa, &exc);
    }

    protect_font_subassets(tmp);

    /* Read back atlas dimensions and shader name for diagnostic verification */
    int aw = 0, ah = 0;
    char sname[96] = "?";
    if (f_AssetMaterial && m_MatGetShader) {
        Il2CppObject *mat = NULL;
        il2cpp_field_get_value(tmp, f_AssetMaterial, &mat);
        if (is_unity_alive(mat)) {
            Il2CppObject *sh = il2cpp_runtime_invoke(m_MatGetShader, mat, NULL, &exc);
            if (is_unity_alive(sh)) get_obj_name_utf8(sh, sname, sizeof sname);
        }
    }
    if (m_FontGetAtlasTextures && m_TexGetWidth && m_TexGetHeight) {
        Il2CppObject *arr = il2cpp_runtime_invoke(m_FontGetAtlasTextures, tmp, NULL, &exc);
        if (arr && !exc && *(uint32_t *)((char *)arr + DVI_ARRAY_LEN_OFFSET) > 0) {
            Il2CppObject *tex = ((Il2CppObject **)((char *)arr + DVI_ARRAY_DATA_OFFSET))[0];
            if (is_unity_alive(tex)) {
                Il2CppObject *rw = il2cpp_runtime_invoke(m_TexGetWidth, tex, NULL, &exc);
                Il2CppObject *rh = il2cpp_runtime_invoke(m_TexGetHeight, tex, NULL, &exc);
                if (rw) aw = *(int32_t *)il2cpp_object_unbox(rw);
                if (rh) ah = *(int32_t *)il2cpp_object_unbox(rh);
            }
        }
    }
    const char *label = path ? strrchr(path, '/') : NULL;
    logf_("built TMP_FontAsset '%s' @ %p prewarm=%u atlas=%dx%d shader='%s'",
          label ? label + 1 : (fallback_family ? fallback_family : "?"),
          (void *)tmp, (unsigned)add_ok, aw, ah, sname);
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
    if (!list || !is_unity_alive(item)) return;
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
    if (!is_unity_alive(font_asset) || !g_fonts_ready || !m_FontGetFallbackList) return;
    if (font_asset == g_tmp_sans || font_asset == g_tmp_sans_bold ||
        font_asset == g_tmp_serif || font_asset == g_tmp_serif_bold) {
        return;
    }
    Il2CppObject *exc = NULL;
    Il2CppObject *list = il2cpp_runtime_invoke(m_FontGetFallbackList, font_asset, NULL, &exc);
    if (!list || exc) {
        list = alloc_list_for_field(f_FontFallbackTable);
        if (!list) return;
        if (m_FontSetFallbackList) {
            void *args[1] = { list };
            exc = NULL;
            il2cpp_runtime_invoke(m_FontSetFallbackList, font_asset, args, &exc);
        } else if (f_FontFallbackTable) {
            il2cpp_field_set_value(font_asset, f_FontFallbackTable, list);
        }
    }

    char fname[128];
    get_obj_name_utf8(font_asset, fname, sizeof fname);
    int is_serif = (strstr(fname, "SinaNova") || strstr(fname, "Minion") || strstr(fname, "Serif"));
    int is_bold  = (strstr(fname, "Bold") != NULL);

    if (is_serif) {
        if (is_bold && g_tmp_serif_bold) list_add_unique(list, g_tmp_serif_bold);
        if (g_tmp_serif) list_add_unique(list, g_tmp_serif);
        if (g_tmp_sans)  list_add_unique(list, g_tmp_sans);
    } else {
        if (is_bold && g_tmp_sans_bold) list_add_unique(list, g_tmp_sans_bold);
        if (g_tmp_sans)  list_add_unique(list, g_tmp_sans);
        if (g_tmp_serif) list_add_unique(list, g_tmp_serif);
    }
}

static void ensure_tmp_fonts_ready(void) {
    if (!font_is_fully_alive(g_tmp_sans))
        g_tmp_sans = make_dynamic_tmp_font("/System/Library/Fonts/Supplemental/Arial.ttf", "Arial");
    if (!font_is_fully_alive(g_tmp_sans_bold))
        g_tmp_sans_bold = make_dynamic_tmp_font("/System/Library/Fonts/Supplemental/Arial Bold.ttf", "Arial");
    if (!font_is_fully_alive(g_tmp_serif))
        g_tmp_serif = make_dynamic_tmp_font("/System/Library/Fonts/Supplemental/Georgia.ttf", "Georgia");
    if (!font_is_fully_alive(g_tmp_serif_bold))
        g_tmp_serif_bold = make_dynamic_tmp_font("/System/Library/Fonts/Supplemental/Georgia Bold.ttf", "Georgia");

    g_fonts_ready = (font_is_fully_alive(g_tmp_sans) || font_is_fully_alive(g_tmp_serif)) ? 1 : 0;

    if (g_fonts_ready && !g_fonts_logged && m_FontHasChar) {
        /* Test both uppercase & lowercase problem glyphs: Ơ Ớ Ả Ế Ộ Ọ ệ ộ ế Đ ư (11 chars) */
        static const uint16_t kTestChars[] = {
            0x01A0, 0x1EDA, 0x1EA2, 0x1EBE, 0x1ED8, 0x1ECC,
            0x1EC7, 0x1ED9, 0x1EBF, 0x0110, 0x01B0
        };
        Il2CppObject *probe = is_unity_alive(g_tmp_sans) ? g_tmp_sans : g_tmp_serif;
        int ok_cnt = 0;
        for (int i = 0; i < 11; i++) {
            uint32_t ch = kTestChars[i];
            uint8_t sf = 0, tryadd = 1;
            void *args[3] = { &ch, &sf, &tryadd };
            Il2CppObject *exc = NULL;
            Il2CppObject *r = il2cpp_runtime_invoke(m_FontHasChar, probe, args, &exc);
            if (r && !exc && (*(uint8_t *)il2cpp_object_unbox(r))) ok_cnt++;
        }
        g_vi_glyph_ok = (ok_cnt == 11) ? 1 : 0;
        g_fonts_logged = 1;
        logf_("dynamic VI TMP fonts: sans=%p sans_bold=%p serif=%p serif_bold=%p glyph_test=%d/11",
              (void *)g_tmp_sans, (void *)g_tmp_sans_bold,
              (void *)g_tmp_serif, (void *)g_tmp_serif_bold, ok_cnt);
    }

    /* Protect TMP_Settings singleton so UnloadUnusedAssets does not reset m_fallbackFontAssets */
    if (g_fonts_ready && m_TMPSettingsGetInstance) {
        Il2CppObject *exc = NULL;
        Il2CppObject *settings = il2cpp_runtime_invoke(m_TMPSettingsGetInstance, NULL, NULL, &exc);
        if (is_unity_alive(settings)) {
            int32_t cur_hf = 0;
            if (m_ObjGetHideFlags) {
                Il2CppObject *hf = il2cpp_runtime_invoke(m_ObjGetHideFlags, settings, NULL, &exc);
                if (hf && !exc) cur_hf = *(int32_t *)il2cpp_object_unbox(hf);
            }
            if ((cur_hf & 32) == 0) set_hide_flags(settings, cur_hf | 32);

            if (m_SettingsGetFallback) {
                exc = NULL;
                Il2CppObject *fb = il2cpp_runtime_invoke(m_SettingsGetFallback, NULL, NULL, &exc);
                if (!fb && f_SettingsFallback) {
                    fb = alloc_list_for_field(f_SettingsFallback);
                    if (fb) il2cpp_field_set_value(settings, f_SettingsFallback, fb);
                }
                if (fb) {
                    if (g_tmp_sans)  list_add_unique(fb, g_tmp_sans);
                    if (g_tmp_serif) list_add_unique(fb, g_tmp_serif);
                }
            }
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

/* ------------------------------------------------------------------ Language Menu Injection */
static int is_current_lang_vietnamese(void) {
    if (!f_I2LM_CurrentLang) return __atomic_load_n(&g_vi_enabled, __ATOMIC_ACQUIRE);
    Il2CppString *cur = NULL;
    il2cpp_field_static_get_value(f_I2LM_CurrentLang, &cur);
    if (!cur) return 0;
    return is_vietnamese_name(cur);
}

static Il2CppObject *find_names_language_source_data(void) {
    /* 1. Scan I2.Loc.LocalizationManager.Sources */
    if (f_I2LM_Sources && f_LSD_owner) {
        Il2CppObject *src_list = NULL;
        il2cpp_field_static_get_value(f_I2LM_Sources, &src_list);
        if (src_list) {
            Il2CppClass *lc = il2cpp_object_get_class(src_list);
            Il2CppFieldInfo *fi = lc ? il2cpp_class_get_field_from_name(lc, "_items") : NULL;
            Il2CppFieldInfo *fs = lc ? il2cpp_class_get_field_from_name(lc, "_size") : NULL;
            if (fi && fs) {
                Il2CppArray *arr = NULL;
                int32_t sz = 0;
                il2cpp_field_get_value(src_list, fi, &arr);
                il2cpp_field_get_value(src_list, fs, &sz);
                if (arr && sz > 0) {
                    void **items = (void **)((char *)arr + DVI_ARRAY_DATA_OFFSET);
                    for (int32_t i = 0; i < sz; i++) {
                        Il2CppObject *src = (Il2CppObject *)items[i];
                        if (!src) continue;
                        Il2CppObject *ow = NULL;
                        il2cpp_field_get_value(src, f_LSD_owner, &ow);
                        char nm[128];
                        get_obj_name_utf8(ow, nm, sizeof nm);
                        if (strcmp(nm, "LanguagesNamesLockit") == 0) return src;
                    }
                }
            }
        }
    }

    /* 2. Scan Resources.FindObjectsOfTypeAll(typeof(LanguageSourceAsset)) */
    if (c_I2LSA && m_ResFindAll && m_LSA_GetSourceData) {
        Il2CppObject *to = il2cpp_type_get_object(il2cpp_class_get_type(c_I2LSA));
        if (to) {
            void *args[1] = { to };
            Il2CppObject *exc = NULL;
            Il2CppObject *arr = il2cpp_runtime_invoke(m_ResFindAll, NULL, args, &exc);
            if (arr && !exc) {
                uint32_t n = *(uint32_t *)((char *)arr + DVI_ARRAY_LEN_OFFSET);
                void **items = (void **)((char *)arr + DVI_ARRAY_DATA_OFFSET);
                for (uint32_t i = 0; i < n; i++) {
                    Il2CppObject *lsa = (Il2CppObject *)items[i];
                    char nm[128];
                    get_obj_name_utf8(lsa, nm, sizeof nm);
                    if (strcmp(nm, "LanguagesNamesLockit") == 0) {
                        exc = NULL;
                        Il2CppObject *src = il2cpp_runtime_invoke(m_LSA_GetSourceData, lsa, NULL, &exc);
                        if (src && !exc) return src;
                    }
                }
            }
        }
    }

    /* 3. Load from Resources via non-generic Resources.Load(path, typeof(LanguageSourceAsset)) */
    if (m_ResLoad && c_I2LSA && m_LSA_GetSourceData) {
        Il2CppObject *lsa_type = il2cpp_type_get_object(il2cpp_class_get_type(c_I2LSA));
        if (lsa_type) {
            void *args[2] = { il2cpp_string_new("Lockits/LanguagesNamesLockit"), lsa_type };
            Il2CppObject *exc = NULL;
            Il2CppObject *lsa = il2cpp_runtime_invoke(m_ResLoad, NULL, args, &exc);
            if (is_unity_alive(lsa) && !exc) {
                if (m_ObjGetHideFlags && m_ObjSetHideFlags) {
                    int32_t hf = 0;
                    Il2CppObject *hfr = il2cpp_runtime_invoke(m_ObjGetHideFlags, lsa, NULL, &exc);
                    if (hfr && !exc) hf = *(int32_t *)il2cpp_object_unbox(hfr);
                    if ((hf & 32) == 0) set_hide_flags(lsa, hf | 32);
                }
                il2cpp_gchandle_new(lsa, 1);
                exc = NULL;
                Il2CppObject *src = il2cpp_runtime_invoke(m_LSA_GetSourceData, lsa, NULL, &exc);
                if (src && !exc) return src;
            }
        }
    }
    return NULL;
}

static void reset_language_list_provider_cache(void) {
    if (f_LLP_allLangs)   il2cpp_field_static_set_value(f_LLP_allLangs, NULL);
    if (f_LLP_availLangs) il2cpp_field_static_set_value(f_LLP_availLangs, NULL);
    if (f_LLP_locOpts)    il2cpp_field_static_set_value(f_LLP_locOpts, NULL);
}

static void clear_lang_index_cache(Il2CppObject *src) {
    if (!src || !f_LSD_langCache) return;
    Il2CppObject *dict = NULL;
    il2cpp_field_get_value(src, f_LSD_langCache, &dict);
    if (!dict) return;
    Il2CppClass *dc = il2cpp_object_get_class(dict);
    Il2CppMethodInfo *m_clear = dc ? il2cpp_class_get_method_from_name(dc, "Clear", 0) : NULL;
    if (!m_clear) return;
    Il2CppObject *exc = NULL;
    il2cpp_runtime_invoke(m_clear, dict, NULL, &exc);
}

static int32_t find_lang_idx_in_mLanguages(Il2CppObject *src, const char *name) {
    if (!src || !f_LSD_mLanguages || !f_LD_Name || !name) return -1;
    Il2CppObject *llist = NULL;
    il2cpp_field_get_value(src, f_LSD_mLanguages, &llist);
    if (!llist) return -1;
    Il2CppClass *llc = il2cpp_object_get_class(llist);
    Il2CppFieldInfo *fi = llc ? il2cpp_class_get_field_from_name(llc, "_items") : NULL;
    Il2CppFieldInfo *fs = llc ? il2cpp_class_get_field_from_name(llc, "_size") : NULL;
    if (!fi || !fs) return -1;
    Il2CppArray *larr = NULL;
    int32_t lsz = 0;
    il2cpp_field_get_value(llist, fi, &larr);
    il2cpp_field_get_value(llist, fs, &lsz);
    if (!larr || lsz <= 0) return -1;
    Il2CppObject **items = (Il2CppObject **)((char *)larr + DVI_ARRAY_DATA_OFFSET);
    for (int32_t i = 0; i < lsz; i++) {
        Il2CppObject *ld = items[i];
        if (!ld) continue;
        Il2CppString *nm = NULL;
        il2cpp_field_get_value(ld, f_LD_Name, &nm);
        if (il2cpp_str_equals_ci(nm, name)) return i;
    }
    return -1;
}

static void inject_vietnamese_into_names_source(void) {
    if (!g_str_Vietnamese || !m_LSD_AddLanguage) return;
    Il2CppObject *src = find_names_language_source_data();
    if (!src) {
        if (!g_inject_err_logged) {
            g_inject_err_logged = 1;
            logf_("find_names_language_source_data returned NULL (m_ResLoad=%p c_I2LSA=%p)",
                  (void *)m_ResLoad, (void *)c_I2LSA);
        }
        return;
    }

    int32_t idx = find_lang_idx_in_mLanguages(src, "Vietnamese");
    int added_now = 0;
    if (idx < 0) {
        void *aargs[2] = { g_str_Vietnamese, g_str_vi };
        Il2CppObject *exc = NULL;
        il2cpp_runtime_invoke(m_LSD_AddLanguage, src, aargs, &exc);
        if (exc) {
            logf_("AddLanguage(Vietnamese, vi) exc=%p", (void *)exc);
            return;
        }
        /* AddLanguage caches -1 inside languagesIndicesCache before appending; clear it immediately */
        clear_lang_index_cache(src);
        idx = find_lang_idx_in_mLanguages(src, "Vietnamese");
        added_now = 1;
    }
    if (idx < 0) {
        if (!g_inject_err_logged) {
            g_inject_err_logged = 1;
            logf_("inject Vietnamese failed: not found in mLanguages after AddLanguage");
        }
        return;
    }
    clear_lang_index_cache(src);
    __atomic_store_n(&g_vi_lang_index, idx, __ATOMIC_RELEASE);

    /* Ensure LanguageData.Flags is enabled (0) */
    if (f_LSD_mLanguages && f_LD_Flags) {
        Il2CppObject *llist = NULL;
        il2cpp_field_get_value(src, f_LSD_mLanguages, &llist);
        if (llist) {
            Il2CppClass *llc = il2cpp_object_get_class(llist);
            Il2CppFieldInfo *fi = llc ? il2cpp_class_get_field_from_name(llc, "_items") : NULL;
            Il2CppFieldInfo *fs = llc ? il2cpp_class_get_field_from_name(llc, "_size") : NULL;
            Il2CppArray *larr = NULL;
            int32_t lsz = 0;
            if (fi && fs) {
                il2cpp_field_get_value(llist, fi, &larr);
                il2cpp_field_get_value(llist, fs, &lsz);
                if (larr && idx < lsz) {
                    Il2CppObject *ld = ((Il2CppObject **)((char *)larr + DVI_ARRAY_DATA_OFFSET))[idx];
                    if (ld) {
                        uint8_t fl = 0;
                        il2cpp_field_set_value(ld, f_LD_Flags, &fl);
                    }
                }
            }
        }
    }

    /* Set LANGUAGE_NAME[idx] = "Tiếng Việt" */
    if (f_LSD_mTerms && f_TD_Term && f_TD_Languages && g_str_TiengViet) {
        Il2CppObject *tlist = NULL;
        il2cpp_field_get_value(src, f_LSD_mTerms, &tlist);
        if (tlist) {
            Il2CppClass *tlc = il2cpp_object_get_class(tlist);
            Il2CppFieldInfo *ti = tlc ? il2cpp_class_get_field_from_name(tlc, "_items") : NULL;
            Il2CppFieldInfo *ts = tlc ? il2cpp_class_get_field_from_name(tlc, "_size") : NULL;
            Il2CppArray *tarr = NULL;
            int32_t tsz = 0;
            if (ti && ts) {
                il2cpp_field_get_value(tlist, ti, &tarr);
                il2cpp_field_get_value(tlist, ts, &tsz);
                if (tarr && tsz > 0) {
                    void **terms = (void **)((char *)tarr + DVI_ARRAY_DATA_OFFSET);
                    for (int32_t i = 0; i < tsz; i++) {
                        Il2CppObject *td = (Il2CppObject *)terms[i];
                        if (!td) continue;
                        Il2CppString *tn = NULL;
                        il2cpp_field_get_value(td, f_TD_Term, &tn);
                        if (!il2cpp_str_equals_ascii(tn, "LANGUAGE_NAME")) continue;

                        Il2CppArray *langs = NULL;
                        il2cpp_field_get_value(td, f_TD_Languages, &langs);
                        uint32_t llen = langs ? il2cpp_array_length(langs) : 0;
                        if ((int32_t)llen <= idx && c_String) {
                            Il2CppArray *nlangs = il2cpp_array_new(c_String, (uintptr_t)(idx + 1));
                            if (nlangs) {
                                Il2CppString **src_e = langs ? (Il2CppString **)((char *)langs + DVI_ARRAY_DATA_OFFSET) : NULL;
                                Il2CppString **dst_e = (Il2CppString **)((char *)nlangs + DVI_ARRAY_DATA_OFFSET);
                                for (uint32_t k = 0; k < llen; k++) dst_e[k] = src_e[k];
                                il2cpp_field_set_value(td, f_TD_Languages, nlangs);
                                langs = nlangs;
                                llen = (uint32_t)(idx + 1);
                            }
                        }
                        if (langs && (uint32_t)idx < llen) {
                            Il2CppString **dst_e = (Il2CppString **)((char *)langs + DVI_ARRAY_DATA_OFFSET);
                            dst_e[idx] = g_str_TiengViet;
                        }
                        break;
                    }
                }
            }
        }
    }

    if (m_LSD_UpdateDict) {
        uint8_t force = 1;
        void *uargs[1] = { &force };
        Il2CppObject *exc = NULL;
        il2cpp_runtime_invoke(m_LSD_UpdateDict, src, uargs, &exc);
    }
    clear_lang_index_cache(src);

    if (added_now) reset_language_list_provider_cache();

    if (!g_inject_logged) {
        g_inject_logged = 1;
        logf_("injected Vietnamese into LanguagesNamesLockit at index=%d", idx);
    }
}

/* ------------------------------------------------------------------ Term Dumper (env-gated) */
static void try_dump_lockits(void) {
    if (!g_dump_path[0] || g_dumped) return;
    if (!f_I2LM_Sources || !f_LSD_mTerms || !f_TD_Term || !f_TD_Languages) return;

    Il2CppObject *src_list = NULL;
    il2cpp_field_static_get_value(f_I2LM_Sources, &src_list);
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

    long total_terms = 0;
    void **sources = (void **)((char *)sarr + DVI_ARRAY_DATA_OFFSET);
    for (int32_t si = 0; si < ssz; si++) {
        Il2CppObject *src = (Il2CppObject *)sources[si];
        if (!src) continue;
        Il2CppObject *tlist = NULL;
        il2cpp_field_get_value(src, f_LSD_mTerms, &tlist);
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

    for (int32_t si = 0; si < ssz; si++) {
        Il2CppObject *src = (Il2CppObject *)sources[si];
        if (!src) continue;
        snprintf(sname, sizeof sname, "Source%d", si);
        if (f_LSD_owner) {
            Il2CppObject *ow = NULL;
            il2cpp_field_get_value(src, f_LSD_owner, &ow);
            if (is_unity_alive(ow)) get_obj_name_utf8(ow, sname, sizeof sname);
        }
        Il2CppObject *tlist = NULL;
        il2cpp_field_get_value(src, f_LSD_mTerms, &tlist);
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
            il2cpp_field_get_value(td, f_TD_Term, &tstr);
            il2cpp_field_get_value(td, f_TD_Languages, &larr);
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
static void  (*o_FontAwake)(void *self, const void *mi);
static void *(*o_GetLocalizedTMPFont)(Il2CppString *term, const void *mi);
static void  (*o_UGUI_DoLocalize)(void *self, void *cmp, Il2CppString *mainTrans, Il2CppString *secTrans, const void *mi);
static void  (*o_Label_DoLocalize)(void *self, void *cmp, Il2CppString *mainTrans, Il2CppString *secTrans, const void *mi);

static void  (*o_LLP_Init)(const void *mi);
static uint8_t (*o_I2LM_HasLanguage)(Il2CppString *lang, uint8_t allowDiscard, uint8_t init, uint8_t skipDis, const void *mi);
static Il2CppString *(*o_I2LM_GetLangCode)(Il2CppString *lang, const void *mi);
static Il2CppString *(*o_I2LM_GetSupLang)(Il2CppString *lang, uint8_t ignoreDis, const void *mi);
static void  (*o_I2LM_SetLangAndCode)(Il2CppString *langName, Il2CppString *langCode, uint8_t remember, uint8_t force, const void *mi);
static Il2CppString *(*o_ABM_GetFontBundleName)(Il2CppString *lang, const void *mi);
static Il2CppString *(*o_ABM_GetImageBundleName)(Il2CppString *lang, const void *mi);
static Il2CppString *(*o_ABM_GetLockitBundleName)(Il2CppString *lang, const void *mi);
static void  (*o_ABM_LoadBundles)(void *self, Il2CppString *lang, const void *mi);
static void  (*o_ABM_UnloadBundle)(void *self, Il2CppString *lang, uint8_t immediate, const void *mi);
static Il2CppString *(*o_SP_GetLanguageName)(const void *mi);
static void  (*o_LSO_InitDropdown)(void *self, const void *mi);
static void  (*o_SLO_InitDropdown)(void *self, const void *mi);

static int want_vietnamese_for(Il2CppString *overrideLang) {
    if (overrideLang && il2cpp_string_length(overrideLang) > 0) {
        return is_vietnamese_name(overrideLang);
    }
    return is_current_lang_vietnamese();
}

static uint8_t hk_LSD_TryGetTranslation(void *self, Il2CppString *term, Il2CppString **out_trans,
                                        Il2CppString *overrideLang, Il2CppString *overrideSpec,
                                        uint8_t skipDisabled, uint8_t allowCat, const void *mi) {
    int want_vi = want_vietnamese_for(overrideLang);
    if (!want_vi) {
        return o_LSD_TryGetTranslation
            ? o_LSD_TryGetTranslation(self, term, out_trans, overrideLang, overrideSpec, skipDisabled, allowCat, mi)
            : 0;
    }

    if (term && il2cpp_str_equals_ascii(term, "LANGUAGE_NAME") && g_str_TiengViet) {
        if (out_trans) *out_trans = g_str_TiengViet;
        g_lsd_replaced = 1;
        return 1;
    }

    Il2CppString *lookup_lang = g_str_English ? g_str_English : overrideLang;
    uint8_t ok = o_LSD_TryGetTranslation
        ? o_LSD_TryGetTranslation(self, term, out_trans, lookup_lang, overrideSpec, skipDisabled, allowCat, mi)
        : 0;

    if (ok && out_trans && *out_trans) {
        const uint16_t *tc = term ? il2cpp_string_chars(term) : NULL;
        uint32_t tl = term ? (uint32_t)il2cpp_string_length(term) : 0;
        const uint16_t *ec = il2cpp_string_chars(*out_trans);
        uint32_t el = (uint32_t)il2cpp_string_length(*out_trans);

        uint32_t vlen = 0;
        int from_custom = 0;
        const uint16_t *vi = dvi_dict_lookup(tc, tl, ec, el, &vlen, &from_custom);
        if (vi && vlen > 0) {
            Il2CppString *ns = il2cpp_string_new_utf16(vi, (int32_t)vlen);
            if (ns) {
                *out_trans = ns;
                g_lsd_replaced = 1;
                __atomic_add_fetch(&g_hits, 1, __ATOMIC_RELAXED);
                if (from_custom) __atomic_add_fetch(&g_custom_hits, 1, __ATOMIC_RELAXED);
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

    int want_vi = want_vietnamese_for(overrideLang);
    if (want_vi && term && il2cpp_str_equals_ascii(term, "LANGUAGE_NAME") && g_str_TiengViet) {
        if (out_trans) *out_trans = g_str_TiengViet;
        return 1;
    }

    int top = (g_lm_depth == 0);
    if (top) g_lsd_replaced = 0;
    g_lm_depth++;
    uint8_t ok = o_LM_TryGetTranslation
        ? o_LM_TryGetTranslation(term, out_trans, fixRTL, maxRTL, ignRTLNum, applyParams, localRoot, overrideLang, allowLocParams, mi)
        : 0;
    g_lm_depth--;

    if (top && want_vi && !g_lsd_replaced && out_trans) {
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

static void attach_target_font(void *target_self, Il2CppFieldInfo *f_target) {
    if (!target_self || !f_target || !f_TMPText_fontAsset || !g_fonts_ready) return;
    Il2CppObject *tmp_text = NULL;
    il2cpp_field_get_value((Il2CppObject *)target_self, f_target, &tmp_text);
    if (!is_unity_alive(tmp_text)) return;
    Il2CppObject *fa = NULL;
    il2cpp_field_get_value(tmp_text, f_TMPText_fontAsset, &fa);
    if (fa) attach_fallbacks_to_font(fa);
}

static void hk_UGUI_DoLocalize(void *self, void *cmp, Il2CppString *mainTrans, Il2CppString *secTrans, const void *mi) {
    if (o_UGUI_DoLocalize) o_UGUI_DoLocalize(self, cmp, mainTrans, secTrans, mi);
    attach_target_font(self, f_LocalizeTarget_UGUI);
}

static void hk_Label_DoLocalize(void *self, void *cmp, Il2CppString *mainTrans, Il2CppString *secTrans, const void *mi) {
    if (o_Label_DoLocalize) o_Label_DoLocalize(self, cmp, mainTrans, secTrans, mi);
    attach_target_font(self, f_LocalizeTarget_Label);
}

static void hk_LLP_Init(const void *mi) {
    inject_vietnamese_into_names_source();
    if (o_LLP_Init) o_LLP_Init(mi);
}

static uint8_t hk_I2LM_HasLanguage(Il2CppString *lang, uint8_t allowDiscard, uint8_t init, uint8_t skipDis, const void *mi) {
    if (is_vietnamese_name(lang)) return 1;
    return o_I2LM_HasLanguage ? o_I2LM_HasLanguage(lang, allowDiscard, init, skipDis, mi) : 0;
}

static Il2CppString *hk_I2LM_GetLangCode(Il2CppString *lang, const void *mi) {
    if (is_vietnamese_name(lang) && g_str_vi) return g_str_vi;
    return o_I2LM_GetLangCode ? o_I2LM_GetLangCode(lang, mi) : NULL;
}

static Il2CppString *hk_I2LM_GetSupLang(Il2CppString *lang, uint8_t ignoreDis, const void *mi) {
    if (is_vietnamese_name(lang) && g_str_Vietnamese) return g_str_Vietnamese;
    return o_I2LM_GetSupLang ? o_I2LM_GetSupLang(lang, ignoreDis, mi) : NULL;
}

static void hk_I2LM_SetLangAndCode(Il2CppString *langName, Il2CppString *langCode, uint8_t remember, uint8_t force, const void *mi) {
    int to_vi = is_vietnamese_name(langName);
    if (to_vi) {
        if (g_str_Vietnamese) langName = g_str_Vietnamese;
        if (g_str_vi) langCode = g_str_vi;
    }
    __atomic_store_n(&g_vi_enabled, to_vi ? 1 : 0, __ATOMIC_RELEASE);
    if (o_I2LM_SetLangAndCode) o_I2LM_SetLangAndCode(langName, langCode, remember, force, mi);
    ensure_tmp_fonts_ready();
}

static Il2CppString *hk_ABM_GetFontBundleName(Il2CppString *lang, const void *mi) {
    if (is_vietnamese_name(lang) && g_str_English) lang = g_str_English;
    return o_ABM_GetFontBundleName ? o_ABM_GetFontBundleName(lang, mi) : NULL;
}

static Il2CppString *hk_ABM_GetImageBundleName(Il2CppString *lang, const void *mi) {
    if (is_vietnamese_name(lang) && g_str_English) lang = g_str_English;
    return o_ABM_GetImageBundleName ? o_ABM_GetImageBundleName(lang, mi) : NULL;
}

static Il2CppString *hk_ABM_GetLockitBundleName(Il2CppString *lang, const void *mi) {
    if (is_vietnamese_name(lang) && g_str_English) lang = g_str_English;
    return o_ABM_GetLockitBundleName ? o_ABM_GetLockitBundleName(lang, mi) : NULL;
}

static void hk_ABM_LoadBundles(void *self, Il2CppString *lang, const void *mi) {
    if (is_vietnamese_name(lang) && g_str_English) lang = g_str_English;
    if (o_ABM_LoadBundles) o_ABM_LoadBundles(self, lang, mi);
    ensure_tmp_fonts_ready();
}

static void hk_ABM_UnloadBundle(void *self, Il2CppString *lang, uint8_t immediate, const void *mi) {
    /* Never unload English or Vietnamese AssetBundles when switching languages */
    if (is_vietnamese_name(lang) || il2cpp_str_equals_ci(lang, "English")) return;
    if (o_ABM_UnloadBundle) o_ABM_UnloadBundle(self, lang, immediate, mi);
}

static Il2CppString *hk_SP_GetLanguageName(const void *mi) {
    int32_t vi_idx = __atomic_load_n(&g_vi_lang_index, __ATOMIC_ACQUIRE);
    if (vi_idx >= 0 && m_SP_GetLangIdx && g_str_Vietnamese) {
        Il2CppObject *exc = NULL;
        Il2CppObject *r = il2cpp_runtime_invoke(m_SP_GetLangIdx, NULL, NULL, &exc);
        if (r && !exc && *(int32_t *)il2cpp_object_unbox(r) == vi_idx) {
            return g_str_Vietnamese;
        }
    }
    return o_SP_GetLanguageName ? o_SP_GetLanguageName(mi) : NULL;
}

static void hk_LSO_InitDropdown(void *self, const void *mi) {
    inject_vietnamese_into_names_source();
    ensure_tmp_fonts_ready();
    if (o_LSO_InitDropdown) o_LSO_InitDropdown(self, mi);
}

static void hk_SLO_InitDropdown(void *self, const void *mi) {
    inject_vietnamese_into_names_source();
    ensure_tmp_fonts_ready();
    if (o_SLO_InitDropdown) o_SLO_InitDropdown(self, mi);
}

/* ------------------------------------------------------------------ Options Dropdown Sync & Hotkey */
static void refresh_live_dropdowns(int reinit_options) {
    if (!c_LocSettingsOpt || !m_ResFindAll) return;
    Il2CppObject *to = il2cpp_type_get_object(il2cpp_class_get_type(c_LocSettingsOpt));
    if (!to) return;
    void *args[1] = { to };
    Il2CppObject *exc = NULL;
    Il2CppObject *arr = il2cpp_runtime_invoke(m_ResFindAll, NULL, args, &exc);
    if (!arr || exc) return;
    uint32_t n = *(uint32_t *)((char *)arr + DVI_ARRAY_LEN_OFFSET);
    void **items = (void **)((char *)arr + DVI_ARRAY_DATA_OFFSET);
    for (uint32_t i = 0; i < n; i++) {
        Il2CppObject *lso = (Il2CppObject *)items[i];
        if (!is_unity_alive(lso)) continue;
        if (reinit_options && m_LSO_InitDropdown) {
            exc = NULL;
            il2cpp_runtime_invoke(m_LSO_InitDropdown, lso, NULL, &exc);
        }
        if (m_LSO_UpdateSel) {
            exc = NULL;
            il2cpp_runtime_invoke(m_LSO_UpdateSel, lso, NULL, &exc);
        }
    }
}

static void apply_language_selection(int to_vi, int reinit_dropdowns) {
    inject_vietnamese_into_names_source();
    ensure_tmp_fonts_ready();

    int32_t vi_idx = __atomic_load_n(&g_vi_lang_index, __ATOMIC_ACQUIRE);
    int32_t target_idx = (to_vi && vi_idx >= 0) ? vi_idx : 0;
    Il2CppString *target_name = to_vi ? g_str_Vietnamese : g_str_English;

    if (m_LLP_SaveLang && g_str_Language) {
        void *sargs[2] = { g_str_Language, &target_idx };
        Il2CppObject *exc = NULL;
        il2cpp_runtime_invoke(m_LLP_SaveLang, NULL, sargs, &exc);
        if (m_SP_ImmediateSave) {
            exc = NULL;
            il2cpp_runtime_invoke(m_SP_ImmediateSave, NULL, NULL, &exc);
        }
    }
    if (m_CustLM_SetLang && target_name) {
        void *largs[1] = { target_name };
        Il2CppObject *exc = NULL;
        il2cpp_runtime_invoke(m_CustLM_SetLang, NULL, largs, &exc);
    }
    if (m_I2LM_LocalizeAll) {
        uint8_t force = 1;
        void *aargs[1] = { &force };
        Il2CppObject *exc = NULL;
        il2cpp_runtime_invoke(m_I2LM_LocalizeAll, NULL, aargs, &exc);
    }
    ensure_tmp_fonts_ready();
    refresh_live_dropdowns(reinit_dropdowns);

    __atomic_store_n(&g_vi_enabled, to_vi ? 1 : 0, __ATOMIC_RELEASE);
}

void dvi_on_toggle_hotkey(void) {
    int to_vi = !is_current_lang_vietnamese();
    g_first_init_done = 1;
    apply_language_selection(to_vi, 1);
    save_ini();
    logf_("hotkey toggle: language -> %s (vi_idx=%d)",
          to_vi ? "Vietnamese" : "English", __atomic_load_n(&g_vi_lang_index, __ATOMIC_ACQUIRE));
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
        "  \"vi_lang_index\": %d,\n"
        "  \"hooks_ok\": %d,\n"
        "  \"hooks_total\": %d,\n"
        "  \"fonts_ready\": %d,\n"
        "  \"vi_glyph_test_5of5\": %d,\n"
        "  \"vi_glyph_test_11of11\": %d,\n"
        "  \"dict\": { \"builtin_key\": %u, \"builtin_en\": %u, \"custom_key\": %u, \"custom_en\": %u, \"custom_files\": %u },\n"
        "  \"counters\": { \"hits\": %ld, \"misses\": %ld, \"custom_hits\": %ld },\n"
        "  \"dropdown\": { \"count\": %d, \"value\": %d, \"has_tieng_viet\": %d },\n"
        "  \"dumped_lockits\": %d\n"
        "}\n",
        DVI_VERSION, is_current_lang_vietnamese(),
        __atomic_load_n(&g_vi_lang_index, __ATOMIC_ACQUIRE),
        g_hooks_ok, g_hooks_total, g_fonts_ready, g_vi_glyph_ok, g_vi_glyph_ok,
        ds.builtin_key_count, ds.builtin_en_count, ds.custom_key_count, ds.custom_en_count, ds.custom_files_loaded,
        __atomic_load_n(&g_hits, __ATOMIC_RELAXED),
        __atomic_load_n(&g_misses, __ATOMIC_RELAXED),
        __atomic_load_n(&g_custom_hits, __ATOMIC_RELAXED),
        g_dd_count, g_dd_value, g_dd_has_vi,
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

static void resolve_types_and_members(void) {
    c_I2LM  = find_class_in("l2Localization.dll", "I2.Loc", "LocalizationManager");
    c_I2LSD = find_class_in("l2Localization.dll", "I2.Loc", "LanguageSourceData");
    c_I2LSA = find_class_in("l2Localization.dll", "I2.Loc", "LanguageSourceAsset");
    c_I2TD  = find_class_in("l2Localization.dll", "I2.Loc", "TermData");
    c_I2RM  = find_class_in("l2Localization.dll", "I2.Loc", "ResourceManager");
    c_I2LD  = find_class_in("l2Localization.dll", "I2.Loc", "LanguageData");
    c_I2ABM = find_class_in("Assembly-CSharp.dll", "I2.Loc", "LocalizationAssetBundlesManager");

    c_Font         = find_class_in("UnityEngine.TextRenderingModule.dll", "UnityEngine", "Font");
    c_TMPFontAsset = find_class_in("Unity.TextMeshPro.dll", "TMPro", "TMP_FontAsset");
    c_TMPAsset     = find_class_in("Unity.TextMeshPro.dll", "TMPro", "TMP_Asset");
    c_TMPSettings  = find_class_in("Unity.TextMeshPro.dll", "TMPro", "TMP_Settings");
    c_TMPText      = find_class_in("Unity.TextMeshPro.dll", "TMPro", "TMP_Text");
    c_Resources    = find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Resources");
    c_UnityObj     = find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Object");
    c_Texture      = find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Texture");
    c_Material     = find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Material");
    c_String       = find_class_in("mscorlib.dll", "System", "String");

    c_LLP               = find_class_in("Assembly-CSharp.dll", "", "LanguageListProvider");
    c_CustLM            = find_class_in("Assembly-CSharp.dll", "LocalizationCustomSystem", "LocalizationManager");
    c_LocSettingsOpt    = find_class_in("Assembly-CSharp.dll", "LocalizationCustomSystem", "LocalizationSettingsOption");
    c_SwitchLocOpt      = find_class_in("Assembly-CSharp.dll", "LocalizationCustomSystem", "SwitchableLocalizationSettingsOption");
    c_SettingsPersister = find_class_in("Assembly-CSharp.dll", "", "SettingsPersister");

    f_AssetMaterial     = il2cpp_class_get_field_from_name(c_TMPAsset ? c_TMPAsset : c_TMPFontAsset, "material");
    f_FontFallbackTable = c_TMPFontAsset ? il2cpp_class_get_field_from_name(c_TMPFontAsset, "m_FallbackFontAssetTable") : NULL;
    f_SettingsFallback  = c_TMPSettings ? il2cpp_class_get_field_from_name(c_TMPSettings, "m_fallbackFontAssets") : NULL;
    f_TMPText_fontAsset = c_TMPText ? il2cpp_class_get_field_from_name(c_TMPText, "m_fontAsset") : NULL;

    f_I2LM_CurrentLang  = c_I2LM ? il2cpp_class_get_field_from_name(c_I2LM, "mCurrentLanguage") : NULL;
    f_I2LM_Sources      = c_I2LM ? il2cpp_class_get_field_from_name(c_I2LM, "Sources") : NULL;
    f_LSD_owner         = c_I2LSD ? il2cpp_class_get_field_from_name(c_I2LSD, "owner") : NULL;
    f_LSD_mTerms        = c_I2LSD ? il2cpp_class_get_field_from_name(c_I2LSD, "mTerms") : NULL;
    f_LSD_mLanguages    = c_I2LSD ? il2cpp_class_get_field_from_name(c_I2LSD, "mLanguages") : NULL;
    f_LSD_langCache     = c_I2LSD ? il2cpp_class_get_field_from_name(c_I2LSD, "languagesIndicesCache") : NULL;
    f_TD_Term           = c_I2TD ? il2cpp_class_get_field_from_name(c_I2TD, "Term") : NULL;
    f_TD_Languages      = c_I2TD ? il2cpp_class_get_field_from_name(c_I2TD, "Languages") : NULL;
    f_LD_Flags          = c_I2LD ? il2cpp_class_get_field_from_name(c_I2LD, "Flags") : NULL;
    f_LD_Name           = c_I2LD ? il2cpp_class_get_field_from_name(c_I2LD, "Name") : NULL;

    f_LLP_allLangs      = c_LLP ? il2cpp_class_get_field_from_name(c_LLP, "allLanguages") : NULL;
    f_LLP_availLangs    = c_LLP ? il2cpp_class_get_field_from_name(c_LLP, "availableLanguages") : NULL;
    f_LLP_locOpts       = c_LLP ? il2cpp_class_get_field_from_name(c_LLP, "localizationOptions") : NULL;

    m_FontCtor              = find_method_exact(c_Font, ".ctor", 0, NULL);
    m_FontInternalCreate    = find_method_exact(c_Font, "Internal_CreateFont", 2, NULL);
    m_CreateFontAsset       = find_method_exact(c_TMPFontAsset, "CreateFontAsset", 1, NULL);
    m_TMPSettingsGetInstance = find_method_exact(c_TMPSettings, "get_instance", 0, NULL);
    m_SettingsGetFallback   = find_method_exact(c_TMPSettings, "get_fallbackFontAssets", 0, NULL);
    m_DontDestroyOnLoad     = find_method_exact(c_UnityObj, "DontDestroyOnLoad", 1, NULL);
    m_ObjSetHideFlags       = find_method_exact(c_UnityObj, "set_hideFlags", 1, NULL);
    m_ObjGetHideFlags       = find_method_exact(c_UnityObj, "get_hideFlags", 0, NULL);
    m_ObjIsAlive            = find_method_exact(c_UnityObj, "IsNativeObjectAlive", 1, NULL);
    m_ObjGetName            = find_method_exact(c_UnityObj, "get_name", 0, NULL);
    m_ResFindAll            = find_method_exact(c_Resources, "FindObjectsOfTypeAll", 1, "System.Type");
    m_ResLoad               = find_method_exact(c_Resources, "Load", 2, "System.String");
    m_MatGetShader          = find_method_exact(c_Material, "get_shader", 0, NULL);
    m_TexGetWidth           = find_method_exact(c_Texture, "get_width", 0, NULL);
    m_TexGetHeight          = find_method_exact(c_Texture, "get_height", 0, NULL);
    m_FontGetFallbackList   = find_method_exact(c_TMPFontAsset, "get_fallbackFontAssetTable", 0, NULL);
    m_FontSetFallbackList   = find_method_exact(c_TMPFontAsset, "set_fallbackFontAssetTable", 1, NULL);
    m_FontGetAtlasTextures  = find_method_exact(c_TMPFontAsset, "get_atlasTextures", 0, NULL);
    m_FontHasChar           = find_method_exact(c_TMPFontAsset, "HasCharacter", 3, NULL);
    m_FontTryAddChars       = find_method_exact(c_TMPFontAsset, "TryAddCharacters", 2, "System.String");

    m_LSD_AddLanguage       = find_method_exact(c_I2LSD, "AddLanguage", 2, NULL);
    m_LSD_UpdateDict        = find_method_exact(c_I2LSD, "UpdateDictionary", 1, NULL);
    m_LSA_GetSourceData     = find_method_exact(c_I2LSA, "get_SourceData", 0, NULL);
    m_I2LM_LocalizeAll      = find_method_exact(c_I2LM, "LocalizeAll", 1, NULL);
    m_LLP_SaveLang          = find_method_exact(c_LLP, "SaveLanguage", 2, NULL);
    m_LLP_GetSavedLang      = find_method_exact(c_LLP, "GetSavedLanguage", 1, NULL);
    m_CustLM_SetLang        = find_method_exact(c_CustLM, "SetLanguage", 1, NULL);
    m_LSO_InitDropdown      = find_method_exact(c_LocSettingsOpt, "InitializeDropdownOptions", 0, NULL);
    m_LSO_UpdateSel         = find_method_exact(c_LocSettingsOpt, "UpdateDropdownSelection", 0, NULL);
    m_SP_GetLangIdx         = find_method_exact(c_SettingsPersister, "GetLanguageIndex", 0, NULL);
    m_SP_ImmediateSave      = find_method_exact(c_SettingsPersister, "ImmediateSave", 0, NULL);

    g_str_Vietnamese = make_pinned_str("Vietnamese");
    g_str_English    = make_pinned_str("English");
    g_str_vi         = make_pinned_str("vi");
    g_str_TiengViet  = make_pinned_str("Ti\xe1\xba\xbfng Vi\xe1\xbb\x87t"); /* "Tiếng Việt" */
    g_str_Language   = make_pinned_str("Language");
}

static int lobby_options_ready(void) {
    if (!c_LocSettingsOpt || !m_ResFindAll) return 0;
    Il2CppObject *to = il2cpp_type_get_object(il2cpp_class_get_type(c_LocSettingsOpt));
    if (!to) return 0;
    void *args[1] = { to };
    Il2CppObject *exc = NULL;
    Il2CppObject *arr = il2cpp_runtime_invoke(m_ResFindAll, NULL, args, &exc);
    if (!arr || exc) return 0;
    return *(uint32_t *)((char *)arr + DVI_ARRAY_LEN_OFFSET) > 0;
}

static void setup_on_main(void *ctx) {
    (void)ctx;
    resolve_types_and_members();

    Il2CppClass *c_LU   = find_class_in("Assembly-CSharp.dll", "LocalizationCustomSystem", "LocalizationUtils");
    Il2CppClass *c_UGUI = find_class_in("l2Localization.dll", "I2.Loc", "LocalizeTarget_TextMeshPro_UGUI");
    Il2CppClass *c_Lbl  = find_class_in("l2Localization.dll", "I2.Loc", "LocalizeTarget_TextMeshPro_Label");
    f_LocalizeTarget_UGUI  = c_UGUI ? il2cpp_class_get_field_from_name(c_UGUI, "mTarget") : NULL;
    f_LocalizeTarget_Label = c_Lbl  ? il2cpp_class_get_field_from_name(c_Lbl, "mTarget") : NULL;

    install_hook_m(find_method_exact(c_I2LSD, "TryGetTranslation", 6, NULL),
                   "I2.Loc.LanguageSourceData.TryGetTranslation", (void *)hk_LSD_TryGetTranslation, (void **)&o_LSD_TryGetTranslation);
    install_hook_m(find_method_exact(c_I2LM, "TryGetTranslation", 9, NULL),
                   "I2.Loc.LocalizationManager.TryGetTranslation", (void *)hk_LM_TryGetTranslation, (void **)&o_LM_TryGetTranslation);
    install_hook_m(find_method_exact(c_TMPFontAsset, "Awake", 0, NULL),
                   "TMPro.TMP_FontAsset.Awake", (void *)hk_FontAwake, (void **)&o_FontAwake);
    install_hook_m(find_method_exact(c_LU, "GetLocalizedTMPFont", 1, NULL),
                   "LocalizationUtils.GetLocalizedTMPFont", (void *)hk_GetLocalizedTMPFont, (void **)&o_GetLocalizedTMPFont);
    install_hook_m(find_method_exact(c_UGUI, "DoLocalize", 3, NULL),
                   "LocalizeTarget_TextMeshPro_UGUI.DoLocalize", (void *)hk_UGUI_DoLocalize, (void **)&o_UGUI_DoLocalize);
    install_hook_m(find_method_exact(c_Lbl, "DoLocalize", 3, NULL),
                   "LocalizeTarget_TextMeshPro_Label.DoLocalize", (void *)hk_Label_DoLocalize, (void **)&o_Label_DoLocalize);

    /* Language menu & bundle redirection hooks */
    install_hook_m(find_method_exact(c_LLP, "Init", 0, NULL),
                   "LanguageListProvider.Init", (void *)hk_LLP_Init, (void **)&o_LLP_Init);
    install_hook_m(find_method_exact(c_I2LM, "HasLanguage", 4, NULL),
                   "I2.Loc.LocalizationManager.HasLanguage", (void *)hk_I2LM_HasLanguage, (void **)&o_I2LM_HasLanguage);
    install_hook_m(find_method_exact(c_I2LM, "GetLanguageCode", 1, NULL),
                   "I2.Loc.LocalizationManager.GetLanguageCode", (void *)hk_I2LM_GetLangCode, (void **)&o_I2LM_GetLangCode);
    install_hook_m(find_method_exact(c_I2LM, "GetSupportedLanguage", 2, NULL),
                   "I2.Loc.LocalizationManager.GetSupportedLanguage", (void *)hk_I2LM_GetSupLang, (void **)&o_I2LM_GetSupLang);
    install_hook_m(find_method_exact(c_I2LM, "SetLanguageAndCode", 4, NULL),
                   "I2.Loc.LocalizationManager.SetLanguageAndCode", (void *)hk_I2LM_SetLangAndCode, (void **)&o_I2LM_SetLangAndCode);

    install_hook_m(find_method_exact(c_I2ABM, "GetAssetBundleNameForFontBundle", 1, NULL),
                   "LocalizationAssetBundlesManager.GetAssetBundleNameForFontBundle", (void *)hk_ABM_GetFontBundleName, (void **)&o_ABM_GetFontBundleName);
    install_hook_m(find_method_exact(c_I2ABM, "GetAssetBundleNameForImageBundle", 1, NULL),
                   "LocalizationAssetBundlesManager.GetAssetBundleNameForImageBundle", (void *)hk_ABM_GetImageBundleName, (void **)&o_ABM_GetImageBundleName);
    install_hook_m(find_method_exact(c_I2ABM, "GetAssetBundleNameForLockitBundle", 1, NULL),
                   "LocalizationAssetBundlesManager.GetAssetBundleNameForLockitBundle", (void *)hk_ABM_GetLockitBundleName, (void **)&o_ABM_GetLockitBundleName);
    install_hook_m(find_method_exact(c_I2ABM, "LoadBundlesForLanguage", 1, NULL),
                   "LocalizationAssetBundlesManager.LoadBundlesForLanguage", (void *)hk_ABM_LoadBundles, (void **)&o_ABM_LoadBundles);
    install_hook_m(find_method_exact(c_I2ABM, "UnloadBundleForLanguage", 2, NULL),
                   "LocalizationAssetBundlesManager.UnloadBundleForLanguage", (void *)hk_ABM_UnloadBundle, (void **)&o_ABM_UnloadBundle);

    install_hook_m(find_method_exact(c_SettingsPersister, "GetLanguageName", 0, NULL),
                   "SettingsPersister.GetLanguageName", (void *)hk_SP_GetLanguageName, (void **)&o_SP_GetLanguageName);
    install_hook_m(m_LSO_InitDropdown,
                   "LocalizationSettingsOption.InitializeDropdownOptions", (void *)hk_LSO_InitDropdown, (void **)&o_LSO_InitDropdown);
    install_hook_m(find_method_exact(c_SwitchLocOpt, "InitializeDropdownOptions", 0, NULL),
                   "SwitchableLocalizationSettingsOption.InitializeDropdownOptions", (void *)hk_SLO_InitDropdown, (void **)&o_SLO_InitDropdown);

    ensure_tmp_fonts_ready();
    inject_vietnamese_into_names_source();
    try_dump_lockits();
    dvi_install_hotkey_monitor();

    logf_("Vietnamese pack hooks ready: %d/%d", g_hooks_ok, g_hooks_total);
    if (g_selftest_mode) write_selftest_json();
}

static int g_poll_tries = 0;
static int g_late_ticks = 0;
static int g_boot_synced = 0;

/* Strictly env-gated (DISCO_VI_SELFTEST_UI=1) automated Options/Dropdown verification */
static Il2CppObject *find_active_component(Il2CppClass *klass) {
    if (!klass || !m_ResFindAll) return NULL;
    Il2CppObject *to = il2cpp_type_get_object(il2cpp_class_get_type(klass));
    if (!to) return NULL;
    void *args[1] = { to };
    Il2CppObject *exc = NULL;
    Il2CppObject *arr = il2cpp_runtime_invoke(m_ResFindAll, NULL, args, &exc);
    if (!arr || exc) return NULL;
    Il2CppClass *c_Comp = find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Component");
    Il2CppClass *c_GO   = find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "GameObject");
    Il2CppMethodInfo *m_getGO = c_Comp ? find_method_exact(c_Comp, "get_gameObject", 0, NULL) : NULL;
    Il2CppMethodInfo *m_actIH = c_GO   ? find_method_exact(c_GO, "get_activeInHierarchy", 0, NULL) : NULL;

    uint32_t n = *(uint32_t *)((char *)arr + DVI_ARRAY_LEN_OFFSET);
    void **items = (void **)((char *)arr + DVI_ARRAY_DATA_OFFSET);
    for (uint32_t i = 0; i < n; i++) {
        Il2CppObject *obj = (Il2CppObject *)items[i];
        if (!is_unity_alive(obj)) continue;
        if (m_getGO && m_actIH) {
            exc = NULL;
            Il2CppObject *go = il2cpp_runtime_invoke(m_getGO, obj, NULL, &exc);
            if (!is_unity_alive(go) || exc) continue;
            exc = NULL;
            Il2CppObject *ar = il2cpp_runtime_invoke(m_actIH, go, NULL, &exc);
            if (!ar || exc || !(*(uint8_t *)il2cpp_object_unbox(ar))) continue;
        }
        return obj;
    }
    return NULL;
}

static Il2CppObject *query_view_controller_state(int *cur_out, int *trans_out) {
    if (cur_out)   *cur_out = -1;
    if (trans_out) *trans_out = 0;
    Il2CppClass *c_VC = find_class_in("Assembly-CSharp.dll", "Sunshine.Views", "ViewController");
    Il2CppObject *vc = find_active_component(c_VC);
    if (!vc) return NULL;
    Il2CppMethodInfo *m_cur = find_method_exact(c_VC, "get_Current", 0, NULL);
    Il2CppMethodInfo *m_tr  = find_method_exact(c_VC, "get_IsTransitioning", 0, NULL);
    Il2CppObject *exc = NULL;
    if (m_cur && cur_out) {
        Il2CppObject *r = il2cpp_runtime_invoke(m_cur, vc, NULL, &exc);
        if (r && !exc) *cur_out = *(int32_t *)il2cpp_object_unbox(r);
    }
    if (m_tr && trans_out) {
        exc = NULL;
        Il2CppObject *r = il2cpp_runtime_invoke(m_tr, vc, NULL, &exc);
        if (r && !exc) *trans_out = (*(uint8_t *)il2cpp_object_unbox(r)) ? 1 : 0;
    }
    return vc;
}

static void toggle_view_to_options(Il2CppObject *vc) {
    if (!is_unity_alive(vc)) return;
    Il2CppClass *c_VC = il2cpp_object_get_class(vc);
    Il2CppMethodInfo *m_tog = c_VC ? find_method_exact(c_VC, "ToggleView", 2, NULL) : NULL;
    if (!m_tog) return;
    int32_t nv = 13; /* ViewType.OPTIONS */
    uint8_t force = 1;
    void *targs[2] = { &nv, &force };
    Il2CppObject *exc = NULL;
    il2cpp_runtime_invoke(m_tog, vc, targs, &exc);
}

static uint32_t count_all_components(Il2CppClass *klass) {
    if (!klass || !m_ResFindAll) return 0;
    Il2CppObject *to = il2cpp_type_get_object(il2cpp_class_get_type(klass));
    if (!to) return 0;
    void *args[1] = { to };
    Il2CppObject *exc = NULL;
    Il2CppObject *arr = il2cpp_runtime_invoke(m_ResFindAll, NULL, args, &exc);
    if (!arr || exc) return 0;
    return *(uint32_t *)((char *)arr + DVI_ARRAY_LEN_OFFSET);
}

static void run_selftest_ui_step(void) {
    static int g_stage_tick = 0;
    static int g_ready_tick = 0;
    static int g_ui_stage = 0;
    static int g_dd_en_idx = 0;
    static int g_dd_vi_idx = -1;
    static Il2CppObject *g_dd_obj = NULL;

    if (!g_stage_tick) g_stage_tick = g_late_ticks;

    if (g_ui_stage == 0) {
        Il2CppClass *c_MML = find_class_in("Assembly-CSharp.dll", "", "MainMenuList");
        Il2CppObject *mml = find_active_component(c_MML);
        int vc_cur = -1, vc_trans = 0;
        Il2CppObject *vc = query_view_controller_state(&vc_cur, &vc_trans);

        int ready = (mml != NULL) && (vc != NULL) && !vc_trans &&
                    (vc_cur == 16 || vc_cur == 0) && (g_late_ticks >= 24);
        if (!ready) return;

        if (!g_ready_tick) {
            g_ready_tick = g_late_ticks;
            logf_("selftest_ui: lobby_ready tick=%d vc_cur=%d vc_trans=%d",
                  g_late_ticks, vc_cur, vc_trans);
            return;
        }
        if ((g_late_ticks - g_ready_tick) < 3) return;

        Il2CppMethodInfo *m_opts = find_method_exact(c_MML, "Options", 0, NULL);
        if (!m_opts) return;
        Il2CppObject *exc = NULL;
        il2cpp_runtime_invoke(m_opts, mml, NULL, &exc);
        query_view_controller_state(&vc_cur, &vc_trans);
        if (vc_cur != 13) {
            toggle_view_to_options(vc);
            query_view_controller_state(&vc_cur, &vc_trans);
        }
        g_ui_stage = 1;
        g_stage_tick = g_late_ticks;
        logf_("selftest_ui: opened_options exc=%p vc_cur=%d", (void *)exc, vc_cur);
    } else if (g_ui_stage == 1 && (g_late_ticks - g_stage_tick) >= 3) {
        int vc_cur = -1, vc_trans = 0;
        Il2CppObject *vc = query_view_controller_state(&vc_cur, &vc_trans);
        Il2CppObject *exc = NULL;
        if (vc && vc_cur != 13) {
            toggle_view_to_options(vc);
            query_view_controller_state(&vc_cur, &vc_trans);
        }
        Il2CppClass *c_SHC = find_class_in("Assembly-CSharp.dll", "", "SettingsHeaderController");
        Il2CppObject *shc = find_active_component(c_SHC);
        if (!shc && c_SHC) {
            Il2CppFieldInfo *f_sing = il2cpp_class_get_field_from_name(c_SHC, "singleton");
            if (f_sing) il2cpp_field_static_get_value(f_sing, &shc);
        }
        if (is_unity_alive(shc)) {
            Il2CppMethodInfo *m_sel = find_method_exact(c_SHC, "SelectSettingsView", 0, NULL);
            if (m_sel) {
                exc = NULL;
                il2cpp_runtime_invoke(m_sel, shc, NULL, &exc);
            }
        }
        Il2CppClass *c_OV = find_class_in("Assembly-CSharp.dll", "Sunshine.Views", "OptionsView");
        Il2CppObject *ov = find_active_component(c_OV);
        Il2CppObject *lso_chk = find_active_component(c_LocSettingsOpt);
        uint32_t lso_tot = count_all_components(c_LocSettingsOpt);
        g_ui_stage = 2;
        g_stage_tick = g_late_ticks;
        logf_("selftest_ui: selected_settings_tab vc_cur=%d shc=%p ov=%p lso=%p/%u exc=%p",
              vc_cur, (void *)shc, (void *)ov, (void *)lso_chk, lso_tot, (void *)exc);
    } else if (g_ui_stage == 2 && (g_late_ticks - g_stage_tick) >= 2) {
        Il2CppObject *lso = find_active_component(c_LocSettingsOpt);
        if (!lso && (g_late_ticks - g_stage_tick) < 10) return;
        Il2CppFieldInfo *f_dd = (lso && c_LocSettingsOpt) ? il2cpp_class_get_field_from_name(c_LocSettingsOpt, "dropdown") : NULL;
        Il2CppObject *dd = NULL;
        if (lso && f_dd) il2cpp_field_get_value(lso, f_dd, &dd);
        if (!is_unity_alive(dd)) {
            g_ui_stage = 6;
            logf_("selftest_ui: dropdown_shown missing (lso=%p dd=%p) -> done", (void *)lso, (void *)dd);
            return;
        }

        g_ui_stage = 3;
        g_stage_tick = g_late_ticks;
        g_dd_obj = dd;
        il2cpp_gchandle_new(dd, 1);
        Il2CppClass *c_DD = il2cpp_object_get_class(dd);
        Il2CppMethodInfo *m_get_val  = find_method_exact(c_DD, "get_value", 0, NULL);
        Il2CppMethodInfo *m_get_opts = find_method_exact(c_DD, "get_options", 0, NULL);
        Il2CppMethodInfo *m_show     = find_method_exact(c_DD, "Show", 0, NULL);
        if (m_get_val) {
            Il2CppObject *exc = NULL;
            Il2CppObject *r = il2cpp_runtime_invoke(m_get_val, dd, NULL, &exc);
            if (r && !exc) g_dd_value = *(int32_t *)il2cpp_object_unbox(r);
        }
        if (m_get_opts) {
            Il2CppObject *exc = NULL;
            Il2CppObject *olist = il2cpp_runtime_invoke(m_get_opts, dd, NULL, &exc);
            if (olist && !exc) {
                Il2CppClass *olc = il2cpp_object_get_class(olist);
                Il2CppFieldInfo *fi = olc ? il2cpp_class_get_field_from_name(olc, "_items") : NULL;
                Il2CppFieldInfo *fs = olc ? il2cpp_class_get_field_from_name(olc, "_size") : NULL;
                Il2CppArray *oarr = NULL;
                int32_t osz = 0;
                if (fi && fs) {
                    il2cpp_field_get_value(olist, fi, &oarr);
                    il2cpp_field_get_value(olist, fs, &osz);
                }
                g_dd_count = osz;
                g_dd_has_vi = 0;
                Il2CppMethodInfo *m_get_text = NULL;
                Il2CppFieldInfo *f_text = NULL;
                void **items = oarr ? (void **)((char *)oarr + DVI_ARRAY_DATA_OFFSET) : NULL;
                for (int32_t i = 0; items && i < osz; i++) {
                    Il2CppObject *od = (Il2CppObject *)items[i];
                    if (!od) continue;
                    if (!m_get_text && !f_text) {
                        Il2CppClass *odc = il2cpp_object_get_class(od);
                        m_get_text = odc ? find_method_exact(odc, "get_text", 0, NULL) : NULL;
                        f_text     = odc ? il2cpp_class_get_field_from_name(odc, "m_Text") : NULL;
                    }
                    Il2CppString *ts = NULL;
                    if (m_get_text) {
                        exc = NULL;
                        ts = (Il2CppString *)il2cpp_runtime_invoke(m_get_text, od, NULL, &exc);
                        if (exc) ts = NULL;
                    } else if (f_text) {
                        il2cpp_field_get_value(od, f_text, &ts);
                    }
                    char buf[128] = {0};
                    if (ts) dvi_utf16_to_utf8(il2cpp_string_chars(ts), il2cpp_string_length(ts), buf, sizeof buf);
                    logf_("selftest_ui: dropdown[%d]=\"%s\"", i, buf);
                    if (strcasecmp(buf, "ENGLISH") == 0) g_dd_en_idx = i;
                    if (strcmp(buf, "TIẾNG VIỆT") == 0 || strcmp(buf, "Tiếng Việt") == 0) {
                        g_dd_has_vi = 1;
                        g_dd_vi_idx = i;
                    }
                }
            }
        }
        if (m_show) {
            Il2CppObject *exc = NULL;
            il2cpp_runtime_invoke(m_show, dd, NULL, &exc);
        }
        write_selftest_json();
        logf_("selftest_ui: dropdown_shown count=%d value=%d has_vi=%d", g_dd_count, g_dd_value, g_dd_has_vi);
    } else if (g_ui_stage == 3 && (g_late_ticks - g_stage_tick) >= 4) {
        g_ui_stage = 4;
        g_stage_tick = g_late_ticks;
        if (is_unity_alive(g_dd_obj)) {
            Il2CppClass *c_DD = il2cpp_object_get_class(g_dd_obj);
            Il2CppMethodInfo *m_hide    = find_method_exact(c_DD, "Hide", 0, NULL);
            Il2CppMethodInfo *m_set_val = find_method_exact(c_DD, "set_value", 1, NULL);
            Il2CppMethodInfo *m_get_val = find_method_exact(c_DD, "get_value", 0, NULL);
            Il2CppObject *exc = NULL;
            if (m_hide) il2cpp_runtime_invoke(m_hide, g_dd_obj, NULL, &exc);
            if (m_set_val) {
                int32_t target = g_dd_en_idx;
                void *args[1] = { &target };
                exc = NULL;
                il2cpp_runtime_invoke(m_set_val, g_dd_obj, args, &exc);
            }
            if (m_SP_ImmediateSave) {
                exc = NULL;
                il2cpp_runtime_invoke(m_SP_ImmediateSave, NULL, NULL, &exc);
            }
            if (m_get_val) {
                exc = NULL;
                Il2CppObject *r = il2cpp_runtime_invoke(m_get_val, g_dd_obj, NULL, &exc);
                if (r && !exc) g_dd_value = *(int32_t *)il2cpp_object_unbox(r);
            }
            logf_("selftest_ui: switched_en_via_dropdown is_vi=%d dd_val=%d", is_current_lang_vietnamese(), g_dd_value);
        }
    } else if (g_ui_stage == 4 && (g_late_ticks - g_stage_tick) >= 5) {
        g_ui_stage = 5;
        g_stage_tick = g_late_ticks;
        logf_("selftest_ui: settled_en is_vi=%d", is_current_lang_vietnamese());
        int32_t vi_target = (g_dd_vi_idx >= 0) ? g_dd_vi_idx : __atomic_load_n(&g_vi_lang_index, __ATOMIC_ACQUIRE);
        if (is_unity_alive(g_dd_obj) && vi_target >= 0) {
            Il2CppClass *c_DD = il2cpp_object_get_class(g_dd_obj);
            Il2CppMethodInfo *m_set_val = find_method_exact(c_DD, "set_value", 1, NULL);
            Il2CppMethodInfo *m_get_val = find_method_exact(c_DD, "get_value", 0, NULL);
            Il2CppObject *exc = NULL;
            if (m_set_val) {
                void *args[1] = { &vi_target };
                il2cpp_runtime_invoke(m_set_val, g_dd_obj, args, &exc);
            }
            if (m_SP_ImmediateSave) {
                exc = NULL;
                il2cpp_runtime_invoke(m_SP_ImmediateSave, NULL, NULL, &exc);
            }
            ensure_tmp_fonts_ready();
            if (m_get_val) {
                exc = NULL;
                Il2CppObject *r = il2cpp_runtime_invoke(m_get_val, g_dd_obj, NULL, &exc);
                if (r && !exc) g_dd_value = *(int32_t *)il2cpp_object_unbox(r);
            }
            write_selftest_json();
            logf_("selftest_ui: switched_vi_via_dropdown is_vi=%d dd_val=%d", is_current_lang_vietnamese(), g_dd_value);
        }
    } else if (g_ui_stage == 5 && (g_late_ticks - g_stage_tick) >= 4) {
        g_ui_stage = 6;
        ensure_tmp_fonts_ready();
        write_selftest_json();
        logf_("selftest_ui: done is_vi=%d dd_val=%d", is_current_lang_vietnamese(), g_dd_value);
    }
}

static void late_poll_main(void *ctx) {
    (void)ctx;
    g_late_ticks++;
    if (g_dump_path[0] && !g_dumped) try_dump_lockits();
    ensure_tmp_fonts_ready();
    inject_vietnamese_into_names_source();

    if (!g_boot_synced && g_fonts_ready && __atomic_load_n(&g_vi_lang_index, __ATOMIC_ACQUIRE) >= 0 &&
        lobby_options_ready()) {
        g_boot_synced = 1;
        if (!g_first_init_done) {
            /* First launch with pack installed: default game language cleanly to Tiếng Việt (index 13) */
            g_first_init_done = 1;
            apply_language_selection(1, 1);
            save_ini();
            logf_("first-install auto-selected Vietnamese (index=%d)", __atomic_load_n(&g_vi_lang_index, __ATOMIC_ACQUIRE));
        } else {
            /* Respect user's saved language choice in Disco Elysium Settings */
            int saved = 0;
            if (m_LLP_GetSavedLang && g_str_Language) {
                void *args[1] = { g_str_Language };
                Il2CppObject *exc = NULL;
                Il2CppObject *r = il2cpp_runtime_invoke(m_LLP_GetSavedLang, NULL, args, &exc);
                if (r && !exc) saved = *(int32_t *)il2cpp_object_unbox(r);
            }
            int32_t vi_idx = __atomic_load_n(&g_vi_lang_index, __ATOMIC_ACQUIRE);
            if (saved == vi_idx) {
                apply_language_selection(1, 1);
                logf_("restored saved Vietnamese language from Settings (index=%d)", saved);
            } else {
                refresh_live_dropdowns(1);
                __atomic_store_n(&g_vi_enabled, 0, __ATOMIC_RELEASE);
                logf_("respecting saved game language index=%d (Vietnamese index=%d)", saved, vi_idx);
            }
        }
    }

    if (g_selftest_ui && g_boot_synced) {
        run_selftest_ui_step();
    }

    if (g_selftest_mode && (g_late_ticks == 5 || g_late_ticks == 10 || g_late_ticks == 15 || g_late_ticks == 24)) {
        write_selftest_json();
    }
    if (!g_boot_synced && (g_late_ticks == 1 || g_late_ticks == 15 || g_late_ticks == 30)) {
        logf_("late_poll tick=%d fonts=%d vi_idx=%d lobby_opts=%d",
              g_late_ticks, g_fonts_ready, __atomic_load_n(&g_vi_lang_index, __ATOMIC_ACQUIRE), lobby_options_ready());
    }
    int max_ticks = g_selftest_ui ? 110 : 45;
    if (g_late_ticks < max_ticks) {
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
            /* Always schedule late_poll_main so fonts & language dropdown survive Lobby scene loads */
            dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(1000 * NSEC_PER_MSEC)),
                             dispatch_get_main_queue(), NULL, late_poll_main);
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
    const char *stu = getenv("DISCO_VI_SELFTEST_UI");
    g_selftest_ui = (stu && (stu[0] == '1' || stu[0] == 't' || stu[0] == 'T')) ? 1 : 0;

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
    logf_("Disco Elysium macOS Vietnamese Pack v%s loaded (first_init=%d, builtin=%u/%u, custom=%u/%u from %u files)",
          DVI_VERSION, g_first_init_done, ds.builtin_key_count, ds.builtin_en_count,
          ds.custom_key_count, ds.custom_en_count, ds.custom_files_loaded);

    dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(200 * NSEC_PER_MSEC)),
                     dispatch_get_main_queue(), NULL, poll_il2cpp_main);
}
