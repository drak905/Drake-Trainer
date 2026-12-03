/* winmm.dll proxy entry + hotkey thread.  All winmm exports are forwarded to the system winmm (winmm.def). */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include "wbdt.h"

struct Key { int vk; int kind; int id; };      /* kind: 0 toggle feature, 1 action, 2 menu */
static const Key KEYS[] = {
    { VK_F3,  0, F_GOD },
    { VK_F4,  1, A_ADDGOLD },
    { VK_F5,  0, F_UNLIM },
    { VK_F6,  0, F_JUMP },
    { VK_F7,  0, F_SPEED },
    { VK_F10, 2, 0 },
    { VK_F11, 1, A_REVEAL },
    { VK_F12, 1, A_STONES },
};
static const char *const NAME_EN[F_COUNT] = { "God mode", "Unlimited gold and items", "Unlimited jump", "Move speed x2", "One-hit kill" };
static const char *const NAME_VI[F_COUNT] = { "Bất tử", "Vàng và vật phẩm vô hạn", "Nhảy vô hạn", "Tốc độ chạy x2", "Hạ gục 1 đòn" };

static bool game_has_focus(void) {
    HWND fg = GetForegroundWindow();
    if (!fg) return false;
    DWORD pid = 0; GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}

static DWORD WINAPI hotkey_thread(LPVOID p) {
    (void)p;
    bool was[16] = {};
    for (;;) {
        bool focus = game_has_focus();
        for (size_t i = 0; i < sizeof KEYS / sizeof KEYS[0]; i++) {
            bool down = focus && (GetAsyncKeyState(KEYS[i].vk) & 0x8000) != 0;
            if (down && !was[i]) {
                if (KEYS[i].kind == 0) {
                    int id = KEYS[i].id;
                    wbdt_feature_toggle(id);
                    char en[96], vi[128];
                    int on = wbdt_feature_get(id);
                    snprintf(en, sizeof en, "%s: %s", NAME_EN[id], on ? "ON" : "OFF");
                    snprintf(vi, sizeof vi, "%s: %s", NAME_VI[id], on ? "BẬT" : "TẮT");
                    wbdt_overlay_toast(en, vi);
                } else if (KEYS[i].kind == 1) wbdt_action(KEYS[i].id);
                else wbdt_overlay_toggle_menu();
            }
            was[i] = down;
        }
        Sleep(15);
    }
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r) {
    (void)r;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        wbdt_game_start();                 /* worker + build check */
        wbdt_overlay_start();              /* Present hook + menu  */
        CreateThread(NULL, 0, hotkey_thread, NULL, 0, NULL);
    }
    return TRUE;
}
