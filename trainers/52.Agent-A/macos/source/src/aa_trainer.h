/*
 *  Agent A: A Puzzle in Disguise - macOS trainer shared interface
 *
 *  Threading contract:
 *  - Every IL2CPP call runs strictly on Unity's main thread (AppDelegate.Update slot[0] hook).
 *  - The Metal render thread and NSEvent key handlers only flip atomic flags or read
 *    mutex-guarded snapshots.
 */
#ifndef AA_TRAINER_H
#define AA_TRAINER_H

#include "aa_il2cpp.h"

#define AA_TRAINER_VERSION "1.0"

#ifdef __cplusplus
extern "C" {
#endif

/* Persistent toggles */
enum {
    AA_F_FREEZE_TIMER = 0,  /* F1: Freeze Speedrun Timer (totalPlayDuration / TotalPlaySeconds) */
    AA_F_SPEED,             /* F5: Game Speed multiplier (1.0x - 3.0x, default 2.0x) */
    AA_F_INSTANT_TRANS,     /* Menu toggle: Instant Room & Close-Up Transitions */
    AA_F_ESP,               /* F6: Show All Items, Puzzles & Hotspots ESP */
    AA_F_COUNT
};

/* One-shot actions */
enum {
    AA_A_COLLECT_ROOM = 0,  /* F2: Collect All Items in Room */
    AA_A_KEYS_ROOM,         /* F3: Give Keys/Items Needed in Room */
    AA_A_ALL_ITEMS,         /* Menu: Give All 132 Items */
    AA_A_SOLVE_PUZZLES,     /* F4: Solve Puzzles in Room */
    AA_A_OPEN_SKIP,         /* F7: Open Doors & Skip Cutscene */
    AA_A_UNLOCK_ALL,        /* F8: Unlock All 31 Achievements & Missions */
    AA_A_JUMP_CH1,          /* Menu: Jump to Chapter 1 */
    AA_A_JUMP_CH2,          /* Menu: Jump to Chapter 2 */
    AA_A_JUMP_CH3,          /* Menu: Jump to Chapter 3 */
    AA_A_JUMP_CH4,          /* Menu: Jump to Chapter 4 */
    AA_A_JUMP_CH5,          /* Menu: Jump to Chapter 5 */
    AA_A_DIAG,              /* F12: Diagnostics (agenta_trainer.log + selftest JSON) */
    AA_A_COUNT
};

#define AA_MAX_MARKERS 256
enum {
    AA_K_COLLECTABLE = 0,
    AA_K_PUZZLE,
    AA_K_PORTAL,
    AA_K_SIMPLE,
    AA_K_COUNT
};

typedef struct AaMarker {
    float x, y;
    int   kind;
    int   locked;
    char  label[96];
    char  hint[96];
} AaMarker;

typedef struct AaSnapshot {
    int     have_game;          /* 1 once AppDelegate.Update hook is active and AppDelegate seen */
    int     in_scene;           /* 1 when AppCoreComplete.CurrentScene != NULL */
    long    hooks_ok, hooks_total, ticks;
    int     toggles[AA_F_COUNT];
    float   speed_mult;         /* 1.0f .. 3.0f (default 2.0f) */
    float   timescale;          /* current UnityEngine.Time.timeScale */
    int     app_state;          /* 0=None, 1=Title, 2=Home, 3=Game */
    int     paused;             /* YakAndCo.AppCore.AppCore.Paused */
    int     chapter;            /* -1=None, 0..4 = Chapter 1..5 */
    int     scene_type;         /* SceneType enum value */
    char    scene_name[48];
    float   play_time;          /* AppDelegate.totalPlayDuration */
    int     play_seconds;       /* GameDataContainer.GetTotalPlaySeconds() */
    int     video_playing;
    int     cutscene_playing;
    int     room_collectables;
    int     room_puzzles;
    int     room_portals;
    int     room_simples;
    int     n_markers;
    float   cam_w, cam_h;       /* camera pixel dimensions (origin bottom-left) */
    int     marker_counts[AA_K_COUNT];
    AaMarker markers[AA_MAX_MARKERS];
} AaSnapshot;

/* ---- loader (aa_trainer_mac.c) ---- */
void         aa_log(const char *fmt, ...);
const char  *aa_dir(void);
int          aa_flag_file(const char *name);
Il2CppClass *aa_find_class(const char *ns, const char *name);
Il2CppClass *aa_find_class_in(const char *image_name, const char *ns, const char *name);

/* ---- game logic (aa_game_mac.c) ---- */
void  aa_game_start(void);
void  aa_get_snapshot(AaSnapshot *out);
int   aa_feature_get(int id);
void  aa_feature_set(int id, int on);
void  aa_feature_toggle(int id);
float aa_speed_mult_get(void);
void  aa_speed_mult_set(float mult);
void  aa_action(int id);

/* ---- overlay (aa_overlay_mac.mm) ---- */
void aa_overlay_start(void);
void aa_overlay_toggle_menu(void);
void aa_overlay_set_menu_open(int open);
int  aa_overlay_menu_open(void);
void aa_overlay_toggle_language(void);
int  aa_overlay_lang_vi(void);
void aa_overlay_toast(const char *en, const char *vi);
long aa_overlay_frames(void);
int  aa_overlay_font_vi_ok(void);

#ifdef __cplusplus
}
#endif

#endif /* AA_TRAINER_H */
