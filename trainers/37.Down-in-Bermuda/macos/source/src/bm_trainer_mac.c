/*
 *  Down in Bermuda trainer -- macOS GameAssembly.dylib proxy loader + class dump
 *
 *  Game: Unity 6000.3.26f1 IL2CPP Universal (arm64 + x86_64), Epic Games Store.
 *  Route: LC_REEXPORT_DYLIB proxy (GameAssembly.dylib -> GameAssembly.dylib.orig)
 *  + il2cpp C API looked up by name at runtime.  No game binary code is modified.
 */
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

#include "bm_il2cpp.h"
#include "bm_trainer.h"

__attribute__((used, visibility("default")))
const char BM_TRAINER_MARKER[] = "BM-TRAINER-DYLIB-MARKER/" BM_TRAINER_VERSION;

static char g_dir[PATH_MAX];
static char g_orig_ga_path[PATH_MAX];
static char g_logpath[PATH_MAX];
static void *g_orig_ga_handle;
static pthread_mutex_t g_log_mtx = PTHREAD_MUTEX_INITIALIZER;
static int g_ctor_once;

static void init_paths(void);
__attribute__((constructor)) static void bm_ctor(void);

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

    if (dladdr((void *)bm_ctor, &info) && info.dli_fname) {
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

    /* Derive game root by stripping /Contents/Frameworks (or /Contents/MacOS) */
    char root[PATH_MAX];
    snprintf(root, sizeof root, "%s", fw_dir);
    static const char kFwSuffix[] = "/Contents/Frameworks";
    size_t rlen = strlen(root);
    size_t slen = sizeof(kFwSuffix) - 1;
    if (rlen > slen && strcmp(root + rlen - slen, kFwSuffix) == 0) {
        root[rlen - slen] = '\0';
    } else {
        char *contents = strstr(root, "/Contents/");
        if (contents && contents != root) *contents = '\0';
    }

    if (root[0] && access(root, W_OK) == 0) {
        snprintf(g_dir, sizeof g_dir, "%s", root);
    } else {
        const char *home = getenv("HOME");
        if (home && home[0]) {
            snprintf(g_dir, sizeof g_dir, "%s/Library/Application Support/DownInBermudaTrainer", home);
            mkdir_p(g_dir);
        } else {
            snprintf(g_dir, sizeof g_dir, "/tmp");
        }
    }
    snprintf(g_logpath, sizeof g_logpath, "%s/bermuda_trainer.log", g_dir);
}

void bm_log(const char *fmt, ...) {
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

const char *bm_dir(void) { return g_dir; }

int bm_flag_file(const char *name) {
    char p[PATH_MAX];
    struct stat st;
    snprintf(p, sizeof p, "%s/%s", g_dir, name);
    return stat(p, &st) == 0 && S_ISREG(st.st_mode);
}

/* ------------------------------------------------------------ il2cpp lookup */
static int resolve_api(void) {
    if (!g_orig_ga_handle) {
        g_orig_ga_handle = dlopen(g_orig_ga_path, RTLD_NOLOAD | RTLD_LAZY);
        if (!g_orig_ga_handle)
            g_orig_ga_handle = dlopen(g_orig_ga_path, RTLD_LAZY);
        if (!g_orig_ga_handle) {
            bm_log("dlopen failed for %s: %s", g_orig_ga_path, dlerror());
            return 0;
        }
    }
#define BM_RES(ret, name, args) \
    name = (ret (*) args)dlsym(g_orig_ga_handle, #name); \
    if (!name) { bm_log("missing il2cpp export: %s", #name); return 0; }
    BM_IL2CPP_API(BM_RES)
#undef BM_RES
    return 1;
}

Il2CppClass *bm_find_class(const char *ns, const char *name) {
    size_t count = 0;
    Il2CppDomain *dom = il2cpp_domain_get();
    if (!dom) return NULL;
    const Il2CppAssembly **asms = il2cpp_domain_get_assemblies(dom, &count);
    if (!asms) return NULL;
    for (size_t i = 0; i < count; i++) {
        Il2CppImage *img = il2cpp_assembly_get_image(asms[i]);
        if (!img) continue;
        Il2CppClass *c = il2cpp_class_from_name(img, ns, name);
        if (c) return c;
    }
    return NULL;
}

/* ------------------------------------------------------------ module list */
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
            strstr(base, "YakMacUtils") || strstr(base, "QuartzCore")) {
            size_t l = strlen(mods);
            if (l + strlen(base) + 2 < sizeof mods)
                snprintf(mods + l, sizeof mods - l, "%s ", base);
        }
    }
    bm_log("modules[%s]: %u images loaded; key: %s", tag, n, mods);
}

/* ------------------------------------------------------------ run-time class dump */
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
            static int idx;
            static Il2CppClass *last;
            if (last != c) { last = c; idx = 0; }
            fprintf(f, "    E %s (#%d)\n", il2cpp_field_get_name(fi), idx++);
            continue;
        }
        fprintf(f, "    F %s0x%zX %s %s\n", (fl & 0x10) ? "static " : "",
                il2cpp_field_get_offset(fi), tn ? tn : "?", il2cpp_field_get_name(fi));
    }
    if (is_enum && nm && (strcmp(nm, "SceneType") == 0 || strcmp(nm, "KeyType") == 0)) {
        Il2CppClass *en = bm_find_class("System", "Enum");
        Il2CppMethodInfo *ts = en ? il2cpp_class_get_method_from_name(en, "ToString", 0) : NULL;
        for (int32_t v = 0; ts && v < 64; v++) {
            int32_t tmp = v;
            Il2CppObject *box = il2cpp_value_box(c, &tmp);
            Il2CppObject *exc = NULL;
            Il2CppObject *s = box ? il2cpp_runtime_invoke(ts, box, NULL, &exc) : NULL;
            if (!s || exc) continue;
            int32_t n = il2cpp_string_length(s);
            uint16_t *ch = il2cpp_string_chars(s);
            char name[96];
            int k = 0;
            for (int i = 0; i < n && k < 95; i++) name[k++] = ch[i] < 128 ? (char)ch[i] : '?';
            name[k] = 0;
            if (k > 0 && !(name[0] >= '0' && name[0] <= '9') && name[0] != '-')
                fprintf(f, "    E %s = %d\n", name, v);
        }
    }
    it = NULL;
    Il2CppMethodInfo *mi;
    while ((mi = il2cpp_class_get_methods(c, &it)) != NULL) {
        uint32_t ifl = 0;
        uint32_t fl = il2cpp_method_get_flags(mi, &ifl);
        char *rt = il2cpp_type_get_name(il2cpp_method_get_return_type(mi));
        fprintf(f, "    M %s%s %s(", (fl & 0x10) ? "static " : "", rt ? rt : "?", il2cpp_method_get_name(mi));
        uint32_t pc = il2cpp_method_get_param_count(mi);
        for (uint32_t i = 0; i < pc; i++) {
            char *pt = il2cpp_type_get_name(il2cpp_method_get_param(mi, i));
            fprintf(f, "%s%s", i ? ", " : "", pt ? pt : "?");
        }
        void *mp = *(void **)mi;
        fprintf(f, ")  @0x%llX\n", mp && gabase ? (unsigned long long)((uintptr_t)mp - gabase) : 0ull);
    }
}

static void dump_all(void) {
    char path[PATH_MAX];
    snprintf(path, sizeof path, "%s/bm_classdump.txt", g_dir);
    FILE *f = fopen(path, "w");
    if (!f) { bm_log("dump: cannot write %s", path); return; }
    uintptr_t gabase = ga_base_address();
    size_t na = 0;
    const Il2CppAssembly **asms = il2cpp_domain_get_assemblies(il2cpp_domain_get(), &na);
    size_t total = 0;
    for (size_t a = 0; a < na; a++) {
        Il2CppImage *img = il2cpp_assembly_get_image(asms[a]);
        const char *iname = il2cpp_image_get_name(img);
        int detail = iname && (strncmp(iname, "Assembly-CSharp", 15) == 0 || strncmp(iname, "YakAndCo.", 9) == 0);
        size_t cc = il2cpp_image_get_class_count(img);
        fprintf(f, "\n#### image %s (%zu classes)%s\n", iname ? iname : "?", cc, detail ? "" : " [names only]");
        for (size_t i = 0; i < cc; i++) {
            Il2CppClass *c = il2cpp_image_get_class(img, i);
            if (c) { dump_class(f, c, detail, gabase); total++; if (detail) fflush(f); }
        }
    }
    fclose(f);
    bm_log("dump: %zu images, %zu classes -> %s", na, total, path);
}

static void dump_engine_classes(void) {
    static const char *const wanted[][2] = {
        { "UnityEngine", "Time" }, { "UnityEngine", "Application" },
        { "UnityEngine", "Screen" }, { "UnityEngine", "Cursor" },
        { "UnityEngine", "Object" }, { "UnityEngine", "Camera" },
        { "UnityEngine", "Component" }, { "UnityEngine", "Transform" },
        { "UnityEngine", "GameObject" }, { "UnityEngine", "Behaviour" },
        { "UnityEngine", "MonoBehaviour" }
    };
    char path[PATH_MAX];
    snprintf(path, sizeof path, "%s/bm_engine_dump.txt", g_dir);
    FILE *f = fopen(path, "w");
    if (!f) return;
    uintptr_t gabase = ga_base_address();
    for (size_t i = 0; i < sizeof wanted / sizeof wanted[0]; i++) {
        Il2CppClass *c = bm_find_class(wanted[i][0], wanted[i][1]);
        if (!c) { fprintf(f, "MISSING %s.%s\n", wanted[i][0], wanted[i][1]); continue; }
        dump_class(f, c, 1, gabase);
    }
    fclose(f);
}

/* ------------------------------------------------------------ init */
static void *init_thread(void *p) {
    (void)p;
#if defined(__aarch64__)
    const char *arch = "arm64";
#elif defined(__x86_64__)
    const char *arch = "x86_64";
#else
    const char *arch = "unknown";
#endif
    bm_log("--- Down in Bermuda trainer %s (macOS/%s) start. dir=%s pid=%d orig=%s",
           BM_TRAINER_VERSION, arch, g_dir, (int)getpid(), g_orig_ga_path);

    /* Hook Metal + AppKit early so no frame or event is missed.  Does not touch IL2CPP. */
    bm_overlay_start();

    /* Wait until Unity has rendered several Metal frames (confirming runtime/GC init is complete),
     * then wait an extra 1s before calling il2cpp_domain_get / il2cpp_thread_attach. */
    for (int i = 0; i < 200 && bm_overlay_frames() < 5; i++) usleep(100000);
    bm_log("stage: overlay frames=%ld", bm_overlay_frames());
    usleep(1000000);

    int ok = 0;
    for (int i = 0; i < 240; i++) {
        if (resolve_api()) {
            if (i == 0 || (i % 20) == 0) bm_log("stage: il2cpp exports resolved");
            if (il2cpp_domain_get()) { ok = 1; break; }
        }
        usleep(250000);
    }
    if (!ok) {
        bm_log("il2cpp runtime never came up - trainer disabled");
        return NULL;
    }

    bm_log("il2cpp runtime ready (GameAssembly.dylib.orig @ 0x%llx)", (unsigned long long)ga_base_address());
    bm_log("stage: attaching thread");
    il2cpp_thread_attach(il2cpp_domain_get());
    bm_log("stage: attached");
    log_modules("il2cpp-ready");

    /* Wait for the game's own assembly */
    Il2CppClass *probe = NULL;
    for (int i = 0; i < 240 && !probe; i++) {
        probe = bm_find_class("", "AppDelegate");
        if (!probe) usleep(250000);
    }
    bm_log("AppDelegate class: %p", (void *)probe);

    if (bm_flag_file("trainer_dump.flag")) { dump_all(); dump_engine_classes(); }
    bm_game_start();
    sleep(15);
    log_modules("t+15s");
    return NULL;
}

__attribute__((constructor))
static void bm_ctor(void) {
    if (__atomic_exchange_n(&g_ctor_once, 1, __ATOMIC_ACQ_REL) != 0) return;
    init_paths();
    pthread_t th;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    pthread_create(&th, &attr, init_thread, NULL);
    pthread_attr_destroy(&attr);
}
