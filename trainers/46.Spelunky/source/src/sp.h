/* Spelunky HD trainer - shared declarations (x86, dinput8.dll proxy) */
#pragma once
#include <stdint.h>

#define SP_VERSION "1.0"
/* GOG build gog-9, 1,710,592 bytes. The second hash is the exe with the Vietnamese pack's 4-byte patch (written by the VI chat). */
#define SP_EXE_SHA256_VANILLA "F2C2D4303826341E85C85232BB654413C774E79E22204597B048E92401CFBE29"
#define SP_EXE_SHA256_VI      "bf97a3ed247221e84e47fea4687502fa763e293c4a09e4978972df5bcaef8c69"

enum FeatureId {
    F_GOD = 0,      /* F1  god mode */
    F_MONEY_ADD,    /* F2  add money (one-shot) */
    F_JUMP,         /* F3  unlimited jump */
    F_UNLIM,        /* F4  unlimited money + bombs + ropes */
    F_SPEED,        /* F5  move speed x2 */
    F_ITEMS,        /* F6  item radar (the game has no map) */
    F_HEAL,         /* F7  refill health, bombs, ropes (one-shot) */
    F_COUNT
};

struct FeatureInfo {
    const char *en, *vi;        /* name */
    const char *tip_en, *tip_vi;
    int vk;                     /* hotkey (default, the ini can change it) */
    const char *key;            /* label */
    int is_action;              /* 1 = one-shot, 0 = toggle */
};

struct Snapshot {
    int  ok;                    /* exe hash matched */
    int  in_game;               /* a player-1 entity exists (Adventure mode) */
    int  toggles[F_COUNT];
    int  supported[F_COUNT];    /* feature has a working implementation */
    int  hp, bombs, ropes, money;
    int  stage;
    int  items_n;               /* markers for F6 */
};

#ifdef __cplusplus
extern "C" {
#endif
void sp_log(const char *fmt, ...);
const char *sp_dir(void);                  /* folder of Spelunky.exe */
int  sp_ini_int(const char *section, const char *key, int def);
extern struct FeatureInfo SP_FI[F_COUNT];
int  sp_feature_get(int id);
void sp_feature_press(int id);             /* hotkey / click */
void sp_get_snapshot(struct Snapshot *s);
void sp_game_start(void);                  /* called once after the build check passed */
void sp_game_tick(void);                   /* once per frame, from the Present hook (game's main thread) */
void sp_game_press(int id);                /* action or toggle changed */
void sp_game_snapshot(struct Snapshot *s);
int  sp_game_marker_count(void);
int  sp_game_marker(int i, float *x, float *y, int *kind);   /* screen-space */
void sp_dbg_frame(void);                   /* debug build only: per-frame trace */
void sp_dbg_start(void);                   /* debug build only (file-command debugger), empty otherwise */
void sp_overlay_start(void);
void sp_overlay_toast(const char *en, const char *vi);
void sp_overlay_toggle_menu(void);
void sp_overlay_toggle_lang(void);
long sp_overlay_frames(void);
#ifdef __cplusplus
}
#endif
