/*
 *  Midnight Fight Express trainer - game logic (Unity 2020.3 IL2CPP, everything looked up by name).
 *
 *  Classes used (Assembly-CSharp, names from Il2CppDumper, every behaviour proven live, see trainer-report.md):
 *    GameController.instance -> MainPlayer (Players.Player) -> Stats -> Money / SkillPoints (Observable<int>)
 *    Gameplay.Player.PlayerStatus : CharacterStatus   Health, Energy (rage), Stamina, Immortal, Show* focus flags,
 *                                                     Damage x3, DecreaseStamina, FindAllFocusElements
 *    Gameplay.Player.PlayerMovement                   BlockHeightDeath (fall death)
 *    PlayerWeapons / ShootingWeapon                   DecreaseAmmo, Weapon.ResistanceLevel
 *    PlayerAnimations / UnityEngine.Time              speed x2
 *
 *  The per-frame tick is a MinHook detour of RewiredInputController.Update (a singleton that lives for the
 *  whole run, also in the menus), so every change happens on the game's main thread.
 *
 *  Never called from here (they change progress, achievements or leaderboards):
 *    MainMenuUIInGame.ResetAllSteamAchievements / CompleteThisLevel* / UnlockAll*
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <stdarg.h>

#include "mfe_trainer.h"
#include "MinHook.h"

/* ------------------------------------------------------------------ state */
static volatile LONG g_f[MFE_F_COUNT];
static volatile LONG g_q[MFE_A_COUNT];
static volatile LONG g_fx[MFE_F_COUNT];
static volatile LONG g_have, g_ticks, g_hooks_ok, g_inlevel;
static volatile LONG g_speed_mode = 0;            /* 0 = auto (first working), 1 boost, 2 animator, 3 time scale */
static volatile LONG g_speed_active;              /* the mode that is really applied now (snapshot) */
static volatile LONG g_speedlog;
static volatile LONG g_cnt[5];                    /* self-test counters: god, stamina, ammo, weapon pin, one-hit kill */
static LONG g_selftest_done;                      /* bit per feature: first-apply read-back already logged */

static CRITICAL_SECTION g_snap_cs;
static MfeSnapshot g_snap;

static Il2CppClass *c_gc, *c_object, *c_time, *c_component, *c_transform, *c_animator;
static Il2CppClass *c_pstatus, *c_cstatus, *c_pmove, *c_pweapons, *c_sweapon, *c_wbase, *c_weapon, *c_pchar, *c_panim;
static Il2CppMethodInfo *m_gc_instance, *m_find_objs, *m_get_timescale, *m_set_timescale, *m_get_transform, *m_get_position;
static Il2CppMethodInfo *m_set_immortal, *m_set_health, *m_set_energy, *m_set_stamina, *m_boost, *m_find_focus, *m_revert_focus,
                        *m_set_blockheight, *m_get_owner, *m_set_anim_speed, *m_get_anim_speed;

static float g_ts_applied;                        /* value we wrote to Time.timeScale (0 = none) */
static float g_anim_applied;                      /* animator speed we wrote (0 = none) */
static int   g_god_applied, g_safe_applied, g_show_applied;
static uint8_t g_show_orig[4];

/* ------------------------------------------------------------------ il2cpp helpers */
static Il2CppMethodInfo *M(Il2CppClass *c, const char *name, int argc) {
    return c ? il2cpp_class_get_method_from_name(c, name, argc) : NULL;
}

static volatile LONG g_exc_total;
static Il2CppObject *inv(Il2CppMethodInfo *m, void *obj, void **args) {
    if (!m) return NULL;
    Il2CppObject *exc = NULL;
    Il2CppObject *r = il2cpp_runtime_invoke(m, obj, args, &exc);
    if (exc) {
        InterlockedIncrement(&g_exc_total);
        static volatile LONG n;
        if (InterlockedIncrement(&n) <= 25) {
            char msg[300] = "";
            il2cpp_format_exception(exc, msg, sizeof msg);
            for (char *q = msg; *q; q++) if (*q == '\n' || *q == '\r') *q = ' ';
            mfe_log("invoke %s raised a managed exception: %s", il2cpp_method_get_name(m), msg);
        }
        return NULL;
    }
    return r;
}

static int   unbox_i(Il2CppObject *o, int def)   { return o ? *(int32_t *)il2cpp_object_unbox(o) : def; }
static int   unbox_b(Il2CppObject *o, int def)   { return o ? (*(uint8_t *)il2cpp_object_unbox(o) != 0) : def; }
static float unbox_f(Il2CppObject *o, float def) { return o ? *(float *)il2cpp_object_unbox(o) : def; }

/* field offset by name, cached (class + name pointer); 0 = not found */
static size_t foff(Il2CppClass *c, const char *name) {
    static struct { Il2CppClass *c; const char *n; size_t off; } cache[96];
    static int used;
    if (!c) return 0;
    for (int i = 0; i < used; i++) if (cache[i].c == c && cache[i].n == name) return cache[i].off;
    Il2CppFieldInfo *f = il2cpp_class_get_field_from_name(c, name);
    size_t off = f ? il2cpp_field_get_offset(f) : 0;
    if (!f) mfe_log("field %s not found in %s", name, il2cpp_class_get_name(c));
    if (used < 96) { cache[used].c = c; cache[used].n = name; cache[used].off = off; used++; }
    return off;
}
static Il2CppObject *rd_ptr(void *o, Il2CppClass *c, const char *name) {
    size_t off = foff(c, name); Il2CppObject *p = NULL;
    if (o && off) memcpy(&p, (char *)o + off, sizeof p);
    return p;
}
static int rd_int(void *o, Il2CppClass *c, const char *name, int def) {
    size_t off = foff(c, name); int v = def;
    if (o && off) memcpy(&v, (char *)o + off, sizeof v);
    return v;
}
static void wr_u8(void *o, Il2CppClass *c, const char *name, uint8_t v) {
    size_t off = foff(c, name);
    if (o && off) *((uint8_t *)o + off) = v;
}
static void wr_int(void *o, Il2CppClass *c, const char *name, int v) {
    size_t off = foff(c, name);
    if (o && off) memcpy((char *)o + off, &v, sizeof v);
}

static Il2CppClass *oclass(void *o) { return o ? il2cpp_object_get_class((Il2CppObject *)o) : NULL; }
static int is_a(void *o, Il2CppClass *base) {
    Il2CppClass *k = oclass(o);
    return k && base && (k == base || il2cpp_class_is_subclass_of(k, base, 0));
}

#define ARR(a, i) (((Il2CppObject **)((char *)(a) + 0x20))[i])

/* every live object of a class (UnityEngine.Object.FindObjectsOfType(Type)) */
static Il2CppArray *find_objects(Il2CppClass *c, uint32_t *n) {
    *n = 0;
    if (!c || !m_find_objs) return NULL;
    Il2CppObject *t = il2cpp_type_get_object(il2cpp_class_get_type(c));
    void *a[1] = { t };
    Il2CppObject *arr = inv(m_find_objs, NULL, a);
    if (!arr) return NULL;
    *n = il2cpp_array_length((Il2CppArray *)arr);
    return (Il2CppArray *)arr;
}
static Il2CppObject *find_first(Il2CppClass *c) {
    uint32_t n; Il2CppArray *arr = find_objects(c, &n);
    return (arr && n) ? ARR(arr, 0) : NULL;
}

static Il2CppObject *game_controller(void) {
    Il2CppObject *g = inv(m_gc_instance, NULL, NULL);
    return g ? g : find_first(c_gc);
}

/* Players.Stats of the main player (NULL until a profile is loaded) */
static Il2CppObject *main_stats(Il2CppObject *gc, Il2CppClass **kstats) {
    Il2CppObject *pl = rd_ptr(gc, c_gc, "MainPlayer");
    if (!pl) return NULL;
    Il2CppClass *kp = oclass(pl);
    Il2CppObject *st = rd_ptr(pl, kp, "Stats");
    if (kstats) *kstats = oclass(st);
    return st;
}

/* Observable<int> helpers: the object's own (inflated) class owns get_Value / set_Value */
static int obs_get(Il2CppObject *obs, int def) {
    if (!obs) return def;
    Il2CppMethodInfo *g = M(oclass(obs), "get_Value", 0);
    return unbox_i(inv(g, obs, NULL), def);
}
static int obs_set(Il2CppObject *obs, int v) {
    if (!obs) return 0;
    Il2CppMethodInfo *s = M(oclass(obs), "set_Value", 1);
    if (!s) return 0;
    void *a[1] = { &v };
    inv(s, obs, a);
    return 1;
}

static void call_bool(Il2CppMethodInfo *m, void *obj, int v) { uint8_t b = v ? 1 : 0; void *a[1] = { &b }; inv(m, obj, a); }
static void call_int(Il2CppMethodInfo *m, void *obj, int v)  { void *a[1] = { &v }; inv(m, obj, a); }
static void call_float(Il2CppMethodInfo *m, void *obj, float v) { void *a[1] = { &v }; inv(m, obj, a); }

/* ------------------------------------------------------------------ player objects (refreshed each pass, never stored) */
typedef struct { Il2CppObject *ps, *pm, *pw, *pa; } Player;

static void find_player(Player *p, int want_move, int want_weapons, int want_anim) {
    memset(p, 0, sizeof *p);
    p->ps = find_first(c_pstatus);
    if (!p->ps) return;
    if (want_move)    p->pm = find_first(c_pmove);
    if (want_weapons) p->pw = find_first(c_pweapons);
    if (want_anim)    p->pa = find_first(c_panim);
}

static int ps_health(Il2CppObject *ps)  { return rd_int(ps, c_cstatus, "<Health>k__BackingField", -1); }
static int ps_maxhp(Il2CppObject *ps)   { return rd_int(ps, c_cstatus, "MaxHealth", -1); }
static int ps_energy(Il2CppObject *ps)  { return rd_int(ps, c_cstatus, "<Energy>k__BackingField", -1); }
static int ps_stamina(Il2CppObject *ps) { return rd_int(ps, c_cstatus, "<Stamina>k__BackingField", -1); }

/* ------------------------------------------------------------------ actions */
#define ADD_MONEY 10000
#define ADD_SKILL 10
#define UMONEY_FLOOR 999999

static const char *const ACTION_EN[MFE_A_COUNT] = { "+10,000 money", "+10 skill points", "Full health, energy and stamina", "Diagnostics written to MFETrainer\\mfe_trainer.log" };
static const char *const ACTION_VI[MFE_A_COUNT] = { "+10.000 tiền", "+10 điểm kỹ năng", "Đầy máu, năng lượng và thể lực", "Đã ghi chẩn đoán vào MFETrainer\\mfe_trainer.log" };

static void act_money(int skill) {
    Il2CppObject *gc = game_controller();
    Il2CppClass *ks = NULL;
    Il2CppObject *st = main_stats(gc, &ks);
    if (!st) { mfe_log("action: no player profile yet (start or load a game first)"); mfe_overlay_toast("Start or load a game first", "Hãy bắt đầu hoặc tải game trước"); return; }
    Il2CppObject *obs = rd_ptr(st, ks, skill ? "SkillPoints" : "Money");
    int was = obs_get(obs, -1);
    if (was < 0) { mfe_log("action: could not read %s", skill ? "SkillPoints" : "Money"); return; }
    int add = skill ? ADD_SKILL : ADD_MONEY;
    long long nv = (long long)was + add; if (nv > 2000000000LL) nv = 2000000000LL;
    obs_set(obs, (int)nv);
    mfe_log("%s: %d -> %d", skill ? "skill points" : "money", was, obs_get(obs, -1));
}

static void act_heal(void) {
    Player p; find_player(&p, 0, 0, 0);
    if (!p.ps) { mfe_log("heal: no player character (not in a level)"); mfe_overlay_toast("Only works inside a level", "Chỉ dùng được trong màn chơi"); return; }
    int mh = ps_maxhp(p.ps), me = rd_int(p.ps, c_cstatus, "MaxEnergy", -1), ms = rd_int(p.ps, c_cstatus, "MaxStamina", -1);
    int h0 = ps_health(p.ps), e0 = ps_energy(p.ps), s0 = ps_stamina(p.ps);
    if (mh > 0) call_int(m_set_health, p.ps, mh);
    if (me > 0) call_int(m_set_energy, p.ps, me);
    if (ms > 0) call_int(m_set_stamina, p.ps, ms);
    mfe_log("heal: health %d->%d (max %d) energy %d->%d (max %d) stamina %d->%d (max %d)", h0, ps_health(p.ps), mh, e0, ps_energy(p.ps), me, s0, ps_stamina(p.ps), ms);
}

static void act_diag(void) {
    Il2CppObject *gc = game_controller();
    mfe_log("diag: ticks=%ld hooks=%ld gc=%p timescale=%.2f speed_mode=%ld active=%ld", g_ticks, g_hooks_ok, (void *)gc,
            unbox_f(inv(m_get_timescale, NULL, NULL), -1.0f), g_speed_mode, g_speed_active);
    if (gc) mfe_log("diag: IsSceneLoaded=%d InMainMenu=%d", rd_int(gc, c_gc, "IsSceneLoaded", -1) & 0xFF, unbox_b(inv(M(c_gc, "get_InMainMenu", 0), gc, NULL), -1));
    Il2CppClass *ks = NULL; Il2CppObject *st = main_stats(gc, &ks);
    if (st) mfe_log("diag: money=%d skillpoints=%d", obs_get(rd_ptr(st, ks, "Money"), -1), obs_get(rd_ptr(st, ks, "SkillPoints"), -1));
    else mfe_log("diag: no player profile");
    Player p; find_player(&p, 1, 1, 1);
    if (!p.ps) { mfe_log("diag: no PlayerStatus object (not in a level)"); return; }
    mfe_log("diag: health %d/%d energy %d/%d stamina %d/%d immortal=%d unhittable=%d  Show flags %d%d%d%d",
            ps_health(p.ps), ps_maxhp(p.ps), ps_energy(p.ps), rd_int(p.ps, c_cstatus, "MaxEnergy", -1), ps_stamina(p.ps), rd_int(p.ps, c_cstatus, "MaxStamina", -1),
            rd_int(p.ps, c_cstatus, "<Immortal>k__BackingField", 0) & 0xFF, (rd_int(p.ps, c_cstatus, "<UnHittable>k__BackingField", 0)) & 0xFF,
            rd_int(p.ps, c_pstatus, "ShowPickableItems", 0) & 0xFF, (rd_int(p.ps, c_pstatus, "ShowWeapons", 0) & 0xFF),
            rd_int(p.ps, c_pstatus, "ShowCharacters", 0) & 0xFF, (rd_int(p.ps, c_pstatus, "ShowVehicles", 0) & 0xFF));
    if (p.pm) mfe_log("diag: PlayerMovement BlockHeightDeath byte=%d", rd_int(p.pm, c_pmove, "<BlockHeightDeath>k__BackingField", 0) & 0xFF);
    mfe_log("diag: counters god_blocked=%ld stamina_blocked=%ld ammo_kept=%ld weapon_pinned=%ld ohk=%ld",
            g_cnt[0], g_cnt[1], g_cnt[2], g_cnt[3], g_cnt[4]);
    if (p.pw) {
        Il2CppObject *w = rd_ptr(p.pw, c_pweapons, "_currentWeapon");
        mfe_log("diag: PlayerWeapons current weapon=%p resistance=%d initial=%d", (void *)w, rd_int(w, c_weapon, "ResistanceLevel", -1), rd_int(w, c_weapon, "_initialResistanceLevel", -1));
    }
    if (p.pa) {
        Il2CppObject *an = rd_ptr(p.pa, c_panim, "Animator");
        mfe_log("diag: PlayerAnimations animator=%p speed=%.2f", (void *)an, unbox_f(inv(m_get_anim_speed, an, NULL), -1.0f));
    }
}

static void run_actions(void) {
    for (int i = 0; i < MFE_A_COUNT; i++) {
        if (InterlockedExchange(&g_q[i], 0) <= 0) continue;
        switch (i) {
        case MFE_A_MONEY: act_money(0); break;
        case MFE_A_SKILL: act_money(1); break;
        case MFE_A_HEAL:  act_heal(); break;
        case MFE_A_DIAG:  act_diag(); break;
        }
    }
}

/* ------------------------------------------------------------------ toggles (applied ~20 times a second) */
static void apply_time(int on) {
    float cur = unbox_f(inv(m_get_timescale, NULL, NULL), -1.0f);
    if (cur < 0.0f) return;
    if (on) {
        /* only speed up normal play (1.0); pause (0) and the game's own slow motion are left alone */
        if (fabsf(cur - 1.0f) < 0.01f) { call_float(m_set_timescale, NULL, 2.0f); g_ts_applied = 2.0f; }
    } else if (g_ts_applied != 0.0f) {
        if (fabsf(cur - g_ts_applied) < 0.01f) call_float(m_set_timescale, NULL, 1.0f);
        g_ts_applied = 0.0f;
    }
}

static void apply_anim(Il2CppObject *pa, int on) {
    Il2CppObject *an = pa ? rd_ptr(pa, c_panim, "Animator") : NULL;
    if (!an) return;
    float cur = unbox_f(inv(m_get_anim_speed, an, NULL), -1.0f);
    if (on) {
        if (cur > 0.0f && cur < 1.99f) { call_float(m_set_anim_speed, an, 2.0f); g_anim_applied = 2.0f; }
    } else if (g_anim_applied != 0.0f) {
        if (cur > 1.99f) call_float(m_set_anim_speed, an, 1.0f);
        g_anim_applied = 0.0f;
    }
}

/* self-test: the first time a feature is applied, log what the game reports back (once per run) */
#define SELFTEST(bit, ...) do { if (!(g_selftest_done & (1 << (bit)))) { g_selftest_done |= (1 << (bit)); mfe_log("selftest: " __VA_ARGS__); } } while (0)

static void apply_features(int n) {
    int want_speed = g_f[MFE_F_SPEED] || g_ts_applied != 0.0f || g_anim_applied != 0.0f;
    int need = g_f[MFE_F_GOD] || g_f[MFE_F_SAFE] || g_f[MFE_F_AMMO] || g_f[MFE_F_SHOW] || want_speed || g_god_applied || g_safe_applied || g_show_applied;
    Player p; memset(&p, 0, sizeof p);
    if (need || (n % 30) == 0) find_player(&p, g_f[MFE_F_SAFE] || g_safe_applied, g_f[MFE_F_AMMO], want_speed);
    InterlockedExchange(&g_inlevel, p.ps ? 1 : 0);

    /* god mode: the hooks skip the damage; Immortal + full health are the belt and braces */
    if (g_f[MFE_F_GOD] && p.ps) {
        call_bool(m_set_immortal, p.ps, 1); g_god_applied = 1;
        int h = ps_health(p.ps), mh = ps_maxhp(p.ps);
        if (h > 0 && mh > 0 && h < mh) call_int(m_set_health, p.ps, mh);
        SELFTEST(0, "god immortal=%d health=%d/%d", rd_int(p.ps, c_cstatus, "<Immortal>k__BackingField", -1) & 0xFF, ps_health(p.ps), mh);
    } else if (!g_f[MFE_F_GOD] && g_god_applied) {
        if (p.ps) call_bool(m_set_immortal, p.ps, 0);
        g_god_applied = 0;
    }

    /* no fall death + unlimited stamina */
    if (g_f[MFE_F_SAFE] && p.ps) {
        if (p.pm) { call_bool(m_set_blockheight, p.pm, 1); g_safe_applied = 1; }
        int ms = rd_int(p.ps, c_cstatus, "MaxStamina", -1), s = ps_stamina(p.ps);
        if (ms > 0 && s >= 0 && s < ms) call_int(m_set_stamina, p.ps, ms);
        if (p.pm) SELFTEST(1, "safe BlockHeightDeath=%d (want 1) stamina=%d/%d", rd_int(p.pm, c_pmove, "<BlockHeightDeath>k__BackingField", -1) & 0xFF, ps_stamina(p.ps), ms);
    } else if (!g_f[MFE_F_SAFE] && g_safe_applied) {
        if (p.pm) call_bool(m_set_blockheight, p.pm, 0);
        g_safe_applied = 0;
    }

    /* speed x2 */
    {
        int mode = (int)g_speed_mode;
        if (mode == 0) mode = 2;                                 /* default from the live test (trainer-report.md): the game's boost gave no gain, animator ~1.8x, time scale 2x */
        if (g_f[MFE_F_SPEED]) {
            if (mode == 1 && p.ps && (n % 12) == 0) { call_float(m_boost, p.ps, 1.0f); }
            if (mode == 2) apply_anim(p.pa, 1);
            if (mode == 3) apply_time(1);
            InterlockedExchange(&g_speed_active, mode);
            if (mode != 2 && g_anim_applied != 0.0f) apply_anim(p.pa, 0);
            if (mode != 3 && g_ts_applied != 0.0f) apply_time(0);
        } else {
            if (g_anim_applied != 0.0f) apply_anim(p.pa, 0);
            if (g_ts_applied != 0.0f) apply_time(0);
            InterlockedExchange(&g_speed_active, 0);
        }
    }

    /* focus highlights always on */
    if (g_f[MFE_F_SHOW] && p.ps) {
        static const char *const nm[4] = { "ShowPickableItems", "ShowWeapons", "ShowCharacters", "ShowVehicles" };
        if (!g_show_applied) {
            for (int i = 0; i < 4; i++) g_show_orig[i] = (uint8_t)(rd_int(p.ps, c_pstatus, nm[i], 0) & 0xFF);
            g_show_applied = 1;
        }
        for (int i = 0; i < 4; i++) wr_u8(p.ps, c_pstatus, nm[i], 1);
        {   /* FindAllFocusElements throws outside focus mode: try it, give up after 3 failures (the flags alone are enough in focus mode) */
            static int find_fails;
            if ((n % 30) == 0 && find_fails < 3) { LONG b = g_exc_total; inv(m_find_focus, p.ps, NULL); if (g_exc_total != b) find_fails++; }
        }
        SELFTEST(2, "show flags %d%d%d%d (want 1111)", rd_int(p.ps, c_pstatus, nm[0], -1) & 0xFF, rd_int(p.ps, c_pstatus, nm[1], -1) & 0xFF,
                 rd_int(p.ps, c_pstatus, nm[2], -1) & 0xFF, rd_int(p.ps, c_pstatus, nm[3], -1) & 0xFF);
    } else if (!g_f[MFE_F_SHOW] && g_show_applied) {
        if (p.ps) {
            static const char *const nm[4] = { "ShowPickableItems", "ShowWeapons", "ShowCharacters", "ShowVehicles" };
            for (int i = 0; i < 4; i++) wr_u8(p.ps, c_pstatus, nm[i], g_show_orig[i]);
            inv(m_revert_focus, p.ps, NULL);
        }
        g_show_applied = 0;
    }

    /* weapons do not break (also pinned in the PlayerWeapons.Hit hook) */
    if (g_f[MFE_F_AMMO] && p.pw) {
        Il2CppObject *w = rd_ptr(p.pw, c_pweapons, "_currentWeapon");
        if (w) {
            int ini = rd_int(w, c_weapon, "_initialResistanceLevel", 0);
            if (ini > 0) wr_int(w, c_weapon, "ResistanceLevel", ini);
            SELFTEST(3, "ammo weapon resistance=%d initial=%d", rd_int(w, c_weapon, "ResistanceLevel", -1), ini);
        }
    }

    /* unlimited money: keep the balance at the floor */
    if (g_f[MFE_F_UMONEY] && (n % 6) == 0) {
        Il2CppClass *ks = NULL; Il2CppObject *st = main_stats(game_controller(), &ks);
        Il2CppObject *obs = st ? rd_ptr(st, ks, "Money") : NULL;
        int v = obs_get(obs, -1);
        if (v >= 0 && v < UMONEY_FLOOR) { obs_set(obs, UMONEY_FLOOR); SELFTEST(4, "umoney %d -> %d", v, obs_get(obs, -1)); }
    }
}

/* ------------------------------------------------------------------ snapshot for the menu */
static void update_snapshot(void) {
    MfeSnapshot t; memset(&t, 0, sizeof t);
    t.money = t.skill_points = -1;
    Il2CppObject *gc = game_controller();
    Il2CppClass *ks = NULL; Il2CppObject *st = main_stats(gc, &ks);
    if (st) { t.money = obs_get(rd_ptr(st, ks, "Money"), -1); t.skill_points = obs_get(rd_ptr(st, ks, "SkillPoints"), -1); }
    Player p; find_player(&p, 0, 0, 0);
    if (p.ps) {
        t.in_level = 1; t.health = ps_health(p.ps); t.max_health = ps_maxhp(p.ps); t.energy = ps_energy(p.ps); t.stamina = ps_stamina(p.ps);
    }
    t.speed_mode = (int)g_speed_active;
    EnterCriticalSection(&g_snap_cs);
    g_snap.money = t.money; g_snap.skill_points = t.skill_points; g_snap.in_level = t.in_level;
    g_snap.health = t.health; g_snap.max_health = t.max_health; g_snap.energy = t.energy; g_snap.stamina = t.stamina;
    g_snap.speed_mode = t.speed_mode;
    LeaveCriticalSection(&g_snap_cs);
}

/* position / speed probe for the live tests: speedlog on -> one line per ~0.5 s */
static void speed_probe(int n) {
    if (!g_speedlog || (n % 30) != 0) return;
    Player p; find_player(&p, 0, 0, 1);
    if (!p.ps) return;
    Il2CppObject *tr = inv(m_get_transform, p.ps, NULL);
    Il2CppObject *pos = tr ? inv(m_get_position, tr, NULL) : NULL;
    if (!pos) return;
    float v[3]; memcpy(v, il2cpp_object_unbox(pos), sizeof v);
    static float last[3]; static LARGE_INTEGER lt, fq; static int have;
    LARGE_INTEGER now; QueryPerformanceCounter(&now); QueryPerformanceFrequency(&fq);
    if (have) {
        double dt = (double)(now.QuadPart - lt.QuadPart) / (double)fq.QuadPart;
        double dx = v[0] - last[0], dz = v[2] - last[2];
        mfe_log("speedprobe: pos (%.2f %.2f %.2f) dist %.2f in %.2fs = %.2f u/s  timescale %.2f anim %.2f mode %ld",
                v[0], v[1], v[2], sqrt(dx * dx + dz * dz), dt, sqrt(dx * dx + dz * dz) / dt, unbox_f(inv(m_get_timescale, NULL, NULL), -1.0f),
                unbox_f(inv(m_get_anim_speed, p.pa ? rd_ptr(p.pa, c_panim, "Animator") : NULL, NULL), -1.0f), g_speed_active);
    }
    memcpy(last, v, sizeof last); lt = now; have = 1;
}

/* dev only: "where" lists the 12 nearest other characters (live test aid). A teleport (Transform.set_position) 200 units
   to the next level chunk crashed the game on 2026-12-06, so there is no teleport command. */
static int obj_pos(Il2CppObject *comp, float v[3]) {
    Il2CppObject *tr = comp ? inv(m_get_transform, comp, NULL) : NULL;
    Il2CppObject *pos = tr ? inv(m_get_position, tr, NULL) : NULL;
    if (!pos) return 0;
    memcpy(v, il2cpp_object_unbox(pos), 12);
    return 1;
}
static void dev_where(void) {
    Player p; find_player(&p, 0, 0, 1);
    float me[3];
    if (!p.ps || !obj_pos(p.ps, me)) { mfe_log("where: no player"); return; }
    uint32_t n; Il2CppArray *arr = find_objects(c_cstatus, &n);
    typedef struct { float d, v[3]; Il2CppObject *o; } Near;
    Near best[12]; int nb = 0;
    for (uint32_t i = 0; arr && i < n; i++) {
        Il2CppObject *o = ARR(arr, i); float v[3];
        if (!o || o == p.ps || !obj_pos(o, v)) continue;
        float d = sqrtf((v[0]-me[0])*(v[0]-me[0]) + (v[1]-me[1])*(v[1]-me[1]) + (v[2]-me[2])*(v[2]-me[2]));
        if (d < 0.3f) continue;
        if (nb == 12 && d >= best[11].d) continue;
        int k = nb < 12 ? nb++ : 11;
        best[k].d = d; memcpy(best[k].v, v, 12); best[k].o = o;
        for (int j = k; j > 0 && best[j].d < best[j-1].d; j--) { Near t = best[j]; best[j] = best[j-1]; best[j-1] = t; }
    }
    mfe_log("where: player (%.2f %.2f %.2f), %u status objects", me[0], me[1], me[2], n);
    for (int i = 0; i < nb; i++) mfe_log("where: #%d dist %.1f at (%.2f %.2f %.2f)", i, best[i].d, best[i].v[0], best[i].v[1], best[i].v[2]);
}

/* ------------------------------------------------------------------ developer command file (MFETrainer\trainer_cmd.txt) */
static void poll_cmd_file(void) {
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\trainer_cmd.txt", mfe_dir());
    FILE *f = fopen(p, "r");
    if (!f) return;
    char line[160], cmds[16][160]; int nc = 0;
    while (fgets(line, sizeof line, f) && nc < 16) { line[strcspn(line, "\r\n")] = 0; if (line[0]) strcpy(cmds[nc++], line); }
    fclose(f);
    DeleteFileA(p);
    for (int i = 0; i < nc; i++) {
        const char *c = cmds[i];
        mfe_log("cmd file: %s", c);
        if (!strcmp(c, "money")) mfe_action(MFE_A_MONEY);
        else if (!strcmp(c, "skill")) mfe_action(MFE_A_SKILL);
        else if (!strcmp(c, "heal")) mfe_action(MFE_A_HEAL);
        else if (!strcmp(c, "diag")) mfe_action(MFE_A_DIAG);
        else if (!strcmp(c, "god")) mfe_feature_toggle(MFE_F_GOD);
        else if (!strcmp(c, "umoney")) mfe_feature_toggle(MFE_F_UMONEY);
        else if (!strcmp(c, "safe")) mfe_feature_toggle(MFE_F_SAFE);
        else if (!strcmp(c, "speed")) mfe_feature_toggle(MFE_F_SPEED);
        else if (!strcmp(c, "show")) mfe_feature_toggle(MFE_F_SHOW);
        else if (!strcmp(c, "ammo")) mfe_feature_toggle(MFE_F_AMMO);
        else if (!strcmp(c, "ohk")) mfe_feature_toggle(MFE_F_OHK);
        else if (!strcmp(c, "menu")) mfe_overlay_toggle_menu();
        else if (!strncmp(c, "speedmode ", 10)) { InterlockedExchange(&g_speed_mode, atoi(c + 10)); mfe_log("speed mode set to %ld", g_speed_mode); }
        else if (!strncmp(c, "speedlog ", 9)) { InterlockedExchange(&g_speedlog, atoi(c + 9)); }
        else if (!strcmp(c, "where")) dev_where();
        else if (!strncmp(c, "count ", 6)) {              /* count live objects of a class: count <Class> [Namespace] */
            char cn[64], ns[64] = "";
            if (sscanf(c + 6, "%63s %63s", cn, ns) >= 1) {
                Il2CppClass *k = mfe_find_class(ns, cn); uint32_t cnt = 0; find_objects(k, &cnt);
                mfe_log("count %s: class=%p objects=%u", cn, (void *)k, cnt);
            }
        }
    }
}

/* ------------------------------------------------------------------ hooks */
typedef void (*FnUpdate)(void *self, void *mi);
static FnUpdate o_update;
static void hk_update(void *self, void *mi) {
    o_update(self, mi);
    if (!self) return;
    InterlockedExchange(&g_have, 1);
    LONG n = InterlockedIncrement(&g_ticks);
    if ((n % 60) == 1) poll_cmd_file();
    run_actions();
    for (int i = 0; i < MFE_F_COUNT; i++) InterlockedExchange(&g_fx[i], 0);
    if ((n % 3) == 0) apply_features((int)n);
    if ((n % 30) == 7) update_snapshot();
    speed_probe((int)n);
}

typedef uint8_t (*FnDamage3)(void *self, int dmg, void *attacker, int type, void *mi);
typedef void    (*FnDamage2)(void *self, int dmg, int type, void *mi);
typedef void    (*FnStam)(void *self, int value, uint8_t damage, void *mi);
typedef void    (*FnVoid)(void *self, void *mi);
typedef void    (*FnHit)(void *self, void *point, void *target, void *mi);
static FnDamage3 o_dmg3, o_cdmg3;
static FnDamage2 o_dmg2, o_dmgnv;
static FnStam    o_stam;
static FnVoid    o_decammo;
static FnHit     o_pwhit;

static uint8_t hk_dmg3(void *self, int dmg, void *attacker, int type, void *mi) {
    if (g_f[MFE_F_GOD]) { InterlockedIncrement(&g_cnt[0]); return 0; }
    return o_dmg3(self, dmg, attacker, type, mi);
}
static void hk_dmg2(void *self, int dmg, int type, void *mi)   { if (g_f[MFE_F_GOD]) { InterlockedIncrement(&g_cnt[0]); return; } o_dmg2(self, dmg, type, mi); }
static void hk_dmgnv(void *self, int dmg, int type, void *mi)  { if (g_f[MFE_F_GOD]) { InterlockedIncrement(&g_cnt[0]); return; } o_dmgnv(self, dmg, type, mi); }
static void hk_stam(void *self, int value, uint8_t damage, void *mi) { if (g_f[MFE_F_SAFE]) { InterlockedIncrement(&g_cnt[1]); return; } o_stam(self, value, damage, mi); }

/* one-hit kill (off by default): a hit from the player on anything that is not the player */
static uint8_t hk_cdmg3(void *self, int dmg, void *attacker, int type, void *mi) {
    if (g_f[MFE_F_OHK] && attacker && is_a(attacker, c_pchar) && !is_a(self, c_pstatus)) { dmg = 99999; InterlockedIncrement(&g_cnt[4]); }
    return o_cdmg3(self, dmg, attacker, type, mi);
}

static void hk_decammo(void *self, void *mi) {
    if (g_f[MFE_F_AMMO]) {
        Il2CppObject *owner = inv(m_get_owner, self, NULL);
        if (owner && is_a(owner, c_pchar)) { InterlockedIncrement(&g_cnt[2]); return; }
    }
    o_decammo(self, mi);
}

/* the player's melee/throw hit: keep the held weapon's durability out of reach of the decrement */
static void hk_pwhit(void *self, void *point, void *target, void *mi) {
    Il2CppObject *w = NULL; int ini = 0;
    if (g_f[MFE_F_AMMO]) {
        w = rd_ptr(self, c_pweapons, "_currentWeapon");
        if (w) { InterlockedIncrement(&g_cnt[3]); ini = rd_int(w, c_weapon, "_initialResistanceLevel", 0); wr_int(w, c_weapon, "ResistanceLevel", ini + 1000); }
    }
    o_pwhit(self, point, target, mi);
    if (w && ini > 0) wr_int(w, c_weapon, "ResistanceLevel", ini);
}

static int hook_method(Il2CppMethodInfo *m, void *detour, void **orig, const char *what) {
    void *target = m ? *(void **)m : NULL;
    if (!target) { mfe_log("hook %s: method not found", what); return 0; }
    if (MH_CreateHook(target, detour, orig) != MH_OK || MH_EnableHook(target) != MH_OK) { mfe_log("hook %s: MinHook failed at %p", what, target); return 0; }
    mfe_log("hook %s at %p (GameAssembly+0x%llX)", what, target, (unsigned long long)((uintptr_t)target - (uintptr_t)GetModuleHandleW(L"GameAssembly.dll")));
    return 1;
}

/* ------------------------------------------------------------------ public API */
static const char *const FEATURE_EN[MFE_F_COUNT] = { "God mode", "Unlimited money", "No fall death + unlimited stamina", "Speed x2", "Show pickups / weapons / characters", "Unlimited ammo + weapons don't break", "One-hit kill" };
static const char *const FEATURE_VI[MFE_F_COUNT] = { "Bất tử", "Tiền vô hạn", "Không chết khi rơi + thể lực vô hạn", "Tốc độ x2", "Hiện vật phẩm / vũ khí / nhân vật", "Đạn vô hạn + vũ khí không hỏng", "Đánh một phát chết" };

int mfe_feature_get(int id) { return (id >= 0 && id < MFE_F_COUNT) ? (g_f[id] != 0) : 0; }

void mfe_feature_set(int id, int on) {
    if (id < 0 || id >= MFE_F_COUNT) return;
    on = on ? 1 : 0;
    if (InterlockedExchange(&g_f[id], on) == on) return;
    mfe_log("toggle %s -> %d", FEATURE_EN[id], on);
    char en[120], vi[120];
    snprintf(en, sizeof en, "%s: %s", FEATURE_EN[id], on ? "ON" : "OFF");
    snprintf(vi, sizeof vi, "%s: %s", FEATURE_VI[id], on ? "BẬT" : "TẮT");
    mfe_overlay_toast(en, vi);
    InterlockedExchange(&g_fx[id], 1);
}
void mfe_feature_toggle(int id) { mfe_feature_set(id, !mfe_feature_get(id)); }

void mfe_action(int id) {
    if (id < 0 || id >= MFE_A_COUNT) return;
    InterlockedIncrement(&g_q[id]);
    mfe_overlay_toast(ACTION_EN[id], ACTION_VI[id]);
}

void mfe_get_snapshot(MfeSnapshot *out) {
    EnterCriticalSection(&g_snap_cs);
    *out = g_snap;
    LeaveCriticalSection(&g_snap_cs);
    out->have_game = g_have ? 1 : 0;
    out->hooks_ok = g_hooks_ok;
    out->ticks = g_ticks;
    for (int i = 0; i < MFE_F_COUNT; i++) out->toggles[i] = (int)g_f[i];
}

/* ------------------------------------------------------------------ hotkeys (F-keys, only while the game window is in front) */
static int fg_is_game(void) {
    HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (!fg) return 0;
    GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}

static void on_hotkey(int idx) {
    switch (idx) {
    case 0:  mfe_feature_toggle(MFE_F_GOD); break;       /* F1  */
    case 1:  mfe_action(MFE_A_MONEY); break;             /* F2  */
    case 2:  mfe_feature_toggle(MFE_F_UMONEY); break;    /* F3  */
    case 3:  mfe_feature_toggle(MFE_F_SAFE); break;      /* F4  */
    case 4:  mfe_feature_toggle(MFE_F_SPEED); break;     /* F5  */
    case 5:  mfe_feature_toggle(MFE_F_SHOW); break;      /* F6  */
    case 6:  mfe_action(MFE_A_HEAL); break;              /* F7  */
    case 7:  mfe_feature_toggle(MFE_F_AMMO); break;      /* F8  */
    case 8:  mfe_overlay_toggle_menu(); break;           /* F9  */
    case 9:  mfe_overlay_toggle_language(); break;       /* F11 */
    case 10: mfe_action(MFE_A_DIAG); break;              /* F12 */
    case 11: mfe_overlay_toggle_menu(); break;           /* Insert */
    }
}

static DWORD WINAPI hotkey_thread(LPVOID p) {
    (void)p;
    static const int keys[12] = { VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, VK_F6, VK_F7, VK_F8, VK_F9, VK_F11, VK_F12, VK_INSERT };
    int prev[12]; memset(prev, 0, sizeof prev);
    for (;;) {
        int fg = fg_is_game() && !(GetAsyncKeyState(VK_MENU) & 0x8000);
        for (int i = 0; i < 12; i++) {
            int down = fg && (GetAsyncKeyState(keys[i]) & 0x8000) != 0;
            if (down && !prev[i]) on_hotkey(i);
            prev[i] = down;
        }
        Sleep(15);
    }
    return 0;
}

/* ------------------------------------------------------------------ start */
#define NEED(x, what) do { if (!(x)) { mfe_log("missing: %s", what); missing++; } } while (0)

void mfe_game_start(void) {
    InitializeCriticalSection(&g_snap_cs);
    int missing = 0;
    char ini[MAX_PATH]; snprintf(ini, sizeof ini, "%s\\mfe_trainer.ini", mfe_dir());
    InterlockedExchange(&g_speed_mode, GetPrivateProfileIntA("trainer", "speed_mode", 0, ini));

    c_gc = mfe_find_class("", "GameController");
    c_cstatus = mfe_find_class("", "CharacterStatus");
    c_pstatus = mfe_find_class("Gameplay.Player", "PlayerStatus");
    c_pmove = mfe_find_class("Gameplay.Player", "PlayerMovement");
    c_pweapons = mfe_find_class("", "PlayerWeapons");
    c_sweapon = mfe_find_class("", "ShootingWeapon");
    c_wbase = mfe_find_class("", "WeaponBase");
    c_weapon = mfe_find_class("", "Weapon");
    c_pchar = mfe_find_class("", "PlayerCharacter");
    c_panim = mfe_find_class("", "PlayerAnimations");
    c_object = mfe_find_class("UnityEngine", "Object");
    c_time = mfe_find_class("UnityEngine", "Time");
    c_component = mfe_find_class("UnityEngine", "Component");
    c_transform = mfe_find_class("UnityEngine", "Transform");
    c_animator = mfe_find_class("UnityEngine", "Animator");
    mfe_log("classes: gc=%p cstatus=%p pstatus=%p pmove=%p pweapons=%p sweapon=%p wbase=%p weapon=%p pchar=%p panim=%p",
            (void *)c_gc, (void *)c_cstatus, (void *)c_pstatus, (void *)c_pmove, (void *)c_pweapons, (void *)c_sweapon,
            (void *)c_wbase, (void *)c_weapon, (void *)c_pchar, (void *)c_panim);
    NEED(c_gc && c_cstatus && c_pstatus && c_pmove && c_pweapons && c_sweapon && c_wbase && c_weapon && c_pchar && c_panim, "game classes");
    NEED(c_object && c_time && c_component && c_transform && c_animator, "UnityEngine classes");

    m_gc_instance = M(c_gc, "get_instance", 0);
    m_find_objs = M(c_object, "FindObjectsOfType", 1);
    m_get_timescale = M(c_time, "get_timeScale", 0);
    m_set_timescale = M(c_time, "set_timeScale", 1);
    m_get_transform = M(c_component, "get_transform", 0);
    m_get_position = M(c_transform, "get_position", 0);
    m_set_anim_speed = M(c_animator, "set_speed", 1);
    m_get_anim_speed = M(c_animator, "get_speed", 0);
    m_set_immortal = M(c_cstatus, "set_Immortal", 1);
    m_set_health = M(c_cstatus, "SetHealth", 1);
    m_set_energy = M(c_cstatus, "set_Energy", 1);
    m_set_stamina = M(c_cstatus, "SetStamina", 1);
    m_boost = M(c_cstatus, "GiveAdditionalSpeedBoost", 1);
    m_find_focus = M(c_pstatus, "FindAllFocusElements", 0);
    m_revert_focus = M(c_pstatus, "RevertAllFocusElements", 0);
    m_set_blockheight = M(c_pmove, "set_BlockHeightDeath", 1);
    m_get_owner = M(c_wbase, "get_Owner", 0);
    mfe_log("methods: instance=%p find=%p timescale=%p/%p immortal=%p health=%p energy=%p stamina=%p boost=%p focus=%p/%p blockheight=%p owner=%p animspeed=%p/%p",
            (void *)m_gc_instance, (void *)m_find_objs, (void *)m_get_timescale, (void *)m_set_timescale, (void *)m_set_immortal, (void *)m_set_health,
            (void *)m_set_energy, (void *)m_set_stamina, (void *)m_boost, (void *)m_find_focus, (void *)m_revert_focus, (void *)m_set_blockheight,
            (void *)m_get_owner, (void *)m_set_anim_speed, (void *)m_get_anim_speed);
    NEED(m_find_objs && m_get_timescale && m_set_timescale && m_get_transform && m_get_position, "UnityEngine methods");
    NEED(m_set_immortal && m_set_health && m_set_energy && m_set_stamina && m_find_focus && m_revert_focus && m_set_blockheight && m_get_owner, "game methods");

    if (MH_Initialize() != MH_OK && MH_Initialize() != MH_ERROR_ALREADY_INITIALIZED) mfe_log("MH_Initialize failed");
    int ok = 0;
    if (missing == 0) {
        Il2CppClass *c_rew = mfe_find_class("", "RewiredInputController");
        ok += hook_method(M(c_rew, "Update", 0), (void *)hk_update, (void **)&o_update, "RewiredInputController.Update");
        ok += hook_method(M(c_pstatus, "Damage", 3), (void *)hk_dmg3, (void **)&o_dmg3, "PlayerStatus.Damage(int,ICharacter,type)");
        ok += hook_method(M(c_pstatus, "Damage", 2), (void *)hk_dmg2, (void **)&o_dmg2, "PlayerStatus.Damage(int,type)");
        ok += hook_method(M(c_pstatus, "DamageNoVisuals", 2), (void *)hk_dmgnv, (void **)&o_dmgnv, "PlayerStatus.DamageNoVisuals");
        ok += hook_method(M(c_pstatus, "DecreaseStamina", 2), (void *)hk_stam, (void **)&o_stam, "PlayerStatus.DecreaseStamina");
        ok += hook_method(M(c_sweapon, "DecreaseAmmo", 0), (void *)hk_decammo, (void **)&o_decammo, "ShootingWeapon.DecreaseAmmo");
        ok += hook_method(M(c_pweapons, "Hit", 2), (void *)hk_pwhit, (void **)&o_pwhit, "PlayerWeapons.Hit");
        ok += hook_method(M(c_cstatus, "Damage", 3), (void *)hk_cdmg3, (void **)&o_cdmg3, "CharacterStatus.Damage(int,ICharacter,type)");
    }
    InterlockedExchange(&g_hooks_ok, ok);
    mfe_log("hooks installed: %d of 8 (missing=%d)", ok, missing);
    mfe_overlay_start();
    CreateThread(NULL, 0, hotkey_thread, NULL, 0, NULL);
}
