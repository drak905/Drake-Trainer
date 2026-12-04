/*
 * Crashlands trainer - interface between the game logic (cl_main.c) and the in-game ImGui overlay (cl_overlay.cpp).
 *
 * Threading rules
 *   - Every GameMaker call happens on the game's main thread, inside the hook of gml_Script_status_speedmod
 *     (runs once per frame while a player exists).  The overlay (render thread) and the hotkey thread only flip
 *     volatile flags / post requests; cl_main.c executes them.
 */
#ifndef CL_TRAINER_H
#define CL_TRAINER_H

#ifdef __cplusplus
extern "C" {
#endif

#define CL_TRAINER_VERSION "1.0"

/* toggles */
enum { CL_F_GOD = 0, CL_F_UNLIM, CL_F_NOCD, CL_F_SPEED2, CL_F_COUNT };
/* one-shot actions */
enum { CL_A_HEAL = 0, CL_A_RESOURCES, CL_A_REVEAL, CL_A_RECIPES, CL_A_TELEPORT, CL_A_COUNT };

typedef struct ClSnapshot {
    int  have_player;                  /* 1 while the tick hook sees a running game */
    int  hardcore;                     /* 1 = Hardcore save: features are locked */
    int  toggles[CL_F_COUNT];
    long hooks_ok, hooks_total, ticks;
    int  item_id, item_amount;
} ClSnapshot;

/* ---- provided by cl_main.c ---- */
void cl_get_snapshot(ClSnapshot *out);
int  cl_feature_get(int id);
void cl_feature_set(int id, int on);        /* thread-safe */
void cl_feature_toggle(int id);             /* thread-safe */
void cl_action(int id);                     /* thread-safe, runs on the game thread */
void cl_set_item(int id, int amount);
const char *cl_dir(void);                   /* folder of Crashlands.exe, no trailing '\' */
void cl_log(const char *fmt, ...);

/* ---- provided by cl_overlay.cpp ---- */
void cl_overlay_start(void);                /* spawns the Present-hook thread */
void cl_overlay_toggle_menu(void);          /* F10 / Insert */
void cl_overlay_toast(const char *en, const char *vi);
long cl_overlay_frames(void);
int  cl_overlay_menu_open(void);
void cl_overlay_set_menu_open(int open);

#ifdef __cplusplus
}
#endif
#endif
