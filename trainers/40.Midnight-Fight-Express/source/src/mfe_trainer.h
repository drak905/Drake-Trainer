/*
 * Midnight Fight Express trainer - interface between the game logic (mfe_game.c),
 * the loader (mfe_trainer.c) and the in-game Dear ImGui overlay (mfe_overlay.cpp).
 *
 * Threading: every il2cpp call that changes the game runs on the game's main
 * thread (RewiredInputController.Update hook + the damage/ammo hooks).  The
 * overlay (render thread) and the hotkey thread only flip flags / post requests;
 * mfe_game.c executes them.
 */
#ifndef MFE_TRAINER_H
#define MFE_TRAINER_H
#include "mfe_il2cpp.h"

#define MFE_TRAINER_VERSION "1.0"

#ifdef __cplusplus
extern "C" {
#endif

/* toggles (stay on until switched off) */
enum { MFE_F_GOD = 0, MFE_F_UMONEY, MFE_F_SAFE, MFE_F_SPEED, MFE_F_SHOW, MFE_F_AMMO, MFE_F_OHK, MFE_F_COUNT };

/* one-shot actions */
enum { MFE_A_MONEY = 0, MFE_A_SKILL, MFE_A_HEAL, MFE_A_DIAG, MFE_A_COUNT };

typedef struct MfeSnapshot {
    int   have_game;                  /* 1 once the game's main objects were seen */
    int   in_level;                   /* 1 while a player character exists */
    long  hooks_ok, ticks;
    int   toggles[MFE_F_COUNT];
    int   health, max_health, energy, stamina;
    int   money, skill_points;        /* -1 = not known yet */
    int   speed_mode;                 /* 0 none, 1 game speed boost, 2 animator speed, 3 time scale */
} MfeSnapshot;

/* ---- loader (mfe_trainer.c) ---- */
void mfe_log(const char *fmt, ...);
const char *mfe_dir(void);
int  mfe_flag_file(const char *name);
Il2CppClass *mfe_find_class(const char *ns, const char *name);

/* ---- game logic (mfe_game.c) ---- */
void mfe_game_start(void);                       /* called once the il2cpp runtime is ready */
void mfe_get_snapshot(MfeSnapshot *out);
int  mfe_feature_get(int id);
void mfe_feature_set(int id, int on);            /* thread-safe */
void mfe_feature_toggle(int id);
void mfe_action(int id);                         /* thread-safe, runs on the game thread */
void mfe_hotkey_thread_start(void);

/* ---- overlay (mfe_overlay.cpp) ---- */
void mfe_overlay_start(void);
void mfe_overlay_toggle_menu(void);
void mfe_overlay_toast(const char *en, const char *vi);
void mfe_overlay_toggle_language(void);
long mfe_overlay_frames(void);
int  mfe_overlay_menu_open(void);
void mfe_overlay_set_menu_open(int open);

#ifdef __cplusplus
}
#endif
#endif
