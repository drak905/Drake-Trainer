/*
 *  Turmoil - macOS game logic (Unity 2020.3.47f1 Mono, Universal arm64 + x86_64).
 *
 *  All Mono classes, fields, and methods are resolved by name at runtime from
 *  Assembly-CSharp, Turmoil, UnityEngine.CoreModule, and mscorlib.
 *  EOSManager is never modified, hooked, or bypassed.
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

#include "tm_trainer.h"

#define FIX32_ONE   65536.0
#define FIX64_ONE   4294967296.0
#define FIX32_MAX_D 32767.0
#define FIX32_MIN_D -32767.0

/* ------------------------------------------------------------------ state */
static int32_t g_f[TM_F_COUNT];
static int32_t g_q[TM_A_COUNT];
static int32_t g_fx[TM_F_COUNT];
static int32_t g_have;
static int32_t g_resolved_ok;
static long    g_ticks;
static long    g_hooks_ok;
static long    g_hooks_total = 5;

static float   g_unit_speed_mult = 2.0f; /* 1.0 .. 4.0 */
static float   g_game_speed_mult = 2.0f; /* 1.0 .. 5.0 */

static int      g_selftest_mode;
static int      g_selftest_stage;
static uint64_t g_start_ms;
static uint64_t g_last_cmd_ms;

static pthread_mutex_t g_snap_mtx = PTHREAD_MUTEX_INITIALIZER;
static TmSnapshot g_snap;

/* Active Level / MainStreet pointers */
static MonoObject *g_level_script;
static MonoObject *g_cur_level;
static MonoObject *g_fg_go;             /* cached GroundForegroundScript.gameObject */
static MonoObject *g_fg_level;          /* Level* associated with g_fg_go */
static int         g_esp_ground_shown;  /* 1 if we toggled _cheatShowGround ON */

/* God Mode timer freeze tracking (per active Level*) */
static MonoObject *g_god_timer_level;
static double      g_god_start_time;
static double      g_god_base_extra_time;

/* LevelConfig baseline cache (restored cleanly when toggles turn OFF) */
#define MAX_ARR_SLOTS 16
typedef struct ArrBaseline {
    TmFix32 vals[MAX_ARR_SLOTS];
    int     n;
} ArrBaseline;

typedef struct ConfigBaseline {
    MonoObject *cfg;
    TmFix32 rig_spillage_chance;
    TmFix32 rig_timer;
    TmFix32 spillage_fine_factor;
    TmFix32 spillage_fine_initial;
    TmFix32 spillage_fine_per_unit;
    TmFix32 ref_overheat_timer;
    TmFix32 ref_oil_burn_rate;
    TmFix32 ref_water_evap_rate;
    TmFix32 ref_oil_leak_rate;
    TmFix32 ref_petrol_leak_rate;
    TmFix32 ref_water_leak_rate;
    TmFix32 heat_resistance;
    TmFix32 rock_drilling_cost;
    TmFix32 drill_water_consumption;

    TmFix32 rig_price;
    TmFix32 rig_drill_price;
    TmFix32 dynamite_price;
    TmFix32 ref_price;
    TmFix32 ref_repair_cost;
    TmFix32 silo_conv_price;
    TmFix32 supersilo_price;
    TmFix32 elbow_price;
    TmFix32 elbow_wrap_price;
    TmFix32 wagon_price;
    TmFix32 mole_price;
    TmFix32 scanner_base_price;
    TmFix32 scanner_radius_price;
    TmFix32 heat_conv_cost;
    TmFix32 dowser_price;
    TmFix32 wagon_herd;
    TmFix32 rig_oil_capacity;
    TmFix32 supersilo_oil_storage;

    TmFix32 dowser_speed;
    TmFix32 mole_speed_mult;
    TmFix32 ref_speed_mult;

    ArrBaseline rig_speed_price;
    ArrBaseline silo_price;
    ArrBaseline pipe_unit_price;
    ArrBaseline wagon_upgrade_price;
    ArrBaseline wagon_max_speed;
    ArrBaseline wagon_accel;
    ArrBaseline wagon_decel;
    ArrBaseline wagon_transfer;
    ArrBaseline pipe_drill_speed;
    ArrBaseline pipe_oil_transfer;
    ArrBaseline pipe_gas_transfer;
    ArrBaseline pipe_water_transfer;
    ArrBaseline silo_oil_storage;
    ArrBaseline wagon_oil_storage;
} ConfigBaseline;
static ConfigBaseline g_cfg_base;

/* Company baseline cache for High Market Prices (F7) */
#define MAX_COMPANY_CACHE 8
typedef struct CompanyBaseline {
    MonoObject *ptr;
    TmFix32     oil_inc;
    TmFix32     petrol_inc;
} CompanyBaseline;
static CompanyBaseline g_comp_base[MAX_COMPANY_CACHE];
static int             g_comp_base_n;
static MonoObject     *g_comp_base_level;

/* Town CampaignUpgrade price baseline cache for F3 */
#define MAX_UPGRADE_CACHE 128
typedef struct UpgradeBaseline {
    MonoObject *ptr;
    int32_t     price;
} UpgradeBaseline;
static UpgradeBaseline g_upg_base[MAX_UPGRADE_CACHE];
static int             g_upg_base_n;
static MonoObject     *g_upg_base_campaign;

/* List<T> method cache */
#define MAX_LIST_CACHE 24
typedef struct ListOps {
    MonoClass  *cls;
    MonoMethod *m_count;
    MonoMethod *m_item;
    MonoMethod *m_contains;
    MonoMethod *m_add;
} ListOps;
static ListOps g_list_cache[MAX_LIST_CACHE];
static int     g_list_cache_n;

/* Mono class / method / field handles */
static MonoClass
    *c_startup, *c_gameupdate, *c_mainstreet, *c_levelscript, *c_groundfg,
    *c_campaign_mgr, *c_timemanager, *c_helper,
    *c_level, *c_leveldata, *c_levelconfig, *c_ground, *c_rig, *c_refinery,
    *c_elbow, *c_pipe, *c_silo, *c_company, *c_well, *c_diamond, *c_artifact,
    *c_gem, *c_lava, *c_campaign, *c_camp_data, *c_tenant, *c_camp_upg, *c_camp_art,
    *c_time, *c_object, *c_component, *c_gameobject, *c_camera;

static MonoMethod
    *m_startup_awake, *m_gameupdate_update, *m_mainstreet_update,
    *m_level_update, *m_level_fixed,
    *m_ms_get_campdata, *m_ms_cheat_art, *m_ms_update_tenant,
    *m_cm_get_camp, *m_cm_get_campdata, *m_tm_is_paused, *m_helper_to_world,
    *m_lvl_get_data, *m_lvl_get_cfg, *m_lvl_cur_time, *m_lvl_dur, *m_lvl_month_end,
    *m_lvl_cheat_money, *m_lvl_cheat_ground, *m_lvl_max_wagon, *m_lvl_max_silo,
    *m_gnd_uv_to_pos, *m_gnd_uncover_range,
    *m_comp_oil_price, *m_comp_petrol_price,
    *m_cd_get_active, *m_td_get_money, *m_td_set_money,
    *m_time_get_ts, *m_time_set_ts, *m_time_set_fdt,
    *m_obj_find_one, *m_comp_get_go, *m_go_set_active,
    *m_cam_main, *m_cam_w2s, *m_cam_pw, *m_cam_ph;

static MonoClassField
    *f_ms_instance, *f_ls_level, *f_ls_init, *f_ls_replay, *f_ls_cam,
    *f_obj_cached_ptr,
    *f_lvl_cheat_ground,
    *f_ld_money, *f_ld_debt, *f_ld_interest, *f_ld_diamonds, *f_ld_dynamite,
    *f_ld_rigs, *f_ld_extra_time, *f_ld_last_month, *f_ld_wagon_tier,
    *f_ld_companies, *f_ld_wells, *f_ld_diamond_list, *f_ld_art_list, *f_ld_gem_list,
    *f_ld_lava_list, *f_ld_rig_list, *f_ld_ref_list, *f_ld_elbow_list,
    *f_ld_pipe_list, *f_ld_silo_list, *f_ld_ground,
    *f_lc_tick_delay, *f_lc_is_deep,
    *f_lc_rig_spill_chance, *f_lc_rig_timer, *f_lc_spill_factor, *f_lc_spill_init, *f_lc_spill_unit,
    *f_lc_ref_overheat, *f_lc_ref_burn, *f_lc_ref_evap, *f_lc_ref_oil_leak, *f_lc_ref_petrol_leak, *f_lc_ref_water_leak,
    *f_lc_heat_res, *f_lc_rock_cost, *f_lc_drill_water,
    *f_lc_rig_price, *f_lc_rig_drill_price, *f_lc_dyn_price, *f_lc_ref_price, *f_lc_ref_repair,
    *f_lc_silo_conv, *f_lc_ssilo_price, *f_lc_elbow_price, *f_lc_elbow_wrap, *f_lc_wagon_price,
    *f_lc_mole_price, *f_lc_scan_base, *f_lc_scan_rad, *f_lc_heat_conv, *f_lc_dowser_price,
    *f_lc_wagon_herd, *f_lc_rig_cap, *f_lc_ssilo_stor,
    *f_lc_dowser_spd, *f_lc_mole_spd, *f_lc_ref_spd,
    *f_lc_rig_spd_price, *f_lc_silo_price, *f_lc_pipe_price, *f_lc_wagon_upg_price,
    *f_lc_wagon_max_spd, *f_lc_wagon_acc, *f_lc_wagon_dec, *f_lc_wagon_xfer,
    *f_lc_pipe_drill, *f_lc_pipe_oil, *f_lc_pipe_gas, *f_lc_pipe_water,
    *f_lc_silo_stor, *f_lc_wagon_stor,
    *f_gnd_skip_fog, *f_gnd_usize, *f_gnd_vsize,
    *f_rig_ovf_timer,
    *f_ref_oh_timer, *f_ref_is_oh, *f_ref_exploded, *f_ref_leak_oil, *f_ref_leak_pet, *f_ref_leak_wat,
    *f_elb_heat, *f_elb_spd_tier, *f_elb_has_drill,
    *f_pipe_tier, *f_silo_tier,
    *f_comp_oil_inc, *f_comp_petrol_inc,
    *f_well_pos, *f_well_supply,
    *f_dia_pos, *f_dia_picked,
    *f_art_pos, *f_art_name, *f_art_picked,
    *f_gem_pos, *f_gem_picked,
    *f_lava_left, *f_lava_top, *f_lava_right, *f_lava_bottom,
    *f_camp_upgrades, *f_camp_artifacts,
    *f_cu_name, *f_cu_price, *f_ca_name,
    *f_td_diamonds, *f_td_dynamites, *f_td_stocks, *f_td_loans, *f_td_bankrupt,
    *f_td_owned_upgs, *f_td_artifacts;

/* ------------------------------------------------------------------ time & fixed-point helpers */
static uint64_t now_ms(void) {
    return clock_gettime_nsec_np(CLOCK_UPTIME_RAW) / 1000000ULL;
}

static TmFix32 fix32_from_double(double d) {
    if (d > FIX32_MAX_D) d = FIX32_MAX_D;
    if (d < FIX32_MIN_D) d = FIX32_MIN_D;
    TmFix32 f;
    f.raw = (int32_t)llround(d * FIX32_ONE);
    return f;
}

static double fix32_to_double(TmFix32 f) {
    return (double)f.raw / FIX32_ONE;
}

static TmFix64 fix64_from_double(double d) {
    TmFix64 f;
    f.raw = (int64_t)llround(d * FIX64_ONE);
    return f;
}

static double fix64_to_double(TmFix64 f) {
    return (double)f.raw / FIX64_ONE;
}

static MonoMethod *M(MonoClass *c, const char *name, int argc) {
    for (MonoClass *cur = c; cur; cur = mono_class_get_parent(cur)) {
        MonoMethod *m = mono_class_get_method_from_name(cur, name, argc);
        if (m) return m;
    }
    return NULL;
}

static MonoClassField *F(MonoClass *c, const char *name) {
    for (MonoClass *cur = c; cur; cur = mono_class_get_parent(cur)) {
        MonoClassField *f = mono_class_get_field_from_name(cur, name);
        if (f) return f;
    }
    return NULL;
}

static MonoMethod *find_method_p1(MonoClass *c, const char *name, MonoClass *p0_cls) {
    if (!c || !p0_cls || !mono_class_get_methods || !mono_method_signature || !mono_class_from_mono_type)
        return NULL;
    void *it = NULL;
    MonoMethod *m;
    while ((m = mono_class_get_methods(c, &it)) != NULL) {
        const char *mn = mono_method_get_name(m);
        if (!mn || strcmp(mn, name) != 0) continue;
        MonoMethodSignature *sig = mono_method_signature(m);
        if (!sig || mono_signature_get_param_count(sig) != 1) continue;
        void *pit = NULL;
        MonoType *pt = mono_signature_get_params(sig, &pit);
        if (pt && mono_class_from_mono_type(pt) == p0_cls) return m;
    }
    return NULL;
}

static MonoMethod *find_method_p2(MonoClass *c, const char *name, MonoClass *p0_cls, MonoClass *p1_cls) {
    if (!c || !p0_cls || !p1_cls || !mono_class_get_methods || !mono_method_signature || !mono_class_from_mono_type)
        return NULL;
    void *it = NULL;
    MonoMethod *m;
    while ((m = mono_class_get_methods(c, &it)) != NULL) {
        const char *mn = mono_method_get_name(m);
        if (!mn || strcmp(mn, name) != 0) continue;
        MonoMethodSignature *sig = mono_method_signature(m);
        if (!sig || mono_signature_get_param_count(sig) != 2) continue;
        void *pit = NULL;
        MonoType *t0 = mono_signature_get_params(sig, &pit);
        MonoType *t1 = mono_signature_get_params(sig, &pit);
        if (t0 && t1 && mono_class_from_mono_type(t0) == p0_cls && mono_class_from_mono_type(t1) == p1_cls)
            return m;
    }
    return NULL;
}

static MonoObject *inv(MonoMethod *m, void *obj, void **args) {
    if (!m || !orig_mono_runtime_invoke) return NULL;
    MonoObject *exc = NULL;
    MonoObject *r = orig_mono_runtime_invoke(m, obj, args, &exc);
    if (exc) {
        static int32_t n;
        if (__atomic_add_fetch(&n, 1, __ATOMIC_ACQ_REL) <= 25)
            tm_log("invoke %s raised a managed exception", mono_method_get_name(m));
        return NULL;
    }
    return r;
}

static int     unbox_i(MonoObject *o, int def)     { return o ? *(int32_t *)mono_object_unbox(o) : def; }
static int     unbox_b(MonoObject *o, int def)     { return o ? (*(uint8_t *)mono_object_unbox(o) != 0) : def; }
static float   unbox_f(MonoObject *o, float def)   { return o ? *(float *)mono_object_unbox(o) : def; }
static TmFix32 unbox_f32(MonoObject *o, TmFix32 d) { return o ? *(TmFix32 *)mono_object_unbox(o) : d; }
static TmVec3  unbox_v3(MonoObject *o) {
    TmVec3 z = {0.0f, 0.0f, 0.0f};
    return o ? *(TmVec3 *)mono_object_unbox(o) : z;
}

static void mono_str_to_utf8(MonoString *s, char *out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    if (!s || !mono_string_length || !mono_string_chars) return;
    int32_t len = mono_string_length(s);
    uint16_t *ch = mono_string_chars(s);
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

/* Field get/set helpers */
static MonoObject *get_ref(MonoObject *o, MonoClassField *f) {
    if (!o || !f) return NULL;
    MonoObject *v = NULL;
    mono_field_get_value(o, f, &v);
    return v;
}
static int32_t get_i32(MonoObject *o, MonoClassField *f, int32_t def) {
    if (!o || !f) return def;
    int32_t v = def;
    mono_field_get_value(o, f, &v);
    return v;
}
static void set_i32(MonoObject *o, MonoClassField *f, int32_t v) {
    if (o && f) mono_field_set_value(o, f, &v);
}
static int get_bool(MonoObject *o, MonoClassField *f, int def) {
    if (!o || !f) return def;
    uint8_t v = def ? 1 : 0;
    mono_field_get_value(o, f, &v);
    return v != 0;
}
static void set_bool(MonoObject *o, MonoClassField *f, int v) {
    if (!o || !f) return;
    uint8_t b = v ? 1 : 0;
    mono_field_set_value(o, f, &b);
}
static TmFix32 get_f32(MonoObject *o, MonoClassField *f) {
    TmFix32 v = {0};
    if (o && f) mono_field_get_value(o, f, &v);
    return v;
}
static void set_f32(MonoObject *o, MonoClassField *f, TmFix32 v) {
    if (o && f) mono_field_set_value(o, f, &v);
}
static TmFix64 get_f64(MonoObject *o, MonoClassField *f) {
    TmFix64 v = {0};
    if (o && f) mono_field_get_value(o, f, &v);
    return v;
}
static void set_f64(MonoObject *o, MonoClassField *f, TmFix64 v) {
    if (o && f) mono_field_set_value(o, f, &v);
}
static TmGamePos get_pos(MonoObject *o, MonoClassField *f) {
    TmGamePos p = {{0}, {0}};
    if (o && f) mono_field_get_value(o, f, &p);
    return p;
}

static int obj_alive(MonoObject *o) {
    if (!o || !f_obj_cached_ptr) return 0;
    void *ptr = NULL;
    mono_field_get_value(o, f_obj_cached_ptr, &ptr);
    return ptr != NULL;
}

/* Generic List<T> helpers */
static ListOps *get_list_ops(MonoObject *list) {
    if (!list) return NULL;
    MonoClass *cls = mono_object_get_class(list);
    if (!cls) return NULL;
    for (int i = 0; i < g_list_cache_n; i++) {
        if (g_list_cache[i].cls == cls) return &g_list_cache[i];
    }
    if (g_list_cache_n >= MAX_LIST_CACHE) return NULL;
    ListOps *lo = &g_list_cache[g_list_cache_n++];
    lo->cls        = cls;
    lo->m_count    = M(cls, "get_Count", 0);
    lo->m_item     = M(cls, "get_Item", 1);
    lo->m_contains = M(cls, "Contains", 1);
    lo->m_add      = M(cls, "Add", 1);
    return lo;
}

static int list_count(MonoObject *list) {
    ListOps *lo = get_list_ops(list);
    if (!lo || !lo->m_count) return 0;
    return unbox_i(inv(lo->m_count, list, NULL), 0);
}

static MonoObject *list_item(MonoObject *list, int idx) {
    ListOps *lo = get_list_ops(list);
    if (!lo || !lo->m_item) return NULL;
    int32_t i = idx;
    void *a[1] = { &i };
    return inv(lo->m_item, list, a);
}

static int list_contains_str(MonoObject *list, MonoString *s) {
    ListOps *lo = get_list_ops(list);
    if (!lo || !lo->m_contains || !s) return 0;
    void *a[1] = { s };
    return unbox_b(inv(lo->m_contains, list, a), 0);
}

static void list_add_str(MonoObject *list, MonoString *s) {
    ListOps *lo = get_list_ops(list);
    if (!lo || !lo->m_add || !s) return;
    void *a[1] = { s };
    inv(lo->m_add, list, a);
}

/* ------------------------------------------------------------------ state queries */
static MonoObject *get_main_street(void) {
    MonoDomain *dom = tm_mono_domain();
    if (!dom || !c_mainstreet || !f_ms_instance) return NULL;
    MonoVTable *vt = mono_class_vtable(dom, c_mainstreet);
    if (!vt) return NULL;
    MonoObject *ms = NULL;
    mono_field_static_get_value(vt, f_ms_instance, &ms);
    return obj_alive(ms) ? ms : NULL;
}

static MonoObject *get_level_script(void) {
    if (obj_alive(g_level_script)) return g_level_script;
    g_level_script = NULL;
    if (!c_levelscript || !m_obj_find_one || !mono_type_get_object) return NULL;
    MonoDomain *dom = tm_mono_domain();
    if (!dom) return NULL;
    MonoObject *t = mono_type_get_object(dom, mono_class_get_type(c_levelscript));
    if (!t) return NULL;
    void *a[1] = { t };
    MonoObject *ls = inv(m_obj_find_one, NULL, a);
    if (obj_alive(ls)) {
        g_level_script = ls;
        return ls;
    }
    return NULL;
}

static MonoObject *get_active_level(void) {
    MonoObject *ls = get_level_script();
    if (!ls || !f_ls_init || !f_ls_level) return NULL;
    if (!get_bool(ls, f_ls_init, 0)) return NULL;
    return get_ref(ls, f_ls_level);
}

static MonoObject *get_campaign_data(void) {
    MonoObject *ms = get_main_street();
    if (ms && m_ms_get_campdata) {
        MonoObject *cd = inv(m_ms_get_campdata, ms, NULL);
        if (cd) return cd;
    }
    return m_cm_get_campdata ? inv(m_cm_get_campdata, NULL, NULL) : NULL;
}

static MonoObject *get_campaign(void) {
    return m_cm_get_camp ? inv(m_cm_get_camp, NULL, NULL) : NULL;
}

/* ------------------------------------------------------------------ baseline caches */
static void capture_arr_baseline(MonoObject *cfg, MonoClassField *f, ArrBaseline *dst) {
    memset(dst, 0, sizeof *dst);
    MonoArray *arr = (MonoArray *)get_ref(cfg, f);
    if (!arr || !mono_array_length || !mono_array_addr_with_size) return;
    int len = (int)mono_array_length(arr);
    if (len > MAX_ARR_SLOTS) len = MAX_ARR_SLOTS;
    dst->n = len;
    for (int i = 0; i < len; i++) {
        TmFix32 *p = (TmFix32 *)mono_array_addr_with_size(arr, (int)sizeof(TmFix32), (uintptr_t)i);
        dst->vals[i] = *p;
    }
}

static void write_arr_const(MonoObject *cfg, MonoClassField *f, TmFix32 val) {
    MonoArray *arr = (MonoArray *)get_ref(cfg, f);
    if (!arr || !mono_array_length || !mono_array_addr_with_size) return;
    int len = (int)mono_array_length(arr);
    for (int i = 0; i < len; i++) {
        TmFix32 *p = (TmFix32 *)mono_array_addr_with_size(arr, (int)sizeof(TmFix32), (uintptr_t)i);
        *p = val;
    }
}

static void write_arr_scaled(MonoObject *cfg, MonoClassField *f, const ArrBaseline *base, double scale) {
    MonoArray *arr = (MonoArray *)get_ref(cfg, f);
    if (!arr || !mono_array_length || !mono_array_addr_with_size) return;
    int len = (int)mono_array_length(arr);
    if (len > base->n) len = base->n;
    for (int i = 0; i < len; i++) {
        TmFix32 *p = (TmFix32 *)mono_array_addr_with_size(arr, (int)sizeof(TmFix32), (uintptr_t)i);
        *p = fix32_from_double(fix32_to_double(base->vals[i]) * scale);
    }
}

static void write_arr_min_floor(MonoObject *cfg, MonoClassField *f, const ArrBaseline *base, double min_val) {
    MonoArray *arr = (MonoArray *)get_ref(cfg, f);
    if (!arr || !mono_array_length || !mono_array_addr_with_size) return;
    int len = (int)mono_array_length(arr);
    for (int i = 0; i < len; i++) {
        TmFix32 *p = (TmFix32 *)mono_array_addr_with_size(arr, (int)sizeof(TmFix32), (uintptr_t)i);
        double cur = (i < base->n) ? fix32_to_double(base->vals[i]) : fix32_to_double(*p);
        if (cur < min_val) cur = min_val;
        *p = fix32_from_double(cur);
    }
}

static void ensure_cfg_baseline(MonoObject *cfg) {
    if (!cfg || g_cfg_base.cfg == cfg) return;
    memset(&g_cfg_base, 0, sizeof g_cfg_base);
    g_cfg_base.cfg = cfg;

    g_cfg_base.rig_spillage_chance     = get_f32(cfg, f_lc_rig_spill_chance);
    g_cfg_base.rig_timer               = get_f32(cfg, f_lc_rig_timer);
    g_cfg_base.spillage_fine_factor    = get_f32(cfg, f_lc_spill_factor);
    g_cfg_base.spillage_fine_initial   = get_f32(cfg, f_lc_spill_init);
    g_cfg_base.spillage_fine_per_unit  = get_f32(cfg, f_lc_spill_unit);
    g_cfg_base.ref_overheat_timer      = get_f32(cfg, f_lc_ref_overheat);
    g_cfg_base.ref_oil_burn_rate       = get_f32(cfg, f_lc_ref_burn);
    g_cfg_base.ref_water_evap_rate     = get_f32(cfg, f_lc_ref_evap);
    g_cfg_base.ref_oil_leak_rate       = get_f32(cfg, f_lc_ref_oil_leak);
    g_cfg_base.ref_petrol_leak_rate    = get_f32(cfg, f_lc_ref_petrol_leak);
    g_cfg_base.ref_water_leak_rate     = get_f32(cfg, f_lc_ref_water_leak);
    g_cfg_base.heat_resistance         = get_f32(cfg, f_lc_heat_res);
    g_cfg_base.rock_drilling_cost      = get_f32(cfg, f_lc_rock_cost);
    g_cfg_base.drill_water_consumption = get_f32(cfg, f_lc_drill_water);

    g_cfg_base.rig_price             = get_f32(cfg, f_lc_rig_price);
    g_cfg_base.rig_drill_price       = get_f32(cfg, f_lc_rig_drill_price);
    g_cfg_base.dynamite_price        = get_f32(cfg, f_lc_dyn_price);
    g_cfg_base.ref_price             = get_f32(cfg, f_lc_ref_price);
    g_cfg_base.ref_repair_cost       = get_f32(cfg, f_lc_ref_repair);
    g_cfg_base.silo_conv_price       = get_f32(cfg, f_lc_silo_conv);
    g_cfg_base.supersilo_price       = get_f32(cfg, f_lc_ssilo_price);
    g_cfg_base.elbow_price           = get_f32(cfg, f_lc_elbow_price);
    g_cfg_base.elbow_wrap_price      = get_f32(cfg, f_lc_elbow_wrap);
    g_cfg_base.wagon_price           = get_f32(cfg, f_lc_wagon_price);
    g_cfg_base.mole_price            = get_f32(cfg, f_lc_mole_price);
    g_cfg_base.scanner_base_price    = get_f32(cfg, f_lc_scan_base);
    g_cfg_base.scanner_radius_price  = get_f32(cfg, f_lc_scan_rad);
    g_cfg_base.heat_conv_cost        = get_f32(cfg, f_lc_heat_conv);
    g_cfg_base.dowser_price          = get_f32(cfg, f_lc_dowser_price);
    g_cfg_base.wagon_herd            = get_f32(cfg, f_lc_wagon_herd);
    g_cfg_base.rig_oil_capacity      = get_f32(cfg, f_lc_rig_cap);
    g_cfg_base.supersilo_oil_storage = get_f32(cfg, f_lc_ssilo_stor);

    g_cfg_base.dowser_speed          = get_f32(cfg, f_lc_dowser_spd);
    g_cfg_base.mole_speed_mult       = get_f32(cfg, f_lc_mole_spd);
    g_cfg_base.ref_speed_mult        = get_f32(cfg, f_lc_ref_spd);

    capture_arr_baseline(cfg, f_lc_rig_spd_price,    &g_cfg_base.rig_speed_price);
    capture_arr_baseline(cfg, f_lc_silo_price,       &g_cfg_base.silo_price);
    capture_arr_baseline(cfg, f_lc_pipe_price,       &g_cfg_base.pipe_unit_price);
    capture_arr_baseline(cfg, f_lc_wagon_upg_price,  &g_cfg_base.wagon_upgrade_price);
    capture_arr_baseline(cfg, f_lc_wagon_max_spd,    &g_cfg_base.wagon_max_speed);
    capture_arr_baseline(cfg, f_lc_wagon_acc,        &g_cfg_base.wagon_accel);
    capture_arr_baseline(cfg, f_lc_wagon_dec,        &g_cfg_base.wagon_decel);
    capture_arr_baseline(cfg, f_lc_wagon_xfer,       &g_cfg_base.wagon_transfer);
    capture_arr_baseline(cfg, f_lc_pipe_drill,       &g_cfg_base.pipe_drill_speed);
    capture_arr_baseline(cfg, f_lc_pipe_oil,         &g_cfg_base.pipe_oil_transfer);
    capture_arr_baseline(cfg, f_lc_pipe_gas,         &g_cfg_base.pipe_gas_transfer);
    capture_arr_baseline(cfg, f_lc_pipe_water,       &g_cfg_base.pipe_water_transfer);
    capture_arr_baseline(cfg, f_lc_silo_stor,        &g_cfg_base.silo_oil_storage);
    capture_arr_baseline(cfg, f_lc_wagon_stor,       &g_cfg_base.wagon_oil_storage);
}

/* ------------------------------------------------------------------ continuous toggle logic */
static void apply_god_mode(MonoObject *lvl, MonoObject *data, MonoObject *cfg, int tick_full) {
    int on = __atomic_load_n(&g_f[TM_F_GOD], __ATOMIC_RELAXED) != 0;
    int chg = __atomic_exchange_n(&g_fx[TM_F_GOD], 0, __ATOMIC_ACQ_REL);
    if (!lvl || !data || !cfg) return;
    ensure_cfg_baseline(cfg);

    if (on) {
        TmFix32 z = {0};
        set_f32(cfg, f_lc_rig_spill_chance, z);
        set_f32(cfg, f_lc_rig_timer, fix32_from_double(30000.0));
        set_f32(cfg, f_lc_spill_factor, z);
        set_f32(cfg, f_lc_spill_init, z);
        set_f32(cfg, f_lc_spill_unit, z);
        set_f32(cfg, f_lc_ref_overheat, fix32_from_double(30000.0));
        set_f32(cfg, f_lc_ref_burn, z);
        set_f32(cfg, f_lc_ref_evap, z);
        set_f32(cfg, f_lc_ref_oil_leak, z);
        set_f32(cfg, f_lc_ref_petrol_leak, z);
        set_f32(cfg, f_lc_ref_water_leak, z);
        set_f32(cfg, f_lc_heat_res, fix32_from_double(1.0));
        set_f32(cfg, f_lc_rock_cost, z);
        set_f32(cfg, f_lc_drill_water, z);

        /* Freeze Level Timer via ExtraTime */
        double cur_time = fix32_to_double(unbox_f32(inv(m_lvl_cur_time, lvl, NULL), z));
        double cur_extra = fix32_to_double(get_f32(data, f_ld_extra_time));
        if (g_god_timer_level != lvl || chg) {
            g_god_timer_level = lvl;
            g_god_start_time = cur_time;
            g_god_base_extra_time = cur_extra;
        }
        double target_extra = g_god_base_extra_time + (cur_time - g_god_start_time);
        if (target_extra < cur_extra) target_extra = cur_extra;
        set_f32(data, f_ld_extra_time, fix32_from_double(target_extra));

        /* Clear rig overflow timers and refinery overheat/explosion/leak states */
        MonoObject *rigs = get_ref(data, f_ld_rig_list);
        int nr = list_count(rigs);
        for (int i = 0; i < nr; i++) {
            MonoObject *rig = list_item(rigs, i);
            if (rig) set_f32(rig, f_rig_ovf_timer, z);
        }
        MonoObject *refs = get_ref(data, f_ld_ref_list);
        int nf = list_count(refs);
        for (int i = 0; i < nf; i++) {
            MonoObject *rf = list_item(refs, i);
            if (!rf) continue;
            set_f32(rf, f_ref_oh_timer, z);
            set_bool(rf, f_ref_is_oh, 0);
            set_bool(rf, f_ref_exploded, 0);
            set_bool(rf, f_ref_leak_oil, 0);
            set_bool(rf, f_ref_leak_pet, 0);
            set_bool(rf, f_ref_leak_wat, 0);
        }
        if (tick_full) {
            MonoObject *elbs = get_ref(data, f_ld_elbow_list);
            int ne = list_count(elbs);
            for (int i = 0; i < ne; i++) {
                MonoObject *eb = list_item(elbs, i);
                if (eb) set_f32(eb, f_elb_heat, z);
            }
        }
    } else if (chg && g_cfg_base.cfg == cfg) {
        g_god_timer_level = NULL;
        set_f32(cfg, f_lc_rig_spill_chance, g_cfg_base.rig_spillage_chance);
        set_f32(cfg, f_lc_rig_timer,        g_cfg_base.rig_timer);
        set_f32(cfg, f_lc_spill_factor,     g_cfg_base.spillage_fine_factor);
        set_f32(cfg, f_lc_spill_init,       g_cfg_base.spillage_fine_initial);
        set_f32(cfg, f_lc_spill_unit,       g_cfg_base.spillage_fine_per_unit);
        set_f32(cfg, f_lc_ref_overheat,     g_cfg_base.ref_overheat_timer);
        set_f32(cfg, f_lc_ref_burn,         g_cfg_base.ref_oil_burn_rate);
        set_f32(cfg, f_lc_ref_evap,         g_cfg_base.ref_water_evap_rate);
        set_f32(cfg, f_lc_ref_oil_leak,     g_cfg_base.ref_oil_leak_rate);
        set_f32(cfg, f_lc_ref_petrol_leak,  g_cfg_base.ref_petrol_leak_rate);
        set_f32(cfg, f_lc_ref_water_leak,   g_cfg_base.ref_water_leak_rate);
        set_f32(cfg, f_lc_heat_res,         g_cfg_base.heat_resistance);
        if (!__atomic_load_n(&g_f[TM_F_UNLIM_MONEY], __ATOMIC_RELAXED))
            set_f32(cfg, f_lc_rock_cost,    g_cfg_base.rock_drilling_cost);
        set_f32(cfg, f_lc_drill_water,      g_cfg_base.drill_water_consumption);
    }
}

static void apply_unlim_money_level(MonoObject *data, MonoObject *cfg) {
    int on = __atomic_load_n(&g_f[TM_F_UNLIM_MONEY], __ATOMIC_RELAXED) != 0;
    int chg = __atomic_exchange_n(&g_fx[TM_F_UNLIM_MONEY], 0, __ATOMIC_ACQ_REL);
    if (!data || !cfg) return;
    ensure_cfg_baseline(cfg);

    if (on) {
        TmFix64 min_money = fix64_from_double(500000.0);
        TmFix64 cur_money = get_f64(data, f_ld_money);
        if (cur_money.raw < min_money.raw) set_f64(data, f_ld_money, min_money);

        TmFix64 z64 = {0};
        set_f64(data, f_ld_debt, z64);
        set_f64(data, f_ld_interest, z64);

        if (get_i32(data, f_ld_diamonds, 0) < 99) set_i32(data, f_ld_diamonds, 99);
        if (get_i32(data, f_ld_dynamite, 0) < 99) set_i32(data, f_ld_dynamite, 99);
        if (get_i32(data, f_ld_rigs, 0) < 99)     set_i32(data, f_ld_rigs, 99);

        TmFix32 z = {0};
        set_f32(cfg, f_lc_rig_price,       z);
        set_f32(cfg, f_lc_rig_drill_price, z);
        set_f32(cfg, f_lc_dyn_price,       z);
        set_f32(cfg, f_lc_ref_price,       z);
        set_f32(cfg, f_lc_ref_repair,      z);
        set_f32(cfg, f_lc_silo_conv,       z);
        set_f32(cfg, f_lc_ssilo_price,     z);
        set_f32(cfg, f_lc_elbow_price,     z);
        set_f32(cfg, f_lc_elbow_wrap,      z);
        set_f32(cfg, f_lc_wagon_price,     z);
        set_f32(cfg, f_lc_mole_price,      z);
        set_f32(cfg, f_lc_scan_base,       z);
        set_f32(cfg, f_lc_scan_rad,        z);
        set_f32(cfg, f_lc_heat_conv,       z);
        set_f32(cfg, f_lc_dowser_price,    z);
        set_f32(cfg, f_lc_rock_cost,       z);
        set_f32(cfg, f_lc_wagon_herd,      fix32_from_double(99.0));

        write_arr_const(cfg, f_lc_rig_spd_price,   z);
        write_arr_const(cfg, f_lc_silo_price,      z);
        write_arr_const(cfg, f_lc_pipe_price,      z);
        write_arr_const(cfg, f_lc_wagon_upg_price, z);
    } else if (chg && g_cfg_base.cfg == cfg) {
        set_f32(cfg, f_lc_rig_price,       g_cfg_base.rig_price);
        set_f32(cfg, f_lc_rig_drill_price, g_cfg_base.rig_drill_price);
        set_f32(cfg, f_lc_dyn_price,       g_cfg_base.dynamite_price);
        set_f32(cfg, f_lc_ref_price,       g_cfg_base.ref_price);
        set_f32(cfg, f_lc_ref_repair,      g_cfg_base.ref_repair_cost);
        set_f32(cfg, f_lc_silo_conv,       g_cfg_base.silo_conv_price);
        set_f32(cfg, f_lc_ssilo_price,     g_cfg_base.supersilo_price);
        set_f32(cfg, f_lc_elbow_price,     g_cfg_base.elbow_price);
        set_f32(cfg, f_lc_elbow_wrap,      g_cfg_base.elbow_wrap_price);
        set_f32(cfg, f_lc_wagon_price,     g_cfg_base.wagon_price);
        set_f32(cfg, f_lc_mole_price,      g_cfg_base.mole_price);
        set_f32(cfg, f_lc_scan_base,       g_cfg_base.scanner_base_price);
        set_f32(cfg, f_lc_scan_rad,        g_cfg_base.scanner_radius_price);
        set_f32(cfg, f_lc_heat_conv,       g_cfg_base.heat_conv_cost);
        set_f32(cfg, f_lc_dowser_price,    g_cfg_base.dowser_price);
        if (!__atomic_load_n(&g_f[TM_F_GOD], __ATOMIC_RELAXED))
            set_f32(cfg, f_lc_rock_cost,   g_cfg_base.rock_drilling_cost);
        set_f32(cfg, f_lc_wagon_herd,      g_cfg_base.wagon_herd);

        write_arr_scaled(cfg, f_lc_rig_spd_price,   &g_cfg_base.rig_speed_price,     1.0);
        write_arr_scaled(cfg, f_lc_silo_price,      &g_cfg_base.silo_price,          1.0);
        write_arr_scaled(cfg, f_lc_pipe_price,      &g_cfg_base.pipe_unit_price,     1.0);
        write_arr_scaled(cfg, f_lc_wagon_upg_price, &g_cfg_base.wagon_upgrade_price, 1.0);
    }
}

static void apply_unlim_money_town(void) {
    int on = __atomic_load_n(&g_f[TM_F_UNLIM_MONEY], __ATOMIC_RELAXED) != 0;
    MonoObject *cd = get_campaign_data();
    MonoObject *camp = get_campaign();

    if (camp && f_camp_upgrades) {
        MonoObject *upgs = get_ref(camp, f_camp_upgrades);
        if (g_upg_base_campaign != camp) {
            g_upg_base_campaign = camp;
            g_upg_base_n = 0;
            int cnt = list_count(upgs);
            for (int i = 0; i < cnt && g_upg_base_n < MAX_UPGRADE_CACHE; i++) {
                MonoObject *u = list_item(upgs, i);
                if (!u) continue;
                g_upg_base[g_upg_base_n].ptr = u;
                g_upg_base[g_upg_base_n].price = get_i32(u, f_cu_price, 0);
                g_upg_base_n++;
            }
        }
        for (int i = 0; i < g_upg_base_n; i++) {
            set_i32(g_upg_base[i].ptr, f_cu_price, on ? 0 : g_upg_base[i].price);
        }
    }

    if (!on || !cd || !m_cd_get_active) return;
    MonoObject *td = inv(m_cd_get_active, cd, NULL);
    if (!td) return;

    int changed = 0;
    int32_t cur_money = m_td_get_money ? unbox_i(inv(m_td_get_money, td, NULL), 0) : 0;
    if (cur_money < 500000 && m_td_set_money) {
        int32_t v = 500000;
        void *a[1] = { &v };
        inv(m_td_set_money, td, a);
        changed = 1;
    }
    if (get_i32(td, f_td_diamonds, 0) < 99) { set_i32(td, f_td_diamonds, 99); changed = 1; }
    if (get_i32(td, f_td_dynamites, 0) < 99) { set_i32(td, f_td_dynamites, 99); changed = 1; }
    if (get_i32(td, f_td_loans, 0) != 0) { set_i32(td, f_td_loans, 0); changed = 1; }
    if (get_i32(td, f_td_bankrupt, 0) != 0) { set_i32(td, f_td_bankrupt, 0); changed = 1; }

    if (changed) {
        MonoObject *ms = get_main_street();
        if (ms && m_ms_update_tenant) {
            void *a[1] = { td };
            inv(m_ms_update_tenant, ms, a);
        }
    }
}

static void apply_unit_speed(MonoObject *cfg) {
    static MonoObject *last_cfg;
    static float last_applied = 1.0f;
    if (!cfg) {
        last_cfg = NULL;
        last_applied = 1.0f;
        return;
    }
    ensure_cfg_baseline(cfg);
    int on = __atomic_load_n(&g_f[TM_F_UNIT_SPEED], __ATOMIC_RELAXED) != 0;
    float s = on ? tm_unit_speed_mult_get() : 1.0f;
    if (last_cfg == cfg && fabsf(last_applied - s) < 0.005f) return;

    set_f32(cfg, f_lc_dowser_spd, fix32_from_double(fix32_to_double(g_cfg_base.dowser_speed) * (double)s));
    set_f32(cfg, f_lc_mole_spd,   fix32_from_double(fix32_to_double(g_cfg_base.mole_speed_mult) * (double)s));
    set_f32(cfg, f_lc_ref_spd,    fix32_from_double(fix32_to_double(g_cfg_base.ref_speed_mult) * (double)s));

    write_arr_scaled(cfg, f_lc_wagon_max_spd, &g_cfg_base.wagon_max_speed,     (double)s);
    write_arr_scaled(cfg, f_lc_wagon_acc,     &g_cfg_base.wagon_accel,         (double)s);
    write_arr_scaled(cfg, f_lc_wagon_dec,     &g_cfg_base.wagon_decel,         (double)s);
    write_arr_scaled(cfg, f_lc_wagon_xfer,    &g_cfg_base.wagon_transfer,      (double)s);
    write_arr_scaled(cfg, f_lc_pipe_drill,    &g_cfg_base.pipe_drill_speed,    (double)s);
    write_arr_scaled(cfg, f_lc_pipe_oil,      &g_cfg_base.pipe_oil_transfer,   (double)s);
    write_arr_scaled(cfg, f_lc_pipe_gas,      &g_cfg_base.pipe_gas_transfer,   (double)s);
    write_arr_scaled(cfg, f_lc_pipe_water,    &g_cfg_base.pipe_water_transfer, (double)s);

    last_cfg = cfg;
    last_applied = s;
}

static void apply_game_speed(MonoObject *cfg, int in_level) {
    if (!m_time_get_ts || !m_time_set_ts) return;
    int on = __atomic_load_n(&g_f[TM_F_GAME_SPEED], __ATOMIC_RELAXED) != 0;
    int chg = __atomic_exchange_n(&g_fx[TM_F_GAME_SPEED], 0, __ATOMIC_ACQ_REL);
    int paused = m_tm_is_paused ? unbox_b(inv(m_tm_is_paused, NULL, NULL), 0) : 0;
    if (paused) return;

    if (on) {
        float mult = tm_game_speed_mult_get();
        void *a[1] = { &mult };
        inv(m_time_set_ts, NULL, a);
        if (in_level && cfg && m_time_set_fdt) {
            double td = fix32_to_double(get_f32(cfg, f_lc_tick_delay));
            if (td > 0.0001) {
                float fdt = (float)((td / (double)mult) * 1.1);
                void *b[1] = { &fdt };
                inv(m_time_set_fdt, NULL, b);
            }
        }
    } else if (chg && !in_level) {
        float one = 1.0f;
        void *a[1] = { &one };
        inv(m_time_set_ts, NULL, a);
    }
}

static void apply_high_prices(MonoObject *lvl, MonoObject *data) {
    if (!lvl || !data) return;
    int on = __atomic_load_n(&g_f[TM_F_HIGH_PRICES], __ATOMIC_RELAXED) != 0;
    int chg = __atomic_exchange_n(&g_fx[TM_F_HIGH_PRICES], 0, __ATOMIC_ACQ_REL);

    MonoObject *comps = get_ref(data, f_ld_companies);
    int nc = list_count(comps);
    if (nc <= 0) return;

    if (g_comp_base_level != lvl) {
        g_comp_base_level = lvl;
        g_comp_base_n = 0;
        for (int i = 0; i < nc && g_comp_base_n < MAX_COMPANY_CACHE; i++) {
            MonoObject *co = list_item(comps, i);
            if (!co) continue;
            g_comp_base[g_comp_base_n].ptr        = co;
            g_comp_base[g_comp_base_n].oil_inc    = get_f32(co, f_comp_oil_inc);
            g_comp_base[g_comp_base_n].petrol_inc = get_f32(co, f_comp_petrol_inc);
            g_comp_base_n++;
        }
    }

    if (on) {
        TmFix32 target = fix32_from_double(2.50);
        for (int i = 0; i < g_comp_base_n; i++) {
            MonoObject *co = g_comp_base[i].ptr;
            if (!co) continue;
            if (get_f32(co, f_comp_oil_inc).raw < target.raw)
                set_f32(co, f_comp_oil_inc, target);
            if (get_f32(co, f_comp_petrol_inc).raw < target.raw)
                set_f32(co, f_comp_petrol_inc, target);
        }
    } else if (chg) {
        for (int i = 0; i < g_comp_base_n; i++) {
            MonoObject *co = g_comp_base[i].ptr;
            if (!co) continue;
            set_f32(co, f_comp_oil_inc, g_comp_base[i].oil_inc);
            set_f32(co, f_comp_petrol_inc, g_comp_base[i].petrol_inc);
        }
    }
}

static void apply_esp_ground(MonoObject *lvl) {
    int on = __atomic_load_n(&g_f[TM_F_ESP], __ATOMIC_RELAXED) != 0;
    if (!lvl) {
        g_fg_go = NULL;
        g_fg_level = NULL;
        g_esp_ground_shown = 0;
        return;
    }
    if (g_fg_level != lvl) {
        g_fg_go = NULL;
        g_fg_level = lvl;
        g_esp_ground_shown = 0;
    }

    if (!g_fg_go && c_groundfg && m_obj_find_one && m_comp_get_go && mono_type_get_object) {
        MonoDomain *dom = tm_mono_domain();
        if (dom) {
            MonoObject *t = mono_type_get_object(dom, mono_class_get_type(c_groundfg));
            void *a[1] = { t };
            MonoObject *fg = inv(m_obj_find_one, NULL, a);
            if (obj_alive(fg)) {
                MonoObject *go = inv(m_comp_get_go, fg, NULL);
                if (obj_alive(go)) g_fg_go = go;
            }
        }
    }

    if (on) {
        if (obj_alive(g_fg_go) && m_go_set_active) {
            uint8_t fl = 0;
            void *a[1] = { &fl };
            inv(m_go_set_active, g_fg_go, a);
        }
        int cur_cheat = f_lvl_cheat_ground ? get_bool(lvl, f_lvl_cheat_ground, 0) : 0;
        if (!cur_cheat && m_lvl_cheat_ground) {
            inv(m_lvl_cheat_ground, lvl, NULL);
            g_esp_ground_shown = 1;
        }
    } else {
        if (obj_alive(g_fg_go) && m_go_set_active) {
            uint8_t tr = 1;
            void *a[1] = { &tr };
            inv(m_go_set_active, g_fg_go, a);
        }
        if (g_esp_ground_shown) {
            int cur_cheat = f_lvl_cheat_ground ? get_bool(lvl, f_lvl_cheat_ground, 0) : 0;
            if (cur_cheat && m_lvl_cheat_ground) inv(m_lvl_cheat_ground, lvl, NULL);
            g_esp_ground_shown = 0;
        }
    }
}

/* ------------------------------------------------------------------ ESP scanning */
static int project_pos(MonoObject *cam, TmGamePos gp, float cam_w, float cam_h, float *ox, float *oy) {
    if (!cam || !m_helper_to_world || !m_cam_w2s) return 0;
    void *a[1] = { &gp };
    TmVec3 w = unbox_v3(inv(m_helper_to_world, NULL, a));
    void *b[1] = { &w };
    TmVec3 sp = unbox_v3(inv(m_cam_w2s, cam, b));
    if (sp.z <= 0.0f) return 0;
    if (sp.x < -80.0f || sp.y < -80.0f || sp.x > cam_w + 80.0f || sp.y > cam_h + 80.0f)
        return 0;
    *ox = sp.x;
    *oy = sp.y;
    return 1;
}

static void add_marker(TmSnapshot *s, int kind, float x, float y, float amount, float depth, const char *label) {
    if (s->n_markers >= TM_MAX_MARKERS) return;
    TmMarker *m = &s->markers[s->n_markers++];
    m->x = x;
    m->y = y;
    m->kind = kind;
    m->amount = amount;
    m->depth = depth;
    snprintf(m->label, sizeof m->label, "%s", label ? label : "");
    if (kind >= 0 && kind < TM_K_COUNT) s->marker_counts[kind]++;
}

static void scan_esp(MonoObject *ls, MonoObject *data, TmSnapshot *s) {
    if (!ls || !data) return;
    MonoObject *cam = f_ls_cam ? get_ref(ls, f_ls_cam) : NULL;
    if (!obj_alive(cam) && m_cam_main) cam = inv(m_cam_main, NULL, NULL);
    if (!obj_alive(cam)) return;

    float cw = (float)unbox_i(inv(m_cam_pw, cam, NULL), 0);
    float ch = (float)unbox_i(inv(m_cam_ph, cam, NULL), 0);
    if (cw < 64.0f || ch < 64.0f) return;
    s->cam_w = cw;
    s->cam_h = ch;

    /* Wells (Oil / Gas / Water) */
    MonoObject *wells = get_ref(data, f_ld_wells);
    int nw = list_count(wells);
    for (int i = 0; i < nw; i++) {
        MonoObject *w = list_item(wells, i);
        if (!w) continue;
        TmGamePos gp = get_pos(w, f_well_pos);
        TmContainer sup;
        memset(&sup, 0, sizeof sup);
        if (f_well_supply) mono_field_get_value(w, f_well_supply, &sup);
        double oil = fix64_to_double(sup.oil);
        double gas = fix64_to_double(sup.gas);
        double wat = fix64_to_double(sup.water);

        int kind = TM_K_OIL;
        double amt = oil;
        if (gas > oil && gas >= wat) { kind = TM_K_GAS; amt = gas; }
        else if (wat > oil && wat > gas) { kind = TM_K_WATER; amt = wat; }
        if (amt <= 0.05) continue;

        float sx = 0.0f, sy = 0.0f;
        if (project_pos(cam, gp, cw, ch, &sx, &sy))
            add_marker(s, kind, sx, sy, (float)amt, (float)fix32_to_double(gp.j), "");
    }

    /* Diamonds */
    MonoObject *dias = get_ref(data, f_ld_diamond_list);
    int nd = list_count(dias);
    for (int i = 0; i < nd; i++) {
        MonoObject *d = list_item(dias, i);
        if (!d || get_bool(d, f_dia_picked, 0)) continue;
        TmGamePos gp = get_pos(d, f_dia_pos);
        float sx = 0.0f, sy = 0.0f;
        if (project_pos(cam, gp, cw, ch, &sx, &sy))
            add_marker(s, TM_K_DIAMOND, sx, sy, 1.0f, (float)fix32_to_double(gp.j), "");
    }

    /* Artifacts */
    MonoObject *arts = get_ref(data, f_ld_art_list);
    int na = list_count(arts);
    for (int i = 0; i < na; i++) {
        MonoObject *ar = list_item(arts, i);
        if (!ar || get_bool(ar, f_art_picked, 0)) continue;
        TmGamePos gp = get_pos(ar, f_art_pos);
        char name[64];
        name[0] = '\0';
        MonoString *ns = (MonoString *)get_ref(ar, f_art_name);
        if (ns) mono_str_to_utf8(ns, name, sizeof name);
        float sx = 0.0f, sy = 0.0f;
        if (project_pos(cam, gp, cw, ch, &sx, &sy))
            add_marker(s, TM_K_ARTIFACT, sx, sy, 1.0f, (float)fix32_to_double(gp.j), name);
    }

    /* Deep Mode Gems */
    MonoObject *gems = get_ref(data, f_ld_gem_list);
    int ng = list_count(gems);
    for (int i = 0; i < ng; i++) {
        MonoObject *gm = list_item(gems, i);
        if (!gm || get_bool(gm, f_gem_picked, 0)) continue;
        TmGamePos gp = get_pos(gm, f_gem_pos);
        float sx = 0.0f, sy = 0.0f;
        if (project_pos(cam, gp, cw, ch, &sx, &sy))
            add_marker(s, TM_K_GEM, sx, sy, 1.0f, (float)fix32_to_double(gp.j), "");
    }

    /* Lava / Magma Wells (LavaWell is ValueType, returned boxed by list_item) */
    MonoObject *lavas = get_ref(data, f_ld_lava_list);
    int nl = list_count(lavas);
    for (int i = 0; i < nl; i++) {
        MonoObject *lv = list_item(lavas, i);
        if (!lv) continue;
        double l = fix32_to_double(get_f32(lv, f_lava_left));
        double t = fix32_to_double(get_f32(lv, f_lava_top));
        double r = fix32_to_double(get_f32(lv, f_lava_right));
        double b = fix32_to_double(get_f32(lv, f_lava_bottom));
        TmGamePos gp;
        gp.i = fix32_from_double(0.5 * (l + r));
        gp.j = fix32_from_double(0.5 * (t + b));
        float sx = 0.0f, sy = 0.0f;
        if (project_pos(cam, gp, cw, ch, &sx, &sy))
            add_marker(s, TM_K_LAVA, sx, sy, 0.0f, (float)fix32_to_double(gp.j), "");
    }
}

/* ------------------------------------------------------------------ one-shot actions */
static void act_add_money(void) {
    int did = 0;
    MonoObject *lvl = get_active_level();
    if (lvl) {
        /* 25000 fits safely in Fix32 (max 32767); add twice = +50000 */
        TmFix32 chunk = fix32_from_double(25000.0);
        if (m_lvl_cheat_money) {
            void *a[1] = { &chunk };
            inv(m_lvl_cheat_money, lvl, a);
            inv(m_lvl_cheat_money, lvl, a);
            did = 1;
        }
    }

    MonoObject *cd = get_campaign_data();
    if (cd && m_cd_get_active && m_td_get_money && m_td_set_money) {
        MonoObject *td = inv(m_cd_get_active, cd, NULL);
        if (td) {
            int32_t cur = unbox_i(inv(m_td_get_money, td, NULL), 0);
            int32_t nxt = cur + 50000;
            void *a[1] = { &nxt };
            inv(m_td_set_money, td, a);
            MonoObject *ms = get_main_street();
            if (ms && m_ms_update_tenant) {
                void *b[1] = { td };
                inv(m_ms_update_tenant, ms, b);
            }
            did = 1;
        }
    }

    if (did) {
        tm_log("action: Add Money +$50,000");
        tm_overlay_toast("Added +$50,000", "Đã cộng +$50,000");
    } else {
        tm_log("action: Add Money skipped (not in Level or Town)");
        tm_overlay_toast("Enter a level or town campaign first", "Hãy vào màn chơi hoặc thị trấn trước");
    }
}

static void do_unlock_upgrades(MonoObject *camp, MonoObject *td) {
    if (!camp || !td || !f_camp_upgrades || !f_td_owned_upgs || !f_cu_name) return;
    MonoObject *upgs = get_ref(camp, f_camp_upgrades);
    MonoObject *owned = get_ref(td, f_td_owned_upgs);
    if (!upgs || !owned) return;
    int n = list_count(upgs);
    int added = 0;
    for (int i = 0; i < n; i++) {
        MonoObject *u = list_item(upgs, i);
        if (!u) continue;
        MonoString *nm = (MonoString *)get_ref(u, f_cu_name);
        if (!nm) continue;
        if (!list_contains_str(owned, nm)) {
            list_add_str(owned, nm);
            added++;
        }
    }
    tm_log("action: Unlock Upgrades added=%d (total=%d)", added, n);
}

static void do_grant_artifacts(MonoObject *camp, MonoObject *td) {
    MonoObject *ms = get_main_street();
    if (ms && m_ms_cheat_art) {
        inv(m_ms_cheat_art, ms, NULL);
        tm_log("action: MainStreet.CheatArtifacts invoked");
        return;
    }
    if (!camp || !td || !f_camp_artifacts || !f_td_artifacts || !f_ca_name) return;
    MonoObject *arts = get_ref(camp, f_camp_artifacts);
    MonoObject *dict = get_ref(td, f_td_artifacts);
    if (!arts || !dict) return;
    MonoMethod *m_set = M(mono_object_get_class(dict), "set_Item", 2);
    if (!m_set) return;
    int n = list_count(arts);
    int32_t one = 1;
    for (int i = 0; i < n; i++) {
        MonoObject *ar = list_item(arts, i);
        if (!ar) continue;
        MonoString *nm = (MonoString *)get_ref(ar, f_ca_name);
        if (!nm) continue;
        void *a[2] = { nm, &one };
        inv(m_set, dict, a);
    }
    tm_log("action: Grant Artifacts count=%d", n);
}

static void do_majority_stocks(MonoObject *td) {
    if (!td || !f_td_stocks) return;
    int32_t cur = get_i32(td, f_td_stocks, 0);
    if (cur < 51) set_i32(td, f_td_stocks, 51);
    tm_log("action: Majority Stocks -> %d", get_i32(td, f_td_stocks, 0));
}

static void act_town_unlock(int do_upg, int do_art, int do_stk) {
    MonoObject *cd = get_campaign_data();
    MonoObject *camp = get_campaign();
    MonoObject *td = (cd && m_cd_get_active) ? inv(m_cd_get_active, cd, NULL) : NULL;
    if (!cd || !td) {
        tm_log("action: Town unlock skipped (no active CampaignData)");
        tm_overlay_toast("Start or load a campaign first", "Hãy vào chiến dịch thị trấn trước");
        return;
    }
    if (!camp) camp = get_ref(cd, F(c_camp_data, "<Campaign>k__BackingField"));

    if (do_upg) do_unlock_upgrades(camp, td);
    if (do_art) do_grant_artifacts(camp, td);
    if (do_stk) do_majority_stocks(td);

    MonoObject *ms = get_main_street();
    if (ms && m_ms_update_tenant) {
        void *a[1] = { td };
        inv(m_ms_update_tenant, ms, a);
    }

    if (do_upg && do_art && do_stk)
        tm_overlay_toast("Unlocked all upgrades, artifacts & 51% stocks",
                         "Đã mở toàn bộ nâng cấp, cổ vật & 51% cổ phần");
    else if (do_upg)
        tm_overlay_toast("Unlocked all town upgrades", "Đã mở toàn bộ nâng cấp thị trấn");
    else if (do_art)
        tm_overlay_toast("Granted all artifacts", "Đã cấp toàn bộ cổ vật");
    else if (do_stk)
        tm_overlay_toast("Set majority stocks (51%)", "Đã đặt cổ phần đa số (51%)");
}

static void act_uncover_max(void) {
    MonoObject *lvl = get_active_level();
    if (!lvl) {
        tm_log("action: Uncover/Max skipped (not in Level)");
        tm_overlay_toast("Enter a level first", "Hãy vào một màn khoan dầu trước");
        return;
    }
    MonoObject *data = inv(m_lvl_get_data, lvl, NULL);
    MonoObject *cfg  = inv(m_lvl_get_cfg, lvl, NULL);
    if (!data || !cfg) return;
    ensure_cfg_baseline(cfg);

    /* 1. Uncover all fog */
    MonoObject *gnd = get_ref(data, f_ld_ground);
    if (gnd && m_gnd_uv_to_pos && m_gnd_uncover_range) {
        int was_skip = get_bool(gnd, f_gnd_skip_fog, 0);
        if (was_skip) set_bool(gnd, f_gnd_skip_fog, 0);
        int32_t u = get_i32(gnd, f_gnd_usize, 10) / 2;
        int32_t v = get_i32(gnd, f_gnd_vsize, 10) / 2;
        void *ua[2] = { &u, &v };
        MonoObject *pos_obj = inv(m_gnd_uv_to_pos, gnd, ua);
        TmGamePos center = pos_obj ? *(TmGamePos *)mono_object_unbox(pos_obj) : (TmGamePos){{0}, {0}};
        TmFix32 range = fix32_from_double(500.0);
        TmFix32 inten = fix32_from_double(100.0);
        void *ra[3] = { &center, &range, &inten };
        inv(m_gnd_uncover_range, gnd, ra);
        if (was_skip) set_bool(gnd, f_gnd_skip_fog, 1);
    }

    /* 2. Max WagonTier */
    int max_w = m_lvl_max_wagon ? unbox_i(inv(m_lvl_max_wagon, lvl, NULL), 0) : 0;
    if (max_w > 0 && get_i32(data, f_ld_wagon_tier, 0) < max_w)
        set_i32(data, f_ld_wagon_tier, max_w);

    /* 3. Max Elbows (Drill + SpeedTier) */
    int max_rig_spd = (g_cfg_base.rig_speed_price.n > 0) ? (g_cfg_base.rig_speed_price.n - 1) : 1;
    MonoObject *elbs = get_ref(data, f_ld_elbow_list);
    int ne = list_count(elbs);
    for (int i = 0; i < ne; i++) {
        MonoObject *eb = list_item(elbs, i);
        if (!eb) continue;
        set_bool(eb, f_elb_has_drill, 1);
        if (get_i32(eb, f_elb_spd_tier, 0) < max_rig_spd)
            set_i32(eb, f_elb_spd_tier, max_rig_spd);
    }

    /* 4. Max Pipes */
    int deep = get_bool(cfg, f_lc_is_deep, 0);
    int pipe_arr_n = g_cfg_base.pipe_unit_price.n;
    int max_pipe = (pipe_arr_n > 1) ? (deep ? pipe_arr_n - 1 : 1) : 0;
    MonoObject *pipes = get_ref(data, f_ld_pipe_list);
    int np = list_count(pipes);
    for (int i = 0; i < np; i++) {
        MonoObject *pp = list_item(pipes, i);
        if (pp && get_i32(pp, f_pipe_tier, 0) < max_pipe)
            set_i32(pp, f_pipe_tier, max_pipe);
    }

    /* 5. Max Silos */
    int max_silo = m_lvl_max_silo ? unbox_i(inv(m_lvl_max_silo, lvl, NULL), 0) : 0;
    MonoObject *silos = get_ref(data, f_ld_silo_list);
    int ns = list_count(silos);
    for (int i = 0; i < ns; i++) {
        MonoObject *sl = list_item(silos, i);
        if (sl && max_silo > 0 && get_i32(sl, f_silo_tier, 0) < max_silo)
            set_i32(sl, f_silo_tier, max_silo);
    }

    /* 6. Boost capacities */
    if (fix32_to_double(get_f32(cfg, f_lc_rig_cap)) < 5000.0)
        set_f32(cfg, f_lc_rig_cap, fix32_from_double(5000.0));
    if (fix32_to_double(get_f32(cfg, f_lc_ssilo_stor)) < 10000.0)
        set_f32(cfg, f_lc_ssilo_stor, fix32_from_double(10000.0));
    write_arr_min_floor(cfg, f_lc_silo_stor,  &g_cfg_base.silo_oil_storage,  5000.0);
    write_arr_min_floor(cfg, f_lc_wagon_stor, &g_cfg_base.wagon_oil_storage, 500.0);

    tm_log("action: Uncover Fog & Max Tiers/Capacities (elbows=%d pipes=%d silos=%d)", ne, np, ns);
    tm_overlay_toast("Uncovered fog & maxed unit tiers/capacities",
                     "Đã mở sương mù & tối đa cấp/sức chứa");
}

/* ------------------------------------------------------------------ snapshot & diagnostics */
static void write_selftest_report(const TmSnapshot *s, const char *stage) {
    char p[PATH_MAX];
    snprintf(p, sizeof p, "%s/turmoil_trainer_selftest.json", tm_dir());
    FILE *f = fopen(p, "w");
    if (!f) return;
    fprintf(f,
            "{\n"
            "  \"trainer\": \"Turmoil-macOS\",\n"
            "  \"version\": \"%s\",\n"
            "  \"stage\": \"%s\",\n"
            "  \"have_game\": %d,\n"
            "  \"resolved_ok\": %d,\n"
            "  \"in_level\": %d,\n"
            "  \"in_town\": %d,\n"
            "  \"hooks_ok\": %ld,\n"
            "  \"hooks_total\": %ld,\n"
            "  \"ticks\": %ld,\n"
            "  \"overlay_frames\": %ld,\n"
            "  \"font_vi_ok\": %d,\n"
            "  \"lang_vi\": %d,\n"
            "  \"menu_open\": %d,\n"
            "  \"timescale\": %.3f,\n"
            "  \"unit_speed_mult\": %.2f,\n"
            "  \"game_speed_mult\": %.2f,\n"
            "  \"toggles\": { \"god\": %d, \"unlim_money\": %d, \"unit_speed\": %d, \"game_speed\": %d, \"esp\": %d, \"high_prices\": %d }\n"
            "}\n",
            TM_TRAINER_VERSION, stage ? stage : "unknown",
            s->have_game, s->resolved_ok, s->in_level, s->in_town,
            s->hooks_ok, s->hooks_total, s->ticks,
            tm_overlay_frames(), tm_overlay_font_vi_ok(),
            tm_overlay_lang_vi(), tm_overlay_menu_open(),
            s->timescale, s->unit_speed_mult, s->game_speed_mult,
            s->toggles[TM_F_GOD], s->toggles[TM_F_UNLIM_MONEY],
            s->toggles[TM_F_UNIT_SPEED], s->toggles[TM_F_GAME_SPEED],
            s->toggles[TM_F_ESP], s->toggles[TM_F_HIGH_PRICES]);
    fclose(f);
    tm_log("selftest[%s]: wrote %s (ticks=%ld frames=%ld resolved=%d)",
           stage ? stage : "?", p, s->ticks, tm_overlay_frames(), s->resolved_ok);
}

static void act_diag(void) {
    TmSnapshot s;
    tm_get_snapshot(&s);
    tm_log("DIAG: resolved=%d in_lvl=%d in_town=%d ticks=%ld frames=%ld ts=%.2f toggles=[%d,%d,%d,%d,%d,%d]",
           s.resolved_ok, s.in_level, s.in_town, s.ticks, tm_overlay_frames(), s.timescale,
           s.toggles[0], s.toggles[1], s.toggles[2], s.toggles[3], s.toggles[4], s.toggles[5]);
    write_selftest_report(&s, "diag");
    tm_overlay_toast("Diagnostics written", "Đã ghi log & JSON chẩn đoán");
}

static void run_actions(void) {
    if (__atomic_exchange_n(&g_q[TM_A_ADD_MONEY], 0, __ATOMIC_ACQ_REL) > 0)       act_add_money();
    if (__atomic_exchange_n(&g_q[TM_A_UNLOCK_ALL], 0, __ATOMIC_ACQ_REL) > 0)      act_town_unlock(1, 1, 1);
    if (__atomic_exchange_n(&g_q[TM_A_UNLOCK_UPGRADES], 0, __ATOMIC_ACQ_REL) > 0) act_town_unlock(1, 0, 0);
    if (__atomic_exchange_n(&g_q[TM_A_GRANT_ARTIFACTS], 0, __ATOMIC_ACQ_REL) > 0) act_town_unlock(0, 1, 0);
    if (__atomic_exchange_n(&g_q[TM_A_MAJORITY_STOCKS], 0, __ATOMIC_ACQ_REL) > 0) act_town_unlock(0, 0, 1);
    if (__atomic_exchange_n(&g_q[TM_A_UNCOVER_MAX], 0, __ATOMIC_ACQ_REL) > 0)     act_uncover_max();
}

static void update_counts(MonoObject *lvl, MonoObject *data, MonoObject *cfg, TmSnapshot *s) {
    s->timescale = m_time_get_ts ? unbox_f(inv(m_time_get_ts, NULL, NULL), 1.0f) : 1.0f;
    s->paused    = m_tm_is_paused ? unbox_b(inv(m_tm_is_paused, NULL, NULL), 0) : 0;

    if (lvl && data) {
        s->in_level = 1;
        s->level_money = fix64_to_double(get_f64(data, f_ld_money));
        s->level_debt  = fix64_to_double(get_f64(data, f_ld_debt));
        TmFix32 z = {0};
        s->level_time     = fix32_to_double(unbox_f32(inv(m_lvl_cur_time, lvl, NULL), z));
        s->level_duration = fix32_to_double(unbox_f32(inv(m_lvl_dur, lvl, NULL), z));
        s->extra_time     = fix32_to_double(get_f32(data, f_ld_extra_time));
        s->diamonds       = get_i32(data, f_ld_diamonds, 0);
        s->dynamites      = get_i32(data, f_ld_dynamite, 0);
        s->owned_rigs     = get_i32(data, f_ld_rigs, 0);
        s->wagon_tier     = get_i32(data, f_ld_wagon_tier, 0);
        s->max_wagon_tier = m_lvl_max_wagon ? unbox_i(inv(m_lvl_max_wagon, lvl, NULL), 0) : 0;

        s->wells_count     = list_count(get_ref(data, f_ld_wells));
        s->lava_count      = list_count(get_ref(data, f_ld_lava_list));
        s->diamonds_count  = list_count(get_ref(data, f_ld_diamond_list));
        s->artifacts_count = list_count(get_ref(data, f_ld_art_list));

        MonoObject *comps = get_ref(data, f_ld_companies);
        int nc = list_count(comps);
        if (nc > 0) {
            MonoObject *c0 = list_item(comps, 0);
            if (c0) {
                s->oil_price_left    = (float)fix32_to_double(unbox_f32(inv(m_comp_oil_price, c0, NULL), z));
                s->petrol_price_left = (float)fix32_to_double(unbox_f32(inv(m_comp_petrol_price, c0, NULL), z));
            }
        }
        if (nc > 1) {
            MonoObject *c1 = list_item(comps, 1);
            if (c1) {
                s->oil_price_right    = (float)fix32_to_double(unbox_f32(inv(m_comp_oil_price, c1, NULL), z));
                s->petrol_price_right = (float)fix32_to_double(unbox_f32(inv(m_comp_petrol_price, c1, NULL), z));
            }
        }
        (void)cfg;
    }

    MonoObject *cd = get_campaign_data();
    MonoObject *ms = get_main_street();
    if (cd && m_cd_get_active) {
        MonoObject *td = inv(m_cd_get_active, cd, NULL);
        if (td) {
            s->in_town = (ms != NULL) ? 1 : 0;
            s->town_money  = m_td_get_money ? unbox_i(inv(m_td_get_money, td, NULL), 0) : 0;
            s->town_stocks = get_i32(td, f_td_stocks, 0);
            s->town_upgrades_owned = list_count(get_ref(td, f_td_owned_upgs));
        }
    }
    MonoObject *camp = get_campaign();
    if (camp && f_camp_upgrades)
        s->town_upgrades_total = list_count(get_ref(camp, f_camp_upgrades));
}

static int process_cmd_file(void) {
    char p[PATH_MAX];
    snprintf(p, sizeof p, "%s/turmoil_trainer_cmd.txt", tm_dir());
    if (access(p, F_OK) != 0) return 0;
    FILE *f = fopen(p, "r");
    if (!f) return 0;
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
        tm_log("cmd: %s", c);
        if      (strcmp(c, "F1") == 0 || strcmp(c, "god") == 0)          tm_feature_toggle(TM_F_GOD);
        else if (strcmp(c, "F2") == 0 || strcmp(c, "money") == 0)        tm_action(TM_A_ADD_MONEY);
        else if (strcmp(c, "F3") == 0 || strcmp(c, "unlim") == 0)        tm_feature_toggle(TM_F_UNLIM_MONEY);
        else if (strcmp(c, "F4") == 0 || strcmp(c, "unlock_all") == 0)   tm_action(TM_A_UNLOCK_ALL);
        else if (strcmp(c, "F5") == 0 || strcmp(c, "unit_speed") == 0)   tm_feature_toggle(TM_F_UNIT_SPEED);
        else if (strcmp(c, "F6") == 0 || strcmp(c, "esp") == 0)          tm_feature_toggle(TM_F_ESP);
        else if (strcmp(c, "F7") == 0 || strcmp(c, "prices") == 0)       tm_feature_toggle(TM_F_HIGH_PRICES);
        else if (strcmp(c, "F8") == 0 || strcmp(c, "uncover_max") == 0)  tm_action(TM_A_UNCOVER_MAX);
        else if (strcmp(c, "F9") == 0 || strcmp(c, "menu") == 0)         tm_overlay_toggle_menu();
        else if (strcmp(c, "F11") == 0)                                  tm_overlay_toggle_language();
        else if (strcmp(c, "F12") == 0 || strcmp(c, "DIAG") == 0 || strcmp(c, "diag") == 0)
            tm_action(TM_A_DIAG);
        else if (strcmp(c, "MENU=1") == 0)        tm_overlay_set_menu_open(1);
        else if (strcmp(c, "MENU=0") == 0)        tm_overlay_set_menu_open(0);
        else if (strcmp(c, "GOD=1") == 0)         tm_feature_set(TM_F_GOD, 1);
        else if (strcmp(c, "GOD=0") == 0)         tm_feature_set(TM_F_GOD, 0);
        else if (strcmp(c, "UNLIM=1") == 0)       tm_feature_set(TM_F_UNLIM_MONEY, 1);
        else if (strcmp(c, "UNLIM=0") == 0)       tm_feature_set(TM_F_UNLIM_MONEY, 0);
        else if (strcmp(c, "ESP=1") == 0)         tm_feature_set(TM_F_ESP, 1);
        else if (strcmp(c, "ESP=0") == 0)         tm_feature_set(TM_F_ESP, 0);
        else if (strcmp(c, "PRICES=1") == 0)      tm_feature_set(TM_F_HIGH_PRICES, 1);
        else if (strcmp(c, "PRICES=0") == 0)      tm_feature_set(TM_F_HIGH_PRICES, 0);
        else if (strcmp(c, "GAME_SPEED=1") == 0)  tm_feature_set(TM_F_GAME_SPEED, 1);
        else if (strcmp(c, "GAME_SPEED=0") == 0)  tm_feature_set(TM_F_GAME_SPEED, 0);
        else if (strncmp(c, "UNIT_SPEED=", 11) == 0) {
            float m = (float)atof(c + 11);
            tm_unit_speed_mult_set(m);
            tm_feature_set(TM_F_UNIT_SPEED, m > 1.01f ? 1 : 0);
        } else if (strncmp(c, "SPEED=", 6) == 0) {
            float m = (float)atof(c + 6);
            tm_game_speed_mult_set(m);
            tm_feature_set(TM_F_GAME_SPEED, m > 1.01f ? 1 : 0);
        }
    }
    return nlines;
}

/* ------------------------------------------------------------------ main-thread tick */
void tm_on_tick(int source, void *obj) {
    if ((source == TM_SRC_LEVEL_UPDATE || source == TM_SRC_LEVEL_FIXED) && obj)
        g_level_script = (MonoObject *)obj;
    else if (source == TM_SRC_MAINSTREET)
        g_level_script = NULL;

    __atomic_store_n(&g_have, 1, __ATOMIC_RELEASE);

    /* Fast path for FixedUpdate: enforce Game Speed / God Mode timers / prices without heavy work */
    if (source == TM_SRC_LEVEL_FIXED) {
        MonoObject *lvl = get_active_level();
        if (lvl) {
            MonoObject *data = inv(m_lvl_get_data, lvl, NULL);
            MonoObject *cfg  = inv(m_lvl_get_cfg, lvl, NULL);
            apply_god_mode(lvl, data, cfg, 0);
            apply_unlim_money_level(data, cfg);
            apply_high_prices(lvl, data);
        }
        return;
    }

    long n = __atomic_add_fetch(&g_ticks, 1, __ATOMIC_ACQ_REL);
    if (n == 1) tm_log("first Unity main-thread tick fired (source=%d)", source);

    uint64_t now = now_ms();
    int ran_cmds = 0;
    if (g_selftest_mode || g_last_cmd_ms == 0 || (now - g_last_cmd_ms >= 50)) {
        g_last_cmd_ms = now;
        ran_cmds = process_cmd_file();
    }

    MonoObject *ls   = get_level_script();
    MonoObject *lvl  = get_active_level();
    MonoObject *data = lvl ? inv(m_lvl_get_data, lvl, NULL) : NULL;
    MonoObject *cfg  = lvl ? inv(m_lvl_get_cfg, lvl, NULL) : NULL;
    g_cur_level = lvl;

    /* Run queued one-shot actions before snapshot */
    run_actions();

    /* Apply Game Speed right after LevelScript.Update (or anywhere else) */
    apply_game_speed(cfg, lvl != NULL);

    if (lvl && data && cfg) {
        apply_god_mode(lvl, data, cfg, 1);
        apply_unlim_money_level(data, cfg);
        apply_unit_speed(cfg);
        apply_high_prices(lvl, data);
        apply_esp_ground(lvl);
    } else {
        g_god_timer_level = NULL;
        apply_esp_ground(NULL);
    }
    apply_unlim_money_town();

    if (__atomic_exchange_n(&g_fx[TM_F_ESP], 0, __ATOMIC_ACQ_REL)) {
        if (!__atomic_load_n(&g_f[TM_F_ESP], __ATOMIC_RELAXED)) {
            pthread_mutex_lock(&g_snap_mtx);
            g_snap.n_markers = 0;
            memset(g_snap.marker_counts, 0, sizeof g_snap.marker_counts);
            pthread_mutex_unlock(&g_snap_mtx);
        }
    }

    if (n == 1 || (n % 10) == 1 || ran_cmds > 0) {
        TmSnapshot tmp;
        memset(&tmp, 0, sizeof tmp);
        update_counts(lvl, data, cfg, &tmp);
        pthread_mutex_lock(&g_snap_mtx);
        g_snap.in_level             = tmp.in_level;
        g_snap.in_town              = tmp.in_town;
        g_snap.paused               = tmp.paused;
        g_snap.timescale            = tmp.timescale;
        g_snap.level_money          = tmp.level_money;
        g_snap.level_debt           = tmp.level_debt;
        g_snap.level_time           = tmp.level_time;
        g_snap.level_duration       = tmp.level_duration;
        g_snap.extra_time           = tmp.extra_time;
        g_snap.diamonds             = tmp.diamonds;
        g_snap.dynamites            = tmp.dynamites;
        g_snap.owned_rigs           = tmp.owned_rigs;
        g_snap.wagon_tier           = tmp.wagon_tier;
        g_snap.max_wagon_tier       = tmp.max_wagon_tier;
        g_snap.town_money           = tmp.town_money;
        g_snap.town_stocks          = tmp.town_stocks;
        g_snap.town_upgrades_owned  = tmp.town_upgrades_owned;
        g_snap.town_upgrades_total  = tmp.town_upgrades_total;
        g_snap.oil_price_left       = tmp.oil_price_left;
        g_snap.oil_price_right      = tmp.oil_price_right;
        g_snap.petrol_price_left    = tmp.petrol_price_left;
        g_snap.petrol_price_right   = tmp.petrol_price_right;
        g_snap.wells_count          = tmp.wells_count;
        g_snap.lava_count           = tmp.lava_count;
        g_snap.diamonds_count       = tmp.diamonds_count;
        g_snap.artifacts_count      = tmp.artifacts_count;
        pthread_mutex_unlock(&g_snap_mtx);
    }

    if (__atomic_load_n(&g_f[TM_F_ESP], __ATOMIC_RELAXED) && lvl && data && ls && (n % 2) == 0) {
        TmSnapshot tmp;
        memset(&tmp, 0, sizeof tmp);
        scan_esp(ls, data, &tmp);
        pthread_mutex_lock(&g_snap_mtx);
        g_snap.n_markers = tmp.n_markers;
        g_snap.cam_w = tmp.cam_w;
        g_snap.cam_h = tmp.cam_h;
        if (tmp.n_markers > 0)
            memcpy(g_snap.markers, tmp.markers, sizeof(TmMarker) * (size_t)tmp.n_markers);
        memcpy(g_snap.marker_counts, tmp.marker_counts, sizeof g_snap.marker_counts);
        pthread_mutex_unlock(&g_snap_mtx);
    }

    if (__atomic_exchange_n(&g_q[TM_A_DIAG], 0, __ATOMIC_ACQ_REL) > 0)
        act_diag();

    if (g_selftest_mode) {
        if (g_selftest_stage == 0 && tm_overlay_frames() >= 1 && n >= 1) {
            g_selftest_stage = 1;
            TmSnapshot cur;
            tm_get_snapshot(&cur);
            write_selftest_report(&cur, "runtime_ok");
        }
        if (ran_cmds > 0) {
            TmSnapshot cur;
            tm_get_snapshot(&cur);
            write_selftest_report(&cur, "cmd_executed");
        }
    }
}

void tm_game_on_exit(void) {
    if (!g_selftest_mode) return;
    TmSnapshot cur;
    tm_get_snapshot(&cur);
    write_selftest_report(&cur, "shutdown");
}

/* ------------------------------------------------------------------ public API */
static const char *const FEATURE_EN[TM_F_COUNT] = {
    "God Mode", "Unlimited Money & Free Shop", "Unit & Drill Speed",
    "Game Speed", "Underground ESP", "High Oil/Petrol Prices"
};
static const char *const FEATURE_VI[TM_F_COUNT] = {
    "Bất tử (Chống tràn & Quá nhiệt)", "Tiền vô hạn & Mua miễn phí", "Tốc độ xe & khoan",
    "Tốc độ game", "Hiện tài nguyên ngầm ESP", "Giá dầu & xăng cao ($2.50+)"
};

int tm_feature_get(int id) {
    return (id >= 0 && id < TM_F_COUNT) ? (__atomic_load_n(&g_f[id], __ATOMIC_ACQUIRE) != 0) : 0;
}

void tm_feature_set(int id, int on) {
    if (id < 0 || id >= TM_F_COUNT) return;
    on = on ? 1 : 0;
    if (__atomic_exchange_n(&g_f[id], on, __ATOMIC_ACQ_REL) == on) return;
    tm_log("toggle %s -> %d", FEATURE_EN[id], on);
    char en[96], vi[96];
    snprintf(en, sizeof en, "%s: %s", FEATURE_EN[id], on ? "ON" : "OFF");
    snprintf(vi, sizeof vi, "%s: %s", FEATURE_VI[id], on ? "BẬT" : "TẮT");
    tm_overlay_toast(en, vi);
    __atomic_store_n(&g_fx[id], 1, __ATOMIC_RELEASE);
}

void tm_feature_toggle(int id) { tm_feature_set(id, !tm_feature_get(id)); }

static float clamp_f(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

float tm_unit_speed_mult_get(void) {
    float v;
    uint32_t bits = __atomic_load_n((uint32_t *)&g_unit_speed_mult, __ATOMIC_RELAXED);
    memcpy(&v, &bits, sizeof v);
    return clamp_f(v, 1.0f, 4.0f);
}

void tm_unit_speed_mult_set(float mult) {
    mult = clamp_f(mult, 1.0f, 4.0f);
    uint32_t bits;
    memcpy(&bits, &mult, sizeof bits);
    __atomic_store_n((uint32_t *)&g_unit_speed_mult, bits, __ATOMIC_RELAXED);
}

float tm_game_speed_mult_get(void) {
    float v;
    uint32_t bits = __atomic_load_n((uint32_t *)&g_game_speed_mult, __ATOMIC_RELAXED);
    memcpy(&v, &bits, sizeof v);
    return clamp_f(v, 1.0f, 5.0f);
}

void tm_game_speed_mult_set(float mult) {
    mult = clamp_f(mult, 1.0f, 5.0f);
    uint32_t bits;
    memcpy(&bits, &mult, sizeof bits);
    __atomic_store_n((uint32_t *)&g_game_speed_mult, bits, __ATOMIC_RELAXED);
}

void tm_action(int id) {
    if (id < 0 || id >= TM_A_COUNT) return;
    __atomic_add_fetch(&g_q[id], 1, __ATOMIC_ACQ_REL);
}

void tm_get_snapshot(TmSnapshot *out) {
    pthread_mutex_lock(&g_snap_mtx);
    *out = g_snap;
    pthread_mutex_unlock(&g_snap_mtx);
    out->have_game = __atomic_load_n(&g_have, __ATOMIC_ACQUIRE) ? 1 : 0;
    out->resolved_ok = __atomic_load_n(&g_resolved_ok, __ATOMIC_ACQUIRE) ? 1 : 0;
    out->hooks_ok = __atomic_load_n(&g_hooks_ok, __ATOMIC_ACQUIRE);
    out->hooks_total = g_hooks_total;
    out->ticks = __atomic_load_n(&g_ticks, __ATOMIC_ACQUIRE);
    out->unit_speed_mult = tm_unit_speed_mult_get();
    out->game_speed_mult = tm_game_speed_mult_get();
    for (int i = 0; i < TM_F_COUNT; i++)
        out->toggles[i] = __atomic_load_n(&g_f[i], __ATOMIC_ACQUIRE);
}

/* ------------------------------------------------------------------ startup resolution */
#define NEED(x, what) do { if (!(x)) { tm_log("missing: %s", what); missing++; } } while (0)

int tm_game_init(MonoMethod **out_startup_awake,
                 MonoMethod **out_gameupdate_update,
                 MonoMethod **out_mainstreet_update,
                 MonoMethod **out_level_update,
                 MonoMethod **out_level_fixed) {
    g_start_ms = now_ms();
    const char *st = getenv("TURMOIL_TRAINER_SELFTEST");
    g_selftest_mode = (st && (st[0] == '1' || st[0] == 't' || st[0] == 'T')) ? 1 : 0;

    int missing = 0;

    /* Assembly-CSharp classes */
    c_startup      = tm_find_class_in("Assembly-CSharp", "", "StartupScreen");
    c_gameupdate   = tm_find_class_in("Assembly-CSharp", "", "GameUpdateManager");
    c_mainstreet   = tm_find_class_in("Assembly-CSharp", "", "MainStreet");
    c_levelscript  = tm_find_class_in("Assembly-CSharp", "", "LevelScript");
    c_groundfg     = tm_find_class_in("Assembly-CSharp", "", "GroundForegroundScript");
    c_campaign_mgr = tm_find_class_in("Assembly-CSharp", "", "CampaignManager");
    c_timemanager  = tm_find_class_in("Assembly-CSharp", "", "TimeManager");
    c_helper       = tm_find_class_in("Assembly-CSharp", "", "TurmoilHelper");

    /* Turmoil.dll classes */
    c_level       = tm_find_class_in("Turmoil", "Turmoil", "Level");
    c_leveldata   = tm_find_class_in("Turmoil", "Turmoil", "LevelData");
    c_levelconfig = tm_find_class_in("Turmoil", "Turmoil", "LevelConfig");
    c_ground      = tm_find_class_in("Turmoil", "Turmoil", "Ground");
    c_rig         = tm_find_class_in("Turmoil", "Turmoil", "Rig");
    c_refinery    = tm_find_class_in("Turmoil", "Turmoil", "Refinery");
    c_elbow       = tm_find_class_in("Turmoil", "Turmoil", "Elbow");
    c_pipe        = tm_find_class_in("Turmoil", "Turmoil", "Pipe");
    c_silo        = tm_find_class_in("Turmoil", "Turmoil", "Silo");
    c_company     = tm_find_class_in("Turmoil", "Turmoil", "Company");
    c_well        = tm_find_class_in("Turmoil", "Turmoil", "Well");
    c_diamond     = tm_find_class_in("Turmoil", "Turmoil", "Diamond");
    c_artifact    = tm_find_class_in("Turmoil", "Turmoil", "LevelArtifact");
    c_gem         = tm_find_class_in("Turmoil", "Turmoil", "DeepModeGem");
    c_lava        = tm_find_class_in("Turmoil", "Turmoil", "LavaWell");
    c_campaign    = tm_find_class_in("Turmoil", "Turmoil.Campaign", "Campaign");
    c_camp_data   = tm_find_class_in("Turmoil", "Turmoil.Campaign", "CampaignData");
    c_tenant      = tm_find_class_in("Turmoil", "Turmoil.Campaign", "TenantData");
    c_camp_upg    = tm_find_class_in("Turmoil", "Turmoil.Campaign", "CampaignUpgrade");
    c_camp_art    = tm_find_class_in("Turmoil", "Turmoil.Campaign", "Artifact");

    /* UnityEngine.CoreModule */
    c_time       = tm_find_class_in("UnityEngine.CoreModule", "UnityEngine", "Time");
    c_object     = tm_find_class_in("UnityEngine.CoreModule", "UnityEngine", "Object");
    c_component  = tm_find_class_in("UnityEngine.CoreModule", "UnityEngine", "Component");
    c_gameobject = tm_find_class_in("UnityEngine.CoreModule", "UnityEngine", "GameObject");
    c_camera     = tm_find_class_in("UnityEngine.CoreModule", "UnityEngine", "Camera");

    MonoClass *c_type    = tm_find_class_in("mscorlib",             "System",               "Type");
    MonoClass *c_int32   = tm_find_class_in("mscorlib",             "System",               "Int32");
    MonoClass *c_gamepos = tm_find_class_in("Turmoil",              "Turmoil",              "GamePosition");
    MonoClass *c_vec3    = tm_find_class_in("UnityEngine.CoreModule", "UnityEngine",          "Vector3");

    /* Tick hooks */
    m_startup_awake     = M(c_startup,     "Awake", 0);
    m_gameupdate_update = M(c_gameupdate,  "Update", 0);
    m_mainstreet_update = M(c_mainstreet,  "Update", 0);
    m_level_update      = M(c_levelscript, "Update", 0);
    m_level_fixed       = M(c_levelscript, "FixedUpdate", 0);

    /* Methods */
    m_ms_get_campdata  = M(c_mainstreet,   "get_CampaignData", 0);
    m_ms_cheat_art     = M(c_mainstreet,   "CheatArtifacts", 0);
    m_ms_update_tenant = M(c_mainstreet,   "UpdateTenant", 1);
    m_cm_get_camp      = M(c_campaign_mgr, "get_Campaign", 0);
    m_cm_get_campdata  = M(c_campaign_mgr, "get_CampaignData", 0);
    m_tm_is_paused     = M(c_timemanager,  "get_IsGamePaused", 0);
    m_helper_to_world  = find_method_p1(c_helper, "ToWorldPosition", c_gamepos);

    m_lvl_get_data     = M(c_level, "get_Data", 0);
    m_lvl_get_cfg      = M(c_level, "get_Config", 0);
    m_lvl_cur_time     = M(c_level, "get_CurrentTime", 0);
    m_lvl_dur          = M(c_level, "get_LevelDuration", 0);
    m_lvl_month_end    = M(c_level, "MonthEndTime", 1);
    m_lvl_cheat_money  = M(c_level, "CheatMoney", 1);
    m_lvl_cheat_ground = M(c_level, "CheatShowGround", 0);
    m_lvl_max_wagon    = M(c_level, "get_MaxWagonTier", 0);
    m_lvl_max_silo     = M(c_level, "get_MaxSiloTier", 0);

    m_gnd_uv_to_pos     = find_method_p2(c_ground, "UVToGamePosition", c_int32, c_int32);
    m_gnd_uncover_range = M(c_ground, "UncoverRange", 3);

    m_comp_oil_price    = M(c_company, "get_OilPrice", 0);
    m_comp_petrol_price = M(c_company, "get_PetrolPrice", 0);

    m_cd_get_active = M(c_camp_data, "get_ActivePlayer", 0);
    m_td_get_money  = M(c_tenant,    "get_Money", 0);
    m_td_set_money  = M(c_tenant,    "set_Money", 1);

    m_time_get_ts  = M(c_time,       "get_timeScale", 0);
    m_time_set_ts  = M(c_time,       "set_timeScale", 1);
    m_time_set_fdt = M(c_time,       "set_fixedDeltaTime", 1);
    m_obj_find_one = find_method_p1(c_object, "FindObjectOfType", c_type);
    m_comp_get_go  = M(c_component,  "get_gameObject", 0);
    m_go_set_active = M(c_gameobject, "SetActive", 1);
    m_cam_main     = M(c_camera,     "get_main", 0);
    m_cam_w2s      = find_method_p1(c_camera, "WorldToScreenPoint", c_vec3);
    m_cam_pw       = M(c_camera,     "get_pixelWidth", 0);
    m_cam_ph       = M(c_camera,     "get_pixelHeight", 0);

    /* Fields */
    f_obj_cached_ptr   = F(c_object,      "m_CachedPtr");
    f_ms_instance      = F(c_mainstreet,  "instance");
    f_ls_level         = F(c_levelscript, "level");
    f_ls_init          = F(c_levelscript, "Initialised");
    f_ls_replay        = F(c_levelscript, "playReplay");
    f_ls_cam           = F(c_levelscript, "levelCamera");
    f_lvl_cheat_ground = F(c_level,       "_cheatShowGround");

    f_ld_money        = F(c_leveldata, "<Money>k__BackingField");
    f_ld_debt         = F(c_leveldata, "<Debt>k__BackingField");
    f_ld_interest     = F(c_leveldata, "<Interest>k__BackingField");
    f_ld_diamonds     = F(c_leveldata, "<OwnedDiamonds>k__BackingField");
    f_ld_dynamite     = F(c_leveldata, "<RemainingDynamite>k__BackingField");
    f_ld_rigs         = F(c_leveldata, "<OwnedRigs>k__BackingField");
    f_ld_extra_time   = F(c_leveldata, "<ExtraTime>k__BackingField");
    f_ld_last_month   = F(c_leveldata, "<LastMonth>k__BackingField");
    f_ld_wagon_tier   = F(c_leveldata, "<WagonTier>k__BackingField");
    f_ld_companies    = F(c_leveldata, "<Companies>k__BackingField");
    f_ld_wells        = F(c_leveldata, "<Wells>k__BackingField");
    f_ld_diamond_list = F(c_leveldata, "<Diamonds>k__BackingField");
    f_ld_art_list     = F(c_leveldata, "<Artifacts>k__BackingField");
    f_ld_gem_list     = F(c_leveldata, "<DeepModeGems>k__BackingField");
    f_ld_lava_list    = F(c_leveldata, "<LavaWells>k__BackingField");
    f_ld_rig_list     = F(c_leveldata, "<Rigs>k__BackingField");
    f_ld_ref_list     = F(c_leveldata, "<Refineries>k__BackingField");
    f_ld_elbow_list   = F(c_leveldata, "<Elbows>k__BackingField");
    f_ld_pipe_list    = F(c_leveldata, "<Pipes>k__BackingField");
    f_ld_silo_list    = F(c_leveldata, "<Silos>k__BackingField");
    f_ld_ground       = F(c_leveldata, "<Ground>k__BackingField");

    f_lc_tick_delay      = F(c_levelconfig, "TickDelay");
    f_lc_is_deep         = F(c_levelconfig, "IsDeepMode");
    f_lc_rig_spill_chance = F(c_levelconfig, "RigSpillageChance");
    f_lc_rig_timer       = F(c_levelconfig, "RigTimer");
    f_lc_spill_factor    = F(c_levelconfig, "SpillageFineFactor");
    f_lc_spill_init      = F(c_levelconfig, "SpillageFineInitial");
    f_lc_spill_unit      = F(c_levelconfig, "SpillageFinePerUnit");
    f_lc_ref_overheat    = F(c_levelconfig, "RefineryOverheatTimer");
    f_lc_ref_burn        = F(c_levelconfig, "RefineryOilBurnRate");
    f_lc_ref_evap        = F(c_levelconfig, "RefineryWaterEvaporationRate");
    f_lc_ref_oil_leak    = F(c_levelconfig, "RefineryOilLeakRate");
    f_lc_ref_petrol_leak = F(c_levelconfig, "RefineryPetrolLeakRate");
    f_lc_ref_water_leak  = F(c_levelconfig, "RefineryWaterLeakRate");
    f_lc_heat_res        = F(c_levelconfig, "HeatResistance");
    f_lc_rock_cost       = F(c_levelconfig, "RockDrillingCost");
    f_lc_drill_water     = F(c_levelconfig, "DrillWaterConsumption");

    f_lc_rig_price       = F(c_levelconfig, "RigPrice");
    f_lc_rig_drill_price = F(c_levelconfig, "RigDrillPrice");
    f_lc_dyn_price       = F(c_levelconfig, "DynamitePrice");
    f_lc_ref_price       = F(c_levelconfig, "RefineryPrice");
    f_lc_ref_repair      = F(c_levelconfig, "RefineryRepairCost");
    f_lc_silo_conv       = F(c_levelconfig, "SiloConversionPrice");
    f_lc_ssilo_price     = F(c_levelconfig, "SuperSiloPrice");
    f_lc_elbow_price     = F(c_levelconfig, "ElbowPrice");
    f_lc_elbow_wrap      = F(c_levelconfig, "ElbowWrapPrice");
    f_lc_wagon_price     = F(c_levelconfig, "WagonPrice");
    f_lc_mole_price      = F(c_levelconfig, "MolePrice");
    f_lc_scan_base       = F(c_levelconfig, "ScannerBasePrice");
    f_lc_scan_rad        = F(c_levelconfig, "ScannerRadiusPrice");
    f_lc_heat_conv       = F(c_levelconfig, "HeatConversionCost");
    f_lc_dowser_price    = F(c_levelconfig, "DowserPrice");
    f_lc_wagon_herd      = F(c_levelconfig, "WagonHerd");
    f_lc_rig_cap         = F(c_levelconfig, "RigOilCapacity");
    f_lc_ssilo_stor      = F(c_levelconfig, "SuperSiloOilStorage");

    f_lc_dowser_spd      = F(c_levelconfig, "DowserSpeed");
    f_lc_mole_spd        = F(c_levelconfig, "MoleSpeedMultiplier");
    f_lc_ref_spd         = F(c_levelconfig, "RefinerySpeedMultiplier");

    f_lc_rig_spd_price   = F(c_levelconfig, "RigSpeedPrice");
    f_lc_silo_price      = F(c_levelconfig, "SiloPrice");
    f_lc_pipe_price      = F(c_levelconfig, "PipeUnitPrice");
    f_lc_wagon_upg_price = F(c_levelconfig, "WagonUpgradePrice");
    f_lc_wagon_max_spd   = F(c_levelconfig, "WagonMaxSpeed");
    f_lc_wagon_acc       = F(c_levelconfig, "WagonAcceleration");
    f_lc_wagon_dec       = F(c_levelconfig, "WagonDeceleration");
    f_lc_wagon_xfer      = F(c_levelconfig, "WagonTransfer");
    f_lc_pipe_drill      = F(c_levelconfig, "PipeDrillSpeed");
    f_lc_pipe_oil        = F(c_levelconfig, "PipeOilTransfer");
    f_lc_pipe_gas        = F(c_levelconfig, "PipeGasTransfer");
    f_lc_pipe_water      = F(c_levelconfig, "PipeWaterTransfer");
    f_lc_silo_stor       = F(c_levelconfig, "SiloOilStorage");
    f_lc_wagon_stor      = F(c_levelconfig, "WagonOilStorage");

    f_gnd_skip_fog = F(c_ground, "SkipFog");
    f_gnd_usize    = F(c_ground, "<USize>k__BackingField");
    f_gnd_vsize    = F(c_ground, "<VSize>k__BackingField");

    f_rig_ovf_timer   = F(c_rig,      "<OverflowTimer>k__BackingField");
    f_ref_oh_timer    = F(c_refinery, "<OverheatTimer>k__BackingField");
    f_ref_is_oh       = F(c_refinery, "<IsOverheating>k__BackingField");
    f_ref_exploded    = F(c_refinery, "<HasExploded>k__BackingField");
    f_ref_leak_oil    = F(c_refinery, "<IsLeakingOil>k__BackingField");
    f_ref_leak_pet    = F(c_refinery, "<IsLeakingPetrol>k__BackingField");
    f_ref_leak_wat    = F(c_refinery, "<IsLeakingWater>k__BackingField");
    f_elb_heat        = F(c_elbow,    "<Heat>k__BackingField");
    f_elb_spd_tier    = F(c_elbow,    "<SpeedTier>k__BackingField");
    f_elb_has_drill   = F(c_elbow,    "<HasDrill>k__BackingField");
    f_pipe_tier       = F(c_pipe,     "<Tier>k__BackingField");
    f_silo_tier       = F(c_silo,     "<Tier>k__BackingField");
    f_comp_oil_inc    = F(c_company,  "<OilPriceIncrement>k__BackingField");
    f_comp_petrol_inc = F(c_company,  "<PetrolPriceIncrement>k__BackingField");

    f_well_pos    = F(c_well,     "<Position>k__BackingField");
    f_well_supply = F(c_well,     "_supply");
    f_dia_pos     = F(c_diamond,  "<Position>k__BackingField");
    f_dia_picked  = F(c_diamond,  "<PickedUp>k__BackingField");
    f_art_pos     = F(c_artifact, "<Position>k__BackingField");
    f_art_name    = F(c_artifact, "<Name>k__BackingField");
    f_art_picked  = F(c_artifact, "<PickedUp>k__BackingField");
    f_gem_pos     = F(c_gem,      "<Position>k__BackingField");
    f_gem_picked  = F(c_gem,      "<PickedUp>k__BackingField");
    f_lava_left   = F(c_lava,     "Left");
    f_lava_top    = F(c_lava,     "Top");
    f_lava_right  = F(c_lava,     "Right");
    f_lava_bottom = F(c_lava,     "Bottom");

    f_camp_upgrades  = F(c_campaign,  "Upgrades");
    f_camp_artifacts = F(c_campaign,  "Artifacts");
    f_cu_name        = F(c_camp_upg,  "Name");
    f_cu_price       = F(c_camp_upg,  "Price");
    f_ca_name        = F(c_camp_art,  "Name");
    f_td_diamonds    = F(c_tenant,    "Diamonds");
    f_td_dynamites   = F(c_tenant,    "Dynamites");
    f_td_stocks      = F(c_tenant,    "Stocks");
    f_td_loans       = F(c_tenant,    "LoanUnits");
    f_td_bankrupt    = F(c_tenant,    "BankruptOccasions");
    f_td_owned_upgs  = F(c_tenant,    "OwnedUpgrades");
    f_td_artifacts   = F(c_tenant,    "Artifacts");

    NEED(c_startup && c_gameupdate && c_mainstreet && c_levelscript && c_groundfg && c_campaign_mgr && c_timemanager && c_helper, "Assembly-CSharp classes");
    NEED(c_level && c_leveldata && c_levelconfig && c_ground && c_rig && c_refinery && c_elbow && c_pipe && c_silo && c_company && c_well && c_diamond && c_artifact && c_gem && c_lava, "Turmoil classes");
    NEED(c_campaign && c_camp_data && c_tenant && c_camp_upg && c_camp_art, "Turmoil.Campaign classes");
    NEED(c_time && c_object && c_component && c_gameobject && c_camera, "UnityEngine classes");

    NEED(m_startup_awake && m_gameupdate_update && m_mainstreet_update && m_level_update && m_level_fixed, "tick methods");
    NEED(m_lvl_get_data && m_lvl_get_cfg && m_lvl_cur_time && m_lvl_cheat_money && m_lvl_cheat_ground && m_lvl_max_wagon && m_lvl_max_silo, "Level methods");
    NEED(m_gnd_uv_to_pos && m_gnd_uncover_range && m_comp_oil_price && m_comp_petrol_price && m_helper_to_world, "Ground/Company/Helper methods");
    NEED(m_ms_get_campdata && m_ms_cheat_art && m_ms_update_tenant && m_cm_get_camp && m_cm_get_campdata && m_cd_get_active && m_td_get_money && m_td_set_money, "Campaign/Town methods");
    NEED(m_time_get_ts && m_time_set_ts && m_time_set_fdt && m_obj_find_one && m_comp_get_go && m_go_set_active && m_cam_main && m_cam_w2s && m_cam_pw && m_cam_ph, "UnityEngine methods");

    NEED(f_obj_cached_ptr && f_ms_instance && f_ls_level && f_ls_init && f_ls_cam && f_lvl_cheat_ground, "Unity/Script fields");
    NEED(f_ld_money && f_ld_debt && f_ld_diamonds && f_ld_dynamite && f_ld_rigs && f_ld_extra_time && f_ld_wagon_tier && f_ld_companies && f_ld_wells && f_ld_lava_list && f_ld_ground, "LevelData fields");
    NEED(f_lc_tick_delay && f_lc_rig_spill_chance && f_lc_rig_timer && f_lc_ref_overheat && f_lc_heat_res && f_lc_rock_cost && f_lc_rig_price && f_lc_pipe_price && f_lc_wagon_max_spd && f_lc_silo_stor, "LevelConfig fields");
    NEED(f_gnd_skip_fog && f_gnd_usize && f_gnd_vsize && f_rig_ovf_timer && f_ref_oh_timer && f_elb_spd_tier && f_elb_has_drill && f_pipe_tier && f_silo_tier && f_comp_oil_inc && f_comp_petrol_inc, "Entity fields");
    NEED(f_well_pos && f_well_supply && f_dia_pos && f_art_pos && f_lava_left && f_camp_upgrades && f_td_stocks && f_td_owned_upgs && f_td_artifacts, "ESP/Campaign fields");

    long hooks_ok = (m_startup_awake ? 1 : 0) + (m_gameupdate_update ? 1 : 0) +
                    (m_mainstreet_update ? 1 : 0) + (m_level_update ? 1 : 0) +
                    (m_level_fixed ? 1 : 0);
    __atomic_store_n(&g_hooks_ok, hooks_ok, __ATOMIC_RELEASE);
    __atomic_store_n(&g_resolved_ok, (missing == 0) ? 1 : 0, __ATOMIC_RELEASE);

    tm_log("resolved_ok=%d missing=%d hooks=%ld/%ld (Startup=%p GameUpdate=%p MainStreet=%p LevelUpd=%p LevelFix=%p)",
           (missing == 0) ? 1 : 0, missing, hooks_ok, g_hooks_total,
           (void *)m_startup_awake, (void *)m_gameupdate_update,
           (void *)m_mainstreet_update, (void *)m_level_update, (void *)m_level_fixed);

    if (out_startup_awake)     *out_startup_awake     = m_startup_awake;
    if (out_gameupdate_update) *out_gameupdate_update = m_gameupdate_update;
    if (out_mainstreet_update) *out_mainstreet_update = m_mainstreet_update;
    if (out_level_update)      *out_level_update      = m_level_update;
    if (out_level_fixed)       *out_level_fixed       = m_level_fixed;

    if (__atomic_exchange_n(&g_q[TM_A_DIAG], 0, __ATOMIC_ACQ_REL) > 0)
        act_diag();

    if (g_selftest_mode) {
        TmSnapshot s;
        tm_get_snapshot(&s);
        write_selftest_report(&s, "init_done");
    }
    return 1;
}
