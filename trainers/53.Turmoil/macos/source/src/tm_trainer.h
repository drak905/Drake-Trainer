/*
 *  Turmoil - macOS Trainer shared interface (Unity 2020.3.47f1 Mono Universal).
 *
 *  Threading contract:
 *  - Every Mono runtime call executes strictly on Unity's main thread inside the
 *    mono_runtime_invoke proxy (StartupScreen.Awake, GameUpdateManager.Update,
 *    MainStreet.Update, LevelScript.Update, LevelScript.FixedUpdate) with a
 *    thread-local re-entrancy guard calling orig_mono_runtime_invoke directly.
 *  - Metal rendering and NSEvent key handlers only flip atomic flags or read
 *    mutex-guarded snapshots.
 */
#ifndef TM_TRAINER_H
#define TM_TRAINER_H

#include "tm_mono.h"

#define TM_TRAINER_VERSION "1.0"

#ifdef __cplusplus
extern "C" {
#endif

/* Fixed-point structs matching Turmoil.dll */
typedef struct TmFix32 {
    int32_t raw;
} TmFix32;

typedef struct TmFix64 {
    int64_t raw;
} TmFix64;

typedef struct TmGamePos {
    TmFix32 i;
    TmFix32 j;
} TmGamePos;

typedef struct TmContainer {
    TmFix64 oil;
    TmFix64 gas;
    TmFix64 water;
    TmFix64 petrol;
} TmContainer;

typedef struct TmVec3 {
    float x;
    float y;
    float z;
} TmVec3;

/* Main-thread invocation sources */
enum {
    TM_SRC_STARTUP = 0,
    TM_SRC_GAMEUPDATE,
    TM_SRC_MAINSTREET,
    TM_SRC_LEVEL_UPDATE,
    TM_SRC_LEVEL_FIXED
};

/* Persistent toggles */
enum {
    TM_F_GOD = 0,       /* F1: God Mode (No Spills/Fines, Freeze Timer, No Overheat, Heat Res, Free Rock Drill) */
    TM_F_UNLIM_MONEY,   /* F3: Unlimited Money, Free Purchases & Unlimited Items/Units */
    TM_F_UNIT_SPEED,    /* F5: Unit & Drill Speed Multiplier (1.0x - 4.0x, default 2.0x) */
    TM_F_GAME_SPEED,    /* Menu toggle: Game Speed Time.timeScale (1.0x - 5.0x, default 2.0x) */
    TM_F_ESP,           /* F6: Show All Underground Oil, Gas, Water, Diamonds, Artifacts & Magma */
    TM_F_HIGH_PRICES,   /* F7: High Oil & Petrol Market Prices ($2.50+) */
    TM_F_COUNT
};

/* One-shot actions */
enum {
    TM_A_ADD_MONEY = 0,     /* F2: Add Money +$50,000 (Level and/or Town ActivePlayer) */
    TM_A_UNLOCK_ALL,        /* F4: Unlock All Upgrades, Artifacts & Majority Stocks (51) */
    TM_A_UNLOCK_UPGRADES,   /* Menu: Unlock All Town Upgrades */
    TM_A_GRANT_ARTIFACTS,   /* Menu: Grant All Artifacts */
    TM_A_MAJORITY_STOCKS,   /* Menu: Set Majority Stocks (51) */
    TM_A_UNCOVER_MAX,       /* F8: Uncover All Fog & Max Unit Tiers/Capacities */
    TM_A_DIAG,              /* F12: Diagnostics (turmoil_trainer.log + selftest JSON) */
    TM_A_COUNT
};

#define TM_MAX_MARKERS 256
enum {
    TM_K_OIL = 0,
    TM_K_GAS,
    TM_K_WATER,
    TM_K_DIAMOND,
    TM_K_ARTIFACT,
    TM_K_GEM,
    TM_K_LAVA,
    TM_K_COUNT
};

typedef struct TmMarker {
    float x, y;
    int   kind;
    float amount;
    float depth;
    char  label[64];
} TmMarker;

typedef struct TmSnapshot {
    int     have_game;
    int     resolved_ok;
    int     in_level;
    int     in_town;
    int     paused;
    long    hooks_ok, hooks_total, ticks;
    int     toggles[TM_F_COUNT];
    float   unit_speed_mult;    /* 1.0f .. 4.0f (default 2.0f) */
    float   game_speed_mult;    /* 1.0f .. 5.0f (default 2.0f) */
    float   timescale;          /* current UnityEngine.Time.timeScale */
    double  level_money;
    double  level_debt;
    double  level_time;
    double  level_duration;
    double  extra_time;
    int     diamonds;
    int     dynamites;
    int     owned_rigs;
    int     wagon_tier;
    int     max_wagon_tier;
    int     town_money;
    int     town_stocks;
    int     town_upgrades_owned;
    int     town_upgrades_total;
    float   oil_price_left;
    float   oil_price_right;
    float   petrol_price_left;
    float   petrol_price_right;
    int     wells_count;
    int     lava_count;
    int     diamonds_count;
    int     artifacts_count;
    int     n_markers;
    float   cam_w, cam_h;
    int     marker_counts[TM_K_COUNT];
    TmMarker markers[TM_MAX_MARKERS];
} TmSnapshot;

/* ---- loader (tm_trainer_mac.c) ---- */
void        tm_log(const char *fmt, ...);
const char *tm_dir(void);
int         tm_flag_file(const char *name);
MonoDomain *tm_mono_domain(void);
MonoImage  *tm_get_image(const char *name);
MonoClass  *tm_find_class(const char *ns, const char *name);
MonoClass  *tm_find_class_in(const char *image_name, const char *ns, const char *name);

/* ---- game logic (tm_game_mac.c) ---- */
int   tm_game_init(MonoMethod **out_startup_awake,
                   MonoMethod **out_gameupdate_update,
                   MonoMethod **out_mainstreet_update,
                   MonoMethod **out_level_update,
                   MonoMethod **out_level_fixed);
void  tm_on_tick(int source, void *obj);
void  tm_game_on_exit(void);
void  tm_get_snapshot(TmSnapshot *out);
int   tm_feature_get(int id);
void  tm_feature_set(int id, int on);
void  tm_feature_toggle(int id);
float tm_unit_speed_mult_get(void);
void  tm_unit_speed_mult_set(float mult);
float tm_game_speed_mult_get(void);
void  tm_game_speed_mult_set(float mult);
void  tm_action(int id);

/* ---- overlay (tm_overlay_mac.mm) ---- */
void tm_overlay_start(void);
void tm_overlay_toggle_menu(void);
void tm_overlay_set_menu_open(int open);
int  tm_overlay_menu_open(void);
void tm_overlay_toggle_language(void);
int  tm_overlay_lang_vi(void);
void tm_overlay_toast(const char *en, const char *vi);
long tm_overlay_frames(void);
int  tm_overlay_font_vi_ok(void);

#ifdef __cplusplus
}
#endif

#endif /* TM_TRAINER_H */
