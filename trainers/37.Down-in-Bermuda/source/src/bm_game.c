/*
 *  Down in Bermuda trainer - game logic (Unity 6 IL2CPP, everything looked up by name).
 *
 *  Down in Bermuda is a puzzle game: no health, no money, no jump.  So there is
 *  no god mode / money / jump here (README says so).  What exists, and what this
 *  file drives through the game's own methods:
 *    Bermuda.Data.UserData.GameData  (GameDataContainer): SetWorldUnlocked,
 *        SetKeyCollected, SetKeysCollectedPerWorld, SetRelicsCollectedPerWorld,
 *        SetMapsCollectedPerWorld ...
 *    WorldStats.GetWorldData(scene) -> WorldTotalsData (the totals per island)
 *    StarGate.StarsCollected / RequiredStarCount / DebugSkipUnlockCheck
 *    Star / Relic / Key / Map / Memory objects (item markers)
 *    UnityEngine.Time.timeScale (time x2)
 *
 *  The per-frame tick is a MinHook detour of AppDelegate.Update (a singleton that
 *  lives for the whole run), so every change happens on the game's main thread.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <stdarg.h>

#include "bm_trainer.h"
#include "MinHook.h"

/* scene ids (SceneType, read live with Enum.ToString): Turtle 3, SecretBase 4, Forest 5, Whirlpool 6, Relic 7,
 * Viking 8, Scifi 9, Shipwreck 10, Lava 11, Labyrinth 12, Temple 13, Icy 14.  WorldStats.UsesWorldData filters
 * out the ones that are not islands. */
#define SC_FIRST_WORLD 3
#define SC_LAST_WORLD  14
#define KEY_FIRST 1
#define KEY_LAST  7

/* ------------------------------------------------------------------ state */
static volatile LONG g_f[BM_F_COUNT];
static volatile LONG g_q[BM_A_COUNT];
static volatile LONG g_fx[BM_F_COUNT];
static volatile LONG g_have, g_ticks, g_hooks_ok;
static void *g_app;                                   /* AppDelegate instance */

static CRITICAL_SECTION g_snap_cs;
static BmSnapshot g_snap;

static Il2CppClass *c_app, *c_userdata, *c_gamedata, *c_worldstats, *c_wtd, *c_stargate, *c_star, *c_relic,
                   *c_key, *c_map, *c_memory, *c_collectable, *c_time, *c_camera, *c_component, *c_transform,
                   *c_object;
static Il2CppMethodInfo *m_get_gamedata, *m_set_unlocked, *m_get_unlocked, *m_set_key, *m_get_key,
    *m_set_keys_pw, *m_set_relics_pw, *m_set_maps_pw, *m_get_relics, *m_get_relics_total, *m_get_maps_pw,
    *m_uses_world, *m_get_world_data, *m_get_timescale, *m_set_timescale, *m_find_objects,
    *m_sg_set_stars, *m_sg_required, *m_sg_get_stars, *m_get_collected, *m_cam_main, *m_cam_w2s,
    *m_cam_pw, *m_cam_ph, *m_get_transform, *m_get_position;
static size_t off_wtd_relics, off_wtd_keys, off_wtd_maps, off_sg_debugskip, off_sc_cam, off_sc_type;
static Il2CppClass *c_scenecam, *c_behaviour, *c_gameobject;
static Il2CppMethodInfo *m_beh_enabled, *m_get_gameobject, *m_go_active;

static float g_ts_applied;                            /* the value we wrote to Time.timeScale (0 = none) */

static LONG g_mk_frame;

/* ------------------------------------------------------------------ il2cpp helpers */
static Il2CppMethodInfo *M(Il2CppClass *c, const char *name, int argc) {
    return c ? il2cpp_class_get_method_from_name(c, name, argc) : NULL;
}

static Il2CppObject *inv(Il2CppMethodInfo *m, void *obj, void **args) {
    if (!m) return NULL;
    Il2CppObject *exc = NULL;
    Il2CppObject *r = il2cpp_runtime_invoke(m, obj, args, &exc);
    if (exc) {
        static volatile LONG n;
        if (InterlockedIncrement(&n) <= 25) bm_log("invoke %s raised a managed exception", il2cpp_method_get_name(m));
        return NULL;
    }
    return r;
}

static int unbox_i(Il2CppObject *o, int def) { return o ? *(int32_t *)il2cpp_object_unbox(o) : def; }
static int unbox_b(Il2CppObject *o, int def) { return o ? (*(uint8_t *)il2cpp_object_unbox(o) != 0) : def; }
static float unbox_f(Il2CppObject *o, float def) { return o ? *(float *)il2cpp_object_unbox(o) : def; }

static void set_scene_int(Il2CppMethodInfo *m, void *gd, int scene, int v) {
    void *a[2] = { &scene, &v };
    inv(m, gd, a);
}

static void *game_data(void) { return inv(m_get_gamedata, NULL, NULL); }

static int world_used(int sc) {
    void *ws = NULL;
    if (g_app && c_app) {
        Il2CppFieldInfo *f = il2cpp_class_get_field_from_name(c_app, "WorldStats");
        if (f) memcpy(&ws, (char *)g_app + il2cpp_field_get_offset(f), sizeof ws);
    }
    if (!ws || !m_uses_world) return 1;
    void *a[1] = { &sc };
    return unbox_b(inv(m_uses_world, ws, a), 1);
}

/* totals of one island from WorldStats.GetWorldData (boxed struct) */
static int world_totals(int sc, int *relics, int *keys, int *maps) {
    *relics = *keys = *maps = 0;
    void *ws = NULL;
    Il2CppFieldInfo *f = c_app ? il2cpp_class_get_field_from_name(c_app, "WorldStats") : NULL;
    if (f && g_app) memcpy(&ws, (char *)g_app + il2cpp_field_get_offset(f), sizeof ws);
    if (!ws || !m_get_world_data) return 0;
    void *a[1] = { &sc };
    Il2CppObject *b = inv(m_get_world_data, ws, a);
    if (!b) return 0;
    char *d = (char *)il2cpp_object_unbox(b);
    memcpy(relics, d + off_wtd_relics, 4);
    memcpy(keys,   d + off_wtd_keys,   4);
    memcpy(maps,   d + off_wtd_maps,   4);
    return 1;
}

/* every live object of a class (FindObjectsByType(Type, SortMode.None)); array data starts at +0x20 */
static Il2CppArray *find_objects(Il2CppClass *c, uint32_t *n) {
    *n = 0;
    if (!c || !m_find_objects) return NULL;
    Il2CppObject *t = il2cpp_type_get_object(il2cpp_class_get_type(c));
    int sort = 0;
    void *a[2] = { t, &sort };
    Il2CppObject *arr = inv(m_find_objects, NULL, a);
    if (!arr) return NULL;
    *n = il2cpp_array_length((Il2CppArray *)arr);
    return (Il2CppArray *)arr;
}
#define ARR(a, i) (((Il2CppObject **)((char *)(a) + 0x20))[i])

/* ------------------------------------------------------------------ actions */
static const char *const ACTION_EN[BM_A_COUNT] = {
    "All islands unlocked", "Star map revealed", "Star gates filled", "All keys collected", "All relics collected",
    "Diagnostics written to bermuda_trainer.log" };
static const char *const ACTION_VI[BM_A_COUNT] = {
    "Đã mở khóa tất cả các đảo", "Đã mở toàn bộ bản đồ sao", "Đã nạp đủ sao cho các cổng", "Đã nhận tất cả chìa khóa",
    "Đã nhận tất cả di vật", "Đã ghi chẩn đoán vào bermuda_trainer.log" };

static void act_unlock(void *gd) {
    int n = 0, was = 0;
    for (int sc = SC_FIRST_WORLD; sc <= SC_LAST_WORLD; sc++) {
        if (!world_used(sc)) continue;
        void *a[1] = { &sc };
        was += unbox_b(inv(m_get_unlocked, gd, a), 0);
        int one = 1; void *b[2] = { &sc, &one };
        inv(m_set_unlocked, gd, b);
        n++;
    }
    bm_log("unlock: %d islands set unlocked (%d were already)", n, was);
}

static void act_reveal(void *gd) {
    int n = 0, tot = 0;
    for (int sc = SC_FIRST_WORLD; sc <= SC_LAST_WORLD; sc++) {
        int r, k, m;
        if (!world_used(sc) || !world_totals(sc, &r, &k, &m)) continue;
        set_scene_int(m_set_maps_pw, gd, sc, m);
        n++; tot += m;
    }
    bm_log("reveal: maps set to total on %d islands (%d maps)", n, tot);
}

static void act_keys(void *gd) {
    for (int k = KEY_FIRST; k <= KEY_LAST; k++) {
        int one = 1; void *a[2] = { &k, &one };
        inv(m_set_key, gd, a);
    }
    int n = 0, tot = 0;
    for (int sc = SC_FIRST_WORLD; sc <= SC_LAST_WORLD; sc++) {
        int r, k, m;
        if (!world_used(sc) || !world_totals(sc, &r, &k, &m)) continue;
        set_scene_int(m_set_keys_pw, gd, sc, k);
        n++; tot += k;
    }
    bm_log("keys: key types 1..%d set, per-world keys set to total on %d islands (%d keys)", KEY_LAST, n, tot);
}

static void act_relics(void *gd) {
    int n = 0, tot = 0;
    for (int sc = SC_FIRST_WORLD; sc <= SC_LAST_WORLD; sc++) {
        int r, k, m;
        if (!world_used(sc) || !world_totals(sc, &r, &k, &m)) continue;
        set_scene_int(m_set_relics_pw, gd, sc, r);
        n++; tot += r;
    }
    bm_log("relics: per-world relics set to total on %d islands (%d relics)", n, tot);
}

static void act_stars(void) {
    uint32_t n; int filled = 0;
    Il2CppArray *arr = find_objects(c_stargate, &n);
    for (uint32_t i = 0; arr && i < n; i++) {
        Il2CppObject *g = ARR(arr, i);
        if (!g) continue;
        int req = unbox_i(inv(m_sg_required, g, NULL), 0);
        int have = unbox_i(inv(m_sg_get_stars, g, NULL), 0);
        if (req > 0) {
            void *a[1] = { &req };
            inv(m_sg_set_stars, g, a);
            bm_log("stars: gate %u had %d / %d -> now %d", i, have, req, unbox_i(inv(m_sg_get_stars, g, NULL), -1));
            filled++;
        }
    }
    bm_log("stars: %d star gates in the loaded scene(s) filled", filled);
}

static void act_diag(void *gd) {
    bm_log("diag: ticks=%ld timescale=%.2f app=%p gamedata=%p", g_ticks, unbox_f(inv(m_get_timescale, NULL, NULL), -1.0f), g_app, gd);
    if (gd) {
        for (int sc = SC_FIRST_WORLD; sc <= SC_LAST_WORLD; sc++) {
            int r = 0, k = 0, m = 0; world_totals(sc, &r, &k, &m);
            void *a[1] = { &sc };
            bm_log("diag: scene %d used=%d unlocked=%d relics %d/%d keys %d/%d maps %d/%d", sc, world_used(sc),
                   unbox_b(inv(m_get_unlocked, gd, a), -1),
                   unbox_i(inv(M(c_gamedata, "GetRelicsCollectedPerWorld", 1), gd, a), -1), r,
                   unbox_i(inv(M(c_gamedata, "GetKeysCollectedPerWorld", 1), gd, a), -1), k,
                   unbox_i(inv(m_get_maps_pw, gd, a), -1), m);
        }
        for (int k = KEY_FIRST; k <= KEY_LAST; k++) {
            void *a[1] = { &k };
            bm_log("diag: key %d collected=%d", k, unbox_b(inv(m_get_key, gd, a), -1));
        }
        bm_log("diag: relics %d / %d", unbox_i(inv(m_get_relics, gd, NULL), -1), unbox_i(inv(m_get_relics_total, gd, NULL), -1));
    }
    static Il2CppClass **cl[] = { &c_star, &c_relic, &c_key, &c_map, &c_memory, &c_stargate };
    static const char *const nm[] = { "Star", "Relic", "Key", "Map", "Memory", "StarGate" };
    for (int i = 0; i < 6; i++) {
        uint32_t n; find_objects(*cl[i], &n);
        bm_log("diag: %s objects in scene: %u", nm[i], n);
    }
}

static void run_actions(void) {
    for (int i = 0; i < BM_A_COUNT; i++) {
        if (InterlockedExchange(&g_q[i], 0) <= 0) continue;
        void *gd = game_data();
        if (!gd && i != BM_A_STARS && i != BM_A_DIAG) {
            bm_log("action %d: no game data yet (no save loaded)", i);
            bm_overlay_toast("Load or start a game first", "Hãy tải save hoặc bắt đầu game trước");
            continue;
        }
        switch (i) {
        case BM_A_UNLOCK: act_unlock(gd); break;
        case BM_A_REVEAL: act_reveal(gd); break;
        case BM_A_STARS:  act_stars(); break;
        case BM_A_KEYS:   act_keys(gd); break;
        case BM_A_RELICS: act_relics(gd); break;
        case BM_A_DIAG:   act_diag(gd); break;
        }
    }
}

/* ------------------------------------------------------------------ toggles */
static void apply_time(void) {
    float cur = unbox_f(inv(m_get_timescale, NULL, NULL), -1.0f);
    if (cur < 0.0f) return;
    if (g_f[BM_F_TIME2]) {
        /* only speed up normal play (1.0); paused (0) or other game values are left alone */
        if (fabsf(cur - 1.0f) < 0.01f) { float v = 2.0f; void *a[1] = { &v }; inv(m_set_timescale, NULL, a); g_ts_applied = 2.0f; }
    } else if (g_ts_applied != 0.0f) {
        if (fabsf(cur - g_ts_applied) < 0.01f) { float v = 1.0f; void *a[1] = { &v }; inv(m_set_timescale, NULL, a); }
        g_ts_applied = 0.0f;
    }
}

static void apply_gates(int on) {
    uint32_t n;
    Il2CppArray *arr = find_objects(c_stargate, &n);
    for (uint32_t i = 0; arr && i < n; i++) {
        Il2CppObject *g = ARR(arr, i);
        if (g) *((uint8_t *)g + off_sg_debugskip) = on ? 1 : 0;
    }
}

/* ------------------------------------------------------------------ markers */
/* One pass per scan: find the objects, drop the collected ones, project to the screen, keep only coordinates.
 * No object pointer survives the call, so nothing can go stale between frames. */
/* Camera.main is null in this game (no MainCamera tag): use the Camera of the game's own SceneCamera scripts
 * (the first one that is enabled and active), fall back to Camera.main. */
static Il2CppObject *pick_camera(void) {
    static int logged;
    Il2CppObject *best = NULL;
    uint32_t n; Il2CppArray *arr = find_objects(c_scenecam, &n);
    for (uint32_t i = 0; arr && i < n; i++) {
        Il2CppObject *sc = ARR(arr, i);
        if (!sc || !off_sc_cam) continue;
        Il2CppObject *cam; memcpy(&cam, (char *)sc + off_sc_cam, sizeof cam);
        if (!cam) continue;
        int en = unbox_b(inv(m_beh_enabled, cam, NULL), 0);
        Il2CppObject *go = inv(m_get_gameobject, cam, NULL);
        int act = go ? unbox_b(inv(m_go_active, go, NULL), 0) : 0;
        int type = 0; if (off_sc_type) memcpy(&type, (char *)sc + off_sc_type, sizeof type);
        if (logged < 8) { logged++; bm_log("camera: SceneCamera %u/%u type %d enabled=%d active=%d size %dx%d", i, n, type, en, act,
                                         unbox_i(inv(m_cam_pw, cam, NULL), 0), unbox_i(inv(m_cam_ph, cam, NULL), 0)); }
        if (en && act && !best) best = cam;
    }
    return best ? best : inv(m_cam_main, NULL, NULL);
}

static void markers_scan(BmSnapshot *s) {
    s->n_markers = 0;
    memset(s->marker_counts, 0, sizeof s->marker_counts);
    Il2CppObject *cam = pick_camera();
    if (!cam) return;
    s->cam_w = (float)unbox_i(inv(m_cam_pw, cam, NULL), 0);
    s->cam_h = (float)unbox_i(inv(m_cam_ph, cam, NULL), 0);
    Il2CppClass *cl[BM_K_COUNT] = { c_star, c_relic, c_key, c_map, c_memory };
    static int traced;
    int trace = 0;
    for (int k = 0; k < BM_K_COUNT; k++) {
        uint32_t n; Il2CppArray *arr;
        arr = find_objects(cl[k], &n);
        if (k == 0 && n > 0 && traced < 2) trace = 1;          /* log the first two scans that really see objects */
        if (trace) bm_log("scan: kind %d: %u objects", k, n);
        for (uint32_t i = 0; arr && i < n && s->n_markers < BM_MAX_MARKERS; i++) {
            Il2CppObject *o = ARR(arr, i);
            if (!o) continue;
            if (trace) bm_log("scan: kind %d obj %u/%u %p IsCollected", k, i, n, (void *)o);
            if (unbox_b(inv(m_get_collected, o, NULL), 0)) continue;
            if (trace) bm_log("scan:   transform");
            Il2CppObject *tr = inv(m_get_transform, o, NULL);
            if (!tr) continue;
            if (trace) bm_log("scan:   position");
            Il2CppObject *pos = inv(m_get_position, tr, NULL);
            if (!pos) continue;
            float v[3]; memcpy(v, il2cpp_object_unbox(pos), sizeof v);
            void *a[1] = { v };
            if (trace) bm_log("scan:   w2s (%.1f %.1f %.1f)", v[0], v[1], v[2]);
            Il2CppObject *sp = inv(m_cam_w2s, cam, a);
            if (!sp) continue;
            float p[3]; memcpy(p, il2cpp_object_unbox(sp), sizeof p);
            if (trace) bm_log("scan:   -> screen (%.0f %.0f %.1f) cam %.0fx%.0f", p[0], p[1], p[2], s->cam_w, s->cam_h);
            if (p[2] <= 0.0f) continue;
            BmMarker *m = &s->markers[s->n_markers++];
            m->x = p[0]; m->y = p[1]; m->kind = k;
            s->marker_counts[k]++;
        }
    }
    if (trace) { traced++; bm_log("scan: done, %d markers", s->n_markers); }
}

/* ------------------------------------------------------------------ per-frame tick */
static void update_counts(BmSnapshot *s) {
    void *gd = game_data();
    s->unlocked_worlds = s->total_worlds = 0;
    s->keys_have = s->relics_have = s->relics_total = s->maps_have = s->maps_total = 0;
    s->timescale = unbox_f(inv(m_get_timescale, NULL, NULL), -1.0f);
    if (!gd) return;
    for (int sc = SC_FIRST_WORLD; sc <= SC_LAST_WORLD; sc++) {
        if (!world_used(sc)) continue;
        void *a[1] = { &sc };
        s->total_worlds++;
        s->unlocked_worlds += unbox_b(inv(m_get_unlocked, gd, a), 0);
        int r, k, m; world_totals(sc, &r, &k, &m);
        s->maps_have += unbox_i(inv(m_get_maps_pw, gd, a), 0);
        s->maps_total += m;
    }
    for (int k = KEY_FIRST; k <= KEY_LAST; k++) { void *a[1] = { &k }; s->keys_have += unbox_b(inv(m_get_key, gd, a), 0); }
    s->relics_have = unbox_i(inv(m_get_relics, gd, NULL), 0);
    s->relics_total = unbox_i(inv(m_get_relics_total, gd, NULL), 0);
}

static void poll_cmd_file(void) {
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\trainer_cmd.txt", bm_dir());
    FILE *f = fopen(p, "r");
    if (!f) return;
    char line[128];
    char cmds[16][128]; int nc = 0;
    while (fgets(line, sizeof line, f) && nc < 16) { line[strcspn(line, "\r\n")] = 0; if (line[0]) strcpy(cmds[nc++], line); }
    fclose(f);
    DeleteFileA(p);
    for (int i = 0; i < nc; i++) {
        const char *c = cmds[i];
        bm_log("cmd file: %s", c);
        if (!strcmp(c, "unlock")) bm_action(BM_A_UNLOCK);
        else if (!strcmp(c, "reveal")) bm_action(BM_A_REVEAL);
        else if (!strcmp(c, "stars")) bm_action(BM_A_STARS);
        else if (!strcmp(c, "keys")) bm_action(BM_A_KEYS);
        else if (!strcmp(c, "relics")) bm_action(BM_A_RELICS);
        else if (!strcmp(c, "diag")) bm_action(BM_A_DIAG);
        else if (!strcmp(c, "time2")) bm_feature_toggle(BM_F_TIME2);
        else if (!strcmp(c, "markers")) bm_feature_toggle(BM_F_MARKERS);
        else if (!strcmp(c, "gates")) bm_feature_toggle(BM_F_GATES);
        else if (!strcmp(c, "menu")) bm_overlay_toggle_menu();
        else if (!strncmp(c, "invoke ", 7)) {          /* developer hook: invoke <Class> <Method>  (first live object, no arguments) */
            char cn[64], mn[64];
            if (sscanf(c + 7, "%63s %63s", cn, mn) == 2) {
                Il2CppClass *k = bm_find_class("", cn);
                uint32_t n = 0; Il2CppArray *arr = find_objects(k, &n);
                Il2CppMethodInfo *m = M(k, mn, 0);
                bm_log("invoke %s.%s: class=%p objects=%u method=%p", cn, mn, (void *)k, n, (void *)m);
                if (arr && n && m) inv(m, ARR(arr, 0), NULL);
            }
        }
    }
}

static void tick(void) {
    LONG n = InterlockedIncrement(&g_ticks);
    if ((n % 60) == 1) poll_cmd_file();
    run_actions();

    for (int i = 0; i < BM_F_COUNT; i++) {
        if (!InterlockedExchange(&g_fx[i], 0)) continue;
        if (i == BM_F_GATES) apply_gates((int)g_f[i]);
        if (i == BM_F_MARKERS && !g_f[i]) { EnterCriticalSection(&g_snap_cs); g_snap.n_markers = 0; LeaveCriticalSection(&g_snap_cs); }
    }
    apply_time();
    if (g_f[BM_F_GATES] && (n % 60) == 0) apply_gates(1);

    BmSnapshot *s = &g_snap;
    if ((n % 30) == 0) {
        BmSnapshot tmp; memset(&tmp, 0, sizeof tmp);
        update_counts(&tmp);
        EnterCriticalSection(&g_snap_cs);
        s->timescale = tmp.timescale; s->unlocked_worlds = tmp.unlocked_worlds; s->total_worlds = tmp.total_worlds;
        s->keys_have = tmp.keys_have; s->relics_have = tmp.relics_have; s->relics_total = tmp.relics_total;
        s->maps_have = tmp.maps_have; s->maps_total = tmp.maps_total;
        LeaveCriticalSection(&g_snap_cs);
    }
    if (g_f[BM_F_MARKERS] && (++g_mk_frame % 3) == 0) {            /* ~20 scans per second at 60 fps */
        BmSnapshot tmp; memset(&tmp, 0, sizeof tmp);
        markers_scan(&tmp);
        EnterCriticalSection(&g_snap_cs);
        s->n_markers = tmp.n_markers; s->cam_w = tmp.cam_w; s->cam_h = tmp.cam_h;
        memcpy(s->markers, tmp.markers, sizeof(BmMarker) * (size_t)tmp.n_markers);
        memcpy(s->marker_counts, tmp.marker_counts, sizeof s->marker_counts);
        LeaveCriticalSection(&g_snap_cs);
    }
}

typedef void (*FnUpdate)(void *self, void *mi);
static FnUpdate o_update;
static void hk_update(void *self, void *mi) {
    o_update(self, mi);
    if (self) { g_app = self; InterlockedExchange(&g_have, 1); tick(); }
}

/* ------------------------------------------------------------------ public API */
static const char *const FEATURE_EN[BM_F_COUNT] = { "Time x2", "Item markers", "Gate debug skip" };
static const char *const FEATURE_VI[BM_F_COUNT] = { "Thời gian x2", "Đánh dấu vật phẩm", "Bỏ qua điều kiện cổng" };

int bm_feature_get(int id) { return (id >= 0 && id < BM_F_COUNT) ? (g_f[id] != 0) : 0; }

void bm_feature_set(int id, int on) {
    if (id < 0 || id >= BM_F_COUNT) return;
    on = on ? 1 : 0;
    if (InterlockedExchange(&g_f[id], on) == on) return;
    bm_log("toggle %s -> %d", FEATURE_EN[id], on);
    char en[96], vi[96];
    snprintf(en, sizeof en, "%s: %s", FEATURE_EN[id], on ? "ON" : "OFF");
    snprintf(vi, sizeof vi, "%s: %s", FEATURE_VI[id], on ? "BẬT" : "TẮT");
    bm_overlay_toast(en, vi);
    InterlockedExchange(&g_fx[id], 1);
}
void bm_feature_toggle(int id) { bm_feature_set(id, !bm_feature_get(id)); }

void bm_action(int id) {
    if (id < 0 || id >= BM_A_COUNT) return;
    InterlockedIncrement(&g_q[id]);
    bm_overlay_toast(ACTION_EN[id], ACTION_VI[id]);
}

void bm_get_snapshot(BmSnapshot *out) {
    EnterCriticalSection(&g_snap_cs);
    *out = g_snap;
    LeaveCriticalSection(&g_snap_cs);
    out->have_game = g_have ? 1 : 0;
    out->hooks_ok = g_hooks_ok;
    out->ticks = g_ticks;
    for (int i = 0; i < BM_F_COUNT; i++) out->toggles[i] = (int)g_f[i];
}

/* ------------------------------------------------------------------ hotkeys (F-keys, only while the game window is in front) */
static int fg_is_game(void) {
    HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (!fg) return 0;
    GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}

static void on_hotkey(int idx) {
    switch (idx) {
    case 0:  bm_action(BM_A_UNLOCK); break;            /* F1  */
    case 1:  bm_action(BM_A_REVEAL); break;            /* F2  */
    case 2:  bm_action(BM_A_STARS); break;             /* F3  */
    case 3:  bm_action(BM_A_KEYS); break;              /* F4  */
    case 4:  bm_action(BM_A_RELICS); break;            /* F5  */
    case 5:  bm_feature_toggle(BM_F_TIME2); break;     /* F6  */
    case 6:  bm_feature_toggle(BM_F_MARKERS); break;   /* F7  */
    case 7:  bm_feature_toggle(BM_F_GATES); break;     /* F8  */
    case 8:  bm_overlay_toggle_menu(); break;          /* F9  */
    case 9:  bm_overlay_toggle_language(); break;      /* F11 */
    case 10: bm_action(BM_A_DIAG); break;              /* F12 */
    case 11: bm_overlay_toggle_menu(); break;          /* Insert */
    }
}

static DWORD WINAPI hotkey_thread(LPVOID p) {
    (void)p;
    static const int keys[12] = { VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, VK_F6, VK_F7, VK_F8, VK_F9, VK_F11, VK_F12, VK_INSERT };
    int prev[12]; memset(prev, 0, sizeof prev);
    for (;;) {
        int fg = fg_is_game() && !(GetAsyncKeyState(VK_MENU) & 0x8000);
        for (int i = 0; i < 12; i++) {
            int down = fg && (GetAsyncKeyState(keys[i]) & 0x8000) != 0;
            if (down && !prev[i]) on_hotkey(i);
            prev[i] = down;
        }
        Sleep(15);
    }
    return 0;
}

/* ------------------------------------------------------------------ start */
#define NEED(x, what) do { if (!(x)) { bm_log("missing: %s", what); missing++; } } while (0)

void bm_game_start(void) {
    InitializeCriticalSection(&g_snap_cs);
    int missing = 0;
    c_app = bm_find_class("", "AppDelegate");
    c_userdata = bm_find_class("Bermuda.Data", "UserData");
    c_gamedata = bm_find_class("Bermuda.Data", "GameDataContainer");
    c_worldstats = bm_find_class("", "WorldStats");
    c_wtd = bm_find_class("", "WorldTotalsData");
    c_stargate = bm_find_class("", "StarGate");
    c_star = bm_find_class("", "Star");
    c_relic = bm_find_class("", "Relic");
    c_key = bm_find_class("", "Key");           /* first match: the Collectable subclass (the others are Dreamteck keys) */
    c_map = bm_find_class("", "Map");
    c_memory = bm_find_class("", "Memory");
    c_collectable = bm_find_class("", "Collectable");
    c_time = bm_find_class("UnityEngine", "Time");
    c_camera = bm_find_class("UnityEngine", "Camera");
    c_component = bm_find_class("UnityEngine", "Component");
    c_transform = bm_find_class("UnityEngine", "Transform");
    c_object = bm_find_class("UnityEngine", "Object");
    bm_log("classes: app=%p userdata=%p gamedata=%p worldstats=%p wtd=%p stargate=%p star=%p relic=%p key=%p map=%p memory=%p collectable=%p",
           (void *)c_app, (void *)c_userdata, (void *)c_gamedata, (void *)c_worldstats, (void *)c_wtd, (void *)c_stargate,
           (void *)c_star, (void *)c_relic, (void *)c_key, (void *)c_map, (void *)c_memory, (void *)c_collectable);

    m_get_gamedata = M(c_userdata, "get_GameData", 0);
    m_set_unlocked = M(c_gamedata, "SetWorldUnlocked", 2);
    m_get_unlocked = M(c_gamedata, "GetWorldUnlocked", 1);
    m_set_key = M(c_gamedata, "SetKeyCollected", 2);
    m_get_key = M(c_gamedata, "GetKeyCollected", 1);
    m_set_keys_pw = M(c_gamedata, "SetKeysCollectedPerWorld", 2);
    m_set_relics_pw = M(c_gamedata, "SetRelicsCollectedPerWorld", 2);
    m_set_maps_pw = M(c_gamedata, "SetMapsCollectedPerWorld", 2);
    m_get_maps_pw = M(c_gamedata, "GetMapsCollectedPerWorld", 1);
    m_get_relics = M(c_gamedata, "GetRelicsCollected", 0);
    m_get_relics_total = M(c_gamedata, "GetRelicsTotal", 0);
    m_uses_world = M(c_worldstats, "UsesWorldData", 1);
    m_get_world_data = M(c_worldstats, "GetWorldData", 1);
    m_get_timescale = M(c_time, "get_timeScale", 0);
    m_set_timescale = M(c_time, "set_timeScale", 1);
    /* Object.FindObjectsByType has a (Type, SortMode) and a generic (Inactive, SortMode) 2-argument overload: pick by parameter type */
    if (c_object) {
        void *it = NULL; Il2CppMethodInfo *mi;
        while ((mi = il2cpp_class_get_methods(c_object, &it)) != NULL) {
            if (strcmp(il2cpp_method_get_name(mi), "FindObjectsByType") != 0 || il2cpp_method_get_param_count(mi) != 2) continue;
            char *p0 = il2cpp_type_get_name(il2cpp_method_get_param(mi, 0));
            if (p0 && strcmp(p0, "System.Type") == 0) { m_find_objects = mi; break; }
        }
    }
    /* the item classes must really derive from Collectable (other assemblies could own a "Key" or "Map") */
    {
        Il2CppClass **its[5] = { &c_star, &c_relic, &c_key, &c_map, &c_memory };
        for (int i = 0; i < 5; i++)
            if (*its[i] && il2cpp_class_get_parent(*its[i]) != c_collectable) { bm_log("class %s is not a Collectable subclass - ignored", il2cpp_class_get_name(*its[i])); *its[i] = NULL; }
    }
    m_sg_set_stars = M(c_stargate, "set_StarsCollected", 1);
    m_sg_get_stars = M(c_stargate, "get_StarsCollected", 0);
    m_sg_required = M(c_stargate, "get_RequiredStarCount", 0);
    m_get_collected = M(c_collectable, "get_IsCollected", 0);
    m_cam_main = M(c_camera, "get_main", 0);
    m_cam_w2s = M(c_camera, "WorldToScreenPoint", 1);
    m_cam_pw = M(c_camera, "get_pixelWidth", 0);
    m_cam_ph = M(c_camera, "get_pixelHeight", 0);
    c_scenecam = bm_find_class("", "SceneCamera");
    c_behaviour = bm_find_class("UnityEngine", "Behaviour");
    c_gameobject = bm_find_class("UnityEngine", "GameObject");
    m_beh_enabled = M(c_behaviour, "get_enabled", 0);
    m_get_gameobject = M(c_component, "get_gameObject", 0);
    m_go_active = M(c_gameobject, "get_activeInHierarchy", 0);
    Il2CppFieldInfo *f;
    f = c_scenecam ? il2cpp_class_get_field_from_name(c_scenecam, "Cam") : NULL; off_sc_cam = f ? il2cpp_field_get_offset(f) : 0;
    f = c_scenecam ? il2cpp_class_get_field_from_name(c_scenecam, "CameraType") : NULL; off_sc_type = f ? il2cpp_field_get_offset(f) : 0;
    bm_log("camera: SceneCamera class %p Cam@0x%zX CameraType@0x%zX behaviour.enabled=%p go.active=%p", (void *)c_scenecam, off_sc_cam, off_sc_type, (void *)m_beh_enabled, (void *)m_go_active);
    m_get_transform = M(c_component, "get_transform", 0);
    m_get_position = M(c_transform, "get_position", 0);

    NEED(c_app && c_userdata && c_gamedata && c_worldstats && c_wtd && c_stargate && c_collectable, "game classes");
    NEED(m_get_gamedata && m_set_unlocked && m_get_unlocked && m_set_key && m_get_key && m_set_keys_pw &&
         m_set_relics_pw && m_set_maps_pw && m_get_maps_pw && m_get_relics && m_get_relics_total, "GameDataContainer methods");
    NEED(m_uses_world && m_get_world_data, "WorldStats methods");
    NEED(m_get_timescale && m_set_timescale, "Time.timeScale");
    NEED(m_find_objects, "Object.FindObjectsByType(Type, SortMode)");
    NEED(m_sg_set_stars && m_sg_get_stars && m_sg_required && m_get_collected, "StarGate / Collectable methods");
    NEED(m_cam_main && m_cam_w2s && m_cam_pw && m_cam_ph && m_get_transform && m_get_position, "camera / transform methods");

    /* field offsets by name (boxed value-type offsets include the 0x10 object header) */
    f = c_wtd ? il2cpp_class_get_field_from_name(c_wtd, "TotalRelics") : NULL; off_wtd_relics = f ? il2cpp_field_get_offset(f) - 0x10 : 0;
    f = c_wtd ? il2cpp_class_get_field_from_name(c_wtd, "TotalKeys") : NULL;   off_wtd_keys = f ? il2cpp_field_get_offset(f) - 0x10 : 0;
    f = c_wtd ? il2cpp_class_get_field_from_name(c_wtd, "TotalMaps") : NULL;   off_wtd_maps = f ? il2cpp_field_get_offset(f) - 0x10 : 0;
    f = c_stargate ? il2cpp_class_get_field_from_name(c_stargate, "DebugSkipUnlockCheck") : NULL; off_sg_debugskip = f ? il2cpp_field_get_offset(f) : 0;
    bm_log("offsets: WTD relics=0x%zX keys=0x%zX maps=0x%zX  StarGate.DebugSkipUnlockCheck=0x%zX", off_wtd_relics, off_wtd_keys, off_wtd_maps, off_sg_debugskip);
    NEED(off_wtd_relics && off_wtd_keys && off_wtd_maps && off_sg_debugskip, "field offsets");

    if (MH_Initialize() != MH_OK && MH_Initialize() != MH_ERROR_ALREADY_INITIALIZED) bm_log("MH_Initialize failed");
    Il2CppMethodInfo *mu = M(c_app, "Update", 0);
    void *target = mu ? *(void **)mu : NULL;
    if (target && missing == 0 && MH_CreateHook(target, (void *)hk_update, (void **)&o_update) == MH_OK && MH_EnableHook(target) == MH_OK) {
        InterlockedExchange(&g_hooks_ok, 1);
        bm_log("hook: AppDelegate.Update at %p installed", target);
    } else {
        bm_log("hook: AppDelegate.Update NOT installed (target=%p missing=%d) - features disabled", target, missing);
    }
    bm_overlay_start();
    CreateThread(NULL, 0, hotkey_thread, NULL, 0, NULL);
}
