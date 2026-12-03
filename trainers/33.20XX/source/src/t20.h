/* 20XX trainer - shared declarations (x86, dinput8.dll proxy) */
#pragma once
#include <stdint.h>

#define T20_VERSION "1.0"
#define T20_EXE_SHA256 "9778689DC6BB5821DA9373761068A26A2F94DBF01FEFE0D616C3DBE0C57D99D2"

enum FeatureId {
    F_GOD = 0,      /* F1  god mode */
    F_MONEY_ADD,    /* F2  add money (one-shot) */
    F_UNLIM,        /* F3  unlimited money and items */
    F_JUMP,         /* F4  unlimited jump */
    F_SPEED,        /* F5  move speed x2 */
    F_ITEMS,        /* F6  show all items (map markers) */
    F_HEAL,         /* F7  refill health and energy (one-shot) */
    F_ONEHIT,       /* F8  one-hit kill */
    F_COUNT
};

struct FeatureInfo {
    const char *en, *vi;        /* name */
    const char *tip_en, *tip_vi;
    int vk;                     /* hotkey */
    const char *key;            /* label */
    int is_action;              /* 1 = one-shot, 0 = toggle */
};

struct Snapshot {
    int  ok;                    /* build verified and game state found */
    int  in_game;
    int  toggles[F_COUNT];
    int  supported[F_COUNT];    /* feature has a working implementation */
    int  hp, hp_max, money;
    int  items_n;               /* markers for F6 */
};

#ifdef __cplusplus
extern "C" {
#endif
void t20_log(const char *fmt, ...);
const char *t20_dir(void);                 /* folder of 20XX.exe */
extern const struct FeatureInfo T20_FI[F_COUNT];
int  t20_feature_get(int id);
void t20_feature_press(int id);            /* hotkey / click */
void t20_get_snapshot(struct Snapshot *s);
void t20_game_start(void);                 /* called once after the build check passed */
void t20_game_tick(void);                  /* ~100 Hz worker */
void t20_game_press(int id);               /* action or toggle changed */
void t20_game_snapshot(struct Snapshot *s);
int  t20_game_marker_count(void);
int  t20_game_marker(int i, float *x, float *y, int *kind);   /* screen-space */
void t20_dbg_start(void);                  /* debug build only (file-command debugger), empty otherwise */
void t20_overlay_start(void);
void t20_overlay_toast(const char *en, const char *vi);
void t20_overlay_toggle_menu(void);
void t20_overlay_toggle_lang(void);
long t20_overlay_frames(void);
#ifdef __cplusplus
}
#endif
