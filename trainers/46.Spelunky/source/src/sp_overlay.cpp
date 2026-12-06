/*
 * Spelunky trainer - in-game menu: Dear ImGui drawn on the game's own Direct3D 9 device.
 * Method: a throw-away device gives the vtable addresses of IDirect3DDevice9::Present and ::Reset; both are hooked with
 * MinHook.  Before the game's Present the overlay is drawn on the back buffer.  The menu is keyboard-driven (F-keys, see
 * sp_main.cpp); it takes no mouse or keyboard input from the game.  The font is loaded at run time from the game folder.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "MinHook.h"
#include "sp.h"

typedef HRESULT (WINAPI *PresentFn)(IDirect3DDevice9 *, const RECT *, const RECT *, HWND, const RGNDATA *);
typedef HRESULT (WINAPI *ResetFn)(IDirect3DDevice9 *, D3DPRESENT_PARAMETERS *);
typedef IDirect3D9 *(WINAPI *Create9Fn)(UINT);

static PresentFn o_present;
static ResetFn o_reset;
static volatile LONG g_frames, g_failed, g_menu = 1, g_lang_req;
static volatile LONG g_menu_toggle;
static int g_lang = 1;                    /* 0 English, 1 Vietnamese (default: Vietnamese first) */
static bool g_ready, g_font_ok;
static IDirect3DDevice9 *g_dev;
static DWORD g_first_tick;
static LARGE_INTEGER g_qpf, g_last;
static CRITICAL_SECTION g_toast_cs;
static char g_toast_en[160], g_toast_vi[160];
static DWORD g_toast_tick;

static const char *T(const char *en, const char *vi) { return (g_lang == 1 && g_font_ok) ? vi : en; }

extern "C" void sp_overlay_toast(const char *en, const char *vi) {
    EnterCriticalSection(&g_toast_cs);
    snprintf(g_toast_en, sizeof g_toast_en, "%s", en);
    snprintf(g_toast_vi, sizeof g_toast_vi, "%s", vi ? vi : en);
    g_toast_tick = GetTickCount();
    LeaveCriticalSection(&g_toast_cs);
}
extern "C" void sp_overlay_toggle_menu(void) { InterlockedExchange(&g_menu_toggle, 1); }
extern "C" void sp_overlay_toggle_lang(void) { InterlockedExchange(&g_lang_req, 1); }
extern "C" long sp_overlay_frames(void) { return g_frames; }

static bool file_exists(const char *p) { DWORD a = GetFileAttributesA(p); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }

static bool load_fonts(ImGuiIO &io) {
    char p[2][MAX_PATH];
    char win[MAX_PATH];
    if (!GetWindowsDirectoryA(win, MAX_PATH)) strcpy(win, "C:\\Windows");
    snprintf(p[0], MAX_PATH, "%s\\Fonts\\segoeui.ttf", win);
    snprintf(p[1], MAX_PATH, "%s\\Fonts\\arial.ttf", win);
    for (int i = 0; i < 2; i++) {
        if (!file_exists(p[i])) continue;
        ImFontConfig cfg; cfg.OversampleH = 1; cfg.OversampleV = 1;
        if (io.Fonts->AddFontFromFileTTF(p[i], 20.0f, &cfg, io.Fonts->GetGlyphRangesVietnamese())) { sp_log("overlay: font %s", p[i]); return true; }
    }
    io.Fonts->AddFontDefault();
    sp_log("overlay: no system font found, ASCII fallback (English labels only)");
    return false;
}

static void setup_style(void) {
    ImGui::StyleColorsDark();
    ImGuiStyle &s = ImGui::GetStyle();
    s.WindowRounding = 8; s.FrameRounding = 5; s.WindowPadding = ImVec2(14, 10); s.ItemSpacing = ImVec2(8, 6);
    ImVec4 *c = s.Colors;
    c[ImGuiCol_WindowBg] = ImVec4(0.04f, 0.07f, 0.16f, 0.90f);
    c[ImGuiCol_Border] = ImVec4(0.30f, 0.60f, 1.00f, 0.55f);
    c[ImGuiCol_TitleBg] = ImVec4(0.06f, 0.14f, 0.34f, 1.0f);
    c[ImGuiCol_TitleBgActive] = ImVec4(0.08f, 0.20f, 0.46f, 1.0f);
}

/* ---------------------------------------------------------------- drawing */
static void draw_markers(float W, float H) {
    if (!sp_feature_get(F_ITEMS)) return;
    /* radar box (bottom-left): player in the middle, 1 tile = 7 px, treasure given as an offset from the player (no world-to-screen needed) */
    ImDrawList *dl = ImGui::GetBackgroundDrawList();
    float sc = H / 720.0f, tile = 7.0f * sc, half = 90.0f * sc;
    ImVec2 c(24.0f * sc + half, H - 24.0f * sc - half);
    dl->AddRectFilled(ImVec2(c.x - half, c.y - half), ImVec2(c.x + half, c.y + half), IM_COL32(8, 16, 40, 150), 6.0f);
    dl->AddRect(ImVec2(c.x - half, c.y - half), ImVec2(c.x + half, c.y + half), IM_COL32(80, 150, 255, 200), 6.0f, 0, 2.0f);
    dl->AddLine(ImVec2(c.x - half, c.y), ImVec2(c.x + half, c.y), IM_COL32(80, 150, 255, 60));
    dl->AddLine(ImVec2(c.x, c.y - half), ImVec2(c.x, c.y + half), IM_COL32(80, 150, 255, 60));
    dl->AddCircleFilled(c, 4.0f * sc, IM_COL32(255, 255, 255, 255));
    int n = sp_game_marker_count(), shown = 0;
    for (int i = 0; i < n; i++) {
        float dx, dy; int kind;
        if (!sp_game_marker(i, &dx, &dy, &kind)) continue;
        float x = c.x + dx * tile, y = c.y - dy * tile;
        bool edge = false;
        if (x < c.x - half + 4) { x = c.x - half + 4; edge = true; } if (x > c.x + half - 4) { x = c.x + half - 4; edge = true; }
        if (y < c.y - half + 4) { y = c.y - half + 4; edge = true; } if (y > c.y + half - 4) { y = c.y + half - 4; edge = true; }
        ImU32 col = kind == 1 ? IM_COL32(255, 220, 60, 255) : IM_COL32(90, 255, 120, 255);
        if (edge) dl->AddCircle(ImVec2(x, y), 3.5f * sc, col, 10, 1.5f); else dl->AddCircleFilled(ImVec2(x, y), 3.5f * sc, col);
        shown++;
    }
    char cnt[32]; snprintf(cnt, sizeof cnt, "%d", n);
    dl->AddText(ImVec2(c.x - half + 6, c.y - half + 4), IM_COL32(255, 220, 60, 255), cnt);
    (void)W; (void)shown;
}

static void draw_menu(const Snapshot &s, float sc) {
    ImGui::SetNextWindowPos(ImVec2(24.0f * sc, 24.0f * sc), ImGuiCond_Always);
    ImGui::SetNextWindowSizeConstraints(ImVec2(520.0f * sc, 0), ImVec2(900.0f * sc, 1e9f));
    ImGuiWindowFlags fl = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                          ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoCollapse;
    char title[96];
    snprintf(title, sizeof title, "Spelunky Trainer v%s###sp", SP_VERSION);
    if (!ImGui::Begin(title, NULL, fl)) { ImGui::End(); return; }
    if (!s.ok) {
        ImGui::TextColored(ImVec4(1, 0.55f, 0.35f, 1), "%s", T("Trainer is OFF: this Spelunky.exe is not the supported build (see SpelunkyTrainer.log).",
                                                                  "Trainer TẮT: Spelunky.exe này không phải bản được hỗ trợ (xem SpelunkyTrainer.log)."));
        ImGui::End(); return;
    }
    int any = 0;
    for (int i = 0; i < F_COUNT; i++) any |= s.toggles[i];
    if (any) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "%s", T("TRAINER ON - do not submit scores while it is on.", "TRAINER ĐANG BẬT - đừng gửi điểm lên bảng xếp hạng khi đang bật."));
    else ImGui::TextDisabled("%s", T("Trainer ready. All features are off.", "Trainer sẵn sàng. Mọi tính năng đang tắt."));
    if (s.in_game) ImGui::Text("%s %d   %s %d   %s %d   %s %d", T("Hearts", "Tim"), s.hp, T("Bombs", "Bom"), s.bombs, T("Ropes", "Dây"), s.ropes, T("Gold", "Vàng"), s.money);
    else ImGui::TextDisabled("%s", T("Start an Adventure run to use the features (not in Deathmatch).", "Hãy vào chế độ Phiêu lưu để dùng (không dùng cho Đấu tay đôi)."));
    ImGui::Separator();
    for (int i = 0; i < F_COUNT; i++) {
        const FeatureInfo &f = SP_FI[i];
        char line[220];
        if (!s.supported[i]) {
            snprintf(line, sizeof line, "[%s]  %s   (%s)", f.key, T(f.en, f.vi), T("not available", "chưa có"));
            ImGui::TextDisabled("%s", line);
            continue;
        }
        if (f.is_action) { snprintf(line, sizeof line, "[%s]  %s", f.key, T(f.en, f.vi)); ImGui::Text("%s", line); }
        else {
            snprintf(line, sizeof line, "[%s]  %s", f.key, T(f.en, f.vi));
            ImGui::TextColored(s.toggles[i] ? ImVec4(0.4f, 1, 0.5f, 1) : ImVec4(0.8f, 0.8f, 0.8f, 1), "%s  %s", s.toggles[i] ? "ON " : "OFF", line);
        }
    }
    ImGui::Separator();
    ImGui::TextDisabled("%s", T("F9: show/hide menu    F11: English / Vietnamese", "F9: hiện/ẩn menu    F11: Tiếng Anh / Tiếng Việt"));
    ImGui::End();
}

static void draw_hud(const Snapshot &s, float sc) {
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    float x = 12.0f * sc, y = 8.0f * sc;
    char line[320]; line[0] = 0; int any = 0;
    for (int i = 0; i < F_COUNT; i++) {
        if (!s.toggles[i]) continue;
        size_t n = strlen(line);
        snprintf(line + n, sizeof line - n, "%s%s", any ? " | " : "", T(SP_FI[i].en, SP_FI[i].vi));
        any = 1;
    }
    if (any) {
        char full[380]; snprintf(full, sizeof full, "TRAINER ON: %s", line);
        ImVec2 sz = ImGui::CalcTextSize(full);
        dl->AddRectFilled(ImVec2(x - 6, y - 3), ImVec2(x + sz.x + 6, y + sz.y + 3), IM_COL32(0, 0, 0, 160), 4.0f);
        dl->AddText(ImVec2(x, y), IM_COL32(255, 210, 90, 255), full);
        y += sz.y + 10;
    }
    DWORD since = GetTickCount() - g_first_tick;
    if (since > 2000 && since < 20000 && s.ok) {
        char h[160]; snprintf(h, sizeof h, "Spelunky Trainer v%s - %s", SP_VERSION, T("F9 opens the menu", "F9 để mở menu"));
        ImVec2 sz = ImGui::CalcTextSize(h);
        dl->AddRectFilled(ImVec2(x - 6, y - 3), ImVec2(x + sz.x + 6, y + sz.y + 3), IM_COL32(0, 0, 0, 160), 4.0f);
        dl->AddText(ImVec2(x, y), IM_COL32(235, 235, 235, 255), h);
    }
}

static void draw_toast(float sc) {
    char msg[200]; msg[0] = 0;
    EnterCriticalSection(&g_toast_cs);
    DWORD age = GetTickCount() - g_toast_tick;
    if (g_toast_tick && age < 2200) snprintf(msg, sizeof msg, "%s", T(g_toast_en, g_toast_vi));
    LeaveCriticalSection(&g_toast_cs);
    if (!msg[0]) return;
    ImGuiIO &io = ImGui::GetIO();
    ImVec2 sz = ImGui::CalcTextSize(msg);
    ImVec2 p((io.DisplaySize.x - sz.x) * 0.5f, 40.0f * sc);
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    dl->AddRectFilled(ImVec2(p.x - 14, p.y - 7), ImVec2(p.x + sz.x + 14, p.y + sz.y + 7), IM_COL32(6, 16, 40, 225), 8.0f);
    dl->AddRect(ImVec2(p.x - 14, p.y - 7), ImVec2(p.x + sz.x + 14, p.y + sz.y + 7), IM_COL32(90, 170, 255, 220), 8.0f);
    dl->AddText(p, IM_COL32(255, 255, 255, 255), msg);
}

/* ---------------------------------------------------------------- frame */
static void shutdown_imgui(void) {
    if (!g_ready) return;
    ImGui_ImplDX9_Shutdown();
    ImGui::DestroyContext();
    g_ready = false; g_dev = NULL;
}

static void render_overlay(IDirect3DDevice9 *dev) {
    IDirect3DSurface9 *bb = NULL;
    if (FAILED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) || !bb) return;
    D3DSURFACE_DESC sd; bb->GetDesc(&sd);
    if (g_ready && dev != g_dev) { sp_log("overlay: device changed, re-init"); shutdown_imgui(); }
    if (!g_ready) {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO &io = ImGui::GetIO();
        io.IniFilename = NULL;
        io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
        g_font_ok = load_fonts(io);
        setup_style();
        if (!ImGui_ImplDX9_Init(dev)) { sp_log("overlay: ImGui_ImplDX9_Init failed"); ImGui::DestroyContext(); InterlockedExchange(&g_failed, 1); bb->Release(); return; }
        g_dev = dev; g_ready = true; g_first_tick = GetTickCount();
        QueryPerformanceFrequency(&g_qpf); QueryPerformanceCounter(&g_last);
        sp_log("overlay: ImGui ready on D3D9 device %p, back buffer %ux%u fmt %d", (void *)dev, sd.Width, sd.Height, (int)sd.Format);
        char e[8];
        if (GetEnvironmentVariableA("SP_MENU_HIDDEN", e, sizeof e) && e[0] == '1') g_menu = 0;
    }
    if (InterlockedExchange(&g_menu_toggle, 0)) g_menu = !g_menu;
    if (InterlockedExchange(&g_lang_req, 0)) g_lang = g_lang ? 0 : 1;

    ImGuiIO &io = ImGui::GetIO();
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    io.DeltaTime = (float)((double)(now.QuadPart - g_last.QuadPart) / (double)g_qpf.QuadPart);
    if (io.DeltaTime <= 0.0f) io.DeltaTime = 1.0f / 60.0f;
    g_last = now;
    io.DisplaySize = ImVec2((float)sd.Width, (float)sd.Height);
    float sc = (float)sd.Height / 1080.0f; if (sc < 0.7f) sc = 0.7f; if (sc > 2.5f) sc = 2.5f;
    io.FontGlobalScale = sc;

    /* draw on the back buffer, restore the game's render target */
    IDirect3DSurface9 *old_rt = NULL;
    dev->GetRenderTarget(0, &old_rt);
    dev->SetRenderTarget(0, bb);
    D3DVIEWPORT9 old_vp, vp; dev->GetViewport(&old_vp);
    vp.X = 0; vp.Y = 0; vp.Width = sd.Width; vp.Height = sd.Height; vp.MinZ = 0; vp.MaxZ = 1;
    dev->SetViewport(&vp);

    ImGui_ImplDX9_NewFrame();
    ImGui::NewFrame();
    Snapshot s; sp_get_snapshot(&s);
    draw_markers((float)sd.Width, (float)sd.Height);
    if (g_menu) draw_menu(s, sc); else draw_hud(s, sc);
    draw_toast(sc);
    ImGui::EndFrame();
    ImGui::Render();
    if (SUCCEEDED(dev->BeginScene())) {
        ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
        dev->EndScene();
    }
    dev->SetViewport(&old_vp);
    if (old_rt) { dev->SetRenderTarget(0, old_rt); old_rt->Release(); }
    bb->Release();
    InterlockedIncrement(&g_frames);
}

static HRESULT WINAPI hk_present(IDirect3DDevice9 *dev, const RECT *a, const RECT *b, HWND w, const RGNDATA *c) {
    if (!g_failed) { sp_game_tick(); render_overlay(dev); }
    return o_present(dev, a, b, w, c);
}

static HRESULT WINAPI hk_reset(IDirect3DDevice9 *dev, D3DPRESENT_PARAMETERS *pp) {
    if (g_ready) ImGui_ImplDX9_InvalidateDeviceObjects();
    HRESULT hr = o_reset(dev, pp);
    sp_log("overlay: Reset -> 0x%08lX", (unsigned long)hr);
    if (SUCCEEDED(hr) && g_ready) ImGui_ImplDX9_CreateDeviceObjects();
    return hr;
}

/* ---------------------------------------------------------------- hook setup */
static LRESULT CALLBACK dummy_proc(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcA(h, m, w, l); }

static bool find_vtable(void **present, void **reset) {
    HMODULE d3d = GetModuleHandleW(L"d3d9.dll");
    if (!d3d) return false;
    Create9Fn create = (Create9Fn)GetProcAddress(d3d, "Direct3DCreate9");
    if (!create) return false;
    WNDCLASSEXA wc; memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc; wc.lpfnWndProc = dummy_proc; wc.hInstance = GetModuleHandleA(NULL); wc.lpszClassName = "SPDummyWnd";
    RegisterClassExA(&wc);
    HWND w = CreateWindowExA(0, wc.lpszClassName, "sp", WS_OVERLAPPED, 0, 0, 64, 64, NULL, NULL, wc.hInstance, NULL);
    if (!w) return false;
    IDirect3D9 *d9 = create(D3D_SDK_VERSION);
    bool ok = false;
    if (d9) {
        D3DPRESENT_PARAMETERS pp; memset(&pp, 0, sizeof pp);
        pp.Windowed = TRUE; pp.SwapEffect = D3DSWAPEFFECT_DISCARD; pp.BackBufferFormat = D3DFMT_UNKNOWN;
        pp.hDeviceWindow = w; pp.BackBufferWidth = 64; pp.BackBufferHeight = 64;
        IDirect3DDevice9 *dev = NULL;
        HRESULT hr = d9->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, w, D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_DISABLE_DRIVER_MANAGEMENT, &pp, &dev);
        if (FAILED(hr)) {   /* the game owns the adapter (exclusive fullscreen): a null-reference device has the same vtable */
            sp_log("overlay: HAL dummy device failed 0x%08lX, trying NULLREF", (unsigned long)hr);
            hr = d9->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_NULLREF, w, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &dev);
        }
        if (SUCCEEDED(hr) && dev) {
            void **vt = *(void ***)dev;
            *reset = vt[16]; *present = vt[17];
            ok = true;
            dev->Release();
        } else sp_log("overlay: dummy D3D9 device failed 0x%08lX", (unsigned long)hr);
        d9->Release();
    }
    DestroyWindow(w); UnregisterClassA(wc.lpszClassName, wc.hInstance);
    return ok;
}

static DWORD WINAPI overlay_thread(LPVOID) {
    for (int i = 0; i < 240 && !GetModuleHandleW(L"d3d9.dll"); i++) Sleep(250);
    if (!GetModuleHandleW(L"d3d9.dll")) { sp_log("overlay: d3d9.dll never loaded"); return 0; }
    Sleep(1500);
    void *present = NULL, *reset = NULL;
    if (!find_vtable(&present, &reset)) { sp_log("overlay: could not read the D3D9 vtable"); return 0; }
    MH_STATUS st = MH_Initialize();
    if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) { sp_log("overlay: MH_Initialize failed"); return 0; }
    if (MH_CreateHook(present, (void *)hk_present, (void **)&o_present) != MH_OK ||
        MH_CreateHook(reset, (void *)hk_reset, (void **)&o_reset) != MH_OK || MH_EnableHook(MH_ALL_HOOKS) != MH_OK) {
        sp_log("overlay: hook failed");
        return 0;
    }
    sp_log("overlay: Present %p and Reset %p hooked", present, reset);
    for (int i = 0; i < 120 && g_frames == 0 && !g_failed; i++) Sleep(500);
    if (g_frames == 0) sp_log("overlay: no frame drawn after 60 s");
    return 0;
}

extern "C" void sp_overlay_start(void) {
    InitializeCriticalSection(&g_toast_cs);
    CreateThread(NULL, 0, overlay_thread, NULL, 0, NULL);
}
