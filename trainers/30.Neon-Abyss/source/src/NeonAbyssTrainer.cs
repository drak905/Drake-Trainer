// Neon Abyss - Offline Trainer (BepInEx 5 + Harmony, Unity 2018.4.21 Mono x64, Epic build)
// Single-player / offline use only. No game file is edited. EOS login, entitlements and DLC code are not touched.
// While any feature is ON the game's "no achievement" flag is raised (Services.GameState.IsNoAchievement = true),
// the same flag the game's own cheat console raises. The game's console and cheat codes are never used.
//
// Evidence (decompile in artifacts/neonabyss/_src):
//   GOD      NEON.Game.Hearts.DeductHP (single hit sink of the player; Killable.TakeDamage calls it for bullets, contact, traps)
//   COINS    NEONPlayerState.AddCoin / UseCoin; keys: AddKey / UseKey (+ HasKey needs Key > 0); shield ("crystal") hearts: CostShield
//   BOMBS    NEON.Game.Gun.UseBomb + PlayerStateInt[] BombCounts (keys DefaultBomb, FireBomb, IceBomb ...)
//   JUMP     PlayerActor.MultipleJump needs multipleJumpCount < FinalMultipleJumpCountLimit (formula key read through Attri.Get)
//   SPEED    FinalMoveSpeed (formula key read through Attri.Get)
//   MAP      NEON.UI.MapManager.RefreshRoomOnlyBg / RefreshRoomOnlyIcon (what the game's own "show map" power-up calls)
using System;
using System.Collections.Generic;
using System.Reflection;
using BepInEx;
using BepInEx.Configuration;
using HarmonyLib;
using NEON.Framework;
using NEON.Game;
using NEON.Game.Actors;
using NEON.Game.Managers;
using NEON.UI;
using UnityEngine;

namespace NeonAbyssTrainer
{
    public static class St
    {
        public static bool God, Unlimited, Jump, Speed, Map, OneHit;
        public static float SpeedMult = 2f;
        public static Attri PlayerAttrs;   // refreshed every frame; used to tell the player's stats from other Attri objects
        public static int OneHitHits, MapReveals;
        public static bool Any { get { return God || Unlimited || Jump || Speed || Map || OneHit; } }
    }

    [BepInPlugin("com.drake.neonabyss.trainer", "Neon Abyss Offline Trainer", "1.0.0")]
    public class TrainerPlugin : BaseUnityPlugin
    {
        internal static TrainerPlugin I;
        internal static void Log(string s) { if (I != null) I.Logger.LogInfo(s); }

        ConfigEntry<KeyCode> kGod, kAddMoney, kUnlimited, kJump, kSpeed, kMap, kHeal, kMenu, kOneHit;
        ConfigEntry<int> cAddMoney;
        ConfigEntry<float> cSpeed;
        ConfigEntry<bool> cShow;
        bool show = true;
        string toast = ""; float toastUntil;
        float nextTick, nextAch;
        bool debugKeys;
        GUIStyle sTitle, sLine, sOn, sOff, sToast; Texture2D bg;
        int patched;

        void Awake()
        {
            I = this;
            kGod = Config.Bind("Hotkeys", "GodMode", KeyCode.F1, "God mode: the player takes no damage (bullets, contact, traps)");
            kAddMoney = Config.Bind("Hotkeys", "AddMoney", KeyCode.F2, "Add coins (amount in [Values] AddMoneyAmount, capped by the game's coin cap)");
            kUnlimited = Config.Bind("Hotkeys", "UnlimitedMoneyAndItems", KeyCode.F3, "Unlimited coins, keys, bombs and crystal hearts (never spent, topped up)");
            kJump = Config.Bind("Hotkeys", "UnlimitedJump", KeyCode.F4, "Unlimited mid-air jumps");
            kSpeed = Config.Bind("Hotkeys", "SpeedBoost", KeyCode.F5, "Move speed multiplier");
            kMap = Config.Bind("Hotkeys", "ShowAllOnMap", KeyCode.F6, "Show all rooms and item icons on the map");
            kHeal = Config.Bind("Hotkeys", "Heal", KeyCode.F7, "Refill hearts and crystal hearts");
            kMenu = Config.Bind("Hotkeys", "ToggleMenu", KeyCode.F8, "Show / hide the trainer overlay");
            kOneHit = Config.Bind("Hotkeys", "OneHitKill", KeyCode.F9, "One-hit kill: every hit on a monster deals 99999. Bosses have scripted phases: use with care");
            cAddMoney = Config.Bind("Values", "AddMoneyAmount", 1000, "Coins added by the Add Money key");
            cSpeed = Config.Bind("Values", "SpeedMultiplier", 2f, "Move speed multiplier while Speed is ON");
            cShow = Config.Bind("UI", "ShowOverlay", true, "Show the overlay at start");
            show = cShow.Value;
            St.SpeedMult = Mathf.Clamp(cSpeed.Value, 0.5f, 6f);
            debugKeys = Environment.GetEnvironmentVariable("NA_TRAINER_DEBUG") == "1";

            Harmony h = new Harmony("com.drake.neonabyss.trainer");
            try { h.PatchAll(typeof(TrainerPlugin).Assembly); }
            catch (Exception e) { Logger.LogError("PatchAll failed: " + e); }
            foreach (MethodBase m in h.GetPatchedMethods()) { patched++; Logger.LogInfo("Patched: " + m.DeclaringType.Name + "." + m.Name); }
            Logger.LogInfo("Neon Abyss Offline Trainer ready. Patched methods: " + patched);
        }

        static NEONPlayerState PS { get { try { return Global.PlayerState as NEONPlayerState; } catch { return null; } } }

        void Say(string s) { toast = s; toastUntil = Time.unscaledTime + 2.5f; Logger.LogInfo(s); }
        static string OnOff(bool b) { return b ? "ON" : "OFF"; }

        void Update()
        {
            NEONPlayerState ps = PS;
            St.PlayerAttrs = ps != null ? ps.attrs : null;

            if (Input.GetKeyDown(kMenu.Value)) { show = !show; }
            if (Input.GetKeyDown(kGod.Value)) { St.God = !St.God; Say("God mode " + OnOff(St.God)); }
            if (Input.GetKeyDown(kUnlimited.Value)) { St.Unlimited = !St.Unlimited; if (St.Unlimited) TopUp(ps, true); Say("Unlimited money and items " + OnOff(St.Unlimited)); }
            if (Input.GetKeyDown(kJump.Value)) { St.Jump = !St.Jump; Say("Unlimited jump " + OnOff(St.Jump)); }
            if (Input.GetKeyDown(kSpeed.Value)) { St.Speed = !St.Speed; Say("Move speed x" + St.SpeedMult.ToString("0.#") + " " + OnOff(St.Speed)); }
            if (Input.GetKeyDown(kOneHit.Value)) { St.OneHit = !St.OneHit; Say("One-hit kill " + OnOff(St.OneHit)); }
            if (Input.GetKeyDown(kMap.Value)) { St.Map = !St.Map; if (St.Map) MapPatch.Reveal(); Say("Show all on map " + OnOff(St.Map)); }
            if (Input.GetKeyDown(kAddMoney.Value)) { AddMoney(ps); }
            if (Input.GetKeyDown(kHeal.Value)) { Heal(ps); }
            if (debugKeys && Input.GetKeyDown(KeyCode.Insert)) { Dump(ps); }

            if (Time.unscaledTime >= nextTick)
            {
                nextTick = Time.unscaledTime + 0.25f;
                if (St.Unlimited && ps != null) TopUp(ps, false);
            }
            if (St.Any && Time.unscaledTime >= nextAch)
            {
                nextAch = Time.unscaledTime + 0.5f;
                try { GameState gs = Services.GameState; if (gs != null && !gs.IsNoAchievement) gs.IsNoAchievement = true; } catch { }
            }
        }

        // ---- actions ----
        void AddMoney(NEONPlayerState ps)
        {
            if (ps == null) { Say("Add money: start a run first"); return; }
            try
            {
                int before = ps.attrs.i("Coin");
                ps.AddCoin(cAddMoney.Value);
                int after = ps.attrs.i("Coin");
                MarkNoAch();
                Say("Coins +" + (after - before) + " (now " + after + ")");
            }
            catch (Exception e) { Logger.LogWarning("AddMoney: " + e.Message); }
        }

        void Heal(NEONPlayerState ps)
        {
            if (ps == null) { Say("Heal: start a run first"); return; }
            try
            {
                Hearts h = UnityEngine.Object.FindObjectOfType<Hearts>();
                if (h == null) { Say("Heal: no player found"); return; }
                h.currentHearts = h.maxHearts;   // hearts only: crystal hearts are never created out of nothing
                ps.RefreshTopLeftUi();
                MarkNoAch();
                Say("Hearts refilled");
            }
            catch (Exception e) { Logger.LogWarning("Heal: " + e.Message); }
        }

        static void MarkNoAch()
        {
            try { GameState gs = Services.GameState; if (gs != null && !gs.IsNoAchievement) gs.IsNoAchievement = true; } catch { }
        }

        static void TopUp(NEONPlayerState ps, bool full)
        {
            try
            {
                Attri a = ps.attrs;
                int maxCoin = a.i("MaxCoin"), maxKey = a.i("MaxKey");
                if (a.i("Coin") < maxCoin) a.Set("Coin", maxCoin);
                if (a.i("Key") < maxKey) a.Set("Key", maxKey);
                if (a.i("DefaultBomb") < 3) a.Set("DefaultBomb", Math.Min(3, Math.Max(3, a.i("MaxBomb"))));
                if (full) { ps.RefreshTopLeftUi(); }
            }
            catch (Exception e) { TrainerPlugin.Log("TopUp: " + e.Message); }
        }

        void Dump(NEONPlayerState ps)
        {
            try
            {
                if (ps == null) { Logger.LogInfo("DUMP no player state"); return; }
                Attri a = ps.attrs;
                PlayerActor pl = UnityEngine.Object.FindObjectOfType<PlayerActor>();
                Vector3 pp = pl != null ? pl.transform.position : Vector3.zero;
                Logger.LogInfo("DUMP pos=(" + pp.x.ToString("0.00") + "," + pp.y.ToString("0.00") + ") airJumps=" + P_Jump.AirJumps + " coin=" + a.i("Coin") + "/" + a.i("MaxCoin") + " key=" + a.i("Key") + " bomb=" + a.i("DefaultBomb") +
                    " hearts=" + a.i("CurrentHearts") + "/" + a.i("MaxHearts") + " shields=" + a.i("CurrentShields") + "/" + a.i("MaxShields") +
                    " speed=" + a.Get("FinalMoveSpeed") + " jumpLimit=" + a.Get("FinalMultipleJumpCountLimit") + " jumpCount=" + a.i("multipleJumpCount") +
                    " noAch=" + Services.GameState.IsNoAchievement +
                    " God=" + St.God + " Unl=" + St.Unlimited + " Jump=" + St.Jump + " Speed=" + St.Speed + " Map=" + St.Map + " OneHit=" + St.OneHit);
            }
            catch (Exception e) { Logger.LogWarning("Dump: " + e.Message); }
        }

        // ---- overlay ----
        void InitGui()
        {
            bg = new Texture2D(1, 1); bg.SetPixel(0, 0, new Color(0f, 0f, 0f, 0.72f)); bg.Apply();
            sTitle = new GUIStyle(GUI.skin.label); sTitle.fontSize = 15; sTitle.fontStyle = FontStyle.Bold; sTitle.normal.textColor = new Color(0.4f, 0.95f, 1f);
            sLine = new GUIStyle(GUI.skin.label); sLine.fontSize = 13; sLine.normal.textColor = Color.white;
            sOn = new GUIStyle(sLine); sOn.fontStyle = FontStyle.Bold; sOn.normal.textColor = new Color(0.35f, 1f, 0.45f);
            sOff = new GUIStyle(sLine); sOff.normal.textColor = new Color(0.7f, 0.7f, 0.7f);
            sToast = new GUIStyle(sLine); sToast.fontSize = 15; sToast.fontStyle = FontStyle.Bold; sToast.normal.textColor = new Color(1f, 0.9f, 0.3f);
        }

        void Row(ref float y, KeyCode k, string name, bool on)
        {
            GUI.Label(new Rect(18, y, 70, 20), k.ToString(), sLine);
            GUI.Label(new Rect(70, y, 190, 20), name, sLine);
            GUI.Label(new Rect(262, y, 50, 20), on ? "ON" : "OFF", on ? sOn : sOff);
            y += 20;
        }

        void OnGUI()
        {
            if (sTitle == null) InitGui();
            if (Time.unscaledTime < toastUntil) GUI.Label(new Rect(18, Screen.height - 110, 600, 30), toast, sToast);
            if (!show) return;
            float h = 12 + 24 + 9 * 20 + 26;
            GUI.DrawTexture(new Rect(10, 10, 310, h), bg);
            float y = 14;
            GUI.Label(new Rect(18, y, 300, 22), "NEON ABYSS TRAINER", sTitle); y += 24;
            Row(ref y, kGod.Value, "God mode", St.God);
            Row(ref y, kAddMoney.Value, "Add " + cAddMoney.Value + " coins", false);
            Row(ref y, kUnlimited.Value, "Unlimited money + items", St.Unlimited);
            Row(ref y, kJump.Value, "Unlimited jump", St.Jump);
            Row(ref y, kSpeed.Value, "Move speed x" + St.SpeedMult.ToString("0.#"), St.Speed);
            Row(ref y, kMap.Value, "Show all on map", St.Map);
            Row(ref y, kHeal.Value, "Heal", false);
            Row(ref y, kOneHit.Value, "One-hit kill", St.OneHit);
            Row(ref y, kMenu.Value, "Hide / show menu", show);
            GUI.Label(new Rect(18, y + 2, 300, 20), St.Any ? "Achievements OFF while a feature is on" : "Single-player only", sOff);
        }
    }

    // ---------- patches ----------
    [HarmonyPatch(typeof(Hearts), "DeductHP")]
    static class P_God
    {
        static bool Prefix(ref bool __result)
        {
            if (St.God) { __result = false; return false; }
            return true;
        }
    }

    [HarmonyPatch(typeof(Killable), "TakeDamage")]
    static class P_OneHit
    {
        static void Prefix(Killable __instance, ref DamageInfo damage)
        {
            if (!St.OneHit || __instance is Hearts) return;
            if ((damage.targetFilter & Factions.Player) == 0 && (damage.targetFilter & Factions.Monster) != 0 && damage.damage > 0f)
            {
                if (St.OneHitHits++ < 10) TrainerPlugin.Log("one-hit: " + __instance.GetType().Name + " damage " + damage.damage.ToString("0.#") + " -> 99999");
                damage.damage = Mathf.Max(damage.damage, 99999f);
            }
        }
    }

    [HarmonyPatch(typeof(NEONPlayerState), "UseCoin")]
    static class P_UseCoin { static bool Prefix() { return !St.Unlimited; } }

    [HarmonyPatch(typeof(NEONPlayerState), "UseKey")]
    static class P_UseKey { static bool Prefix() { return !St.Unlimited; } }

    [HarmonyPatch(typeof(NEONPlayerState), "CostShield")]
    static class P_CostShield { static bool Prefix() { return !St.Unlimited; } }

    [HarmonyPatch(typeof(Gun), "UseBomb")]
    static class P_UseBomb
    {
        static void Prefix(Gun __instance, ref int __state)
        {
            __state = -1;
            if (!St.Unlimited) return;
            try
            {
                Attri a = St.PlayerAttrs; if (a == null) return;
                __state = a.i("DefaultBomb");
                if (__state < 3) a.Set("DefaultBomb", 3);
            }
            catch { }
        }
        static void Postfix(int __state)
        {
            if (!St.Unlimited || __state < 0) return;
            try { Attri a = St.PlayerAttrs; if (a != null) a.Set("DefaultBomb", Math.Max(__state, 3)); } catch { }
        }
    }

    [HarmonyPatch(typeof(Attri), "Get", new Type[] { typeof(string) })]
    static class P_Stats
    {
        static void Postfix(Attri __instance, string key, ref double __result)
        {
            if (!(St.Speed || St.Jump)) return;
            if (!object.ReferenceEquals(__instance, St.PlayerAttrs)) return;
            if (St.Speed && key == "FinalMoveSpeed") __result *= St.SpeedMult;
            else if (St.Jump && key == "FinalMultipleJumpCountLimit" && __result < 2.0) __result = 2.0;
        }
    }

    // each unlimited jump: clear the jump counter so the next press is allowed
    [HarmonyPatch(typeof(PlayerActor), "MultipleJump")]
    static class P_Jump
    {
        public static int AirJumps;
        static void Prefix(PlayerActor __instance)
        {
            if (St.Jump) { try { __instance.multipleJumpCount = 0; } catch { } }
        }
        static void Postfix(PlayerActor __instance)
        {
            // original sets the counter to 2 after a real air jump
            if (St.Jump && __instance.multipleJumpCount > 0)
            {
                AirJumps++;
                if (AirJumps <= 40) TrainerPlugin.Log("air jump #" + AirJumps + " y=" + __instance.transform.position.y.ToString("0.00"));
            }
        }
    }

    static class MapPatch
    {
        public static void Reveal()
        {
            try
            {
                MapManager m = MapManager.Instance;
                if (m == null || !m.constructed || Level.Instance == null) return;
                m.RefreshRoomOnlyBg();
                m.RefreshRoomOnlyIcon(false);
                if (St.MapReveals++ < 10) TrainerPlugin.Log("map reveal #" + St.MapReveals + " rooms=" + Level.Instance.rooms.Count);
            }
            catch (Exception e) { TrainerPlugin.Log("Map reveal: " + e.Message); }
        }
    }

    [HarmonyPatch(typeof(MapManager), "PlayerInMoveEventHandler")]
    static class P_MapRoom
    {
        static void Postfix() { if (St.Map) MapPatch.Reveal(); }
    }

    [HarmonyPatch(typeof(MapManager), "ConstructMinimap")]
    static class P_MapBuilt
    {
        static void Postfix() { if (St.Map) MapPatch.Reveal(); }
    }
}
