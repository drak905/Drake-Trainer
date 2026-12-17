/*
 *  Down in Bermuda - macOS Vietnamese language pack (UnityPlayer.dylib proxy, Unity 6000.3 IL2CPP)
 *
 *  Coexists with the GameAssembly.dylib Trainer proxy in any install/uninstall order:
 *  UnityPlayer.dylib re-exports @loader_path/UnityPlayer.dylib.orig and resolves
 *  il2cpp_* symbols dynamically from GameAssembly.dylib once Unity loads it.
 *
 *  - Slot 55 = PlatformLanguage.FrenchCanadian becomes "Tiếng Việt".
 *  - 7 inline hooks installed atomically on the main thread inside GameAssembly.dylib.orig:
 *      TextDatabase.GetText(cat, id)
 *      SystemDataContainerBase.GetLanguage() / SetLanguage(v)
 *      PlatformManagerBase.GetLanguage()
 *      UnityEngine.UI.Text.set_text(s)  (Futura -> NotoSansCJK-Regular)
 *      OptionsScreen.refreshLanguageButtons() / refreshText(lang)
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

#include "bvi_il2cpp.h"
#include "bvi_hook_mac.h"

__attribute__((used, visibility("default")))
const char BVI_MAC_MARKER[] = "BVI-MAC-DYLIB-MARKER/1.0.0";

static char g_fwdir[PATH_MAX], g_game_root[PATH_MAX], g_datadir[PATH_MAX],
            g_logdir[PATH_MAX], g_logpath[PATH_MAX], g_ga_path[PATH_MAX];
static void *g_ga_handle;
static pthread_mutex_t g_log_mtx = PTHREAD_MUTEX_INITIALIZER;
static int g_ctor_once;

static void init_paths(void);
__attribute__((constructor)) static void bvi_ctor(void);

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
    char dylib_path[PATH_MAX];
    char resolved[PATH_MAX];
    dylib_path[0] = '\0';

    if (dladdr((void *)bvi_ctor, &info) && info.dli_fname) {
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

    snprintf(g_datadir, sizeof g_datadir, "%s/BermudaVietnamese", g_game_root);

    if (g_game_root[0] && access(g_game_root, W_OK) == 0) {
        snprintf(g_logdir, sizeof g_logdir, "%s", g_game_root);
    } else {
        const char *home = getenv("HOME");
        if (home && home[0]) {
            snprintf(g_logdir, sizeof g_logdir, "%s/Library/Application Support/DownInBermudaVietnamese", home);
            mkdir_p(g_logdir);
        } else {
            snprintf(g_logdir, sizeof g_logdir, "/tmp");
        }
    }
    snprintf(g_logpath, sizeof g_logpath, "%s/bermuda_vi.log", g_logdir);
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

static int flag_exists(const char *name) {
    char p[PATH_MAX];
    struct stat st;
    snprintf(p, sizeof p, "%s/%s", g_game_root, name);
    if (stat(p, &st) == 0 && S_ISREG(st.st_mode)) return 1;
    if (strcmp(g_logdir, g_game_root) != 0) {
        snprintf(p, sizeof p, "%s/%s", g_logdir, name);
        if (stat(p, &st) == 0 && S_ISREG(st.st_mode)) return 1;
    }
    return 0;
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

/* ------------------------------------------------------------------ translation table: (category, id) -> text */
typedef struct {
    int32_t cat;
    uint16_t *id;
    uint32_t idlen;
    uint16_t *val;
    uint32_t vlen;
    uint32_t hash;
} Entry;

static Entry *g_items;
static uint32_t g_count;
static uint32_t *g_slots;
static uint32_t g_mask;

static uint32_t fnv(int32_t cat, const uint16_t *s, uint32_t n) {
    uint32_t h = 2166136261u ^ (uint32_t)cat;
    h *= 16777619u;
    for (uint32_t i = 0; i < n; i++) {
        h ^= s[i];
        h *= 16777619u;
    }
    return h;
}

static int32_t parse_i32_u16(const uint16_t *s) {
    int sign = 1;
    int32_t v = 0;
    if (*s == '-') { sign = -1; s++; }
    else if (*s == '+') { s++; }
    while (*s >= '0' && *s <= '9') {
        v = v * 10 + (int32_t)(*s - '0');
        s++;
    }
    return sign * v;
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
    for (size_t i = 0; i < wn; i++) {
        if (w[i] == '\n') lines++;
    }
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
        ssize_t t1 = -1, t2 = -1;
        for (size_t k = ls; k < le; k++) {
            if (w[k] == '\t') {
                if (t1 < 0) t1 = (ssize_t)k;
                else { t2 = (ssize_t)k; break; }
            }
        }
        if (t1 < 0 || t2 < 0) continue;
        w[t1] = 0;
        w[t2] = 0;
        w[le] = 0;
        Entry *e = &g_items[g_count];
        e->cat = parse_i32_u16(w + ls);
        e->id = w + t1 + 1;
        e->idlen = (uint32_t)(t2 - (ssize_t)t1 - 1);
        e->val = w + t2 + 1;
        e->vlen = unescape_u16(e->val, (uint32_t)((ssize_t)le - t2 - 1));
        e->hash = fnv(e->cat, e->id, e->idlen);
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
    logf_("loaded %s: %u entries", path, g_count);
    return g_count > 0;
}

static Entry *table_find(int32_t cat, const uint16_t *chars, uint32_t len) {
    if (!g_slots) return NULL;
    uint32_t h = fnv(cat, chars, len), s = h & g_mask;
    while (g_slots[s]) {
        Entry *e = &g_items[g_slots[s] - 1];
        if (e->hash == h && e->cat == cat && e->idlen == len &&
            memcmp(e->id, chars, (size_t)len * sizeof(uint16_t)) == 0) {
            return e;
        }
        s = (s + 1) & g_mask;
    }
    return NULL;
}

static Il2CppString *entry_string(Entry *e) {
    return il2cpp_string_new_utf16(e->val, (int32_t)e->vlen);
}

/* ------------------------------------------------------------------ state */
static int32_t g_lang = -9999;              /* last PlatformLanguage value seen */
static int32_t g_frca = -1;                 /* PlatformLanguage.FrenchCanadian (= slot 55) */
static int g_force, g_trace;
static long g_hits, g_miss, g_gettext_calls, g_settext_fixed, g_labels_set, g_lang_changes;
#define ACTIVE() (g_frca >= 0 && __atomic_load_n(&g_lang, __ATOMIC_ACQUIRE) == g_frca)

static void *g_mi_getfont_mi, *g_mi_setfont_mi;

/* ------------------------------------------------------------------ fonts */
static Il2CppObject *g_font_noto, *g_font_futura;
static uint32_t g_font_noto_h, g_font_futura_h;
static Il2CppMethodInfo *m_get_name, *m_find_all, *m_setfont_inv, *m_settext_inv, *m_gettext_inv, *m_gcsic, *m_gcic;
static Il2CppObject *g_text_type_obj;
static uint32_t g_text_type_h;
static void *(*p_text_getfont)(void *self, void *mi);
static void (*p_text_setfont)(void *self, void *font, void *mi);
static uint64_t g_font_next_try;

static void utf8_of(Il2CppString *s, char *out, int cap) {
    if (!out || cap <= 0) return;
    out[0] = '\0';
    if (!s) return;
    int32_t l = il2cpp_string_length(s);
    if (l > 200) l = 200;
    utf16_to_utf8(il2cpp_string_chars(s), l, out, cap);
}

static int find_fonts(void) {
    if (g_font_noto) return 1;
    uint64_t now = now_ms();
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
        char u[256];
        utf8_of(nm, u, sizeof u);
        if (!g_font_noto && strstr(u, "NotoSansCJK")) {
            g_font_noto = f;
            g_font_noto_h = il2cpp_gchandle_new(f, 0);
            logf_("font: Noto = '%s'", u);
        } else if (!g_font_futura && strstr(u, "Futura")) {
            g_font_futura = f;
            g_font_futura_h = il2cpp_gchandle_new(f, 0);
            logf_("font: Futura = '%s'", u);
        } else if (i < 12) {
            logf_("font seen: '%s'", u);
        }
    }
    return g_font_noto != NULL;
}

/* ------------------------------------------------------------------ hooks */
typedef int32_t (*FnGetLang)(void *self, void *mi);
typedef void (*FnSetLang)(void *self, int32_t v, void *mi);
typedef Il2CppString *(*FnGetText)(void *self, int32_t cat, Il2CppString *id, void *mi);
typedef void (*FnSetText)(void *self, Il2CppString *s, void *mi);
typedef void (*FnVoid0)(void *self, void *mi);
typedef void (*FnVoid1)(void *self, int32_t a, void *mi);
static FnGetLang o_getlang_sys, o_getlang_plat;
static FnSetLang o_setlang;
static FnGetText o_gettext;
static FnSetText o_settext;
static FnVoid0 o_refresh_buttons;
static FnVoid1 o_refresh_text;

static void note_lang(int32_t v) {
    int32_t old = __atomic_exchange_n(&g_lang, v, __ATOMIC_ACQ_REL);
    if (old != v) {
        __atomic_add_fetch(&g_lang_changes, 1, __ATOMIC_ACQ_REL);
        logf_("language -> %d (slot55=%d active=%d)", v, g_frca, (int)(v == g_frca));
    }
}

static int32_t hk_getlang_sys(void *self, void *mi) {
    int32_t r = o_getlang_sys(self, mi);
    if (g_force && g_frca >= 0) r = g_frca;
    note_lang(r);
    return r;
}

static int32_t hk_getlang_plat(void *self, void *mi) {
    int32_t r = o_getlang_plat(self, mi);
    if (g_force && g_frca >= 0) r = g_frca;
    note_lang(r);
    return r;
}

static void hk_setlang(void *self, int32_t v, void *mi) {
    note_lang(v); /* before the original: it refreshes all texts synchronously */
    o_setlang(self, v, mi);
    note_lang(v);
}

static Il2CppString *hk_gettext(void *self, int32_t cat, Il2CppString *id, void *mi) {
    long nth = __atomic_add_fetch(&g_gettext_calls, 1, __ATOMIC_ACQ_REL);
    if (g_trace && nth <= 120) {
        char nm[160];
        utf8_of(id, nm, sizeof nm);
        logf_("GetText#%ld cat=%d id='%s' self=%p active=%d", nth, cat, nm, self, (int)ACTIVE());
    }
    if (ACTIVE() && id) {
        Entry *e = table_find(cat, il2cpp_string_chars(id), (uint32_t)il2cpp_string_length(id));
        if (e) {
            Il2CppString *s = entry_string(e);
            if (s) {
                __atomic_add_fetch(&g_hits, 1, __ATOMIC_ACQ_REL);
                return s;
            }
        }
        long m = __atomic_add_fetch(&g_miss, 1, __ATOMIC_ACQ_REL);
        if (m <= 100) {
            char nm[200];
            utf8_of(id, nm, sizeof nm);
            logf_("TEXT MISS #%ld: cat=%d id='%s'", m, cat, nm);
        }
    }
    return o_gettext(self, cat, id, mi);
}

/* the game has several Font objects named "Futura-PT-Medium": classify each pointer once by its name */
static void *g_fut_seen[32];
static char g_fut_flag[32];
static int g_fut_n;
static int is_futura(void *font) {
    if (!font) return 0;
    for (int i = 0; i < g_fut_n; i++) {
        if (g_fut_seen[i] == font) return g_fut_flag[i];
    }
    char u[128];
    Il2CppObject *ex = NULL;
    utf8_of((Il2CppString *)il2cpp_runtime_invoke(m_get_name, font, NULL, &ex), u, sizeof u);
    int f = strstr(u, "Futura") != NULL;
    if (g_fut_n < 32) {
        g_fut_seen[g_fut_n] = font;
        g_fut_flag[g_fut_n] = (char)f;
        g_fut_n++;
    }
    return f;
}

static int32_t g_skip_swap;
static void hk_settext(void *self, Il2CppString *s, void *mi) {
    if (ACTIVE() && !__atomic_load_n(&g_skip_swap, __ATOMIC_ACQUIRE) && self && p_text_getfont && find_fonts()) {
        void *cur = p_text_getfont(self, g_mi_getfont_mi);
        if (g_trace) {
            static long n;
            long k = __atomic_add_fetch(&n, 1, __ATOMIC_ACQ_REL);
            if (k <= 60) {
                char fn[128] = "?", tx[100];
                Il2CppObject *ex = NULL;
                if (cur && m_get_name) utf8_of((Il2CppString *)il2cpp_runtime_invoke(m_get_name, cur, NULL, &ex), fn, sizeof fn);
                utf8_of(s, tx, sizeof tx);
                logf_("set_text#%ld font=%p '%s' noto=%d futura=%d text='%s'",
                      k, cur, fn, (int)(cur == (void *)g_font_noto), (int)(cur == (void *)g_font_futura), tx);
            }
        }
        if (cur && cur != (void *)g_font_noto && is_futura(cur)) {
            p_text_setfont(self, g_font_noto, g_mi_setfont_mi);
            __atomic_add_fetch(&g_settext_fixed, 1, __ATOMIC_ACQ_REL);
        }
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
        void *single[1];
        void **items;
        int64_t nt;
        if (!arr || exc) {
            char sig[300] = "";
            uint32_t pc = il2cpp_method_get_param_count(m_gcsic);
            for (uint32_t q = 0; q < pc; q++) {
                char *pt = il2cpp_type_get_name(il2cpp_method_get_param(m_gcsic, q));
                snprintf(sig + strlen(sig), sizeof sig - strlen(sig) - 1, "%s;", pt ? pt : "?");
                if (pt) il2cpp_free(pt);
            }
            logf_("language button %d: GetComponentsInChildren(%s) failed arr=%p exc=%p - using GetComponentInChildren",
                  (int)i, sig, (void *)arr, (void *)exc);
            exc = NULL;
            single[0] = m_gcic ? il2cpp_runtime_invoke(m_gcic, btn, a, &exc) : NULL;
            if (!single[0] || exc) { logf_("language button %d: no Text found", (int)i); continue; }
            items = single;
            nt = 1;
        } else {
            nt = *(int64_t *)((char *)arr + 0x18);
            items = (void **)((char *)arr + 0x20);
        }
        static const uint16_t lab[] = { 'T','i', 0x1EBF, 'n','g',' ','V','i', 0x1EC7, 't', 0 };
        for (int64_t k = 0; k < nt; k++) {
            void *txt = items[k];
            if (!txt) continue;
            if (g_trace) {
                Il2CppString *cur = (Il2CppString *)il2cpp_runtime_invoke(m_gettext_inv, txt, NULL, &exc);
                char u[160];
                utf8_of(cur, u, sizeof u);
                logf_("language button %d text[%lld] = '%s'", (int)i, (long long)k, u);
            }
            Il2CppString *s = il2cpp_string_new_utf16(lab, 10);
            void *sa[1] = { s };
            __atomic_store_n(&g_skip_swap, 1, __ATOMIC_RELEASE);
            il2cpp_runtime_invoke(m_settext_inv, txt, sa, &exc);
            __atomic_store_n(&g_skip_swap, 0, __ATOMIC_RELEASE);
        }
        if (__atomic_add_fetch(&g_labels_set, 1, __ATOMIC_ACQ_REL) <= 5)
            logf_("language button %d label set on %lld Text(s)", (int)i, (long long)nt);
    }
}

static void hk_refresh_buttons(void *self, void *mi) { o_refresh_buttons(self, mi); apply_labels(self); }
static void hk_refresh_text(void *self, int32_t lang, void *mi) { o_refresh_text(self, lang, mi); apply_labels(self); }

static void *method_ptr(Il2CppClass *k, const char *name, int argc, Il2CppMethodInfo **mi_out) {
    Il2CppMethodInfo *mi = il2cpp_class_get_method_from_name(k, name, argc);
    if (mi_out) *mi_out = mi;
    return mi ? *(void **)mi : NULL;
}

static int hook_one(void *target, void *detour, void **orig, const char *what, uintptr_t gabase) {
    if (!target) { logf_("hook %s: method not found", what); return 0; }
    const char *err = NULL;
    if (!bvi_hook_install(target, detour, orig, &err)) {
        logf_("hook %s FAILED (%s)", what, err ? err : "?");
        return 0;
    }
    logf_("hook %s ok (GameAssembly+0x%llX)", what,
          gabase ? (unsigned long long)((uintptr_t)target - gabase) : 0ull);
    return 1;
}

static int install_all(void) {
    int ok = 0, total = 0;
    uintptr_t gabase = ga_base_address();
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
    if (g_force) {
        __atomic_store_n(&g_lang, g_frca, __ATOMIC_RELEASE);
        logf_("bvi_force.flag active -> forcing language slot %d", g_frca);
    }

    Il2CppClass *res = find_class("UnityEngine", "Resources");
    Il2CppClass *obj = find_class("UnityEngine", "Object");
    Il2CppClass *comp = find_class("UnityEngine", "Component");
    if (res) m_find_all = il2cpp_class_get_method_from_name(res, "FindObjectsOfTypeAll", 1);
    if (obj) m_get_name = il2cpp_class_get_method_from_name(obj, "get_name", 0);
    if (comp) {
        m_gcsic = il2cpp_class_get_method_from_name(comp, "GetComponentsInChildren", 2);
        m_gcic = il2cpp_class_get_method_from_name(comp, "GetComponentInChildren", 2);
    }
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
    logf_("helpers: find_all=%p get_name=%p gcic=%p getfont=%p setfont=%p",
          (void *)m_find_all, (void *)m_get_name, (void *)m_gcsic, (void *)p_text_getfont, (void *)p_text_setfont);

    total++; if (td) ok += hook_one(method_ptr(td, "GetText", 2, NULL), (void *)hk_gettext, (void **)&o_gettext, "TextDatabase.GetText(cat,id)", gabase);
    total++; if (sysc) ok += hook_one(method_ptr(sysc, "GetLanguage", 0, NULL), (void *)hk_getlang_sys, (void **)&o_getlang_sys, "SystemDataContainerBase.GetLanguage", gabase);
    total++; if (sysc) ok += hook_one(method_ptr(sysc, "SetLanguage", 1, NULL), (void *)hk_setlang, (void **)&o_setlang, "SystemDataContainerBase.SetLanguage", gabase);
    total++; if (plat) ok += hook_one(method_ptr(plat, "GetLanguage", 0, NULL), (void *)hk_getlang_plat, (void **)&o_getlang_plat, "PlatformManagerBase.GetLanguage", gabase);
    total++; if (textc) ok += hook_one(method_ptr(textc, "set_text", 1, NULL), (void *)hk_settext, (void **)&o_settext, "Text.set_text", gabase);
    total++; if (g_opt_cls) ok += hook_one(method_ptr(g_opt_cls, "refreshLanguageButtons", 0, NULL), (void *)hk_refresh_buttons, (void **)&o_refresh_buttons, "OptionsScreen.refreshLanguageButtons", gabase);
    total++; if (g_opt_cls) ok += hook_one(method_ptr(g_opt_cls, "refreshText", 1, NULL), (void *)hk_refresh_text, (void **)&o_refresh_text, "OptionsScreen.refreshText", gabase);
    logf_("installed %d/%d hooks", ok, total);
    return ok;
}

static void install_all_on_main(void *ctx) {
    int *out = (int *)ctx;
    *out = install_all();
}

/* ------------------------------------------------------------------ class dump (dev only) */
static void dump_all(void) {
    char path[PATH_MAX];
    snprintf(path, sizeof path, "%s/bvi_dump.txt", g_logdir);
    FILE *f = fopen(path, "w");
    if (!f) return;
    uintptr_t base = ga_base_address();
    size_t n = 0;
    const Il2CppAssembly **asms = il2cpp_domain_get_assemblies(il2cpp_domain_get(), &n);
    for (size_t a = 0; a < n; a++) {
        Il2CppImage *img = il2cpp_assembly_get_image(asms[a]);
        const char *iname = il2cpp_image_get_name(img);
        fprintf(f, "### image %s (%zu classes)\n", iname, il2cpp_image_get_class_count(img));
        int full = strncmp(iname, "Assembly-CSharp", 15) == 0 ||
                   (strncmp(iname, "YakAndCo.", 9) == 0 && strstr(iname, "-Epic") == NULL);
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
            fprintf(f, "class %s.%s : %s\n", il2cpp_class_get_namespace(k), il2cpp_class_get_name(k),
                    p ? il2cpp_class_get_name(p) : "-");
            void *it = NULL;
            Il2CppFieldInfo *fi;
            while ((fi = il2cpp_class_get_fields(k, &it))) {
                char *tn = il2cpp_type_get_name(il2cpp_field_get_type(fi));
                fprintf(f, "  F 0x%zX %s %s%s\n", il2cpp_field_get_offset(fi), tn ? tn : "?",
                        il2cpp_field_get_name(fi), (il2cpp_field_get_flags(fi) & 0x10) ? " [static]" : "");
                if (tn) il2cpp_free(tn);
            }
            it = NULL;
            Il2CppMethodInfo *mi;
            while ((mi = il2cpp_class_get_methods(k, &it))) {
                void *mp = *(void **)mi;
                uint32_t ifl = 0;
                uint32_t fl = il2cpp_method_get_flags(mi, &ifl);
                char *rt = il2cpp_type_get_name(il2cpp_method_get_return_type(mi));
                fprintf(f, "  M 0x%llX %s%s %s(",
                        (mp && base) ? (unsigned long long)((uintptr_t)mp - base) : 0ull,
                        (fl & 0x10) ? "static " : "", rt ? rt : "?", il2cpp_method_get_name(mi));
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
static void *status_thread(void *unused) {
    (void)unused;
    char p[PATH_MAX];
    snprintf(p, sizeof p, "%s/bvi_status.txt", g_logdir);
    for (;;) {
        FILE *f = fopen(p, "w");
        if (f) {
            fprintf(f, "entries=%u slot55=%d lang=%d active=%d force=%d gettext_calls=%ld hits=%ld miss=%ld settext_fixed=%ld labels_set=%ld lang_changes=%ld noto=%p futura=%p\n",
                    g_count, g_frca, __atomic_load_n(&g_lang, __ATOMIC_RELAXED), (int)ACTIVE(), g_force,
                    __atomic_load_n(&g_gettext_calls, __ATOMIC_RELAXED),
                    __atomic_load_n(&g_hits, __ATOMIC_RELAXED),
                    __atomic_load_n(&g_miss, __ATOMIC_RELAXED),
                    __atomic_load_n(&g_settext_fixed, __ATOMIC_RELAXED),
                    __atomic_load_n(&g_labels_set, __ATOMIC_RELAXED),
                    __atomic_load_n(&g_lang_changes, __ATOMIC_RELAXED),
                    (void *)g_font_noto, (void *)g_font_futura);
            fclose(f);
        }
        sleep(2);
    }
    return NULL;
}

static int dyld_has_image(const char *substr) {
    uint32_t n = _dyld_image_count();
    for (uint32_t i = 0; i < n; i++) {
        const char *nm = _dyld_get_image_name(i);
        if (nm && strstr(nm, substr)) return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ init */
static void *init_thread(void *unused) {
    (void)unused;
#if defined(__aarch64__)
    const char *arch = "arm64";
#elif defined(__x86_64__)
    const char *arch = "x86_64";
#else
    const char *arch = "unknown";
#endif
    logf_("--- Down in Bermuda Vietnamese pack (macOS/%s) start. root=%s logdir=%s pid=%d",
          arch, g_game_root, g_logdir, (int)getpid());
    char tsv[PATH_MAX];
    snprintf(tsv, sizeof tsv, "%s/strings_vi.tsv", g_datadir);
    if (!table_load(tsv)) { logf_("no translation table - pack disabled"); return NULL; }
    g_force = flag_exists("bvi_force.flag");
    g_trace = flag_exists("bvi_trace.flag");

    for (int i = 0; i < 1200; i++) {
        g_ga_handle = dlopen(g_ga_path, RTLD_NOLOAD | RTLD_LAZY);
        if (g_ga_handle) break;
        usleep(50000);
    }
    if (!g_ga_handle) { logf_("GameAssembly never loaded"); return NULL; }

    /* Wait for EOS SDK (or 3s timeout for non-EOS builds) + delay so IL2CPP/GC init is complete. */
    for (int i = 0; i < 60 && !dyld_has_image("libEOSSDK-Mac-Shipping.dylib"); i++) usleep(50000);
    const char *env_dl = getenv("BVI_DELAY_MS");
    int delay_ms = env_dl ? atoi(env_dl) : 1000;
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
        if (find_class("", "TextDatabase")) ok = 1;
        else usleep(250000);
    }
    if (!ok) { logf_("game classes never appeared - pack disabled"); return NULL; }
    logf_("il2cpp ready, classes found");

    if (flag_exists("bvi_dump.flag")) dump_all();

    int n = 0;
    dispatch_sync_f(dispatch_get_main_queue(), &n, install_all_on_main);
    if (n < 7) logf_("WARNING: only %d/7 hooks installed", n);

    if (flag_exists("bvi_debug.flag")) {
        pthread_t st;
        pthread_attr_t attr;
        pthread_attr_init(&attr);
        pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
        pthread_create(&st, &attr, status_thread, NULL);
        pthread_attr_destroy(&attr);
    }
    return NULL;
}

__attribute__((constructor))
static void bvi_ctor(void) {
    if (__atomic_exchange_n(&g_ctor_once, 1, __ATOMIC_ACQ_REL) != 0) return;

    char exe[PATH_MAX];
    uint32_t sz = sizeof exe;
    if (_NSGetExecutablePath(exe, &sz) != 0) return;
    const char *base = strrchr(exe, '/');
    base = base ? base + 1 : exe;
    if (strcmp(base, "Down in Bermuda") != 0) return;

    init_paths();
    pthread_t th;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    pthread_create(&th, &attr, init_thread, NULL);
    pthread_attr_destroy(&attr);
}
