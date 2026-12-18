/*
 *  Disco Elysium macOS Trainer - shared interface between loader, game logic, and Metal overlay.
 *
 *  Threading contract:
 *  - Every IL2CPP call runs strictly on Unity's main thread (UpdateManager.Update / InputManager.Update).
 *  - The Metal render thread and NSEvent key handlers only flip atomic flags / read mutex-guarded snapshots.
 */
#ifndef DE_TRAINER_H
#define DE_TRAINER_H

#include "de_il2cpp.h"

#define DE_TRAINER_VERSION "1.0.1"

#ifdef __cplusplus
extern "C" {
#endif

/* Persistent toggles (F1, F3, F5, F6, F7) */
enum {
    DE_F_GOD = 0,               /* F1: God Mode (no Health/Morale damage + auto-heal) */
    DE_F_UNLIM_MONEY_ITEMS,     /* F3: Unlimited Money (>= 9999.00 Real) & Healing Charges/Consumables */
    DE_F_SPEED2X,               /* F5: Move Speed multiplier (default 2.0x) */
    DE_F_ALWAYS_PASS,           /* F6: Always Pass Active Skill Checks (White / Red) */
    DE_F_SHOW_ITEMS,            /* F7: Show All Items, Containers & Orbs on Map */
    DE_F_COUNT
};

/* One-shot actions (F2, F4, F8, F12) */
enum {
    DE_A_ADD_MONEY = 0,         /* F2: Add +100.00 Real (+10000 cents) */
    DE_A_ADD_SP_XP,             /* F4: Add +5 Skill Points & +500 XP */
    DE_A_HEAL_THOUGHTS,         /* F8: Full Heal Health/Morale & Instant Finish Cooking Thoughts */
    DE_A_DIAG,                  /* F12: Write diagnostics & self-test report */
    DE_A_COUNT
};

#define DE_MAX_MARKERS 160
enum {
    DE_K_CONTAINER = 0,
    DE_K_INTERACTABLE,
    DE_K_ORB,
    DE_K_COUNT
};

typedef struct DeMarker {
    float x, y;
    int   kind;
    char  label[48];
} DeMarker;

typedef struct DeSnapshot {
    int      have_game;             /* 1 once IL2CPP classes resolved and tick active */
    int      in_world;              /* 1 when active PlayerCharacter instance exists */
    int      hooks_ok, hooks_total;
    long     ticks;
    int      toggles[DE_F_COUNT];
    float    speed_mult;            /* 1.0f .. 4.0f (default 2.0f) */
    double   health_cur, morale_cur;
    int32_t  real_cents;
    int32_t  skill_points;
    int32_t  xp_amount;
    int32_t  level;
    int32_t  heal_end_charges, heal_vol_charges;
    float    walk_speed, run_speed;
    long     dmg_blocked;
    long     checks_forced;
    long     charges_saved;
    int      n_markers;
    float    cam_w, cam_h;
    int      marker_counts[DE_K_COUNT];
    DeMarker markers[DE_MAX_MARKERS];
} DeSnapshot;

/* ---- loader (de_trainer_mac.c) ---- */
void         de_log(const char *fmt, ...);
const char  *de_dir(void);
Il2CppClass *de_find_class(const char *ns, const char *name);
Il2CppClass *de_find_class_in(const char *image_name, const char *ns, const char *name);

/* ---- game logic (de_game_mac.c) ---- */
void  de_game_start(void);
void  de_get_snapshot(DeSnapshot *out);
int   de_feature_get(int id);
void  de_feature_set(int id, int on);
void  de_feature_toggle(int id);
float de_speed_mult_get(void);
void  de_speed_mult_set(float mult);
void  de_action(int id);

/* ---- overlay (de_overlay_mac.mm) ---- */
void de_overlay_start(void);
void de_overlay_toggle_menu(void);
void de_overlay_set_menu_open(int open);
int  de_overlay_menu_open(void);
void de_overlay_toggle_language(void);
int  de_overlay_lang_vi(void);
void de_overlay_toast(const char *en, const char *vi);
long de_overlay_frames(void);
int  de_overlay_font_vi_ok(void);

#ifdef __cplusplus
}
#endif

#endif /* DE_TRAINER_H */
