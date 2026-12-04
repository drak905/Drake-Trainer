/*
 *  Guacamelee! 2 trainer - in-game overlay (Dear ImGui on the game's own D3D11 swap chain)
 *
 *    1. a throw-away D3D11 device + swap chain on a hidden window is created once, only to read
 *       the address of IDXGISwapChain::Present from the vtable;
 *    2. that function is detoured with MinHook; every frame hk_present() draws the ImGui menu
 *       on the back buffer and then calls the real Present;
 *    3. the game window's WndProc is subclassed so that, while the menu is open, mouse and
 *       keyboard messages go to ImGui instead of the game.
 *
 *  Design follows the Ghost Song overlay (same author/tooling).  Menu text is English / ASCII.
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
#include "g2_trainer.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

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
static bool               g_ready;
static HWND               g_hwnd;
static WNDPROC            g_orig_wndproc;
static ID3D11Device      *g_dev;               /* only compared, never dereferenced */
static ImGuiStyle         g_base_style;
static float              g_applied_scale = -1.0f;
static DWORD              g_first_frame_tick;
static char               g_imgui_ini[MAX_PATH];
static float              g_user_scale = 1.0f;

static CRITICAL_SECTION g_imgui_cs;
struct CsGuard { CsGuard() { EnterCriticalSection(&g_imgui_cs); } ~CsGuard() { LeaveCriticalSection(&g_imgui_cs); } };

static CRITICAL_SECTION g_toast_cs;
static char  g_toast[160];
static DWORD g_toast_tick;

extern "C" void g2_overlay_toast(const char *msg) {
    if (!msg) return;
    EnterCriticalSection(&g_toast_cs);
    snprintf(g_toast, sizeof g_toast, "%s", msg);
    g_toast_tick = GetTickCount();
    LeaveCriticalSection(&g_toast_cs);
}
extern "C" long g2_overlay_frames(void) { return g_frames; }
extern "C" int  g2_overlay_menu_open(void) { return g_menu_open ? 1 : 0; }
extern "C" void g2_overlay_toggle_menu(void) { InterlockedExchange(&g_menu_toggle_req, 1); }
extern "C" void g2_overlay_set_menu_open(int open) { InterlockedExchange(&g_menu_open, open ? 1 : 0); }

/* imgui_impl_dx11 compiles two tiny shaders at run time with D3DCompile.  Resolve it lazily so that a missing
 * d3dcompiler DLL can never stop the game from starting (this DLL is loaded at process start). */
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
            if (r) return r;
            break;
        case WM_MOUSEMOVE: case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL:
        case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MBUTTONDBLCLK:
        case WM_XBUTTONDOWN: case WM_XBUTTONUP: case WM_XBUTTONDBLCLK:
        case WM_NCMOUSEMOVE:
            return 0;                                /* the game must not see the mouse */
        case WM_KEYDOWN: case WM_CHAR: case WM_UNICHAR: case WM_IME_CHAR:
            return 0;                                /* ... nor the keyboard (key-ups and Alt keys still pass) */
        case WM_INPUT:
            return DefWindowProcW(h, m, w, l);
        default: break;
        }
    }
    return CallWindowProcW(g_orig_wndproc, h, m, w, l);
}

/* ------------------------------------------------------------------ fonts / style */
static bool file_exists(const char *p) { DWORD a = GetFileAttributesA(p); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }

static void load_fonts(ImGuiIO &io) {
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
        if (io.Fonts->AddFontFromFileTTF(path, 18.0f, &cfg, io.Fonts->GetGlyphRangesDefault())) { g2_log("overlay: font %s", n); return; }
    }
    io.Fonts->AddFontDefault();
    g2_log("overlay: no system font found, default ImGui font");
}

static void setup_style(void) {
    ImGui::StyleColorsDark();
    ImGuiStyle &s = ImGui::GetStyle();
    s.WindowRounding = 8.0f; s.FrameRounding = 5.0f; s.GrabRounding = 5.0f; s.PopupRounding = 5.0f;
    s.ChildRounding = 5.0f; s.ScrollbarRounding = 6.0f; s.TabRounding = 5.0f;
    s.WindowPadding = ImVec2(12, 10); s.ItemSpacing = ImVec2(8, 7); s.FramePadding = ImVec2(8, 4);
    s.WindowBorderSize = 1.0f; s.FrameBorderSize = 0.0f;
    ImVec4 *c = s.Colors;
    const ImVec4 accent(0.96f, 0.62f, 0.18f, 1.0f);       /* warm orange: Guacamelee palette */
    c[ImGuiCol_WindowBg]        = ImVec4(0.09f, 0.07f, 0.06f, 0.94f);
    c[ImGuiCol_Border]          = ImVec4(0.96f, 0.62f, 0.18f, 0.45f);
    c[ImGuiCol_TitleBg]         = ImVec4(0.16f, 0.10f, 0.06f, 1.0f);
    c[ImGuiCol_TitleBgActive]   = ImVec4(0.30f, 0.17f, 0.05f, 1.0f);
    c[ImGuiCol_FrameBg]         = ImVec4(0.20f, 0.15f, 0.12f, 1.0f);
    c[ImGuiCol_FrameBgHovered]  = ImVec4(0.34f, 0.24f, 0.14f, 1.0f);
    c[ImGuiCol_FrameBgActive]   = ImVec4(0.42f, 0.29f, 0.14f, 1.0f);
    c[ImGuiCol_CheckMark]       = accent;
    c[ImGuiCol_SliderGrab]      = accent;
    c[ImGuiCol_Button]          = ImVec4(0.42f, 0.24f, 0.08f, 1.0f);
    c[ImGuiCol_ButtonHovered]   = ImVec4(0.60f, 0.35f, 0.10f, 1.0f);
    c[ImGuiCol_ButtonActive]    = ImVec4(0.75f, 0.45f, 0.12f, 1.0f);
    c[ImGuiCol_Header]          = ImVec4(0.36f, 0.21f, 0.08f, 1.0f);
    c[ImGuiCol_HeaderHovered]   = ImVec4(0.52f, 0.31f, 0.10f, 1.0f);
    c[ImGuiCol_HeaderActive]    = ImVec4(0.64f, 0.38f, 0.12f, 1.0f);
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

/* ------------------------------------------------------------------ menu */
static const char *const kFeatTip[G2_F_COUNT] = {
    "Players take no damage (game flag g_playersInvincible).",
    "Attacks cost no stamina (game flag g_infiniteMana).",
    "Shops and spending never take your money; gold is kept at the 99,999 cap.",
    "Unlimited air jumps (game flag g_debugFly).",
    "Player run speed multiplier (see Speed multiplier).",
    "Reveals the whole map.",
    "Enemies that take damage die. Use with care on bosses.",
    "Keeps the Intenso bar full.",
    "Turns on the game's own hidden debug menu.",
};
static const char *const kActTip[G2_A_COUNT] = {
    "Adds Gold (the game caps it at 99,999).",
    "Adds Platinum (the game caps it at 99,999).",
    "Cycles the speed multiplier x2 / x3 / x4.",
    "Writes the current state to GuacTrainer.log.",
};
static const char *const kFeatName[G2_F_COUNT] = { "God mode", "Infinite stamina", "Unlimited money", "Unlimited jump", "Move speed", "Show whole map", "One-hit kill", "Infinite Intenso", "Game debug menu" };
static const char *const kActName[G2_A_COUNT] = { "Add Gold", "Add Platinum", "Cycle speed", "Write diagnostics" };

static void feature_cb(const G2Snapshot &s, int id) {
    char buf[200];
    snprintf(buf, sizeof buf, "%s%s%s%s###f%d", kFeatName[id], s.hotkey_f[id][0] ? "  [" : "", s.hotkey_f[id], s.hotkey_f[id][0] ? "]" : "", id);
    bool v = s.toggles[id] != 0;
    ImGui::BeginDisabled(!s.avail_f[id]);
    if (ImGui::Checkbox(buf, &v)) g2_feature_set(id, v ? 1 : 0);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s%s", kFeatTip[id], s.avail_f[id] ? "" : "  (not available in this game build)");
}

static void action_btn(const G2Snapshot &s, int id, float width) {
    char buf[200];
    snprintf(buf, sizeof buf, "%s%s%s%s###a%d", kActName[id], s.hotkey_a[id][0] ? "  [" : "", s.hotkey_a[id], s.hotkey_a[id][0] ? "]" : "", id);
    ImGui::BeginDisabled(!s.avail_a[id]);
    bool pressed = ImGui::Button(buf, ImVec2(width, 0));
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", kActTip[id]);
    if (pressed) g2_action(id);
}

static void draw_menu(const G2Snapshot &s, float sc) {
    ImGui::SetNextWindowPos(ImVec2(40.0f * sc, 60.0f * sc), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(430.0f * sc, 0.0f), ImVec2(700.0f * sc, 1e9f));
    bool open = true;
    char title[96];
    snprintf(title, sizeof title, "Guacamelee! 2 Trainer  v%s###g2_trainer_main", G2_TRAINER_VERSION);
    if (!ImGui::Begin(title, &open, ImGuiWindowFlags_AlwaysAutoResize)) { ImGui::End(); if (!open) g2_overlay_set_menu_open(0); return; }

    if (s.gold >= 0) ImGui::Text("Gold: %d      Platinum: %d", s.gold, s.platinum);
    ImGui::TextColored(s.in_game ? ImVec4(0.5f, 1.0f, 0.5f, 1.0f) : ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "%s",
                       s.in_game ? "In game" : "Waiting for a level (menus: some features act when you play)");
    ImGui::Spacing();
    if (ImGui::CollapsingHeader("Player", ImGuiTreeNodeFlags_DefaultOpen)) {
        feature_cb(s, G2_F_GOD);
        feature_cb(s, G2_F_STAMINA);
        feature_cb(s, G2_F_INTENSO);
        feature_cb(s, G2_F_JUMP);
        feature_cb(s, G2_F_SPEED);
        ImGui::Text("Speed multiplier: x%.0f", s.speed_mult);
        ImGui::SameLine();
        action_btn(s, G2_A_SPEEDCYCLE, 0.0f);
    }
    if (ImGui::CollapsingHeader("Money", ImGuiTreeNodeFlags_DefaultOpen)) {
        float half = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
        action_btn(s, G2_A_ADDGOLD, half);
        ImGui::SameLine();
        action_btn(s, G2_A_ADDPLAT, half);
        feature_cb(s, G2_F_INFMONEY);
    }
    if (ImGui::CollapsingHeader("Combat and world", ImGuiTreeNodeFlags_DefaultOpen)) {
        feature_cb(s, G2_F_OHK);
        feature_cb(s, G2_F_MAP);
    }
    if (ImGui::CollapsingHeader("Settings")) {
        float us = g_user_scale;
        ImGui::SetNextItemWidth(170.0f * sc);
        if (ImGui::SliderFloat("UI scale", &us, 0.6f, 2.0f, "%.2f")) g_user_scale = us;
        action_btn(s, G2_A_DIAG, -1.0f);
    }
    ImGui::Spacing();
    ImGui::TextDisabled("F12 / Insert: show / hide this menu");
    ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.35f, 1.0f), "Cheats can unlock achievements / post scores. Use offline.");
    ImGui::TextDisabled("hooks %ld/4   ticks %ld   frames %ld", s.hooks_ok, s.ticks, (long)g_frames);
    ImGui::End();
    if (!open) g2_overlay_set_menu_open(0);
}

static void draw_hud(const G2Snapshot &s, float sc) {
    char line[256]; line[0] = 0;
    int any = 0;
    for (int i = 0; i < G2_F_COUNT; i++) {
        if (!s.toggles[i]) continue;
        size_t n = strlen(line);
        snprintf(line + n, sizeof line - n, "%s%s", any ? "  |  " : "", kFeatName[i]);
        any = 1;
    }
    char hint[160]; hint[0] = 0;
    DWORD since = GetTickCount() - g_first_frame_tick;
    if (since > 2000 && since < 17000) snprintf(hint, sizeof hint, "Guacamelee! 2 Trainer v%s - press F12 for the menu", G2_TRAINER_VERSION);
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    float x = 12.0f * sc, y = 8.0f * sc;
    if (any) {
        char full[300]; snprintf(full, sizeof full, "TRAINER: %s", line);
        ImVec2 sz = ImGui::CalcTextSize(full);
        dl->AddRectFilled(ImVec2(x - 6 * sc, y - 3 * sc), ImVec2(x + sz.x + 6 * sc, y + sz.y + 3 * sc), IM_COL32(0, 0, 0, 140), 4.0f * sc);
        dl->AddText(ImVec2(x, y), IM_COL32(250, 170, 60, 255), full);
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
    if (g_toast_tick && age < 2400) snprintf(msg, sizeof msg, "%s", g_toast);
    LeaveCriticalSection(&g_toast_cs);
    if (!msg[0]) return;
    float alpha = age > 1800 ? 1.0f - (age - 1800) / 600.0f : 1.0f;
    ImGuiIO &io = ImGui::GetIO();
    ImVec2 sz = ImGui::CalcTextSize(msg);
    ImVec2 p((io.DisplaySize.x - sz.x) * 0.5f, 40.0f * sc);
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    dl->AddRectFilled(ImVec2(p.x - 14 * sc, p.y - 7 * sc), ImVec2(p.x + sz.x + 14 * sc, p.y + sz.y + 7 * sc),
                      IM_COL32(26, 14, 6, (int)(210 * alpha)), 8.0f * sc);
    dl->AddRect(ImVec2(p.x - 14 * sc, p.y - 7 * sc), ImVec2(p.x + sz.x + 14 * sc, p.y + sz.y + 7 * sc),
                IM_COL32(240, 160, 50, (int)(200 * alpha)), 8.0f * sc);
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

static bool init_imgui(ID3D11Device *dev, ID3D11DeviceContext *ctx, HWND hwnd) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = NULL;                                       /* no extra file in the game folder */
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    load_fonts(io);
    setup_style();
    if (!ImGui_ImplWin32_Init(hwnd)) { ImGui::DestroyContext(); return false; }
    if (!ImGui_ImplDX11_Init(dev, ctx)) { ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext(); return false; }
    g_orig_wndproc = (WNDPROC)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)hk_wndproc);
    g_hwnd = hwnd;
    g_dev = dev;
    g_ready = true;
    return true;
}

static void render_overlay(IDXGISwapChain *sc) {
    DXGI_SWAP_CHAIN_DESC desc;
    if (FAILED(sc->GetDesc(&desc)) || !desc.OutputWindow) return;
    if (desc.SampleDesc.Count > 1) return;

    CsGuard lock;
    ID3D11Device *dev = NULL;
    if (FAILED(sc->GetDevice(kIID_ID3D11Device, (void **)&dev)) || !dev) {
        g2_log("overlay: swap chain has no D3D11 device - overlay disabled");
        InterlockedExchange(&g_failed, 1);
        return;
    }
    ID3D11DeviceContext *ctx = NULL;
    dev->GetImmediateContext(&ctx);
    if (!ctx) { dev->Release(); return; }

    if (g_ready && (dev != g_dev || desc.OutputWindow != g_hwnd)) {
        g2_log("overlay: device/window changed - re-initialising");
        shutdown_imgui();
    }
    if (!g_ready) {
        if (!init_imgui(dev, ctx, desc.OutputWindow)) {
            g2_log("overlay: ImGui init failed - overlay disabled");
            InterlockedExchange(&g_failed, 1);
            ctx->Release(); dev->Release();
            return;
        }
        g_first_frame_tick = GetTickCount();
        g2_log("overlay: ImGui initialised (%ux%u, format %d, hwnd %p)", desc.BufferDesc.Width, desc.BufferDesc.Height, (int)desc.BufferDesc.Format, (void *)desc.OutputWindow);
        char flag[MAX_PATH];
        snprintf(flag, sizeof flag, "%s\\trainer_menu_open.flag", g2_dir());
        if (file_exists(flag)) g2_overlay_set_menu_open(1);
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

    G2Snapshot snap;
    g2_get_snapshot(&snap);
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
    if (!(flags & DXGI_PRESENT_TEST)) {
        g2_render_tick();
        if (!g_failed) render_overlay(sc);
    }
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
    wc.lpszClassName = "G2TrainerDummyWnd";
    RegisterClassExA(&wc);
    HWND w = CreateWindowExA(0, wc.lpszClassName, "g2-dummy", WS_OVERLAPPED, 0, 0, 64, 64, NULL, NULL, wc.hInstance, NULL);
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
    if (FAILED(hr))
        hr = create(NULL, D3D_DRIVER_TYPE_WARP, NULL, 0, levels, 3, D3D11_SDK_VERSION, &sd, &sc, &dev, &got, &ctx);
    void *present = NULL;
    if (SUCCEEDED(hr) && sc) {
        void **vtbl = *(void ***)sc;
        present = vtbl[8];                                /* IDXGISwapChain::Present */
    } else {
        g2_log("overlay: dummy swap chain failed (hr=0x%08lX)", (unsigned long)hr);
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
    for (int i = 0; i < 1200; i++) {
        if (GetModuleHandleW(L"d3d11.dll") && GetModuleHandleW(L"dxgi.dll")) break;
        Sleep(250);
    }
    if (!GetModuleHandleW(L"d3d11.dll")) { g2_log("overlay: d3d11.dll never loaded - overlay disabled"); return 0; }
    Sleep(1500);                                          /* let the game create its own device first */

    void *present = find_present_address();
    if (!present) { g2_log("overlay: could not locate IDXGISwapChain::Present"); return 0; }
    if (MH_CreateHook(present, (void *)hk_present, (void **)&o_present) != MH_OK || MH_EnableHook(present) != MH_OK) {
        g2_log("overlay: Present hook failed");
        return 0;
    }
    g2_log("overlay: Present hooked at %p", present);
    for (int i = 0; i < 120 && g_frames == 0 && !g_failed; i++) Sleep(500);
    if (g_frames == 0 && !g_failed) g2_log("overlay: no frame after 60 s");
    return 0;
}

extern "C" void g2_overlay_start(void) {
    InitializeCriticalSection(&g_toast_cs);
    InitializeCriticalSection(&g_imgui_cs);
    snprintf(g_imgui_ini, sizeof g_imgui_ini, "%s\\GuacTrainer_ui.ini", g2_dir());
    CreateThread(NULL, 0, overlay_thread, NULL, 0, NULL);
}
