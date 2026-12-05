/*
 *  Midnight Fight Express trainer -- version.dll proxy (loader + run-time class dump)
 *
 *  Game: Unity 2020.3.32f1 IL2CPP x64 (metadata v27), GOG build.
 *  Route: native version.dll proxy + il2cpp C API looked up by name
 *  (same method as the Ghost Song trainer).  No game file is changed.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <math.h>

#include "mfe_il2cpp.h"
#include "mfe_trainer.h"

__attribute__((used)) const char MFE_TRAINER_MARKER[] = "MFE-TRAINER-DLL-MARKER/" MFE_TRAINER_VERSION;

char g_dir[MAX_PATH];
static char g_logpath[MAX_PATH];
static CRITICAL_SECTION g_log_cs;

void mfe_log(const char *fmt, ...) {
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

const char *mfe_dir(void) { return g_dir; }

int mfe_flag_file(const char *name) {
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\%s", g_dir, name);
    return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES;
}

/* ------------------------------------------------------------ il2cpp lookup */
static int resolve_api(void) {
    HMODULE ga = GetModuleHandleW(L"GameAssembly.dll");
    if (!ga) return 0;
#define MFE_RES(ret, name, args) \
    name = (ret (*) args)GetProcAddress(ga, #name); \
    if (!name) { mfe_log("missing il2cpp export: %s", #name); return 0; }
    MFE_IL2CPP_API(MFE_RES)
#undef MFE_RES
    return 1;
}

Il2CppClass *mfe_find_class(const char *ns, const char *name) {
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

/* ------------------------------------------------------------ module list (G0) */
static void log_modules(const char *tag) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, GetCurrentProcessId());
    if (snap == INVALID_HANDLE_VALUE) return;
    MODULEENTRY32 me; me.dwSize = sizeof me;
    int n = 0;
    char gfx[512]; gfx[0] = 0;
    if (Module32First(snap, &me)) do {
        n++;
        if (_stricmp(me.szModule, "d3d11.dll") == 0 || _stricmp(me.szModule, "d3d12.dll") == 0 ||
            _stricmp(me.szModule, "d3d9.dll") == 0 || _stricmp(me.szModule, "dxgi.dll") == 0 ||
            _stricmp(me.szModule, "vulkan-1.dll") == 0 || _stricmp(me.szModule, "opengl32.dll") == 0 ||
            _strnicmp(me.szModule, "d3d12core", 9) == 0 || _strnicmp(me.szModule, "eos", 3) == 0 ||
            _stricmp(me.szModule, "winmm.dll") == 0 || _stricmp(me.szModule, "dinput8.dll") == 0) {
            size_t l = strlen(gfx);
            snprintf(gfx + l, sizeof gfx - l, "%s ", me.szModule);
        }
    } while (Module32Next(snap, &me));
    CloseHandle(snap);
    mfe_log("modules[%s]: %d loaded; graphics/other: %s", tag, n, gfx);
}

/* ------------------------------------------------------------ run-time class dump */
static void dump_class(FILE *f, Il2CppClass *c, int detail, uintptr_t gabase) {
    const char *ns = il2cpp_class_get_namespace(c);
    const char *nm = il2cpp_class_get_name(c);
    Il2CppClass *par = il2cpp_class_get_parent(c);
    fprintf(f, "class %s%s%s : %s%s\n", ns && ns[0] ? ns : "", ns && ns[0] ? "." : "", nm ? nm : "?",
            par && il2cpp_class_get_name(par) ? il2cpp_class_get_name(par) : "-", il2cpp_class_is_valuetype(c) ? " [struct]" : "");
    if (!detail) return;
    void *it = NULL; Il2CppFieldInfo *fi;
    int is_enum = il2cpp_class_is_enum(c);
    while ((fi = il2cpp_class_get_fields(c, &it)) != NULL) {
        int fl = il2cpp_field_get_flags(fi);
        char *tn = il2cpp_type_get_name(il2cpp_field_get_type(fi));
        if (is_enum && (fl & 0x40)) {           /* literal member: reading its value crashes, print declaration index */
            static int idx; static Il2CppClass *last;
            if (last != c) { last = c; idx = 0; }
            fprintf(f, "    E %s (#%d)\n", il2cpp_field_get_name(fi), idx++);
            continue;
        }
        fprintf(f, "    F %s0x%zX %s %s\n", (fl & 0x10) ? "static " : "", il2cpp_field_get_offset(fi), tn ? tn : "?", il2cpp_field_get_name(fi));
    }
    if (is_enum && nm && (strcmp(nm, "SceneType") == 0 || strcmp(nm, "KeyType") == 0)) {
        /* box each value 0..63 and ask System.Enum.ToString() for its name (only the enums we need) */
        Il2CppClass *en = mfe_find_class("System", "Enum");
        Il2CppMethodInfo *ts = en ? il2cpp_class_get_method_from_name(en, "ToString", 0) : NULL;
        for (int32_t v = 0; ts && v < 64; v++) {
            int32_t tmp = v;
            Il2CppObject *box = il2cpp_value_box(c, &tmp);
            Il2CppObject *exc = NULL;
            Il2CppObject *s = box ? il2cpp_runtime_invoke(ts, box, NULL, &exc) : NULL;
            if (!s || exc) continue;
            int32_t n = il2cpp_string_length(s);
            uint16_t *ch = il2cpp_string_chars(s);
            char name[96]; int k = 0;
            for (int i = 0; i < n && k < 95; i++) name[k++] = ch[i] < 128 ? (char)ch[i] : '?';
            name[k] = 0;
            if (k > 0 && !(name[0] >= '0' && name[0] <= '9') && name[0] != '-') fprintf(f, "    E %s = %d\n", name, v);
        }
    }
    it = NULL; Il2CppMethodInfo *mi;
    while ((mi = il2cpp_class_get_methods(c, &it)) != NULL) {
        uint32_t ifl = 0; uint32_t fl = il2cpp_method_get_flags(mi, &ifl);
        char *rt = il2cpp_type_get_name(il2cpp_method_get_return_type(mi));
        fprintf(f, "    M %s%s %s(", (fl & 0x10) ? "static " : "", rt ? rt : "?", il2cpp_method_get_name(mi));
        uint32_t pc = il2cpp_method_get_param_count(mi);
        for (uint32_t i = 0; i < pc; i++) {
            char *pt = il2cpp_type_get_name(il2cpp_method_get_param(mi, i));
            fprintf(f, "%s%s", i ? ", " : "", pt ? pt : "?");
        }
        void *mp = *(void **)mi;                    /* MethodInfo.methodPointer is the first member */
        fprintf(f, ")  @0x%llX\n", mp ? (unsigned long long)((uintptr_t)mp - gabase) : 0ull);
    }
}

static void dump_all(void) {
    char path[MAX_PATH]; snprintf(path, sizeof path, "%s\\mfe_classdump.txt", g_dir);
    FILE *f = fopen(path, "w");
    if (!f) { mfe_log("dump: cannot write %s", path); return; }
    uintptr_t gabase = (uintptr_t)GetModuleHandleW(L"GameAssembly.dll");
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
    mfe_log("dump: %zu images, %zu classes -> %s", na, total, path);
}

/* extra detail dump for a few engine classes the features depend on (by exact name) */
static void dump_engine_classes(void) {
    static const char *const wanted[][2] = { { "UnityEngine", "Time" }, { "UnityEngine", "Application" },
                                             { "UnityEngine", "Animator" }, { "UnityEngine", "Cursor" },
                                             { "UnityEngine", "Object" }, { "UnityEngine", "Camera" },
                                             { "UnityEngine", "Component" }, { "UnityEngine", "Transform" },
                                             { "UnityEngine", "GameObject" }, { "UnityEngine", "Behaviour" },
                                             { "UnityEngine", "MonoBehaviour" } };
    char path[MAX_PATH]; snprintf(path, sizeof path, "%s\\mfe_engine_dump.txt", g_dir);
    FILE *f = fopen(path, "w");
    if (!f) return;
    uintptr_t gabase = (uintptr_t)GetModuleHandleW(L"GameAssembly.dll");
    for (size_t i = 0; i < sizeof wanted / sizeof wanted[0]; i++) {
        Il2CppClass *c = mfe_find_class(wanted[i][0], wanted[i][1]);
        if (!c) { fprintf(f, "MISSING %s.%s\n", wanted[i][0], wanted[i][1]); continue; }
        dump_class(f, c, 1, gabase);
    }
    fclose(f);
}

/* ------------------------------------------------------------ init */
static DWORD WINAPI init_thread(LPVOID p) {
    (void)p;
    HMODULE self;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCSTR)init_thread, &self);
    char dll[MAX_PATH];
    GetModuleFileNameA(self, dll, MAX_PATH);
    char *s = strrchr(dll, '\\'); if (s) *s = 0;
    snprintf(g_dir, sizeof g_dir, "%s\\MFETrainer", dll);
    CreateDirectoryA(g_dir, NULL);
    snprintf(g_logpath, sizeof g_logpath, "%s\\mfe_trainer.log", g_dir);
    mfe_log("--- Midnight Fight Express trainer %s start. dir=%s pid=%lu", MFE_TRAINER_VERSION, g_dir, GetCurrentProcessId());

    /* Unity 6: the il2cpp runtime is still booting when GameAssembly.dll appears.  Calling its API
     * from our own thread before the first managed code ran ends in "Fatal error in GC".  So wait
     * for d3d11.dll (graphics init comes after il2cpp init) and give the engine a few more seconds. */
    int ok = 0;
    for (int i = 0; i < 720 && !GetModuleHandleW(L"d3d11.dll"); i++) Sleep(250);
    mfe_log("stage: d3d11.dll present=%d", GetModuleHandleW(L"d3d11.dll") != NULL);
    Sleep(6000);
    for (int i = 0; i < 240; i++) {
        if (GetModuleHandleW(L"GameAssembly.dll") && resolve_api()) {
            mfe_log("stage: il2cpp exports resolved");
            if (il2cpp_domain_get()) { ok = 1; break; }
        }
        Sleep(250);
    }
    if (!ok) { mfe_log("il2cpp runtime never came up - trainer disabled"); return 0; }
    mfe_log("il2cpp runtime ready (GameAssembly.dll @ %p)", (void *)GetModuleHandleW(L"GameAssembly.dll"));
    mfe_log("stage: attaching thread");
    il2cpp_thread_attach(il2cpp_domain_get());
    mfe_log("stage: attached");
    log_modules("il2cpp-ready");

    /* wait for the game's own assembly */
    Il2CppClass *probe = NULL;
    for (int i = 0; i < 480 && !probe; i++) { probe = mfe_find_class("", "GameController"); if (!probe) Sleep(250); }
    mfe_log("GameController class: %p", (void *)probe);

    if (mfe_flag_file("trainer_dump.flag")) { dump_all(); dump_engine_classes(); }
    mfe_game_start();
    Sleep(15000);
    log_modules("t+15s");
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r) {
    (void)r;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        HANDLE m = CreateMutexA(NULL, TRUE, "Local\\MidnightFightExpressTrainerInit");
        if (m && GetLastError() == ERROR_ALREADY_EXISTS) return TRUE;
        InitializeCriticalSection(&g_log_cs);
        CreateThread(NULL, 0, init_thread, NULL, 0, NULL);
    }
    return TRUE;
}
