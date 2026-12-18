/*
 *  Agent A: A Puzzle in Disguise - macOS game logic (Unity 6000.3.26f1 IL2CPP, metadata v39).
 *
 *  Agent A is a static-camera point-and-click spy puzzle game:
 *  - No player HP / Damage / Death (no God Mode)
 *  - No currency / money / shop (no Add Money / Unlimited Money)
 *  - No jump / free character locomotion (no Unlimited Jump)
 *
 *  All IL2CPP classes, fields, and methods are resolved by name at runtime.
 *  The main-thread tick swaps MethodInfo->methodPointer (slot[0]) on AppDelegate.Update(0)
 *  so no code page patching is ever needed.
 */
#include <limits.h>
#include <math.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "aa_trainer.h"

#define STATE_NONE                  0
#define STATE_HIDDEN               10
#define COLLECTABLE_STATE_NORMAL   20
#define COLLECTABLE_STATE_LOCKED   25
#define COLLECTABLE_STATE_COLLECTED 30
#define PUZZLE_STATE_NORMAL        20
#define PUZZLE_STATE_LOCKED        30
#define PUZZLE_STATE_COMPLETED     40
#define PORTAL_STATE_CLOSED        20
#define PORTAL_STATE_LOCKED        30
#define PORTAL_STATE_OPEN          40
#define SIMPLE_STATE_NORMAL        20
#define SIMPLE_STATE_LOCKED        30
#define SIMPLE_STATE_ACTIVATED     40
#define MISSION_STATE_COMPLETED     3
#define MAX_MISSION_TYPE           13
#define MAX_ACHIEVEMENT_TYPE       31

/* ------------------------------------------------------------------ state */
static int32_t g_f[AA_F_COUNT];
static int32_t g_q[AA_A_COUNT];
static int32_t g_fx[AA_F_COUNT];
static int32_t g_have;
static long    g_ticks;
static long    g_hooks_ok;
static long    g_hooks_total = 1;
static void   *g_app;                           /* AppDelegate instance */
static float   g_speed_mult = 2.0f;
static float   g_ts_applied;                    /* value written to Time.timeScale (0 = none) */

static int      g_selftest_mode;
static int      g_selftest_stage;
static uint64_t g_start_ms;
static uint64_t g_last_cmd_ms;
static uint64_t g_last_selftest_ms;

static pthread_mutex_t g_snap_mtx = PTHREAD_MUTEX_INITIALIZER;
static AaSnapshot g_snap;

/* Portal original transition duration cache for Instant Transitions toggle */
#define MAX_PORTAL_CACHE 64
typedef struct PortalTransOrig {
    Il2CppObject *ptr;
    float d[5];
} PortalTransOrig;
static PortalTransOrig g_portal_cache[MAX_PORTAL_CACHE];
static int g_portal_cache_n;
static int g_portal_cache_scene = -999;
static int g_instant_applied;

/* IL2CPP class/method/field handles */
static Il2CppClass *c_app, *c_appcore_complete, *c_appcore, *c_userdata, *c_gamedata,
    *c_scenebase, *c_sceneobj, *c_collectable, *c_puzzle, *c_portal, *c_simple,
    *c_gamecam, *c_serprefs, *c_time, *c_object, *c_camera, *c_component, *c_transform,
    *c_enum, *c_ach_type, *c_chapter, *c_scene_type, *c_col_type, *c_puz_type,
    *c_por_type, *c_sim_type, *c_appstate_game, *c_reset_type;

static Il2CppMethodInfo
    *m_app_get_start_scene, *m_app_get_state, *m_app_get_play_dur, *m_app_set_play_dur,
    *m_app_get_vid_playing, *m_app_vid_complete, *m_app_mission_changed, *m_app_set_state,
    *m_ac_get_inst, *m_ac_get_app, *m_ac_get_cur_scene, *m_ac_load_scene, *m_ac_ach_completed,
    *m_appcore_paused,
    *m_ud_get_gd,
    *m_gd_get_chapter, *m_gd_get_scene, *m_gd_set_scene, *m_gd_set_override_portal, *m_gd_set_override_back,
    *m_gd_get_play_secs, *m_gd_set_play_secs,
    *m_gd_set_col_state, *m_gd_get_col_state, *m_gd_set_col_used, *m_gd_set_mission,
    *m_sb_get_scene_type, *m_sb_refresh_inv, *m_sb_check_auto, *m_sb_objs_changed,
    *m_sb_get_cutscene, *m_sb_cutscene_ended,
    *m_so_focus_pt, *m_so_input_enabled, *m_so_col_type, *m_so_por_type,
    *m_so_puz_type, *m_so_sim_type, *m_so_get_state, *m_so_valid_state,
    *m_col_get_state, *m_col_set_state, *m_col_get_inv_name, *m_col_is_ignored,
    *m_puz_get_state, *m_puz_set_state,
    *m_por_get_state, *m_por_set_state,
    *m_sim_get_state, *m_sim_set_state,
    *m_gc_get_cam,
    *m_sp_load_chapter,
    *m_time_get_ts, *m_time_set_ts,
    *m_obj_find_by_type,
    *m_cam_main, *m_cam_w2s, *m_cam_pw, *m_cam_ph,
    *m_comp_transform, *m_trans_pos,
    *m_enum_tostring;

static size_t off_app_gamecam, off_app_serprefs;
static size_t off_col_unlocks_with, off_puz_unlocks_with, off_por_unlocks_with, off_sim_unlocks_with;
static size_t off_por_trans[5];

static int g_find_objs_argc;
static int g_play_secs_is_float;
static int g_play_dur_is_float = 1;
static int g_ach_param_is_ref;

/* ------------------------------------------------------------------ time & helpers */
static uint64_t now_ms(void) {
    return clock_gettime_nsec_np(CLOCK_UPTIME_RAW) / 1000000ULL;
}

static Il2CppClass *find_nested(Il2CppClass *parent, const char *name) {
    if (!parent || !name) return NULL;
    void *it = NULL;
    Il2CppClass *nt;
    while ((nt = il2cpp_class_get_nested_types(parent, &it)) != NULL) {
        const char *nm = il2cpp_class_get_name(nt);
        if (nm && strcmp(nm, name) == 0) return nt;
    }
    return NULL;
}

static Il2CppMethodInfo *M(Il2CppClass *c, const char *name, int argc) {
    for (Il2CppClass *cur = c; cur; cur = il2cpp_class_get_parent(cur)) {
        Il2CppMethodInfo *m = il2cpp_class_get_method_from_name(cur, name, argc);
        if (m) return m;
    }
    return NULL;
}

static Il2CppFieldInfo *F(Il2CppClass *c, const char *name) {
    for (Il2CppClass *cur = c; cur; cur = il2cpp_class_get_parent(cur)) {
        Il2CppFieldInfo *f = il2cpp_class_get_field_from_name(cur, name);
        if (f) return f;
    }
    return NULL;
}

static Il2CppObject *inv(Il2CppMethodInfo *m, void *obj, void **args) {
    if (!m) return NULL;
    Il2CppObject *exc = NULL;
    Il2CppObject *r = il2cpp_runtime_invoke(m, obj, args, &exc);
    if (exc) {
        static int32_t n;
        if (__atomic_add_fetch(&n, 1, __ATOMIC_ACQ_REL) <= 25)
            aa_log("invoke %s raised a managed exception", il2cpp_method_get_name(m));
        return NULL;
    }
    return r;
}

static int   unbox_i(Il2CppObject *o, int def)   { return o ? *(int32_t *)il2cpp_object_unbox(o) : def; }
static int   unbox_b(Il2CppObject *o, int def)   { return o ? (*(uint8_t *)il2cpp_object_unbox(o) != 0) : def; }
static float unbox_f(Il2CppObject *o, float def) { return o ? *(float *)il2cpp_object_unbox(o) : def; }

static int type_name_is(const Il2CppType *t, const char *target) {
    if (!t || !target) return 0;
    char *tn = il2cpp_type_get_name(t);
    int eq = (tn && strcmp(tn, target) == 0);
    if (tn) il2cpp_free(tn);
    return eq;
}

static void il2cpp_str_to_utf8(Il2CppObject *s, char *out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (!s) return;
    int32_t len = il2cpp_string_length(s);
    uint16_t *ch = il2cpp_string_chars(s);
    if (!ch || len <= 0) return;
    size_t pos = 0;
    for (int32_t i = 0; i < len && pos + 4 < cap; i++) {
        uint32_t cp = ch[i];
        if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < len) {
            uint16_t lo = ch[i + 1];
            if (lo >= 0xDC00 && lo <= 0xDFFF) {
                cp = 0x10000 + (((cp - 0xD800) << 10) | (lo - 0xDC00));
                i++;
            }
        }
        if (cp < 0x80) {
            out[pos++] = (char)cp;
        } else if (cp < 0x800) {
            out[pos++] = (char)(0xC0 | (cp >> 6));
            out[pos++] = (char)(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out[pos++] = (char)(0xE0 | (cp >> 12));
            out[pos++] = (char)(0x80 | ((cp >> 6) & 0x3F));
            out[pos++] = (char)(0x80 | (cp & 0x3F));
        } else {
            out[pos++] = (char)(0xF0 | (cp >> 18));
            out[pos++] = (char)(0x80 | ((cp >> 12) & 0x3F));
            out[pos++] = (char)(0x80 | ((cp >> 6) & 0x3F));
            out[pos++] = (char)(0x80 | (cp & 0x3F));
        }
    }
    out[pos] = '\0';
}

static void enum_to_str(Il2CppClass *ec, int32_t val, char *out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (!ec || !m_enum_tostring) return;
    int32_t tmp = val;
    Il2CppObject *box = il2cpp_value_box(ec, &tmp);
    Il2CppObject *s = box ? inv(m_enum_tostring, box, NULL) : NULL;
    if (s) il2cpp_str_to_utf8(s, out, cap);
}

static void clean_enum_label(const char *raw, char *out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (!raw || !raw[0]) return;
    /* Strip redundant room prefix up to first '_' if meaningful suffix follows */
    const char *us = strchr(raw, '_');
    const char *src = (us && us[1] != '\0') ? (us + 1) : raw;
    size_t pos = 0;
    for (size_t i = 0; src[i] && pos + 2 < cap; i++) {
        char c = src[i];
        if (c == '_') {
            out[pos++] = ' ';
            continue;
        }
        if (i > 0 && (c >= 'A' && c <= 'Z') && (src[i - 1] >= 'a' && src[i - 1] <= 'z')) {
            out[pos++] = ' ';
        }
        out[pos++] = c;
    }
    out[pos] = '\0';
}

static void *get_app_core(void) { return inv(m_ac_get_inst, NULL, NULL); }
static void *get_cur_scene(void) {
    void *ac = get_app_core();
    return ac ? inv(m_ac_get_cur_scene, ac, NULL) : NULL;
}
static void *get_game_data(void) { return inv(m_ud_get_gd, NULL, NULL); }

static Il2CppArray *find_objects(Il2CppClass *c, uint32_t *n) {
    *n = 0;
    if (!c || !m_obj_find_by_type) return NULL;
    Il2CppObject *t = il2cpp_type_get_object(il2cpp_class_get_type(c));
    Il2CppObject *arr = NULL;
    if (g_find_objs_argc == 3) {
        int32_t inactive = 0; /* FindObjectsInactive.Exclude */
        int32_t sort = 0;     /* FindObjectsSortMode.None */
        void *a[3] = { t, &inactive, &sort };
        arr = inv(m_obj_find_by_type, NULL, a);
    } else if (g_find_objs_argc == 2) {
        int32_t sort = 0;     /* FindObjectsSortMode.None */
        void *a[2] = { t, &sort };
        arr = inv(m_obj_find_by_type, NULL, a);
    } else {
        void *a[1] = { t };
        arr = inv(m_obj_find_by_type, NULL, a);
    }
    if (!arr) return NULL;
    *n = il2cpp_array_length((Il2CppArray *)arr);
    return (Il2CppArray *)arr;
}
#define ARR(a, i) (((Il2CppObject **)((char *)(a) + AA_ARRAY_DATA_OFFSET))[i])

static int is_ignored_collectable(int32_t ctype) {
    if (ctype <= 0) return 1;
    if (!m_col_is_ignored) return 0;
    void *a[1] = { &ctype };
    return unbox_b(inv(m_col_is_ignored, NULL, a), 0);
}

static void get_inventory_name(int32_t ctype, char *out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (ctype <= 0 || !m_col_get_inv_name) return;
    void *a[1] = { &ctype };
    Il2CppObject *s = inv(m_col_get_inv_name, NULL, a);
    if (s) il2cpp_str_to_utf8(s, out, cap);
}

static void refresh_inventory(void *cur_scene) {
    if (!cur_scene || !m_sb_refresh_inv) return;
    int32_t zero = 0;
    void *a[1] = { &zero };
    inv(m_sb_refresh_inv, cur_scene, a);
}

static void notify_scene_changed(void *cur_scene) {
    if (!cur_scene) return;
    if (m_sb_check_auto) inv(m_sb_check_auto, cur_scene, NULL);
    if (m_sb_objs_changed) inv(m_sb_objs_changed, cur_scene, NULL);
}

static void set_total_play_seconds(void *gd, int32_t secs) {
    if (!gd || !m_gd_set_play_secs) return;
    if (g_play_secs_is_float) {
        float fv = (float)secs;
        void *a[1] = { &fv };
        inv(m_gd_set_play_secs, gd, a);
    } else {
        void *a[1] = { &secs };
        inv(m_gd_set_play_secs, gd, a);
    }
}

static int get_total_play_seconds(void *gd) {
    if (!gd || !m_gd_get_play_secs) return 0;
    Il2CppObject *r = inv(m_gd_get_play_secs, gd, NULL);
    if (!r) return 0;
    return g_play_secs_is_float ? (int)unbox_f(r, 0.0f) : unbox_i(r, 0);
}

static void set_total_play_duration(float secs) {
    if (!g_app || !m_app_set_play_dur) return;
    if (g_play_dur_is_float) {
        void *a[1] = { &secs };
        inv(m_app_set_play_dur, g_app, a);
    } else {
        double dv = (double)secs;
        void *a[1] = { &dv };
        inv(m_app_set_play_dur, g_app, a);
    }
}

static float get_total_play_duration(void) {
    if (!g_app || !m_app_get_play_dur) return 0.0f;
    Il2CppObject *r = inv(m_app_get_play_dur, g_app, NULL);
    if (!r) return 0.0f;
    if (g_play_dur_is_float) return unbox_f(r, 0.0f);
    return (float)(*(double *)il2cpp_object_unbox(r));
}

/* ------------------------------------------------------------------ one-shot actions */
static void act_collect_room(void) {
    void *cur_scene = get_cur_scene();
    void *gd = get_game_data();
    if (!cur_scene) {
        aa_log("collect_room: no CurrentScene");
        aa_overlay_toast("Enter a room first", "Hãy vào một phòng chơi trước");
        return;
    }
    uint32_t n = 0;
    Il2CppArray *arr = find_objects(c_collectable, &n);
    int collected = 0;
    for (uint32_t i = 0; arr && i < n; i++) {
        Il2CppObject *col = ARR(arr, i);
        if (!col) continue;
        if (m_so_valid_state && !unbox_b(inv(m_so_valid_state, col, NULL), 1)) continue;
        int32_t ctype = unbox_i(inv(m_so_col_type, col, NULL), 0);
        if (is_ignored_collectable(ctype)) continue;
        int st = unbox_i(inv(m_col_get_state, col, NULL), 0);
        if (st != COLLECTABLE_STATE_NORMAL && st != COLLECTABLE_STATE_LOCKED) continue;
        int32_t v = COLLECTABLE_STATE_COLLECTED;
        void *a[1] = { &v };
        inv(m_col_set_state, col, a);
        if (gd && m_gd_set_col_state) {
            void *b[2] = { &ctype, &v };
            inv(m_gd_set_col_state, gd, b);
        }
        collected++;
    }
    refresh_inventory(cur_scene);
    notify_scene_changed(cur_scene);
    aa_log("collect_room: scanned=%u collected=%d", n, collected);
    char en[96], vi[96];
    snprintf(en, sizeof en, "Collected %d item(s) in room", collected);
    snprintf(vi, sizeof vi, "Đã nhặt %d vật phẩm trong phòng", collected);
    aa_overlay_toast(en, vi);
}

static void give_collectable_to_inv(void *gd, int32_t ctype) {
    if (!gd || is_ignored_collectable(ctype)) return;
    int32_t st = COLLECTABLE_STATE_COLLECTED;
    int32_t zero = 0;
    if (m_gd_set_col_state) {
        void *a[2] = { &ctype, &st };
        inv(m_gd_set_col_state, gd, a);
    }
    if (m_gd_set_col_used) {
        void *b[2] = { &ctype, &zero };
        inv(m_gd_set_col_used, gd, b);
    }
}

static size_t unlocks_with_offset_for_kind(int kind) {
    switch (kind) {
    case AA_K_COLLECTABLE: return off_col_unlocks_with;
    case AA_K_PUZZLE:      return off_puz_unlocks_with;
    case AA_K_PORTAL:      return off_por_unlocks_with;
    case AA_K_SIMPLE:      return off_sim_unlocks_with;
    default:               return 0;
    }
}

static size_t unlocks_with_offset_for_obj(Il2CppObject *so) {
    if (!so) return 0;
    Il2CppClass *cls = il2cpp_object_get_class(so);
    if (!cls) return 0;
    if (c_simple && (cls == c_simple || il2cpp_class_is_subclass_of(cls, c_simple, 0))) return off_sim_unlocks_with;
    if (c_portal && (cls == c_portal || il2cpp_class_is_subclass_of(cls, c_portal, 0))) return off_por_unlocks_with;
    if (c_puzzle && (cls == c_puzzle || il2cpp_class_is_subclass_of(cls, c_puzzle, 0))) return off_puz_unlocks_with;
    if (c_collectable && (cls == c_collectable || il2cpp_class_is_subclass_of(cls, c_collectable, 0))) return off_col_unlocks_with;
    return 0;
}

static void act_keys_room(void) {
    void *cur_scene = get_cur_scene();
    void *gd = get_game_data();
    if (!cur_scene || !gd) {
        aa_log("keys_room: missing scene or game data");
        aa_overlay_toast("Enter a room with a loaded save first", "Hãy vào một phòng chơi trước");
        return;
    }
    uint32_t n = 0;
    Il2CppArray *arr = find_objects(c_sceneobj, &n);
    int32_t given_types[64];
    int ngiven = 0;

    /* Pass 1: objects not yet opened/activated/completed; fallback pass 2: any matching object */
    for (int pass = 0; pass < 2 && ngiven == 0; pass++) {
        for (uint32_t i = 0; arr && i < n; i++) {
            Il2CppObject *so = ARR(arr, i);
            if (!so) continue;
            size_t off_uw = unlocks_with_offset_for_obj(so);
            if (!off_uw) continue;
            if (pass == 0 && m_so_valid_state && !unbox_b(inv(m_so_valid_state, so, NULL), 1))
                continue;
            int st = m_so_get_state ? unbox_i(inv(m_so_get_state, so, NULL), 0) : 0;
            if (pass == 0 && (st == PORTAL_STATE_OPEN || st == COLLECTABLE_STATE_COLLECTED))
                continue;
            int32_t req = 0;
            memcpy(&req, (char *)so + off_uw, sizeof req);
            if (is_ignored_collectable(req)) continue;

            int dup = 0;
            for (int j = 0; j < ngiven; j++) {
                if (given_types[j] == req) { dup = 1; break; }
            }
            if (dup) continue;

            give_collectable_to_inv(gd, req);
            if (ngiven < 64) given_types[ngiven++] = req;
        }
    }
    refresh_inventory(cur_scene);
    aa_log("keys_room: scanned=%u granted=%d", n, ngiven);
    char en[96], vi[96];
    snprintf(en, sizeof en, "Granted %d key/item(s) for room", ngiven);
    snprintf(vi, sizeof vi, "Đã nhận %d chìa khóa/vật phẩm cần cho phòng", ngiven);
    aa_overlay_toast(en, vi);
}

static void act_all_items(void) {
    void *gd = get_game_data();
    void *cur_scene = get_cur_scene();
    if (!gd) {
        aa_overlay_toast("Load or start a game first", "Hãy bắt đầu game hoặc tải save trước");
        return;
    }
    int count = 0;
    if (c_col_type) {
        void *it = NULL;
        Il2CppFieldInfo *fi;
        while ((fi = il2cpp_class_get_fields(c_col_type, &it)) != NULL) {
            if (!(il2cpp_field_get_flags(fi) & 0x40)) continue;
            int64_t raw = 0;
            il2cpp_field_static_get_value(fi, &raw);
            int32_t c = (int32_t)raw;
            if (c <= 0 || is_ignored_collectable(c)) continue;
            give_collectable_to_inv(gd, c);
            count++;
        }
    }
    refresh_inventory(cur_scene);
    aa_log("all_items: granted %d non-ignored collectables", count);
    char en[64], vi[64];
    snprintf(en, sizeof en, "Granted all %d items", count);
    snprintf(vi, sizeof vi, "Đã nhận toàn bộ %d vật phẩm", count);
    aa_overlay_toast(en, vi);
}

static void act_solve_puzzles(void) {
    void *cur_scene = get_cur_scene();
    if (!cur_scene) {
        aa_overlay_toast("Enter a room first", "Hãy vào một phòng chơi trước");
        return;
    }
    uint32_t n = 0;
    Il2CppArray *arr = find_objects(c_puzzle, &n);
    int solved = 0;
    for (uint32_t i = 0; arr && i < n; i++) {
        Il2CppObject *pz = ARR(arr, i);
        if (!pz) continue;
        if (m_so_valid_state && !unbox_b(inv(m_so_valid_state, pz, NULL), 1)) continue;
        int st = unbox_i(inv(m_puz_get_state, pz, NULL), 0);
        if (st != PUZZLE_STATE_NORMAL && st != PUZZLE_STATE_LOCKED) continue;
        int32_t v = PUZZLE_STATE_COMPLETED;
        void *a[1] = { &v };
        inv(m_puz_set_state, pz, a);
        solved++;
    }
    notify_scene_changed(cur_scene);
    aa_log("solve_puzzles: scanned=%u solved=%d", n, solved);
    char en[96], vi[96];
    snprintf(en, sizeof en, "Solved %d puzzle(s) in room", solved);
    snprintf(vi, sizeof vi, "Đã giải %d câu đố trong phòng", solved);
    aa_overlay_toast(en, vi);
}

static void act_open_doors_and_skip(void) {
    void *cur_scene = get_cur_scene();
    int opened = 0, skipped = 0;

    if (cur_scene) {
        uint32_t n = 0;
        Il2CppArray *arr = find_objects(c_portal, &n);
        for (uint32_t i = 0; arr && i < n; i++) {
            Il2CppObject *pt = ARR(arr, i);
            if (!pt) continue;
            if (m_so_valid_state && !unbox_b(inv(m_so_valid_state, pt, NULL), 1)) continue;
            int st = unbox_i(inv(m_por_get_state, pt, NULL), 0);
            if (st == PORTAL_STATE_CLOSED || st == PORTAL_STATE_LOCKED) {
                int32_t v = PORTAL_STATE_OPEN;
                void *a[1] = { &v };
                inv(m_por_set_state, pt, a);
                opened++;
            }
        }
        if (opened > 0) notify_scene_changed(cur_scene);

        if (m_sb_get_cutscene && m_sb_cutscene_ended &&
            unbox_b(inv(m_sb_get_cutscene, cur_scene, NULL), 0)) {
            uint8_t user_skipped = 1;
            void *a[1] = { &user_skipped };
            inv(m_sb_cutscene_ended, cur_scene, a);
            skipped++;
        }
    }

    if (g_app && m_app_get_vid_playing && m_app_vid_complete &&
        unbox_b(inv(m_app_get_vid_playing, g_app, NULL), 0)) {
        uint8_t user_skipped = 1, cleanup_only = 0;
        void *a[2] = { &user_skipped, &cleanup_only };
        inv(m_app_vid_complete, g_app, a);
        skipped++;
    }

    aa_log("open_skip: opened=%d portals, skipped=%d cutscenes/videos", opened, skipped);
    char en[96], vi[96];
    snprintf(en, sizeof en, "Opened %d door(s), skipped %d cutscene(s)", opened, skipped);
    snprintf(vi, sizeof vi, "Đã mở %d cửa, bỏ qua %d cắt cảnh", opened, skipped);
    aa_overlay_toast(en, vi);
}

static void act_unlock_all(void) {
    void *gd = get_game_data();
    void *ac = get_app_core();
    int app_state = (g_app && m_app_get_state) ? unbox_i(inv(m_app_get_state, g_app, NULL), 0) : 0;
    if (!gd || !ac || app_state < 2) {
        aa_log("unlock_all: waiting for save/home state (gd=%p ac=%p app_state=%d)", gd, ac, app_state);
        aa_overlay_toast("Load or start a game first", "Hãy bắt đầu game hoặc tải save trước");
        return;
    }
    int mis = 0, ach = 0;
    for (int32_t m = 1; m <= MAX_MISSION_TYPE; m++) {
        int32_t mst = MISSION_STATE_COMPLETED;
        if (gd && m_gd_set_mission) {
            void *a[2] = { &m, &mst };
            inv(m_gd_set_mission, gd, a);
        }
        if (g_app && m_app_mission_changed) {
            void *b[2] = { &m, &mst };
            inv(m_app_mission_changed, g_app, b);
        }
        mis++;
    }
    if (ac && m_ac_ach_completed && c_ach_type) {
        for (int32_t a = 1; a <= MAX_ACHIEVEMENT_TYPE; a++) {
            if (g_ach_param_is_ref) {
                int32_t tmp = a;
                Il2CppObject *box = il2cpp_value_box(c_ach_type, &tmp);
                if (!box) continue;
                void *args[1] = { box };
                inv(m_ac_ach_completed, ac, args);
            } else {
                int32_t tmp = a;
                void *args[1] = { &tmp };
                inv(m_ac_ach_completed, ac, args);
            }
            ach++;
        }
    }
    aa_log("unlock_all: missions=%d (1..%d) achievements=%d (1..%d)",
           mis, MAX_MISSION_TYPE, ach, MAX_ACHIEVEMENT_TYPE);
    aa_overlay_toast("Unlocked all 31 Achievements & 13 Missions",
                     "Đã mở toàn bộ 31 Thành tựu & 13 Nhiệm vụ");
}

static void act_jump_chapter(int chapter_idx) {
    void *ac = get_app_core();
    void *gd = get_game_data();
    if (!g_app || !ac || !m_app_get_start_scene || !m_ac_load_scene) {
        aa_overlay_toast("AppDelegate not ready", "AppDelegate chưa sẵn sàng");
        return;
    }
    if (!gd) {
        aa_overlay_toast("Enter Chapter Select / Game first", "Hãy vào menu chọn chương / vào game trước");
        return;
    }
    int app_state = m_app_get_state ? unbox_i(inv(m_app_get_state, g_app, NULL), 0) : 0;
    if (app_state <= 1) {
        aa_overlay_toast("Finish title screen first", "Hãy qua màn hình tiêu đề trước");
        return;
    }

    void *prefs = NULL;
    if (off_app_serprefs) memcpy(&prefs, (char *)g_app + off_app_serprefs, sizeof prefs);
    if (prefs && m_sp_load_chapter) {
        void *a[1] = { &chapter_idx };
        inv(m_sp_load_chapter, prefs, a);
    }

    void *ca[1] = { &chapter_idx };
    int32_t start_scene = unbox_i(inv(m_app_get_start_scene, NULL, ca), 0);
    if (start_scene <= 0) {
        aa_log("jump_chapter(%d): GetStartScene returned %d", chapter_idx, start_scene);
        aa_overlay_toast("Chapter start scene unavailable", "Không tìm thấy cảnh mở đầu chương");
        return;
    }

    /* If we are in Home/ChapterSelect (app_state == 2), update GameData target scene & enter AppStateGame */
    if (app_state != 3 && c_appstate_game && m_app_set_state) {
        if (m_gd_set_scene) {
            void *a[1] = { &start_scene };
            inv(m_gd_set_scene, gd, a);
        }
        if (m_gd_set_override_portal) {
            int32_t zero = 0;
            void *a[1] = { &zero };
            inv(m_gd_set_override_portal, gd, a);
        }
        if (m_gd_set_override_back) {
            int32_t zero = 0;
            void *a[1] = { &zero };
            inv(m_gd_set_override_back, gd, a);
        }
        Il2CppObject *p = il2cpp_object_new(c_appstate_game);
        if (p) {
            Il2CppMethodInfo *ctor = M(c_appstate_game, ".ctor", 0);
            if (ctor) inv(ctor, p, NULL);
            void *sa[1] = { p };
            inv(m_app_set_state, g_app, sa);
            aa_log("jump_chapter(%d): SetAppState(AppStateGame, scene=%d)", chapter_idx + 1, start_scene);
            char en[64], vi[64];
            snprintf(en, sizeof en, "Jumped to Chapter %d", chapter_idx + 1);
            snprintf(vi, sizeof vi, "Đã chuyển sang Chương %d", chapter_idx + 1);
            aa_overlay_toast(en, vi);
            return;
        }
    }

    int32_t trans = 0;  /* TransitionType.Snap */
    int32_t por = 0;    /* PortalType.None */
    int32_t back = 0;   /* SceneType.None */
    void *la[4] = { &start_scene, &trans, &por, &back };
    inv(m_ac_load_scene, ac, la);
    aa_log("jump_chapter(%d): LoadScene(scene=%d)", chapter_idx + 1, start_scene);
    char en[64], vi[64];
    snprintf(en, sizeof en, "Jumped to Chapter %d", chapter_idx + 1);
    snprintf(vi, sizeof vi, "Đã chuyển sang Chương %d", chapter_idx + 1);
    aa_overlay_toast(en, vi);
}

/* ------------------------------------------------------------------ self-test & diagnostics */
static void write_selftest_report(const AaSnapshot *s, const char *reason) {
    char p[PATH_MAX];
    snprintf(p, sizeof p, "%s/agenta_trainer_selftest.json", aa_dir());
    FILE *f = fopen(p, "w");
    if (!f) return;
    fprintf(f,
        "{\n"
        "  \"version\": \"%s\",\n"
        "  \"reason\": \"%s\",\n"
        "  \"have_game\": %d,\n"
        "  \"in_scene\": %d,\n"
        "  \"hooks_ok\": %ld,\n"
        "  \"hooks_total\": %ld,\n"
        "  \"ticks\": %ld,\n"
        "  \"overlay_frames\": %ld,\n"
        "  \"menu_open\": %d,\n"
        "  \"lang_vi\": %d,\n"
        "  \"font_vi_ok\": %d,\n"
        "  \"app_state\": %d,\n"
        "  \"chapter\": %d,\n"
        "  \"scene_type\": %d,\n"
        "  \"scene_name\": \"%s\",\n"
        "  \"play_time\": %.3f,\n"
        "  \"play_seconds\": %d,\n"
        "  \"timescale\": %.2f,\n"
        "  \"speed_mult\": %.2f,\n"
        "  \"paused\": %d,\n"
        "  \"toggles\": { \"freeze_timer\": %d, \"speed\": %d, \"instant_trans\": %d, \"esp\": %d },\n"
        "  \"room\": { \"collectables\": %d, \"puzzles\": %d, \"portals_locked\": %d, \"simples\": %d, \"markers\": %d }\n"
        "}\n",
        AA_TRAINER_VERSION, reason ? reason : "diag",
        s->have_game, s->in_scene, s->hooks_ok, s->hooks_total, s->ticks,
        aa_overlay_frames(), aa_overlay_menu_open(), aa_overlay_lang_vi(), aa_overlay_font_vi_ok(),
        s->app_state, s->chapter, s->scene_type, s->scene_name,
        s->play_time, s->play_seconds, s->timescale, s->speed_mult, s->paused,
        s->toggles[AA_F_FREEZE_TIMER], s->toggles[AA_F_SPEED],
        s->toggles[AA_F_INSTANT_TRANS], s->toggles[AA_F_ESP],
        s->room_collectables, s->room_puzzles, s->room_portals, s->room_simples, s->n_markers);
    fclose(f);
    aa_log("wrote %s (reason=%s, ticks=%ld, frames=%ld, hooks=%ld/%ld)",
           p, reason ? reason : "diag", s->ticks, aa_overlay_frames(), s->hooks_ok, s->hooks_total);
}

static void act_diag(void) {
    AaSnapshot cur;
    aa_get_snapshot(&cur);
    aa_log("diag: ticks=%ld frames=%ld hooks=%ld/%ld app=%p state=%d ch=%d scene=%d(%s) play=%.2f/%ds ts=%.2f paused=%d",
           cur.ticks, aa_overlay_frames(), cur.hooks_ok, cur.hooks_total, g_app,
           cur.app_state, cur.chapter, cur.scene_type, cur.scene_name,
           cur.play_time, cur.play_seconds, cur.timescale, cur.paused);
    write_selftest_report(&cur, "F12_DIAG");
    aa_overlay_toast("Diagnostics written to log & JSON", "Đã ghi log & JSON chẩn đoán");
}

static void run_actions(void) {
    for (int i = 0; i < AA_A_COUNT; i++) {
        if (__atomic_exchange_n(&g_q[i], 0, __ATOMIC_ACQ_REL) <= 0) continue;
        switch (i) {
        case AA_A_COLLECT_ROOM:  act_collect_room(); break;
        case AA_A_KEYS_ROOM:     act_keys_room(); break;
        case AA_A_ALL_ITEMS:     act_all_items(); break;
        case AA_A_SOLVE_PUZZLES: act_solve_puzzles(); break;
        case AA_A_OPEN_SKIP:     act_open_doors_and_skip(); break;
        case AA_A_UNLOCK_ALL:    act_unlock_all(); break;
        case AA_A_JUMP_CH1:      act_jump_chapter(0); break;
        case AA_A_JUMP_CH2:      act_jump_chapter(1); break;
        case AA_A_JUMP_CH3:      act_jump_chapter(2); break;
        case AA_A_JUMP_CH4:      act_jump_chapter(3); break;
        case AA_A_JUMP_CH5:      act_jump_chapter(4); break;
        case AA_A_DIAG:          act_diag(); break;
        }
    }
}

/* ------------------------------------------------------------------ continuous toggles */
static void apply_freeze_timer(void) {
    if (!__atomic_load_n(&g_f[AA_F_FREEZE_TIMER], __ATOMIC_RELAXED)) return;
    void *gd = get_game_data();
    if (gd) set_total_play_seconds(gd, 0);
    if (g_app) set_total_play_duration(0.0f);
}

static void apply_time(void) {
    float cur = unbox_f(inv(m_time_get_ts, NULL, NULL), -1.0f);
    if (cur < 0.0f) return;
    int paused = m_appcore_paused ? unbox_b(inv(m_appcore_paused, NULL, NULL), 0) : 0;
    if (paused || cur < 0.01f) return;

    if (__atomic_load_n(&g_f[AA_F_SPEED], __ATOMIC_RELAXED)) {
        float target = aa_speed_mult_get();
        if (fabsf(cur - 1.0f) < 0.01f || (g_ts_applied != 0.0f && fabsf(cur - g_ts_applied) < 0.01f)) {
            if (fabsf(cur - target) >= 0.01f) {
                void *a[1] = { &target };
                inv(m_time_set_ts, NULL, a);
            }
            g_ts_applied = target;
        }
    } else if (g_ts_applied != 0.0f) {
        if (fabsf(cur - g_ts_applied) < 0.01f) {
            float one = 1.0f;
            void *a[1] = { &one };
            inv(m_time_set_ts, NULL, a);
        }
        g_ts_applied = 0.0f;
    }
}

static void apply_instant_transitions(int scene_type) {
    int on = __atomic_load_n(&g_f[AA_F_INSTANT_TRANS], __ATOMIC_RELAXED);
    if (scene_type != g_portal_cache_scene) {
        g_portal_cache_n = 0;
        g_portal_cache_scene = scene_type;
    }
    if (!on && !g_instant_applied) return;
    if (!c_portal) return;

    uint32_t n = 0;
    Il2CppArray *arr = find_objects(c_portal, &n);
    if (on) {
        for (uint32_t i = 0; arr && i < n; i++) {
            Il2CppObject *pt = ARR(arr, i);
            if (!pt) continue;
            int idx = -1;
            for (int j = 0; j < g_portal_cache_n; j++) {
                if (g_portal_cache[j].ptr == pt) { idx = j; break; }
            }
            if (idx < 0 && g_portal_cache_n < MAX_PORTAL_CACHE) {
                idx = g_portal_cache_n++;
                g_portal_cache[idx].ptr = pt;
                for (int k = 0; k < 5; k++) {
                    if (off_por_trans[k])
                        memcpy(&g_portal_cache[idx].d[k], (char *)pt + off_por_trans[k], sizeof(float));
                }
            }
            float z = 0.0f;
            for (int k = 0; k < 5; k++) {
                if (off_por_trans[k])
                    memcpy((char *)pt + off_por_trans[k], &z, sizeof(float));
            }
        }
        g_instant_applied = 1;
    } else if (g_instant_applied) {
        for (uint32_t i = 0; arr && i < n; i++) {
            Il2CppObject *pt = ARR(arr, i);
            if (!pt) continue;
            for (int j = 0; j < g_portal_cache_n; j++) {
                if (g_portal_cache[j].ptr == pt) {
                    for (int k = 0; k < 5; k++) {
                        if (off_por_trans[k])
                            memcpy((char *)pt + off_por_trans[k], &g_portal_cache[j].d[k], sizeof(float));
                    }
                    break;
                }
            }
        }
        g_portal_cache_n = 0;
        g_instant_applied = 0;
    }
}

/* ------------------------------------------------------------------ camera & ESP */
static Il2CppObject *pick_camera(void) {
    if (g_app && off_app_gamecam && m_gc_get_cam) {
        void *gc = NULL;
        memcpy(&gc, (char *)g_app + off_app_gamecam, sizeof gc);
        if (gc) {
            Il2CppObject *cam = inv(m_gc_get_cam, gc, NULL);
            if (cam) return cam;
        }
    }
    return inv(m_cam_main, NULL, NULL);
}

static void add_marker_kind(AaSnapshot *s, Il2CppObject *cam, Il2CppClass *cls, int kind) {
    if (!cls || !cam || !m_cam_w2s) return;
    uint32_t n = 0;
    Il2CppArray *arr = find_objects(cls, &n);
    for (uint32_t i = 0; arr && i < n && s->n_markers < AA_MAX_MARKERS; i++) {
        Il2CppObject *o = ARR(arr, i);
        if (!o) continue;
        if (m_so_valid_state && !unbox_b(inv(m_so_valid_state, o, NULL), 1)) continue;
        if (m_so_input_enabled) {
            int32_t strict = 0; /* InputEnabledMode.Strict */
            void *ia[1] = { &strict };
            if (!unbox_b(inv(m_so_input_enabled, o, ia), 1)) continue;
        }

        int locked = 0;
        char label[96] = {0};
        char hint[96]  = {0};
        int32_t unlock_col = 0;
        size_t off_uw = unlocks_with_offset_for_kind(kind);
        if (off_uw)
            memcpy(&unlock_col, (char *)o + off_uw, sizeof unlock_col);

        if (kind == AA_K_COLLECTABLE) {
            int st = unbox_i(inv(m_col_get_state, o, NULL), 0);
            if (st != COLLECTABLE_STATE_NORMAL && st != COLLECTABLE_STATE_LOCKED) continue;
            int32_t ctype = unbox_i(inv(m_so_col_type, o, NULL), 0);
            if (is_ignored_collectable(ctype)) continue;
            get_inventory_name(ctype, label, sizeof label);
            if (!label[0] && c_col_type) {
                char raw[96];
                enum_to_str(c_col_type, ctype, raw, sizeof raw);
                clean_enum_label(raw, label, sizeof label);
            }
        } else if (kind == AA_K_PUZZLE) {
            int st = unbox_i(inv(m_puz_get_state, o, NULL), 0);
            if (st != PUZZLE_STATE_NORMAL && st != PUZZLE_STATE_LOCKED) continue;
            int32_t ptype = m_so_puz_type ? unbox_i(inv(m_so_puz_type, o, NULL), 0) : 0;
            if (ptype > 0 && c_puz_type) {
                char raw[96];
                enum_to_str(c_puz_type, ptype, raw, sizeof raw);
                clean_enum_label(raw, label, sizeof label);
            }
        } else if (kind == AA_K_PORTAL) {
            int st = unbox_i(inv(m_por_get_state, o, NULL), 0);
            if (st == STATE_NONE || st == STATE_HIDDEN) continue;
            locked = (st == PORTAL_STATE_CLOSED || st == PORTAL_STATE_LOCKED) ? 1 : 0;
            int32_t ptype = m_so_por_type ? unbox_i(inv(m_so_por_type, o, NULL), 0) : 0;
            if (ptype > 0 && c_por_type) {
                char raw[96];
                enum_to_str(c_por_type, ptype, raw, sizeof raw);
                clean_enum_label(raw, label, sizeof label);
            }
        } else {
            int st = unbox_i(inv(m_sim_get_state, o, NULL), 0);
            if (st != SIMPLE_STATE_NORMAL && st != SIMPLE_STATE_LOCKED) continue;
            int32_t stype = m_so_sim_type ? unbox_i(inv(m_so_sim_type, o, NULL), 0) : 0;
            if (stype > 0 && c_sim_type) {
                char raw[96];
                enum_to_str(c_sim_type, stype, raw, sizeof raw);
                clean_enum_label(raw, label, sizeof label);
            }
        }

        if (!is_ignored_collectable(unlock_col)) {
            if (kind != AA_K_PORTAL || locked) {
                locked = 1;
                get_inventory_name(unlock_col, hint, sizeof hint);
                if (!hint[0] && c_col_type) {
                    char raw[96];
                    enum_to_str(c_col_type, unlock_col, raw, sizeof raw);
                    clean_enum_label(raw, hint, sizeof hint);
                }
            }
        }

        Il2CppObject *tr = m_so_focus_pt ? inv(m_so_focus_pt, o, NULL) : NULL;
        if (!tr) tr = inv(m_comp_transform, o, NULL);
        if (!tr) continue;
        Il2CppObject *pos = inv(m_trans_pos, tr, NULL);
        if (!pos) continue;
        float v[3];
        memcpy(v, il2cpp_object_unbox(pos), sizeof v);
        void *wa[1] = { v };
        Il2CppObject *sp = inv(m_cam_w2s, cam, wa);
        if (!sp) continue;
        float p[3];
        memcpy(p, il2cpp_object_unbox(sp), sizeof p);
        if (p[2] <= 0.0f) continue;

        AaMarker *m = &s->markers[s->n_markers++];
        m->x = p[0];
        m->y = p[1];
        m->kind = kind;
        m->locked = locked;
        snprintf(m->label, sizeof m->label, "%s", label);
        snprintf(m->hint, sizeof m->hint, "%s", hint);
        s->marker_counts[kind]++;
    }
}

static void scan_esp(AaSnapshot *s) {
    s->n_markers = 0;
    memset(s->marker_counts, 0, sizeof s->marker_counts);
    Il2CppObject *cam = pick_camera();
    if (!cam) return;
    s->cam_w = (float)unbox_i(inv(m_cam_pw, cam, NULL), 0);
    s->cam_h = (float)unbox_i(inv(m_cam_ph, cam, NULL), 0);
    if (s->cam_w < 1.0f || s->cam_h < 1.0f) return;

    add_marker_kind(s, cam, c_collectable, AA_K_COLLECTABLE);
    add_marker_kind(s, cam, c_puzzle,      AA_K_PUZZLE);
    add_marker_kind(s, cam, c_portal,      AA_K_PORTAL);
    add_marker_kind(s, cam, c_simple,      AA_K_SIMPLE);
}

/* ------------------------------------------------------------------ snapshot & cmd poll */
static void update_counts(AaSnapshot *s) {
    void *cur_scene = get_cur_scene();
    void *gd = get_game_data();
    s->in_scene = (cur_scene != NULL) ? 1 : 0;
    s->timescale = unbox_f(inv(m_time_get_ts, NULL, NULL), -1.0f);
    s->paused = m_appcore_paused ? unbox_b(inv(m_appcore_paused, NULL, NULL), 0) : 0;
    s->app_state = (g_app && m_app_get_state) ? unbox_i(inv(m_app_get_state, g_app, NULL), 0) : 0;
    s->play_time = get_total_play_duration();
    s->video_playing = (g_app && m_app_get_vid_playing) ? unbox_b(inv(m_app_get_vid_playing, g_app, NULL), 0) : 0;
    s->cutscene_playing = (cur_scene && m_sb_get_cutscene) ? unbox_b(inv(m_sb_get_cutscene, cur_scene, NULL), 0) : 0;

    if (gd) {
        s->chapter = m_gd_get_chapter ? unbox_i(inv(m_gd_get_chapter, gd, NULL), -1) : -1;
        s->play_seconds = get_total_play_seconds(gd);
        s->scene_type = m_gd_get_scene ? unbox_i(inv(m_gd_get_scene, gd, NULL), 0) : 0;
    } else {
        s->chapter = -1;
        s->play_seconds = 0;
        s->scene_type = 0;
    }
    if (cur_scene && m_sb_get_scene_type)
        s->scene_type = unbox_i(inv(m_sb_get_scene_type, cur_scene, NULL), s->scene_type);

    if (s->scene_type > 0 && c_scene_type)
        enum_to_str(c_scene_type, s->scene_type, s->scene_name, sizeof s->scene_name);
    else
        snprintf(s->scene_name, sizeof s->scene_name, "-");

    if (cur_scene) {
        uint32_t n = 0;
        Il2CppArray *arr = find_objects(c_collectable, &n);
        for (uint32_t i = 0; arr && i < n; i++) {
            Il2CppObject *o = ARR(arr, i);
            if (!o) continue;
            if (m_so_valid_state && !unbox_b(inv(m_so_valid_state, o, NULL), 1)) continue;
            int32_t ct = unbox_i(inv(m_so_col_type, o, NULL), 0);
            int st = unbox_i(inv(m_col_get_state, o, NULL), 0);
            if (!is_ignored_collectable(ct) && (st == COLLECTABLE_STATE_NORMAL || st == COLLECTABLE_STATE_LOCKED))
                s->room_collectables++;
        }
        arr = find_objects(c_puzzle, &n);
        for (uint32_t i = 0; arr && i < n; i++) {
            Il2CppObject *o = ARR(arr, i);
            if (!o) continue;
            if (m_so_valid_state && !unbox_b(inv(m_so_valid_state, o, NULL), 1)) continue;
            int st = unbox_i(inv(m_puz_get_state, o, NULL), 0);
            if (st == PUZZLE_STATE_NORMAL || st == PUZZLE_STATE_LOCKED)
                s->room_puzzles++;
        }
        arr = find_objects(c_portal, &n);
        for (uint32_t i = 0; arr && i < n; i++) {
            Il2CppObject *o = ARR(arr, i);
            if (!o) continue;
            if (m_so_valid_state && !unbox_b(inv(m_so_valid_state, o, NULL), 1)) continue;
            int st = unbox_i(inv(m_por_get_state, o, NULL), 0);
            if (st == PORTAL_STATE_CLOSED || st == PORTAL_STATE_LOCKED)
                s->room_portals++;
        }
        arr = find_objects(c_simple, &n);
        for (uint32_t i = 0; arr && i < n; i++) {
            Il2CppObject *o = ARR(arr, i);
            if (!o) continue;
            if (m_so_valid_state && !unbox_b(inv(m_so_valid_state, o, NULL), 1)) continue;
            int st = unbox_i(inv(m_sim_get_state, o, NULL), 0);
            if (st == SIMPLE_STATE_NORMAL || st == SIMPLE_STATE_LOCKED)
                s->room_simples++;
        }
    }
}

static void process_cmd_file(void) {
    char p[PATH_MAX];
    snprintf(p, sizeof p, "%s/agenta_trainer_cmd.txt", aa_dir());
    FILE *f = fopen(p, "r");
    if (!f) return;
    char lines[32][128];
    int nlines = 0;
    char line[128];
    while (fgets(line, sizeof line, f) && nlines < 32) {
        line[strcspn(line, "\r\n")] = '\0';
        char *s = line;
        while (*s == ' ' || *s == '\t') s++;
        if (*s && *s != '#') snprintf(lines[nlines++], sizeof lines[0], "%s", s);
    }
    fclose(f);
    remove(p);

    for (int i = 0; i < nlines; i++) {
        const char *c = lines[i];
        aa_log("cmd: %s", c);
        if      (strcmp(c, "F1") == 0 || strcmp(c, "freeze") == 0)    aa_feature_toggle(AA_F_FREEZE_TIMER);
        else if (strcmp(c, "F2") == 0 || strcmp(c, "collect") == 0)   aa_action(AA_A_COLLECT_ROOM);
        else if (strcmp(c, "F3") == 0 || strcmp(c, "keys") == 0)      aa_action(AA_A_KEYS_ROOM);
        else if (strcmp(c, "F4") == 0 || strcmp(c, "solve") == 0)     aa_action(AA_A_SOLVE_PUZZLES);
        else if (strcmp(c, "F5") == 0 || strcmp(c, "speed2") == 0)    aa_feature_toggle(AA_F_SPEED);
        else if (strcmp(c, "F6") == 0 || strcmp(c, "esp") == 0)       aa_feature_toggle(AA_F_ESP);
        else if (strcmp(c, "F7") == 0 || strcmp(c, "open_skip") == 0) aa_action(AA_A_OPEN_SKIP);
        else if (strcmp(c, "F8") == 0 || strcmp(c, "unlock_all") == 0)aa_action(AA_A_UNLOCK_ALL);
        else if (strcmp(c, "F9") == 0 || strcmp(c, "menu") == 0)      aa_overlay_toggle_menu();
        else if (strcmp(c, "F11") == 0)                               aa_overlay_toggle_language();
        else if (strcmp(c, "F12") == 0 || strcmp(c, "DIAG") == 0 || strcmp(c, "diag") == 0)
            aa_action(AA_A_DIAG);
        else if (strcmp(c, "MENU=1") == 0)     aa_overlay_set_menu_open(1);
        else if (strcmp(c, "MENU=0") == 0)     aa_overlay_set_menu_open(0);
        else if (strcmp(c, "INSTANT=1") == 0)  aa_feature_set(AA_F_INSTANT_TRANS, 1);
        else if (strcmp(c, "INSTANT=0") == 0)  aa_feature_set(AA_F_INSTANT_TRANS, 0);
        else if (strcmp(c, "instant") == 0)    aa_feature_toggle(AA_F_INSTANT_TRANS);
        else if (strcmp(c, "ALL_ITEMS") == 0 || strcmp(c, "all_items") == 0) aa_action(AA_A_ALL_ITEMS);
        else if (strncmp(c, "SPEED=", 6) == 0) aa_speed_mult_set((float)atof(c + 6));
        else if (strncmp(c, "CHAPTER=", 8) == 0) {
            int ch = atoi(c + 8);
            if (ch >= 1 && ch <= 5) aa_action(AA_A_JUMP_CH1 + (ch - 1));
        }
    }
}

/* ------------------------------------------------------------------ main-thread tick */
static void tick(void) {
    long n = __atomic_add_fetch(&g_ticks, 1, __ATOMIC_ACQ_REL);
    if (n == 1) aa_log("first Unity main-thread tick fired");

    uint64_t now = now_ms();
    if (now - g_last_cmd_ms >= 200) {
        g_last_cmd_ms = now;
        process_cmd_file();
    }

    run_actions();
    apply_freeze_timer();
    apply_time();

    int cur_sc = 0;
    {
        void *cs = get_cur_scene();
        if (cs && m_sb_get_scene_type) cur_sc = unbox_i(inv(m_sb_get_scene_type, cs, NULL), 0);
    }
    apply_instant_transitions(cur_sc);

    if (__atomic_exchange_n(&g_fx[AA_F_ESP], 0, __ATOMIC_ACQ_REL)) {
        if (!__atomic_load_n(&g_f[AA_F_ESP], __ATOMIC_RELAXED)) {
            pthread_mutex_lock(&g_snap_mtx);
            g_snap.n_markers = 0;
            memset(g_snap.marker_counts, 0, sizeof g_snap.marker_counts);
            pthread_mutex_unlock(&g_snap_mtx);
        }
    }

    if ((n % 15) == 1) {
        AaSnapshot tmp;
        memset(&tmp, 0, sizeof tmp);
        update_counts(&tmp);
        pthread_mutex_lock(&g_snap_mtx);
        g_snap.in_scene = tmp.in_scene;
        g_snap.timescale = tmp.timescale;
        g_snap.paused = tmp.paused;
        g_snap.app_state = tmp.app_state;
        g_snap.chapter = tmp.chapter;
        g_snap.scene_type = tmp.scene_type;
        snprintf(g_snap.scene_name, sizeof g_snap.scene_name, "%s", tmp.scene_name);
        g_snap.play_time = tmp.play_time;
        g_snap.play_seconds = tmp.play_seconds;
        g_snap.video_playing = tmp.video_playing;
        g_snap.cutscene_playing = tmp.cutscene_playing;
        g_snap.room_collectables = tmp.room_collectables;
        g_snap.room_puzzles = tmp.room_puzzles;
        g_snap.room_portals = tmp.room_portals;
        g_snap.room_simples = tmp.room_simples;
        pthread_mutex_unlock(&g_snap_mtx);
    }

    if (__atomic_load_n(&g_f[AA_F_ESP], __ATOMIC_RELAXED) && (n % 3) == 0) {
        AaSnapshot tmp;
        memset(&tmp, 0, sizeof tmp);
        scan_esp(&tmp);
        pthread_mutex_lock(&g_snap_mtx);
        g_snap.n_markers = tmp.n_markers;
        g_snap.cam_w = tmp.cam_w;
        g_snap.cam_h = tmp.cam_h;
        memcpy(g_snap.markers, tmp.markers, sizeof(AaMarker) * (size_t)tmp.n_markers);
        memcpy(g_snap.marker_counts, tmp.marker_counts, sizeof g_snap.marker_counts);
        pthread_mutex_unlock(&g_snap_mtx);
    }

    if (g_selftest_mode && now - g_last_selftest_ms >= 1500) {
        g_last_selftest_ms = now;
        if (g_selftest_stage == 0 && (now - g_start_ms) > 2500 && aa_overlay_frames() > 5) {
            g_selftest_stage = 1;
            AaSnapshot cur;
            aa_get_snapshot(&cur);
            write_selftest_report(&cur, "selftest_boot");
        }
    }
}

typedef void (*FnUpdate)(void *self, void *mi);
static FnUpdate o_update;
static void hk_update(void *self, void *mi) {
    if (o_update) o_update(self, mi);
    if (self) {
        g_app = self;
        __atomic_store_n(&g_have, 1, __ATOMIC_RELEASE);
        tick();
    }
}

/* ------------------------------------------------------------------ public API */
static const char *const FEATURE_EN[AA_F_COUNT] = {
    "Freeze Speedrun Timer", "Game Speed", "Instant Transitions", "Room ESP"
};
static const char *const FEATURE_VI[AA_F_COUNT] = {
    "Đóng băng Speedrun", "Tốc độ game", "Chuyển cảnh tức thì", "ESP Vật phẩm & Câu đố"
};

int aa_feature_get(int id) {
    return (id >= 0 && id < AA_F_COUNT) ? (__atomic_load_n(&g_f[id], __ATOMIC_ACQUIRE) != 0) : 0;
}

void aa_feature_set(int id, int on) {
    if (id < 0 || id >= AA_F_COUNT) return;
    on = on ? 1 : 0;
    if (__atomic_exchange_n(&g_f[id], on, __ATOMIC_ACQ_REL) == on) return;
    aa_log("toggle %s -> %d", FEATURE_EN[id], on);
    char en[96], vi[96];
    snprintf(en, sizeof en, "%s: %s", FEATURE_EN[id], on ? "ON" : "OFF");
    snprintf(vi, sizeof vi, "%s: %s", FEATURE_VI[id], on ? "BẬT" : "TẮT");
    aa_overlay_toast(en, vi);
    __atomic_store_n(&g_fx[id], 1, __ATOMIC_RELEASE);
}

void aa_feature_toggle(int id) { aa_feature_set(id, !aa_feature_get(id)); }

float aa_speed_mult_get(void) {
    float v;
    uint32_t bits = __atomic_load_n((uint32_t *)&g_speed_mult, __ATOMIC_RELAXED);
    memcpy(&v, &bits, sizeof v);
    if (v < 1.0f) v = 1.0f;
    if (v > 3.0f) v = 3.0f;
    return v;
}

void aa_speed_mult_set(float mult) {
    if (mult < 1.0f) mult = 1.0f;
    if (mult > 3.0f) mult = 3.0f;
    uint32_t bits;
    memcpy(&bits, &mult, sizeof bits);
    __atomic_store_n((uint32_t *)&g_speed_mult, bits, __ATOMIC_RELAXED);
}

void aa_action(int id) {
    if (id < 0 || id >= AA_A_COUNT) return;
    __atomic_add_fetch(&g_q[id], 1, __ATOMIC_ACQ_REL);
}

void aa_get_snapshot(AaSnapshot *out) {
    pthread_mutex_lock(&g_snap_mtx);
    *out = g_snap;
    pthread_mutex_unlock(&g_snap_mtx);
    out->have_game = __atomic_load_n(&g_have, __ATOMIC_ACQUIRE) ? 1 : 0;
    out->hooks_ok = __atomic_load_n(&g_hooks_ok, __ATOMIC_ACQUIRE);
    out->hooks_total = g_hooks_total;
    out->ticks = __atomic_load_n(&g_ticks, __ATOMIC_ACQUIRE);
    out->speed_mult = aa_speed_mult_get();
    for (int i = 0; i < AA_F_COUNT; i++)
        out->toggles[i] = __atomic_load_n(&g_f[i], __ATOMIC_ACQUIRE);
}

/* ------------------------------------------------------------------ startup resolution */
#define NEED(x, what) do { if (!(x)) { aa_log("missing: %s", what); missing++; } } while (0)

void aa_game_start(void) {
    g_start_ms = now_ms();
    const char *st = getenv("AGENTA_TRAINER_SELFTEST");
    g_selftest_mode = (st && (st[0] == '1' || st[0] == 't' || st[0] == 'T')) ? 1 : 0;

    int missing = 0;
    c_app              = aa_find_class("", "AppDelegate");
    c_appcore_complete = aa_find_class("", "AppCoreComplete");
    c_appcore          = aa_find_class("YakAndCo.AppCore", "AppCore");
    c_userdata         = aa_find_class("AgentA.Data", "UserData");
    c_gamedata         = aa_find_class("AgentA.Data", "GameDataContainer");
    c_scenebase        = aa_find_class("", "SceneBase");
    c_sceneobj         = aa_find_class("", "SceneObject");
    c_collectable      = aa_find_class("", "Collectable");
    c_puzzle           = aa_find_class("", "Puzzle");
    c_portal           = aa_find_class("", "Portal");
    c_simple           = aa_find_class("", "Simple");
    c_gamecam          = aa_find_class("", "GameCamera");
    c_serprefs         = aa_find_class("", "SerializedPrefs");
    c_appstate_game    = find_nested(c_app, "AppStateGame");
    c_reset_type       = find_nested(c_app, "ResetType");

    c_time      = aa_find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Time");
    c_object    = aa_find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Object");
    c_camera    = aa_find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Camera");
    c_component = aa_find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Component");
    c_transform = aa_find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Transform");
    c_enum      = aa_find_class("System", "Enum");

    c_ach_type   = aa_find_class("", "AchievementType");
    c_chapter    = aa_find_class("", "Chapter");
    c_scene_type = aa_find_class("", "SceneType");
    c_col_type   = aa_find_class("", "CollectableType");
    c_puz_type   = aa_find_class("", "PuzzleType");
    c_por_type   = aa_find_class("", "PortalType");
    c_sim_type   = aa_find_class("", "SimpleType");

    aa_log("classes: app=%p ac=%p appcore=%p ud=%p gd=%p sb=%p so=%p col=%p puz=%p por=%p sim=%p gc=%p sp=%p ach=%p",
           (void *)c_app, (void *)c_appcore_complete, (void *)c_appcore, (void *)c_userdata,
           (void *)c_gamedata, (void *)c_scenebase, (void *)c_sceneobj, (void *)c_collectable,
           (void *)c_puzzle, (void *)c_portal, (void *)c_simple, (void *)c_gamecam,
           (void *)c_serprefs, (void *)c_ach_type);

    m_app_get_start_scene = M(c_app, "GetStartScene", 1);
    m_app_get_state       = M(c_app, "get_AppState", 0);
    m_app_get_play_dur    = M(c_app, "get_totalPlayDuration", 0);
    m_app_set_play_dur    = M(c_app, "set_totalPlayDuration", 1);
    m_app_get_vid_playing = M(c_app, "get_VideoIsPlaying", 0);
    m_app_vid_complete    = M(c_app, "OnYakVideoComplete", 2);
    m_app_mission_changed = M(c_app, "missionStateChanged", 2);
    m_app_set_state       = M(c_app, "SetAppState", 1);

    m_ac_get_inst      = M(c_appcore_complete, "get_Instance", 0);
    m_ac_get_app       = M(c_appcore_complete, "get_AppDelegate", 0);
    m_ac_get_cur_scene = M(c_appcore_complete, "get_CurrentScene", 0);
    m_ac_load_scene    = M(c_appcore_complete, "LoadScene", 4);
    m_ac_ach_completed = M(c_appcore_complete, "AchievementCompleted", 1);
    m_appcore_paused   = M(c_appcore, "get_Paused", 0);

    m_ud_get_gd              = M(c_userdata, "get_GameData", 0);
    m_gd_get_chapter         = M(c_gamedata, "GetCurrentChapter", 0);
    m_gd_get_scene           = M(c_gamedata, "GetCurrentSceneType", 0);
    m_gd_set_scene           = M(c_gamedata, "SetCurrentSceneType", 1);
    m_gd_set_override_portal = M(c_gamedata, "SetOverridePortalCloseUp", 1);
    m_gd_set_override_back   = M(c_gamedata, "SetOverrideBackToScene", 1);
    m_gd_get_play_secs       = M(c_gamedata, "GetTotalPlaySeconds", 0);
    m_gd_set_play_secs  = M(c_gamedata, "SetTotalPlaySeconds", 1);
    m_gd_set_col_state  = M(c_gamedata, "SetCollectableState", 2);
    m_gd_get_col_state  = M(c_gamedata, "GetCollectableState", 1);
    m_gd_set_col_used   = M(c_gamedata, "SetCollectableUsedCorrectlyCount", 2);
    m_gd_set_mission    = M(c_gamedata, "SetMissionState", 2);

    m_sb_get_scene_type = M(c_scenebase, "get_sceneType", 0);
    m_sb_refresh_inv    = M(c_scenebase, "refreshInventoryCollectables", 1);
    m_sb_check_auto     = M(c_scenebase, "checkAutoStateChangesInScene", 0);
    m_sb_objs_changed   = M(c_scenebase, "sceneObjectsChangedState", 0);
    m_sb_get_cutscene   = M(c_scenebase, "get_CutsceneIsPlaying", 0);
    m_sb_cutscene_ended = M(c_scenebase, "CutsceneEnded", 1);

    m_so_focus_pt      = M(c_sceneobj, "getFocusWorldPoint", 0);
    m_so_input_enabled = M(c_sceneobj, "inputEnabled", 1);
    m_so_col_type      = M(c_sceneobj, "get_collectableType", 0);
    m_so_por_type      = M(c_sceneobj, "get_portalType", 0);
    m_so_puz_type      = M(c_sceneobj, "get_puzzleType", 0);
    m_so_sim_type      = M(c_sceneobj, "get_simpleType", 0);
    m_so_get_state     = M(c_sceneobj, "getState", 0);
    m_so_valid_state   = M(c_sceneobj, "isCurrentStateValid", 0);

    m_col_get_state    = M(c_collectable, "get_state", 0);
    m_col_set_state    = M(c_collectable, "set_state", 1);
    m_col_get_inv_name = M(c_collectable, "GetInventoryName", 1);
    m_col_is_ignored   = M(c_collectable, "IsIgnoredCollectableType", 1);

    m_puz_get_state = M(c_puzzle, "get_state", 0);
    m_puz_set_state = M(c_puzzle, "set_state", 1);
    m_por_get_state = M(c_portal, "get_state", 0);
    m_por_set_state = M(c_portal, "set_state", 1);
    m_sim_get_state = M(c_simple, "get_state", 0);
    m_sim_set_state = M(c_simple, "set_state", 1);

    m_gc_get_cam      = M(c_gamecam, "get_cam", 0);
    m_sp_load_chapter = M(c_serprefs, "LoadSerializedPrefsForChapter", 1);

    m_time_get_ts = M(c_time, "get_timeScale", 0);
    m_time_set_ts = M(c_time, "set_timeScale", 1);
    if (c_object) {
        void *it = NULL;
        Il2CppMethodInfo *mi;
        Il2CppMethodInfo *m2 = NULL, *m3 = NULL, *m1 = NULL;
        while ((mi = il2cpp_class_get_methods(c_object, &it)) != NULL) {
            const char *mn = il2cpp_method_get_name(mi);
            uint32_t pc = il2cpp_method_get_param_count(mi);
            if (strcmp(mn, "FindObjectsByType") == 0 && pc == 2 &&
                type_name_is(il2cpp_method_get_param(mi, 0), "System.Type")) {
                m2 = mi;
            } else if (strcmp(mn, "FindObjectsByType") == 0 && pc == 3 &&
                       type_name_is(il2cpp_method_get_param(mi, 0), "System.Type")) {
                m3 = mi;
            } else if (strcmp(mn, "FindObjectsOfType") == 0 && pc == 1 &&
                       type_name_is(il2cpp_method_get_param(mi, 0), "System.Type")) {
                m1 = mi;
            }
        }
        if (m2) { m_obj_find_by_type = m2; g_find_objs_argc = 2; }
        else if (m3) { m_obj_find_by_type = m3; g_find_objs_argc = 3; }
        else if (m1) { m_obj_find_by_type = m1; g_find_objs_argc = 1; }
    }
    m_cam_main       = M(c_camera, "get_main", 0);
    m_cam_w2s        = M(c_camera, "WorldToScreenPoint", 1);
    m_cam_pw         = M(c_camera, "get_pixelWidth", 0);
    m_cam_ph         = M(c_camera, "get_pixelHeight", 0);
    m_comp_transform = M(c_component, "get_transform", 0);
    m_trans_pos      = M(c_transform, "get_position", 0);
    m_enum_tostring  = M(c_enum, "ToString", 0);
    aa_log("unity: time=%p(%p,%p) obj=%p(%p,argc=%d) cam=%p(main=%p,w2s=%p,pw=%p,ph=%p) comp=%p(tr=%p) tr=%p(pos=%p)",
           (void *)c_time, (void *)m_time_get_ts, (void *)m_time_set_ts,
           (void *)c_object, (void *)m_obj_find_by_type, g_find_objs_argc,
           (void *)c_camera, (void *)m_cam_main, (void *)m_cam_w2s, (void *)m_cam_pw, (void *)m_cam_ph,
           (void *)c_component, (void *)m_comp_transform, (void *)c_transform, (void *)m_trans_pos);

    /* Detect exact runtime parameter types to avoid boxing/width mismatches */
    if (m_gd_set_play_secs) {
        const Il2CppType *pt = il2cpp_method_get_param(m_gd_set_play_secs, 0);
        g_play_secs_is_float = type_name_is(pt, "System.Single");
    }
    if (m_app_set_play_dur) {
        const Il2CppType *pt = il2cpp_method_get_param(m_app_set_play_dur, 0);
        g_play_dur_is_float = type_name_is(pt, "System.Single");
    }
    if (m_ac_ach_completed) {
        const Il2CppType *pt = il2cpp_method_get_param(m_ac_ach_completed, 0);
        char *tn = pt ? il2cpp_type_get_name(pt) : NULL;
        g_ach_param_is_ref = (tn && (strcmp(tn, "System.Enum") == 0 || strcmp(tn, "System.Object") == 0));
        aa_log("sig: AchievementCompleted(param0=%s -> ref=%d), SetTotalPlaySeconds(float=%d), set_totalPlayDuration(float=%d)",
               tn ? tn : "?", g_ach_param_is_ref, g_play_secs_is_float, g_play_dur_is_float);
        if (tn) il2cpp_free(tn);
    }

    /* Field offsets by name */
    Il2CppFieldInfo *fi;
    fi = F(c_app, "gameCamera");      off_app_gamecam = fi ? il2cpp_field_get_offset(fi) : 0;
    fi = F(c_app, "serializedPrefs"); off_app_serprefs = fi ? il2cpp_field_get_offset(fi) : 0;
    fi = F(c_collectable, "unlocksWithCollectable"); off_col_unlocks_with = fi ? il2cpp_field_get_offset(fi) : 0;
    fi = F(c_puzzle,      "unlocksWithCollectable"); off_puz_unlocks_with = fi ? il2cpp_field_get_offset(fi) : 0;
    fi = F(c_portal,      "unlocksWithCollectable"); off_por_unlocks_with = fi ? il2cpp_field_get_offset(fi) : 0;
    fi = F(c_simple,      "unlocksWithCollectable"); off_sim_unlocks_with = fi ? il2cpp_field_get_offset(fi) : 0;

    static const char *const portal_fields[5] = {
        "closeUpAnimationDuration",
        "jumpToSceneDuration",
        "jumpToSceneBlackFadeDuration",
        "jumpToSceneBlackFadeDelay",
        "jumpToSceneBlackDelay",
    };
    for (int k = 0; k < 5; k++) {
        fi = F(c_portal, portal_fields[k]);
        off_por_trans[k] = fi ? il2cpp_field_get_offset(fi) : 0;
    }
    aa_log("offsets: gameCam=0x%zX serPrefs=0x%zX unlocksWith=[0x%zX,0x%zX,0x%zX,0x%zX] portalDur=[0x%zX,0x%zX,0x%zX,0x%zX,0x%zX]",
           off_app_gamecam, off_app_serprefs,
           off_col_unlocks_with, off_puz_unlocks_with, off_por_unlocks_with, off_sim_unlocks_with,
           off_por_trans[0], off_por_trans[1], off_por_trans[2], off_por_trans[3], off_por_trans[4]);

    NEED(c_app && c_appcore_complete && c_userdata && c_gamedata && c_scenebase && c_sceneobj, "core game classes");
    NEED(c_collectable && c_puzzle && c_portal && c_simple && c_gamecam && c_serprefs, "scene entity classes");
    NEED(m_app_get_state && m_app_get_play_dur && m_app_set_play_dur && m_ac_get_inst && m_ac_get_cur_scene, "AppDelegate/AppCore methods");
    NEED(m_ud_get_gd && m_gd_get_play_secs && m_gd_set_play_secs && m_gd_set_col_state && m_gd_set_col_used, "GameDataContainer methods");
    NEED(m_sb_refresh_inv && m_col_get_state && m_col_set_state && m_puz_get_state && m_puz_set_state && m_por_get_state && m_por_set_state, "Scene/Object state methods");
    NEED(m_time_get_ts && m_time_set_ts && m_obj_find_by_type && m_cam_w2s && m_comp_transform && m_trans_pos, "UnityEngine methods");

    Il2CppMethodInfo *mu = M(c_app, "Update", 0);
    void **slot = (void **)mu;
    if (slot) {
        aa_log("AppDelegate.Update MethodInfo=%p slot0=%p", (void *)mu, slot[0]);
    }
    if (slot && slot[0] && missing == 0) {
        o_update = (FnUpdate)slot[0];
        __atomic_store_n(&slot[0], (void *)hk_update, __ATOMIC_RELEASE);
        __atomic_store_n(&g_hooks_ok, 1, __ATOMIC_RELEASE);
        aa_log("hook: AppDelegate.Update installed at %p (MethodInfo=%p)", (void *)o_update, (void *)mu);
    } else {
        aa_log("hook: AppDelegate.Update NOT installed (MethodInfo=%p slot0=%p missing=%d)",
               (void *)mu, slot ? slot[0] : NULL, missing);
    }

    if (g_selftest_mode) {
        AaSnapshot s;
        aa_get_snapshot(&s);
        write_selftest_report(&s, "init_done");
    }
}
