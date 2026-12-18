/*
 *  Disco Elysium macOS Trainer - IL2CPP game hooks, state snapshot & self-test telemetry.
 *
 *  All IL2CPP operations execute on Unity's main thread (UpdateManager.Update / InputManager.Update).
 *  Features target real Disco Elysium classes verified in Assembly-CSharp.dll metadata v27:
 *    - F1: God Mode (CharacterManipulations + CharacterLuaFunctions + Modifiable Endurance/Volition guard)
 *    - F2: Add +100.00 Real (PlayerCharacter.get_Money / set_Money)
 *    - F3: Unlimited Money & Healing Items (PlayerCharacterHealingPools + Inventory stackables + floor Real)
 *    - F4: Add +5 Skill Points & +500 XP (PlayerCharacter.set_SkillPoints / set_XpAmount / HandleLevelUp)
 *    - F5: Character Move Speed x2 (FortressOccident.Character.get_Main -> characterNavigator)
 *    - F6: Always Pass Skill Checks (Sunshine.Metric.SunshineRoller.Roll / PassiveCheck / WhiteCheck)
 *    - F7: Show All Items & Interactables on Map (MouseOverHighlight.UpdateHighlights + Camera.WorldToScreenPoint ESP)
 *    - F8: Full Heal & Instant Finish Thoughts (HealAllEndurance/Volition + CharacterThoughts.FixThought)
 *    - Note: Disco Elysium has no jump mechanic; none is faked.
 */
#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "de_hook_mac.h"
#include "de_il2cpp.h"
#include "de_trainer.h"

/* Enum values verified in Disco Elysium metadata v27 */
#define SKILL_VOLITION  7
#define SKILL_ENDURANCE 15
#define CHECK_FORCED_NO      0
#define CHECK_FORCED_SUCCESS 1

typedef struct { float x, y, z; } DeVec3;

/* ------------------------------------------------------------------ state & sync */
static pthread_mutex_t g_snap_mtx = PTHREAD_MUTEX_INITIALIZER;
static DeSnapshot g_snap;

static int32_t g_toggles[DE_F_COUNT];
static int32_t g_actions[DE_A_COUNT];
static float   g_speed_mult = 2.0f;
static int32_t g_hooks_ok;
static int32_t g_hooks_total;
static long    g_ticks;
static long    g_dmg_blocked;
static long    g_checks_forced;
static long    g_charges_saved;

static int     g_selftest_mode;
static int     g_selftest_stage;
static int     g_whitecheck_tested;
static uint64_t g_start_ms;
static uint64_t g_last_stat_ms;
static uint64_t g_last_hl_ms;
static uint64_t g_last_cmd_ms;
static uint64_t g_last_selftest_ms;

/* Cached Unity objects (main-thread only) */
static Il2CppObject *g_player_char;
static uint32_t      g_player_char_h;
static Il2CppObject *g_char_sheet;
static uint32_t      g_char_sheet_h;
static void         *g_endurance_mod; /* volatile check for Modifiable.DamageValue */
static void         *g_volition_mod;

/* Speed baseline tracking per CharacterNavigator instance */
static void *g_speed_nav_ptr;
static float g_base_walk = 0.0f;
static float g_base_run  = 0.0f;
static float g_base_nav_speed = 0.0f;
static int   g_speed_applied = 0;

/* Track last MouseOverHighlight state */
static int   g_prev_show_items = 0;

/* ------------------------------------------------------------------ IL2CPP metadata handles */
static Il2CppClass *c_Object, *c_Camera, *c_Component, *c_Transform, *c_GameObject;
static Il2CppClass *c_UpdateManager, *c_InputManager;
static Il2CppClass *c_PlayerCharacter, *c_CharacterSheet, *c_Modifiable;
static Il2CppClass *c_HealingPools, *c_Inventory, *c_CharManip, *c_CharLua;
static Il2CppClass *c_Character, *c_Navigator, *c_NavAgent;
static Il2CppClass *c_Roller, *c_CheckResult, *c_MouseOverHighlight, *c_ContainerSource;
static Il2CppClass *c_CharacterThoughts, *c_ThoughtProject;

static Il2CppObject *t_PlayerCharacter, *t_CharacterSheet, *t_ContainerSource, *t_Highlight;

static Il2CppMethodInfo *m_FindObjectOfType, *m_FindObjectsOfType, *m_IsNativeObjectAlive, *m_ObjGetName;
static Il2CppMethodInfo *m_CompGetTransform, *m_CompGetGameObject, *m_TrGetPos, *m_GoGetActive;
static Il2CppMethodInfo *m_CamGetMain, *m_CamWorldToScreen, *m_CamGetW, *m_CamGetH;
static Il2CppMethodInfo *m_GetMoney, *m_SetMoney, *m_GetSP, *m_SetSP, *m_GetXP, *m_SetXP, *m_GetLevel, *m_HandleLevelUp;
static Il2CppMethodInfo *m_CurEndurance, *m_CurVolition, *m_HasEndDmg, *m_HasVolDmg, *m_HealAllEnd, *m_HealAllVol;
static Il2CppMethodInfo *m_GetChargesForSkill, *m_RestorePools;
static Il2CppMethodInfo *m_CharGetMain, *m_CharGetNav, *m_NavAgentSetSpeed, *m_NavAgentGetSpeed;
static Il2CppMethodInfo *m_UpdateHighlights, *m_ContGetCount, *m_ContGetPos;
static Il2CppMethodInfo *m_FixThought, *m_SheetRecalc;

static Il2CppFieldInfo *f_pc_healingPools;
static Il2CppFieldInfo *f_sheet_endurance, *f_sheet_volition, *f_sheet_thoughts;
static Il2CppFieldInfo *f_mod_damage, *f_mod_max, *f_mod_value;
static Il2CppFieldInfo *f_nav_walk, *f_nav_run, *f_nav_agent;
static Il2CppFieldInfo *f_cr_checkType, *f_cr_die1, *f_cr_die2, *f_cr_isSuccess, *f_cr_forced;
static Il2CppFieldInfo *f_hl_isContainer;
static Il2CppFieldInfo *f_ct_cookingEffects;

static size_t off_cr_checkType = (size_t)-1, off_cr_die1 = (size_t)-1, off_cr_die2 = (size_t)-1;
static size_t off_cr_isSuccess = (size_t)-1, off_cr_forced = (size_t)-1;
static size_t off_nav_walk = (size_t)-1, off_nav_run = (size_t)-1, off_nav_agent = (size_t)-1;
static size_t off_hl_isContainer = (size_t)-1;

/* ------------------------------------------------------------------ time & helpers */
static uint64_t now_ms(void) {
    return clock_gettime_nsec_np(CLOCK_UPTIME_RAW) / 1000000ULL;
}

static void str_from_il2cpp(Il2CppObject *s, char *out, int cap) {
    if (!out || cap <= 0) return;
    out[0] = '\0';
    if (!s) return;
    int32_t len = il2cpp_string_length(s);
    uint16_t *ch = il2cpp_string_chars(s);
    if (!ch || len <= 0) return;
    int o = 0;
    for (int32_t i = 0; i < len && o + 4 < cap; i++) {
        uint32_t cp = ch[i];
        if (cp < 0x80) {
            out[o++] = (char)cp;
        } else if (cp < 0x800) {
            out[o++] = (char)(0xC0 | (cp >> 6));
            out[o++] = (char)(0x80 | (cp & 0x3F));
        } else {
            out[o++] = (char)(0xE0 | (cp >> 12));
            out[o++] = (char)(0x80 | ((cp >> 6) & 0x3F));
            out[o++] = (char)(0x80 | (cp & 0x3F));
        }
    }
    out[o] = '\0';
}

static Il2CppMethodInfo *find_method_exact(Il2CppClass *c, const char *name, int argc, const char *p0_substr) {
    if (!c) return NULL;
    void *it = NULL;
    Il2CppMethodInfo *mi;
    while ((mi = il2cpp_class_get_methods(c, &it)) != NULL) {
        const char *mn = il2cpp_method_get_name(mi);
        if (!mn || strcmp(mn, name) != 0) continue;
        if (il2cpp_method_get_param_count(mi) != (uint32_t)argc) continue;
        if (p0_substr && argc > 0) {
            char *tn = il2cpp_type_get_name(il2cpp_method_get_param(mi, 0));
            int match = (tn && strstr(tn, p0_substr) != NULL);
            if (tn && il2cpp_free) il2cpp_free(tn);
            if (!match) continue;
        }
        return mi;
    }
    return il2cpp_class_get_method_from_name(c, name, argc);
}

static Il2CppObject *type_obj(Il2CppClass *c) {
    if (!c) return NULL;
    Il2CppObject *t = il2cpp_type_get_object(il2cpp_class_get_type(c));
    if (t) il2cpp_gchandle_new(t, 1);
    return t;
}

static int is_alive(Il2CppObject *o) {
    if (!o || !m_IsNativeObjectAlive) return 0;
    void *args[1] = { o };
    Il2CppObject *exc = NULL;
    Il2CppObject *r = il2cpp_runtime_invoke(m_IsNativeObjectAlive, NULL, args, &exc);
    if (!r || exc) return 0;
    return (*(uint8_t *)il2cpp_object_unbox(r)) != 0;
}

static Il2CppObject *invoke0(Il2CppMethodInfo *m, Il2CppObject *obj, int *ok_out) {
    if (ok_out) *ok_out = 0;
    if (!m) return NULL;
    Il2CppObject *exc = NULL;
    Il2CppObject *r = il2cpp_runtime_invoke(m, obj, NULL, &exc);
    if (exc) return NULL;
    if (ok_out) *ok_out = 1;
    return r;
}

static int invoke_int_ret(Il2CppMethodInfo *m, Il2CppObject *obj, int32_t *out) {
    int ok = 0;
    Il2CppObject *r = invoke0(m, obj, &ok);
    if (!ok || !r) return 0;
    if (out) *out = *(int32_t *)il2cpp_object_unbox(r);
    return 1;
}

static int invoke_double_ret(Il2CppMethodInfo *m, Il2CppObject *obj, double *out) {
    int ok = 0;
    Il2CppObject *r = invoke0(m, obj, &ok);
    if (!ok || !r) return 0;
    if (out) *out = *(double *)il2cpp_object_unbox(r);
    return 1;
}

static int invoke_bool_ret(Il2CppMethodInfo *m, Il2CppObject *obj, int *out) {
    int ok = 0;
    Il2CppObject *r = invoke0(m, obj, &ok);
    if (!ok || !r) return 0;
    if (out) *out = (*(uint8_t *)il2cpp_object_unbox(r)) != 0;
    return 1;
}

static Il2CppObject *find_one(Il2CppObject *tobj) {
    if (!m_FindObjectOfType || !tobj) return NULL;
    void *args[1] = { tobj };
    Il2CppObject *exc = NULL;
    Il2CppObject *r = il2cpp_runtime_invoke(m_FindObjectOfType, NULL, args, &exc);
    if (exc || !r) return NULL;
    return r;
}

static void refresh_singletons(void) {
    if (g_player_char && !is_alive(g_player_char)) {
        if (g_player_char_h) { il2cpp_gchandle_free(g_player_char_h); g_player_char_h = 0; }
        g_player_char = NULL;
    }
    if (!g_player_char && t_PlayerCharacter) {
        Il2CppObject *pc = find_one(t_PlayerCharacter);
        if (pc && is_alive(pc)) {
            g_player_char = pc;
            g_player_char_h = il2cpp_gchandle_new(pc, 1);
            de_log("resolved live PlayerCharacter @ %p", (void *)pc);
        }
    }

    if (g_char_sheet && !is_alive(g_char_sheet)) {
        if (g_char_sheet_h) { il2cpp_gchandle_free(g_char_sheet_h); g_char_sheet_h = 0; }
        g_char_sheet = NULL;
        g_endurance_mod = NULL;
        g_volition_mod = NULL;
    }
    if (!g_char_sheet && t_CharacterSheet) {
        Il2CppObject *cs = find_one(t_CharacterSheet);
        if (cs && is_alive(cs)) {
            g_char_sheet = cs;
            g_char_sheet_h = il2cpp_gchandle_new(cs, 1);
            if (f_sheet_endurance) il2cpp_field_get_value(cs, f_sheet_endurance, &g_endurance_mod);
            if (f_sheet_volition)  il2cpp_field_get_value(cs, f_sheet_volition, &g_volition_mod);
            de_log("resolved live CharacterSheet @ %p (end=%p vol=%p)",
                   (void *)cs, g_endurance_mod, g_volition_mod);
        }
    }
}

/* ------------------------------------------------------------------ native detours */
static void (*o_UpdateManager_Update)(void *self, const void *mi);
static void (*o_InputManager_Update)(void *self, const void *mi);

static void (*o_CM_DamageEndurance)(int32_t amount, void *newspaper, const void *mi);
static void (*o_CM_DamageEndurance_f)(float amount, void *newspaper, const void *mi);
static void (*o_CM_DamageVolition)(int32_t amount, const void *mi);
static void (*o_CM_DamageVolition_f)(float amount, const void *mi);
static void (*o_Lua_DamageEndurance)(double amount, const void *mi);
static void (*o_Lua_DamageEndNews)(double amount, void *newspaper, const void *mi);
static void (*o_Lua_DamageVolition)(double amount, const void *mi);
static void (*o_Mod_DamageValue)(void *self, int32_t amount, const void *mi);
static void (*o_Mod_DamageValue_f)(void *self, float amount, const void *mi);
static void (*o_UseHealingCharge)(void *self, int32_t skillType, const void *mi);
static uint8_t (*o_OnLoseStackable)(void *item, const void *mi);
static uint8_t (*o_OnLoseSpecial)(void *item, const void *mi);
static void *(*o_Roll)(void *result, const void *mi);

static void hk_CM_DamageEndurance(int32_t amount, void *newspaper, const void *mi) {
    if (__atomic_load_n(&g_toggles[DE_F_GOD], __ATOMIC_ACQUIRE)) {
        __atomic_add_fetch(&g_dmg_blocked, 1, __ATOMIC_RELAXED);
        return;
    }
    if (o_CM_DamageEndurance) o_CM_DamageEndurance(amount, newspaper, mi);
}

static void hk_CM_DamageEndurance_f(float amount, void *newspaper, const void *mi) {
    if (__atomic_load_n(&g_toggles[DE_F_GOD], __ATOMIC_ACQUIRE)) {
        __atomic_add_fetch(&g_dmg_blocked, 1, __ATOMIC_RELAXED);
        return;
    }
    if (o_CM_DamageEndurance_f) o_CM_DamageEndurance_f(amount, newspaper, mi);
}

static void hk_CM_DamageVolition(int32_t amount, const void *mi) {
    if (__atomic_load_n(&g_toggles[DE_F_GOD], __ATOMIC_ACQUIRE)) {
        __atomic_add_fetch(&g_dmg_blocked, 1, __ATOMIC_RELAXED);
        return;
    }
    if (o_CM_DamageVolition) o_CM_DamageVolition(amount, mi);
}

static void hk_CM_DamageVolition_f(float amount, const void *mi) {
    if (__atomic_load_n(&g_toggles[DE_F_GOD], __ATOMIC_ACQUIRE)) {
        __atomic_add_fetch(&g_dmg_blocked, 1, __ATOMIC_RELAXED);
        return;
    }
    if (o_CM_DamageVolition_f) o_CM_DamageVolition_f(amount, mi);
}

static void hk_Lua_DamageEndurance(double amount, const void *mi) {
    if (__atomic_load_n(&g_toggles[DE_F_GOD], __ATOMIC_ACQUIRE)) {
        __atomic_add_fetch(&g_dmg_blocked, 1, __ATOMIC_RELAXED);
        return;
    }
    if (o_Lua_DamageEndurance) o_Lua_DamageEndurance(amount, mi);
}

static void hk_Lua_DamageEndNews(double amount, void *newspaper, const void *mi) {
    if (__atomic_load_n(&g_toggles[DE_F_GOD], __ATOMIC_ACQUIRE)) {
        __atomic_add_fetch(&g_dmg_blocked, 1, __ATOMIC_RELAXED);
        return;
    }
    if (o_Lua_DamageEndNews) o_Lua_DamageEndNews(amount, newspaper, mi);
}

static void hk_Lua_DamageVolition(double amount, const void *mi) {
    if (__atomic_load_n(&g_toggles[DE_F_GOD], __ATOMIC_ACQUIRE)) {
        __atomic_add_fetch(&g_dmg_blocked, 1, __ATOMIC_RELAXED);
        return;
    }
    if (o_Lua_DamageVolition) o_Lua_DamageVolition(amount, mi);
}

static void hk_Mod_DamageValue(void *self, int32_t amount, const void *mi) {
    if (__atomic_load_n(&g_toggles[DE_F_GOD], __ATOMIC_ACQUIRE) && self &&
        (self == g_endurance_mod || self == g_volition_mod)) {
        __atomic_add_fetch(&g_dmg_blocked, 1, __ATOMIC_RELAXED);
        return;
    }
    if (o_Mod_DamageValue) o_Mod_DamageValue(self, amount, mi);
}

static void hk_Mod_DamageValue_f(void *self, float amount, const void *mi) {
    if (__atomic_load_n(&g_toggles[DE_F_GOD], __ATOMIC_ACQUIRE) && self &&
        (self == g_endurance_mod || self == g_volition_mod)) {
        __atomic_add_fetch(&g_dmg_blocked, 1, __ATOMIC_RELAXED);
        return;
    }
    if (o_Mod_DamageValue_f) o_Mod_DamageValue_f(self, amount, mi);
}

static void hk_UseHealingCharge(void *self, int32_t skillType, const void *mi) {
    int32_t pre_end = 0, pre_vol = 0;
    int unlim = __atomic_load_n(&g_toggles[DE_F_UNLIM_MONEY_ITEMS], __ATOMIC_ACQUIRE);
    if (unlim && self && m_GetChargesForSkill) {
        void *a1[1] = { &(int32_t){ SKILL_ENDURANCE } };
        void *a2[1] = { &(int32_t){ SKILL_VOLITION } };
        Il2CppObject *exc = NULL;
        Il2CppObject *r1 = il2cpp_runtime_invoke(m_GetChargesForSkill, self, a1, &exc);
        if (r1 && !exc) pre_end = *(int32_t *)il2cpp_object_unbox(r1);
        exc = NULL;
        Il2CppObject *r2 = il2cpp_runtime_invoke(m_GetChargesForSkill, self, a2, &exc);
        if (r2 && !exc) pre_vol = *(int32_t *)il2cpp_object_unbox(r2);
    }
    if (o_UseHealingCharge) o_UseHealingCharge(self, skillType, mi);
    if (unlim && self && m_RestorePools) {
        if (pre_end < 9) pre_end = 9;
        if (pre_vol < 9) pre_vol = 9;
        void *args[2] = { &pre_end, &pre_vol };
        Il2CppObject *exc = NULL;
        il2cpp_runtime_invoke(m_RestorePools, self, args, &exc);
        __atomic_add_fetch(&g_charges_saved, 1, __ATOMIC_RELAXED);
    }
}

static uint8_t hk_OnLoseStackable(void *item, const void *mi) {
    if (__atomic_load_n(&g_toggles[DE_F_UNLIM_MONEY_ITEMS], __ATOMIC_ACQUIRE)) {
        __atomic_add_fetch(&g_charges_saved, 1, __ATOMIC_RELAXED);
        return 1;
    }
    return o_OnLoseStackable ? o_OnLoseStackable(item, mi) : 0;
}

static uint8_t hk_OnLoseSpecial(void *item, const void *mi) {
    if (__atomic_load_n(&g_toggles[DE_F_UNLIM_MONEY_ITEMS], __ATOMIC_ACQUIRE)) {
        __atomic_add_fetch(&g_charges_saved, 1, __ATOMIC_RELAXED);
        return 1;
    }
    return o_OnLoseSpecial ? o_OnLoseSpecial(item, mi) : 0;
}

static void *hk_Roll(void *result, const void *mi) {
    int pass = __atomic_load_n(&g_toggles[DE_F_ALWAYS_PASS], __ATOMIC_ACQUIRE);
    if (pass && result && off_cr_forced != (size_t)-1) {
        *(int32_t *)((char *)result + off_cr_forced) = CHECK_FORCED_SUCCESS;
    }
    void *ret = o_Roll ? o_Roll(result, mi) : NULL;
    if (pass && result) {
        if (off_cr_isSuccess != (size_t)-1) *(uint8_t *)((char *)result + off_cr_isSuccess) = 1;
        if (off_cr_die1 != (size_t)-1)      *(int32_t *)((char *)result + off_cr_die1) = 6;
        if (off_cr_die2 != (size_t)-1)      *(int32_t *)((char *)result + off_cr_die2) = 6;
        __atomic_add_fetch(&g_checks_forced, 1, __ATOMIC_RELAXED);
    }
    return ret;
}

/* ------------------------------------------------------------------ one-shot actions & tick */
static void do_add_money(int32_t delta_cents) {
    if (!g_player_char || !m_GetMoney || !m_SetMoney) {
        de_overlay_toast("Load a save first to add Real", "Hãy vào màn chơi để thêm Réal");
        return;
    }
    int32_t cur = 0;
    if (!invoke_int_ret(m_GetMoney, g_player_char, &cur)) return;
    int32_t next = cur + delta_cents;
    if (next < 0) next = 9999999;
    void *args[1] = { &next };
    Il2CppObject *exc = NULL;
    il2cpp_runtime_invoke(m_SetMoney, g_player_char, args, &exc);
    de_log("F2 add money: %d -> %d cents", cur, next);
    de_overlay_toast("+100.00 Real added", "Đã thêm +100.00 Réal");
}

static void do_add_sp_xp(void) {
    if (!g_player_char || !m_GetSP || !m_SetSP) {
        de_overlay_toast("Load a save first for Skill Points", "Hãy vào màn chơi để thêm Điểm kỹ năng");
        return;
    }
    int32_t sp = 0, xp = 0;
    if (invoke_int_ret(m_GetSP, g_player_char, &sp)) {
        int32_t next_sp = sp + 5;
        void *args[1] = { &next_sp };
        Il2CppObject *exc = NULL;
        il2cpp_runtime_invoke(m_SetSP, g_player_char, args, &exc);
    }
    if (m_GetXP && m_SetXP && invoke_int_ret(m_GetXP, g_player_char, &xp)) {
        int32_t next_xp = xp + 500;
        void *args[1] = { &next_xp };
        Il2CppObject *exc = NULL;
        il2cpp_runtime_invoke(m_SetXP, g_player_char, args, &exc);
    }
    if (m_HandleLevelUp) invoke0(m_HandleLevelUp, g_player_char, NULL);
    de_log("F4 add +5 SP & +500 XP (was SP=%d XP=%d)", sp, xp);
    de_overlay_toast("+5 Skill Points & +500 XP", "Đã thêm +5 Điểm kỹ năng & +500 XP");
}

static void do_heal_and_finish_thoughts(void) {
    int healed = 0, fixed = 0;
    if (m_HealAllEnd) { invoke0(m_HealAllEnd, NULL, NULL); healed++; }
    if (m_HealAllVol) { invoke0(m_HealAllVol, NULL, NULL); healed++; }

    if (g_char_sheet && f_sheet_thoughts && f_ct_cookingEffects && m_FixThought) {
        Il2CppObject *thoughts = NULL;
        il2cpp_field_get_value(g_char_sheet, f_sheet_thoughts, &thoughts);
        if (thoughts) {
            Il2CppObject *list = NULL;
            il2cpp_field_get_value(thoughts, f_ct_cookingEffects, &list);
            if (list) {
                Il2CppClass *lc = il2cpp_object_get_class(list);
                Il2CppFieldInfo *f_items = lc ? il2cpp_class_get_field_from_name(lc, "_items") : NULL;
                Il2CppFieldInfo *f_size  = lc ? il2cpp_class_get_field_from_name(lc, "_size") : NULL;
                if (f_items && f_size) {
                    Il2CppArray *arr = NULL;
                    int32_t sz = 0;
                    il2cpp_field_get_value(list, f_items, &arr);
                    il2cpp_field_get_value(list, f_size, &sz);
                    if (arr && sz > 0) {
                        uint32_t alen = il2cpp_array_length(arr);
                        if ((uint32_t)sz > alen) sz = (int32_t)alen;
                        if (sz > 32) sz = 32;
                        void *projects[32];
                        void **elems = (void **)((char *)arr + DE_ARRAY_DATA_OFFSET);
                        for (int32_t i = 0; i < sz; i++) projects[i] = elems[i];
                        for (int32_t i = 0; i < sz; i++) {
                            if (!projects[i]) continue;
                            void *args[1] = { projects[i] };
                            Il2CppObject *exc = NULL;
                            il2cpp_runtime_invoke(m_FixThought, thoughts, args, &exc);
                            if (!exc) fixed++;
                        }
                    }
                }
            }
        }
    }
    if (g_char_sheet && m_SheetRecalc) invoke0(m_SheetRecalc, g_char_sheet, NULL);
    de_log("F8 heal (%d) + finished cooking thoughts (%d)", healed, fixed);
    if (fixed > 0)
        de_overlay_toast("Healed & finished researching thoughts", "Đã hồi đầy & hoàn tất suy nghĩ");
    else
        de_overlay_toast("Health & Morale fully restored", "Đã hồi đầy Sinh lực & Tinh thần");
}

static void apply_move_speed(int enabled, float mult, float *walk_out, float *run_out) {
    *walk_out = 0.0f;
    *run_out = 0.0f;
    if (!m_CharGetMain || !m_CharGetNav) return;
    int ok = 0;
    Il2CppObject *ch = invoke0(m_CharGetMain, NULL, &ok);
    if (!ok || !ch || !is_alive(ch)) return;
    Il2CppObject *nav = invoke0(m_CharGetNav, ch, &ok);
    if (!ok || !nav || !is_alive(nav)) return;
    if (off_nav_walk == (size_t)-1 || off_nav_run == (size_t)-1) return;

    float cur_w = *(float *)((char *)nav + off_nav_walk);
    float cur_r = *(float *)((char *)nav + off_nav_run);
    void *agent = (off_nav_agent != (size_t)-1) ? *(void **)((char *)nav + off_nav_agent) : NULL;

    if ((void *)nav != g_speed_nav_ptr) {
        g_speed_nav_ptr = (void *)nav;
        g_base_walk = cur_w;
        g_base_run  = cur_r;
        g_base_nav_speed = 0.0f;
        if (agent && m_NavAgentGetSpeed) {
            Il2CppObject *exc = NULL;
            Il2CppObject *sr = il2cpp_runtime_invoke(m_NavAgentGetSpeed, agent, NULL, &exc);
            if (sr && !exc) g_base_nav_speed = *(float *)il2cpp_object_unbox(sr);
        }
        g_speed_applied = 0;
    }

    if (enabled) {
        if (mult < 1.0f) mult = 1.0f;
        if (mult > 4.0f) mult = 4.0f;
        float tw = g_base_walk * mult;
        float tr = g_base_run  * mult;
        *(float *)((char *)nav + off_nav_walk) = tw;
        *(float *)((char *)nav + off_nav_run)  = tr;
        if (agent && m_NavAgentSetSpeed && g_base_nav_speed > 0.1f) {
            float ts = g_base_nav_speed * mult;
            void *args[1] = { &ts };
            Il2CppObject *exc = NULL;
            il2cpp_runtime_invoke(m_NavAgentSetSpeed, agent, args, &exc);
        }
        g_speed_applied = 1;
        *walk_out = tw;
        *run_out  = tr;
    } else {
        if (g_speed_applied) {
            *(float *)((char *)nav + off_nav_walk) = g_base_walk;
            *(float *)((char *)nav + off_nav_run)  = g_base_run;
            if (agent && m_NavAgentSetSpeed && g_base_nav_speed > 0.1f) {
                float ts = g_base_nav_speed;
                void *args[1] = { &ts };
                Il2CppObject *exc = NULL;
                il2cpp_runtime_invoke(m_NavAgentSetSpeed, agent, args, &exc);
            }
            g_speed_applied = 0;
        }
        *walk_out = *(float *)((char *)nav + off_nav_walk);
        *run_out  = *(float *)((char *)nav + off_nav_run);
    }
}

static int world_to_screen(Il2CppObject *cam, DeVec3 wp, DeVec3 *sp_out) {
    if (!cam || !m_CamWorldToScreen) return 0;
    void *args[1] = { &wp };
    Il2CppObject *exc = NULL;
    Il2CppObject *r = il2cpp_runtime_invoke(m_CamWorldToScreen, cam, args, &exc);
    if (!r || exc) return 0;
    *sp_out = *(DeVec3 *)il2cpp_object_unbox(r);
    return sp_out->z > 0.05f;
}

static void collect_world_markers(DeSnapshot *snap, uint64_t now) {
    snap->n_markers = 0;
    memset(snap->marker_counts, 0, sizeof snap->marker_counts);
    snap->cam_w = 0.0f;
    snap->cam_h = 0.0f;

    int show = g_toggles[DE_F_SHOW_ITEMS];
    if (show && m_UpdateHighlights && (now - g_last_hl_ms >= 350 || !g_prev_show_items)) {
        g_last_hl_ms = now;
        uint8_t on = 1;
        void *args[1] = { &on };
        Il2CppObject *exc = NULL;
        il2cpp_runtime_invoke(m_UpdateHighlights, NULL, args, &exc);
    } else if (!show && g_prev_show_items && m_UpdateHighlights) {
        uint8_t off = 0;
        void *args[1] = { &off };
        Il2CppObject *exc = NULL;
        il2cpp_runtime_invoke(m_UpdateHighlights, NULL, args, &exc);
    }
    g_prev_show_items = show;

    if (!show || !g_player_char || !m_CamGetMain || !m_CamGetW || !m_CamGetH) return;

    Il2CppObject *cam = invoke0(m_CamGetMain, NULL, NULL);
    if (!cam || !is_alive(cam)) return;
    int32_t cw = 0, ch = 0;
    if (!invoke_int_ret(m_CamGetW, cam, &cw) || !invoke_int_ret(m_CamGetH, cam, &ch)) return;
    if (cw < 64 || ch < 64) return;
    snap->cam_w = (float)cw;
    snap->cam_h = (float)ch;

    /* 1. Containers (lootable containers with items) */
    if (m_FindObjectsOfType && t_ContainerSource && m_ContGetPos) {
        void *args[1] = { t_ContainerSource };
        Il2CppObject *exc = NULL;
        Il2CppObject *arr = il2cpp_runtime_invoke(m_FindObjectsOfType, NULL, args, &exc);
        if (arr && !exc) {
            uint32_t n = *(uint32_t *)((char *)arr + DE_ARRAY_LEN_OFFSET);
            void **items = (void **)((char *)arr + DE_ARRAY_DATA_OFFSET);
            for (uint32_t i = 0; i < n; i++) {
                Il2CppObject *cs = (Il2CppObject *)items[i];
                if (!cs || !is_alive(cs)) continue;
                int32_t cnt = 1;
                if (m_ContGetCount) invoke_int_ret(m_ContGetCount, cs, &cnt);
                if (cnt <= 0) continue;
                Il2CppObject *pr = invoke0(m_ContGetPos, cs, NULL);
                if (!pr) continue;
                DeVec3 wp = *(DeVec3 *)il2cpp_object_unbox(pr);
                DeVec3 sp;
                if (!world_to_screen(cam, wp, &sp)) continue;
                snap->marker_counts[DE_K_CONTAINER]++;
                if (snap->n_markers < DE_MAX_MARKERS) {
                    DeMarker *m = &snap->markers[snap->n_markers++];
                    m->x = sp.x;
                    m->y = sp.y;
                    m->kind = DE_K_CONTAINER;
                    char name[40] = "Container";
                    if (m_ObjGetName) {
                        Il2CppObject *ns = invoke0(m_ObjGetName, cs, NULL);
                        str_from_il2cpp(ns, name, sizeof name);
                    }
                    snprintf(m->label, sizeof m->label, "%s (%d)", name, cnt);
                }
            }
        }
    }

    /* 2. Active MouseOverHighlight objects (non-container interactables, NPCs, items, orbs) */
    if (m_FindObjectsOfType && t_Highlight && m_CompGetTransform && m_TrGetPos) {
        void *args[1] = { t_Highlight };
        Il2CppObject *exc = NULL;
        Il2CppObject *arr = il2cpp_runtime_invoke(m_FindObjectsOfType, NULL, args, &exc);
        if (arr && !exc) {
            uint32_t n = *(uint32_t *)((char *)arr + DE_ARRAY_LEN_OFFSET);
            void **items = (void **)((char *)arr + DE_ARRAY_DATA_OFFSET);
            for (uint32_t i = 0; i < n; i++) {
                Il2CppObject *hl = (Il2CppObject *)items[i];
                if (!hl || !is_alive(hl)) continue;
                if (off_hl_isContainer != (size_t)-1 && *(uint8_t *)((char *)hl + off_hl_isContainer))
                    continue;
                if (m_CompGetGameObject && m_GoGetActive) {
                    Il2CppObject *go = invoke0(m_CompGetGameObject, hl, NULL);
                    int act = 1;
                    if (go && invoke_bool_ret(m_GoGetActive, go, &act) && !act) continue;
                }
                Il2CppObject *tr = invoke0(m_CompGetTransform, hl, NULL);
                Il2CppObject *pr = tr ? invoke0(m_TrGetPos, tr, NULL) : NULL;
                if (!pr) continue;
                DeVec3 wp = *(DeVec3 *)il2cpp_object_unbox(pr);
                DeVec3 sp;
                if (!world_to_screen(cam, wp, &sp)) continue;
                int is_orb = 0;
                char name[48] = "Item";
                if (m_ObjGetName) {
                    Il2CppObject *ns = invoke0(m_ObjGetName, hl, NULL);
                    str_from_il2cpp(ns, name, sizeof name);
                    if (strstr(name, "Orb") || strstr(name, "orb") || strstr(name, "Thought")) is_orb = 1;
                }
                int kind = is_orb ? DE_K_ORB : DE_K_INTERACTABLE;
                snap->marker_counts[kind]++;
                if (snap->n_markers < DE_MAX_MARKERS &&
                    sp.x >= -100.0f && sp.y >= -100.0f && sp.x <= snap->cam_w + 100.0f && sp.y <= snap->cam_h + 100.0f) {
                    DeMarker *m = &snap->markers[snap->n_markers++];
                    m->x = sp.x;
                    m->y = sp.y;
                    m->kind = kind;
                    snprintf(m->label, sizeof m->label, "%s", name);
                }
            }
        }
    }
}

/* ------------------------------------------------------------------ self-test & diagnostics */
static void write_selftest_report(const DeSnapshot *s, const char *reason) {
    char p[1024];
    snprintf(p, sizeof p, "%s/disco_trainer_selftest.json", de_dir());
    FILE *f = fopen(p, "w");
    if (!f) return;
    fprintf(f,
        "{\n"
        "  \"version\": \"%s\",\n"
        "  \"reason\": \"%s\",\n"
        "  \"have_game\": %d,\n"
        "  \"in_world\": %d,\n"
        "  \"hooks_ok\": %d,\n"
        "  \"hooks_total\": %d,\n"
        "  \"ticks\": %ld,\n"
        "  \"overlay_frames\": %ld,\n"
        "  \"menu_open\": %d,\n"
        "  \"lang_vi\": %d,\n"
        "  \"font_vi_ok\": %d,\n"
        "  \"toggles\": { \"god\": %d, \"unlim\": %d, \"speed2x\": %d, \"always_pass\": %d, \"show_items\": %d },\n"
        "  \"speed_mult\": %.2f,\n"
        "  \"stats\": { \"health\": %.1f, \"morale\": %.1f, \"real_cents\": %d, \"skill_points\": %d, \"xp\": %d, \"level\": %d, \"end_charges\": %d, \"vol_charges\": %d, \"walk_speed\": %.2f, \"run_speed\": %.2f },\n"
        "  \"counters\": { \"dmg_blocked\": %ld, \"checks_forced\": %ld, \"charges_saved\": %ld, \"markers\": %d }\n"
        "}\n",
        DE_TRAINER_VERSION, reason ? reason : "diag",
        s->have_game, s->in_world, s->hooks_ok, s->hooks_total, s->ticks,
        de_overlay_frames(), de_overlay_menu_open(), de_overlay_lang_vi(), de_overlay_font_vi_ok(),
        s->toggles[DE_F_GOD], s->toggles[DE_F_UNLIM_MONEY_ITEMS], s->toggles[DE_F_SPEED2X],
        s->toggles[DE_F_ALWAYS_PASS], s->toggles[DE_F_SHOW_ITEMS],
        s->speed_mult,
        s->health_cur, s->morale_cur, s->real_cents, s->skill_points, s->xp_amount, s->level,
        s->heal_end_charges, s->heal_vol_charges, s->walk_speed, s->run_speed,
        s->dmg_blocked, s->checks_forced, s->charges_saved, s->n_markers);
    fclose(f);
    de_log("wrote %s (reason=%s, ticks=%ld, frames=%ld, hooks=%d/%d)",
           p, reason ? reason : "diag", s->ticks, de_overlay_frames(), s->hooks_ok, s->hooks_total);
}

static void process_cmd_file(void) {
    char p[1024];
    snprintf(p, sizeof p, "%s/disco_trainer_cmd.txt", de_dir());
    FILE *f = fopen(p, "r");
    if (!f) return;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = '\0';
        char *s = line;
        while (*s == ' ' || *s == '\t') s++;
        if (!*s || *s == '#') continue;
        de_log("cmd: %s", s);
        if (strcmp(s, "F1") == 0) de_feature_toggle(DE_F_GOD);
        else if (strcmp(s, "F2") == 0) de_action(DE_A_ADD_MONEY);
        else if (strcmp(s, "F3") == 0) de_feature_toggle(DE_F_UNLIM_MONEY_ITEMS);
        else if (strcmp(s, "F4") == 0) de_action(DE_A_ADD_SP_XP);
        else if (strcmp(s, "F5") == 0) de_feature_toggle(DE_F_SPEED2X);
        else if (strcmp(s, "F6") == 0) de_feature_toggle(DE_F_ALWAYS_PASS);
        else if (strcmp(s, "F7") == 0) de_feature_toggle(DE_F_SHOW_ITEMS);
        else if (strcmp(s, "F8") == 0) de_action(DE_A_HEAL_THOUGHTS);
        else if (strcmp(s, "F9") == 0) de_overlay_toggle_menu();
        else if (strcmp(s, "MENU=1") == 0) de_overlay_set_menu_open(1);
        else if (strcmp(s, "MENU=0") == 0) de_overlay_set_menu_open(0);
        else if (strcmp(s, "F11") == 0) de_overlay_toggle_language();
        else if (strcmp(s, "F12") == 0 || strcmp(s, "DIAG") == 0) de_action(DE_A_DIAG);
        else if (strncmp(s, "SPEED=", 6) == 0) de_speed_mult_set((float)atof(s + 6));
    }
    fclose(f);
    remove(p);
}

static void run_whitecheck_selftest(void) {
    int guard_rejected = 0;
    const char *guard_err = "missing";
    Il2CppMethodInfo *pc_mi = c_Roller ? il2cpp_class_get_method_from_name(c_Roller, "PassiveCheck", 1) : NULL;
    void *pc_ptr = pc_mi ? *(void **)((char *)pc_mi + DE_METHOD_PTR_OFFSET) : NULL;
    if (pc_ptr) {
        void *dummy_orig = NULL;
        int ok = de_hook_install(pc_ptr, (void *)hk_Roll, &dummy_orig, &guard_err);
        guard_rejected = (ok == 0) ? 1 : 0;
    }

    Il2CppMethodInfo *wc_mi = c_Roller ? il2cpp_class_get_method_from_name(c_Roller, "WhiteCheck", 1) : NULL;
    void *wc_ptr = wc_mi ? *(void **)((char *)wc_mi + DE_METHOD_PTR_OFFSET) : NULL;
    uint32_t wc_word0 = 0;
    if (wc_ptr) memcpy(&wc_word0, wc_ptr, sizeof wc_word0);

    int32_t off_d1 = -1, off_d2 = -1, on_d1 = -1, on_d2 = -1;
    int on_ok = 0;
    int off_exc = 1, on_exc = 1;
    long forced_before = __atomic_load_n(&g_checks_forced, __ATOMIC_RELAXED);
    long forced_after = forced_before;
    int32_t saved_pass = __atomic_load_n(&g_toggles[DE_F_ALWAYS_PASS], __ATOMIC_ACQUIRE);

    if (wc_mi && c_CheckResult) {
        Il2CppObject *cr_off = il2cpp_object_new(c_CheckResult);
        if (cr_off) {
            __atomic_store_n(&g_toggles[DE_F_ALWAYS_PASS], 0, __ATOMIC_RELEASE);
            void *args[1] = { cr_off };
            Il2CppObject *exc = NULL;
            il2cpp_runtime_invoke(wc_mi, NULL, args, &exc);
            off_exc = (exc != NULL) ? 1 : 0;
            if (!off_exc) {
                if (off_cr_die1 != (size_t)-1) off_d1 = *(int32_t *)((char *)cr_off + off_cr_die1);
                if (off_cr_die2 != (size_t)-1) off_d2 = *(int32_t *)((char *)cr_off + off_cr_die2);
            }
        }

        Il2CppObject *cr_on = il2cpp_object_new(c_CheckResult);
        if (cr_on) {
            __atomic_store_n(&g_toggles[DE_F_ALWAYS_PASS], 1, __ATOMIC_RELEASE);
            void *args[1] = { cr_on };
            Il2CppObject *exc = NULL;
            il2cpp_runtime_invoke(wc_mi, NULL, args, &exc);
            on_exc = (exc != NULL) ? 1 : 0;
            if (!on_exc) {
                if (off_cr_die1 != (size_t)-1)      on_d1 = *(int32_t *)((char *)cr_on + off_cr_die1);
                if (off_cr_die2 != (size_t)-1)      on_d2 = *(int32_t *)((char *)cr_on + off_cr_die2);
                if (off_cr_isSuccess != (size_t)-1) on_ok = (*(uint8_t *)((char *)cr_on + off_cr_isSuccess)) ? 1 : 0;
            }
            forced_after = __atomic_load_n(&g_checks_forced, __ATOMIC_RELAXED);
        }
    }
    __atomic_store_n(&g_toggles[DE_F_ALWAYS_PASS], saved_pass, __ATOMIC_RELEASE);

    long forced_delta = forced_after - forced_before;
    int passed = guard_rejected && wc_ptr != NULL &&
                 !off_exc && off_d1 >= 1 && off_d1 <= 6 && off_d2 >= 1 && off_d2 <= 6 &&
                 !on_exc && on_ok == 1 && on_d1 == 6 && on_d2 == 6 && forced_delta >= 1;
#if defined(__aarch64__)
    if (wc_word0 != 0xa9bd57f6u) passed = 0;
#endif
    de_log("WHITECHECK_SELFTEST %s (guard_rejected=%d err=%s wc_word0=0x%08x off_dice=%d,%d on_dice=%d,%d on_ok=%d forced=%ld)",
           passed ? "PASS" : "FAIL", guard_rejected, guard_err ? guard_err : "?",
           wc_word0, off_d1, off_d2, on_d1, on_d2, on_ok, forced_delta);
}

/* ------------------------------------------------------------------ main-thread tick */
static uint64_t g_last_frame_tick_ms;

static void main_tick(void) {
    uint64_t now = now_ms();
    long tk = __atomic_add_fetch(&g_ticks, 1, __ATOMIC_ACQ_REL);
    if (tk == 1) de_log("first Unity main-thread tick fired");

    if (!g_whitecheck_tested && tk >= 5) {
        const char *wt = getenv("DISCO_TRAINER_TEST_WHITECHECK");
        g_whitecheck_tested = 1;
        if (wt && wt[0] == '1') run_whitecheck_selftest();
    }

    refresh_singletons();

    /* Consume pending one-shot actions */
    for (int a = 0; a < DE_A_COUNT; a++) {
        if (__atomic_exchange_n(&g_actions[a], 0, __ATOMIC_ACQ_REL)) {
            if (a == DE_A_ADD_MONEY) do_add_money(10000);
            else if (a == DE_A_ADD_SP_XP) do_add_sp_xp();
            else if (a == DE_A_HEAL_THOUGHTS) do_heal_and_finish_thoughts();
            else if (a == DE_A_DIAG) {
                DeSnapshot cur;
                de_get_snapshot(&cur);
                write_selftest_report(&cur, "F12_DIAG");
                de_overlay_toast("Diagnostics written to log & JSON", "Đã ghi log & JSON chẩn đoán");
            }
        }
    }

    /* God Mode continuous auto-heal safety net */
    if (__atomic_load_n(&g_toggles[DE_F_GOD], __ATOMIC_ACQUIRE) && g_char_sheet && now - g_last_stat_ms >= 250) {
        int dmg = 0;
        if (m_HasEndDmg && invoke_bool_ret(m_HasEndDmg, NULL, &dmg) && dmg && m_HealAllEnd)
            invoke0(m_HealAllEnd, NULL, NULL);
        dmg = 0;
        if (m_HasVolDmg && invoke_bool_ret(m_HasVolDmg, NULL, &dmg) && dmg && m_HealAllVol)
            invoke0(m_HealAllVol, NULL, NULL);
    }

    /* Unlimited Money (>= 9999.00 Real) & Healing Charges (>= 9) maintenance */
    if (__atomic_load_n(&g_toggles[DE_F_UNLIM_MONEY_ITEMS], __ATOMIC_ACQUIRE) && g_player_char && now - g_last_stat_ms >= 350) {
        int32_t m = 0;
        if (m_GetMoney && m_SetMoney && invoke_int_ret(m_GetMoney, g_player_char, &m) && m < 999900) {
            int32_t target = 999900;
            void *args[1] = { &target };
            Il2CppObject *exc = NULL;
            il2cpp_runtime_invoke(m_SetMoney, g_player_char, args, &exc);
        }
        if (f_pc_healingPools && m_GetChargesForSkill && m_RestorePools) {
            Il2CppObject *pools = NULL;
            il2cpp_field_get_value(g_player_char, f_pc_healingPools, &pools);
            if (pools) {
                int32_t ec = 0, vc = 0;
                void *a1[1] = { &(int32_t){ SKILL_ENDURANCE } };
                void *a2[1] = { &(int32_t){ SKILL_VOLITION } };
                Il2CppObject *exc = NULL;
                Il2CppObject *r1 = il2cpp_runtime_invoke(m_GetChargesForSkill, pools, a1, &exc);
                if (r1 && !exc) ec = *(int32_t *)il2cpp_object_unbox(r1);
                exc = NULL;
                Il2CppObject *r2 = il2cpp_runtime_invoke(m_GetChargesForSkill, pools, a2, &exc);
                if (r2 && !exc) vc = *(int32_t *)il2cpp_object_unbox(r2);
                if (ec < 9 || vc < 9) {
                    int32_t ne = ec < 9 ? 9 : ec;
                    int32_t nv = vc < 9 ? 9 : vc;
                    void *args[2] = { &ne, &nv };
                    exc = NULL;
                    il2cpp_runtime_invoke(m_RestorePools, pools, args, &exc);
                }
            }
        }
    }

    /* Character Move Speed x2 / multiplier */
    float cur_walk = 0.0f, cur_run = 0.0f;
    apply_move_speed(__atomic_load_n(&g_toggles[DE_F_SPEED2X], __ATOMIC_ACQUIRE),
                     g_speed_mult, &cur_walk, &cur_run);

    /* Publish UI snapshot */
    DeSnapshot next;
    pthread_mutex_lock(&g_snap_mtx);
    next = g_snap;
    pthread_mutex_unlock(&g_snap_mtx);

    next.have_game = 1;
    next.in_world  = g_player_char != NULL ? 1 : 0;
    next.hooks_ok  = __atomic_load_n(&g_hooks_ok, __ATOMIC_ACQUIRE);
    next.hooks_total = __atomic_load_n(&g_hooks_total, __ATOMIC_ACQUIRE);
    next.ticks = tk;
    for (int i = 0; i < DE_F_COUNT; i++)
        next.toggles[i] = __atomic_load_n(&g_toggles[i], __ATOMIC_ACQUIRE);
    next.speed_mult = g_speed_mult;
    next.dmg_blocked = __atomic_load_n(&g_dmg_blocked, __ATOMIC_RELAXED);
    next.checks_forced = __atomic_load_n(&g_checks_forced, __ATOMIC_RELAXED);
    next.charges_saved = __atomic_load_n(&g_charges_saved, __ATOMIC_RELAXED);
    next.walk_speed = cur_walk;
    next.run_speed = cur_run;

    if (now - g_last_stat_ms >= 200) {
        g_last_stat_ms = now;
        if (g_player_char) {
            if (m_GetMoney) invoke_int_ret(m_GetMoney, g_player_char, &next.real_cents);
            if (m_GetSP)    invoke_int_ret(m_GetSP, g_player_char, &next.skill_points);
            if (m_GetXP)    invoke_int_ret(m_GetXP, g_player_char, &next.xp_amount);
            if (m_GetLevel) invoke_int_ret(m_GetLevel, g_player_char, &next.level);
            if (f_pc_healingPools && m_GetChargesForSkill) {
                Il2CppObject *pools = NULL;
                il2cpp_field_get_value(g_player_char, f_pc_healingPools, &pools);
                if (pools) {
                    void *a1[1] = { &(int32_t){ SKILL_ENDURANCE } };
                    void *a2[1] = { &(int32_t){ SKILL_VOLITION } };
                    Il2CppObject *exc = NULL;
                    Il2CppObject *r1 = il2cpp_runtime_invoke(m_GetChargesForSkill, pools, a1, &exc);
                    if (r1 && !exc) next.heal_end_charges = *(int32_t *)il2cpp_object_unbox(r1);
                    exc = NULL;
                    Il2CppObject *r2 = il2cpp_runtime_invoke(m_GetChargesForSkill, pools, a2, &exc);
                    if (r2 && !exc) next.heal_vol_charges = *(int32_t *)il2cpp_object_unbox(r2);
                }
            }
        }
        if (g_char_sheet) {
            if (m_CurEndurance) invoke_double_ret(m_CurEndurance, NULL, &next.health_cur);
            if (m_CurVolition)  invoke_double_ret(m_CurVolition, NULL, &next.morale_cur);
        }
    }

    /* Item / Interactable / Orb markers & highlight refresh */
    collect_world_markers(&next, now);

    pthread_mutex_lock(&g_snap_mtx);
    g_snap = next;
    pthread_mutex_unlock(&g_snap_mtx);

    /* Selftest automation / external command poll */
    if (now - g_last_cmd_ms >= 250) {
        g_last_cmd_ms = now;
        process_cmd_file();
    }
    if (g_selftest_mode && now - g_last_selftest_ms >= 1500) {
        g_last_selftest_ms = now;
        if (g_selftest_stage == 0 && (now - g_start_ms) > 3000 && de_overlay_frames() > 5) {
            g_selftest_stage = 1;
            de_overlay_set_menu_open(1);
            write_selftest_report(&next, "selftest_menu_open");
        } else if (g_selftest_stage == 1 && (now - g_start_ms) > 5000) {
            g_selftest_stage = 2;
            write_selftest_report(&next, "selftest_periodic");
        }
    }
}

static void hk_UpdateManager_Update(void *self, const void *mi) {
    if (o_UpdateManager_Update) o_UpdateManager_Update(self, mi);
    g_last_frame_tick_ms = now_ms();
    main_tick();
}

static void hk_InputManager_Update(void *self, const void *mi) {
    if (o_InputManager_Update) o_InputManager_Update(self, mi);
    uint64_t now = now_ms();
    if (now - g_last_frame_tick_ms >= 12) {
        g_last_frame_tick_ms = now;
        main_tick();
    }
}

/* ------------------------------------------------------------------ setup */
static int install_one(Il2CppClass *c, const char *name, int argc, void *detour, void **orig_out) {
    __atomic_add_fetch(&g_hooks_total, 1, __ATOMIC_RELAXED);
    if (!c) {
        de_log("hook skip: null class for %s(%d)", name, argc);
        return 0;
    }
    Il2CppMethodInfo *mi = il2cpp_class_get_method_from_name(c, name, argc);
    if (!mi) {
        de_log("hook skip: method not found %s.%s(%d)", il2cpp_class_get_name(c), name, argc);
        return 0;
    }
    void *ptr = *(void **)((char *)mi + DE_METHOD_PTR_OFFSET);
    if (!ptr) {
        de_log("hook skip: null methodPointer %s.%s(%d)", il2cpp_class_get_name(c), name, argc);
        return 0;
    }
    char *rt = il2cpp_type_get_name(il2cpp_method_get_return_type(mi));
    const char *err = NULL;
    int ok = de_hook_install(ptr, detour, orig_out, &err);
    if (ok) {
        __atomic_add_fetch(&g_hooks_ok, 1, __ATOMIC_RELAXED);
        de_log("hook OK: %s.%s(%d) -> %s @ %p", il2cpp_class_get_name(c), name, argc, rt ? rt : "?", ptr);
    } else {
        de_log("hook FAIL: %s.%s(%d) (%s) @ %p", il2cpp_class_get_name(c), name, argc, err ? err : "?", ptr);
    }
    if (rt && il2cpp_free) il2cpp_free(rt);
    return ok;
}

static size_t field_off(Il2CppClass *c, const char *name, Il2CppFieldInfo **out_fi) {
    if (!c) return (size_t)-1;
    Il2CppFieldInfo *fi = il2cpp_class_get_field_from_name(c, name);
    if (out_fi) *out_fi = fi;
    if (!fi) {
        de_log("missing field: %s.%s", il2cpp_class_get_name(c), name);
        return (size_t)-1;
    }
    return il2cpp_field_get_offset(fi);
}

void de_game_start(void) {
    g_start_ms = now_ms();
    const char *st = getenv("DISCO_TRAINER_SELFTEST");
    g_selftest_mode = (st && (st[0] == '1' || st[0] == 't' || st[0] == 'T')) ? 1 : 0;

    c_Object   = de_find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Object");
    c_Camera   = de_find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Camera");
    c_Component= de_find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Component");
    c_Transform= de_find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "Transform");
    c_GameObject = de_find_class_in("UnityEngine.CoreModule.dll", "UnityEngine", "GameObject");
    c_NavAgent = de_find_class_in("UnityEngine.AIModule.dll", "UnityEngine.AI", "NavMeshAgent");

    c_UpdateManager      = de_find_class_in("Assembly-CSharp.dll", "Voidforge", "UpdateManager");
    c_InputManager       = de_find_class_in("Assembly-CSharp.dll", "Voidforge", "InputManager");
    c_PlayerCharacter    = de_find_class_in("Assembly-CSharp.dll", "Sunshine.Metric", "PlayerCharacter");
    c_CharacterSheet     = de_find_class_in("Assembly-CSharp.dll", "Sunshine.Metric", "CharacterSheet");
    c_Modifiable         = de_find_class_in("Assembly-CSharp.dll", "Sunshine.Metric", "Modifiable");
    c_HealingPools       = de_find_class_in("Assembly-CSharp.dll", "Sunshine.Metric", "PlayerCharacterHealingPools");
    c_Inventory          = de_find_class_in("Assembly-CSharp.dll", "Sunshine", "Inventory");
    c_CharManip          = de_find_class_in("Assembly-CSharp.dll", "", "CharacterManipulations");
    c_CharLua            = de_find_class_in("Assembly-CSharp.dll", "Sunshine.Dialogue", "CharacterLuaFunctions");
    c_Character          = de_find_class_in("Assembly-CSharp.dll", "FortressOccident", "Character");
    c_Navigator          = de_find_class_in("Assembly-CSharp.dll", "FortressOccident", "CharacterNavigator");
    c_Roller             = de_find_class_in("Assembly-CSharp.dll", "Sunshine.Metric", "SunshineRoller");
    c_CheckResult        = de_find_class_in("Assembly-CSharp.dll", "Sunshine.Metric", "CheckResult");
    c_MouseOverHighlight = de_find_class_in("Assembly-CSharp.dll", "FortressOccident", "MouseOverHighlight");
    c_ContainerSource    = de_find_class_in("Assembly-CSharp.dll", "Sunshine", "ContainerSource");
    c_CharacterThoughts  = de_find_class_in("Assembly-CSharp.dll", "Sunshine.Metric", "CharacterThoughts");
    c_ThoughtProject     = de_find_class_in("Assembly-CSharp.dll", "Sunshine.Metric", "ThoughtCabinetProject");

    t_PlayerCharacter = type_obj(c_PlayerCharacter);
    t_CharacterSheet  = type_obj(c_CharacterSheet);
    t_ContainerSource = type_obj(c_ContainerSource);
    t_Highlight       = type_obj(c_MouseOverHighlight);

    m_FindObjectOfType  = find_method_exact(c_Object, "FindObjectOfType", 1, "System.Type");
    m_FindObjectsOfType = find_method_exact(c_Object, "FindObjectsOfType", 1, "System.Type");
    m_IsNativeObjectAlive = find_method_exact(c_Object, "IsNativeObjectAlive", 1, NULL);
    m_ObjGetName        = find_method_exact(c_Object, "get_name", 0, NULL);
    m_CompGetTransform  = find_method_exact(c_Component, "get_transform", 0, NULL);
    m_CompGetGameObject = find_method_exact(c_Component, "get_gameObject", 0, NULL);
    m_TrGetPos          = find_method_exact(c_Transform, "get_position", 0, NULL);
    m_GoGetActive       = find_method_exact(c_GameObject, "get_activeInHierarchy", 0, NULL);
    m_CamGetMain        = find_method_exact(c_Camera, "get_main", 0, NULL);
    m_CamWorldToScreen  = find_method_exact(c_Camera, "WorldToScreenPoint", 1, "Vector3");
    m_CamGetW           = find_method_exact(c_Camera, "get_pixelWidth", 0, NULL);
    m_CamGetH           = find_method_exact(c_Camera, "get_pixelHeight", 0, NULL);

    m_GetMoney     = find_method_exact(c_PlayerCharacter, "get_Money", 0, NULL);
    m_SetMoney     = find_method_exact(c_PlayerCharacter, "set_Money", 1, NULL);
    m_GetSP        = find_method_exact(c_PlayerCharacter, "get_SkillPoints", 0, NULL);
    m_SetSP        = find_method_exact(c_PlayerCharacter, "set_SkillPoints", 1, NULL);
    m_GetXP        = find_method_exact(c_PlayerCharacter, "get_XpAmount", 0, NULL);
    m_SetXP        = find_method_exact(c_PlayerCharacter, "set_XpAmount", 1, NULL);
    m_GetLevel     = find_method_exact(c_PlayerCharacter, "get_Level", 0, NULL);
    m_HandleLevelUp= find_method_exact(c_PlayerCharacter, "HandleLevelUp", 0, NULL);

    m_CurEndurance = find_method_exact(c_CharLua, "CurrentEndurance", 0, NULL);
    m_CurVolition  = find_method_exact(c_CharLua, "CurrentVolition", 0, NULL);
    m_HasEndDmg    = find_method_exact(c_CharLua, "HasEnduranceDamage", 0, NULL);
    m_HasVolDmg    = find_method_exact(c_CharLua, "HasVolitionDamage", 0, NULL);
    m_HealAllEnd   = find_method_exact(c_CharLua, "HealAllEndurance", 0, NULL);
    m_HealAllVol   = find_method_exact(c_CharLua, "HealAllVolition", 0, NULL);

    m_GetChargesForSkill = find_method_exact(c_HealingPools, "GetHealingChargetsForSkill", 1, NULL);
    m_RestorePools       = find_method_exact(c_HealingPools, "RestoreHealingPoolsFromPersistence", 2, NULL);

    m_CharGetMain    = find_method_exact(c_Character, "get_Main", 0, NULL);
    m_CharGetNav     = find_method_exact(c_Character, "get_characterNavigator", 0, NULL);
    m_NavAgentGetSpeed = find_method_exact(c_NavAgent, "get_speed", 0, NULL);
    m_NavAgentSetSpeed = find_method_exact(c_NavAgent, "set_speed", 1, NULL);

    m_UpdateHighlights = find_method_exact(c_MouseOverHighlight, "UpdateHighlights", 1, NULL);
    m_ContGetCount     = find_method_exact(c_ContainerSource, "get_Count", 0, NULL);
    m_ContGetPos       = find_method_exact(c_ContainerSource, "get_WorldPosition", 0, NULL);

    m_FixThought       = find_method_exact(c_CharacterThoughts, "FixThought", 1, NULL);
    m_SheetRecalc      = find_method_exact(c_CharacterSheet, "Recalc", 0, NULL);

    field_off(c_PlayerCharacter, "healingPools", &f_pc_healingPools);
    field_off(c_CharacterSheet, "endurance", &f_sheet_endurance);
    field_off(c_CharacterSheet, "volition", &f_sheet_volition);
    field_off(c_CharacterSheet, "thoughts", &f_sheet_thoughts);
    field_off(c_Modifiable, "damageValue", &f_mod_damage);
    field_off(c_Modifiable, "maximumValue", &f_mod_max);
    field_off(c_Modifiable, "value", &f_mod_value);
    field_off(c_CharacterThoughts, "cookingEffects", &f_ct_cookingEffects);

    off_nav_walk       = field_off(c_Navigator, "walkSpeed", &f_nav_walk);
    off_nav_run        = field_off(c_Navigator, "runSpeed", &f_nav_run);
    off_nav_agent      = field_off(c_Navigator, "navAgent", &f_nav_agent);
    off_cr_checkType   = field_off(c_CheckResult, "checkType", &f_cr_checkType);
    off_cr_die1        = field_off(c_CheckResult, "die1", &f_cr_die1);
    off_cr_die2        = field_off(c_CheckResult, "die2", &f_cr_die2);
    off_cr_isSuccess   = field_off(c_CheckResult, "IsSuccess", &f_cr_isSuccess);
    off_cr_forced      = field_off(c_CheckResult, "forced", &f_cr_forced);
    off_hl_isContainer = field_off(c_MouseOverHighlight, "isContainer", &f_hl_isContainer);

    /* Install main-thread tick & gameplay hooks */
    install_one(c_UpdateManager, "Update", 0, (void *)hk_UpdateManager_Update, (void **)&o_UpdateManager_Update);
    install_one(c_InputManager,  "Update", 0, (void *)hk_InputManager_Update,  (void **)&o_InputManager_Update);

    /* Match exact System.Single vs System.Int32 param0 on Damage methods for ARM64/x64 register safety */
    Il2CppMethodInfo *mi_tmp;
    char *p0 = NULL;
    if ((mi_tmp = il2cpp_class_get_method_from_name(c_CharManip, "DamageEndurance", 2)) != NULL) {
        p0 = il2cpp_type_get_name(il2cpp_method_get_param(mi_tmp, 0));
        if (p0 && strcmp(p0, "System.Single") == 0)
            install_one(c_CharManip, "DamageEndurance", 2, (void *)hk_CM_DamageEndurance_f, (void **)&o_CM_DamageEndurance_f);
        else
            install_one(c_CharManip, "DamageEndurance", 2, (void *)hk_CM_DamageEndurance, (void **)&o_CM_DamageEndurance);
        if (p0 && il2cpp_free) il2cpp_free(p0);
    }
    if ((mi_tmp = il2cpp_class_get_method_from_name(c_CharManip, "DamageVolition", 1)) != NULL) {
        p0 = il2cpp_type_get_name(il2cpp_method_get_param(mi_tmp, 0));
        if (p0 && strcmp(p0, "System.Single") == 0)
            install_one(c_CharManip, "DamageVolition", 1, (void *)hk_CM_DamageVolition_f, (void **)&o_CM_DamageVolition_f);
        else
            install_one(c_CharManip, "DamageVolition", 1, (void *)hk_CM_DamageVolition, (void **)&o_CM_DamageVolition);
        if (p0 && il2cpp_free) il2cpp_free(p0);
    }
    install_one(c_CharLua,   "DamageEndurance", 1, (void *)hk_Lua_DamageEndurance,(void **)&o_Lua_DamageEndurance);
    install_one(c_CharLua,   "DamageEnduranceWithNewspaper", 2, (void *)hk_Lua_DamageEndNews, (void **)&o_Lua_DamageEndNews);
    install_one(c_CharLua,   "DamageVolition",  1, (void *)hk_Lua_DamageVolition, (void **)&o_Lua_DamageVolition);
    if ((mi_tmp = il2cpp_class_get_method_from_name(c_Modifiable, "DamageValue", 1)) != NULL) {
        p0 = il2cpp_type_get_name(il2cpp_method_get_param(mi_tmp, 0));
        if (p0 && strcmp(p0, "System.Single") == 0)
            install_one(c_Modifiable, "DamageValue", 1, (void *)hk_Mod_DamageValue_f, (void **)&o_Mod_DamageValue_f);
        else
            install_one(c_Modifiable, "DamageValue", 1, (void *)hk_Mod_DamageValue, (void **)&o_Mod_DamageValue);
        if (p0 && il2cpp_free) il2cpp_free(p0);
    }

    install_one(c_HealingPools, "UseHealingCharge",      1, (void *)hk_UseHealingCharge, (void **)&o_UseHealingCharge);
    install_one(c_Inventory,    "OnLoseStackable",       1, (void *)hk_OnLoseStackable,  (void **)&o_OnLoseStackable);
    install_one(c_Inventory,    "OnLoseSpecialStackable",1, (void *)hk_OnLoseSpecial,    (void **)&o_OnLoseSpecial);

    install_one(c_Roller, "Roll", 1, (void *)hk_Roll, (void **)&o_Roll);

    /*
     * SunshineRoller.PassiveCheck(1) is a dead, uncalled 8-byte stub (`return false;`)
     * directly preceding SunshineRoller.WhiteCheck(1), so it must not be inline-hooked.
     * Active White/Red skill checks route through SunshineRoller.Roll(CheckResult).
     */

    de_log("hooks ready: %d/%d", g_hooks_ok, g_hooks_total);
    if (g_selftest_mode) {
        DeSnapshot s;
        de_get_snapshot(&s);
        s.hooks_ok = g_hooks_ok;
        s.hooks_total = g_hooks_total;
        write_selftest_report(&s, "init_done");
    }
}

/* ------------------------------------------------------------------ thread-safe public API */
void de_get_snapshot(DeSnapshot *out) {
    if (!out) return;
    pthread_mutex_lock(&g_snap_mtx);
    *out = g_snap;
    pthread_mutex_unlock(&g_snap_mtx);
}

int de_feature_get(int id) {
    if (id < 0 || id >= DE_F_COUNT) return 0;
    return __atomic_load_n(&g_toggles[id], __ATOMIC_ACQUIRE) ? 1 : 0;
}

static void toast_toggle(int id, int on) {
    static const char *const en[DE_F_COUNT] = {
        "God Mode", "Unlimited Money & Healing", "Move Speed x2", "Always Pass Checks", "Show All Items & Map"
    };
    static const char *const vi[DE_F_COUNT] = {
        "Bất tử (Sinh lực & Tinh thần)", "Tiền & Hồi phục vô hạn", "Chạy nhanh x2", "Luôn thành công kiểm tra", "Hiện mọi vật phẩm & điểm tương tác"
    };
    char b_en[160], b_vi[160];
    snprintf(b_en, sizeof b_en, "%s: %s", en[id], on ? "ON" : "OFF");
    snprintf(b_vi, sizeof b_vi, "%s: %s", vi[id], on ? "BẬT" : "TẮT");
    de_overlay_toast(b_en, b_vi);
    de_log("toggle %s -> %s", en[id], on ? "ON" : "OFF");
}

void de_feature_set(int id, int on) {
    if (id < 0 || id >= DE_F_COUNT) return;
    int v = on ? 1 : 0;
    __atomic_store_n(&g_toggles[id], v, __ATOMIC_RELEASE);
    toast_toggle(id, v);
}

void de_feature_toggle(int id) {
    if (id < 0 || id >= DE_F_COUNT) return;
    int prev = __atomic_load_n(&g_toggles[id], __ATOMIC_ACQUIRE);
    de_feature_set(id, prev ? 0 : 1);
}

float de_speed_mult_get(void) { return g_speed_mult; }

void de_speed_mult_set(float mult) {
    if (mult < 1.0f) mult = 1.0f;
    if (mult > 4.0f) mult = 4.0f;
    g_speed_mult = mult;
}

void de_action(int id) {
    if (id < 0 || id >= DE_A_COUNT) return;
    __atomic_store_n(&g_actions[id], 1, __ATOMIC_RELEASE);
}
