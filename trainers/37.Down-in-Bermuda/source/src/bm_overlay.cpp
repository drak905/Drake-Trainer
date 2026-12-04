/*
 *  Down in Bermuda trainer - in-game overlay (Dear ImGui on the game's own D3D11 swap chain)
 *
 *  Down in Bermuda is a Unity 2020.3 game rendering with Direct3D 11.  Instead of
 *  opening a separate Win32 window next to the game (v1.0), the trainer menu
 *  is now drawn INSIDE the game frame:
 *
 *    1. a throw-away D3D11 device + swap chain on a hidden window is created
 *       once, only to read the address of IDXGISwapChain::Present from the vtable;
 *    2. that function is detoured with MinHook (the same library the game logic
 *       uses);  every frame hk_present() draws the ImGui menu on the back buffer
 *       and then calls the real Present;
 *    3. the game window's WndProc is subclassed so that, while the menu is open,
 *       mouse / keyboard messages go to ImGui instead of the game.
 *
 *  Nothing here touches il2cpp: the menu reads a BmSnapshot and posts requests
 *  (bm_feature_set / bm_action) that bm_trainer.c executes on the game thread.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "MinHook.h"
#include "bm_trainer.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

/* ------------------------------------------------------------------ state */
typedef HRESULT (STDMETHODCALLTYPE *PresentFn)(IDXGISwapChain *, UINT, UINT);
typedef HRESULT (WINAPI *D3D11CreateDeviceAndSwapChainFn)(
    IDXGIAdapter *, D3D_DRIVER_TYPE, HMODULE, UINT, const D3D_FEATURE_LEVEL *, UINT, UINT,
    const DXGI_SWAP_CHAIN_DESC *, IDXGISwapChain **, ID3D11Device **, D3D_FEATURE_LEVEL *,
    ID3D11DeviceContext **);

static PresentFn          o_present;
static volatile LONG      g_frames;
static volatile LONG      g_menu_open;
static volatile LONG      g_menu_toggle_req;
static volatile LONG      g_failed;
static bool               g_ready;              /* ImGui + backends initialised */
static HWND               g_hwnd;
static WNDPROC            g_orig_wndproc;
static ID3D11Device      *g_dev;                /* only compared, never dereferenced */
static bool               g_font_vi_ok;
static ImGuiStyle         g_base_style;
static float              g_applied_scale = -1.0f;
static DWORD              g_first_frame_tick;

/* persisted settings (bermuda_trainer.ini) */
static char  g_ini[MAX_PATH];
static char  g_imgui_ini[MAX_PATH];
static int   g_lang;                            /* 0 = English, 1 = Vietnamese */
static float g_user_scale = 1.0f;
static int   g_hud = 1;

/* ImGui is not thread-safe: the WndProc (main thread) and the Present hook (render thread) share this lock */
static CRITICAL_SECTION g_imgui_cs;
struct CsGuard { CsGuard() { EnterCriticalSection(&g_imgui_cs); } ~CsGuard() { LeaveCriticalSection(&g_imgui_cs); } };

/* toast */
static CRITICAL_SECTION g_toast_cs;
static char  g_toast_en[160], g_toast_vi[160];
static DWORD g_toast_tick;

/* ------------------------------------------------------------------ helpers */
static const char *T(const char *en, const char *vi) { return (g_lang == 1 && g_font_vi_ok) ? vi : en; }

static void ini_load(void) {
    g_lang       = GetPrivateProfileIntA("ui", "language_vi", 0, g_ini) ? 1 : 0;
    g_user_scale = GetPrivateProfileIntA("ui", "scale_percent", 100, g_ini) / 100.0f;
    g_hud        = GetPrivateProfileIntA("ui", "hud", 1, g_ini) ? 1 : 0;
    if (g_user_scale < 0.5f) g_user_scale = 0.5f;
    if (g_user_scale > 2.5f) g_user_scale = 2.5f;
}

static void ini_save(void) {
    char b[32];
    WritePrivateProfileStringA("ui", "language_vi", g_lang ? "1" : "0", g_ini);
    snprintf(b, sizeof b, "%d", (int)(g_user_scale * 100.0f + 0.5f));
    WritePrivateProfileStringA("ui", "scale_percent", b, g_ini);
    WritePrivateProfileStringA("ui", "hud", g_hud ? "1" : "0", g_ini);
}

extern "C" void bm_overlay_toast(const char *en, const char *vi) {
    if (!en) return;
    EnterCriticalSection(&g_toast_cs);
    snprintf(g_toast_en, sizeof g_toast_en, "%s", en);
    snprintf(g_toast_vi, sizeof g_toast_vi, "%s", vi ? vi : en);
    g_toast_tick = GetTickCount();
    LeaveCriticalSection(&g_toast_cs);
}
extern "C" void bm_overlay_toggle_language(void) {
    if (!g_font_vi_ok) return;
    g_lang = g_lang ? 0 : 1;
    ini_save();
    bm_overlay_toast("Language: English", "Ngôn ngữ: Tiếng Việt");
}
extern "C" long bm_overlay_frames(void) { return g_frames; }
extern "C" int  bm_overlay_menu_open(void) { return g_menu_open ? 1 : 0; }
extern "C" void bm_overlay_toggle_menu(void) { InterlockedExchange(&g_menu_toggle_req, 1); }
extern "C" void bm_overlay_set_menu_open(int open) { InterlockedExchange(&g_menu_open, open ? 1 : 0); }

/* ------------------------------------------------------------------ D3DCompile shim
 * imgui_impl_dx11 compiles its two tiny shaders at run time with D3DCompile.
 * Instead of importing d3dcompiler_47.dll statically (a missing DLL would stop
 * the whole game from starting, because this dll is loaded at process start),
 * resolve it lazily; if it is not present the overlay simply fails to init. */
extern "C" HRESULT WINAPI D3DCompile(LPCVOID src, SIZE_T size, LPCSTR srcName, const D3D_SHADER_MACRO *defines,
                                     ID3DInclude *include, LPCSTR entry, LPCSTR target, UINT f1, UINT f2,
                                     ID3DBlob **code, ID3DBlob **errors) {
    typedef HRESULT (WINAPI *Fn)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO *, ID3DInclude *, LPCSTR, LPCSTR,
                                 UINT, UINT, ID3DBlob **, ID3DBlob **);
    static Fn fn;
    if (!fn) {
        static const char *const dlls[] = { "d3dcompiler_47.dll", "d3dcompiler_46.dll", "d3dcompiler_43.dll" };
        for (const char *d : dlls) {
            HMODULE m = LoadLibraryA(d);
            if (m) { fn = (Fn)GetProcAddress(m, "D3DCompile"); if (fn) break; }
        }
    }
    if (!fn) return E_FAIL;
    return fn(src, size, srcName, defines, include, entry, target, f1, f2, code, errors);
}

/* ------------------------------------------------------------------ window proc */
static LRESULT CALLBACK hk_wndproc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (g_menu_open && g_ready) {
        LRESULT r;
        { CsGuard lock; r = ImGui_ImplWin32_WndProcHandler(h, m, w, l); }
        switch (m) {
        case WM_SETCURSOR:
            if (r) return r;                         /* ImGui draws its own cursor */
            break;
        case WM_MOUSEMOVE: case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL:
        case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MBUTTONDBLCLK:
        case WM_XBUTTONDOWN: case WM_XBUTTONUP: case WM_XBUTTONDBLCLK:
        case WM_NCMOUSEMOVE:
            return 0;                                /* the game must not see the mouse */
        case WM_KEYDOWN: case WM_CHAR: case WM_UNICHAR: case WM_IME_CHAR:
            return 0;                                /* ... nor the keyboard (key-ups still pass,
                                                        WM_SYSKEYDOWN too: Alt+Enter / Alt+F4 work) */
        case WM_INPUT:
            return DefWindowProcW(h, m, w, l);       /* raw mouse/keyboard: swallow, but free the buffer */
        default: break;
        }
    }
    return CallWindowProcW(g_orig_wndproc, h, m, w, l);
}

/* ------------------------------------------------------------------ fonts / style */
static bool file_exists(const char *p) { DWORD a = GetFileAttributesA(p); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }

static bool load_fonts(ImGuiIO &io) {
    char win[MAX_PATH];
    if (!GetWindowsDirectoryA(win, sizeof win)) win[0] = 0;
    static const char *const names[] = { "segoeui.ttf", "tahoma.ttf", "arial.ttf" };
    for (const char *n : names) {
        char path[MAX_PATH];
        snprintf(path, sizeof path, "%s\\Fonts\\%s", win, n);
        if (!file_exists(path)) continue;
        ImFontConfig cfg;
        cfg.OversampleH = 2;
        cfg.OversampleV = 1;
        ImFont *f = io.Fonts->AddFontFromFileTTF(path, 18.0f, &cfg, io.Fonts->GetGlyphRangesVietnamese());
        if (f) { bm_log("overlay: font %s (Vietnamese glyphs)", n); return true; }
    }
    io.Fonts->AddFontDefault();
    bm_log("overlay: no system font found - ASCII fallback, Vietnamese labels disabled");
    return false;
}

static void setup_style(void) {
    ImGui::StyleColorsDark();
    ImGuiStyle &s = ImGui::GetStyle();
    s.WindowRounding = 8.0f; s.FrameRounding = 5.0f; s.GrabRounding = 5.0f; s.PopupRounding = 5.0f;
    s.ChildRounding = 5.0f; s.ScrollbarRounding = 6.0f; s.TabRounding = 5.0f;
    s.WindowPadding = ImVec2(12, 10); s.ItemSpacing = ImVec2(8, 7); s.FramePadding = ImVec2(8, 4);
    s.WindowBorderSize = 1.0f; s.FrameBorderSize = 0.0f;
    ImVec4 *c = s.Colors;
    const ImVec4 accent(0.28f, 0.74f, 0.82f, 1.0f);
    c[ImGuiCol_WindowBg]        = ImVec4(0.06f, 0.07f, 0.10f, 0.94f);
    c[ImGuiCol_Border]          = ImVec4(0.28f, 0.74f, 0.82f, 0.45f);
    c[ImGuiCol_TitleBg]         = ImVec4(0.07f, 0.12f, 0.16f, 1.0f);
    c[ImGuiCol_TitleBgActive]   = ImVec4(0.09f, 0.24f, 0.30f, 1.0f);
    c[ImGuiCol_FrameBg]         = ImVec4(0.14f, 0.16f, 0.21f, 1.0f);
    c[ImGuiCol_FrameBgHovered]  = ImVec4(0.20f, 0.30f, 0.36f, 1.0f);
    c[ImGuiCol_FrameBgActive]   = ImVec4(0.24f, 0.38f, 0.45f, 1.0f);
    c[ImGuiCol_CheckMark]       = accent;
    c[ImGuiCol_SliderGrab]      = accent;
    c[ImGuiCol_SliderGrabActive]= ImVec4(0.45f, 0.88f, 0.95f, 1.0f);
    c[ImGuiCol_Button]          = ImVec4(0.13f, 0.34f, 0.41f, 1.0f);
    c[ImGuiCol_ButtonHovered]   = ImVec4(0.19f, 0.50f, 0.60f, 1.0f);
    c[ImGuiCol_ButtonActive]    = ImVec4(0.24f, 0.62f, 0.73f, 1.0f);
    c[ImGuiCol_Header]          = ImVec4(0.13f, 0.28f, 0.34f, 1.0f);
    c[ImGuiCol_HeaderHovered]   = ImVec4(0.19f, 0.42f, 0.50f, 1.0f);
    c[ImGuiCol_HeaderActive]    = ImVec4(0.24f, 0.52f, 0.62f, 1.0f);
    g_base_style = s;
    g_applied_scale = -1.0f;
}

static void apply_scale(float sc) {
    if (fabsf(sc - g_applied_scale) < 0.01f) return;
    ImGui::GetStyle() = g_base_style;
    ImGui::GetStyle().ScaleAllSizes(sc);
    ImGui::GetIO().FontGlobalScale = sc;
    g_applied_scale = sc;
}

/* ------------------------------------------------------------------ menu widgets */
static void feature_cb(int id, const char *en, const char *vi, const char *hk, const char *tip_en, const char *tip_vi) {
    char buf[200];
    snprintf(buf, sizeof buf, "%s  [%s]###f%d", T(en, vi), hk, id);
    bool v = bm_feature_get(id) != 0;
    if (ImGui::Checkbox(buf, &v)) bm_feature_set(id, v ? 1 : 0);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T(tip_en, tip_vi));
}

static void action_btn(const BmSnapshot &s, int id, const char *en, const char *vi, const char *hk,
                       const char *tip_en, const char *tip_vi) {
    char buf[200];
    snprintf(buf, sizeof buf, "%s  [%s]###a%d", T(en, vi), hk, id);
    ImGui::BeginDisabled(!s.have_game);
    bool pressed = ImGui::Button(buf, ImVec2(-1.0f, 0.0f));
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", T(tip_en, tip_vi));
    if (pressed) bm_action(id);
}

static const char *const KIND_EN[BM_K_COUNT] = { "Stars", "Relics", "Keys", "Maps", "Memories" };
static const char *const KIND_VI[BM_K_COUNT] = { "Sao", "Di vật", "Chìa khóa", "Bản đồ", "Ký ức" };
static const char *const KIND_CH[BM_K_COUNT] = { "*", "R", "K", "M", "Y" };
static const ImU32 KIND_COL[BM_K_COUNT] = { IM_COL32(255, 220, 70, 255), IM_COL32(200, 120, 255, 255),
                                            IM_COL32(90, 235, 120, 255), IM_COL32(90, 220, 255, 255),
                                            IM_COL32(255, 130, 190, 255) };

static void draw_menu(const BmSnapshot &s, float sc) {
    ImGui::SetNextWindowPos(ImVec2(40.0f * sc, 60.0f * sc), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(450.0f * sc, 0.0f), ImVec2(720.0f * sc, 1e9f));
    bool open = true;
    char title[96];
    snprintf(title, sizeof title, "Down in Bermuda Trainer  v%s###bm_trainer_main", BM_TRAINER_VERSION);
    if (!ImGui::Begin(title, &open, ImGuiWindowFlags_AlwaysAutoResize)) { ImGui::End(); if (!open) bm_overlay_set_menu_open(0); return; }

    if (!s.have_game) {
        ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.30f, 1.0f), "%s",
            T("Waiting for the game to start...", "Đang chờ game khởi động..."));
    } else {
        ImGui::Text("%s %d/%d   %s %d/%d   %s %d/%d   %s %d/%d", T("Islands", "Đảo"), s.unlocked_worlds, s.total_worlds,
                    T("Keys", "Chìa khóa"), s.keys_have, 7, T("Relics", "Di vật"), s.relics_have, s.relics_total,
                    T("Maps", "Bản đồ"), s.maps_have, s.maps_total);
        ImGui::TextDisabled("%s %.2f", T("Time scale", "Tốc độ thời gian"), s.timescale);
    }
    ImGui::Spacing();

    if (ImGui::CollapsingHeader(T("Progress", "Tiến trình"), ImGuiTreeNodeFlags_DefaultOpen)) {
        action_btn(s, BM_A_UNLOCK, "Unlock all islands", "Mở khóa tất cả các đảo", "F1",
                   "Unlocks every island (the game's own SetWorldUnlocked). Saved into the current slot.",
                   "Mở khóa mọi đảo (hàm SetWorldUnlocked của game). Lưu vào slot hiện tại.");
        action_btn(s, BM_A_REVEAL, "Reveal star map", "Mở toàn bộ bản đồ sao", "F2",
                   "Marks every map of every island as collected, so the whole star map is shown.",
                   "Đánh dấu đã nhặt mọi bản đồ của mọi đảo để hiện toàn bộ bản đồ sao.");
        action_btn(s, BM_A_STARS, "Fill star gates", "Nạp đủ sao cho cổng", "F3",
                   "Sets the stars of every star gate in the current island to the number it needs.",
                   "Đặt số sao của mọi cổng sao trên đảo hiện tại bằng số sao cần thiết.");
        action_btn(s, BM_A_KEYS, "All keys", "Tất cả chìa khóa", "F4",
                   "Collects every key type and sets the key count of every island to its total.",
                   "Nhận mọi loại chìa khóa và đặt số chìa khóa của mọi đảo bằng tổng số.");
        action_btn(s, BM_A_RELICS, "All relics", "Tất cả di vật", "F5",
                   "Sets the relic count of every island to its total.",
                   "Đặt số di vật của mọi đảo bằng tổng số.");
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.62f, 0.30f, 1.0f));
        ImGui::TextWrapped("%s", T("Warning: these can unlock Epic achievements and they change the current save slot. Back up your save first.",
                                   "Cảnh báo: các nút này có thể mở thành tựu Epic và thay đổi slot save hiện tại. Hãy sao lưu save trước."));
        ImGui::PopStyleColor();
    }
    if (ImGui::CollapsingHeader(T("World", "Thế giới"), ImGuiTreeNodeFlags_DefaultOpen)) {
        feature_cb(BM_F_TIME2, "Time x2", "Thời gian x2", "F6",
                   "Doubles the game's time scale (everything moves twice as fast). Off puts it back to 1.",
                   "Nhân đôi tốc độ thời gian của game (mọi thứ chạy nhanh gấp đôi). Tắt sẽ trả về 1.");
        feature_cb(BM_F_MARKERS, "Item markers", "Đánh dấu vật phẩm", "F7",
                   "Draws a marker on every star, relic, key, map and memory that is not collected yet.",
                   "Vẽ dấu trên mọi sao, di vật, chìa khóa, bản đồ và ký ức chưa nhặt.");
        feature_cb(BM_F_GATES, "Gate debug skip", "Bỏ qua điều kiện cổng", "F8",
                   "Turns on the game's own DebugSkipUnlockCheck on every star gate.",
                   "Bật cờ DebugSkipUnlockCheck có sẵn của game trên mọi cổng sao.");
    }
    ImGui::Spacing();
    ImGui::TextDisabled("%s", T("Not in this game: god mode, money, jump (no health, currency or jump exists).",
                                "Game không có: bất tử, tiền, nhảy (game không có máu, tiền hay nhảy)."));
    if (ImGui::CollapsingHeader(T("Settings", "Cài đặt"))) {
        if (g_font_vi_ok) {
            int lang = g_lang;
            ImGui::SetNextItemWidth(170.0f * sc);
            if (ImGui::Combo(T("Language  [F11]", "Ngôn ngữ  [F11]"), &lang, "English\0Tiếng Việt\0")) { g_lang = lang; ini_save(); }
        }
        float us = g_user_scale;
        ImGui::SetNextItemWidth(170.0f * sc);
        if (ImGui::SliderFloat(T("UI scale", "Cỡ giao diện"), &us, 0.6f, 2.0f, "%.2f")) g_user_scale = us;
        if (ImGui::IsItemDeactivatedAfterEdit()) ini_save();
        bool hud = g_hud != 0;
        if (ImGui::Checkbox(T("Show active features on screen", "Hiện các tính năng đang bật trên màn hình"), &hud)) { g_hud = hud ? 1 : 0; ini_save(); }
        action_btn(s, BM_A_DIAG, "Write diagnostics to log", "Ghi chẩn đoán vào log", "F12",
                   "Writes the current game state to bermuda_trainer.log (useful for bug reports).",
                   "Ghi trạng thái game hiện tại vào bermuda_trainer.log (hữu ích khi báo lỗi).");
    }
    ImGui::Spacing();
    ImGui::TextDisabled("%s", T("F9 / Insert: show / hide this menu", "F9 / Insert: hiện / ẩn menu này"));
    ImGui::TextDisabled("hook %ld/1   ticks %ld   frames %ld", s.hooks_ok, s.ticks, (long)g_frames);
    ImGui::End();
    if (!open) bm_overlay_set_menu_open(0);
}

/* item markers: world position -> screen (camera pixels, origin bottom-left) -> overlay */
static void draw_markers(const BmSnapshot &s, float sc) {
    if (!s.toggles[BM_F_MARKERS] || s.n_markers <= 0 || s.cam_w < 1.0f || s.cam_h < 1.0f) return;
    ImGuiIO &io = ImGui::GetIO();
    float kx = io.DisplaySize.x / s.cam_w, ky = io.DisplaySize.y / s.cam_h;
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    for (int i = 0; i < s.n_markers; i++) {
        const BmMarker &m = s.markers[i];
        ImVec2 p(m.x * kx, (s.cam_h - m.y) * ky);
        float r = 11.0f * sc;
        /* an item outside the view is pinned to the screen edge (smaller, so you can see which way to look) */
        float mg = 16.0f * sc;
        bool off = p.x < mg || p.y < mg || p.x > io.DisplaySize.x - mg || p.y > io.DisplaySize.y - mg;
        if (off) {
            p.x = p.x < mg ? mg : (p.x > io.DisplaySize.x - mg ? io.DisplaySize.x - mg : p.x);
            p.y = p.y < mg ? mg : (p.y > io.DisplaySize.y - mg ? io.DisplaySize.y - mg : p.y);
            r *= 0.9f;
        }
        { static int logged; if (logged < 14) { logged++; bm_log("overlay: marker kind %d cam (%.0f,%.0f) -> draw (%.0f,%.0f) %s display %.0fx%.0f", m.kind, m.x, m.y, p.x, p.y, off ? "edge" : "view", io.DisplaySize.x, io.DisplaySize.y); } }
        dl->AddCircleFilled(p, r, IM_COL32(0, 0, 0, off ? 110 : 150), 20);
        dl->AddCircle(p, r, KIND_COL[m.kind], 20, 2.5f * sc);
        ImVec2 ts = ImGui::CalcTextSize(KIND_CH[m.kind]);
        dl->AddText(ImVec2(p.x - ts.x * 0.5f, p.y - ts.y * 0.5f), KIND_COL[m.kind], KIND_CH[m.kind]);
    }
}

/* small always-on strip (menu closed): active features, marker counts, a one-time hint */
static void draw_hud(const BmSnapshot &s, float sc) {
    static const char *const en[BM_F_COUNT] = { "Time x2", "Markers", "Gate skip" };
    static const char *const vi[BM_F_COUNT] = { "Thời gian x2", "Đánh dấu", "Bỏ qua cổng" };
    char line[256]; line[0] = 0;
    int any = 0;
    for (int i = 0; i < BM_F_COUNT; i++) {
        if (!s.toggles[i]) continue;
        size_t n = strlen(line);
        snprintf(line + n, sizeof line - n, "%s%s", any ? "  |  " : "", T(en[i], vi[i]));
        any = 1;
    }
    if (s.toggles[BM_F_MARKERS]) {
        size_t n = strlen(line);
        snprintf(line + n, sizeof line - n, "  (");
        for (int k = 0; k < BM_K_COUNT; k++) { n = strlen(line); snprintf(line + n, sizeof line - n, "%s%s %d", k ? ", " : "", T(KIND_EN[k], KIND_VI[k]), s.marker_counts[k]); }
        n = strlen(line); snprintf(line + n, sizeof line - n, ")");
    }
    char hint[160]; hint[0] = 0;
    DWORD since = GetTickCount() - g_first_frame_tick;
    if (since > 2000 && since < 17000)
        snprintf(hint, sizeof hint, "Down in Bermuda Trainer v%s - %s", BM_TRAINER_VERSION, T("press F9 for the menu", "nhấn F9 để mở menu"));
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    float x = 12.0f * sc, y = 8.0f * sc;
    if (g_hud && any) {
        char full[400]; snprintf(full, sizeof full, "TRAINER: %s", line);
        ImVec2 sz = ImGui::CalcTextSize(full);
        dl->AddRectFilled(ImVec2(x - 6 * sc, y - 3 * sc), ImVec2(x + sz.x + 6 * sc, y + sz.y + 3 * sc), IM_COL32(0, 0, 0, 140), 4.0f * sc);
        dl->AddText(ImVec2(x, y), IM_COL32(110, 225, 240, 255), full);
        y += sz.y + 10.0f * sc;
    }
    if (hint[0]) {
        ImVec2 sz = ImGui::CalcTextSize(hint);
        dl->AddRectFilled(ImVec2(x - 6 * sc, y - 3 * sc), ImVec2(x + sz.x + 6 * sc, y + sz.y + 3 * sc), IM_COL32(0, 0, 0, 140), 4.0f * sc);
        dl->AddText(ImVec2(x, y), IM_COL32(235, 235, 235, 255), hint);
    }
}

static void draw_toast(float sc) {
    char msg[200]; msg[0] = 0;
    EnterCriticalSection(&g_toast_cs);
    DWORD age = GetTickCount() - g_toast_tick;
    if (g_toast_tick && age < 2400) snprintf(msg, sizeof msg, "%s", T(g_toast_en, g_toast_vi));
    LeaveCriticalSection(&g_toast_cs);
    if (!msg[0]) return;
    float alpha = age > 1800 ? 1.0f - (age - 1800) / 600.0f : 1.0f;
    ImGuiIO &io = ImGui::GetIO();
    ImVec2 sz = ImGui::CalcTextSize(msg);
    ImVec2 p((io.DisplaySize.x - sz.x) * 0.5f, 40.0f * sc);
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    dl->AddRectFilled(ImVec2(p.x - 14 * sc, p.y - 7 * sc), ImVec2(p.x + sz.x + 14 * sc, p.y + sz.y + 7 * sc),
                      IM_COL32(8, 20, 26, (int)(210 * alpha)), 8.0f * sc);
    dl->AddRect(ImVec2(p.x - 14 * sc, p.y - 7 * sc), ImVec2(p.x + sz.x + 14 * sc, p.y + sz.y + 7 * sc),
                IM_COL32(70, 190, 210, (int)(200 * alpha)), 8.0f * sc);
    dl->AddText(p, IM_COL32(255, 255, 255, (int)(255 * alpha)), msg);
}

/* ------------------------------------------------------------------ frame */
static const GUID kIID_ID3D11Device    = { 0xdb6f6ddb, 0xac77, 0x4e88, { 0x82, 0x53, 0x81, 0x9d, 0xf9, 0xbb, 0xf1, 0x40 } };
static const GUID kIID_ID3D11Texture2D = { 0x6f15aaf2, 0xd208, 0x4e89, { 0x9a, 0xb4, 0x48, 0x95, 0x35, 0xd3, 0x4f, 0x9c } };

static DXGI_FORMAT view_format(DXGI_FORMAT f) {
    switch (f) {
    case DXGI_FORMAT_R8G8B8A8_TYPELESS:    return DXGI_FORMAT_R8G8B8A8_UNORM;
    case DXGI_FORMAT_B8G8R8A8_TYPELESS:    return DXGI_FORMAT_B8G8R8A8_UNORM;
    case DXGI_FORMAT_B8G8R8X8_TYPELESS:    return DXGI_FORMAT_B8G8R8X8_UNORM;
    case DXGI_FORMAT_R10G10B10A2_TYPELESS: return DXGI_FORMAT_R10G10B10A2_UNORM;
    case DXGI_FORMAT_R16G16B16A16_TYPELESS:return DXGI_FORMAT_R16G16B16A16_FLOAT;
    default: return f;
    }
}

static void shutdown_imgui(void) {
    if (!g_ready) return;
    if (g_orig_wndproc && g_hwnd) SetWindowLongPtrW(g_hwnd, GWLP_WNDPROC, (LONG_PTR)g_orig_wndproc);
    g_orig_wndproc = NULL;
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    g_ready = false; g_hwnd = NULL; g_dev = NULL;
}

static bool init_imgui(IDXGISwapChain *sc, ID3D11Device *dev, ID3D11DeviceContext *ctx, HWND hwnd) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = g_imgui_ini;
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;       /* only while the menu is open we own the cursor */
    g_font_vi_ok = load_fonts(io);
    setup_style();
    if (!ImGui_ImplWin32_Init(hwnd)) { ImGui::DestroyContext(); return false; }
    if (!ImGui_ImplDX11_Init(dev, ctx)) { ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext(); return false; }
    g_orig_wndproc = (WNDPROC)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)hk_wndproc);
    g_hwnd = hwnd;
    g_dev = dev;
    g_ready = true;
    (void)sc;
    return true;
}

static void render_overlay(IDXGISwapChain *sc) {
    DXGI_SWAP_CHAIN_DESC desc;
    if (FAILED(sc->GetDesc(&desc)) || !desc.OutputWindow) return;
    if (desc.SampleDesc.Count > 1) return;                 /* never seen on Unity back buffers */

    CsGuard lock;
    ID3D11Device *dev = NULL;
    if (FAILED(sc->GetDevice(kIID_ID3D11Device, (void **)&dev)) || !dev) {
        bm_log("overlay: swap chain has no D3D11 device (game not using D3D11) - overlay disabled");
        InterlockedExchange(&g_failed, 1);
        return;
    }
    ID3D11DeviceContext *ctx = NULL;
    dev->GetImmediateContext(&ctx);
    if (!ctx) { dev->Release(); return; }

    /* the game recreated its device or window: rebuild the ImGui backends */
    if (g_ready && (dev != g_dev || desc.OutputWindow != g_hwnd)) {
        bm_log("overlay: device/window changed - re-initialising");
        shutdown_imgui();
    }
    if (!g_ready) {
        if (!init_imgui(sc, dev, ctx, desc.OutputWindow)) {
            bm_log("overlay: ImGui init failed - overlay disabled");
            InterlockedExchange(&g_failed, 1);
            ctx->Release(); dev->Release();
            return;
        }
        g_first_frame_tick = GetTickCount();
        bm_log("overlay: ImGui initialised (%ux%u, format %d, hwnd %p)", desc.BufferDesc.Width,
               desc.BufferDesc.Height, (int)desc.BufferDesc.Format, (void *)desc.OutputWindow);
        char flag[MAX_PATH], e[8];
        snprintf(flag, sizeof flag, "%s\\trainer_menu_open.flag", bm_dir());
        if ((GetEnvironmentVariableA("BM_MENU_AUTOOPEN", e, sizeof e) && e[0] == '1') || file_exists(flag))
            bm_overlay_set_menu_open(1);
    }

    ID3D11Texture2D *bb = NULL;
    if (FAILED(sc->GetBuffer(0, kIID_ID3D11Texture2D, (void **)&bb)) || !bb) { ctx->Release(); dev->Release(); return; }
    D3D11_TEXTURE2D_DESC td; bb->GetDesc(&td);
    ID3D11RenderTargetView *rtv = NULL;
    if (FAILED(dev->CreateRenderTargetView(bb, NULL, &rtv)) || !rtv) {
        D3D11_RENDER_TARGET_VIEW_DESC rd; memset(&rd, 0, sizeof rd);
        rd.Format = view_format(td.Format);
        rd.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
        if (FAILED(dev->CreateRenderTargetView(bb, &rd, &rtv))) rtv = NULL;
    }
    bb->Release();
    if (!rtv) { ctx->Release(); dev->Release(); return; }

    /* menu open/close requests from the hotkey thread */
    if (InterlockedExchange(&g_menu_toggle_req, 0)) g_menu_open = !g_menu_open;
    static LONG prev_open = 0;
    ImGuiIO &io = ImGui::GetIO();
    if (g_menu_open != prev_open) {
        io.ClearInputKeys();
        io.ClearEventsQueue();
        if (g_menu_open) {
            io.ConfigFlags &= ~ImGuiConfigFlags_NoMouseCursorChange;
            io.MouseDrawCursor = true;
            ClipCursor(NULL);
        } else {
            io.MouseDrawCursor = false;
            io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
            ini_save();
        }
        prev_open = g_menu_open;
    }

    float sc_ui = (float)td.Height / 1080.0f;
    if (sc_ui < 0.85f) sc_ui = 0.85f;
    if (sc_ui > 2.5f) sc_ui = 2.5f;
    sc_ui *= g_user_scale;
    apply_scale(sc_ui);

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    io.DisplaySize = ImVec2((float)td.Width, (float)td.Height);
    ImGui::NewFrame();

    BmSnapshot snap;
    bm_get_snapshot(&snap);
    draw_markers(snap, sc_ui);
    if (g_menu_open) draw_menu(snap, sc_ui);
    else draw_hud(snap, sc_ui);
    draw_toast(sc_ui);

    ImGui::Render();

    ID3D11RenderTargetView *prev_rtv[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
    ID3D11DepthStencilView *prev_dsv = NULL;
    ctx->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, prev_rtv, &prev_dsv);
    ctx->OMSetRenderTargets(1, &rtv, NULL);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    ctx->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, prev_rtv, prev_dsv);
    for (auto &r : prev_rtv) if (r) r->Release();
    if (prev_dsv) prev_dsv->Release();

    rtv->Release();
    ctx->Release();
    dev->Release();
    InterlockedIncrement(&g_frames);
}

static HRESULT STDMETHODCALLTYPE hk_present(IDXGISwapChain *sc, UINT sync, UINT flags) {
    if (!(flags & DXGI_PRESENT_TEST) && !g_failed) render_overlay(sc);
    return o_present(sc, sync, flags);
}

/* ------------------------------------------------------------------ hook setup */
static LRESULT CALLBACK dummy_proc(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcA(h, m, w, l); }

static void *find_present_address(void) {
    HMODULE d3d = GetModuleHandleW(L"d3d11.dll");
    if (!d3d) return NULL;
    D3D11CreateDeviceAndSwapChainFn create = (D3D11CreateDeviceAndSwapChainFn)GetProcAddress(d3d, "D3D11CreateDeviceAndSwapChain");
    if (!create) return NULL;

    WNDCLASSEXA wc; memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc; wc.lpfnWndProc = dummy_proc; wc.hInstance = GetModuleHandleA(NULL);
    wc.lpszClassName = "BMTrainerDummyWnd";
    RegisterClassExA(&wc);
    HWND w = CreateWindowExA(0, wc.lpszClassName, "bm-dummy", WS_OVERLAPPED, 0, 0, 64, 64, NULL, NULL, wc.hInstance, NULL);
    if (!w) return NULL;

    DXGI_SWAP_CHAIN_DESC sd; memset(&sd, 0, sizeof sd);
    sd.BufferCount = 1;
    sd.BufferDesc.Width = 64; sd.BufferDesc.Height = 64;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = w;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    static const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0 };
    IDXGISwapChain *sc = NULL; ID3D11Device *dev = NULL; ID3D11DeviceContext *ctx = NULL; D3D_FEATURE_LEVEL got;
    HRESULT hr = create(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, levels, 3, D3D11_SDK_VERSION, &sd, &sc, &dev, &got, &ctx);
    if (FAILED(hr))   /* e.g. a remote session: the WARP software rasteriser has the same vtable layout */
        hr = create(NULL, D3D_DRIVER_TYPE_WARP, NULL, 0, levels, 3, D3D11_SDK_VERSION, &sd, &sc, &dev, &got, &ctx);
    void *present = NULL;
    if (SUCCEEDED(hr) && sc) {
        void **vtbl = *(void ***)sc;
        present = vtbl[8];                                /* IDXGISwapChain::Present */
    } else {
        bm_log("overlay: dummy swap chain failed (hr=0x%08lX)", (unsigned long)hr);
    }
    if (sc) sc->Release();
    if (ctx) ctx->Release();
    if (dev) dev->Release();
    DestroyWindow(w);
    UnregisterClassA(wc.lpszClassName, wc.hInstance);
    return present;
}

static DWORD WINAPI overlay_thread(LPVOID p) {
    (void)p;
    for (int i = 0; i < 1200; i++) {                     /* up to ~5 min for the game to load d3d11/dxgi */
        if (GetModuleHandleW(L"d3d11.dll") && GetModuleHandleW(L"dxgi.dll")) break;
        Sleep(250);
    }
    if (!GetModuleHandleW(L"d3d11.dll")) { bm_log("overlay: d3d11.dll never loaded - overlay disabled"); return 0; }
    Sleep(1500);                                          /* let Unity create its own device first */

    void *present = find_present_address();
    if (!present) { bm_log("overlay: could not locate IDXGISwapChain::Present"); return 0; }
    if (MH_CreateHook(present, (void *)hk_present, (void **)&o_present) != MH_OK ||
        MH_EnableHook(present) != MH_OK) {
        bm_log("overlay: Present hook failed");
        return 0;
    }
    bm_log("overlay: Present hooked at %p", present);

    /* watchdog: tell the user in the log when nothing has been drawn */
    for (int i = 0; i < 120 && g_frames == 0 && !g_failed; i++) Sleep(500);
    if (g_frames == 0 && !g_failed)
        bm_log("overlay: no frame after 60 s (the game is probably not rendering with D3D11)");
    return 0;
}

extern "C" void bm_overlay_start(void) {
    InitializeCriticalSection(&g_toast_cs);
    InitializeCriticalSection(&g_imgui_cs);
    snprintf(g_ini, sizeof g_ini, "%s\\bermuda_trainer.ini", bm_dir());
    snprintf(g_imgui_ini, sizeof g_imgui_ini, "%s\\bermuda_trainer_ui.ini", bm_dir());
    ini_load();
    CreateThread(NULL, 0, overlay_thread, NULL, 0, NULL);
}
