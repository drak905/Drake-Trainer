#include "fr_game.h"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_win32.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace fr {

namespace {

bool g_imguiReady = false;
HWND g_hwnd = nullptr;
WNDPROC g_origWndProc = nullptr;
ULONGLONG g_lastSelftestPollMs = 0;
std::string g_pendingShotPath;
int g_uclickStage = 0;
int g_uclickX = 0;
int g_uclickY = 0;
ULONGLONG g_uclickNextMs = 0;
UINT g_ukeyVk = 0;
ULONGLONG g_ukeyUpMs = 0;

struct UiStrings {
    const char* title;
    const char* toggleHint;
    const char* gameLabel;
    const char* sceneLabel;
    const char* stateLabel;
    const char* states[4];
    const char* playIdle;
    const char* playRun;
    const char* f1God;
    const char* f2UnlockAll;
    const char* f3UnlockPanels;
    const char* f4FreeEdit;
    const char* f5Speed;
    const char* f6Esp;
    const char* f7Solve;
    const char* f8Prev;
    const char* f9Next;
    const char* f10FastForward;
    const char* switchGame;
    const char* langBtn;
    const char* footer;
    const char* tagLocked;
    const char* tagFixed;
    const char* tagRunLock;
    const char* tagFree;
};

constexpr UiStrings kStringsEn = {
    "FRAMED TRAINER v1.0",
    "[F11/Ins] Hide  |  [F12] VI",
    "Title",
    "Scene",
    "Mode",
    {"Title Menu", "Gameplay", "Chapter Select", "Credits"},
    "Editing Panels",
    "Playing Panel",
    "[F1] God Mode (No Fail)",
    "[F2] Unlock All Chapters",
    "[F3] Unlock All Panels",
    "[F4] Free Edit Anytime",
    "[F5] Speed Multiplier",
    "[F6] Panel ID & Lock ESP",
    "[F7] Instant Win Level",
    "[F8] Prev Level",
    "[F9] Next Level",
    "[F10] Native Fast-Forward",
    "Return to Title",
    "[F12] Language: English",
    "Single-player offline trainer | Hotkeys F1-F12",
    "LOCK",
    "PINNED",
    "PLAYLOCK",
    "FREE"
};

constexpr UiStrings kStringsVi = {
    "FRAMED TRAINER v1.0",
    "[F11/Ins] Ẩn  |  [F12] EN",
    "Phần",
    "Cảnh",
    "Trạng thái",
    {"Màn hình chính", "Đang chơi", "Chọn chương", "Danh sách tác giả"},
    "Đang xếp khung",
    "Đang chạy khung",
    "[F1] Bất tử (Không thua)",
    "[F2] Mở khóa tất cả chương",
    "[F3] Mở khóa mọi khung",
    "[F4] Kéo thả khung mọi lúc",
    "[F5] Tốc độ phát",
    "[F6] Hiện ID & trạng thái khung",
    "[F7] Thắng màn ngay",
    "[F8] Màn trước",
    "[F9] Màn tiếp",
    "[F10] Tua nhanh mặc định",
    "Về Màn hình chính",
    "[F12] Ngôn ngữ: Tiếng Việt",
    "Công cụ offline | Phím tắt F1-F12",
    "KHÓA",
    "CỐ ĐỊNH",
    "ĐANG CHẠY",
    "TỰ DO"
};

int MapVirtualKeyToFKey(WPARAM wParam) {
    if (wParam >= VK_F1 && wParam <= VK_F12) {
        return static_cast<int>(wParam - VK_F1) + 1;
    }
    if (wParam == VK_INSERT) {
        return 11;
    }
    return 0;
}

bool ShouldBlockMouseForImGui(UINT msg) {
    if (!g_imguiReady || !g_state.showMenu.load()) return false;
    ImGuiIO& io = ImGui::GetIO();
    if (!io.WantCaptureMouse) return false;
    switch (msg) {
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        case WM_MBUTTONDOWN:
        case WM_MBUTTONUP:
        case WM_MOUSEWHEEL:
        case WM_MOUSEHWHEEL:
            return true;
        default:
            return false;
    }
}

LRESULT CALLBACK Hook_WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (g_imguiReady) {
        ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam);
    }

    if ((msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) && ((lParam & (1L << 30)) == 0)) {
        int fk = MapVirtualKeyToFKey(wParam);
        if (fk > 0) {
            HandleHotkeyAction(fk);
            if (msg == WM_SYSKEYDOWN && wParam == VK_F10) {
                return 0;
            }
        }
    }
    if (msg == WM_SYSKEYUP && wParam == VK_F10) {
        return 0;
    }

    if (ShouldBlockMouseForImGui(msg)) {
        return 0;
    }

    if (g_origWndProc) {
        return CallWindowProcW(g_origWndProc, hWnd, msg, wParam, lParam);
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

void ApplyNoirCrimsonStyle() {
    ImGuiStyle& st = ImGui::GetStyle();
    st.WindowRounding = 6.0f;
    st.FrameRounding = 4.0f;
    st.GrabRounding = 4.0f;
    st.WindowPadding = ImVec2(10.0f, 8.0f);
    st.FramePadding = ImVec2(8.0f, 4.0f);
    st.ItemSpacing = ImVec2(8.0f, 5.0f);
    st.WindowBorderSize = 1.0f;

    ImVec4* c = st.Colors;
    c[ImGuiCol_WindowBg]         = ImVec4(0.06f, 0.06f, 0.08f, 0.90f);
    c[ImGuiCol_Border]           = ImVec4(0.75f, 0.16f, 0.22f, 0.70f);
    c[ImGuiCol_TitleBg]          = ImVec4(0.10f, 0.04f, 0.06f, 0.95f);
    c[ImGuiCol_TitleBgActive]    = ImVec4(0.55f, 0.10f, 0.15f, 0.95f);
    c[ImGuiCol_FrameBg]          = ImVec4(0.14f, 0.14f, 0.18f, 0.85f);
    c[ImGuiCol_FrameBgHovered]   = ImVec4(0.24f, 0.16f, 0.19f, 0.95f);
    c[ImGuiCol_FrameBgActive]    = ImVec4(0.35f, 0.14f, 0.18f, 1.00f);
    c[ImGuiCol_CheckMark]        = ImVec4(0.95f, 0.26f, 0.30f, 1.00f);
    c[ImGuiCol_Button]           = ImVec4(0.22f, 0.12f, 0.15f, 0.90f);
    c[ImGuiCol_ButtonHovered]    = ImVec4(0.60f, 0.16f, 0.20f, 0.95f);
    c[ImGuiCol_ButtonActive]     = ImVec4(0.78f, 0.20f, 0.25f, 1.00f);
    c[ImGuiCol_Separator]        = ImVec4(0.45f, 0.15f, 0.20f, 0.65f);
    c[ImGuiCol_Text]             = ImVec4(0.95f, 0.95f, 0.96f, 1.00f);
    c[ImGuiCol_TextDisabled]     = ImVec4(0.65f, 0.65f, 0.70f, 1.00f);
}

void WriteSelftestState(const TelemetrySnapshot& snap) {
    char logEnv[MAX_PATH] = {};
    DWORD n = GetEnvironmentVariableA("FRAMED_SELFTEST_LOG", logEnv, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return;

    FILE* f = nullptr;
    errno_t err = fopen_s(&f, logEnv, "w");
    if (err != 0 || !f) {
        LogLine("WriteSelftestState fopen_s(%s) failed err=%d", logEnv, static_cast<int>(err));
        return;
    }
    std::fprintf(f,
        "{"
        "\"hooksReady\":%s,\"binaryMatched\":%s,"
        "\"gmValid\":%s,\"plValid\":%s,"
        "\"activeGame\":%d,\"sceneId\":%d,\"sceneIdx\":%d,\"sceneTotal\":%d,"
        "\"gameState\":%d,\"playIndex\":%d,\"didFail\":%s,\"fastForward\":%s,"
        "\"highestUnlocked\":%d,\"gameCompleted\":%s,\"panelCount\":%zu,"
        "\"virtW\":%d,\"virtH\":%d,"
        "\"godMode\":%s,\"unlockAll\":%s,\"unlockPanels\":%s,\"freeEdit\":%s,"
        "\"speed\":%.2f,\"showEsp\":%s,\"showMenu\":%s,\"menuLangVi\":%s,\"panels\":[",
        snap.hooksReady ? "true" : "false",
        snap.binaryMatched ? "true" : "false",
        snap.gmValid ? "true" : "false",
        snap.plValid ? "true" : "false",
        snap.activeGame, snap.sceneId, snap.sceneIdx, snap.sceneTotal,
        snap.gameState, snap.playIndex,
        snap.didFail ? "true" : "false",
        snap.fastForward ? "true" : "false",
        snap.highestUnlocked,
        snap.gameCompleted ? "true" : "false",
        snap.panels.size(),
        snap.virtW, snap.virtH,
        g_state.godMode.load() ? "true" : "false",
        g_state.unlockAll.load() ? "true" : "false",
        g_state.unlockPanels.load() ? "true" : "false",
        g_state.freeEdit.load() ? "true" : "false",
        g_state.CurrentSpeed(),
        g_state.showEsp.load() ? "true" : "false",
        g_state.showMenu.load() ? "true" : "false",
        g_state.menuLangVi.load() ? "true" : "false");
    for (size_t i = 0; i < snap.panels.size(); ++i) {
        const PanelInfo& p = snap.panels[i];
        std::fprintf(f, "%s{\"id\":%d,\"x\":%.1f,\"y\":%.1f,\"w\":%.1f,\"h\":%.1f,\"lock\":%d,\"fix\":%d,\"rl\":%d,\"ia\":%d}",
                     i ? "," : "", p.id, p.x, p.y, p.w, p.h,
                     p.staticLocked ? 1 : 0, p.staticFixed ? 1 : 0,
                     static_cast<int>(p.runtimeLocked), static_cast<int>(p.interactable));
    }
    std::fprintf(f, "]}\n");
    std::fclose(f);
}

void PollSelftestCommand(const TelemetrySnapshot& snap) {
    ULONGLONG now = GetTickCount64();
    if (now - g_lastSelftestPollMs < 100) return;
    g_lastSelftestPollMs = now;

    WriteSelftestState(snap);

    char cmdPath[MAX_PATH] = {};
    DWORD n = GetEnvironmentVariableA("FRAMED_SELFTEST_CMD", cmdPath, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return;

    FILE* f = nullptr;
    if (fopen_s(&f, cmdPath, "r") != 0 || !f) return;
    char buf[256] = {};
    if (std::fgets(buf, sizeof(buf), f)) {
        std::fclose(f);
        DeleteFileA(cmdPath);

        std::string cmd(buf);
        while (!cmd.empty() && (cmd.back() == '\n' || cmd.back() == '\r' || cmd.back() == ' ')) {
            cmd.pop_back();
        }
        if (cmd.rfind("hotkey:", 0) == 0) {
            int fk = std::atoi(cmd.c_str() + 7);
            if (fk >= 1 && fk <= 12) HandleHotkeyAction(fk);
        } else if (cmd == "menu:on") {
            g_state.showMenu.store(true);
            SaveConfigIni();
        } else if (cmd == "menu:off") {
            g_state.showMenu.store(false);
            SaveConfigIni();
        } else if (cmd == "return_title") {
            g_state.queuedReturnTitle.store(1);
        } else if (cmd.rfind("shot:", 0) == 0) {
            g_pendingShotPath = cmd.substr(5);
        } else if (cmd.rfind("key:", 0) == 0) {
            int vk = std::atoi(cmd.c_str() + 4);
            if (vk > 0 && g_hwnd) {
                UINT scan = MapVirtualKeyW(static_cast<UINT>(vk), 0);
                LPARAM lpDown = static_cast<LPARAM>(1 | (scan << 16));
                PostMessageW(g_hwnd, WM_KEYDOWN, static_cast<WPARAM>(vk), lpDown);
                g_ukeyVk = static_cast<UINT>(vk);
                g_ukeyUpMs = GetTickCount64() + 120;
            }
        } else if (cmd.rfind("uclick:", 0) == 0) {
            int cx = 0, cy = 0;
            if (std::sscanf(cmd.c_str() + 7, "%d,%d", &cx, &cy) == 2) {
                g_uclickX = cx;
                g_uclickY = cy;
                g_uclickStage = 1;
                g_uclickNextMs = GetTickCount64();
            }
        } else if (cmd.rfind("move:", 0) == 0) {
            int cx = 0, cy = 0;
            if (std::sscanf(cmd.c_str() + 5, "%d,%d", &cx, &cy) == 2 && g_hwnd) {
                PostMessageW(g_hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(cx, cy));
            }
        } else if (cmd.rfind("down:", 0) == 0) {
            int cx = 0, cy = 0;
            if (std::sscanf(cmd.c_str() + 5, "%d,%d", &cx, &cy) == 2 && g_hwnd) {
                PostMessageW(g_hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(cx, cy));
            }
        } else if (cmd.rfind("up:", 0) == 0) {
            int cx = 0, cy = 0;
            if (std::sscanf(cmd.c_str() + 3, "%d,%d", &cx, &cy) == 2 && g_hwnd) {
                PostMessageW(g_hwnd, WM_LBUTTONUP, 0, MAKELPARAM(cx, cy));
            }
        } else if (cmd.rfind("click:", 0) == 0) {
            int cx = 0, cy = 0;
            if (std::sscanf(cmd.c_str() + 6, "%d,%d", &cx, &cy) == 2 && g_hwnd) {
                LPARAM lp = MAKELPARAM(cx, cy);
                PostMessageW(g_hwnd, WM_MOUSEMOVE, 0, lp);
                PostMessageW(g_hwnd, WM_LBUTTONDOWN, MK_LBUTTON, lp);
                PostMessageW(g_hwnd, WM_LBUTTONUP, 0, lp);
            }
        } else if (cmd.rfind("drag:", 0) == 0) {
            int x1 = 0, y1 = 0, x2 = 0, y2 = 0;
            if (std::sscanf(cmd.c_str() + 5, "%d,%d,%d,%d", &x1, &y1, &x2, &y2) == 4 && g_hwnd) {
                PostMessageW(g_hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(x1, y1));
                PostMessageW(g_hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x1, y1));
                PostMessageW(g_hwnd, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM((x1 + x2) / 2, (y1 + y2) / 2));
                PostMessageW(g_hwnd, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(x2, y2));
                PostMessageW(g_hwnd, WM_LBUTTONUP, 0, MAKELPARAM(x2, y2));
            }
        }
        TelemetrySnapshot fresh;
        CopyTelemetry(fresh);
        WriteSelftestState(fresh);
    } else {
        std::fclose(f);
    }
}

void InitImGuiFromCurrentContext() {
    if (g_imguiReady) return;
    HDC hdc = wglGetCurrentDC();
    if (!hdc) {
        static bool s_loggedNoDc = false;
        if (!s_loggedNoDc) { s_loggedNoDc = true; TraceLine("Overlay: wglGetCurrentDC() is NULL"); }
        return;
    }
    HWND hwnd = WindowFromDC(hdc);
    if (!hwnd) {
        static bool s_loggedNoHwnd = false;
        if (!s_loggedNoHwnd) { s_loggedNoHwnd = true; TraceLine("Overlay: WindowFromDC() is NULL"); }
        return;
    }
    TraceLine("Overlay: InitImGui hwnd=0x%08X hdc=0x%08X",
              static_cast<unsigned>(reinterpret_cast<uintptr_t>(hwnd)),
              static_cast<unsigned>(reinterpret_cast<uintptr_t>(hdc)));

    g_hwnd = hwnd;
    g_origWndProc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrW(g_hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(Hook_WndProc)));

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;

    ApplyNoirCrimsonStyle();

    // Load Segoe UI (supports full Vietnamese glyphs cleanly on Windows)
    wchar_t winDir[MAX_PATH] = {};
    if (GetWindowsDirectoryW(winDir, MAX_PATH) > 0) {
        std::wstring fontPath = std::wstring(winDir) + L"\\Fonts\\segoeui.ttf";
        char utf8Path[MAX_PATH * 2] = {};
        if (WideCharToMultiByte(CP_UTF8, 0, fontPath.c_str(), -1, utf8Path, sizeof(utf8Path), nullptr, nullptr) > 0 &&
            GetFileAttributesW(fontPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
            io.Fonts->AddFontFromFileTTF(utf8Path, 16.5f, nullptr, io.Fonts->GetGlyphRangesVietnamese());
        }
    }

    ImGui_ImplWin32_InitForOpenGL(g_hwnd);
    ImGui_ImplOpenGL3_Init("#version 130");
    g_imguiReady = true;
    TraceLine("Overlay: ImGui ready!");
}

void DrawPanelEsp(const TelemetrySnapshot& snap, const UiStrings& s, float dispW, float dispH) {
    if (!snap.plValid || snap.virtW <= 0 || snap.virtH <= 0) return;

    // Fit 16:9 virtual stage centered inside client window (uniform scale)
    float scaleX = dispW / static_cast<float>(snap.virtW);
    float scaleY = dispH / static_cast<float>(snap.virtH);
    float scale = std::min(scaleX, scaleY);
    float offX = (dispW - static_cast<float>(snap.virtW) * scale) * 0.5f;
    float offY = (dispH - static_cast<float>(snap.virtH) * scale) * 0.5f;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();

    char hud[160] = {};
    std::snprintf(hud, sizeof(hud), "FRAMED %d | ID %d (#%d/%d) | PlayIdx: %d | Speed: %.1fx",
                  snap.activeGame + 1, snap.sceneId,
                  std::max(0, snap.sceneIdx), snap.sceneTotal,
                  snap.playIndex, g_state.CurrentSpeed());
    ImVec2 ts = ImGui::CalcTextSize(hud);
    float hy = std::max(12.0f, dispH - ts.y - 22.0f);
    dl->AddRectFilled(ImVec2(12.0f, hy - 3.0f), ImVec2(24.0f + ts.x, hy + ts.y + 3.0f), IM_COL32(14, 14, 18, 215), 4.0f);
    dl->AddRect(ImVec2(12.0f, hy - 3.0f), ImVec2(24.0f + ts.x, hy + ts.y + 3.0f), IM_COL32(215, 50, 62, 230), 4.0f, 0, 1.5f);
    dl->AddText(ImVec2(18.0f, hy), IM_COL32(245, 245, 250, 255), hud);

    for (const PanelInfo& p : snap.panels) {
        if (p.w <= 1.0f || p.h <= 1.0f) continue;

        // Panel x, y are top-left corners in virtual 1280x720 space
        float sx1 = offX + p.x * scale;
        float sy1 = offY + p.y * scale;
        float sx2 = offX + (p.x + p.w) * scale;
        float sy2 = offY + (p.y + p.h) * scale;

        const char* tag = s.tagFree;
        ImU32 col = IM_COL32(80, 220, 130, 235);
        if (g_state.unlockPanels.load() && (p.staticLocked || p.staticFixed)) {
            tag = s.tagFree;
            col = IM_COL32(70, 230, 210, 240);
        } else if (p.staticLocked) {
            tag = s.tagLocked;
            col = IM_COL32(245, 165, 45, 235);
        } else if (p.staticFixed) {
            tag = s.tagFixed;
            col = IM_COL32(235, 80, 95, 235);
        } else if (p.runtimeLocked && !g_state.freeEdit.load()) {
            tag = s.tagRunLock;
            col = IM_COL32(110, 185, 255, 235);
        }

        dl->AddRect(ImVec2(sx1, sy1), ImVec2(sx2, sy2), col, 2.0f, 0, 2.0f);

        char label[64] = {};
        std::snprintf(label, sizeof(label), "#%d [%s]", p.id, tag);
        ImVec2 lsz = ImGui::CalcTextSize(label);
        dl->AddRectFilled(ImVec2(sx1, sy1), ImVec2(sx1 + lsz.x + 8.0f, sy1 + lsz.y + 4.0f),
                          IM_COL32(10, 10, 14, 215), 2.0f);
        dl->AddText(ImVec2(sx1 + 4.0f, sy1 + 2.0f), col, label);
    }
}

void DrawTrainerWindow(const TelemetrySnapshot& snap, float dispW) {
    const bool vi = g_state.menuLangVi.load();
    const UiStrings& s = vi ? kStringsVi : kStringsEn;

    ImGui::SetNextWindowPos(ImVec2(std::max(10.0f, dispW - 355.0f), 14.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(342.0f, 0.0f), ImGuiCond_FirstUseEver);

    ImGuiWindowFlags flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse;
    if (!ImGui::Begin(s.title, nullptr, flags)) {
        ImGui::End();
        return;
    }

    ImGui::TextDisabled("%s", s.toggleHint);
    ImGui::Separator();

    const char* stateText = "Menu";
    if (snap.gameState == 1) stateText = vi ? "Màn hình chọn phần" : "Collection Launcher";
    else if (snap.gameState == 3) stateText = s.states[0];
    else if (snap.gameState == 4) stateText = s.states[1];
    else if (snap.gameState == 5) stateText = s.states[2];
    else if (snap.gameState == 8) stateText = s.states[3];

    ImGui::Text("%s: FRAMED %d  |  %s: #%d/%d (ID %d)",
                s.gameLabel, snap.activeGame + 1,
                s.sceneLabel, std::max(0, snap.sceneIdx), snap.sceneTotal, snap.sceneId);
    ImGui::Text("%s: %s", s.stateLabel, stateText);
    if (snap.plValid) {
        if (snap.playIndex >= 0) {
            ImGui::TextColored(ImVec4(0.95f, 0.35f, 0.40f, 1.0f), "%s #%d", s.playRun, snap.playIndex + 1);
        } else {
            ImGui::TextColored(ImVec4(0.45f, 0.90f, 0.60f, 1.0f), "%s", s.playIdle);
        }
    }
    ImGui::Separator();

    bool god = g_state.godMode.load();
    if (ImGui::Checkbox(s.f1God, &god)) HandleHotkeyAction(1);

    bool unlAll = g_state.unlockAll.load();
    if (ImGui::Checkbox(s.f2UnlockAll, &unlAll)) HandleHotkeyAction(2);

    bool unlPan = g_state.unlockPanels.load();
    if (ImGui::Checkbox(s.f3UnlockPanels, &unlPan)) HandleHotkeyAction(3);

    bool freeEd = g_state.freeEdit.load();
    if (ImGui::Checkbox(s.f4FreeEdit, &freeEd)) HandleHotkeyAction(4);

    char spLabel[64] = {};
    std::snprintf(spLabel, sizeof(spLabel), "%s: %.1fx", s.f5Speed, g_state.CurrentSpeed());
    if (ImGui::Button(spLabel, ImVec2(-1.0f, 0.0f))) HandleHotkeyAction(5);

    bool esp = g_state.showEsp.load();
    if (ImGui::Checkbox(s.f6Esp, &esp)) HandleHotkeyAction(6);

    ImGui::Separator();
    if (ImGui::Button(s.f7Solve, ImVec2(-1.0f, 0.0f))) HandleHotkeyAction(7);

    float halfW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    if (ImGui::Button(s.f8Prev, ImVec2(halfW, 0.0f))) HandleHotkeyAction(8);
    ImGui::SameLine();
    if (ImGui::Button(s.f9Next, ImVec2(halfW, 0.0f))) HandleHotkeyAction(9);

    bool ff = snap.fastForward;
    if (ImGui::Checkbox(s.f10FastForward, &ff)) HandleHotkeyAction(10);

    if (ImGui::Button(s.switchGame, ImVec2(halfW, 0.0f))) g_state.queuedReturnTitle.store(1);
    ImGui::SameLine();
    if (ImGui::Button(s.langBtn, ImVec2(halfW, 0.0f))) HandleHotkeyAction(12);

    ImGui::Separator();
    ImGui::TextDisabled("%s", s.footer);
    ImGui::End();
}

} // namespace

void OverlayOnSwapWindow(void* /*sdlWindow*/) {
    if (!g_state.running.load()) return;
    InitImGuiFromCurrentContext();
    if (!g_imguiReady) return;

    TelemetrySnapshot snap;
    CopyTelemetry(snap);
    PollSelftestCommand(snap);

    // Release held test key cleanly after ~120ms so SDL_GetKeyboardState latches it
    if (g_ukeyVk != 0 && g_hwnd && GetTickCount64() >= g_ukeyUpMs) {
        UINT scan = MapVirtualKeyW(g_ukeyVk, 0);
        LPARAM lpUp = static_cast<LPARAM>(1 | (scan << 16) | (1u << 30) | (1u << 31));
        PostMessageW(g_hwnd, WM_KEYUP, static_cast<WPARAM>(g_ukeyVk), lpUp);
        g_ukeyVk = 0;
    }

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    ImGuiIO& io = ImGui::GetIO();
    const bool vi = g_state.menuLangVi.load();
    const UiStrings& s = vi ? kStringsVi : kStringsEn;

    if (g_state.showEsp.load()) {
        DrawPanelEsp(snap, s, io.DisplaySize.x, io.DisplaySize.y);
    }
    if (g_state.showMenu.load()) {
        DrawTrainerWindow(snap, io.DisplaySize.x);
    }

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    if (!g_pendingShotPath.empty()) {
        std::string shotPath = std::move(g_pendingShotPath);
        g_pendingShotPath.clear();
        HMODULE hGl = GetModuleHandleA("opengl32.dll");
        if (hGl) {
            using PFN_glGetInt = void(WINAPI*)(unsigned int, int*);
            using PFN_glPixelStore = void(WINAPI*)(unsigned int, int);
            using PFN_glReadPixels = void(WINAPI*)(int, int, int, int, unsigned int, unsigned int, void*);
            auto pGetInt = reinterpret_cast<PFN_glGetInt>(GetProcAddress(hGl, "glGetIntegerv"));
            auto pPack = reinterpret_cast<PFN_glPixelStore>(GetProcAddress(hGl, "glPixelStorei"));
            auto pRead = reinterpret_cast<PFN_glReadPixels>(GetProcAddress(hGl, "glReadPixels"));
            if (pGetInt && pPack && pRead) {
                int vp[4] = {};
                pGetInt(0x0BA2u, vp); // GL_VIEWPORT
                int w = vp[2], h = vp[3];
                if (w > 0 && h > 0 && w <= 8192 && h <= 8192) {
                    std::vector<uint8_t> rgba(static_cast<size_t>(w) * static_cast<size_t>(h) * 4u);
                    pPack(0x0D05u, 1); // GL_PACK_ALIGNMENT
                    pRead(vp[0], vp[1], w, h, 0x1908u, 0x1401u, rgba.data()); // GL_RGBA, GL_UNSIGNED_BYTE
                    FILE* sf = nullptr;
                    if (fopen_s(&sf, shotPath.c_str(), "wb") == 0 && sf) {
                        uint32_t hdr[2] = {static_cast<uint32_t>(w), static_cast<uint32_t>(h)};
                        std::fwrite(hdr, sizeof(uint32_t), 2, sf);
                        std::fwrite(rgba.data(), 1, rgba.size(), sf);
                        std::fclose(sf);
                    }
                }
            }
        }
    }
    static bool s_firstRendered = false;
    if (!s_firstRendered) {
        s_firstRendered = true;
        TraceLine("Overlay: First SwapWindow frame rendered.");
    }
}

void OverlayOnPollEvent(void* sdlEvent, int pollResult) {
    if (pollResult <= 0 || !sdlEvent || !g_imguiReady || !g_state.showMenu.load()) return;

    // Consume SDL mouse clicks so dragging/clicking the trainer UI doesn't drag underlying panels
    uint32_t evType = 0;
    std::memcpy(&evType, sdlEvent, sizeof(evType));
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse && (evType == 0x401u || evType == 0x402u || evType == 0x403u)) {
        uint32_t zero = 0;
        std::memcpy(sdlEvent, &zero, sizeof(zero));
    }
}

bool OverlayPopInjectedSdlEvent(void* outSdlEvent) {
    if (g_uclickStage <= 0 || !outSdlEvent) return false;
    ULONGLONG now = GetTickCount64();
    if (now < g_uclickNextMs) return false;

    uint8_t ev[56] = {};
    uint32_t ts = static_cast<uint32_t>(now);
    uint32_t winId = 1;
    std::memcpy(ev + 4, &ts, 4);
    std::memcpy(ev + 8, &winId, 4);

    int32_t x = static_cast<int32_t>(g_uclickX);
    int32_t y = static_cast<int32_t>(g_uclickY);
    std::memcpy(ev + 0x14, &x, 4);
    std::memcpy(ev + 0x18, &y, 4);

    if (g_uclickStage == 1) {
        uint32_t type = 0x400u; // SDL_MOUSEMOTION
        std::memcpy(ev + 0x00, &type, 4);
        g_uclickStage = 2;
        g_uclickNextMs = now + 70;
    } else if (g_uclickStage == 2) {
        uint32_t type = 0x401u; // SDL_MOUSEBUTTONDOWN
        ev[0x10] = 1; // SDL_BUTTON_LEFT
        ev[0x11] = 1; // SDL_PRESSED
        ev[0x12] = 1; // clicks
        std::memcpy(ev + 0x00, &type, 4);
        g_uclickStage = 3;
        g_uclickNextMs = now + 70;
    } else {
        uint32_t type = 0x402u; // SDL_MOUSEBUTTONUP
        ev[0x10] = 1; // SDL_BUTTON_LEFT
        ev[0x11] = 0; // SDL_RELEASED
        ev[0x12] = 1; // clicks
        std::memcpy(ev + 0x00, &type, 4);
        g_uclickStage = 0;
    }
    std::memcpy(outSdlEvent, ev, sizeof(ev));
    return true;
}

void OverlayShutdown() {
    if (g_origWndProc && g_hwnd) {
        SetWindowLongPtrW(g_hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_origWndProc));
        g_origWndProc = nullptr;
    }
    if (g_imguiReady) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        g_imguiReady = false;
    }
}

} // namespace fr
