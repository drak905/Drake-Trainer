/*
 *  Disco Elysium macOS Trainer - Dear ImGui in-game Metal overlay (bilingual EN + Tiếng Việt).
 *
 *  Swizzles MTLCommandBuffer presentDrawable:/commit on Metal command buffers and
 *  PlayerApplication sendEvent: on the main thread for F1-F9/F11-F12/Cmd+Shift+M hotkeys
 *  and mouse/keyboard isolation while the menu is open.
 *  F10 is intentionally left unconsumed so the Vietnamese language pack can toggle EN <-> VI.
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
#include "de_trainer.h"

/* ------------------------------------------------------------------ state */
static int32_t g_frames;
static int32_t g_menu_open;
static int32_t g_menu_toggle_req;
static int32_t g_failed;

static bool         g_ready;
static id<MTLDevice> g_dev;
static bool         g_font_vi_ok;
static ImGuiStyle   g_base_style;
static float        g_applied_scale = -1.0f;
static float        g_font_div = 2.0f;
static uint64_t     g_first_frame_ms;
static uint64_t     g_last_frame_ms;

/* persisted settings (disco_trainer.ini) */
static char  g_ini[PATH_MAX];
static char  g_imgui_ini[PATH_MAX];
static int   g_lang = 1;                        /* 1 = Tiếng Việt (default), 0 = English */
static float g_user_scale = 1.0f;
static int   g_hud = 1;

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

/* ------------------------------------------------------------------ time / file / INI */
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
        else if (strcmp(s, "speed_mult_percent") == 0) de_speed_mult_set((float)atoi(eq) / 100.0f);
    }
    fclose(f);
    if (g_user_scale < 0.5f) g_user_scale = 0.5f;
    if (g_user_scale > 2.5f) g_user_scale = 2.5f;
}

static void ini_save_locked(void) {
    FILE *f = fopen(g_ini, "w");
    if (!f) return;
    fprintf(f, "[ui]\nlanguage_vi=%d\nscale_percent=%d\nhud=%d\nspeed_mult_percent=%d\n",
            g_lang ? 1 : 0, (int)(g_user_scale * 100.0f + 0.5f), g_hud ? 1 : 0,
            (int)(de_speed_mult_get() * 100.0f + 0.5f));
    fclose(f);
}

extern "C" void de_overlay_toast(const char *en, const char *vi) {
    if (!en) return;
    MtxGuard lock(&g_toast_mtx);
    snprintf(g_toast_en, sizeof g_toast_en, "%s", en);
    snprintf(g_toast_vi, sizeof g_toast_vi, "%s", vi ? vi : en);
    g_toast_ms = now_ms();
}

extern "C" void de_overlay_toggle_language(void) {
    {
        MtxGuard lock(&g_imgui_mtx);
        if (!g_font_vi_ok) return;
        g_lang = g_lang ? 0 : 1;
        ini_save_locked();
    }
    de_overlay_toast("Menu Language: English", "Ngôn ngữ menu: Tiếng Việt");
}

extern "C" int  de_overlay_lang_vi(void) { return g_lang ? 1 : 0; }
extern "C" int  de_overlay_font_vi_ok(void) { return g_font_vi_ok ? 1 : 0; }
extern "C" long de_overlay_frames(void) { return (long)__atomic_load_n(&g_frames, __ATOMIC_ACQUIRE); }
extern "C" int  de_overlay_menu_open(void) { return __atomic_load_n(&g_menu_open, __ATOMIC_ACQUIRE) ? 1 : 0; }
extern "C" void de_overlay_toggle_menu(void) { __atomic_store_n(&g_menu_toggle_req, 1, __ATOMIC_RELEASE); }
extern "C" void de_overlay_set_menu_open(int open) { __atomic_store_n(&g_menu_open, open ? 1 : 0, __ATOMIC_RELEASE); }

/* ------------------------------------------------------------------ fonts / style */
static bool load_fonts(ImGuiIO &io) {
    static const char *const paths[] = {
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/Supplemental/Tahoma.ttf",
        "/System/Library/Fonts/Supplemental/Georgia.ttf",
        "/System/Library/Fonts/SFNS.ttf",
    };
    static ImVector<ImWchar> glyph_ranges;
    if (glyph_ranges.empty()) {
        static const ImWchar extra_ranges[] = {
            0x2010, 0x2027, /* hyphens, en-dash, em-dash, quotes, ellipsis */
            0x2190, 0x2199, /* arrows */
            0,
        };
        ImFontGlyphRangesBuilder builder;
        builder.AddRanges(io.Fonts->GetGlyphRangesVietnamese());
        builder.AddRanges(extra_ranges);
        builder.BuildRanges(&glyph_ranges);
    }
    for (const char *path : paths) {
        if (!file_exists(path)) continue;
        ImFontConfig cfg;
        cfg.OversampleH = 2;
        cfg.OversampleV = 1;
        ImFont *f = io.Fonts->AddFontFromFileTTF(path, 18.0f * g_font_div, &cfg, glyph_ranges.Data);
        if (f) {
            const char *base = strrchr(path, '/');
            de_log("overlay: font %s loaded (Vietnamese glyphs)", base ? base + 1 : path);
            return true;
        }
    }
    g_font_div = 1.0f;
    io.Fonts->AddFontDefault();
    de_log("overlay: no system font found - ASCII fallback, Vietnamese labels disabled");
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
    const ImVec4 accent(0.88f, 0.42f, 0.18f, 1.0f);
    c[ImGuiCol_WindowBg]         = ImVec4(0.06f, 0.07f, 0.09f, 0.94f);
    c[ImGuiCol_Border]           = ImVec4(0.88f, 0.42f, 0.18f, 0.48f);
    c[ImGuiCol_TitleBg]          = ImVec4(0.11f, 0.09f, 0.08f, 1.0f);
    c[ImGuiCol_TitleBgActive]    = ImVec4(0.32f, 0.16f, 0.10f, 1.0f);
    c[ImGuiCol_FrameBg]          = ImVec4(0.14f, 0.15f, 0.18f, 1.0f);
    c[ImGuiCol_FrameBgHovered]   = ImVec4(0.28f, 0.19f, 0.15f, 1.0f);
    c[ImGuiCol_FrameBgActive]    = ImVec4(0.38f, 0.24f, 0.17f, 1.0f);
    c[ImGuiCol_CheckMark]        = ImVec4(0.95f, 0.68f, 0.22f, 1.0f);
    c[ImGuiCol_SliderGrab]       = accent;
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.98f, 0.62f, 0.30f, 1.0f);
    c[ImGuiCol_Button]           = ImVec4(0.36f, 0.18f, 0.12f, 1.0f);
    c[ImGuiCol_ButtonHovered]    = ImVec4(0.54f, 0.26f, 0.16f, 1.0f);
    c[ImGuiCol_ButtonActive]     = ImVec4(0.72f, 0.34f, 0.18f, 1.0f);
    c[ImGuiCol_Header]           = ImVec4(0.24f, 0.15f, 0.12f, 1.0f);
    c[ImGuiCol_HeaderHovered]    = ImVec4(0.38f, 0.22f, 0.16f, 1.0f);
    c[ImGuiCol_HeaderActive]     = ImVec4(0.50f, 0.28f, 0.18f, 1.0f);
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

/* ------------------------------------------------------------------ widgets */
static void feature_cb(int id, const char *en, const char *vi, const char *hk, const char *tip_en, const char *tip_vi) {
    char buf[200];
    snprintf(buf, sizeof buf, "%s  [%s]###f%d", T(en, vi), hk, id);
    bool v = de_feature_get(id) != 0;
    if (ImGui::Checkbox(buf, &v)) de_feature_set(id, v ? 1 : 0);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", T(tip_en, tip_vi));
}

static void action_btn(const DeSnapshot &s, int id, const char *en, const char *vi, const char *hk,
                       const char *tip_en, const char *tip_vi, bool require_world = true) {
    char buf[200];
    snprintf(buf, sizeof buf, "%s  [%s]###a%d", T(en, vi), hk, id);
    bool dis = (!s.have_game) || (require_world && !s.in_world);
    ImGui::BeginDisabled(dis);
    bool pressed = ImGui::Button(buf, ImVec2(-1.0f, 0.0f));
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", T(tip_en, tip_vi));
    if (pressed) de_action(id);
}

static const char *const KIND_EN[DE_K_COUNT] = { "Containers", "Interactables", "Orbs" };
static const char *const KIND_VI[DE_K_COUNT] = { "Hòm/Đồ", "Điểm tương tác", "Suy nghĩ" };
static const ImU32 KIND_COL[DE_K_COUNT] = {
    IM_COL32(245, 197, 66, 255),  /* Gold for loot containers */
    IM_COL32(56, 189, 248, 255),  /* Cyan for doors/items/NPCs */
    IM_COL32(192, 132, 252, 255)  /* Violet for thought orbs */
};

static void draw_menu(const DeSnapshot &s, float sc) {
    ImGui::SetNextWindowPos(ImVec2(40.0f * sc, 55.0f * sc), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(470.0f * sc, 0.0f), ImVec2(760.0f * sc, 1e9f));
    bool open = true;
    char title[112];
    snprintf(title, sizeof title, "%s v%s (macOS)###de_trainer_main",
             T("Disco Elysium Trainer", "Trainer Disco Elysium"), DE_TRAINER_VERSION);
    if (!ImGui::Begin(title, &open, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::End();
        if (!open) de_overlay_set_menu_open(0);
        return;
    }

    if (!s.have_game) {
        ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.30f, 1.0f), "%s",
                           T("Initializing IL2CPP runtime...", "Đang khởi tạo IL2CPP..."));
    } else if (!s.in_world) {
        ImGui::TextColored(ImVec4(0.95f, 0.75f, 0.30f, 1.0f), "%s",
                           T("Main Menu — start or load a save to inspect character stats.",
                             "Menu chính — hãy vào game hoặc tải save để xem chỉ số nhân vật."));
        ImGui::TextDisabled("%s %d/%d", T("Hooks ready:", "Hook sẵn sàng:"), s.hooks_ok, s.hooks_total);
    } else {
        ImGui::Text("%s %.0f   %s %.0f   |   %s %.2f   |   %s %d   %s %d (XP %d)",
                    T("HP:", "Sinh lực:"), s.health_cur,
                    T("Morale:", "Tinh thần:"), s.morale_cur,
                    T("Réal:", "Réal:"), (double)s.real_cents / 100.0,
                    T("SP:", "Điểm KN:"), s.skill_points,
                    T("Lv:", "Cấp:"), s.level, s.xp_amount);
        ImGui::TextDisabled("%s %d / %d   |   %s %.1f / %.1f",
                            T("Healing Charges (HP/MP):", "Số lần hồi (HP/MP):"),
                            s.heal_end_charges, s.heal_vol_charges,
                            T("Walk/Run:", "Đi/Chạy:"), s.walk_speed, s.run_speed);
    }
    ImGui::Spacing();

    if (ImGui::CollapsingHeader(T("Survival & Cheats", "Sinh tồn & Hồi phục"), ImGuiTreeNodeFlags_DefaultOpen)) {
        feature_cb(DE_F_GOD, "God Mode (No HP/Morale Damage)", "Bất tử (Không mất Sinh lực & Tinh thần)", "F1",
                   "Blocks all damage to Health and Morale and keeps both topped off automatically.",
                   "Chặn mọi sát thương Sinh lực & Tinh thần và tự động hồi đầy.");
        action_btn(s, DE_A_HEAL_THOUGHTS, "Full Heal & Instant Finish Thoughts", "Hồi đầy & Xong ngay Suy nghĩ", "F8",
                   "Restores Health & Morale and completes any thoughts currently researching in Thought Cabinet.",
                   "Hồi đầy Sinh lực & Tinh thần và hoàn thành ngay các suy nghĩ đang nghiên cứu.");
    }

    if (ImGui::CollapsingHeader(T("Money, Items & Skills", "Tiền, Vật phẩm & Kỹ năng"), ImGuiTreeNodeFlags_DefaultOpen)) {
        action_btn(s, DE_A_ADD_MONEY, "Add +100.00 Réal", "Thêm +100.00 Réal", "F2",
                   "Adds 100.00 Réal (+10000 cents) cleanly via PlayerCharacter.set_Money.",
                   "Cộng thêm 100.00 Réal qua hàm PlayerCharacter.set_Money.");
        feature_cb(DE_F_UNLIM_MONEY_ITEMS, "Unlimited Money & Healing Items", "Tiền & Thuốc hồi phục vô hạn", "F3",
                   "Keeps Réal >= 9,999.00, keeps HP/Morale healing charges >= 9, and prevents consumable loss.",
                   "Giữ Réal >= 9,999.00, thuốc hồi Sinh lực/Tinh thần >= 9 và không hao vật phẩm dùng.");
        action_btn(s, DE_A_ADD_SP_XP, "Add +5 Skill Points & +500 XP", "Thêm +5 Điểm KN & +500 XP", "F4",
                   "Adds +5 Skill Points and +500 XP and invokes HandleLevelUp.",
                   "Thêm +5 Điểm kỹ năng và +500 XP.");
        feature_cb(DE_F_ALWAYS_PASS, "Always Pass Skill Checks", "Luôn thành công Kiểm tra kỹ năng", "F6",
                   "Forces White, Red, and Passive skill check rolls to succeed.",
                   "Ép mọi lần tung xúc xắc (White/Red/Passive Check) thành công.");
    }

    if (ImGui::CollapsingHeader(T("Exploration & Map", "Di chuyển & Bản đồ"), ImGuiTreeNodeFlags_DefaultOpen)) {
        feature_cb(DE_F_SPEED2X, "Character Move Speed x2", "Tốc độ di chuyển x2", "F5",
                   "Multiplies CharacterNavigator walkSpeed/runSpeed cleanly; off restores normal speed.",
                   "Nhân tốc độ đi/chạy của nhân vật; tắt để trả về mặc định.");
        float sm = de_speed_mult_get();
        ImGui::SetNextItemWidth(170.0f * sc);
        if (ImGui::SliderFloat(T("Speed multiplier", "Hệ số tốc độ"), &sm, 1.0f, 4.0f, "%.1fx"))
            de_speed_mult_set(sm);
        if (ImGui::IsItemDeactivatedAfterEdit()) { MtxGuard l(&g_imgui_mtx); ini_save_locked(); }

        feature_cb(DE_F_SHOW_ITEMS, "Show All Items & Interactables on Map", "Hiện mọi Vật phẩm & Điểm tương tác", "F7",
                   "Activates area-wide object highlights and draws world-to-screen tags on containers, items & orbs.",
                   "Bật viền sáng mọi vật thể và vẽ nhãn vị trí hòm đồ, vật phẩm, điểm suy nghĩ.");
    }

    ImGui::Spacing();
    ImGui::TextDisabled("%s", T("Note: Disco Elysium has no jump mechanic; jump cheats are not faked.",
                                "Lưu ý: Disco Elysium không có cơ chế nhảy, nên không làm giả cheat nhảy."));

    if (ImGui::CollapsingHeader(T("Settings & Shortcuts", "Cài đặt & Phím tắt"))) {
        if (g_font_vi_ok) {
            int lang = g_lang;
            ImGui::SetNextItemWidth(170.0f * sc);
            if (ImGui::Combo(T("Menu Language  [F11]", "Ngôn ngữ menu  [F11]"), &lang, "English\0Tiếng Việt\0")) {
                g_lang = lang;
                ini_save_locked();
            }
        }
        float us = g_user_scale;
        ImGui::SetNextItemWidth(170.0f * sc);
        if (ImGui::SliderFloat(T("UI Scale", "Cỡ chữ giao diện"), &us, 0.6f, 2.0f, "%.2f")) g_user_scale = us;
        if (ImGui::IsItemDeactivatedAfterEdit()) ini_save_locked();
        bool hud = g_hud != 0;
        if (ImGui::Checkbox(T("Show active status strip", "Hiện thanh trạng thái trên màn hình"), &hud)) {
            g_hud = hud ? 1 : 0;
            ini_save_locked();
        }
        action_btn(s, DE_A_DIAG, "Write diagnostics & selftest JSON", "Ghi log & JSON chẩn đoán", "F12",
                   "Writes live state & hook report to disco_trainer_selftest.json.",
                   "Ghi trạng thái hiện tại và hook ra disco_trainer_selftest.json.", false);
    }

    ImGui::Spacing();
    ImGui::TextDisabled("%s", T("F9 / Cmd+Shift+M / Insert: Menu   |   F10: Game EN/VI   |   F11: Menu EN/VI",
                                "F9 / Cmd+Shift+M / Insert: Menu   |   F10: Việt hóa Game   |   F11: Menu VI/EN"));
    ImGui::TextDisabled("hooks %d/%d   ticks %ld   frames %ld   dmg_blk %ld   pass %ld",
                        s.hooks_ok, s.hooks_total, s.ticks, de_overlay_frames(), s.dmg_blocked, s.checks_forced);
    ImGui::End();
    if (!open) de_overlay_set_menu_open(0);
}

static void draw_markers(const DeSnapshot &s, float sc) {
    if (!s.toggles[DE_F_SHOW_ITEMS] || s.n_markers <= 0 || s.cam_w < 1.0f || s.cam_h < 1.0f) return;
    ImGuiIO &io = ImGui::GetIO();
    float kx = io.DisplaySize.x / s.cam_w, ky = io.DisplaySize.y / s.cam_h;
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    for (int i = 0; i < s.n_markers; i++) {
        const DeMarker &m = s.markers[i];
        ImVec2 p(m.x * kx, (s.cam_h - m.y) * ky);
        float mg = 14.0f * sc;
        if (p.x < mg || p.y < mg || p.x > io.DisplaySize.x - mg || p.y > io.DisplaySize.y - mg) continue;
        float r = 5.5f * sc;
        ImU32 col = KIND_COL[m.kind < DE_K_COUNT ? m.kind : 0];
        dl->AddCircleFilled(p, r + 1.5f * sc, IM_COL32(0, 0, 0, 180), 14);
        dl->AddCircleFilled(p, r, col, 14);
        if (m.label[0]) {
            ImVec2 lp(p.x + 8.0f * sc, p.y - 7.0f * sc);
            ImVec2 sz = ImGui::CalcTextSize(m.label);
            dl->AddRectFilled(ImVec2(lp.x - 3 * sc, lp.y - 1 * sc), ImVec2(lp.x + sz.x + 3 * sc, lp.y + sz.y + 1 * sc),
                              IM_COL32(10, 12, 16, 175), 3.0f * sc);
            dl->AddText(lp, col, m.label);
        }
    }
}

static void draw_hud(const DeSnapshot &s, float sc) {
    static const char *const en[DE_F_COUNT] = { "God", "Unlim Money/Heal", "Speed", "Pass Checks", "Show Items" };
    static const char *const vi[DE_F_COUNT] = { "Bất tử", "Tiền/Thuốc vô hạn", "Chạy nhanh", "Luôn thành công", "Hiện vật phẩm" };
    char line[320];
    line[0] = '\0';
    int any = 0;
    for (int i = 0; i < DE_F_COUNT; i++) {
        if (!s.toggles[i]) continue;
        size_t n = strlen(line);
        snprintf(line + n, sizeof line - n, "%s%s", any ? "  |  " : "", T(en[i], vi[i]));
        any = 1;
    }
    if (s.toggles[DE_F_SHOW_ITEMS]) {
        size_t n = strlen(line);
        snprintf(line + n, sizeof line - n, "  (%s:%d %s:%d %s:%d)",
                 T(KIND_EN[0], KIND_VI[0]), s.marker_counts[0],
                 T(KIND_EN[1], KIND_VI[1]), s.marker_counts[1],
                 T(KIND_EN[2], KIND_VI[2]), s.marker_counts[2]);
    }
    char hint[220];
    hint[0] = '\0';
    uint64_t since = g_first_frame_ms ? (now_ms() - g_first_frame_ms) : 0;
    if (since > 1500 && since < 16000) {
        snprintf(hint, sizeof hint, "%s v%s — %s",
                 T("Disco Elysium Trainer", "Trainer Disco Elysium"), DE_TRAINER_VERSION,
                 T("F9 or Cmd+Shift+M: Menu | F10: Game VI/EN | F11: Menu VI/EN",
                   "F9 hoặc Cmd+Shift+M: Mở menu | F10: Game VI/EN | F11: Menu VI/EN"));
    }
    ImDrawList *dl = ImGui::GetForegroundDrawList();
    float x = 14.0f * sc, y = 10.0f * sc;
    if (g_hud && any) {
        char full[420];
        snprintf(full, sizeof full, "TRAINER: %s", line);
        ImVec2 sz = ImGui::CalcTextSize(full);
        dl->AddRectFilled(ImVec2(x - 6 * sc, y - 3 * sc), ImVec2(x + sz.x + 6 * sc, y + sz.y + 3 * sc),
                          IM_COL32(10, 12, 16, 175), 4.0f * sc);
        dl->AddText(ImVec2(x, y), IM_COL32(245, 197, 66, 255), full);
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
                      IM_COL32(20, 14, 12, (int)(220 * alpha)), 8.0f * sc);
    dl->AddRect(ImVec2(p.x - 14 * sc, p.y - 7 * sc), ImVec2(p.x + sz.x + 14 * sc, p.y + sz.y + 7 * sc),
                IM_COL32(225, 110, 48, (int)(210 * alpha)), 8.0f * sc);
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

    de_log("overlay: ImGui Metal ready (%lux%lu fmt=%lu dev=%s)",
           (unsigned long)w, (unsigned long)h, (unsigned long)fmt,
           [[dev name] UTF8String] ?: "?");

    const char *env = getenv("DISCO_MENU_AUTOOPEN");
    if (env && env[0] == '1') de_overlay_set_menu_open(1);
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

    if (g_ready && dev != g_dev) shutdown_imgui_locked();
    if (!g_ready) {
        if (!init_imgui_locked(dev, tw, th, [tex pixelFormat])) {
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

    DeSnapshot snap;
    de_get_snapshot(&snap);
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
static char kDeDrawableKey;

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
            objc_setAssociatedObject(cmdBuf, &kDeDrawableKey, md, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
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
    id<CAMetalDrawable> drawable = (id<CAMetalDrawable>)objc_getAssociatedObject(self, &kDeDrawableKey);
    if (drawable) {
        objc_setAssociatedObject(self, &kDeDrawableKey, nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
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
        de_log("overlay: no Metal device found - overlay disabled");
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
                de_log("overlay: Metal hooked %s (%s)", class_getName(cls), [[dev name] UTF8String] ?: "?");
            }
        }
    }
    if (hooked == 0) de_log("overlay: failed to hook MTLCommandBuffer");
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
            de_overlay_toggle_menu();
            return;
        }
        if (!cmd && !opt) {
            int handled = 1;
            switch (kc) {
            case 0x7A: de_feature_toggle(DE_F_GOD); break;               /* F1 */
            case 0x78: de_action(DE_A_ADD_MONEY); break;                 /* F2 */
            case 0x63: de_feature_toggle(DE_F_UNLIM_MONEY_ITEMS); break; /* F3 */
            case 0x76: de_action(DE_A_ADD_SP_XP); break;                 /* F4 */
            case 0x60: de_feature_toggle(DE_F_SPEED2X); break;           /* F5 */
            case 0x61: de_feature_toggle(DE_F_ALWAYS_PASS); break;       /* F6 */
            case 0x62: de_feature_toggle(DE_F_SHOW_ITEMS); break;        /* F7 */
            case 0x64: de_action(DE_A_HEAL_THOUGHTS); break;             /* F8 */
            case 0x65: de_overlay_toggle_menu(); break;                  /* F9 */
            case 0x67: de_overlay_toggle_language(); break;              /* F11 */
            case 0x6F: de_action(DE_A_DIAG); break;                      /* F12 */
            case 0x72: de_overlay_toggle_menu(); break;                  /* Insert / Help */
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
                    if (in_content && [event buttonNumber] == 2) { io.AddMouseButtonEvent(2, true); swallow = true; }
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
        de_log("overlay: AppKit sendEvent: hooked on %s", class_getName(appCls));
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

extern "C" void de_overlay_start(void) {
    snprintf(g_ini, sizeof g_ini, "%s/disco_trainer.ini", de_dir());
    snprintf(g_imgui_ini, sizeof g_imgui_ini, "%s/disco_trainer_ui.ini", de_dir());
    ini_load();
    hook_metal();
    dispatch_async(dispatch_get_main_queue(), ^{ install_appkit_hook(); });
}
