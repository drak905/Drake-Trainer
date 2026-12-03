// Enter the Gungeon 2.1.9 offline trainer. BepInEx 5 + Harmony plugin, net35 / C# 5.
// No game file is edited. Single-player use only.
using System;
using System.Collections.Generic;
using System.Reflection;
using BepInEx;
using BepInEx.Configuration;
using HarmonyLib;
using UnityEngine;

namespace EtGTrainerMod
{
    [BepInPlugin("com.drake.etg.trainer", "Enter the Gungeon Trainer", "1.0.0")]
    public class EtGTrainer : BaseUnityPlugin
    {
        // ---- feature switches (read by the Harmony patches) ----
        public static bool God, UnlimitedStuff, RollChain, Speed2x, RevealMap, OneHit;
        public static float SpeedFactor = 2f;
        static int s_currencyInit;           // > 0 while PlayerConsumables.Initialize runs (it may reset casings)

        ConfigEntry<bool> cfgShowMenu;
        ConfigEntry<int> cfgCasings, cfgCredits, cfgKeyFloor;
        ConfigEntry<float> cfgSpeed;
        bool showMenu = true;
        string toast = ""; float toastUntil;
        float revealNext; int revealDungeonId;
        static FieldInfo fiIsPlayer;
        const string OverrideKey = "etgtrainer";

        void Awake()
        {
            cfgShowMenu = Config.Bind("General", "ShowMenuAtStart", true, "Show the overlay menu when the game starts (F8 toggles).");
            cfgCasings = Config.Bind("General", "AddCasings", 500, "Casings added by F2.");
            cfgCredits = Config.Bind("General", "AddCredits", 100, "Hegemony Credits added by F10 (saved permanently).");
            cfgSpeed = Config.Bind("General", "SpeedMultiplier", 2f, "Move speed multiplier for F5.");
            cfgKeyFloor = Config.Bind("General", "KeyFloor", 99, "Keys shown while F3 is on.");
            Log = Logger;
            showMenu = cfgShowMenu.Value;
            SpeedFactor = cfgSpeed.Value;
            fiIsPlayer = AccessTools.Field(typeof(HealthHaver), "isPlayerCharacter");
            try
            {
                var h = new Harmony("com.drake.etg.trainer");
                Patch(h, AccessTools.Method(typeof(HealthHaver), "ApplyDamageDirectional"), "DamagePrefix", null);
                Patch(h, AccessTools.PropertySetter(typeof(PlayerConsumables), "Currency"), "CurrencyPrefix", null);
                Patch(h, AccessTools.PropertySetter(typeof(PlayerConsumables), "KeyBullets"), "KeysPrefix", null);
                Patch(h, AccessTools.Method(typeof(PlayerConsumables), "Initialize"), "InitPrefix", "InitPostfix");
                Patch(h, AccessTools.PropertySetter(typeof(PlayerController), "Blanks"), "BlanksPrefix", null);
                Patch(h, AccessTools.Method(typeof(PlayerController), "CheckDodgeRollDepth"), null, "RollDepthPostfix");
                Patch(h, AccessTools.PropertyGetter(typeof(PlayerStats), "MovementSpeed"), null, "SpeedPostfix");
                Logger.LogInfo("EtG Trainer 1.0.0 ready: F1 god, F2 +casings, F3 unlimited, F4 roll chain, F5 speed, F6 map, F7 heal, F8 menu, F9 one-hit, F10 +credits");
            }
            catch (Exception e) { Logger.LogError("patch failed: " + e); }
        }

        void Patch(Harmony h, MethodBase target, string prefix, string postfix)
        {
            if (target == null) { Logger.LogError("target not found for " + prefix + postfix); return; }
            HarmonyMethod pre = prefix == null ? null : new HarmonyMethod(typeof(EtGTrainer).GetMethod(prefix, BindingFlags.Static | BindingFlags.Public));
            HarmonyMethod post = postfix == null ? null : new HarmonyMethod(typeof(EtGTrainer).GetMethod(postfix, BindingFlags.Static | BindingFlags.Public));
            h.Patch(target, pre, post, null);
        }

        // ---------------- patches ----------------
        static int s_blocked, s_oneHit;
        public static bool DamagePrefix(HealthHaver __instance, ref float damage, string damageSource)
        {
            try
            {
                bool player = fiIsPlayer != null && (bool)fiIsPlayer.GetValue(__instance);
                if (player)
                {
                    if (God)
                    {
                        if (++s_blocked <= 25) Log.LogInfo("god: blocked " + damage + " damage from '" + damageSource + "' (#" + s_blocked + ")");
                        return false;
                    }
                }
                else if (OneHit && damage > 0f && damage < 99999f)
                {
                    if (++s_oneHit <= 10) Log.LogInfo("one-hit: " + damage + " -> 100000 on " + __instance.name);
                    damage = 100000f;
                }
            }
            catch { }
            return true;
        }
        static BepInEx.Logging.ManualLogSource Log;
        public static void CurrencyPrefix(PlayerConsumables __instance, ref int value)
        {
            if (UnlimitedStuff && s_currencyInit == 0 && value < __instance.Currency) value = __instance.Currency;
        }
        public static void KeysPrefix(PlayerConsumables __instance, ref int value)
        {
            if (UnlimitedStuff && value < __instance.KeyBullets) value = __instance.KeyBullets;
        }
        public static void InitPrefix() { s_currencyInit++; }
        public static void InitPostfix() { s_currencyInit--; }
        public static void BlanksPrefix(PlayerController __instance, ref int value)
        {
            if (UnlimitedStuff && value < __instance.Blanks) value = __instance.Blanks;
        }
        public static void RollDepthPostfix(PlayerController __instance, ref bool __result)
        {
            if (RollChain && !__result && !__instance.DodgeRollIsBlink) __result = true;
        }
        public static void SpeedPostfix(ref float __result)
        {
            if (Speed2x) __result *= SpeedFactor;
        }

        // ---------------- keys and per-frame work ----------------
        void Update()
        {
            try
            {
                if (Input.GetKeyDown(KeyCode.F1)) { God = !God; Say("God mode " + OnOff(God)); }
                if (Input.GetKeyDown(KeyCode.F2)) AddCasings();
                if (Input.GetKeyDown(KeyCode.F3)) { UnlimitedStuff = !UnlimitedStuff; Say("Unlimited casings/keys/blanks/ammo " + OnOff(UnlimitedStuff)); if (UnlimitedStuff) ApplyUnlimited(true); else OffUnlimited(); }
                if (Input.GetKeyDown(KeyCode.F4)) { RollChain = !RollChain; Say("Unlimited dodge-roll chain " + OnOff(RollChain)); }
                if (Input.GetKeyDown(KeyCode.F5)) { Speed2x = !Speed2x; Say("Move speed x" + SpeedFactor + " " + OnOff(Speed2x)); RecalcStats(); }
                if (Input.GetKeyDown(KeyCode.F6)) { RevealMap = !RevealMap; Say("Reveal map " + OnOff(RevealMap)); revealNext = 0f; revealDungeonId = 0; }
                if (Input.GetKeyDown(KeyCode.F7)) Heal();
                if (Input.GetKeyDown(KeyCode.F8)) { showMenu = !showMenu; }
                if (Input.GetKeyDown(KeyCode.F9)) { OneHit = !OneHit; Say("One-hit kill " + OnOff(OneHit)); }
                if (Input.GetKeyDown(KeyCode.F10)) AddCredits();
                if (UnlimitedStuff) ApplyUnlimited(false);
                if (RevealMap) TickReveal();
            }
            catch (Exception e) { Logger.LogError("Update: " + e); }
        }

        static string OnOff(bool b) { return b ? "ON" : "OFF"; }
        void Say(string s) { toast = s; toastUntil = Time.realtimeSinceStartup + 4f; Logger.LogInfo(s); }

        static List<PlayerController> Players()
        {
            var list = new List<PlayerController>();
            if (!GameManager.HasInstance) return list;
            PlayerController[] all = GameManager.Instance.AllPlayers;
            if (all == null) return list;
            for (int i = 0; i < all.Length; i++) if (all[i]) list.Add(all[i]);
            return list;
        }

        // distinct PlayerConsumables objects (co-op players may share one)
        static List<PlayerConsumables> Wallets()
        {
            var w = new List<PlayerConsumables>();
            foreach (PlayerController p in Players())
                if (p.carriedConsumables != null && !w.Contains(p.carriedConsumables)) w.Add(p.carriedConsumables);
            return w;
        }

        void AddCasings()
        {
            List<PlayerConsumables> w = Wallets();
            if (w.Count == 0) { Say("No player yet (start a run first)"); return; }
            foreach (PlayerConsumables c in w) c.Currency += cfgCasings.Value;
            Say("+" + cfgCasings.Value + " casings");
        }

        void AddCredits()
        {
            if (!GameStatsManager.HasInstance) { Say("No save loaded yet"); return; }
            float before = GameStatsManager.Instance.GetPlayerStatValue(TrackedStats.META_CURRENCY);
            GameStatsManager.Instance.RegisterStatChange(TrackedStats.META_CURRENCY, (float)cfgCredits.Value);
            float after = GameStatsManager.Instance.GetPlayerStatValue(TrackedStats.META_CURRENCY);
            Say("+" + cfgCredits.Value + " Hegemony Credits (saved permanently): " + before + " -> " + after);
        }

        void ApplyUnlimited(bool announce)
        {
            foreach (PlayerController p in Players())
            {
                p.InfiniteAmmo.AddOverride(OverrideKey, null);   // the game's own infinite-ammo switch
                if (p.carriedConsumables != null)
                {
                    if (p.carriedConsumables.Currency < 999) p.carriedConsumables.Currency = 999;   // the setter below never lets it drop
                    p.carriedConsumables.InfiniteKeys = true;
                    if (p.carriedConsumables.KeyBullets < cfgKeyFloor.Value) p.carriedConsumables.KeyBullets = cfgKeyFloor.Value;
                }
                if (p.Blanks < 2) p.Blanks = 2;
            }
        }

        void OffUnlimited()
        {
            foreach (PlayerController p in Players())
            {
                p.InfiniteAmmo.RemoveOverride(OverrideKey);
                if (p.carriedConsumables != null) p.carriedConsumables.InfiniteKeys = false;
            }
        }

        void RecalcStats()
        {
            foreach (PlayerController p in Players()) { try { p.stats.RecalculateStats(p, false, false); } catch { } }
        }

        void Heal()
        {
            int n = 0;
            foreach (PlayerController p in Players())
            {
                if (p.healthHaver == null || p.IsGhost) continue;
                p.healthHaver.FullHeal();
                if (p.healthHaver.Armor < 6f) p.healthHaver.Armor = 6f;
                n++;
            }
            Say(n > 0 ? "Healed: hearts full, armor 6" : "No player yet (start a run first)");
        }

        void TickReveal()
        {
            if (Time.realtimeSinceStartup < revealNext) return;
            revealNext = Time.realtimeSinceStartup + 15f;
            if (!GameManager.HasInstance || !Minimap.HasInstance) return;
            if (GameManager.Instance.Dungeon == null || GameManager.Instance.IsLoadingLevel || GameManager.Instance.PrimaryPlayer == null) return;
            if (GameManager.Instance.Dungeon.data == null || GameManager.Instance.Dungeon.data.rooms == null) return;
            int id = GameManager.Instance.Dungeon.GetInstanceID();
            if (id != revealDungeonId) { revealDungeonId = id; revealNext = Time.realtimeSinceStartup + 1.5f; return; } // give a new floor a moment
            Minimap.Instance.RevealAllRooms(true);
            Logger.LogInfo("map reveal rooms=" + GameManager.Instance.Dungeon.data.rooms.Count);
        }

        // ---------------- overlay ----------------
        void OnGUI()
        {
            if (!showMenu && Time.realtimeSinceStartup > toastUntil) return;
            float s = Mathf.Max(1f, Screen.height / 720f);
            GUI.matrix = Matrix4x4.TRS(Vector3.zero, Quaternion.identity, new Vector3(s, s, 1f));
            GUI.depth = -1000;
            if (showMenu)
            {
                string[] names = { "F1  God mode", "F2  +casings (press)", "F3  Unlimited casings/keys/blanks/ammo", "F4  Unlimited dodge-roll chain", "F5  Move speed x2", "F6  Reveal map", "F7  Heal hearts + armor (press)", "F9  One-hit kill", "F10 +100 Hegemony Credits (press, permanent)" };
                bool?[] st = { God, (bool?)null, UnlimitedStuff, RollChain, Speed2x, RevealMap, (bool?)null, OneHit, (bool?)null };
                GUI.color = new Color(0f, 0f, 0f, 0.65f);
                float x0 = 6f;
                float y0 = Screen.height / s * 0.36f;   // below the game's own HUD (hearts, keys) in the top-left corner
                GUI.DrawTexture(new Rect(x0, y0, 330, 24 + names.Length * 18 + 22), Texture2D.whiteTexture);
                GUI.color = Color.white;
                GUI.Label(new Rect(x0 + 6, y0 + 2, 320, 20), "ETG TRAINER  (F8 hide)");
                for (int i = 0; i < names.Length; i++)
                {
                    string tag = st[i].HasValue ? (st[i].Value ? "  [ON]" : "  [off]") : "";
                    GUI.color = (st[i].HasValue && st[i].Value) ? new Color(0.4f, 1f, 0.4f) : Color.white;
                    GUI.Label(new Rect(x0 + 6, y0 + 22 + i * 18, 320, 20), names[i] + tag);
                }
                GUI.color = new Color(1f, 0.85f, 0.4f);
                GUI.Label(new Rect(x0 + 6, y0 + 22 + names.Length * 18, 320, 20), "Single-player only. Stats are saved.");
                GUI.color = Color.white;
            }
            if (Time.realtimeSinceStartup <= toastUntil)
            {
                GUI.color = Color.black; GUI.Label(new Rect(12, Screen.height / s - 38, 700, 24), toast);
                GUI.color = Color.white; GUI.Label(new Rect(11, Screen.height / s - 39, 700, 24), toast);
            }
        }

        void OnDestroy() { try { OffUnlimited(); } catch { } }
    }
}
