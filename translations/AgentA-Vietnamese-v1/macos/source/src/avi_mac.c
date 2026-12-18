/*
 *  Agent A: A Puzzle in Disguise - macOS 100% Vietnamese Language Pack
 *  Unity 6000.3.26f1 IL2CPP Universal (arm64 + x86_64) via UnityPlayer.dylib proxy.
 *
 *  Coexists cleanly with the GameAssembly.dylib Trainer proxy in any install/uninstall order:
 *  UnityPlayer.dylib re-exports @loader_path/UnityPlayer.dylib.orig and resolves il2cpp_*
 *  exports dynamically from GameAssembly.dylib after Unity loads it.
 *
 *  Architecture:
 *  - Hijacks Latin-script slot PlatformLanguage.PortugueseBrazilian = 115
 *    (Language.BrazilianPortuguese = 8, suffix _PT, OptionsScreen button -> "Tiếng Việt").
 *  - Loads 2-column escaped UTF-8 table (AgentAVietnamese/strings_vi.tsv) into O(1) FNV-1a table.
 *  - Patches all *_PT fields in-place from *_EN lookups across:
 *      1. GlobalTextAppMain (level0, 15 UI alert strings)
 *      2. GlobalText (appdelegate, 14 groups: UI, missions, achievements, credits, inventory)
 *      3. SceneText (56 scenes)
 *      4. SceneObjectText (1,459 objects: items, portals, puzzles, simples, cutscene subtitles, clues)
 *  - Swaps partial-VI UI.Text fonts (Oswald/Canaro/Reckoner/Quicksand/Desyrel/goodfoot/Yellowtail)
 *    to embedded Roboto-Regular / Roboto-Bold (134/134 Vietnamese glyphs, keeping AmericanTypewriter)
 *    when Vietnamese is active, and restores original fonts when switching back to English.
 *  - Supports live F10 / Cmd+Shift+V toggle between English and Tiếng Việt.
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

#include "avi_il2cpp.h"
#include "avi_hook_mac.h"

__attribute__((used, visibility("default")))
const char AVI_MAC_MARKER[] = "AVI-MAC-DYLIB-MARKER/1.0.0";

extern void avi_install_hotkey_monitor(void);

#define PLT_EN 10
#define PLT_VI 115   /* PlatformLanguage.PortugueseBrazilian */
#define LANG_EN 0    /* Language.English */
#define LANG_VI 8    /* Language.BrazilianPortuguese */

static char g_fwdir[PATH_MAX], g_game_root[PATH_MAX], g_datadir[PATH_MAX],
            g_logdir[PATH_MAX], g_logpath[PATH_MAX], g_ga_path[PATH_MAX];
static void *g_ga_handle;
static pthread_mutex_t g_log_mtx = PTHREAD_MUTEX_INITIALIZER;
static int g_ctor_once;

static void init_paths(void);
__attribute__((constructor)) static void avi_ctor(void);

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

static void init_paths(void) {
    Dl_info info;
    char dylib_path[PATH_MAX];
    char resolved[PATH_MAX];
    dylib_path[0] = '\0';

    if (dladdr((void *)avi_ctor, &info) && info.dli_fname) {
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

    snprintf(g_game_root, sizeof g_game_root, "%s", g_fwdir);
    static const char kFwSuffix[] = "/Contents/Frameworks";
    size_t rlen = strlen(g_game_root);
    size_t slen = sizeof(kFwSuffix) - 1;
    if (rlen > slen && strcmp(g_game_root + rlen - slen, kFwSuffix) == 0) {
        g_game_root[rlen - slen] = '\0';
    } else {
        char *contents = strstr(g_game_root, "/Contents/");
        if (contents && contents != g_game_root) *contents = '\0';
    }

    snprintf(g_datadir, sizeof g_datadir, "%s/AgentAVietnamese", g_game_root);

    const char *env_dir = getenv("AGENTA_VI_DIR");
    if (env_dir && env_dir[0]) {
        snprintf(g_logdir, sizeof g_logdir, "%s", env_dir);
    } else {
        const char *home = getenv("HOME");
        if (home && home[0]) {
            snprintf(g_logdir, sizeof g_logdir,
                     "%s/Library/Application Support/co.yakand.epic.agentaapuzzleindisguise/AgentAVietnamese", home);
        } else {
            snprintf(g_logdir, sizeof g_logdir, "/tmp/AgentAVietnamese");
        }
    }
    mkdir_p(g_logdir);
    snprintf(g_logpath, sizeof g_logpath, "%s/agenta_vi.log", g_logdir);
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

static uint64_t now_ms(void) {
    return clock_gettime_nsec_np(CLOCK_UPTIME_RAW) / 1000000ULL;
}

/* ------------------------------------------------------------------ UTF-8 <-> UTF-16 */
static size_t utf8_to_utf16(const char *src, size_t srclen, uint16_t *dst, size_t cap) {
    size_t i = 0, o = 0;
    const unsigned char *s = (const unsigned char *)src;
    while (i < srclen) {
        uint32_t cp = 0xFFFD;
        unsigned char b0 = s[i];
        if (b0 < 0x80) {
            cp = b0;
            i += 1;
        } else if ((b0 & 0xE0) == 0xC0 && i + 1 < srclen && (s[i + 1] & 0xC0) == 0x80) {
            cp = ((uint32_t)(b0 & 0x1F) << 6) | (uint32_t)(s[i + 1] & 0x3F);
            if (cp < 0x80) cp = 0xFFFD;
            i += 2;
        } else if ((b0 & 0xF0) == 0xE0 && i + 2 < srclen &&
                   (s[i + 1] & 0xC0) == 0x80 && (s[i + 2] & 0xC0) == 0x80) {
            cp = ((uint32_t)(b0 & 0x0F) << 12) | ((uint32_t)(s[i + 1] & 0x3F) << 6) |
                 (uint32_t)(s[i + 2] & 0x3F);
            if (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF)) cp = 0xFFFD;
            i += 3;
        } else if ((b0 & 0xF8) == 0xF0 && i + 3 < srclen &&
                   (s[i + 1] & 0xC0) == 0x80 && (s[i + 2] & 0xC0) == 0x80 &&
                   (s[i + 3] & 0xC0) == 0x80) {
            cp = ((uint32_t)(b0 & 0x07) << 18) | ((uint32_t)(s[i + 1] & 0x3F) << 12) |
                 ((uint32_t)(s[i + 2] & 0x3F) << 6) | (uint32_t)(s[i + 3] & 0x3F);
            if (cp < 0x10000 || cp > 0x10FFFF) cp = 0xFFFD;
            i += 4;
        } else {
            i += 1;
        }
        if (cp <= 0xFFFF) {
            if (dst && o + 1 < cap) dst[o] = (uint16_t)cp;
            o += 1;
        } else {
            cp -= 0x10000;
            if (dst && o + 2 < cap) {
                dst[o]     = (uint16_t)(0xD800 + (cp >> 10));
                dst[o + 1] = (uint16_t)(0xDC00 + (cp & 0x3FF));
            }
            o += 2;
        }
    }
    if (dst && cap > 0) dst[(o < cap) ? o : (cap - 1)] = 0;
    return o;
}

static void utf16_to_utf8(const uint16_t *src, int32_t srclen, char *dst, int cap) {
    if (!dst || cap <= 0) return;
    int o = 0;
    if (!src || srclen <= 0) { dst[0] = '\0'; return; }
    for (int32_t i = 0; i < srclen; i++) {
        uint32_t cp = src[i];
        if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < srclen &&
            src[i + 1] >= 0xDC00 && src[i + 1] <= 0xDFFF) {
            cp = 0x10000 + (((cp - 0xD800) << 10) | (src[++i] - 0xDC00));
        }
        if (cp < 0x80) {
            if (o + 1 >= cap) break;
            dst[o++] = (char)cp;
        } else if (cp < 0x800) {
            if (o + 2 >= cap) break;
            dst[o++] = (char)(0xC0 | (cp >> 6));
            dst[o++] = (char)(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            if (o + 3 >= cap) break;
            dst[o++] = (char)(0xE0 | (cp >> 12));
            dst[o++] = (char)(0x80 | ((cp >> 6) & 0x3F));
            dst[o++] = (char)(0x80 | (cp & 0x3F));
        } else {
            if (o + 4 >= cap) break;
            dst[o++] = (char)(0xF0 | (cp >> 18));
            dst[o++] = (char)(0x80 | ((cp >> 12) & 0x3F));
            dst[o++] = (char)(0x80 | ((cp >> 6) & 0x3F));
            dst[o++] = (char)(0x80 | (cp & 0x3F));
        }
    }
    dst[o] = '\0';
}

static void utf8_of(Il2CppString *s, char *out, int cap) {
    if (!out || cap <= 0) return;
    out[0] = '\0';
    if (!s) return;
    int32_t l = il2cpp_string_length(s);
    if (l > 200) l = 200;
    utf16_to_utf8(il2cpp_string_chars(s), l, out, cap);
}

/* ------------------------------------------------------------------ il2cpp lookup */
static int resolve_api(void) {
    if (!g_ga_handle) {
        g_ga_handle = dlopen(g_ga_path, RTLD_NOLOAD | RTLD_LAZY);
        if (!g_ga_handle) return 0;
    }
    int miss = 0;
#define X(ret, name, args) \
    name = (ret (*) args)dlsym(g_ga_handle, #name); \
    if (!name) { logf_("missing export: %s", #name); miss++; }
    IL2CPP_FN_LIST(X)
#undef X
    return miss == 0;
}

static uintptr_t ga_base_address(void) {
    Dl_info info;
    if (il2cpp_domain_get && dladdr((void *)il2cpp_domain_get, &info))
        return (uintptr_t)info.dli_fbase;
    return 0;
}

static Il2CppClass *find_class(const char *ns, const char *name) {
    size_t n = 0;
    Il2CppDomain *dom = il2cpp_domain_get();
    if (!dom) return NULL;
    const Il2CppAssembly **asms = il2cpp_domain_get_assemblies(dom, &n);
    for (size_t k = 0; asms && k < n; k++) {
        Il2CppImage *img = il2cpp_assembly_get_image(asms[k]);
        Il2CppClass *c = img ? il2cpp_class_from_name(img, ns, name) : NULL;
        if (c) return c;
    }
    return NULL;
}

/* ------------------------------------------------------------------ translation table (EN -> VI) */
typedef struct {
    uint16_t *en;
    uint32_t en_len;
    uint16_t *vi;
    uint32_t vi_len;
    uint32_t hash;
} Entry;

static Entry *g_items;
static uint32_t g_count;
static uint32_t *g_slots;
static uint32_t g_mask;

static uint32_t fnv1a_u16(const uint16_t *s, uint32_t n) {
    uint32_t h = 2166136261u;
    for (uint32_t i = 0; i < n; i++) {
        h ^= s[i];
        h *= 16777619u;
    }
    return h;
}

static uint32_t unescape_u16(uint16_t *s, uint32_t n) {
    uint32_t o = 0;
    for (uint32_t i = 0; i < n; i++) {
        uint16_t c = s[i];
        if (c == '\\' && i + 1 < n) {
            uint16_t d = s[i + 1];
            if (d == 'n')  { s[o++] = '\n'; i++; continue; }
            if (d == 't')  { s[o++] = '\t'; i++; continue; }
            if (d == 'r')  { s[o++] = '\r'; i++; continue; }
            if (d == '\\') { s[o++] = '\\'; i++; continue; }
        }
        s[o++] = c;
    }
    s[o] = 0;
    return o;
}

static int table_load(const char *path) {
    uint64_t t0 = now_ms();
    FILE *f = fopen(path, "rb");
    if (!f) { logf_("cannot open %s", path); return 0; }
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return 0; }
    long sz_l = ftell(f);
    if (sz_l <= 0 || fseek(f, 0, SEEK_SET) != 0) { fclose(f); return 0; }
    size_t sz = (size_t)sz_l;
    char *raw = (char *)malloc(sz + 1);
    if (!raw || fread(raw, 1, sz, f) != sz) { fclose(f); free(raw); return 0; }
    fclose(f);
    raw[sz] = '\0';

    char *p = raw;
    size_t n = sz;
    if (n >= 3 && (unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) {
        p += 3;
        n -= 3;
    }
    size_t wn = utf8_to_utf16(p, n, NULL, 0);
    uint16_t *w = (uint16_t *)malloc((wn + 2) * sizeof(uint16_t));
    if (!w) { free(raw); return 0; }
    utf8_to_utf16(p, n, w, wn + 1);
    free(raw);

    uint32_t lines = 1;
    for (size_t i = 0; i < wn; i++) if (w[i] == '\n') lines++;
    g_items = (Entry *)calloc(lines, sizeof(Entry));
    if (!g_items) { free(w); return 0; }

    size_t i = 0;
    while (i < wn) {
        size_t ls = i;
        while (i < wn && w[i] != '\n') i++;
        size_t le = i;
        if (i < wn) i++;
        if (le > ls && w[le - 1] == '\r') le--;
        if (le <= ls) continue;
        ssize_t tab = -1;
        for (size_t k = ls; k < le; k++) {
            if (w[k] == '\t') { tab = (ssize_t)k; break; }
        }
        if (tab <= (ssize_t)ls) continue;
        w[tab] = 0;
        w[le] = 0;
        Entry *e = &g_items[g_count];
        e->en = w + ls;
        e->en_len = unescape_u16(e->en, (uint32_t)((size_t)tab - ls));
        e->vi = w + tab + 1;
        e->vi_len = unescape_u16(e->vi, (uint32_t)(le - (size_t)tab - 1));
        if (e->en_len == 0 || e->vi_len == 0) continue;
        e->hash = fnv1a_u16(e->en, e->en_len);
        g_count++;
    }

    uint32_t sizep = 16;
    while (sizep < g_count * 2) sizep <<= 1;
    g_slots = (uint32_t *)calloc(sizep, sizeof(uint32_t));
    if (!g_slots) return 0;
    g_mask = sizep - 1;
    for (uint32_t k = 0; k < g_count; k++) {
        uint32_t s = g_items[k].hash & g_mask;
        while (g_slots[s]) s = (s + 1) & g_mask;
        g_slots[s] = k + 1;
    }
    logf_("loaded %s: %u unique entries in %llums", path, g_count, (unsigned long long)(now_ms() - t0));
    return g_count > 0;
}

static Entry *table_find(const uint16_t *chars, uint32_t len) {
    if (!g_slots || !chars || len == 0) return NULL;
    uint32_t h = fnv1a_u16(chars, len), s = h & g_mask;
    while (g_slots[s]) {
        Entry *e = &g_items[g_slots[s] - 1];
        if (e->hash == h && e->en_len == len &&
            memcmp(e->en, chars, (size_t)len * sizeof(uint16_t)) == 0) {
            return e;
        }
        s = (s + 1) & g_mask;
    }
    return NULL;
}

static Il2CppString *translate_str(Il2CppString *en_str) {
    if (!en_str) return NULL;
    int32_t len = il2cpp_string_length(en_str);
    if (len <= 0) return NULL;
    const uint16_t *ch = il2cpp_string_chars(en_str);
    Entry *e = table_find(ch, (uint32_t)len);
    if (e) return il2cpp_string_new_utf16(e->vi, (int32_t)e->vi_len);
    return NULL;
}

/* ------------------------------------------------------------------ state & IL2CPP refs */
static int32_t g_lang = -9999;
static long g_gt_patched, g_gtam_patched, g_st_patched, g_sot_patched, g_strings_patched,
            g_font_swaps, g_font_restores, g_labels_set, g_lang_changes;
#define ACTIVE() (__atomic_load_n(&g_lang, __ATOMIC_ACQUIRE) == PLT_VI)

static Il2CppClass *c_gt, *c_gtam, *c_st, *c_sot, *c_opt, *c_appcore, *c_sysc, *c_scenebase, *c_app;
static uint64_t g_boot_patch_next_ms;
static Il2CppObject *g_gt_type_obj, *g_gtam_type_obj, *g_st_type_obj, *g_sot_type_obj, *g_text_type_obj, *g_font_type_obj;
static Il2CppMethodInfo *m_find_all, *m_get_name, *m_get_inst_id, *m_gcsic, *m_gcic;
static Il2CppMethodInfo *m_settext_inv, *m_gettext_inv, *m_appcore_inst, *m_appcore_setlang;
static void *g_mi_getfont_mi, *g_mi_setfont_mi;
static void *(*p_text_getfont)(void *self, void *mi);
static void (*p_text_setfont)(void *self, void *font, void *mi);

static Il2CppFieldInfo *f_list_items, *f_list_size;

/* ------------------------------------------------------------------ patched InstanceID hash set */
static int32_t *g_patched_ids;
static uint32_t g_patched_cap, g_patched_cnt;

static int get_inst_id(void *obj, int32_t *out) {
    if (!obj || !m_get_inst_id) return 0;
    Il2CppObject *exc = NULL;
    Il2CppObject *r = il2cpp_runtime_invoke(m_get_inst_id, obj, NULL, &exc);
    if (!r || exc) return 0;
    *out = *(int32_t *)((char *)r + 0x10);
    return 1;
}

static int mark_patched_once(void *obj) {
    int32_t id = 0;
    if (!get_inst_id(obj, &id) || id == 0) return 1;
    if (!g_patched_ids) {
        g_patched_cap = 4096;
        g_patched_ids = (int32_t *)calloc(g_patched_cap, sizeof(int32_t));
    }
    if (g_patched_cnt * 2 >= g_patched_cap) {
        uint32_t ncap = g_patched_cap * 2;
        int32_t *narr = (int32_t *)calloc(ncap, sizeof(int32_t));
        if (narr) {
            uint32_t nmask = ncap - 1;
            for (uint32_t i = 0; i < g_patched_cap; i++) {
                if (g_patched_ids[i]) {
                    uint32_t p = ((uint32_t)g_patched_ids[i] * 2654435761u) & nmask;
                    while (narr[p]) p = (p + 1) & nmask;
                    narr[p] = g_patched_ids[i];
                }
            }
            free(g_patched_ids);
            g_patched_ids = narr;
            g_patched_cap = ncap;
        }
    }
    uint32_t mask = g_patched_cap - 1;
    uint32_t p = ((uint32_t)id * 2654435761u) & mask;
    while (g_patched_ids[p]) {
        if (g_patched_ids[p] == id) return 0; /* already patched */
        p = (p + 1) & mask;
    }
    g_patched_ids[p] = id;
    g_patched_cnt++;
    return 1;
}

/* ------------------------------------------------------------------ in-place *_PT field patchers */
typedef struct { Il2CppFieldInfo *en, *pt; } FieldPair;

static const char *const GT_GROUPS[14] = {
    "uiText", "mission", "missionNew", "missionComplete",
    "achievementTitle", "achievementDesc", "creditsTitles", "creditsNames",
    "inventoryName", "inventoryCollectedAlert", "inventorySelected",
    "inventoryUsedCorrectly", "inventoryUsedIncorrectlyDefault",
    "inventoryUsedIncorrectlyCustomResponse"
};
static FieldPair g_gt_pairs[14];
static FieldPair g_gtam_pair;
static const char *const ST_FIELDS[3] = {
    "sceneOnEnter", "sceneOnEnterFirstTimeOnly", "sceneOnExitBlocked"
};
static FieldPair g_st_pairs[3];
static const char *const SOT_STR_FIELDS[25] = {
    "collectableOnTapLocked", "collectableOnStateChangeHidden", "collectableOnStateChangeNormal",
    "collectableOnStateChangeLocked", "collectableOnStateChangeCollected",
    "portalOnTapClosed", "portalOnTapLocked", "portalOnCloseUpFirstArrival",
    "portalOnStateChangeHidden", "portalOnStateChangeClosed", "portalOnStateChangeLocked", "portalOnStateChangeOpen",
    "puzzleOnTapLocked", "puzzleOnTapCompleted", "puzzleOnStateChangeHidden",
    "puzzleOnStateChangeNormal", "puzzleOnStateChangeLocked", "puzzleOnStateChangeCompleted",
    "simpleOnTapNormal", "simpleOnTapLocked", "simpleOnTapActivated",
    "simpleOnStateChangeHidden", "simpleOnStateChangeNormal", "simpleOnStateChangeLocked", "simpleOnStateChangeActivated"
};
static const char *const SOT_LIST_FIELDS[3] = {
    "collectableCustomEventText", "puzzleCustomEventText", "simpleCustomEventText"
};
static FieldPair g_sot_str_pairs[25];
static FieldPair g_sot_list_pairs[3];
static int g_fields_resolved;

static void resolve_text_fields(void) {
    if (g_fields_resolved) return;
    char n_en[96], n_pt[96];
    if (c_gt) {
        for (int i = 0; i < 14; i++) {
            snprintf(n_en, sizeof n_en, "%s_EN", GT_GROUPS[i]);
            snprintf(n_pt, sizeof n_pt, "%s_PT", GT_GROUPS[i]);
            g_gt_pairs[i].en = il2cpp_class_get_field_from_name(c_gt, n_en);
            g_gt_pairs[i].pt = il2cpp_class_get_field_from_name(c_gt, n_pt);
        }
    }
    if (c_gtam) {
        g_gtam_pair.en = il2cpp_class_get_field_from_name(c_gtam, "uiText_EN");
        g_gtam_pair.pt = il2cpp_class_get_field_from_name(c_gtam, "uiText_PT");
    }
    if (c_st) {
        for (int i = 0; i < 3; i++) {
            snprintf(n_en, sizeof n_en, "%s_EN", ST_FIELDS[i]);
            snprintf(n_pt, sizeof n_pt, "%s_PT", ST_FIELDS[i]);
            g_st_pairs[i].en = il2cpp_class_get_field_from_name(c_st, n_en);
            g_st_pairs[i].pt = il2cpp_class_get_field_from_name(c_st, n_pt);
        }
    }
    if (c_sot) {
        for (int i = 0; i < 25; i++) {
            snprintf(n_en, sizeof n_en, "%s_EN", SOT_STR_FIELDS[i]);
            snprintf(n_pt, sizeof n_pt, "%s_PT", SOT_STR_FIELDS[i]);
            g_sot_str_pairs[i].en = il2cpp_class_get_field_from_name(c_sot, n_en);
            g_sot_str_pairs[i].pt = il2cpp_class_get_field_from_name(c_sot, n_pt);
        }
        for (int i = 0; i < 3; i++) {
            snprintf(n_en, sizeof n_en, "%s_EN", SOT_LIST_FIELDS[i]);
            snprintf(n_pt, sizeof n_pt, "%s_PT", SOT_LIST_FIELDS[i]);
            g_sot_list_pairs[i].en = il2cpp_class_get_field_from_name(c_sot, n_en);
            g_sot_list_pairs[i].pt = il2cpp_class_get_field_from_name(c_sot, n_pt);
        }
    }
    g_fields_resolved = 1;
}

static void patch_list_pair(Il2CppObject *obj, FieldPair fp) {
    if (!obj || !fp.en || !fp.pt) return;
    Il2CppObject *l_en = NULL, *l_pt = NULL;
    il2cpp_field_get_value(obj, fp.en, &l_en);
    il2cpp_field_get_value(obj, fp.pt, &l_pt);
    if (!l_en || !l_pt) return;
    if (!f_list_items || !f_list_size) {
        Il2CppClass *lc = *(Il2CppClass **)l_en; /* obj->klass */
        f_list_items = il2cpp_class_get_field_from_name(lc, "_items");
        f_list_size  = il2cpp_class_get_field_from_name(lc, "_size");
        if (!f_list_items || !f_list_size) return;
    }
    Il2CppArray *arr_en = NULL, *arr_pt = NULL;
    int32_t sz_en = 0, sz_pt = 0;
    il2cpp_field_get_value(l_en, f_list_items, &arr_en);
    il2cpp_field_get_value(l_en, f_list_size, &sz_en);
    il2cpp_field_get_value(l_pt, f_list_items, &arr_pt);
    il2cpp_field_get_value(l_pt, f_list_size, &sz_pt);
    if (!arr_en || !arr_pt || sz_en <= 0 || sz_pt <= 0) return;

    uint32_t cap_en = il2cpp_array_length(arr_en);
    uint32_t cap_pt = il2cpp_array_length(arr_pt);
    int32_t n = sz_en < sz_pt ? sz_en : sz_pt;
    if ((uint32_t)n > cap_en) n = (int32_t)cap_en;
    if ((uint32_t)n > cap_pt) n = (int32_t)cap_pt;

    Il2CppString **elems_en = (Il2CppString **)((char *)arr_en + 0x20);
    void **elems_pt = (void **)((char *)arr_pt + 0x20);
    for (int32_t i = 0; i < n; i++) {
        Il2CppString *s_vi = translate_str(elems_en[i]);
        if (s_vi) {
            il2cpp_gc_wbarrier_set_field((Il2CppObject *)arr_pt, &elems_pt[i], s_vi);
            __atomic_add_fetch(&g_strings_patched, 1, __ATOMIC_RELAXED);
        }
    }
}

static void patch_str_pair(Il2CppObject *obj, FieldPair fp) {
    if (!obj || !fp.en || !fp.pt) return;
    Il2CppString *s_en = NULL;
    il2cpp_field_get_value(obj, fp.en, &s_en);
    if (!s_en) return;
    Il2CppString *s_vi = translate_str(s_en);
    if (s_vi) {
        il2cpp_field_set_value(obj, fp.pt, s_vi);
        __atomic_add_fetch(&g_strings_patched, 1, __ATOMIC_RELAXED);
    }
}

static void patch_global_text(void *gt) {
    if (!gt || !mark_patched_once(gt)) return;
    resolve_text_fields();
    for (int i = 0; i < 14; i++) patch_list_pair((Il2CppObject *)gt, g_gt_pairs[i]);
    __atomic_add_fetch(&g_gt_patched, 1, __ATOMIC_RELAXED);
}

static void patch_global_text_appmain(void *gtam) {
    if (!gtam || !mark_patched_once(gtam)) return;
    resolve_text_fields();
    patch_list_pair((Il2CppObject *)gtam, g_gtam_pair);
    __atomic_add_fetch(&g_gtam_patched, 1, __ATOMIC_RELAXED);
}

static void patch_scene_text(void *st) {
    if (!st || !mark_patched_once(st)) return;
    resolve_text_fields();
    for (int i = 0; i < 3; i++) patch_str_pair((Il2CppObject *)st, g_st_pairs[i]);
    __atomic_add_fetch(&g_st_patched, 1, __ATOMIC_RELAXED);
}

static void patch_scene_object_text(void *sot) {
    if (!sot || !mark_patched_once(sot)) return;
    resolve_text_fields();
    for (int i = 0; i < 25; i++) patch_str_pair((Il2CppObject *)sot, g_sot_str_pairs[i]);
    for (int i = 0; i < 3; i++) patch_list_pair((Il2CppObject *)sot, g_sot_list_pairs[i]);
    __atomic_add_fetch(&g_sot_patched, 1, __ATOMIC_RELAXED);
}

static void patch_all_of_type(Il2CppObject *type_obj, void (*patch_fn)(void *)) {
    if (!m_find_all || !type_obj || !patch_fn) return;
    void *args[1] = { type_obj };
    Il2CppObject *exc = NULL;
    Il2CppObject *arr = il2cpp_runtime_invoke(m_find_all, NULL, args, &exc);
    if (!arr || exc) return;
    int64_t n = *(int64_t *)((char *)arr + 0x18);
    void **items = (void **)((char *)arr + 0x20);
    for (int64_t i = 0; i < n; i++) {
        if (items[i]) patch_fn(items[i]);
    }
}

static void patch_all_resident(void) {
    patch_all_of_type(g_gtam_type_obj, patch_global_text_appmain);
    patch_all_of_type(g_gt_type_obj,   patch_global_text);
    patch_all_of_type(g_st_type_obj,   patch_scene_text);
    patch_all_of_type(g_sot_type_obj,  patch_scene_object_text);
}

/* ------------------------------------------------------------------ fonts */
static Il2CppObject *g_font_reg, *g_font_bold;
static uint64_t g_font_next_try;

static int find_fonts(void) {
    if (g_font_reg && g_font_bold) return 1;
    uint64_t now = now_ms();
    if (now < g_font_next_try) return g_font_reg != NULL;
    g_font_next_try = now + 2000;
    if (!m_find_all || !m_get_name || !g_font_type_obj) return g_font_reg != NULL;
    void *args[1] = { g_font_type_obj };
    Il2CppObject *exc = NULL;
    Il2CppObject *arr = il2cpp_runtime_invoke(m_find_all, NULL, args, &exc);
    if (!arr || exc) return g_font_reg != NULL;
    int64_t n = *(int64_t *)((char *)arr + 0x18);
    void **items = (void **)((char *)arr + 0x20);
    for (int64_t i = 0; i < n; i++) {
        Il2CppObject *f = (Il2CppObject *)items[i];
        if (!f) continue;
        Il2CppObject *e2 = NULL;
        Il2CppString *nm = (Il2CppString *)il2cpp_runtime_invoke(m_get_name, f, NULL, &e2);
        char u[256];
        utf8_of(nm, u, sizeof u);
        if (!g_font_reg && strstr(u, "Roboto-Regular")) {
            g_font_reg = f;
            il2cpp_gchandle_new(f, 0);
            logf_("font resolved: Roboto-Regular = '%s' (%p)", u, (void *)f);
        } else if (!g_font_bold && strstr(u, "Roboto-Bold")) {
            g_font_bold = f;
            il2cpp_gchandle_new(f, 0);
            logf_("font resolved: Roboto-Bold = '%s' (%p)", u, (void *)f);
        }
    }
    return g_font_reg != NULL;
}

typedef struct {
    void *text;
    void *orig_font;
    int fixed_vi_label;
} TextFontSlot;

static TextFontSlot g_tfonts[2048];
static int g_tfonts_n;

static TextFontSlot *find_or_add_text_slot(void *text) {
    for (int i = 0; i < g_tfonts_n; i++) {
        if (g_tfonts[i].text == text) return &g_tfonts[i];
    }
    if (g_tfonts_n < 2048) {
        TextFontSlot *s = &g_tfonts[g_tfonts_n++];
        s->text = text;
        s->orig_font = NULL;
        s->fixed_vi_label = 0;
        return s;
    }
    return NULL;
}

/* Classify Font pointer once: 0=keep untouched (Roboto/AmericanTypewriter), 1=Roboto-Regular, 2=Roboto-Bold */
static struct { void *ptr; int cls; } g_fcls[64];
static int g_fcls_n;

static int classify_font(void *font) {
    if (!font) return 0;
    for (int i = 0; i < g_fcls_n; i++) {
        if (g_fcls[i].ptr == font) return g_fcls[i].cls;
    }
    char u[160] = "";
    Il2CppObject *ex = NULL;
    if (m_get_name) utf8_of((Il2CppString *)il2cpp_runtime_invoke(m_get_name, font, NULL, &ex), u, sizeof u);
    int cls = 1;
    if (strstr(u, "AmericanTypewriter") || strstr(u, "Roboto")) cls = 0;
    else if (strstr(u, "Bold")) cls = 2;
    if (g_fcls_n < 64) {
        g_fcls[g_fcls_n].ptr = font;
        g_fcls[g_fcls_n].cls = cls;
        g_fcls_n++;
    }
    return cls;
}

static void sync_text_font(void *text_comp) {
    if (!text_comp || !p_text_getfont || !p_text_setfont || !find_fonts()) return;
    void *cur = p_text_getfont(text_comp, g_mi_getfont_mi);
    if (!cur) return;
    TextFontSlot *slot = find_or_add_text_slot(text_comp);
    if (slot && slot->fixed_vi_label) {
        if (g_font_reg && cur != g_font_reg) p_text_setfont(text_comp, g_font_reg, g_mi_setfont_mi);
        return;
    }
    int cls = classify_font(cur);
    if (slot && !slot->orig_font && cls != 0) slot->orig_font = cur;

    if (ACTIVE()) {
        if (cls != 0) {
            void *want = (cls == 2 && g_font_bold) ? (void *)g_font_bold : (void *)g_font_reg;
            if (want && cur != want) {
                p_text_setfont(text_comp, want, g_mi_setfont_mi);
                __atomic_add_fetch(&g_font_swaps, 1, __ATOMIC_RELAXED);
            }
        }
    } else if (slot && slot->orig_font && cur != slot->orig_font) {
        p_text_setfont(text_comp, slot->orig_font, g_mi_setfont_mi);
        __atomic_add_fetch(&g_font_restores, 1, __ATOMIC_RELAXED);
    }
}

static void sync_all_live_text_fonts(void) {
    if (!m_find_all || !g_text_type_obj) return;
    void *args[1] = { g_text_type_obj };
    Il2CppObject *exc = NULL;
    Il2CppObject *arr = il2cpp_runtime_invoke(m_find_all, NULL, args, &exc);
    if (!arr || exc) return;
    int64_t n = *(int64_t *)((char *)arr + 0x18);
    void **items = (void **)((char *)arr + 0x20);
    for (int64_t i = 0; i < n; i++) {
        if (items[i]) sync_text_font(items[i]);
    }
}

/* ------------------------------------------------------------------ hooks */
typedef int32_t (*FnGetLang)(void *self, void *mi);
typedef void (*FnSetLang)(void *self, int32_t v, void *mi);
typedef void (*FnSetText)(void *self, Il2CppString *s, void *mi);
typedef void (*FnVoid0)(void *self, void *mi);
typedef void (*FnVoid1)(void *self, int32_t a, void *mi);

static FnGetLang o_getlang_sys, o_getlang_plat;
static FnSetLang o_setlang;
static FnSetText o_settext;
static FnVoid0 o_app_start, o_scenebase_awake, o_scenebase_start, o_refresh_buttons;
static FnVoid1 o_refresh_text;

static void note_lang(int32_t v) {
    int32_t old = __atomic_exchange_n(&g_lang, v, __ATOMIC_ACQ_REL);
    if (old != v) {
        __atomic_add_fetch(&g_lang_changes, 1, __ATOMIC_ACQ_REL);
        logf_("language -> %d (vi_slot=%d active=%d)", v, PLT_VI, (int)(v == PLT_VI));
        sync_all_live_text_fonts();
    }
}

static int32_t hk_getlang_sys(void *self, void *mi) {
    int32_t r = o_getlang_sys(self, mi);
    note_lang(r);
    return r;
}

static int32_t hk_getlang_plat(void *self, void *mi) {
    int32_t r = o_getlang_plat(self, mi);
    note_lang(r);
    return r;
}

static void hk_setlang(void *self, int32_t v, void *mi) {
    patch_all_resident();
    note_lang(v);
    o_setlang(self, v, mi);
    note_lang(v);
    sync_all_live_text_fonts();
}

static void hk_app_start(void *self, void *mi) {
    patch_all_resident();
    if (o_app_start) o_app_start(self, mi);
    patch_all_resident();
    sync_all_live_text_fonts();
}

static void hk_scenebase_awake(void *self, void *mi) {
    patch_all_resident();
    if (o_scenebase_awake) o_scenebase_awake(self, mi);
    patch_all_resident();
}

static void hk_scenebase_start(void *self, void *mi) {
    patch_all_resident();
    if (o_scenebase_start) o_scenebase_start(self, mi);
    sync_all_live_text_fonts();
}

static int32_t g_skip_swap;
static void hk_settext(void *self, Il2CppString *s, void *mi) {
    if (!__atomic_load_n(&g_gt_patched, __ATOMIC_ACQUIRE)) {
        uint64_t now = now_ms();
        if (now >= g_boot_patch_next_ms) {
            g_boot_patch_next_ms = now + 250;
            patch_all_resident();
        }
    }
    if (!__atomic_load_n(&g_skip_swap, __ATOMIC_ACQUIRE) && self) {
        sync_text_font(self);
    }
    o_settext(self, s, mi);
}

static Il2CppFieldInfo *g_f_buttons, *g_f_languages;
static void apply_labels(void *opt) {
    if (!opt || !m_gcsic || !g_text_type_obj) return;
    if (!g_f_buttons) {
        g_f_buttons = il2cpp_class_get_field_from_name(c_opt, "languageButtons");
        g_f_languages = il2cpp_class_get_field_from_name(c_opt, "languages");
        if (!g_f_buttons || !g_f_languages) return;
    }
    char *btns = *(char **)((char *)opt + il2cpp_field_get_offset(g_f_buttons));
    char *langs = *(char **)((char *)opt + il2cpp_field_get_offset(g_f_languages));
    if (!btns || !langs) return;
    int64_t nb = *(int64_t *)(btns + 0x18), nl = *(int64_t *)(langs + 0x18);
    for (int64_t i = 0; i < nb && i < nl; i++) {
        int32_t lv = ((int32_t *)(langs + 0x20))[i];
        if (lv != LANG_VI && lv != PLT_VI) continue;
        void *btn = ((void **)(btns + 0x20))[i];
        if (!btn) continue;
        int incl = 1;
        void *a[2] = { g_text_type_obj, &incl };
        Il2CppObject *exc = NULL;
        Il2CppObject *arr = il2cpp_runtime_invoke(m_gcsic, btn, a, &exc);
        void *single[1];
        void **items;
        int64_t nt;
        if (!arr || exc) {
            exc = NULL;
            single[0] = m_gcic ? il2cpp_runtime_invoke(m_gcic, btn, a, &exc) : NULL;
            if (!single[0] || exc) continue;
            items = single;
            nt = 1;
        } else {
            nt = *(int64_t *)((char *)arr + 0x18);
            items = (void **)((char *)arr + 0x20);
        }
        static const uint16_t lab[] = { 'T','i', 0x1EBF, 'n','g',' ','V','i', 0x1EC7, 't', 0 };
        find_fonts();
        for (int64_t k = 0; k < nt; k++) {
            void *txt = items[k];
            if (!txt) continue;
            TextFontSlot *slot = find_or_add_text_slot(txt);
            if (slot) slot->fixed_vi_label = 1;
            if (g_font_reg && p_text_setfont) p_text_setfont(txt, g_font_reg, g_mi_setfont_mi);
            Il2CppString *s = il2cpp_string_new_utf16(lab, 10);
            void *sa[1] = { s };
            exc = NULL;
            __atomic_store_n(&g_skip_swap, 1, __ATOMIC_RELEASE);
            il2cpp_runtime_invoke(m_settext_inv, txt, sa, &exc);
            __atomic_store_n(&g_skip_swap, 0, __ATOMIC_RELEASE);
        }
        if (__atomic_add_fetch(&g_labels_set, 1, __ATOMIC_ACQ_REL) <= 5)
            logf_("options language button[%d] (val=%d) relabeled to 'Tiếng Việt'", (int)i, lv);
    }
}

static void hk_refresh_buttons(void *self, void *mi) {
    patch_all_resident();
    if (o_refresh_buttons) o_refresh_buttons(self, mi);
    apply_labels(self);
}

static void hk_refresh_text(void *self, int32_t lang, void *mi) {
    patch_all_resident();
    if (o_refresh_text) o_refresh_text(self, lang, mi);
    apply_labels(self);
}

/* ------------------------------------------------------------------ live EN<->VI toggle & selftest */
static void do_set_app_language(int32_t scene_lang) {
    if (!m_appcore_inst || !m_appcore_setlang) return;
    Il2CppObject *exc = NULL;
    Il2CppObject *inst = il2cpp_runtime_invoke(m_appcore_inst, NULL, NULL, &exc);
    if (!inst || exc) return;
    patch_all_resident();
    void *a[1] = { &scene_lang };
    exc = NULL;
    il2cpp_runtime_invoke(m_appcore_setlang, inst, a, &exc);
}

static void toggle_on_main(void *unused) {
    (void)unused;
    int32_t next = ACTIVE() ? LANG_EN : LANG_VI;
    do_set_app_language(next);
    logf_("hotkey toggled language -> %s (scene_lang=%d)", next == LANG_VI ? "Tiếng Việt" : "English", next);
}

void avi_on_toggle_hotkey(void) {
    dispatch_async_f(dispatch_get_main_queue(), NULL, toggle_on_main);
}

static void run_selftest_on_main(void *unused) {
    (void)unused;
    patch_all_resident();
    int32_t prev_lang = ACTIVE() ? LANG_VI : LANG_EN;
    do_set_app_language(LANG_VI);

    /* Read sample GlobalText.uiText_PT[0..3] via getter/field */
    Il2CppObject *arr = NULL;
    if (m_find_all && g_gt_type_obj) {
        void *a[1] = { g_gt_type_obj };
        Il2CppObject *exc = NULL;
        arr = il2cpp_runtime_invoke(m_find_all, NULL, a, &exc);
    }
    char sample0[128] = "<none>", sample_mission[128] = "<none>";
    if (arr && *(int64_t *)((char *)arr + 0x18) > 0) {
        Il2CppObject *gt = (Il2CppObject *)((void **)((char *)arr + 0x20))[0];
        Il2CppMethodInfo *m_ui = il2cpp_class_get_method_from_name(c_gt, "get_uiText", 0);
        Il2CppMethodInfo *m_ms = il2cpp_class_get_method_from_name(c_gt, "get_mission", 0);
        if (m_ui) {
            Il2CppObject *exc = NULL;
            Il2CppObject *lst = il2cpp_runtime_invoke(m_ui, gt, NULL, &exc);
            if (lst && !exc && f_list_items) {
                Il2CppArray *ia = NULL;
                il2cpp_field_get_value(lst, f_list_items, &ia);
                if (ia && il2cpp_array_length(ia) > 0)
                    utf8_of(((Il2CppString **)((char *)ia + 0x20))[0], sample0, sizeof sample0);
            }
        }
        if (m_ms) {
            Il2CppObject *exc = NULL;
            Il2CppObject *lst = il2cpp_runtime_invoke(m_ms, gt, NULL, &exc);
            if (lst && !exc && f_list_items) {
                Il2CppArray *ia = NULL;
                il2cpp_field_get_value(lst, f_list_items, &ia);
                if (ia && il2cpp_array_length(ia) > 1)
                    utf8_of(((Il2CppString **)((char *)ia + 0x20))[1], sample_mission, sizeof sample_mission);
            }
        }
    }

    sync_all_live_text_fonts();
    long vi_swaps = __atomic_load_n(&g_font_swaps, __ATOMIC_RELAXED);

    /* Test switching back to EN restores fonts, then switch to prev_lang (or leave VI active) */
    do_set_app_language(LANG_EN);
    long en_restores = __atomic_load_n(&g_font_restores, __ATOMIC_RELAXED);
    do_set_app_language(LANG_VI);

    logf_("AVI_SELFTEST gt=%ld gtam=%ld st=%ld sot=%ld strings=%ld fonts_reg=%p fonts_bold=%p swaps=%ld restores=%ld prev=%d ui0='%s' mission1='%s'",
          g_gt_patched, g_gtam_patched, g_st_patched, g_sot_patched, g_strings_patched,
          (void *)g_font_reg, (void *)g_font_bold, vi_swaps, en_restores, prev_lang, sample0, sample_mission);
}

/* ------------------------------------------------------------------ setup */
static void *method_ptr(Il2CppClass *k, const char *name, int argc, Il2CppMethodInfo **mi_out) {
    Il2CppMethodInfo *mi = il2cpp_class_get_method_from_name(k, name, argc);
    if (mi_out) *mi_out = mi;
    return mi ? *(void **)mi : NULL;
}

static int hook_one(void *target, void *detour, void **orig, const char *what, uintptr_t gabase) {
    if (!target) { logf_("hook %s: method not found", what); return 0; }
    const char *err = NULL;
    if (!avi_hook_install(target, detour, orig, &err)) {
        logf_("hook %s SKIPPED (%s) at GameAssembly+0x%llX", what, err ? err : "?",
              gabase ? (unsigned long long)((uintptr_t)target - gabase) : 0ull);
        return 0;
    }
    logf_("hook %s ok (GameAssembly+0x%llX)", what,
          gabase ? (unsigned long long)((uintptr_t)target - gabase) : 0ull);
    return 1;
}

static void install_all_on_main(void *ctx) {
    int *out = (int *)ctx;
    int ok = 0, total = 0;
    uintptr_t gabase = ga_base_address();

    c_gt        = find_class("", "GlobalText");
    c_gtam      = find_class("", "GlobalTextAppMain");
    c_st        = find_class("", "SceneText");
    c_sot       = find_class("", "SceneObjectText");
    c_opt       = find_class("", "OptionsScreen");
    c_appcore   = find_class("", "AppCoreComplete");
    c_app       = find_class("", "AppDelegate");
    c_scenebase = find_class("", "SceneBase");
    c_sysc      = find_class("YakAndCo.AppCore.Data", "SystemDataContainerBase");
    Il2CppClass *c_plat = find_class("YakAndCo.AppCore", "PlatformManagerBase");
    Il2CppClass *c_text = find_class("UnityEngine.UI", "Text");
    Il2CppClass *c_res  = find_class("UnityEngine", "Resources");
    Il2CppClass *c_obj  = find_class("UnityEngine", "Object");
    Il2CppClass *c_comp = find_class("UnityEngine", "Component");
    Il2CppClass *c_font = find_class("UnityEngine", "Font");

    if (c_res) m_find_all    = il2cpp_class_get_method_from_name(c_res, "FindObjectsOfTypeAll", 1);
    if (c_obj) {
        m_get_name    = il2cpp_class_get_method_from_name(c_obj, "get_name", 0);
        m_get_inst_id = il2cpp_class_get_method_from_name(c_obj, "GetInstanceID", 0);
    }
    if (c_comp) {
        m_gcsic = il2cpp_class_get_method_from_name(c_comp, "GetComponentsInChildren", 2);
        m_gcic  = il2cpp_class_get_method_from_name(c_comp, "GetComponentInChildren", 2);
    }
    if (c_appcore) {
        m_appcore_inst    = il2cpp_class_get_method_from_name(c_appcore, "get_Instance", 0);
        m_appcore_setlang = il2cpp_class_get_method_from_name(c_appcore, "SetLanguage", 1);
    }
    if (c_text) {
        g_text_type_obj = il2cpp_type_get_object(il2cpp_class_get_type(c_text));
        il2cpp_gchandle_new(g_text_type_obj, 0);
        Il2CppMethodInfo *mi_gf = NULL;
        p_text_getfont  = (void *(*)(void *, void *))method_ptr(c_text, "get_font", 0, &mi_gf);
        p_text_setfont  = (void (*)(void *, void *, void *))method_ptr(c_text, "set_font", 1, (Il2CppMethodInfo **)&g_mi_setfont_mi);
        g_mi_getfont_mi = mi_gf;
        m_settext_inv   = il2cpp_class_get_method_from_name(c_text, "set_text", 1);
        m_gettext_inv   = il2cpp_class_get_method_from_name(c_text, "get_text", 0);
    }
    if (c_font) {
        g_font_type_obj = il2cpp_type_get_object(il2cpp_class_get_type(c_font));
        il2cpp_gchandle_new(g_font_type_obj, 0);
    }
    if (c_gtam) { g_gtam_type_obj = il2cpp_type_get_object(il2cpp_class_get_type(c_gtam)); il2cpp_gchandle_new(g_gtam_type_obj, 0); }
    if (c_gt)   { g_gt_type_obj   = il2cpp_type_get_object(il2cpp_class_get_type(c_gt));   il2cpp_gchandle_new(g_gt_type_obj, 0); }
    if (c_st)   { g_st_type_obj   = il2cpp_type_get_object(il2cpp_class_get_type(c_st));   il2cpp_gchandle_new(g_st_type_obj, 0); }
    if (c_sot)  { g_sot_type_obj  = il2cpp_type_get_object(il2cpp_class_get_type(c_sot));  il2cpp_gchandle_new(g_sot_type_obj, 0); }

    resolve_text_fields();
    patch_all_resident();
    find_fonts();

    total++; if (c_app)       ok += hook_one(method_ptr(c_app, "Start", 0, NULL), (void *)hk_app_start, (void **)&o_app_start, "AppDelegate.Start", gabase);
    total++; if (c_scenebase) ok += hook_one(method_ptr(c_scenebase, "Awake", 0, NULL), (void *)hk_scenebase_awake, (void **)&o_scenebase_awake, "SceneBase.Awake", gabase);
    total++; if (c_scenebase) ok += hook_one(method_ptr(c_scenebase, "Start", 0, NULL), (void *)hk_scenebase_start, (void **)&o_scenebase_start, "SceneBase.Start", gabase);
    total++; if (c_sysc)      ok += hook_one(method_ptr(c_sysc, "GetLanguage", 0, NULL), (void *)hk_getlang_sys, (void **)&o_getlang_sys, "SystemDataContainerBase.GetLanguage", gabase);
    total++; if (c_sysc)      ok += hook_one(method_ptr(c_sysc, "SetLanguage", 1, NULL), (void *)hk_setlang, (void **)&o_setlang, "SystemDataContainerBase.SetLanguage", gabase);
    total++; if (c_plat)      ok += hook_one(method_ptr(c_plat, "GetLanguage", 0, NULL), (void *)hk_getlang_plat, (void **)&o_getlang_plat, "PlatformManagerBase.GetLanguage", gabase);
    total++; if (c_text)      ok += hook_one(method_ptr(c_text, "set_text", 1, NULL), (void *)hk_settext, (void **)&o_settext, "Text.set_text", gabase);
    total++; if (c_opt)       ok += hook_one(method_ptr(c_opt, "refreshLanguageButtons", 0, NULL), (void *)hk_refresh_buttons, (void **)&o_refresh_buttons, "OptionsScreen.refreshLanguageButtons", gabase);
    total++; if (c_opt)       ok += hook_one(method_ptr(c_opt, "refreshText", 1, NULL), (void *)hk_refresh_text, (void **)&o_refresh_text, "OptionsScreen.refreshText", gabase);

    logf_("hooks installed: %d/%d (initial patched: gt=%ld gtam=%ld st=%ld sot=%ld strings=%ld)",
          ok, total, g_gt_patched, g_gtam_patched, g_st_patched, g_sot_patched, g_strings_patched);
    *out = ok;
}

static int dyld_has_image(const char *substr) {
    uint32_t n = _dyld_image_count();
    for (uint32_t i = 0; i < n; i++) {
        const char *nm = _dyld_get_image_name(i);
        if (nm && strstr(nm, substr)) return 1;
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
    logf_("--- Agent A macOS Vietnamese pack v1.0.0 (%s) start. root=%s pid=%d",
          arch, g_game_root, (int)getpid());
    char tsv[PATH_MAX];
    snprintf(tsv, sizeof tsv, "%s/strings_vi.tsv", g_datadir);
    if (!table_load(tsv)) { logf_("no translation table - pack disabled"); return NULL; }

    for (int i = 0; i < 1200; i++) {
        g_ga_handle = dlopen(g_ga_path, RTLD_NOLOAD | RTLD_LAZY);
        if (g_ga_handle) break;
        usleep(50000);
    }
    if (!g_ga_handle) { logf_("GameAssembly never loaded"); return NULL; }

    for (int i = 0; i < 60 && !dyld_has_image("libEOSSDK-Mac-Shipping.dylib"); i++) usleep(50000);
    const char *env_dl = getenv("AVI_DELAY_MS");
    int delay_ms = env_dl ? atoi(env_dl) : 900;
    if (delay_ms > 0) usleep((useconds_t)delay_ms * 1000u);

    int ok = 0;
    for (int i = 0; i < 240; i++) {
        if (resolve_api() && il2cpp_domain_get()) { ok = 1; break; }
        usleep(250000);
    }
    if (!ok) { logf_("il2cpp never up"); return NULL; }
    il2cpp_thread_attach(il2cpp_domain_get());

    ok = 0;
    for (int i = 0; i < 240 && !ok; i++) {
        if (find_class("", "GlobalText") && find_class("", "OptionsScreen")) ok = 1;
        else usleep(250000);
    }
    if (!ok) { logf_("Agent A localization classes never appeared"); return NULL; }

    int n = 0;
    dispatch_sync_f(dispatch_get_main_queue(), &n, install_all_on_main);
    avi_install_hotkey_monitor();

    const char *st = getenv("AGENTA_VI_SELFTEST");
    if (st && (st[0] == '1' || st[0] == 't' || st[0] == 'T')) {
        sleep(3);
        dispatch_sync_f(dispatch_get_main_queue(), NULL, run_selftest_on_main);
    }
    return NULL;
}

__attribute__((constructor))
static void avi_ctor(void) {
    if (__atomic_exchange_n(&g_ctor_once, 1, __ATOMIC_ACQ_REL) != 0) return;

    char exe[PATH_MAX];
    uint32_t sz = sizeof exe;
    if (_NSGetExecutablePath(exe, &sz) != 0) return;
    const char *base = strrchr(exe, '/');
    base = base ? base + 1 : exe;
    if (strcmp(base, "Agent A") != 0) return;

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
