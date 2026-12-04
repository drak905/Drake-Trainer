/*
 * version.dll proxy glue.  Every export of the real system32\version.dll is
 * forwarded, so the game (UnityPlayer.dll imports VERSION.dll) never notices.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>

static HMODULE g_real_version;

static FARPROC real_proc(const char *name) {
    if (!g_real_version) {
        char path[MAX_PATH];
        GetSystemDirectoryA(path, MAX_PATH);
        strcat(path, "\\version.dll");
        g_real_version = LoadLibraryA(path);
    }
    return g_real_version ? GetProcAddress(g_real_version, name) : NULL;
}

/* PROXY(return type, name, (declared args), (call args), value when missing) */
#define PROXY(RET, NAME, DECL, CALL, FAIL) \
    RET WINAPI NAME DECL { \
        typedef RET(WINAPI *T) DECL; \
        static T fn; \
        if (!fn) fn = (T)real_proc(#NAME); \
        if (!fn) { SetLastError(ERROR_PROC_NOT_FOUND); return FAIL; } \
        return fn CALL; \
    }

PROXY(BOOL,  GetFileVersionInfoA,        (LPCSTR f, DWORD h, DWORD l, LPVOID d), (f, h, l, d), FALSE)
PROXY(BOOL,  GetFileVersionInfoW,        (LPCWSTR f, DWORD h, DWORD l, LPVOID d), (f, h, l, d), FALSE)
PROXY(BOOL,  GetFileVersionInfoExA,      (DWORD fl, LPCSTR f, DWORD h, DWORD l, LPVOID d), (fl, f, h, l, d), FALSE)
PROXY(BOOL,  GetFileVersionInfoExW,      (DWORD fl, LPCWSTR f, DWORD h, DWORD l, LPVOID d), (fl, f, h, l, d), FALSE)
PROXY(BOOL,  GetFileVersionInfoByHandle, (DWORD fl, LPVOID d, DWORD l, LPVOID pb), (fl, d, l, pb), FALSE)
PROXY(DWORD, GetFileVersionInfoSizeA,    (LPCSTR f, LPDWORD h), (f, h), 0)
PROXY(DWORD, GetFileVersionInfoSizeW,    (LPCWSTR f, LPDWORD h), (f, h), 0)
PROXY(DWORD, GetFileVersionInfoSizeExA,  (DWORD fl, LPCSTR f, LPDWORD h), (fl, f, h), 0)
PROXY(DWORD, GetFileVersionInfoSizeExW,  (DWORD fl, LPCWSTR f, LPDWORD h), (fl, f, h), 0)
PROXY(BOOL,  VerQueryValueA,             (LPCVOID b, LPCSTR s, LPVOID *buf, PUINT len), (b, s, buf, len), FALSE)
PROXY(BOOL,  VerQueryValueW,             (LPCVOID b, LPCWSTR s, LPVOID *buf, PUINT len), (b, s, buf, len), FALSE)
PROXY(DWORD, VerFindFileA,   (DWORD fl, LPSTR a, LPSTR b, LPSTR c, LPSTR d, PUINT e, LPSTR f, PUINT g), (fl, a, b, c, d, e, f, g), 0)
PROXY(DWORD, VerFindFileW,   (DWORD fl, LPWSTR a, LPWSTR b, LPWSTR c, LPWSTR d, PUINT e, LPWSTR f, PUINT g), (fl, a, b, c, d, e, f, g), 0)
PROXY(DWORD, VerInstallFileA,(DWORD fl, LPSTR a, LPSTR b, LPSTR c, LPSTR d, LPSTR e, LPSTR f, PUINT g), (fl, a, b, c, d, e, f, g), 0)
PROXY(DWORD, VerInstallFileW,(DWORD fl, LPWSTR a, LPWSTR b, LPWSTR c, LPWSTR d, LPWSTR e, LPWSTR f, PUINT g), (fl, a, b, c, d, e, f, g), 0)
PROXY(DWORD, VerLanguageNameA, (DWORD lang, LPSTR buf, DWORD size), (lang, buf, size), 0)
PROXY(DWORD, VerLanguageNameW, (DWORD lang, LPWSTR buf, DWORD size), (lang, buf, size), 0)
