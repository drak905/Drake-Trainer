/*
 *  Down in Bermuda trainer - macOS in-game overlay (Dear ImGui on Unity's Metal frame)
 *
 *  Unity on macOS renders via Metal: each frame encodes into a CAMetalDrawable's
 *  texture, calls -[MTLCommandBuffer presentDrawable:], and calls -[MTLCommandBuffer commit].
 *  We swizzle those methods on the concrete MTLCommandBuffer runtime class(es) to inject
 *  a lightweight MTLLoadActionLoad render pass drawing Dear ImGui directly onto the drawable
 *  right before commit, and swizzle -[NSApplication sendEvent:] on the main thread for
 *  hotkeys and menu mouse/keyboard isolation.
 */
#import <Cocoa/Cocoa.h>
#import <CoreGraphics/CoreGraphics.h>
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#import <objc/runtime.h>

#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "imgui.h"
#include "imgui_impl_metal.h"
#include "bm_trainer.h"

/* ------------------------------------------------------------------ state */
static int32_t g_frames;
static int32_t g_menu_open;
static int32_t g_menu_toggle_req;
static int32_t g_failed;

static bool       g_ready;
static id<MTLDevice> g_dev;
static bool       g_font_vi_ok;
static ImGuiStyle g_base_style;
static float      g_applied_scale = -1.0f;
static float      g_font_div = 2.0f;
static uint64_t   g_first_frame_ms;
static uint64_t   g_last_frame_ms;

/* persisted settings (bermuda_trainer.ini) */
static char  g_ini[PATH_MAX];
static char  g_imgui_ini[PATH_MAX];
static int   g_lang;                            /* 0 = English, 1 = Vietnamese */
static float g_user_scale = 1.0f;
static int   g_hud = 1;

/* Thread safety:
 *  - g_imgui_mtx protects ImGui context, INI settings, and renderer lifecycle.
 *  - g_toast_mtx protects toast buffers (lock order: g_imgui_mtx -> g_toast_mtx, never reverse).
 *  - g_view_mtx protects main-thread cached window/view metrics read by Metal render thread. */
static pthread_mutex_t g_imgui_mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_toast_mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_view_mtx  = PTHREAD_MUTEX_INITIALIZER;

struct MtxGuard {
    pthread_mutex_t *m;
    explicit MtxGuard(pthread_mutex_t *mtx) : m(mtx) { pthread_mutex_lock(m); }
    ~MtxGuard() { pthread_mutex_unlock(m); }
};

static char     g_toast_en[160], g_toast_vi[160];
static uint64_t g_toast_ms;

static float g_view_w = 0.0f, g_view_h = 0.0f, g_view_scale = 1.0f;
static __weak NSWindow *g_game_win = nil;

/* ------------------------------------------------------------------ time / file / INI helpers */
static uint64_t now_ms(void) {
    return clock_gettime_nsec_np(CLOCK_UPTIME_RAW) / 1000000ULL;
}

static bool file_exists(const char *p) {
    struct stat st;
    return p && stat(p, &st) == 0 && S_ISREG(st.st_mode);
}

static const char *T(const char *en, const char *vi) {
    return (g_lang == 1 && g_font_vi_ok) ? vi : en;
}

static void ini_load(void) {
    FILE *f = fopen(g_ini, "r");
    if (!f) return;
    char line[256];
    int in_ui = 1;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = '\0';
        char *s = line;
        while (*s == ' ' || *s == '\t') s++;
        if (!*s || *s == ';' || *s == '#') continue;
        if (*s == '[') {
            in_ui = (strncmp(s, "[ui]", 4) == 0);
            continue;
        }
        if (!in_ui) continue;
        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq++ = '\0';
        char *kend = eq - 1;
        while (kend > s && (kend[-1] == ' ' || kend[-1] == '\t')) *--kend = '\0';
        while (*eq == ' ' || *eq == '\t') eq++;
        if (strcmp(s, "language_vi") == 0) g_lang = atoi(eq) ? 1 : 0;
        else if (strcmp(s, "scale_percent") == 0) g_user_scale = (float)atoi(eq) / 100.0f;
        else if (strcmp(s, "hud") == 0) g_hud = atoi(eq) ? 1 : 0;
    }
    fclose(f);
    if (g_user_scale < 0.5f) g_user_scale = 0.5f;
    if (g_user_scale > 2.5f) g_user_scale = 2.5f;
}

static void ini_save_locked(void) {
    FILE *f = fopen(g_ini, "w");
    if (!f) return;
    fprintf(f, "[ui]\nlanguage_vi=%d\nscale_percent=%d\nhud=%d\n",
            g_lang ? 1 : 0, (int)(g_user_scale * 100.0f + 0.5f), g_hud ? 1 : 0);
    fclose(f);
}

extern "C" void bm_overlay_toast(const char *en, const char *vi) {
    if (!en) return;
    MtxGuard lock(&g_toast_mtx);
    snprintf(g_toast_en, sizeof g_toast_en, "%s", en);
    snprintf(g_toast_vi, sizeof g_toast_vi, "%s", vi ? vi : en);
    g_toast_ms = now_ms();
}

extern "C" void bm_overlay_toggle_language(void) {
    {
        MtxGuard lock(&g_imgui_mtx);
        if (!g_font_vi_ok) return;
        g_lang = g_lang ? 0 : 1;
        ini_save_locked();
    }
    bm_overlay_toast("Language: English", "Ngôn ngữ: Tiếng Việt");
}

extern "C" long bm_overlay_frames(void) {
    return (long)__atomic_load_n(&g_frames, __ATOMIC_ACQUIRE);
}

extern "C" int bm_overlay_menu_open(void) {
    return __atomic_load_n(&g_menu_open, __ATOMIC_ACQUIRE) ? 1 : 0;
}

extern "C" void bm_overlay_toggle_menu(void) {
    __atomic_store_n(&g_menu_toggle_req, 1, __ATOMIC_RELEASE);
}

extern "C" void bm_overlay_set_menu_open(int open) {
    __atomic_store_n(&g_menu_open, open ? 1 : 0, __ATOMIC_RELEASE);
}

/* ------------------------------------------------------------------ fonts / style */
static bool load_fonts(ImGuiIO &io) {
    static const char *const paths[] = {
        "/System/Library/Fonts/Supplemental/Tahoma.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/Geneva.ttf",
        "/System/Library/Fonts/SFNS.ttf",
    };
    for (const char *path : paths) {
        if (!file_exists(path)) continue;
        ImFontConfig cfg;
        cfg.OversampleH = 2;
        cfg.OversampleV = 1;
        /* Rasterize at 2x (36px) and scale down by g_font_div=2.0f for crisp Retina text */
        ImFont *f = io.Fonts->AddFontFromFileTTF(path, 18.0f * g_font_div, &cfg, io.Fonts->GetGlyphRangesVietnamese());
        if (f) {
            const char *base = strrchr(path, '/');
            bm_log("overlay: font %s (Vietnamese glyphs)", base ? base + 1 : path);
            return true;
        }
    }
    g_font_div = 1.0f;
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
    c[ImGuiCol_WindowBg]         = ImVec4(0.06f, 0.07f, 0.10f, 0.94f);
    c[ImGuiCol_Border]           = ImVec4(0.28f, 0.74f, 0.82f, 0.45f);
    c[ImGuiCol_TitleBg]          = ImVec4(0.07f, 0.12f, 0.16f, 1.0f);
    c[ImGuiCol_TitleBgActive]    = ImVec4(0.09f, 0.24f, 0.30f, 1.0f);
    c[ImGuiCol_FrameBg]          = ImVec4(0.14f, 0.16f, 0.21f, 1.0f);
    c[ImGuiCol_FrameBgHovered]   = ImVec4(0.20f, 0.30f, 0.36f, 1.0f);
    c[ImGuiCol_FrameBgActive]    = ImVec4(0.24f, 0.38f, 0.45f, 1.0f);
    c[ImGuiCol_CheckMark]        = accent;
    c[ImGuiCol_SliderGrab]       = accent;
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.45f, 0.88f, 0.95f, 1.0f);
    c[ImGuiCol_Button]           = ImVec4(0.13f, 0.34f, 0.41f, 1.0f);
    c[ImGuiCol_ButtonHovered]    = ImVec4(0.19f, 0.50f, 0.60f, 1.0f);
    c[ImGuiCol_ButtonActive]     = ImVec4(0.24f, 0.62f, 0.73f, 1.0f);
    c[ImGuiCol_Header]           = ImVec4(0.13f, 0.28f, 0.34f, 1.0f);
    c[ImGuiCol_HeaderHovered]    = ImVec4(0.19f, 0.42f, 0.50f, 1.0f);
    c[ImGuiCol_HeaderActive]     = ImVec4(0.24f, 0.52f, 0.62f, 1.0f);
    g_base_style = s;
    g_applied_scale = -1.0f;
}

static void apply_scale(float sc) {
    if (fabsf(sc - g_applied_scale) < 0.01f) return;
    ImGui::GetStyle() = g_base_style;
    ImGui::GetStyle().ScaleAllSizes(sc);
    ImGui::GetIO().FontGlobalScale = sc / g_font_div;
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
static const ImU32 KIND_COL[BM_K_COUNT] = {
    IM_COL32(255, 220, 70, 255), IM_COL32(200, 120, 255, 255),
    IM_COL32(90, 235, 120, 255), IM_COL32(90, 220, 255, 255),
    IM_COL32(255, 130, 190, 255)
};

static void draw_menu(const BmSnapshot &s, float sc) {
    ImGui::SetNextWindowPos(ImVec2(40.0f * sc, 60.0f * sc), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(450.0f * sc, 0.0f), ImVec2(720.0f * sc, 1e9f));
    bool open = true;
    char title[96];
    snprintf(title, sizeof title, "Down in Bermuda Trainer  v%s (macOS)###bm_trainer_main", BM_TRAINER_VERSION);
    if (!ImGui::Begin(title, &open, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        if (!open) bm_overlay_set_menu_open(0);
        return;
    }

    if (!s.have_game) {
        ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.30f, 1.0f), "%s",
                           T("Waiting for the game to start...", "Đang chờ game khởi động..."));
    } else {
        ImGui::Text("%s %d/%d   %s %d/%d   %s %d/%d   %s %d/%d",
                    T("Islands", "Đảo"), s.unlocked_worlds, s.total_worlds,
                    T("Keys", "Chìa khóa"), s.keys_have, 7,
                    T("Relics", "Di vật"), s.relics_have, s.relics_total,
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
            if (ImGui::Combo(T("Language  [F11]", "Ngôn ngữ  [F11]"), &lang, "English\0Tiếng Việt\0")) {
                g_lang = lang;
                ini_save_locked();
            }
        }
        float us = g_user_scale;
        ImGui::SetNextItemWidth(170.0f * sc);
        if (ImGui::SliderFloat(T("UI scale", "Cỡ giao diện"), &us, 0.6f, 2.0f, "%.2f")) g_user_scale = us;
        if (ImGui::IsItemDeactivatedAfterEdit()) ini_save_locked();
        bool hud = g_hud != 0;
        if (ImGui::Checkbox(T("Show active features on screen", "Hiện các tính năng đang bật trên màn hình"), &hud)) {
            g_hud = hud ? 1 : 0;
            ini_save_locked();
        }
        action_btn(s, BM_A_DIAG, "Write diagnostics to log", "Ghi chẩn đoán vào log", "F12",
                   "Writes the current game state to bermuda_trainer.log (useful for bug reports).",
                   "Ghi trạng thái game hiện tại vào bermuda_trainer.log (hữu ích khi báo lỗi).");
    }
    ImGui::Spacing();
    ImGui::TextDisabled("%s", T("F9 / Cmd+Shift+M / Insert: show / hide this menu",
                                "F9 / Cmd+Shift+M / Insert: hiện / ẩn menu này"));
    ImGui::TextDisabled("hook %ld/1   ticks %ld   frames %ld", s.hooks_ok, s.ticks, bm_overlay_frames());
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
        float mg = 16.0f * sc;
        bool off = p.x < mg || p.y < mg || p.x > io.DisplaySize.x - mg || p.y > io.DisplaySize.y - mg;
        if (off) {
            p.x = p.x < mg ? mg : (p.x > io.DisplaySize.x - mg ? io.DisplaySize.x - mg : p.x);
            p.y = p.y < mg ? mg : (p.y > io.DisplaySize.y - mg ? io.DisplaySize.y - mg : p.y);
            r *= 0.9f;
        }
        {
            static int logged;
            if (logged < 14) {
                logged++;
                bm_log("overlay: marker kind %d cam (%.0f,%.0f) -> draw (%.0f,%.0f) %s display %.0fx%.0f",
                       m.kind, m.x, m.y, p.x, p.y, off ? "edge" : "view", io.DisplaySize.x, io.DisplaySize.y);
            }
        }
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
    char line[256];
    line[0] = '\0';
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
        for (int k = 0; k < BM_K_COUNT; k++) {
            n = strlen(line);
            snprintf(line + n, sizeof line - n, "%s%s %d", k ? ", " : "", T(KIND_EN[k], KIND_VI[k]), s.marker_counts[k]);
        }
        n = strlen(line);
        snprintf(line + n, sizeof line - n, ")");
    }
    char hint[192];
    hint[0] = '\0';
    uint64_t since = g_first_frame_ms ? (now_ms() - g_first_frame_ms) : 0;
    if (since > 2000 && since < 17000) {
        snprintf(hint, sizeof hint, "Down in Bermuda Trainer v%s - %s", BM_TRAINER_VERSION,
                 T("press F9 or Cmd+Shift+M for the menu", "nhấn F9 hoặc Cmd+Shift+M để mở menu"));
    }
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    float x = 12.0f * sc, y = 8.0f * sc;
    if (g_hud && any) {
        char full[400];
        snprintf(full, sizeof full, "TRAINER: %s", line);
        ImVec2 sz = ImGui::CalcTextSize(full);
        dl->AddRectFilled(ImVec2(x - 6 * sc, y - 3 * sc), ImVec2(x + sz.x + 6 * sc, y + sz.y + 3 * sc),
                          IM_COL32(0, 0, 0, 140), 4.0f * sc);
        dl->AddText(ImVec2(x, y), IM_COL32(110, 225, 240, 255), full);
        y += sz.y + 10.0f * sc;
    }
    if (hint[0]) {
        ImVec2 sz = ImGui::CalcTextSize(hint);
        dl->AddRectFilled(ImVec2(x - 6 * sc, y - 3 * sc), ImVec2(x + sz.x + 6 * sc, y + sz.y + 3 * sc),
                          IM_COL32(0, 0, 0, 140), 4.0f * sc);
        dl->AddText(ImVec2(x, y), IM_COL32(235, 235, 235, 255), hint);
    }
}

static void draw_toast(float sc) {
    char msg[200];
    msg[0] = '\0';
    uint64_t age = 0;
    {
        MtxGuard lock(&g_toast_mtx);
        age = now_ms() - g_toast_ms;
        if (g_toast_ms && age < 2400) snprintf(msg, sizeof msg, "%s", T(g_toast_en, g_toast_vi));
    }
    if (!msg[0]) return;
    float alpha = age > 1800 ? 1.0f - (float)(age - 1800) / 600.0f : 1.0f;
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

/* ------------------------------------------------------------------ Metal rendering (render thread, NO AppKit) */
static void shutdown_imgui_locked(void) {
    if (!g_ready) return;
    ImGui_ImplMetal_Shutdown();
    ImGui::DestroyContext();
    g_ready = false;
    g_dev = nil;
}

static bool init_imgui_locked(id<MTLDevice> dev, NSUInteger w, NSUInteger h, MTLPixelFormat fmt) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = g_imgui_ini;
    io.BackendFlags |= ImGuiBackendFlags_HasMouseCursors;
    g_font_vi_ok = load_fonts(io);
    setup_style();
    if (!ImGui_ImplMetal_Init(dev)) {
        ImGui::DestroyContext();
        return false;
    }
    g_dev = dev;
    g_ready = true;
    g_first_frame_ms = now_ms();
    g_last_frame_ms = g_first_frame_ms;

    bm_log("overlay: ImGui initialised (%lux%lu, pixelFormat=%lu, device=%s)",
           (unsigned long)w, (unsigned long)h, (unsigned long)fmt,
           [[dev name] UTF8String] ?: "?");

    char flag[PATH_MAX];
    snprintf(flag, sizeof flag, "%s/trainer_menu_open.flag", bm_dir());
    const char *env = getenv("BM_MENU_AUTOOPEN");
    if ((env && env[0] == '1') || file_exists(flag)) bm_overlay_set_menu_open(1);
    return true;
}

static void render_overlay_metal(id<MTLCommandBuffer> cmdBuf, id<CAMetalDrawable> drawable) {
    if (__atomic_load_n(&g_failed, __ATOMIC_ACQUIRE)) return;
    if ([cmdBuf status] != MTLCommandBufferStatusNotEnqueued) return;
    id<MTLTexture> tex = [drawable texture];
    id<MTLDevice> dev = [cmdBuf device];
    if (!tex || !dev) return;
    NSUInteger tw = [tex width], th = [tex height];
    if (tw < 64 || th < 64) return;

    MtxGuard lock(&g_imgui_mtx);

    if (g_ready && dev != g_dev) {
        bm_log("overlay: Metal device changed - re-initialising");
        shutdown_imgui_locked();
    }
    if (!g_ready) {
        if (!init_imgui_locked(dev, tw, th, [tex pixelFormat])) {
            bm_log("overlay: ImGui_ImplMetal_Init failed - overlay disabled");
            __atomic_store_n(&g_failed, 1, __ATOMIC_RELEASE);
            return;
        }
    }

    float vw = 0.0f, vh = 0.0f;
    {
        MtxGuard vlock(&g_view_mtx);
        vw = g_view_w;
        vh = g_view_h;
    }

    ImGuiIO &io = ImGui::GetIO();
    if (vw >= 64.0f && vh >= 64.0f) {
        io.DisplaySize = ImVec2(vw, vh);
        io.DisplayFramebufferScale = ImVec2((float)tw / vw, (float)th / vh);
    } else {
        float fb = (tw >= 2000) ? 2.0f : 1.0f;
        io.DisplaySize = ImVec2((float)tw / fb, (float)th / fb);
        io.DisplayFramebufferScale = ImVec2(fb, fb);
    }

    uint64_t t = now_ms();
    float dt = (float)(t - g_last_frame_ms) / 1000.0f;
    g_last_frame_ms = t;
    if (dt < 1.0f / 1000.0f) dt = 1.0f / 1000.0f;
    if (dt > 0.1f) dt = 0.1f;
    io.DeltaTime = dt;

    if (__atomic_exchange_n(&g_menu_toggle_req, 0, __ATOMIC_ACQ_REL)) {
        int cur = __atomic_load_n(&g_menu_open, __ATOMIC_ACQUIRE);
        __atomic_store_n(&g_menu_open, cur ? 0 : 1, __ATOMIC_RELEASE);
    }
    int menu_open = __atomic_load_n(&g_menu_open, __ATOMIC_ACQUIRE);
    static int prev_open = 0;
    if (menu_open != prev_open) {
        io.ClearInputKeys();
        io.ClearEventsQueue();
        if (!menu_open) ini_save_locked();
        prev_open = menu_open;
    }
    io.MouseDrawCursor = (menu_open != 0);

    float sc_ui = io.DisplaySize.y / 1080.0f;
    if (sc_ui < 0.85f) sc_ui = 0.85f;
    if (sc_ui > 2.5f) sc_ui = 2.5f;
    sc_ui *= g_user_scale;
    apply_scale(sc_ui);

    MTLRenderPassDescriptor *rpd = [MTLRenderPassDescriptor renderPassDescriptor];
    rpd.colorAttachments[0].texture = tex;
    rpd.colorAttachments[0].loadAction = MTLLoadActionLoad;
    rpd.colorAttachments[0].storeAction = MTLStoreActionStore;

    ImGui_ImplMetal_NewFrame(rpd);
    ImGui::NewFrame();

    BmSnapshot snap;
    bm_get_snapshot(&snap);
    draw_markers(snap, sc_ui);
    if (menu_open) draw_menu(snap, sc_ui);
    else draw_hud(snap, sc_ui);
    draw_toast(sc_ui);

    ImGui::Render();

    id<MTLRenderCommandEncoder> enc = [cmdBuf renderCommandEncoderWithDescriptor:rpd];
    if (enc) {
        ImGui_ImplMetal_RenderDrawData(ImGui::GetDrawData(), cmdBuf, enc);
        [enc endEncoding];
    }

    __atomic_add_fetch(&g_frames, 1, __ATOMIC_ACQ_REL);
}

/* ------------------------------------------------------------------ Metal swizzling */
static char kBmDrawableKey;

typedef void (*Present1Fn)(id, SEL, id<MTLDrawable>);
typedef void (*Present2Fn)(id, SEL, id<MTLDrawable>, CFTimeInterval);
typedef void (*CommitFn)(id, SEL);

struct HookEntry {
    Class cls;
    Method m;
    IMP orig;
};

#define MAX_HOOKS 16
static struct HookEntry g_p1_hooks[MAX_HOOKS]; static int g_p1_n;
static struct HookEntry g_p2_hooks[MAX_HOOKS]; static int g_p2_n;
static struct HookEntry g_p3_hooks[MAX_HOOKS]; static int g_p3_n;
static struct HookEntry g_cm_hooks[MAX_HOOKS]; static int g_cm_n;

static IMP find_orig(struct HookEntry *arr, int n, id self) {
    for (Class c = object_getClass(self); c; c = class_getSuperclass(c)) {
        for (int i = 0; i < n; i++) {
            if (arr[i].cls == c) return arr[i].orig;
        }
    }
    return NULL;
}

static Class method_owner(Class cls, SEL sel, Method m) {
    Class owner = cls;
    while (owner) {
        Class sup = class_getSuperclass(owner);
        if (!sup || class_getInstanceMethod(sup, sel) != m) break;
        owner = sup;
    }
    return owner;
}

static bool install_method_hook(Class cls, SEL sel, IMP hookImp, struct HookEntry *arr, int *count) {
    Method m = class_getInstanceMethod(cls, sel);
    if (!m) return false;
    for (int i = 0; i < *count; i++) {
        if (arr[i].m == m) return true;  /* already hooked */
    }
    if (*count >= MAX_HOOKS) return false;
    Class owner = method_owner(cls, sel, m);
    IMP orig = method_setImplementation(m, hookImp);
    arr[*count].cls = owner;
    arr[*count].m = m;
    arr[*count].orig = orig;
    (*count)++;
    return true;
}

static void record_drawable(id cmdBuf, id<MTLDrawable> drawable) {
    if (drawable && [drawable conformsToProtocol:@protocol(CAMetalDrawable)]) {
        id<CAMetalDrawable> md = (id<CAMetalDrawable>)drawable;
        if ([md texture])
            objc_setAssociatedObject(cmdBuf, &kBmDrawableKey, md, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
}

static void hk_present1(id self, SEL _cmd, id<MTLDrawable> drawable) {
    record_drawable(self, drawable);
    Present1Fn orig = (Present1Fn)find_orig(g_p1_hooks, g_p1_n, self);
    if (orig) orig(self, _cmd, drawable);
}

static void hk_present2(id self, SEL _cmd, id<MTLDrawable> drawable, CFTimeInterval time) {
    record_drawable(self, drawable);
    Present2Fn orig = (Present2Fn)find_orig(g_p2_hooks, g_p2_n, self);
    if (orig) orig(self, _cmd, drawable, time);
}

static void hk_present3(id self, SEL _cmd, id<MTLDrawable> drawable, CFTimeInterval dur) {
    record_drawable(self, drawable);
    Present2Fn orig = (Present2Fn)find_orig(g_p3_hooks, g_p3_n, self);
    if (orig) orig(self, _cmd, drawable, dur);
}

static void hk_commit(id self, SEL _cmd) {
    id<CAMetalDrawable> drawable = (id<CAMetalDrawable>)objc_getAssociatedObject(self, &kBmDrawableKey);
    if (drawable) {
        objc_setAssociatedObject(self, &kBmDrawableKey, nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        @autoreleasepool {
            render_overlay_metal((id<MTLCommandBuffer>)self, drawable);
        }
    }
    CommitFn orig = (CommitFn)find_orig(g_cm_hooks, g_cm_n, self);
    if (orig) orig(self, _cmd);
}

static void hook_metal(void) {
    NSMutableArray<id<MTLDevice>> *devs = [NSMutableArray array];
    NSArray<id<MTLDevice>> *all = MTLCopyAllDevices();
    if (all && [all count] > 0) [devs addObjectsFromArray:all];
    if ([devs count] == 0) {
        id<MTLDevice> def = MTLCreateSystemDefaultDevice();
        if (def) [devs addObject:def];
    }
    if ([devs count] == 0) {
        bm_log("overlay: no Metal device found - overlay disabled");
        return;
    }

    int hooked = 0;
    for (id<MTLDevice> dev in devs) {
        id<MTLCommandQueue> q = [dev newCommandQueue];
        if (!q) continue;
        id<MTLCommandBuffer> cbs[2] = { [q commandBuffer], [q commandBufferWithUnretainedReferences] };
        for (int i = 0; i < 2; i++) {
            if (!cbs[i]) continue;
            Class cls = [cbs[i] class];
            install_method_hook(cls, @selector(presentDrawable:), (IMP)hk_present1, g_p1_hooks, &g_p1_n);
            install_method_hook(cls, @selector(presentDrawable:atTime:), (IMP)hk_present2, g_p2_hooks, &g_p2_n);
            install_method_hook(cls, @selector(presentDrawable:afterMinimumDuration:), (IMP)hk_present3, g_p3_hooks, &g_p3_n);
            if (install_method_hook(cls, @selector(commit), (IMP)hk_commit, g_cm_hooks, &g_cm_n)) {
                hooked++;
                bm_log("overlay: Metal hooked %s (device=%s)", class_getName(cls), [[dev name] UTF8String] ?: "?");
            }
        }
    }
    if (hooked == 0) bm_log("overlay: failed to hook MTLCommandBuffer");
}

/* ------------------------------------------------------------------ AppKit sendEvent hook (Main Thread) */
typedef void (*SendEventFn)(id, SEL, NSEvent *);
static SendEventFn o_sendEvent;
static bool g_appkit_hooked;

static void update_view_metrics_main(NSWindow *hint) {
    NSWindow *win = hint;
    if (!win && NSApp) {
        win = [NSApp keyWindow] ?: [NSApp mainWindow];
        if (!win) {
            for (NSWindow *w in [NSApp windows]) {
                NSView *v = [w contentView];
                if (v && [v bounds].size.width >= 64.0 && [v bounds].size.height >= 64.0) {
                    win = w;
                    break;
                }
            }
        }
    }
    if (!win) return;
    NSView *view = [win contentView];
    if (!view) return;
    NSRect b = [view bounds];
    if (b.size.width < 64.0 || b.size.height < 64.0) return;
    CGFloat bs = [win backingScaleFactor];
    if (bs < 1.0) bs = 1.0;

    g_game_win = win;
    [win setAcceptsMouseMovedEvents:YES];

    MtxGuard vlock(&g_view_mtx);
    g_view_w = (float)b.size.width;
    g_view_h = (float)b.size.height;
    g_view_scale = (float)bs;
}

static ImGuiKey macos_keycode_to_imgui(unsigned short kc) {
    switch (kc) {
    case 0x30: return ImGuiKey_Tab;
    case 0x7B: return ImGuiKey_LeftArrow;
    case 0x7C: return ImGuiKey_RightArrow;
    case 0x7E: return ImGuiKey_UpArrow;
    case 0x7D: return ImGuiKey_DownArrow;
    case 0x74: return ImGuiKey_PageUp;
    case 0x79: return ImGuiKey_PageDown;
    case 0x73: return ImGuiKey_Home;
    case 0x77: return ImGuiKey_End;
    case 0x72: return ImGuiKey_Insert;
    case 0x75: return ImGuiKey_Delete;
    case 0x33: return ImGuiKey_Backspace;
    case 0x31: return ImGuiKey_Space;
    case 0x24: return ImGuiKey_Enter;
    case 0x4C: return ImGuiKey_KeypadEnter;
    case 0x35: return ImGuiKey_Escape;
    case 0x00: return ImGuiKey_A;
    case 0x08: return ImGuiKey_C;
    case 0x09: return ImGuiKey_V;
    case 0x07: return ImGuiKey_X;
    case 0x10: return ImGuiKey_Y;
    case 0x06: return ImGuiKey_Z;
    default:   return ImGuiKey_None;
    }
}

static void sync_imgui_mods(ImGuiIO &io, NSEventModifierFlags mods) {
    io.AddKeyEvent(ImGuiMod_Shift, (mods & NSEventModifierFlagShift) != 0);
    io.AddKeyEvent(ImGuiMod_Ctrl,  (mods & NSEventModifierFlagControl) != 0);
    io.AddKeyEvent(ImGuiMod_Alt,   (mods & NSEventModifierFlagOption) != 0);
    io.AddKeyEvent(ImGuiMod_Super, (mods & NSEventModifierFlagCommand) != 0);
}

static void hk_sendEvent(id self, SEL _cmd, NSEvent *event) {
    if (!event) {
        if (o_sendEvent) o_sendEvent(self, _cmd, event);
        return;
    }

    NSEventType type = [event type];
    update_view_metrics_main([event window]);

    if (type == NSEventTypeKeyDown && [self isActive] && ![event isARepeat]) {
        NSEventModifierFlags mods = [event modifierFlags] & NSEventModifierFlagDeviceIndependentFlagsMask;
        bool cmd   = (mods & NSEventModifierFlagCommand) != 0;
        bool shift = (mods & NSEventModifierFlagShift) != 0;
        bool opt   = (mods & NSEventModifierFlagOption) != 0;
        bool ctrl  = (mods & NSEventModifierFlagControl) != 0;
        unsigned short kc = [event keyCode];

        if (cmd && shift && !opt && !ctrl && kc == 0x2E) { /* Cmd+Shift+M */
            bm_overlay_toggle_menu();
            return;
        }
        if (!cmd && !opt) {
            int handled = 1;
            switch (kc) {
            case 0x7A: bm_action(BM_A_UNLOCK); break;          /* F1 */
            case 0x78: bm_action(BM_A_REVEAL); break;          /* F2 */
            case 0x63: bm_action(BM_A_STARS); break;           /* F3 */
            case 0x76: bm_action(BM_A_KEYS); break;            /* F4 */
            case 0x60: bm_action(BM_A_RELICS); break;          /* F5 */
            case 0x61: bm_feature_toggle(BM_F_TIME2); break;   /* F6 */
            case 0x62: bm_feature_toggle(BM_F_MARKERS); break; /* F7 */
            case 0x64: bm_feature_toggle(BM_F_GATES); break;   /* F8 */
            case 0x65: bm_overlay_toggle_menu(); break;        /* F9 */
            case 0x67: bm_overlay_toggle_language(); break;    /* F11 */
            case 0x6F: bm_action(BM_A_DIAG); break;            /* F12 */
            case 0x72: bm_overlay_toggle_menu(); break;        /* Insert / Help */
            default:   handled = 0; break;
            }
            if (handled) return;
        }
    }

    int menu_open = __atomic_load_n(&g_menu_open, __ATOMIC_ACQUIRE);

    if (menu_open && g_ready && [self isActive]) {
        CGAssociateMouseAndMouseCursorPosition(true);
        NSWindow *win = [event window] ?: g_game_win ?: [NSApp keyWindow] ?: [NSApp mainWindow];
        NSView *view = win ? [win contentView] : nil;

        bool in_content = false;
        float mx = 0.0f, my = 0.0f;
        if (win && view) {
            NSPoint sp = [NSEvent mouseLocation];
            NSPoint wp = [win convertPointFromScreen:sp];
            NSPoint vp = [view convertPoint:wp fromView:nil];
            NSRect b = [view bounds];
            if (![view isFlipped]) vp.y = b.size.height - vp.y;
            mx = (float)vp.x;
            my = (float)vp.y;
            in_content = (mx >= 0.0f && my >= 0.0f && mx <= (float)b.size.width && my <= (float)b.size.height);
        }

        bool swallow = false;
        bool mouse_down_any = false;
        {
            MtxGuard lock(&g_imgui_mtx);
            if (g_ready) {
                ImGuiIO &io = ImGui::GetIO();
                if (win && view) io.AddMousePosEvent(mx, my);
                sync_imgui_mods(io, [event modifierFlags]);

                switch (type) {
                case NSEventTypeMouseMoved:
                    swallow = in_content;
                    break;
                case NSEventTypeLeftMouseDragged:
                    swallow = in_content || io.MouseDown[0];
                    break;
                case NSEventTypeRightMouseDragged:
                    swallow = in_content || io.MouseDown[1];
                    break;
                case NSEventTypeOtherMouseDragged:
                    swallow = in_content || io.MouseDown[2];
                    break;
                case NSEventTypeLeftMouseDown:
                    if (in_content) {
                        io.AddMouseButtonEvent(0, true);
                        swallow = true;
                    }
                    break;
                case NSEventTypeLeftMouseUp:
                    mouse_down_any = io.MouseDown[0];
                    io.AddMouseButtonEvent(0, false);
                    swallow = in_content || mouse_down_any;
                    break;
                case NSEventTypeRightMouseDown:
                    if (in_content) {
                        io.AddMouseButtonEvent(1, true);
                        swallow = true;
                    }
                    break;
                case NSEventTypeRightMouseUp:
                    mouse_down_any = io.MouseDown[1];
                    io.AddMouseButtonEvent(1, false);
                    swallow = in_content || mouse_down_any;
                    break;
                case NSEventTypeOtherMouseDown:
                    if (in_content && [event buttonNumber] == 2) {
                        io.AddMouseButtonEvent(2, true);
                        swallow = true;
                    }
                    break;
                case NSEventTypeOtherMouseUp:
                    if ([event buttonNumber] == 2) {
                        mouse_down_any = io.MouseDown[2];
                        io.AddMouseButtonEvent(2, false);
                        swallow = in_content || mouse_down_any;
                    }
                    break;
                case NSEventTypeScrollWheel:
                    if (in_content) {
                        double wx = [event scrollingDeltaX];
                        double wy = [event scrollingDeltaY];
                        if ([event hasPreciseScrollingDeltas]) { wx *= 0.1; wy *= 0.1; }
                        if (fabs(wx) > 1e-5 || fabs(wy) > 1e-5)
                            io.AddMouseWheelEvent((float)wx, (float)wy);
                        swallow = true;
                    }
                    break;
                case NSEventTypeKeyDown: {
                    NSEventModifierFlags mods = [event modifierFlags];
                    bool cmd = (mods & NSEventModifierFlagCommand) != 0;
                    ImGuiKey ik = macos_keycode_to_imgui([event keyCode]);
                    if (ik != ImGuiKey_None) io.AddKeyEvent(ik, true);
                    if (!cmd && !(mods & NSEventModifierFlagControl)) {
                        NSString *chars = [event characters];
                        if (chars && [chars length] > 0) {
                            char buf[64];
                            int pos = 0;
                            NSUInteger len = [chars length];
                            for (NSUInteger i = 0; i < len && pos + 5 < (int)sizeof buf; i++) {
                                unichar u = [chars characterAtIndex:i];
                                if (u < 0x20 || u == 0x7F || (u >= 0xF700 && u <= 0xF8FF)) continue;
                                if (u < 0x80) {
                                    buf[pos++] = (char)u;
                                } else if (u < 0x800) {
                                    buf[pos++] = (char)(0xC0 | (u >> 6));
                                    buf[pos++] = (char)(0x80 | (u & 0x3F));
                                } else {
                                    buf[pos++] = (char)(0xE0 | (u >> 12));
                                    buf[pos++] = (char)(0x80 | ((u >> 6) & 0x3F));
                                    buf[pos++] = (char)(0x80 | (u & 0x3F));
                                }
                            }
                            if (pos > 0) {
                                buf[pos] = '\0';
                                io.AddInputCharactersUTF8(buf);
                            }
                        }
                    }
                    if (!cmd) swallow = true;
                    break;
                }
                case NSEventTypeKeyUp: {
                    ImGuiKey ik = macos_keycode_to_imgui([event keyCode]);
                    if (ik != ImGuiKey_None) io.AddKeyEvent(ik, false);
                    break;
                }
                default:
                    break;
                }
            }
        }
        if (swallow) {
            return;
        }
    }

    if (o_sendEvent) o_sendEvent(self, _cmd, event);
}

static void install_appkit_hook(void) {
    if (g_appkit_hooked) return;
    Class appCls = NSApp ? [NSApp class] : (objc_getClass("PlayerApplication") ?: [NSApplication class]);
    if (!appCls) {
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(250 * NSEC_PER_MSEC)),
                       dispatch_get_main_queue(), ^{ install_appkit_hook(); });
        return;
    }
    Method m = class_getInstanceMethod(appCls, @selector(sendEvent:));
    if (m) {
        o_sendEvent = (SendEventFn)method_setImplementation(m, (IMP)hk_sendEvent);
        g_appkit_hooked = true;
        bm_log("overlay: AppKit sendEvent: hooked on %s", class_getName(appCls));
    }

    NSNotificationCenter *nc = [NSNotificationCenter defaultCenter];
    NSArray<NSNotificationName> *names = @[
        NSWindowDidResizeNotification,
        NSWindowDidChangeBackingPropertiesNotification,
        NSWindowDidEnterFullScreenNotification,
        NSWindowDidExitFullScreenNotification,
        NSWindowDidBecomeKeyNotification
    ];
    for (NSNotificationName name in names) {
        [nc addObserverForName:name object:nil queue:[NSOperationQueue mainQueue]
                    usingBlock:^(NSNotification *note) {
            NSWindow *w = [note.object isKindOfClass:[NSWindow class]] ? (NSWindow *)note.object : nil;
            update_view_metrics_main(w);
        }];
    }
    update_view_metrics_main(nil);
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(500 * NSEC_PER_MSEC)),
                   dispatch_get_main_queue(), ^{ update_view_metrics_main(nil); });
}

/* ------------------------------------------------------------------ start */
extern "C" void bm_overlay_start(void) {
    snprintf(g_ini, sizeof g_ini, "%s/bermuda_trainer.ini", bm_dir());
    snprintf(g_imgui_ini, sizeof g_imgui_ini, "%s/bermuda_trainer_ui.ini", bm_dir());
    ini_load();
    hook_metal();
    dispatch_async(dispatch_get_main_queue(), ^{ install_appkit_hook(); });
}
