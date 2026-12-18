/*
 *  Agent A: A Puzzle in Disguise - macOS GameAssembly.dylib proxy loader & IL2CPP resolver.
 *
 *  Game: Unity 6000.3.26f1 IL2CPP Universal (arm64 + x86_64), Epic Games Store.
 *  Route: LC_REEXPORT_DYLIB proxy (GameAssembly.dylib -> GameAssembly.dylib.orig)
 *  Coexists with UnityPlayer.dylib proxy (Vietnamese pack) in any install/uninstall order.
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

#include "aa_il2cpp.h"
#include "aa_trainer.h"

__attribute__((used, visibility("default")))
const char AA_TRAINER_MARKER[] = "AA-TRAINER-DYLIB-MARKER/" AA_TRAINER_VERSION;

static char g_dir[PATH_MAX];
static char g_orig_ga_path[PATH_MAX];
static char g_logpath[PATH_MAX];
static void *g_orig_ga_handle;
static pthread_mutex_t g_log_mtx = PTHREAD_MUTEX_INITIALIZER;
static int g_ctor_once;
static int g_poll_tries;
static int g_started;

static void init_paths(void);
__attribute__((constructor)) static void aa_ctor(void);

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

    if (dladdr((void *)aa_ctor, &info) && info.dli_fname) {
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

    const char *env_dir = getenv("AGENTA_TRAINER_DIR");
    const char *home = getenv("HOME");
    char cand[PATH_MAX];

    if (env_dir && env_dir[0] && ensure_writable_dir(env_dir)) {
        snprintf(g_dir, sizeof g_dir, "%s", env_dir);
    } else if (home && home[0]) {
        snprintf(cand, sizeof cand,
                 "%s/Library/Application Support/co.yakand.epic.agentaapuzzleindisguise/AgentATrainer", home);
        if (ensure_writable_dir(cand)) {
            snprintf(g_dir, sizeof g_dir, "%s", cand);
        } else {
            snprintf(cand, sizeof cand, "%s/Library/Application Support/AgentATrainer", home);
            if (ensure_writable_dir(cand))
                snprintf(g_dir, sizeof g_dir, "%s", cand);
            else
                snprintf(g_dir, sizeof g_dir, "/tmp");
        }
    } else {
        snprintf(g_dir, sizeof g_dir, "/tmp");
    }

    snprintf(g_logpath, sizeof g_logpath, "%s/agenta_trainer.log", g_dir);
}

void aa_log(const char *fmt, ...) {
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

const char *aa_dir(void) { return g_dir; }

int aa_flag_file(const char *name) {
    char p[PATH_MAX];
    struct stat st;
    snprintf(p, sizeof p, "%s/%s", g_dir, name);
    return stat(p, &st) == 0 && S_ISREG(st.st_mode);
}

static int resolve_api(void) {
    if (!g_orig_ga_handle) {
        g_orig_ga_handle = dlopen(g_orig_ga_path, RTLD_NOLOAD | RTLD_LAZY);
        if (!g_orig_ga_handle)
            g_orig_ga_handle = dlopen(g_orig_ga_path, RTLD_LAZY);
        if (!g_orig_ga_handle) {
            aa_log("dlopen failed for %s: %s", g_orig_ga_path, dlerror());
            return 0;
        }
    }
#define AA_RES(ret, name, args) \
    name = (ret (*) args)dlsym(g_orig_ga_handle, #name); \
    if (!name) { aa_log("missing il2cpp export: %s", #name); return 0; }
    AA_IL2CPP_API(AA_RES)
#undef AA_RES
    return 1;
}

Il2CppClass *aa_find_class(const char *ns, const char *name) {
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

Il2CppClass *aa_find_class_in(const char *image_name, const char *ns, const char *name) {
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

static void log_modules(const char *tag) {
    uint32_t n = _dyld_image_count();
    char mods[512];
    mods[0] = '\0';
    for (uint32_t i = 0; i < n; i++) {
        const char *img = _dyld_get_image_name(i);
        if (!img) continue;
        const char *base = strrchr(img, '/');
        base = base ? base + 1 : img;
        if (strstr(base, "GameAssembly") || strstr(base, "UnityPlayer") ||
            strstr(base, "Metal") || strstr(base, "AppKit") ||
            strstr(base, "EOSSDK") || strstr(base, "Rewired") ||
            strstr(base, "QuartzCore")) {
            size_t l = strlen(mods);
            if (l + strlen(base) + 2 < sizeof mods)
                snprintf(mods + l, sizeof mods - l, "%s ", base);
        }
    }
    aa_log("modules[%s]: %u images; key: %s", tag, n, mods);
}

static uintptr_t ga_base_address(void) {
    Dl_info info;
    if (il2cpp_domain_get && dladdr((void *)il2cpp_domain_get, &info))
        return (uintptr_t)info.dli_fbase;
    return 0;
}

static void dump_class(FILE *f, Il2CppClass *c, int detail, uintptr_t gabase) {
    const char *ns = il2cpp_class_get_namespace(c);
    const char *nm = il2cpp_class_get_name(c);
    Il2CppClass *par = il2cpp_class_get_parent(c);
    fprintf(f, "class %s%s%s : %s%s\n", ns && ns[0] ? ns : "", ns && ns[0] ? "." : "", nm ? nm : "?",
            par && il2cpp_class_get_name(par) ? il2cpp_class_get_name(par) : "-",
            il2cpp_class_is_valuetype(c) ? " [struct]" : "");
    if (!detail) return;
    void *it = NULL;
    Il2CppFieldInfo *fi;
    int is_enum = il2cpp_class_is_enum(c);
    while ((fi = il2cpp_class_get_fields(c, &it)) != NULL) {
        int fl = il2cpp_field_get_flags(fi);
        char *tn = il2cpp_type_get_name(il2cpp_field_get_type(fi));
        if (is_enum && (fl & 0x40)) {
            int64_t val = 0;
            il2cpp_field_static_get_value(fi, &val);
            fprintf(f, "    E %s = %lld\n", il2cpp_field_get_name(fi), (long long)val);
            if (tn) il2cpp_free(tn);
            continue;
        }
        fprintf(f, "    F %s0x%zX %s %s\n", (fl & 0x10) ? "static " : "",
                il2cpp_field_get_offset(fi), tn ? tn : "?", il2cpp_field_get_name(fi));
        if (tn) il2cpp_free(tn);
    }
    it = NULL;
    Il2CppMethodInfo *mi;
    while ((mi = il2cpp_class_get_methods(c, &it)) != NULL) {
        uint32_t ifl = 0;
        uint32_t fl = il2cpp_method_get_flags(mi, &ifl);
        char *rt = il2cpp_type_get_name(il2cpp_method_get_return_type(mi));
        fprintf(f, "    M %s%s %s(", (fl & 0x10) ? "static " : "", rt ? rt : "?", il2cpp_method_get_name(mi));
        if (rt) il2cpp_free(rt);
        uint32_t pc = il2cpp_method_get_param_count(mi);
        for (uint32_t i = 0; i < pc; i++) {
            char *pt = il2cpp_type_get_name(il2cpp_method_get_param(mi, i));
            fprintf(f, "%s%s", i ? ", " : "", pt ? pt : "?");
            if (pt) il2cpp_free(pt);
        }
        void *mp = *(void **)mi;
        fprintf(f, ")  @0x%llX\n", mp && gabase ? (unsigned long long)((uintptr_t)mp - gabase) : 0ull);
    }
}

static void dump_all(void) {
    char path[PATH_MAX];
    snprintf(path, sizeof path, "%s/aa_classdump.txt", g_dir);
    FILE *f = fopen(path, "w");
    if (!f) return;
    uintptr_t gabase = ga_base_address();
    size_t na = 0;
    const Il2CppAssembly **asms = il2cpp_domain_get_assemblies(il2cpp_domain_get(), &na);
    for (size_t a = 0; a < na; a++) {
        Il2CppImage *img = il2cpp_assembly_get_image(asms[a]);
        const char *iname = il2cpp_image_get_name(img);
        int detail = iname && (strncmp(iname, "Assembly-CSharp", 15) == 0 || strncmp(iname, "YakAndCo.", 9) == 0);
        size_t cc = il2cpp_image_get_class_count(img);
        fprintf(f, "\n#### image %s (%zu classes)%s\n", iname ? iname : "?", cc, detail ? "" : " [names only]");
        for (size_t i = 0; i < cc; i++) {
            Il2CppClass *c = il2cpp_image_get_class(img, i);
            if (c) dump_class(f, c, detail, gabase);
        }
    }
    fclose(f);
    aa_log("dump: wrote %s", path);
}

static void dump_engine_classes(void) {
    static const char *const wanted[][2] = {
        { "UnityEngine", "Time" }, { "UnityEngine", "Object" },
        { "UnityEngine", "Camera" }, { "UnityEngine", "Component" },
        { "UnityEngine", "Transform" }, { "UnityEngine", "GameObject" },
        { "UnityEngine", "Behaviour" }
    };
    char path[PATH_MAX];
    snprintf(path, sizeof path, "%s/aa_engine_dump.txt", g_dir);
    FILE *f = fopen(path, "w");
    if (!f) return;
    uintptr_t gabase = ga_base_address();
    for (size_t i = 0; i < sizeof wanted / sizeof wanted[0]; i++) {
        Il2CppClass *c = aa_find_class_in("UnityEngine.CoreModule.dll", wanted[i][0], wanted[i][1]);
        if (!c) c = aa_find_class(wanted[i][0], wanted[i][1]);
        if (!c) { fprintf(f, "MISSING %s.%s\n", wanted[i][0], wanted[i][1]); continue; }
        dump_class(f, c, 1, gabase);
    }
    fclose(f);
    aa_log("dump: wrote %s", path);
}

static void finish_init(void) {
    if (__atomic_exchange_n(&g_started, 1, __ATOMIC_ACQ_REL) != 0) return;
    aa_log("il2cpp runtime ready (GameAssembly.dylib.orig @ 0x%llx, try=%d)",
           (unsigned long long)ga_base_address(), g_poll_tries);
    log_modules("il2cpp-ready");
    const char *dump_env = getenv("AGENTA_TRAINER_DUMP");
    if ((dump_env && dump_env[0] == '1') || aa_flag_file("trainer_dump.flag")) {
        dump_all();
        dump_engine_classes();
    }
    aa_game_start();
}

static void poll_il2cpp_main(void *ctx) {
    (void)ctx;
    g_poll_tries++;
    if (resolve_api() && aa_overlay_frames() >= 5 && il2cpp_domain_get() != NULL) {
        if (il2cpp_thread_current() != NULL) {
            if (aa_find_class("", "AppDelegate") != NULL) {
                finish_init();
                return;
            }
        } else if (g_poll_tries >= 25) {
            Il2CppThread *att = il2cpp_thread_attach(il2cpp_domain_get());
            int found = (aa_find_class("", "AppDelegate") != NULL);
            if (found) finish_init();
            if (att) il2cpp_thread_detach(att);
            if (found) return;
        }
    }
    if (g_poll_tries < 150) {
        dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(200 * NSEC_PER_MSEC)),
                         dispatch_get_main_queue(), NULL, poll_il2cpp_main);
    } else {
        aa_log("timeout waiting for il2cpp runtime / AppDelegate");
    }
}

__attribute__((constructor))
static void aa_ctor(void) {
    if (__atomic_exchange_n(&g_ctor_once, 1, __ATOMIC_ACQ_REL) != 0) return;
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
    aa_log("Agent A Trainer v%s (macOS/%s) loaded; pid=%d dir=%s",
           AA_TRAINER_VERSION, arch, (int)getpid(), g_dir);

    aa_overlay_start();
    dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(200 * NSEC_PER_MSEC)),
                     dispatch_get_main_queue(), NULL, poll_il2cpp_main);
}
