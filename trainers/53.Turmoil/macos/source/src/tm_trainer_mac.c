/*
 *  Turmoil - macOS libmonobdwgc-2.0.dylib proxy loader, mono_runtime_invoke
 *  interposer, and Mono metadata resolver.
 *
 *  Game: Unity 2020.3.47f1 Mono Universal (arm64 + x86_64), Epic Games Store.
 *  Route: LC_REEXPORT_DYLIB proxy (libmonobdwgc-2.0.dylib -> libmonobdwgc-2.0.dylib.orig)
 *         + exported mono_runtime_invoke wrapper (no binary patching of .orig).
 *  Coexists with UnityPlayer.dylib (Phase 2 Vietnamese Pack) and never touches EOSManager.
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

#include "tm_mono.h"
#include "tm_trainer.h"

__attribute__((used, visibility("default")))
const char TM_TRAINER_MARKER[] = "TM-TRAINER-DYLIB-MARKER/" TM_TRAINER_VERSION;

static char g_dir[PATH_MAX];
static char g_orig_mono_path[PATH_MAX];
static char g_managed_dir[PATH_MAX];
static char g_logpath[PATH_MAX];
static void *g_orig_handle;
static pthread_mutex_t g_log_mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_once_t  g_api_once = PTHREAD_ONCE_INIT;

static int g_api_ok;
static int g_is_turmoil;
static int g_ctor_once;
static int g_poll_tries;
static int g_resolved;
static int g_resolving_lock;

static MonoMethod *m_hook_startup_awake;
static MonoMethod *m_hook_gameupdate_update;
static MonoMethod *m_hook_mainstreet_update;
static MonoMethod *m_hook_level_update;
static MonoMethod *m_hook_level_fixed;

static __thread int t_in_trainer;

#define MAX_CACHED_IMAGES 128
typedef struct CachedImage {
    MonoImage *img;
    char name[128];
} CachedImage;
static CachedImage g_images[MAX_CACHED_IMAGES];
static int g_n_images;

__attribute__((constructor)) static void tm_ctor(void);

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

static int ensure_writable_dir(const char *path) {
    if (!path || !path[0]) return 0;
    mkdir_p(path);
    return access(path, W_OK) == 0;
}

static void init_paths(void) {
    Dl_info info;
    char dylib_path[PATH_MAX];
    char resolved[PATH_MAX];
    dylib_path[0] = '\0';

    if (dladdr((void *)tm_ctor, &info) && info.dli_fname) {
        if (realpath(info.dli_fname, resolved))
            snprintf(dylib_path, sizeof dylib_path, "%s", resolved);
        else
            snprintf(dylib_path, sizeof dylib_path, "%s", info.dli_fname);
    }

    char fw_dir[PATH_MAX];
    snprintf(fw_dir, sizeof fw_dir, "%s", dylib_path);
    char *slash = strrchr(fw_dir, '/');
    if (slash) *slash = '\0';
    else snprintf(fw_dir, sizeof fw_dir, ".");

    snprintf(g_orig_mono_path, sizeof g_orig_mono_path, "%s/libmonobdwgc-2.0.dylib.orig", fw_dir);
    snprintf(g_managed_dir, sizeof g_managed_dir, "%s/../Resources/Data/Managed", fw_dir);

    const char *env_dir = getenv("TURMOIL_TRAINER_DIR");
    const char *home = getenv("HOME");
    char cand[PATH_MAX];

    if (env_dir && env_dir[0] && ensure_writable_dir(env_dir)) {
        snprintf(g_dir, sizeof g_dir, "%s", env_dir);
    } else if (home && home[0]) {
        snprintf(cand, sizeof cand,
                 "%s/Library/Application Support/com.Gamious.Turmoil/TurmoilTrainer", home);
        if (ensure_writable_dir(cand)) {
            snprintf(g_dir, sizeof g_dir, "%s", cand);
        } else {
            snprintf(cand, sizeof cand, "%s/Library/Application Support/TurmoilTrainer", home);
            if (ensure_writable_dir(cand))
                snprintf(g_dir, sizeof g_dir, "%s", cand);
            else
                snprintf(g_dir, sizeof g_dir, "/tmp");
        }
    } else {
        snprintf(g_dir, sizeof g_dir, "/tmp");
    }

    snprintf(g_logpath, sizeof g_logpath, "%s/turmoil_trainer.log", g_dir);
}

void tm_log(const char *fmt, ...) {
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

const char *tm_dir(void) { return g_dir; }

int tm_flag_file(const char *name) {
    char p[PATH_MAX];
    struct stat st;
    snprintf(p, sizeof p, "%s/%s", g_dir, name);
    return stat(p, &st) == 0 && S_ISREG(st.st_mode);
}

static void init_orig_api_once(void) {
    if (!g_orig_mono_path[0]) init_paths();
    g_orig_handle = dlopen(g_orig_mono_path, RTLD_NOLOAD | RTLD_LAZY);
    if (!g_orig_handle)
        g_orig_handle = dlopen(g_orig_mono_path, RTLD_LAZY);
    if (!g_orig_handle) {
        tm_log("dlopen failed for %s: %s", g_orig_mono_path, dlerror());
        return;
    }

    orig_mono_runtime_invoke = (MonoObject *(*)(MonoMethod *, void *, void **, MonoObject **))
        dlsym(g_orig_handle, "mono_runtime_invoke");
    if (!orig_mono_runtime_invoke) {
        tm_log("missing mono export: mono_runtime_invoke");
        return;
    }

#define TM_RES(ret, name, args) \
    name = (ret (*) args)dlsym(g_orig_handle, #name); \
    if (!name) { tm_log("missing mono export: %s", #name); return; }
    TM_MONO_API(TM_RES)
#undef TM_RES

    g_api_ok = 1;
}

static void ensure_orig_api(void) {
    pthread_once(&g_api_once, init_orig_api_once);
}

MonoDomain *tm_mono_domain(void) {
    if (!g_api_ok || !mono_get_root_domain) return NULL;
    MonoDomain *d = mono_domain_get ? mono_domain_get() : NULL;
    return d ? d : mono_get_root_domain();
}

static void on_assembly_cb(void *data, void *user_data) {
    (void)user_data;
    MonoAssembly *a = (MonoAssembly *)data;
    if (!a || !mono_assembly_get_image || !mono_image_get_name) return;
    MonoImage *img = mono_assembly_get_image(a);
    if (!img) return;
    const char *iname = mono_image_get_name(img);
    if (!iname || !iname[0]) return;
    for (int i = 0; i < g_n_images; i++) {
        if (g_images[i].img == img) return;
    }
    if (g_n_images < MAX_CACHED_IMAGES) {
        g_images[g_n_images].img = img;
        snprintf(g_images[g_n_images].name, sizeof g_images[g_n_images].name, "%s", iname);
        g_n_images++;
    }
}

static void refresh_images(void) {
    if (!mono_assembly_foreach) return;
    mono_assembly_foreach(on_assembly_cb, NULL);
}

static int image_name_matches(const char *actual, const char *wanted) {
    if (!actual || !wanted) return 0;
    if (strcmp(actual, wanted) == 0) return 1;
    size_t wl = strlen(wanted);
    size_t al = strlen(actual);
    if (al == wl + 4 && strncmp(actual, wanted, wl) == 0 && strcmp(actual + wl, ".dll") == 0)
        return 1;
    if (wl == al + 4 && strncmp(wanted, actual, al) == 0 && strcmp(wanted + al, ".dll") == 0)
        return 1;
    return 0;
}

MonoImage *tm_get_image(const char *name) {
    if (!name || !g_api_ok) return NULL;
    for (int i = 0; i < g_n_images; i++) {
        if (image_name_matches(g_images[i].name, name))
            return g_images[i].img;
    }
    refresh_images();
    for (int i = 0; i < g_n_images; i++) {
        if (image_name_matches(g_images[i].name, name))
            return g_images[i].img;
    }
    MonoDomain *dom = tm_mono_domain();
    if (dom && mono_domain_assembly_open) {
        char cand[PATH_MAX];
        MonoAssembly *a = mono_domain_assembly_open(dom, name);
        if (!a && !strstr(name, ".dll")) {
            snprintf(cand, sizeof cand, "%s.dll", name);
            a = mono_domain_assembly_open(dom, cand);
        }
        if (!a && g_managed_dir[0]) {
            snprintf(cand, sizeof cand, "%s/%s%s", g_managed_dir, name, strstr(name, ".dll") ? "" : ".dll");
            a = mono_domain_assembly_open(dom, cand);
        }
        if (a) {
            MonoImage *img = mono_assembly_get_image(a);
            if (img) {
                refresh_images();
                return img;
            }
        }
    }
    return NULL;
}

MonoClass *tm_find_class_in(const char *image_name, const char *ns, const char *name) {
    MonoImage *img = tm_get_image(image_name);
    if (!img || !mono_class_from_name) return NULL;
    return mono_class_from_name(img, ns ? ns : "", name);
}

MonoClass *tm_find_class(const char *ns, const char *name) {
    if (!g_api_ok || !mono_class_from_name) return NULL;
    if (g_n_images == 0) refresh_images();
    for (int i = 0; i < g_n_images; i++) {
        MonoClass *c = mono_class_from_name(g_images[i].img, ns ? ns : "", name);
        if (c) return c;
    }
    refresh_images();
    for (int i = 0; i < g_n_images; i++) {
        MonoClass *c = mono_class_from_name(g_images[i].img, ns ? ns : "", name);
        if (c) return c;
    }
    return NULL;
}

static uintptr_t mono_base_address(void) {
    Dl_info info;
    if (orig_mono_runtime_invoke && dladdr((void *)orig_mono_runtime_invoke, &info))
        return (uintptr_t)info.dli_fbase;
    return 0;
}

static void log_modules(const char *tag) {
    uint32_t n = _dyld_image_count();
    char mods[512];
    mods[0] = '\0';
    for (uint32_t i = 0; i < n; i++) {
        const char *img = _dyld_get_image_name(i);
        if (!img) continue;
        const char *base = strrchr(img, '/');
        base = base ? base + 1 : img;
        if (strstr(base, "libmonobdwgc") || strstr(base, "UnityPlayer") ||
            strstr(base, "Metal") || strstr(base, "AppKit") ||
            strstr(base, "EOSSDK") || strstr(base, "QuartzCore")) {
            size_t l = strlen(mods);
            if (l + strlen(base) + 2 < sizeof mods)
                snprintf(mods + l, sizeof mods - l, "%s ", base);
        }
    }
    tm_log("modules[%s]: %u images; key: %s", tag, n, mods);
}

static void try_resolve_targets(void) {
    if (__atomic_load_n(&g_resolved, __ATOMIC_ACQUIRE)) return;
    if (__atomic_exchange_n(&g_resolving_lock, 1, __ATOMIC_ACQ_REL) != 0) return;

    if (!g_api_ok || !mono_get_root_domain || !mono_thread_current) {
        __atomic_store_n(&g_resolving_lock, 0, __ATOMIC_RELEASE);
        return;
    }
    MonoDomain *dom = tm_mono_domain();
    if (!dom || !mono_thread_current()) {
        __atomic_store_n(&g_resolving_lock, 0, __ATOMIC_RELEASE);
        return;
    }

    MonoImage *img_ac = tm_get_image("Assembly-CSharp");
    MonoImage *img_tm = tm_get_image("Turmoil");
    MonoImage *img_uc = tm_get_image("UnityEngine.CoreModule");
    if (!img_ac || !img_tm || !img_uc) {
        __atomic_store_n(&g_resolving_lock, 0, __ATOMIC_RELEASE);
        return;
    }

    tm_log("mono runtime ready (libmonobdwgc-2.0.dylib.orig @ 0x%llx, tries=%d, images=%d)",
           (unsigned long long)mono_base_address(), g_poll_tries, g_n_images);
    log_modules("mono-ready");

    int ok = tm_game_init(&m_hook_startup_awake,
                          &m_hook_gameupdate_update,
                          &m_hook_mainstreet_update,
                          &m_hook_level_update,
                          &m_hook_level_fixed);
    if (ok) {
        __atomic_store_n(&g_resolved, 1, __ATOMIC_RELEASE);
    }
    __atomic_store_n(&g_resolving_lock, 0, __ATOMIC_RELEASE);
}

__attribute__((used, visibility("default")))
MonoObject *mono_runtime_invoke(MonoMethod *method, void *obj, void **params, MonoObject **exc) {
    ensure_orig_api();
    if (!orig_mono_runtime_invoke) return NULL;

    if (!__atomic_load_n(&g_is_turmoil, __ATOMIC_ACQUIRE) || t_in_trainer)
        return orig_mono_runtime_invoke(method, obj, params, exc);

    if (!__atomic_load_n(&g_resolved, __ATOMIC_ACQUIRE)) {
        if (g_api_ok && method && mono_method_get_name && mono_get_root_domain && mono_thread_current) {
            if (mono_get_root_domain() && mono_thread_current()) {
                const char *mn = mono_method_get_name(method);
                if (mn && (strcmp(mn, "Awake") == 0 || strcmp(mn, "Update") == 0 || strcmp(mn, "FixedUpdate") == 0)) {
                    t_in_trainer = 1;
                    try_resolve_targets();
                    t_in_trainer = 0;
                }
            }
        }
    }

    if (__atomic_load_n(&g_resolved, __ATOMIC_ACQUIRE) && method) {
        int src = -1;
        if      (method == m_hook_level_update)      src = TM_SRC_LEVEL_UPDATE;
        else if (method == m_hook_level_fixed)       src = TM_SRC_LEVEL_FIXED;
        else if (method == m_hook_mainstreet_update) src = TM_SRC_MAINSTREET;
        else if (method == m_hook_gameupdate_update) src = TM_SRC_GAMEUPDATE;
        else if (method == m_hook_startup_awake)     src = TM_SRC_STARTUP;

        if (src >= 0) {
            MonoObject *ret = orig_mono_runtime_invoke(method, obj, params, exc);
            t_in_trainer = 1;
            tm_on_tick(src, obj);
            t_in_trainer = 0;
            return ret;
        }
    }

    return orig_mono_runtime_invoke(method, obj, params, exc);
}

static void poll_mono_main(void *ctx) {
    (void)ctx;
    if (__atomic_load_n(&g_resolved, __ATOMIC_ACQUIRE)) return;
    g_poll_tries++;
    ensure_orig_api();
    if (g_api_ok && mono_get_root_domain && mono_get_root_domain() != NULL &&
        mono_thread_current && mono_thread_current() != NULL) {
        t_in_trainer = 1;
        try_resolve_targets();
        t_in_trainer = 0;
        if (__atomic_load_n(&g_resolved, __ATOMIC_ACQUIRE)) return;
    }
    if (g_poll_tries < 1500) {
        dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(10 * NSEC_PER_MSEC)),
                         dispatch_get_main_queue(), NULL, poll_mono_main);
    } else {
        tm_log("timeout waiting for Mono domain / Turmoil assemblies");
    }
}

static int is_turmoil_process(void) {
    char exe[PATH_MAX];
    uint32_t sz = sizeof exe;
    if (_NSGetExecutablePath(exe, &sz) != 0) return 0;
    const char *base = strrchr(exe, '/');
    base = base ? base + 1 : exe;
    return strcmp(base, "Turmoil") == 0;
}

__attribute__((constructor))
static void tm_ctor(void) {
    if (__atomic_exchange_n(&g_ctor_once, 1, __ATOMIC_ACQ_REL) != 0) return;
    init_paths();
    if (!is_turmoil_process()) return;

    __atomic_store_n(&g_is_turmoil, 1, __ATOMIC_RELEASE);
    FILE *f = fopen(g_logpath, "w");
    if (f) fclose(f);

#if defined(__aarch64__)
    const char *arch = "arm64";
#elif defined(__x86_64__)
    const char *arch = "x86_64";
#else
    const char *arch = "unknown";
#endif
    tm_log("Turmoil Trainer v%s loaded (arch=%s, dir=%s)", TM_TRAINER_VERSION, arch, g_dir);
    ensure_orig_api();
    tm_overlay_start();

    dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(10 * NSEC_PER_MSEC)),
                     dispatch_get_main_queue(), NULL, poll_mono_main);
}

__attribute__((destructor))
static void tm_dtor(void) {
    if (__atomic_load_n(&g_is_turmoil, __ATOMIC_ACQUIRE))
        tm_game_on_exit();
}
