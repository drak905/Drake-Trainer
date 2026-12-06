#include <windows.h>

#include <cwchar>

#include "fr_game.h"

namespace {

HMODULE g_realVersion = nullptr;
HANDLE g_initThread = nullptr;

bool IsTargetProcessFramed() {
    wchar_t path[MAX_PATH] = {};
    DWORD len = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return false;
    }
    const wchar_t* base = wcsrchr(path, L'\\');
    base = base ? (base + 1) : path;
    return _wcsicmp(base, L"Framed.exe") == 0;
}

DWORD WINAPI InitWorkerThread(LPVOID) {
    fr::TraceLine("InitWorkerThread started.");
    if (!fr::InitHooks()) {
        fr::LogLine("Trainer initialization aborted or failed.");
    }
    return 0;
}

} // namespace

// Export table pointers read by naked proxy jump thunks (must keep order with version.def)
extern "C" FARPROC g_verFuncs[17] = {nullptr};

static void EnsureRealVersionLoaded() {
    if (g_realVersion) {
        return;
    }
    wchar_t sysDir[MAX_PATH] = {};
    UINT n = GetSystemDirectoryW(sysDir, MAX_PATH);
    if (n == 0 || n + 16 >= MAX_PATH) {
        return;
    }
    wcscat_s(sysDir, MAX_PATH, L"\\version.dll");
    g_realVersion = LoadLibraryW(sysDir);
    if (!g_realVersion) {
        return;
    }

    static const char* const kNames[17] = {
        "GetFileVersionInfoA",
        "GetFileVersionInfoByHandle",
        "GetFileVersionInfoExA",
        "GetFileVersionInfoExW",
        "GetFileVersionInfoSizeA",
        "GetFileVersionInfoSizeExA",
        "GetFileVersionInfoSizeExW",
        "GetFileVersionInfoSizeW",
        "GetFileVersionInfoW",
        "VerFindFileA",
        "VerFindFileW",
        "VerInstallFileA",
        "VerInstallFileW",
        "VerLanguageNameA",
        "VerLanguageNameW",
        "VerQueryValueA",
        "VerQueryValueW",
    };
    for (int i = 0; i < 17; ++i) {
        g_verFuncs[i] = GetProcAddress(g_realVersion, kNames[i]);
    }
}

#define DEFINE_PROXY_THUNK(idx, name)                              \
    extern "C" __attribute__((naked)) void Proxy_##name() {        \
        __asm__ volatile(                                          \
            ".intel_syntax noprefix\n"                             \
            "mov eax, offset _g_verFuncs\n"                        \
            "jmp dword ptr [eax + " #idx " * 4]\n"                 \
            ".att_syntax prefix\n");                               \
    }

DEFINE_PROXY_THUNK(0,  GetFileVersionInfoA)
DEFINE_PROXY_THUNK(1,  GetFileVersionInfoByHandle)
DEFINE_PROXY_THUNK(2,  GetFileVersionInfoExA)
DEFINE_PROXY_THUNK(3,  GetFileVersionInfoExW)
DEFINE_PROXY_THUNK(4,  GetFileVersionInfoSizeA)
DEFINE_PROXY_THUNK(5,  GetFileVersionInfoSizeExA)
DEFINE_PROXY_THUNK(6,  GetFileVersionInfoSizeExW)
DEFINE_PROXY_THUNK(7,  GetFileVersionInfoSizeW)
DEFINE_PROXY_THUNK(8,  GetFileVersionInfoW)
DEFINE_PROXY_THUNK(9,  VerFindFileA)
DEFINE_PROXY_THUNK(10, VerFindFileW)
DEFINE_PROXY_THUNK(11, VerInstallFileA)
DEFINE_PROXY_THUNK(12, VerInstallFileW)
DEFINE_PROXY_THUNK(13, VerLanguageNameA)
DEFINE_PROXY_THUNK(14, VerLanguageNameW)
DEFINE_PROXY_THUNK(15, VerQueryValueA)
DEFINE_PROXY_THUNK(16, VerQueryValueW)

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinst);
        EnsureRealVersionLoaded();
        if (IsTargetProcessFramed()) {
            g_initThread = CreateThread(nullptr, 0, InitWorkerThread, nullptr, 0, nullptr);
            if (g_initThread) {
                CloseHandle(g_initThread);
                g_initThread = nullptr;
            }
        }
    } else if (reason == DLL_PROCESS_DETACH) {
        fr::g_state.running.store(false);
        fr::ShutdownHooks();
    }
    return TRUE;
}
