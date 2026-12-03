/*
 *  Wonder Boy: The Dragon's Trap trainer - in-game menu (Dear ImGui on the game's own D3D11 swap chain)
 *  Same method as the Ghost Song trainer: the address of IDXGISwapChain::Present is read from a throw-away
 *  swap chain, hooked with MinHook, and an own ImGui context draws on the back buffer after the game.
 *  The game's own ImGui context (debug tools) is never touched.  The menu font is the game's DroidSans.ttf.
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
#include "wbdt.h"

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
static ID3D11Device      *g_dev;                 /* only compared */
static bool               g_font_ok;
static ImGuiStyle         g_base_style;
static float              g_applied_scale = -1.0f;
static DWORD              g_first_frame_tick;

static char  g_ini[MAX_PATH];
static char  g_imgui_ini[MAX_PATH];
static int   g_lang;                             /* 0 = English, 1 = Vietnamese */
static float g_user_scale = 1.0f;
static int   g_hud = 1;
static int   g_amount = 10000;

static CRITICAL_SECTION g_imgui_cs;
struct CsGuard { CsGuard() { EnterCriticalSection(&g_imgui_cs); } ~CsGuard() { LeaveCriticalSection(&g_imgui_cs); } };

static CRITICAL_SECTION g_toast_cs;
static char  g_toast_en[160], g_toast_vi[160];
static DWORD g_toast_tick;

static const char *T(const char *en, const char *vi) { return (g_lang == 1 && g_font_ok) ? vi : en; }

static void ini_load(void) {
    g_lang       = GetPrivateProfileIntA("ui", "language_vi", 0, g_ini) ? 1 : 0;
    g_user_scale = GetPrivateProfileIntA("ui", "scale_percent", 100, g_ini) / 100.0f;
    g_hud        = GetPrivateProfileIntA("ui", "hud", 1, g_ini) ? 1 : 0;
    g_amount     = GetPrivateProfileIntA("ui", "add_amount", 10000, g_ini);
    if (g_user_scale < 0.5f) g_user_scale = 0.5f;
    if (g_user_scale > 2.5f) g_user_scale = 2.5f;
    if (g_amount < 1) g_amount = 1;
    wbdt_set_add_amount(g_amount);
}
static void ini_save(void) {
    char b[32];
    WritePrivateProfileStringA("ui", "language_vi", g_lang ? "1" : "0", g_ini);
    snprintf(b, sizeof b, "%d", (int)(g_user_scale * 100.0f + 0.5f));
    WritePrivateProfileStringA("ui", "scale_percent", b, g_ini);
    WritePrivateProfileStringA("ui", "hud", g_hud ? "1" : "0", g_ini);
    snprintf(b, sizeof b, "%d", g_amount);
    WritePrivateProfileStringA("ui", "add_amount", b, g_ini);
}

extern "C" void wbdt_overlay_toast(const char *en, const char *vi) {
    if (!en) return;
    EnterCriticalSection(&g_toast_cs);
    snprintf(g_toast_en, sizeof g_toast_en, "%s", en);
    snprintf(g_toast_vi, sizeof g_toast_vi, "%s", vi ? vi : en);
    g_toast_tick = GetTickCount();
    LeaveCriticalSection(&g_toast_cs);
}
extern "C" long wbdt_overlay_frames(void) { return g_frames; }
extern "C" int  wbdt_overlay_menu_open(void) { return g_menu_open ? 1 : 0; }
extern "C" void wbdt_overlay_toggle_menu(void) { InterlockedExchange(&g_menu_toggle_req, 1); }
extern "C" void wbdt_overlay_set_menu_open(int open) { InterlockedExchange(&g_menu_open, open ? 1 : 0); }

/* imgui_impl_dx11 compiles two tiny shaders with D3DCompile; resolve it lazily so a missing DLL cannot stop the game */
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

/* While the menu is open the mouse (and typing) belongs to the menu, not to the game.  Key-ups and Alt+key still pass. */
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
            return 0;
        case WM_CHAR: case WM_UNICHAR: case WM_IME_CHAR:
            return 0;
        case WM_INPUT:
            return DefWindowProcW(h, m, w, l);
        default: break;
        }
    }
    return CallWindowProcW(g_orig_wndproc, h, m, w, l);
}

static bool file_exists(const char *p) { DWORD a = GetFileAttributesA(p); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }

static bool load_fonts(ImGuiIO &io) {
    char path[MAX_PATH];
    /* the game's own font: <game>\bin_pc\font\DroidSans.ttf (exe64 is one level below) */
    snprintf(path, sizeof path, "%s\\..\\bin_pc\\font\\DroidSans.ttf", wbdt_dir());
    char win[MAX_PATH];
    if (!GetWindowsDirectoryA(win, sizeof win)) win[0] = 0;
    char cand[4][MAX_PATH];
    snprintf(cand[0], MAX_PATH, "%s", path);
    snprintf(cand[1], MAX_PATH, "%s\\Fonts\\segoeui.ttf", win);
    snprintf(cand[2], MAX_PATH, "%s\\Fonts\\tahoma.ttf", win);
    snprintf(cand[3], MAX_PATH, "%s\\Fonts\\arial.ttf", win);
    for (int i = 0; i < 4; i++) {
        if (!file_exists(cand[i])) continue;
        ImFontConfig cfg;
        cfg.OversampleH = 2; cfg.OversampleV = 1;
        ImFont *f = io.Fonts->AddFontFromFileTTF(cand[i], 18.0f, &cfg, io.Fonts->GetGlyphRangesVietnamese());
        if (f) { wbdt_log("overlay: font %s", cand[i]); return true; }
    }
    io.Fonts->AddFontDefault();
    wbdt_log("overlay: no TTF font found - ASCII fallback, Vietnamese labels disabled");
    return false;
}

static void setup_style(void) {
    ImGui::StyleColorsDark();
    ImGuiStyle &s = ImGui::GetStyle();
    s.WindowRounding = 8.0f; s.FrameRounding = 5.0f; s.GrabRounding = 5.0f; s.PopupRounding = 5.0f;
    s.ChildRounding = 5.0f; s.ScrollbarRounding = 6.0f;
    s.WindowPadding = ImVec2(12, 10); s.ItemSpacing = ImVec2(8, 7); s.FramePadding = ImVec2(8, 4);
    s.WindowBorderSize = 1.0f; s.FrameBorderSize = 0.0f;
    ImVec4 *c = s.Colors;
    const ImVec4 accent(0.95f, 0.72f, 0.20f, 1.0f);            /* gold: Wonder Boy */
    c[ImGuiCol_WindowBg]        = ImVec4(0.07f, 0.07f, 0.11f, 0.94f);
    c[ImGuiCol_Border]          = ImVec4(0.95f, 0.72f, 0.20f, 0.45f);
    c[ImGuiCol_TitleBg]         = ImVec4(0.16f, 0.11f, 0.05f, 1.0f);
    c[ImGuiCol_TitleBgActive]   = ImVec4(0.30f, 0.20f, 0.06f, 1.0f);
    c[ImGuiCol_FrameBg]         = ImVec4(0.15f, 0.15f, 0.21f, 1.0f);
    c[ImGuiCol_FrameBgHovered]  = ImVec4(0.30f, 0.26f, 0.14f, 1.0f);
    c[ImGuiCol_FrameBgActive]   = ImVec4(0.38f, 0.31f, 0.14f, 1.0f);
    c[ImGuiCol_CheckMark]       = accent;
    c[ImGuiCol_SliderGrab]      = accent;
    c[ImGuiCol_SliderGrabActive]= ImVec4(1.0f, 0.85f, 0.40f, 1.0f);
    c[ImGuiCol_Button]          = ImVec4(0.42f, 0.28f, 0.08f, 1.0f);
    c[ImGuiCol_ButtonHovered]   = ImVec4(0.60f, 0.40f, 0.10f, 1.0f);
    c[ImGuiCol_ButtonActive]    = ImVec4(0.75f, 0.50f, 0.12f, 1.0f);
    c[ImGuiCol_Header]          = ImVec4(0.30f, 0.20f, 0.06f, 1.0f);
    c[ImGuiCol_HeaderHovered]   = ImVec4(0.45f, 0.30f, 0.08f, 1.0f);
    c[ImGuiCol_HeaderActive]    = ImVec4(0.55f, 0.37f, 0.10f, 1.0f);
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

/* ---- PART 2 (menu, frame, hook) is in wbdt_overlay2.inc ---- */
#include "wbdt_overlay2.inc"
