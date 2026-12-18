/*
 *  Agent A: A Puzzle in Disguise - macOS Dear ImGui Metal overlay (bilingual VI default + EN).
 *
 *  Swizzles MTLCommandBuffer presentDrawable:/commit on Metal command buffers and
 *  PlayerApplication sendEvent: on the main thread for F1-F9/F11-F12/Insert/Cmd+Shift+M
 *  hotkeys and mouse/keyboard isolation while the menu is open.
 *  F10 is intentionally left unconsumed for the companion Vietnamese Language Pack.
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
#include "aa_trainer.h"

/* ------------------------------------------------------------------ state */
static int32_t g_frames;
static int32_t g_menu_open;
static int32_t g_menu_toggle_req;
static int32_t g_failed;

static bool          g_ready;
static id<MTLDevice> g_dev;
static bool          g_font_vi_ok;
static ImGuiStyle    g_base_style;
static float         g_applied_scale = -1.0f;
static float         g_font_div = 2.0f;
static uint64_t      g_first_frame_ms;
static uint64_t      g_last_frame_ms;

/* persisted settings (agenta_trainer.ini) */
static char  g_ini[PATH_MAX];
static char  g_imgui_ini[PATH_MAX];
static int   g_lang = 1;                        /* 1 = Tiếng Việt (default), 0 = English */
static float g_user_scale = 1.0f;
static int   g_hud = 1;

/* Lock order: g_imgui_mtx -> g_toast_mtx (never reverse) */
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

/* ------------------------------------------------------------------ helpers */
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
    if (g_user_scale < 0.6f) g_user_scale = 0.6f;
    if (g_user_scale > 2.2f) g_user_scale = 2.2f;
}

static void ini_save_locked(void) {
    FILE *f = fopen(g_ini, "w");
    if (!f) return;
    fprintf(f, "[ui]\nlanguage_vi=%d\nscale_percent=%d\nhud=%d\n",
            g_lang ? 1 : 0, (int)(g_user_scale * 100.0f + 0.5f), g_hud ? 1 : 0);
    fclose(f);
}

extern "C" void aa_overlay_toast(const char *en, const char *vi) {
    if (!en) return;
    MtxGuard lock(&g_toast_mtx);
    snprintf(g_toast_en, sizeof g_toast_en, "%s", en);
    snprintf(g_toast_vi, sizeof g_toast_vi, "%s", vi ? vi : en);
    g_toast_ms = now_ms();
}

extern "C" void aa_overlay_toggle_language(void) {
    int lang_now = 0;
    {
        MtxGuard lock(&g_imgui_mtx);
        if (!g_font_vi_ok) return;
        g_lang = g_lang ? 0 : 1;
        lang_now = g_lang;
        ini_save_locked();
    }
    aa_log("overlay: language -> %s", lang_now ? "VI" : "EN");
    aa_overlay_toast("Language: English", "Ngôn ngữ: Tiếng Việt");
}

extern "C" int aa_overlay_lang_vi(void) {
    return __atomic_load_n(&g_lang, __ATOMIC_RELAXED) ? 1 : 0;
}

extern "C" int aa_overlay_font_vi_ok(void) {
    return g_font_vi_ok ? 1 : 0;
}

extern "C" long aa_overlay_frames(void) {
    return (long)__atomic_load_n(&g_frames, __ATOMIC_ACQUIRE);
}

extern "C" int aa_overlay_menu_open(void) {
    return __atomic_load_n(&g_menu_open, __ATOMIC_ACQUIRE) ? 1 : 0;
}

extern "C" void aa_overlay_toggle_menu(void) {
    __atomic_store_n(&g_menu_toggle_req, 1, __ATOMIC_RELEASE);
}

extern "C" void aa_overlay_set_menu_open(int open) {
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
        ImFont *f = io.Fonts->AddFontFromFileTTF(path, 18.0f * g_font_div, &cfg,
                                                 io.Fonts->GetGlyphRangesVietnamese());
        if (f) {
            const char *base = strrchr(path, '/');
            aa_log("overlay: font %s (Vietnamese glyphs)", base ? base + 1 : path);
            return true;
        }
    }
    g_font_div = 1.0f;
    io.Fonts->AddFontDefault();
    aa_log("overlay: no system font found - ASCII fallback, Vietnamese disabled");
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
    const ImVec4 accent(0.86f, 0.25f, 0.30f, 1.0f);  /* Ruby spy red accent */
    c[ImGuiCol_WindowBg]         = ImVec4(0.06f, 0.07f, 0.10f, 0.94f);
    c[ImGuiCol_Border]           = ImVec4(0.86f, 0.25f, 0.30f, 0.50f);
    c[ImGuiCol_TitleBg]          = ImVec4(0.10f, 0.07f, 0.10f, 1.0f);
    c[ImGuiCol_TitleBgActive]    = ImVec4(0.32f, 0.09f, 0.13f, 1.0f);
    c[ImGuiCol_FrameBg]          = ImVec4(0.14f, 0.15f, 0.20f, 1.0f);
    c[ImGuiCol_FrameBgHovered]   = ImVec4(0.28f, 0.17f, 0.20f, 1.0f);
    c[ImGuiCol_FrameBgActive]    = ImVec4(0.38f, 0.20f, 0.24f, 1.0f);
    c[ImGuiCol_CheckMark]        = accent;
    c[ImGuiCol_SliderGrab]       = accent;
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.98f, 0.42f, 0.46f, 1.0f);
    c[ImGuiCol_Button]           = ImVec4(0.36f, 0.13f, 0.17f, 1.0f);
    c[ImGuiCol_ButtonHovered]    = ImVec4(0.52f, 0.18f, 0.23f, 1.0f);
    c[ImGuiCol_ButtonActive]     = ImVec4(0.68f, 0.23f, 0.28f, 1.0f);
    c[ImGuiCol_Header]           = ImVec4(0.26f, 0.12f, 0.16f, 1.0f);
    c[ImGuiCol_HeaderHovered]    = ImVec4(0.40f, 0.17f, 0.22f, 1.0f);
    c[ImGuiCol_HeaderActive]     = ImVec4(0.52f, 0.21f, 0.27f, 1.0f);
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
static void feature_cb(int id, const char *en, const char *vi, const char *hk,
                       const char *tip_en, const char *tip_vi) {
    char buf[200];
    if (hk && hk[0]) snprintf(buf, sizeof buf, "%s  [%s]###f%d", T(en, vi), hk, id);
    else snprintf(buf, sizeof buf, "%s###f%d", T(en, vi), id);
    bool v = aa_feature_get(id) != 0;
    if (ImGui::Checkbox(buf, &v)) aa_feature_set(id, v ? 1 : 0);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T(tip_en, tip_vi));
}

static void action_btn(bool enabled, int id, const char *en, const char *vi, const char *hk,
                       const char *tip_en, const char *tip_vi) {
    char buf[200];
    if (hk && hk[0]) snprintf(buf, sizeof buf, "%s  [%s]###a%d", T(en, vi), hk, id);
    else snprintf(buf, sizeof buf, "%s###a%d", T(en, vi), id);
    ImGui::BeginDisabled(!enabled);
    bool pressed = ImGui::Button(buf, ImVec2(-1.0f, 0.0f));
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", T(tip_en, tip_vi));
    if (pressed) aa_action(id);
}

static const char *const KIND_TAG_EN[AA_K_COUNT] = { "Item", "Puzzle", "Door", "Hotspot" };
static const char *const KIND_TAG_VI[AA_K_COUNT] = { "Vật phẩm", "Câu đố", "Cửa", "Tương tác" };
static const ImU32 KIND_COL[AA_K_COUNT] = {
    IM_COL32(80, 240, 130, 255),    /* Collectable: green */
    IM_COL32(255, 205, 65, 255),    /* Puzzle: gold */
    IM_COL32(85, 215, 255, 255),    /* Portal (open): cyan (locked overrides to red-orange) */
    IM_COL32(215, 145, 255, 255),   /* Simple: violet */
};

static void draw_menu(const AaSnapshot &s, float sc) {
    ImGui::SetNextWindowPos(ImVec2(36.0f * sc, 54.0f * sc), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(480.0f * sc, 0.0f), ImVec2(760.0f * sc, 900.0f * sc));
    bool open = true;
    char title[96];
    snprintf(title, sizeof title, "Agent A Trainer  v%s (macOS)###aa_trainer_main", AA_TRAINER_VERSION);
    if (!ImGui::Begin(title, &open, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        if (!open) aa_overlay_set_menu_open(0);
        return;
    }

    if (!s.have_game) {
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.30f, 1.0f), "%s",
                           T("Waiting for Unity / AppDelegate to finish loading...",
                             "Đang chờ game / AppDelegate khởi tạo xong..."));
    } else {
        int ch_disp = (s.chapter >= 0 && s.chapter <= 4) ? (s.chapter + 1) : 0;
        char ch_buf[16];
        if (ch_disp > 0) snprintf(ch_buf, sizeof ch_buf, "%d", ch_disp);
        else snprintf(ch_buf, sizeof ch_buf, "-");
        int sec = s.play_seconds > 0 ? s.play_seconds : (int)s.play_time;
        int mm = sec / 60, ss = sec % 60;
        ImGui::Text("%s: %s   |   %s: %s   |   %s: %02d:%02d",
                    T("Chapter", "Chương"), ch_buf,
                    T("Scene", "Cảnh"), s.scene_name[0] ? s.scene_name : "-",
                    T("Speedrun", "Thời gian"), mm, ss);
        ImGui::TextDisabled("%s: %.2fx%s   |   %s: %d  %s: %d  %s: %d",
                            T("Speed", "Tốc độ"), s.timescale,
                            s.paused ? T(" (Paused)", " (Tạm dừng)") : "",
                            T("Items", "Vật phẩm"), s.room_collectables,
                            T("Puzzles", "Câu đố"), s.room_puzzles,
                            T("Locked Doors", "Cửa khóa"), s.room_portals);
    }
    ImGui::Spacing();

    if (ImGui::CollapsingHeader(T("Room & Speedrun Actions", "Phòng chơi & Speedrun"),
                                ImGuiTreeNodeFlags_DefaultOpen)) {
        feature_cb(AA_F_FREEZE_TIMER, "Freeze Speedrun Timer", "Đóng băng thời gian Speedrun", "F1",
                   "Locks GameDataContainer.SetTotalPlaySeconds(0) & AppDelegate.totalPlayDuration = 0.",
                   "Khóa thời gian chơi tổng về 0 giây để giữ thành tích Speedrun.");
        action_btn(s.have_game && s.in_scene, AA_A_COLLECT_ROOM,
                   "Collect All Items in Room", "Nhặt mọi vật phẩm trong phòng", "F2",
                   "Collects all active Collectable objects in the current room and refreshes inventory.",
                   "Nhặt toàn bộ vật phẩm đang hiện trong phòng và làm mới túi đồ.");
        action_btn(s.have_game && s.in_scene, AA_A_KEYS_ROOM,
                   "Give Keys/Items Needed in Room", "Nhận chìa khóa cần trong phòng", "F3",
                   "Reads unlocksWithCollectable on objects in this room and adds required keys/items to inventory.",
                   "Quét vật thể trong phòng và cấp các chìa khóa / vật phẩm cần dùng.");
        action_btn(s.have_game && s.app_state >= 2, AA_A_ALL_ITEMS,
                   "Give All 132 Items", "Nhận toàn bộ 132 vật phẩm", "",
                   "Unlocks every non-ignored CollectableType (1..132) and resets used counts in your inventory.",
                   "Mở toàn bộ 132 vật phẩm hợp lệ và đặt lại lượt dùng trong túi đồ.");
        action_btn(s.have_game && s.in_scene, AA_A_SOLVE_PUZZLES,
                   "Solve Puzzles in Room", "Giải xong câu đố trong phòng", "F4",
                   "Marks all active Puzzles in this room Completed (40) and updates scene state.",
                   "Đánh dấu hoàn thành mọi câu đố trong phòng và cập nhật trạng thái cảnh.");
        action_btn(s.have_game && (s.in_scene || s.video_playing || s.cutscene_playing), AA_A_OPEN_SKIP,
                   "Open Doors & Skip Cutscene", "Mở khóa cửa & Bỏ qua cắt cảnh", "F7",
                   "Opens closed Portals in the current room and skips any active video or cutscene.",
                   "Mở mọi cửa đang khóa trong phòng và bỏ qua video / cắt cảnh đang phát.");
    }

    if (ImGui::CollapsingHeader(T("Speed, Transitions & ESP", "Tốc độ, Chuyển cảnh & ESP"),
                                ImGuiTreeNodeFlags_DefaultOpen)) {
        feature_cb(AA_F_SPEED, "Game Speed x2", "Tăng tốc độ game x2", "F5",
                   "Scales Unity Time.timeScale (leaves paused state 0 untouched).",
                   "Tăng tốc độ thời gian game (giữ nguyên khi game tạm dừng).");
        float sm = aa_speed_mult_get();
        ImGui::SetNextItemWidth(180.0f * sc);
        if (ImGui::SliderFloat(T("Speed Multiplier", "Hệ số tốc độ"), &sm, 1.0f, 3.0f, "%.1fx"))
            aa_speed_mult_set(sm);

        feature_cb(AA_F_INSTANT_TRANS, "Instant Room & Close-Up Transitions",
                   "Chuyển cảnh & phóng to tức thì", "",
                   "Zeros close-up zoom & scene fade durations on Portals (restored when turned off).",
                   "Đưa thời gian phóng to và chuyển cảnh về 0 (khôi phục khi tắt).");
        feature_cb(AA_F_ESP, "Show All Items, Puzzles & Hotspots ESP",
                   "Hiện mọi Vật phẩm, Câu đố & Điểm tương tác", "F6",
                   "Projects live items, puzzles, doors & hotspots with key hints when locked.",
                   "Hiển thị vị trí vật phẩm, câu đố, cửa và gợi ý chìa khóa nếu đang khóa.");
    }

    if (ImGui::CollapsingHeader(T("Achievements, Missions & Chapters", "Thành tựu, Nhiệm vụ & Chương"),
                                ImGuiTreeNodeFlags_DefaultOpen)) {
        action_btn(s.have_game && s.app_state >= 2, AA_A_UNLOCK_ALL,
                   "Unlock All 31 Achievements & Missions", "Mở toàn bộ 31 Thành tựu & Nhiệm vụ", "F8",
                   "Completes Missions 1..13 and triggers all 31 AchievementType unlocks.",
                   "Hoàn thành 13 Nhiệm vụ và mở toàn bộ 31 Thành tựu.");

        ImGui::Text("%s:", T("Jump to Chapter (1-5)", "Nhảy tới Chương (1-5)"));
        bool can_jump = s.have_game && s.app_state >= 2;
        ImGui::BeginDisabled(!can_jump);
        float w = (ImGui::GetContentRegionAvail().x - 4.0f * ImGui::GetStyle().ItemSpacing.x) / 5.0f;
        for (int c = 0; c < 5; c++) {
            if (c > 0) ImGui::SameLine();
            char cbuf[32];
            snprintf(cbuf, sizeof cbuf, "%s %d###ch%d", T("Ch", "Ch."), c + 1, c + 1);
            if (ImGui::Button(cbuf, ImVec2(w, 0.0f)))
                aa_action(AA_A_JUMP_CH1 + c);
        }
        ImGui::EndDisabled();

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.65f, 0.30f, 1.0f));
        ImGui::TextWrapped("%s", T("Warning: F8 & item/puzzle actions modify the active save and unlock Epic achievements. Back up your save first.",
                                   "Cảnh báo: F8 & các nút mở đồ/giải đố ghi vào file save hiện tại và có thể mở thành tựu Epic. Hãy sao lưu save trước."));
        ImGui::PopStyleColor();
    }

    ImGui::Spacing();
    ImGui::TextWrapped("%s", T("Not in Agent A (never faked): God Mode (no HP/death), Money (no currency/shop), Jump (static point-and-click spy puzzle).",
                               "Agent A không có (không làm giả): Bất tử (không có máu/tử vong), Tiền (không có tiền tệ/cửa hàng), Nhảy (giải đố góc nhìn tĩnh)."));

    if (ImGui::CollapsingHeader(T("Settings & Diagnostics", "Cài đặt & Chẩn đoán"))) {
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
        if (ImGui::SliderFloat(T("UI Scale", "Cỡ giao diện"), &us, 0.6f, 2.2f, "%.2f")) g_user_scale = us;
        if (ImGui::IsItemDeactivatedAfterEdit()) ini_save_locked();
        bool hud = g_hud != 0;
        if (ImGui::Checkbox(T("Show active status strip", "Hiện thanh trạng thái trên màn hình"), &hud)) {
            g_hud = hud ? 1 : 0;
            ini_save_locked();
        }
        action_btn(true, AA_A_DIAG, "Write Diagnostics & Selftest JSON", "Ghi log & JSON chẩn đoán", "F12",
                   "Writes live runtime diagnostics to agenta_trainer.log and agenta_trainer_selftest.json.",
                   "Ghi chẩn đoán trực tiếp vào agenta_trainer.log và agenta_trainer_selftest.json.");
    }

    ImGui::Spacing();
    ImGui::TextDisabled("%s", T("F9 / Cmd+Shift+M / Insert: Menu  |  F10: Game VI/EN  |  F11: Menu VI/EN",
                                "F9 / Cmd+Shift+M / Insert: Menu  |  F10: Việt hóa Game  |  F11: Menu VI/EN"));
    ImGui::TextDisabled("hook %ld/%ld   ticks %ld   frames %ld",
                        s.hooks_ok, s.hooks_total, s.ticks, aa_overlay_frames());
    ImGui::End();
    if (!open) aa_overlay_set_menu_open(0);
}

static void draw_markers(const AaSnapshot &s, float sc) {
    if (!s.toggles[AA_F_ESP] || s.n_markers <= 0 || s.cam_w < 1.0f || s.cam_h < 1.0f) return;
    ImGuiIO &io = ImGui::GetIO();
    float kx = io.DisplaySize.x / s.cam_w;
    float ky = io.DisplaySize.y / s.cam_h;
    ImDrawList *dl = ImGui::GetForegroundDrawList();

    for (int i = 0; i < s.n_markers; i++) {
        const AaMarker &m = s.markers[i];
        ImVec2 p(m.x * kx, (s.cam_h - m.y) * ky);
        float mg = 14.0f * sc;
        if (p.x < mg || p.y < mg || p.x > io.DisplaySize.x - mg || p.y > io.DisplaySize.y - mg)
            continue;

        int kind = (m.kind >= 0 && m.kind < AA_K_COUNT) ? m.kind : 0;
        ImU32 col = KIND_COL[kind];
        if (kind == AA_K_PORTAL && m.locked) col = IM_COL32(255, 105, 85, 255);

        float r = 6.0f * sc;
        dl->AddCircleFilled(p, r + 1.5f * sc, IM_COL32(0, 0, 0, 195), 14);
        dl->AddCircleFilled(p, r, col, 14);

        char text[224];
        const char *tag = T(KIND_TAG_EN[kind], KIND_TAG_VI[kind]);
        if (kind == AA_K_PORTAL && m.locked)
            tag = T("Locked", "Khóa");

        if (m.label[0] && m.hint[0]) {
            snprintf(text, sizeof text, "[%s] %s (%s: %s)",
                     tag, m.label, T("Needs", "Cần"), m.hint);
        } else if (m.label[0]) {
            snprintf(text, sizeof text, "[%s] %s", tag, m.label);
        } else if (m.hint[0]) {
            snprintf(text, sizeof text, "[%s] (%s: %s)",
                     tag, T("Needs", "Cần"), m.hint);
        } else {
            snprintf(text, sizeof text, "[%s]", tag);
        }

        ImVec2 lp(p.x + 9.0f * sc, p.y - 8.0f * sc);
        ImVec2 sz = ImGui::CalcTextSize(text);
        if (lp.x + sz.x + 6.0f * sc > io.DisplaySize.x)
            lp.x = p.x - sz.x - 10.0f * sc;
        dl->AddRectFilled(ImVec2(lp.x - 4 * sc, lp.y - 2 * sc),
                          ImVec2(lp.x + sz.x + 4 * sc, lp.y + sz.y + 2 * sc),
                          IM_COL32(10, 12, 16, 185), 4.0f * sc);
        dl->AddText(lp, col, text);
    }
}

static void draw_hud(const AaSnapshot &s, float sc) {
    static const char *const en[AA_F_COUNT] = { "Timer Freeze", "Speed", "Instant Trans", "ESP" };
    static const char *const vi[AA_F_COUNT] = { "Đóng băng giờ", "Tốc độ", "Chuyển cảnh nhanh", "ESP" };
    char line[320];
    line[0] = '\0';
    int any = 0;
    for (int i = 0; i < AA_F_COUNT; i++) {
        if (!s.toggles[i]) continue;
        size_t n = strlen(line);
        if (i == AA_F_SPEED)
            snprintf(line + n, sizeof line - n, "%s%s %.1fx", any ? "  |  " : "", T(en[i], vi[i]), s.speed_mult);
        else
            snprintf(line + n, sizeof line - n, "%s%s", any ? "  |  " : "", T(en[i], vi[i]));
        any = 1;
    }
    if (s.toggles[AA_F_ESP]) {
        size_t n = strlen(line);
        snprintf(line + n, sizeof line - n, "  (%s:%d %s:%d %s:%d)",
                 T("Items", "Đồ"), s.marker_counts[AA_K_COLLECTABLE],
                 T("Puzzles", "Đố"), s.marker_counts[AA_K_PUZZLE],
                 T("Doors", "Cửa"), s.marker_counts[AA_K_PORTAL]);
    }

    char hint[220];
    hint[0] = '\0';
    uint64_t since = g_first_frame_ms ? (now_ms() - g_first_frame_ms) : 0;
    if (since > 1500 && since < 16000) {
        snprintf(hint, sizeof hint, "%s v%s - %s",
                 T("Agent A Trainer", "Trainer Agent A"), AA_TRAINER_VERSION,
                 T("F9 / Cmd+Shift+M: Menu | F10: Game VI/EN | F11: Menu VI/EN",
                   "F9 / Cmd+Shift+M: Mở menu | F10: Game VI/EN | F11: Menu VI/EN"));
    }

    ImDrawList *dl = ImGui::GetForegroundDrawList();
    float x = 14.0f * sc, y = 10.0f * sc;
    if (g_hud && any) {
        char full[420];
        snprintf(full, sizeof full, "TRAINER: %s", line);
        ImVec2 sz = ImGui::CalcTextSize(full);
        dl->AddRectFilled(ImVec2(x - 6 * sc, y - 3 * sc), ImVec2(x + sz.x + 6 * sc, y + sz.y + 3 * sc),
                          IM_COL32(10, 12, 16, 175), 4.0f * sc);
        dl->AddText(ImVec2(x, y), IM_COL32(250, 120, 130, 255), full);
        y += sz.y + 10.0f * sc;
    }
    if (hint[0]) {
        ImVec2 sz = ImGui::CalcTextSize(hint);
        dl->AddRectFilled(ImVec2(x - 6 * sc, y - 3 * sc), ImVec2(x + sz.x + 6 * sc, y + sz.y + 3 * sc),
                          IM_COL32(10, 12, 16, 175), 4.0f * sc);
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
        if (g_toast_ms && age < 2500) snprintf(msg, sizeof msg, "%s", T(g_toast_en, g_toast_vi));
    }
    if (!msg[0]) return;
    float alpha = age > 1900 ? 1.0f - (float)(age - 1900) / 600.0f : 1.0f;
    ImGuiIO &io = ImGui::GetIO();
    ImVec2 sz = ImGui::CalcTextSize(msg);
    ImVec2 p((io.DisplaySize.x - sz.x) * 0.5f, 42.0f * sc);
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    dl->AddRectFilled(ImVec2(p.x - 14 * sc, p.y - 7 * sc), ImVec2(p.x + sz.x + 14 * sc, p.y + sz.y + 7 * sc),
                      IM_COL32(22, 12, 14, (int)(220 * alpha)), 8.0f * sc);
    dl->AddRect(ImVec2(p.x - 14 * sc, p.y - 7 * sc), ImVec2(p.x + sz.x + 14 * sc, p.y + sz.y + 7 * sc),
                IM_COL32(220, 68, 80, (int)(210 * alpha)), 8.0f * sc);
    dl->AddText(p, IM_COL32(255, 255, 255, (int)(255 * alpha)), msg);
}

/* ------------------------------------------------------------------ Metal rendering */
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
    if (!g_font_vi_ok) g_lang = 0;
    setup_style();
    if (!ImGui_ImplMetal_Init(dev)) {
        ImGui::DestroyContext();
        return false;
    }
    g_dev = dev;
    g_ready = true;
    g_first_frame_ms = now_ms();
    g_last_frame_ms = g_first_frame_ms;

    aa_log("overlay: ImGui initialised (%lux%lu, pixelFormat=%lu, device=%s)",
           (unsigned long)w, (unsigned long)h, (unsigned long)fmt,
           [[dev name] UTF8String] ?: "?");

    const char *env = getenv("AGENTA_MENU_AUTOOPEN");
    if ((env && env[0] == '1') || aa_flag_file("trainer_menu_open.flag"))
        aa_overlay_set_menu_open(1);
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
        aa_log("overlay: Metal device changed - re-initialising");
        shutdown_imgui_locked();
    }
    if (!g_ready) {
        if (!init_imgui_locked(dev, tw, th, [tex pixelFormat])) {
            aa_log("overlay: ImGui_ImplMetal_Init failed - overlay disabled");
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

    AaSnapshot snap;
    aa_get_snapshot(&snap);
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
static char kAaDrawableKey;

typedef void (*Present1Fn)(id, SEL, id<MTLDrawable>);
typedef void (*Present2Fn)(id, SEL, id<MTLDrawable>, CFTimeInterval);
typedef void (*CommitFn)(id, SEL);

struct HookEntry { Class cls; Method m; IMP orig; };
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
        if (arr[i].m == m) return true;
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
            objc_setAssociatedObject(cmdBuf, &kAaDrawableKey, md, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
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
    id<CAMetalDrawable> drawable = (id<CAMetalDrawable>)objc_getAssociatedObject(self, &kAaDrawableKey);
    if (drawable) {
        objc_setAssociatedObject(self, &kAaDrawableKey, nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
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
        aa_log("overlay: no Metal device found - overlay disabled");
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
                aa_log("overlay: Metal hooked %s (device=%s)", class_getName(cls), [[dev name] UTF8String] ?: "?");
            }
        }
    }
    if (hooked == 0) aa_log("overlay: failed to hook MTLCommandBuffer");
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
            aa_overlay_toggle_menu();
            return;
        }
        if (!cmd && !opt) {
            int handled = 1;
            switch (kc) {
            case 0x7A: aa_feature_toggle(AA_F_FREEZE_TIMER); break; /* F1 */
            case 0x78: aa_action(AA_A_COLLECT_ROOM); break;         /* F2 */
            case 0x63: aa_action(AA_A_KEYS_ROOM); break;            /* F3 */
            case 0x76: aa_action(AA_A_SOLVE_PUZZLES); break;        /* F4 */
            case 0x60: aa_feature_toggle(AA_F_SPEED); break;        /* F5 */
            case 0x61: aa_feature_toggle(AA_F_ESP); break;          /* F6 */
            case 0x62: aa_action(AA_A_OPEN_SKIP); break;            /* F7 */
            case 0x64: aa_action(AA_A_UNLOCK_ALL); break;           /* F8 */
            case 0x65: aa_overlay_toggle_menu(); break;             /* F9 */
            /* F10 (0x6D) intentionally left unconsumed for companion Vietnamese pack */
            case 0x67: aa_overlay_toggle_language(); break;         /* F11 */
            case 0x6F: aa_action(AA_A_DIAG); break;                 /* F12 */
            case 0x72: aa_overlay_toggle_menu(); break;             /* Insert / Help */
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
                    if (in_content) { io.AddMouseButtonEvent(0, true); swallow = true; }
                    break;
                case NSEventTypeLeftMouseUp:
                    mouse_down_any = io.MouseDown[0];
                    io.AddMouseButtonEvent(0, false);
                    swallow = in_content || mouse_down_any;
                    break;
                case NSEventTypeRightMouseDown:
                    if (in_content) { io.AddMouseButtonEvent(1, true); swallow = true; }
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
                    unsigned short kc = [event keyCode];
                    if (kc == 0x6D) break; /* Leave F10 unconsumed for Vietnamese pack */
                    NSEventModifierFlags mods = [event modifierFlags];
                    bool cmd = (mods & NSEventModifierFlagCommand) != 0;
                    ImGuiKey ik = macos_keycode_to_imgui(kc);
                    if (ik != ImGuiKey_None) io.AddKeyEvent(ik, true);
                    if (!cmd) swallow = true;
                    break;
                }
                case NSEventTypeKeyUp: {
                    unsigned short kc = [event keyCode];
                    if (kc == 0x6D) break;
                    ImGuiKey ik = macos_keycode_to_imgui(kc);
                    if (ik != ImGuiKey_None) io.AddKeyEvent(ik, false);
                    break;
                }
                default:
                    break;
                }
            }
        }
        if (swallow) return;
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
        aa_log("overlay: AppKit sendEvent: hooked on %s", class_getName(appCls));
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

extern "C" void aa_overlay_start(void) {
    snprintf(g_ini, sizeof g_ini, "%s/agenta_trainer.ini", aa_dir());
    snprintf(g_imgui_ini, sizeof g_imgui_ini, "%s/agenta_trainer_ui.ini", aa_dir());
    ini_load();
    hook_metal();
    dispatch_async(dispatch_get_main_queue(), ^{ install_appkit_hook(); });
}
