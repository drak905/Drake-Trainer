/* part 2 of wbdt_overlay.cpp: menu, HUD, frame and hook */

struct FeatureInfo { const char *en, *vi, *key, *tip_en, *tip_vi; };
static const FeatureInfo FI[F_COUNT] = {
    { "God mode", "Bất tử", "F3",
      "Hits do no damage and life stays full.",
      "Bị đánh không mất máu, máu luôn đầy." },
    { "Unlimited gold and items", "Vàng và vật phẩm vô hạn", "F5",
      "Gold stays at 999999 and shopping costs nothing. Potions and magic items stay at 99.",
      "Vàng luôn 999999 và mua đồ không mất tiền. Thuốc và vật phẩm phép luôn 99." },
    { "Unlimited jump", "Nhảy vô hạn", "F6",
      "Press jump again in the air to jump again.",
      "Bấm nhảy lần nữa khi đang ở trên không để nhảy tiếp." },
    { "Move speed x2 (hero only)", "Tốc độ chạy x2 (chỉ nhân vật)", "F7",
      "The hero walks twice as fast. Monsters and music are not changed.",
      "Nhân vật chạy nhanh gấp đôi. Quái và nhạc không đổi." },
    { "One-hit kill", "Hạ gục 1 đòn", "-",
      "Experimental, not confirmed in game: sets normal monsters to 1 life so one hit should kill. Bosses are not changed.",
      "Thử nghiệm, chưa kiểm chứng trong game: quái thường chỉ còn 1 máu nên một đòn là chết. Boss không đổi." },
};
static const char *const FORM_EN[] = { "Human", "Lizard-Man", "Mouse-Man", "Piranha-Man", "Lion-Man", "Hawk-Man" };
static const char *const FORM_VI[] = { "Người", "Người thằn lằn", "Người chuột", "Người cá", "Người sư tử", "Người chim ưng" };

static void feature_cb(int id) {
    char buf[200];
    snprintf(buf, sizeof buf, "%s  [%s]###f%d", T(FI[id].en, FI[id].vi), FI[id].key, id);
    bool v = wbdt_feature_get(id) != 0;
    if (ImGui::Checkbox(buf, &v)) wbdt_feature_set(id, v ? 1 : 0);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T(FI[id].tip_en, FI[id].tip_vi));
}

static bool action_btn(const Snapshot &s, int id, const char *en, const char *vi, const char *hk,
                       const char *tip_en, const char *tip_vi, float width) {
    char buf[200];
    snprintf(buf, sizeof buf, "%s  [%s]###a%d", T(en, vi), hk, id);
    ImGui::BeginDisabled(!s.ok);
    bool pressed = ImGui::Button(buf, ImVec2(width, 0));
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", T(tip_en, tip_vi));
    if (pressed) wbdt_action(id);
    return pressed;
}

static void draw_menu(const Snapshot &s, float sc) {
    ImGui::SetNextWindowPos(ImVec2(40.0f * sc, 60.0f * sc), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(470.0f * sc, 0.0f), ImVec2(760.0f * sc, 1e9f));
    bool open = true;
    char title[96];
    snprintf(title, sizeof title, "Wonder Boy: The Dragon's Trap - Trainer  v%s###wbdt_main", WBDT_VERSION);
    if (!ImGui::Begin(title, &open, ImGuiWindowFlags_AlwaysAutoResize)) { ImGui::End(); if (!open) wbdt_overlay_set_menu_open(0); return; }

    if (!s.ok) {
        ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.35f, 1.0f), "%s",
            T("Trainer is off: this game build is not supported (see wbdt_trainer.log).",
              "Trainer đang tắt: phiên bản game này chưa được hỗ trợ (xem wbdt_trainer.log)."));
    } else if (!s.in_game) {
        ImGui::TextColored(ImVec4(1.0f, 0.80f, 0.35f, 1.0f), "%s",
            T("Waiting for a running game - start or load a save.", "Đang chờ vào game - hãy bắt đầu hoặc tải file save."));
    } else {
        int fm = s.form; if (fm < 0 || fm > 5) fm = 0;
        ImGui::Text("%s: %s    %s: %d / %d    %s: %d", T("Form", "Dạng"), T(FORM_EN[fm], FORM_VI[fm]),
                    T("Life", "Máu"), (s.life + 15) / 16, s.life_max, T("Gold", "Vàng"), s.gold);
    }
    ImGui::Spacing();

    if (ImGui::CollapsingHeader(T("Hero", "Nhân vật"), ImGuiTreeNodeFlags_DefaultOpen)) {
        feature_cb(F_GOD);
        feature_cb(F_JUMP);
        feature_cb(F_SPEED);
        feature_cb(F_ONEHIT);
    }
    if (ImGui::CollapsingHeader(T("Gold and items", "Vàng và vật phẩm"), ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SetNextItemWidth(130.0f * sc);
        int amt = g_amount;
        if (ImGui::InputInt(T("Amount", "Số lượng"), &amt, 1000, 10000)) {
            if (amt < 1) amt = 1;
            if (amt > 999999) amt = 999999;
            g_amount = amt;
            wbdt_set_add_amount(g_amount);
        }
        if (ImGui::IsItemDeactivatedAfterEdit()) ini_save();
        action_btn(s, A_ADDGOLD, "Add gold", "Cộng vàng", "F4", "Adds the amount above to your gold (max 999999).",
                   "Cộng số lượng trên vào vàng của bạn (tối đa 999999).", -1.0f);
        feature_cb(F_UNLIM);
    }
    if (ImGui::CollapsingHeader(T("World", "Thế giới"), ImGuiTreeNodeFlags_DefaultOpen)) {
        float half = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
        action_btn(s, A_REVEAL, "Reveal all locations", "Mở toàn bộ địa điểm", "F11",
                   "Marks every location in the savegame as visited (the game's own debug cheat). The game has no item map.",
                   "Đánh dấu mọi địa điểm trong file save là đã đến (cheat debug có sẵn của game). Game không có bản đồ vật phẩm.", half);
        ImGui::SameLine();
        action_btn(s, A_STONES, "Get all 6 stones", "Nhận đủ 6 viên đá", "F12",
                   "Gives all six stones, like the game's own debug cheat. This changes your save.",
                   "Nhận đủ sáu viên đá, giống mã cheat có sẵn của game. Thay đổi file save.", half);
    }
    if (ImGui::CollapsingHeader(T("Settings", "Cài đặt"))) {
        if (g_font_ok) {
            int lang = g_lang;
            ImGui::SetNextItemWidth(170.0f * sc);
            if (ImGui::Combo(T("Language", "Ngôn ngữ"), &lang, "English\0Tiếng Việt\0")) { g_lang = lang; ini_save(); }
        }
        float us = g_user_scale;
        ImGui::SetNextItemWidth(170.0f * sc);
        if (ImGui::SliderFloat(T("UI scale", "Cỡ giao diện"), &us, 0.6f, 2.0f, "%.2f")) g_user_scale = us;
        if (ImGui::IsItemDeactivatedAfterEdit()) ini_save();
        bool hud = g_hud != 0;
        if (ImGui::Checkbox(T("Show active cheats on screen", "Hiện các tính năng đang bật trên màn hình"), &hud)) { g_hud = hud ? 1 : 0; ini_save(); }
    }
    ImGui::Spacing();
    ImGui::TextDisabled("%s", T("F10: show / hide this menu    F3-F7, F11, F12: toggles", "F10: hiện / ẩn menu    F3-F7, F11, F12: bật / tắt"));
    ImGui::TextDisabled("patches %d  slot %d  settings %d  frames %ld", s.patches_ok, s.slot_ok, s.settings_ok, (long)g_frames);
    ImGui::End();
    if (!open) wbdt_overlay_set_menu_open(0);
}

/* small strip while the menu is closed: active cheats + a one-time hint */
static void draw_hud(const Snapshot &s, float sc) {
    static const char *const en[F_COUNT] = { "God", "Inf.Gold/Items", "Inf.Jump", "Speed x2", "One-hit" };
    static const char *const vi[F_COUNT] = { "Bất tử", "Vàng/đồ vô hạn", "Nhảy vô hạn", "Chạy x2", "Hạ 1 đòn" };
    char line[256]; line[0] = 0;
    int any = 0;
    for (int i = 0; i < F_COUNT; i++) {
        if (!s.toggles[i]) continue;
        size_t n = strlen(line);
        snprintf(line + n, sizeof line - n, "%s%s", any ? "  |  " : "", T(en[i], vi[i]));
        any = 1;
    }
    char hint[160]; hint[0] = 0;
    DWORD since = GetTickCount() - g_first_frame_tick;
    if (since > 2000 && since < 17000)
        snprintf(hint, sizeof hint, "Dragon's Trap Trainer v%s - %s", WBDT_VERSION, T("press F10 for the menu", "nhấn F10 để mở menu"));
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    float x = 12.0f * sc, y = 8.0f * sc;
    if (g_hud && any) {
        char full[300]; snprintf(full, sizeof full, "TRAINER: %s", line);
        ImVec2 sz = ImGui::CalcTextSize(full);
        dl->AddRectFilled(ImVec2(x - 6 * sc, y - 3 * sc), ImVec2(x + sz.x + 6 * sc, y + sz.y + 3 * sc), IM_COL32(0, 0, 0, 150), 4.0f * sc);
        dl->AddText(ImVec2(x, y), IM_COL32(255, 205, 80, 255), full);
        y += sz.y + 10.0f * sc;
    }
    if (hint[0]) {
        ImVec2 sz = ImGui::CalcTextSize(hint);
        dl->AddRectFilled(ImVec2(x - 6 * sc, y - 3 * sc), ImVec2(x + sz.x + 6 * sc, y + sz.y + 3 * sc), IM_COL32(0, 0, 0, 150), 4.0f * sc);
        dl->AddText(ImVec2(x, y), IM_COL32(235, 235, 235, 255), hint);
    }
    (void)s;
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
                      IM_COL32(20, 14, 6, (int)(215 * alpha)), 8.0f * sc);
    dl->AddRect(ImVec2(p.x - 14 * sc, p.y - 7 * sc), ImVec2(p.x + sz.x + 14 * sc, p.y + sz.y + 7 * sc),
                IM_COL32(240, 180, 50, (int)(200 * alpha)), 8.0f * sc);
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
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    g_font_ok = load_fonts(io);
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
    if (desc.SampleDesc.Count > 1) return;

    CsGuard lock;
    ID3D11Device *dev = NULL;
    if (FAILED(sc->GetDevice(kIID_ID3D11Device, (void **)&dev)) || !dev) {
        wbdt_log("overlay: swap chain has no D3D11 device - overlay disabled");
        InterlockedExchange(&g_failed, 1);
        return;
    }
    ID3D11DeviceContext *ctx = NULL;
    dev->GetImmediateContext(&ctx);
    if (!ctx) { dev->Release(); return; }

    if (g_ready && (dev != g_dev || desc.OutputWindow != g_hwnd)) {
        wbdt_log("overlay: device/window changed - re-initialising");
        shutdown_imgui();
    }
    if (!g_ready) {
        if (!init_imgui(sc, dev, ctx, desc.OutputWindow)) {
            wbdt_log("overlay: ImGui init failed - overlay disabled");
            InterlockedExchange(&g_failed, 1);
            ctx->Release(); dev->Release();
            return;
        }
        g_first_frame_tick = GetTickCount();
        wbdt_log("overlay: ImGui initialised (%ux%u, format %d, hwnd %p)", desc.BufferDesc.Width,
                 desc.BufferDesc.Height, (int)desc.BufferDesc.Format, (void *)desc.OutputWindow);
        char flag[MAX_PATH], e[8];
        snprintf(flag, sizeof flag, "%s\\wbdt_menu_open.flag", wbdt_dir());
        if ((GetEnvironmentVariableA("WBDT_MENU_AUTOOPEN", e, sizeof e) && e[0] == '1') || file_exists(flag))
            wbdt_overlay_set_menu_open(1);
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

    Snapshot snap;
    wbdt_get_snapshot(&snap);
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
    wc.lpszClassName = "WbdtTrainerDummyWnd";
    RegisterClassExA(&wc);
    HWND w = CreateWindowExA(0, wc.lpszClassName, "wbdt-dummy", WS_OVERLAPPED, 0, 0, 64, 64, NULL, NULL, wc.hInstance, NULL);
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
        wbdt_log("overlay: dummy swap chain failed (hr=0x%08lX)", (unsigned long)hr);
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
    if (!GetModuleHandleW(L"d3d11.dll")) { wbdt_log("overlay: d3d11.dll never loaded - overlay disabled"); return 0; }
    Sleep(1500);

    void *present = find_present_address();
    if (!present) { wbdt_log("overlay: could not locate IDXGISwapChain::Present"); return 0; }
    if (MH_Initialize() != MH_OK && MH_Initialize() != MH_ERROR_ALREADY_INITIALIZED) { wbdt_log("overlay: MH_Initialize failed"); return 0; }
    if (MH_CreateHook(present, (void *)hk_present, (void **)&o_present) != MH_OK || MH_EnableHook(present) != MH_OK) {
        wbdt_log("overlay: Present hook failed");
        return 0;
    }
    wbdt_log("overlay: Present hooked at %p", present);
    for (int i = 0; i < 120 && g_frames == 0 && !g_failed; i++) Sleep(500);
    if (g_frames == 0 && !g_failed) wbdt_log("overlay: no frame after 60 s (game not rendering with D3D11?)");
    return 0;
}

extern "C" void wbdt_overlay_start(void) {
    InitializeCriticalSection(&g_toast_cs);
    InitializeCriticalSection(&g_imgui_cs);
    snprintf(g_ini, sizeof g_ini, "%s\\wbdt_trainer.ini", wbdt_dir());
    snprintf(g_imgui_ini, sizeof g_imgui_ini, "%s\\wbdt_trainer_ui.ini", wbdt_dir());
    ini_load();
    CreateThread(NULL, 0, overlay_thread, NULL, 0, NULL);
}
