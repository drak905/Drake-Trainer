/* Wonder Boy: The Dragon's Trap trainer - shared declarations */
#pragma once
#include <stdint.h>

#define WBDT_VERSION "1.0"

/* features that can be switched on/off */
enum {
    F_GOD = 0,       /* god mode */
    F_UNLIM,         /* unlimited gold and items */
    F_JUMP,          /* unlimited jump */
    F_SPEED,         /* hero move speed x2 */
    F_ONEHIT,        /* one-hit kill (menu only) */
    F_COUNT
};
/* one-shot actions */
enum { A_ADDGOLD = 0, A_REVEAL, A_STONES, A_COUNT };

struct Snapshot {
    int  ok;                 /* game memory found and verified */
    int  in_game;            /* hero exists (LIFE_MX > 0) */
    int  life, life_max;     /* raw LIFE (1/16 heart) and LIFE_MX */
    int  gold;
    int  form;               /* hero type byte (c24f) */
    int  hero_state;         /* hero state byte (c260) */
    int  toggles[F_COUNT];
    int  patches_ok;         /* ROM patches applied (bitmask) */
    int  slot_ok;            /* savegame object found */
    int  settings_ok;
    long ticks;
};

#ifdef __cplusplus
extern "C" {
#endif
void wbdt_log(const char *fmt, ...);
const char *wbdt_dir(void);          /* folder of winmm.dll (= exe64) */
void wbdt_game_start(void);          /* worker thread */
void wbdt_get_snapshot(struct Snapshot *s);
int  wbdt_feature_get(int id);
void wbdt_feature_set(int id, int on);
void wbdt_feature_toggle(int id);
void wbdt_action(int id);
void wbdt_set_add_amount(int amount);
int  wbdt_get_add_amount(void);
void wbdt_overlay_toast(const char *en, const char *vi);
void wbdt_overlay_start(void);
void wbdt_overlay_toggle_menu(void);
int  wbdt_overlay_menu_open(void);
void wbdt_overlay_set_menu_open(int open);
long wbdt_overlay_frames(void);
#ifdef __cplusplus
}
#endif
