/* 20XX trainer: dinput8.dll proxy + bootstrap + hotkeys. x86 only. No game file is changed. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <unknwn.h>
#include <bcrypt.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "t20.h"

static char g_dir[MAX_PATH];
static char g_log[MAX_PATH];
static CRITICAL_SECTION g_log_cs;
static HMODULE g_real;
static volatile LONG g_supported;      /* exe hash matched */
static volatile LONG g_toggle[F_COUNT];
static volatile LONG g_started;

const char *t20_dir(void) { return g_dir; }

void t20_log(const char *fmt, ...) {
    char buf[1100];
    SYSTEMTIME st; DWORD n, w; va_list ap; HANDLE h;
    GetLocalTime(&st);
    n = (DWORD)snprintf(buf, sizeof buf, "%02d:%02d:%02d.%03d ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    va_start(ap, fmt);
    n += (DWORD)vsnprintf(buf + n, sizeof buf - n - 3, fmt, ap);
    va_end(ap);
    buf[n++] = '\r'; buf[n++] = '\n';
    EnterCriticalSection(&g_log_cs);
    h = CreateFileA(g_log, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h != INVALID_HANDLE_VALUE) { WriteFile(h, buf, n, &w, NULL); CloseHandle(h); }
    LeaveCriticalSection(&g_log_cs);
}

/* ---- the one export the game imports: DirectInput8Create ---- */
typedef HRESULT (WINAPI *PFN_DI8Create)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN);

extern "C" __declspec(dllexport) HRESULT WINAPI DirectInput8Create(HINSTANCE hinst, DWORD ver, REFIID riid, LPVOID *out, LPUNKNOWN unk) __asm__("_DirectInput8Create");
extern "C" __declspec(dllexport) HRESULT WINAPI DirectInput8Create(HINSTANCE hinst, DWORD ver, REFIID riid, LPVOID *out, LPUNKNOWN unk) {
    static PFN_DI8Create fn;
    if (!fn) {
        char sys[MAX_PATH];
        UINT n = GetSystemDirectoryA(sys, MAX_PATH);          /* a 32-bit process sees SysWOW64 here */
        if (n && n < MAX_PATH - 14) {
            strcat(sys, "\\dinput8.dll");
            g_real = LoadLibraryA(sys);
            if (g_real) fn = (PFN_DI8Create)GetProcAddress(g_real, "DirectInput8Create");
        }
        t20_log("DirectInput8Create: real dinput8 %p fn %p", (void *)g_real, (void *)fn);
    }
    return fn ? fn(hinst, ver, riid, out, unk) : E_FAIL;
}

/* ---- exe check: SHA-256 of 20XX.exe must equal the pinned value ---- */
static bool sha256_file(const char *path, char out_hex[65]) {
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return false;
    BCRYPT_ALG_HANDLE alg = NULL; BCRYPT_HASH_HANDLE h = NULL; bool ok = false;
    UCHAR dig[32]; static UCHAR buf[1 << 16]; DWORD got;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, 0) == 0 && BCryptCreateHash(alg, &h, NULL, 0, NULL, 0, 0) == 0) {
        ok = true;
        while (ReadFile(f, buf, sizeof buf, &got, NULL) && got) if (BCryptHashData(h, buf, got, 0) != 0) { ok = false; break; }
        if (ok && BCryptFinishHash(h, dig, 32, 0) != 0) ok = false;
    }
    if (h) BCryptDestroyHash(h);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    CloseHandle(f);
    if (!ok) return false;
    for (int i = 0; i < 32; i++) sprintf(out_hex + i * 2, "%02X", dig[i]);
    return true;
}

/* ---- features ---- */
const struct FeatureInfo T20_FI[F_COUNT] = {
    { "God mode", "Bất tử", "Hits do no damage.", "Bị đánh không mất máu.", VK_F1, "F1", 0 },
    { "Add money", "Cộng tiền", "Adds money once (nuts).", "Cộng thêm tiền (nuts) một lần.", VK_F2, "F2", 1 },
    { "Unlimited energy", "Năng lượng vô hạn", "Power energy stays full (money is not covered).", "Năng lượng dùng chiêu luôn đầy (không gồm tiền).", VK_F3, "F3", 0 },
    { "Unlimited jump", "Nhảy vô hạn", "Jump again in the air, any number of times.", "Nhảy tiếp trên không, không giới hạn.", VK_F4, "F4", 0 },
    { "Move speed x2", "Tốc độ chạy x2", "Hero moves twice as fast.", "Nhân vật chạy nhanh gấp đôi.", VK_F5, "F5", 0 },
    { "Show all items", "Hiện mọi vật phẩm", "Marks every pickup in the room on screen.", "Đánh dấu mọi vật phẩm trong phòng trên màn hình.", VK_F6, "F6", 0 },
    { "Refill health and energy", "Hồi đầy máu và năng lượng", "Refills health and energy once.", "Hồi đầy máu và năng lượng một lần.", VK_F7, "F7", 1 },
    { "One-hit kill", "Hạ gục một đòn", "Enemies die in one hit.", "Kẻ địch chết chỉ với một đòn.", VK_F8, "F8", 0 },
};

int t20_feature_get(int id) { return (id >= 0 && id < F_COUNT) ? (int)g_toggle[id] : 0; }

void t20_feature_press(int id) {
    if (id < 0 || id >= F_COUNT || !g_supported) return;
    if (!T20_FI[id].is_action) InterlockedExchange(&g_toggle[id], !g_toggle[id]);
    t20_log("feature %d (%s) pressed -> %d", id, T20_FI[id].en, (int)g_toggle[id]);
    t20_game_press(id);
    char en[120], vi[120];
    if (T20_FI[id].is_action) { snprintf(en, sizeof en, "%s", T20_FI[id].en); snprintf(vi, sizeof vi, "%s", T20_FI[id].vi); }
    else { snprintf(en, sizeof en, "%s: %s", T20_FI[id].en, g_toggle[id] ? "ON" : "OFF"); snprintf(vi, sizeof vi, "%s: %s", T20_FI[id].vi, g_toggle[id] ? "BẬT" : "TẮT"); }
    t20_overlay_toast(en, vi);
}

void t20_get_snapshot(struct Snapshot *s) {
    memset(s, 0, sizeof *s);
    s->ok = g_supported ? 1 : 0;
    for (int i = 0; i < F_COUNT; i++) s->toggles[i] = g_toggle[i];
    t20_game_snapshot(s);
}

static bool game_window_active(void) {
    HWND fg = GetForegroundWindow(); DWORD pid = 0;
    if (!fg) return false;
    GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}

static DWORD WINAPI key_thread(LPVOID) {
    BYTE prev[256]; memset(prev, 0, sizeof prev);
    for (;;) {
        bool act = game_window_active();
        static const int keys_extra[] = { VK_F9, VK_F11 };
        for (int i = 0; i < F_COUNT + 2; i++) {
            int vk = i < F_COUNT ? T20_FI[i].vk : keys_extra[i - F_COUNT];
            BYTE dn = (act && (GetAsyncKeyState(vk) & 0x8000)) ? 1 : 0;
            if (dn && !prev[vk]) {
                if (i < F_COUNT) t20_feature_press(i);
                else if (vk == VK_F9) t20_overlay_toggle_menu();
                else if (vk == VK_F11) t20_overlay_toggle_lang();
            }
            prev[vk] = dn;
        }
        Sleep(16);
    }
}

static DWORD WINAPI game_thread(LPVOID) {
    for (;;) { if (g_supported) t20_game_tick(); Sleep(10); }
}

static DWORD WINAPI boot_thread(LPVOID) {
    char exe[MAX_PATH], hex[65];
    GetModuleFileNameA(NULL, exe, MAX_PATH);
    t20_log("20XX trainer %s starting, exe %s", T20_VERSION, exe);
    if (sha256_file(exe, hex)) {
        t20_log("exe sha256 %s", hex);
        if (_stricmp(hex, T20_EXE_SHA256) == 0) g_supported = 1;
        else t20_log("exe hash differs from the pinned build: trainer features are OFF");
    } else t20_log("could not hash the exe: trainer features are OFF");
    t20_dbg_start();
    t20_overlay_start();
    if (g_supported) { t20_game_start(); CreateThread(NULL, 0, game_thread, NULL, 0, NULL); }
    CreateThread(NULL, 0, key_thread, NULL, 0, NULL);
    return 0;
}

extern "C" BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        char *p;
        DisableThreadLibraryCalls(h);
        InitializeCriticalSection(&g_log_cs);
        GetModuleFileNameA(NULL, g_dir, MAX_PATH);
        p = strrchr(g_dir, '\\'); if (p) *p = 0;
        snprintf(g_log, sizeof g_log, "%s\\t20_trainer.log", g_dir);
        if (!InterlockedExchange(&g_started, 1)) CreateThread(NULL, 0, boot_thread, NULL, 0, NULL);
    }
    return TRUE;
}
