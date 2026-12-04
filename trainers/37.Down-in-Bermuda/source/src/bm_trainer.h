/*
 * Down in Bermuda trainer - interface between the game logic (bm_game.c),
 * the loader (bm_trainer.c) and the in-game Dear ImGui overlay (bm_overlay.cpp).
 *
 * Threading: every il2cpp call that changes the game runs on the game's main
 * thread (AppDelegate.Update hook).  The overlay (render thread) and the
 * hotkey thread only flip flags / post requests; bm_game.c executes them.
 */
#ifndef BM_TRAINER_H
#define BM_TRAINER_H
#include "bm_il2cpp.h"

#define BM_TRAINER_VERSION "1.0"

#ifdef __cplusplus
extern "C" {
#endif

/* toggles (stay on until switched off) */
enum { BM_F_TIME2 = 0, BM_F_MARKERS, BM_F_GATES, BM_F_COUNT };

/* one-shot actions */
enum {
    BM_A_UNLOCK = 0,     /* unlock all islands            */
    BM_A_REVEAL,         /* reveal the whole star map     */
    BM_A_STARS,          /* fill every star gate          */
    BM_A_KEYS,           /* all keys                      */
    BM_A_RELICS,         /* all relics                    */
    BM_A_DIAG,           /* write diagnostics to the log  */
    BM_A_COUNT
};

#define BM_MAX_MARKERS 256
enum { BM_K_STAR = 0, BM_K_RELIC, BM_K_KEY, BM_K_MAP, BM_K_MEMORY, BM_K_COUNT };

typedef struct BmMarker { float x, y; int kind; } BmMarker;

typedef struct BmSnapshot {
    int   have_game;                  /* 1 once the game's main object was seen */
    long  hooks_ok, ticks;
    int   toggles[BM_F_COUNT];
    float timescale;
    int   unlocked_worlds, total_worlds;
    int   keys_have, relics_have, relics_total, maps_have, maps_total;
    int   n_markers;                  /* valid entries in markers[] */
    float cam_w, cam_h;               /* camera pixel size the marker coordinates refer to (origin bottom-left) */
    int   marker_counts[BM_K_COUNT];
    BmMarker markers[BM_MAX_MARKERS];
} BmSnapshot;

/* ---- loader (bm_trainer.c) ---- */
void bm_log(const char *fmt, ...);
const char *bm_dir(void);
int  bm_flag_file(const char *name);
Il2CppClass *bm_find_class(const char *ns, const char *name);

/* ---- game logic (bm_game.c) ---- */
void bm_game_start(void);                       /* called once the il2cpp runtime is ready */
void bm_get_snapshot(BmSnapshot *out);
int  bm_feature_get(int id);
void bm_feature_set(int id, int on);            /* thread-safe */
void bm_feature_toggle(int id);
void bm_action(int id);                         /* thread-safe, runs on the game thread */
void bm_hotkey_thread_start(void);

/* ---- overlay (bm_overlay.cpp) ---- */
void bm_overlay_start(void);
void bm_overlay_toggle_menu(void);
void bm_overlay_toast(const char *en, const char *vi);
void bm_overlay_toggle_language(void);
long bm_overlay_frames(void);
int  bm_overlay_menu_open(void);
void bm_overlay_set_menu_open(int open);

#ifdef __cplusplus
}
#endif
#endif
