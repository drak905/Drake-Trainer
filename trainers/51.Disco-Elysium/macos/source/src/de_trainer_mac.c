/*
 *  Disco Elysium macOS Trainer - GameAssembly.dylib proxy loader & IL2CPP resolver.
 *
 *  Route: LC_REEXPORT_DYLIB proxy (GameAssembly.dylib -> GameAssembly.dylib.orig)
 *  Coexists with UnityPlayer.dylib proxy in any install/uninstall order.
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

#include "de_il2cpp.h"
#include "de_trainer.h"

__attribute__((used, visibility("default")))
const char DE_TRAINER_MARKER[] = "DE-TRAINER-DYLIB-MARKER/" DE_TRAINER_VERSION;

static char g_dir[PATH_MAX];
static char g_orig_ga_path[PATH_MAX];
static char g_logpath[PATH_MAX];
static void *g_orig_ga_handle;
static pthread_mutex_t g_log_mtx = PTHREAD_MUTEX_INITIALIZER;
static int g_ctor_once;

static void init_paths(void);
__attribute__((constructor)) static void de_ctor(void);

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

    if (dladdr((void *)de_ctor, &info) && info.dli_fname) {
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

    snprintf(g_orig_ga_path, sizeof g_orig_ga_path, "%s/GameAssembly.dylib.orig", fw_dir);

    const char *env_dir = getenv("DISCO_TRAINER_DIR");
    if (env_dir && env_dir[0]) {
        snprintf(g_dir, sizeof g_dir, "%s", env_dir);
    } else {
        const char *home = getenv("HOME");
        if (home && home[0]) {
            snprintf(g_dir, sizeof g_dir, "%s/Library/Application Support/com.zaumstudio.discoelysium/DiscoTrainer", home);
        } else {
            snprintf(g_dir, sizeof g_dir, "/tmp/DiscoTrainer");
        }
    }
    mkdir_p(g_dir);
    snprintf(g_logpath, sizeof g_logpath, "%s/disco_trainer.log", g_dir);
}

void de_log(const char *fmt, ...) {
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

const char *de_dir(void) { return g_dir; }

static int resolve_api(void) {
    if (!g_orig_ga_handle) {
        g_orig_ga_handle = dlopen(g_orig_ga_path, RTLD_NOLOAD | RTLD_LAZY);
        if (!g_orig_ga_handle)
            g_orig_ga_handle = dlopen(g_orig_ga_path, RTLD_LAZY);
        if (!g_orig_ga_handle) {
            de_log("dlopen failed for %s: %s", g_orig_ga_path, dlerror());
            return 0;
        }
    }
#define DE_RES(ret, name, args) \
    name = (ret (*) args)dlsym(g_orig_ga_handle, #name); \
    if (!name) { de_log("missing il2cpp export: %s", #name); return 0; }
    DE_IL2CPP_API(DE_RES)
#undef DE_RES
    return 1;
}

Il2CppClass *de_find_class(const char *ns, const char *name) {
    size_t count = 0;
    Il2CppDomain *dom = il2cpp_domain_get();
    if (!dom) return NULL;
    const Il2CppAssembly **asms = il2cpp_domain_get_assemblies(dom, &count);
    if (!asms) return NULL;
    for (size_t i = 0; i < count; i++) {
        Il2CppImage *img = il2cpp_assembly_get_image(asms[i]);
        if (!img) continue;
        Il2CppClass *c = il2cpp_class_from_name(img, ns ? ns : "", name);
        if (c) return c;
    }
    return NULL;
}

Il2CppClass *de_find_class_in(const char *image_name, const char *ns, const char *name) {
    size_t count = 0;
    Il2CppDomain *dom = il2cpp_domain_get();
    if (!dom) return NULL;
    const Il2CppAssembly **asms = il2cpp_domain_get_assemblies(dom, &count);
    if (!asms) return NULL;
    for (size_t i = 0; i < count; i++) {
        Il2CppImage *img = il2cpp_assembly_get_image(asms[i]);
        if (!img) continue;
        const char *iname = il2cpp_image_get_name(img);
        if (iname && image_name && strcmp(iname, image_name) == 0)
            return il2cpp_class_from_name(img, ns ? ns : "", name);
    }
    return NULL;
}

static int g_poll_tries = 0;

static void poll_il2cpp_main(void *ctx) {
    (void)ctx;
    g_poll_tries++;
    if (resolve_api() && il2cpp_thread_current() != NULL) {
        Il2CppDomain *dom = il2cpp_domain_get();
        if (dom && de_find_class_in("Assembly-CSharp.dll", "Voidforge", "UpdateManager")) {
            de_log("il2cpp ready on main thread (try=%d); installing hooks", g_poll_tries);
            de_game_start();
            return;
        }
    }
    if (g_poll_tries < 150) {
        dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(200 * NSEC_PER_MSEC)),
                         dispatch_get_main_queue(), NULL, poll_il2cpp_main);
    } else {
        de_log("timeout waiting for il2cpp_thread_current / Assembly-CSharp.dll");
    }
}

__attribute__((constructor))
static void de_ctor(void) {
    if (__atomic_exchange_n(&g_ctor_once, 1, __ATOMIC_ACQ_REL)) return;
    init_paths();
    FILE *f = fopen(g_logpath, "w");
    if (f) fclose(f);

#if defined(__aarch64__)
    const char *arch = "arm64";
#elif defined(__x86_64__)
    const char *arch = "x86_64";
#else
    const char *arch = "unknown";
#endif
    de_log("Disco Elysium macOS Trainer v%s (%s) loaded", DE_TRAINER_VERSION, arch);
    de_log("data dir: %s", g_dir);

    de_overlay_start();
    dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(200 * NSEC_PER_MSEC)),
                     dispatch_get_main_queue(), NULL, poll_il2cpp_main);
}
