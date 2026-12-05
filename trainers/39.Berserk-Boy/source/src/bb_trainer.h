/*
 * Berserk Boy trainer - interface between the game logic (bb_main.c) and the in-game ImGui overlay (bb_overlay.cpp).
 *
 * Threading rules
 *   - Every GameMaker call (variables, ds_map functions, scripts) happens on the game's main thread, inside the hook of
 *     gml_Object_PlayerObj_Step_0 or gml_Script_plat_phys_kinematic_do_movement.  The overlay (render thread) and the hotkey
 *     thread only flip volatile flags / post requests; bb_main.c executes them.
 */
#ifndef BB_TRAINER_H
#define BB_TRAINER_H

#ifdef __cplusplus
extern "C" {
#endif

#define BB_TRAINER_VERSION "1.0"

/* toggles */
enum { BB_F_GOD = 0, BB_F_UNLIM_MONEY, BB_F_SPEED2, BB_F_JUMP, BB_F_UNLIM_LIVES, BB_F_COUNT };
/* one-shot actions */
enum { BB_A_REFILL = 0, BB_A_MONEY, BB_A_WORLDS, BB_A_COUNT };

typedef struct BbSnapshot {
    int  have_player;                  /* 1 while the tick hook sees a running game */
    int  supported;                    /* 1 = exe matches the pinned build */
    int  toggles[BB_F_COUNT];
    long hooks_ok, hooks_total, ticks;
    int  hp, mp, ep, lives, money;     /* last values read from the game's save map (-1 = unknown) */
    int  money_step;
} BbSnapshot;

/* ---- provided by bb_main.c ---- */
void bb_get_snapshot(BbSnapshot *out);
int  bb_feature_get(int id);
void bb_feature_set(int id, int on);        /* thread-safe */
void bb_feature_toggle(int id);             /* thread-safe */
void bb_action(int id);                     /* thread-safe, runs on the game thread */
void bb_set_money_step(int n);
const char *bb_dir(void);                   /* folder of BERSERK BOY.exe, no trailing '\' */
void bb_log(const char *fmt, ...);

/* ---- provided by bb_overlay.cpp ---- */
void bb_overlay_start(void);                /* spawns the Present-hook thread */
void bb_overlay_toggle_menu(void);          /* F10 / Insert */
void bb_overlay_toast(const char *en, const char *vi);
long bb_overlay_frames(void);
int  bb_overlay_menu_open(void);
void bb_overlay_set_menu_open(int open);

#ifdef __cplusplus
}
#endif
#endif
