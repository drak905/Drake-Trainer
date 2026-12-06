/* Spelunky HD trainer: dinput8.dll proxy + bootstrap + hotkeys. x86 only. Spelunky.exe is never changed. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <unknwn.h>
#include <bcrypt.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "sp.h"

static char g_dir[MAX_PATH];
static char g_log[MAX_PATH];
static char g_ini[MAX_PATH];
static CRITICAL_SECTION g_log_cs;
static HMODULE g_real;
static volatile LONG g_supported;      /* exe hash matched */
static volatile LONG g_toggle[F_COUNT];
static volatile LONG g_started;

const char *sp_dir(void) { return g_dir; }

int sp_ini_int(const char *section, const char *key, int def) {
    return (int)GetPrivateProfileIntA(section, key, def, g_ini);
}

void sp_log(const char *fmt, ...) {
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
        sp_log("DirectInput8Create: real dinput8 %p fn %p", (void *)g_real, (void *)fn);
    }
    return fn ? fn(hinst, ver, riid, out, unk) : E_FAIL;
}

/* ---- exe check: SHA-256 of Spelunky.exe must equal a pinned value ---- */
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
struct FeatureInfo SP_FI[F_COUNT] = {
    { "God mode", "Bất tử", "Hearts stay full and hits do no damage.", "Tim luôn đầy, bị đánh không mất máu.", VK_F1, "F1", 0 },
    { "Add money", "Cộng tiền", "Adds gold once.", "Cộng thêm vàng một lần.", VK_F2, "F2", 1 },
    { "Unlimited jump", "Nhảy vô hạn", "Jump again in the air.", "Nhảy tiếp trên không.", VK_F3, "F3", 0 },
    { "Unlimited money, bombs, ropes", "Vàng, bom, dây vô hạn", "Gold, bombs and ropes never run out.", "Vàng, bom và dây không bao giờ hết.", VK_F4, "F4", 0 },
    { "Move speed x2", "Tốc độ chạy x2", "Spelunker runs twice as fast.", "Nhân vật chạy nhanh gấp đôi.", VK_F5, "F5", 0 },
    { "Item radar", "Rađa vật phẩm", "Radar box (bottom-left): gold BARS around you. Other treasure, chests, crates and the exit are not shown.", "Hộp rađa (góc dưới trái): chỉ hiện THỎI VÀNG quanh bạn. Chưa hiện kho báu khác, rương, thùng, lối ra.", VK_F6, "F6", 0 },
    { "Refill hearts, bombs, ropes", "Hồi đầy tim, bom, dây", "Refills once.", "Hồi đầy một lần.", VK_F7, "F7", 1 },
};
static int g_vk_menu = VK_F9, g_vk_lang = VK_F11;

int sp_feature_get(int id) { return (id >= 0 && id < F_COUNT) ? (int)g_toggle[id] : 0; }

void sp_feature_press(int id) {
    if (id < 0 || id >= F_COUNT || !g_supported) return;
    if (!SP_FI[id].is_action) InterlockedExchange(&g_toggle[id], !g_toggle[id]);
    sp_log("feature %d (%s) pressed -> %d", id, SP_FI[id].en, (int)g_toggle[id]);
    sp_game_press(id);
    char en[120], vi[120];
    if (SP_FI[id].is_action) { snprintf(en, sizeof en, "%s", SP_FI[id].en); snprintf(vi, sizeof vi, "%s", SP_FI[id].vi); }
    else { snprintf(en, sizeof en, "%s: %s", SP_FI[id].en, g_toggle[id] ? "ON" : "OFF"); snprintf(vi, sizeof vi, "%s: %s", SP_FI[id].vi, g_toggle[id] ? "BẬT" : "TẮT"); }
    sp_overlay_toast(en, vi);
}

void sp_get_snapshot(struct Snapshot *s) {
    memset(s, 0, sizeof *s);
    s->ok = g_supported ? 1 : 0;
    for (int i = 0; i < F_COUNT; i++) s->toggles[i] = g_toggle[i];
    if (g_supported) sp_game_snapshot(s);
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
        int keys_extra[2] = { g_vk_menu, g_vk_lang };
        for (int i = 0; i < F_COUNT + 2; i++) {
            int vk = i < F_COUNT ? SP_FI[i].vk : keys_extra[i - F_COUNT];
            BYTE dn = (act && (GetAsyncKeyState(vk) & 0x8000)) ? 1 : 0;
            if (dn && !prev[vk]) {
                if (i < F_COUNT) sp_feature_press(i);
                else if (i == F_COUNT) sp_overlay_toggle_menu();
                else sp_overlay_toggle_lang();
            }
            prev[vk] = dn;
        }
        Sleep(16);
    }
}

static void load_keys(void) {
    static const char *names[F_COUNT] = { "god", "addmoney", "jump", "unlimited", "speed", "radar", "refill" };
    for (int i = 0; i < F_COUNT; i++) {
        int vk = sp_ini_int("keys", names[i], SP_FI[i].vk);
        if (vk >= 0x08 && vk <= 0xFE) SP_FI[i].vk = vk;
        char lab[8]; snprintf(lab, sizeof lab, "0x%02X", SP_FI[i].vk);
        static char labels[F_COUNT][8]; memcpy(labels[i], lab, 8);
        if (SP_FI[i].vk >= VK_F1 && SP_FI[i].vk <= VK_F12) snprintf(labels[i], 8, "F%d", SP_FI[i].vk - VK_F1 + 1);
        SP_FI[i].key = labels[i];
    }
    int m = sp_ini_int("keys", "menu", VK_F9), l = sp_ini_int("keys", "language", VK_F11);
    if (m >= 0x08 && m <= 0xFE) g_vk_menu = m;
    if (l >= 0x08 && l <= 0xFE) g_vk_lang = l;
}

static DWORD WINAPI boot_thread(LPVOID) {
    char exe[MAX_PATH], hex[65];
    GetModuleFileNameA(NULL, exe, MAX_PATH);
    sp_log("Spelunky trainer %s starting, exe %s", SP_VERSION, exe);
    load_keys();
    if (sha256_file(exe, hex)) {
        sp_log("exe sha256 %s", hex);
        if (_stricmp(hex, SP_EXE_SHA256_VANILLA) == 0) { g_supported = 1; sp_log("exe: vanilla GOG build gog-9"); }
        else if (SP_EXE_SHA256_VI[0] && _stricmp(hex, SP_EXE_SHA256_VI) == 0) { g_supported = 1; sp_log("exe: Vietnamese-pack build"); }
        else sp_log("exe hash differs from the pinned builds: trainer features are OFF");
    } else sp_log("could not hash the exe: trainer features are OFF");
    sp_dbg_start();
    sp_overlay_start();
    if (g_supported) sp_game_start();
    CreateThread(NULL, 0, key_thread, NULL, 0, NULL);
    return 0;
}

extern "C" BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        char *p;
        DisableThreadLibraryCalls(h);
        InitializeCriticalSection(&g_log_cs);
        GetModuleFileNameA(h, g_dir, MAX_PATH);               /* this DLL's own folder = game folder, not the current folder */
        p = strrchr(g_dir, '\\'); if (p) *p = 0;
        snprintf(g_log, sizeof g_log, "%s\\SpelunkyTrainer.log", g_dir);
        snprintf(g_ini, sizeof g_ini, "%s\\SpelunkyTrainer.ini", g_dir);
        if (!InterlockedExchange(&g_started, 1)) CreateThread(NULL, 0, boot_thread, NULL, 0, NULL);
    }
    return TRUE;
}
