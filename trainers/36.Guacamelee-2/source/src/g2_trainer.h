/*
 * Guacamelee! 2 trainer - interface between the game logic (g2_trainer.c) and the
 * in-game Dear ImGui overlay (g2_overlay.cpp).
 *
 * Threading: game calls (GainCurrency ...) run on a game thread (Character::Update hook) or,
 * in menus, on the render thread.  The overlay and the hotkey thread only flip flags / post
 * requests.  The overlay never touches game memory: it reads a G2Snapshot.
 */
#ifndef G2_TRAINER_H
#define G2_TRAINER_H

#ifdef __cplusplus
extern "C" {
#endif

#define G2_TRAINER_VERSION "1.0.0"

/* toggles (all start OFF) */
enum {
    G2_F_GOD = 0,
    G2_F_STAMINA,
    G2_F_INFMONEY,
    G2_F_JUMP,
    G2_F_SPEED,
    G2_F_MAP,
    G2_F_OHK,
    G2_F_INTENSO,
    G2_F_DEBUGMENU,
    G2_F_COUNT
};

/* one-shot actions */
enum {
    G2_A_ADDGOLD = 0,
    G2_A_ADDPLAT,
    G2_A_SPEEDCYCLE,
    G2_A_DIAG,
    G2_A_COUNT
};

typedef struct G2Snapshot {
    int  in_game;                       /* a player entity was seen recently */
    int  gold, platinum;                /* -1 = unknown */
    float speed_mult;
    int  avail_f[G2_F_COUNT];
    int  avail_a[G2_A_COUNT];
    int  toggles[G2_F_COUNT];
    int  add_amount;
    long hooks_ok, ticks;
    char hotkey_f[G2_F_COUNT][8];
    char hotkey_a[G2_A_COUNT][8];
} G2Snapshot;

/* ---- provided by g2_trainer.c ---- */
void g2_get_snapshot(G2Snapshot *out);
int  g2_feature_get(int id);
void g2_feature_set(int id, int on);        /* thread-safe */
void g2_action(int id);                     /* thread-safe */
const char *g2_dir(void);                   /* folder of Game64.exe, no trailing '\' */
void g2_log(const char *fmt, ...);
void g2_render_tick(void);                  /* called by the overlay every frame (runs queued tasks in menus) */

/* ---- provided by g2_overlay.cpp ---- */
void g2_overlay_start(void);                /* spawns the Present-hook thread */
void g2_overlay_toggle_menu(void);
void g2_overlay_toast(const char *msg);
long g2_overlay_frames(void);
int  g2_overlay_menu_open(void);
void g2_overlay_set_menu_open(int open);

#ifdef __cplusplus
}
#endif
#endif
