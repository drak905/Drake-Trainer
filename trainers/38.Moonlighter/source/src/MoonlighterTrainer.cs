// Moonlighter (GOG, Unity 2019.2.7f2 Mono x64) offline trainer. BepInEx 5 + Harmony plugin, C# 5.
// No game file is edited. Single-player use only.
// The game's own debug panel is never switched on (it holds a save-wipe shortcut).
using System;
using System.Collections.Generic;
using System.Reflection;
using BepInEx;
using BepInEx.Configuration;
using HarmonyLib;
using UnityEngine;

namespace MoonlighterTrainerMod
{
    [BepInPlugin("com.drake.moonlighter.trainer", "Moonlighter Trainer", "1.0.0")]
    public class MoonlighterTrainer : BaseUnityPlugin
    {
        // ---- feature switches (read by the Harmony patches) ----
        public static bool God, GodBlock, UnlimitedGold, RollHoles, Speed2x, AutoMap, Potions;
        static BepInEx.Logging.ManualLogSource Log;

        ConfigEntry<bool> cfgShowMenu;
        ConfigEntry<string> cfgLang, cfgGodStyle, cfgGiveItem;
        ConfigEntry<int> cfgGold;
        ConfigEntry<float> cfgSpeed;

        bool showMenu = true, vi;
        float speedFactor = 2f;
        string toast = ""; float toastUntil;
        HeroMerchant will; float nextFind, nextMap, nextEquip;
        MethodInfo miReveal;
        bool wasSpeed;

        void Awake()
        {
            Log = Logger;
            cfgShowMenu = Config.Bind("General", "ShowMenuAtStart", true, "Show the overlay menu when the game starts (F9 toggles).");
            cfgLang = Config.Bind("General", "MenuLanguage", "en", "Menu language: en or vi (F11 switches).");
            cfgGodStyle = Config.Bind("General", "GodModeStyle", "game", "game = the game's own god mode (invincible + flying). block = only block damage (no wall clipping).");
            cfgGold = Config.Bind("General", "AddGold", 100000, "Gold added by F2. Gold of 5,000 / 50,000 / 100,000 / 1,000,000 unlocks the gold achievements in the save.");
            cfgSpeed = Config.Bind("General", "SpeedMultiplier", 2f, "Move speed multiplier for F5.");
            cfgGiveItem = Config.Bind("General", "GiveItemName", "HP Potion IV", "Item (exact game name) that F12 gives as a full stack.");
            showMenu = cfgShowMenu.Value;
            vi = cfgLang.Value == "vi";
            speedFactor = cfgSpeed.Value;
            GodBlock = cfgGodStyle.Value == "block";
            miReveal = typeof(MinimapPanel).GetMethod("Reveal", BindingFlags.Instance | BindingFlags.NonPublic | BindingFlags.Public);
            try
            {
                var h = new Harmony("com.drake.moonlighter.trainer");
                Patch(h, AccessTools.Method(typeof(HeroMerchant), "addGold"), "GoldPrefix", null);
                Patch(h, AccessTools.Method(typeof(HeroMerchant), "AddSlimeCoins"), "SlimePrefix", null);
                Patch(h, AccessTools.Method(typeof(HeroMerchant), "DealDamageToPlayer"), "DamagePrefix", null);
                Patch(h, AccessTools.Method(typeof(Ability), "UseAbility"), null, "AbilityPostfix");
                Patch(h, AccessTools.Method(typeof(HeroMerchantController), "PlayFallAnimation"), "FallPrefix", null);
                Logger.LogInfo("Moonlighter Trainer 1.0.0 ready: F1 god, F2 +gold, F3 unlimited gold, F4 roll/holes, F5 speed, F6 automap, F7 heal, F8 potions, F9 menu, F10 floor end, F11 language, F12 give item");
            }
            catch (Exception e) { Logger.LogError("patch failed: " + e); }
        }

        void Patch(Harmony h, MethodBase target, string prefix, string postfix)
        {
            if (target == null) { Logger.LogError("target not found for " + prefix + postfix); return; }
            HarmonyMethod pre = prefix == null ? null : new HarmonyMethod(typeof(MoonlighterTrainer).GetMethod(prefix, BindingFlags.Static | BindingFlags.Public));
            HarmonyMethod post = postfix == null ? null : new HarmonyMethod(typeof(MoonlighterTrainer).GetMethod(postfix, BindingFlags.Static | BindingFlags.Public));
            h.Patch(target, pre, post, null);
        }

        // ---------------- patches ----------------
        static int s_blocked, s_goldKept, s_falls, s_reassert;
        public static bool GoldPrefix(int amount)
        {
            if (UnlimitedGold && amount < 0)
            {
                if (++s_goldKept <= 10) Log.LogInfo("unlimited gold: kept " + (-amount) + " gold (#" + s_goldKept + ")");
                return false;
            }
            return true;
        }
        public static bool SlimePrefix(int amount) { return !(UnlimitedGold && amount < 0); }
        public static bool DamagePrefix(HeroMerchant __instance, float attackStrength, string damageSource)
        {
            if (God && !GodBlock && __instance != null && __instance.heroMerchantStats != null && (bool)__instance.heroMerchantStats.currentHealth.variableStat)
            {
                __instance.heroMerchantStats.currentHealth.variableStat = false;   // a short invincibility timer ended: keep the game's god mode really invincible
                if (++s_reassert <= 10) Log.LogInfo("god: invincible flag was off, set again before a hit (#" + s_reassert + ")");
            }
            if (God && GodBlock)
            {
                if (++s_blocked <= 10) Log.LogInfo("god(block): blocked " + attackStrength + " damage from '" + damageSource + "' (#" + s_blocked + ")");
                return false;
            }
            return true;
        }
        // roll "unlimited": the ability is usable again at once
        public static void AbilityPostfix(Ability __instance)
        {
            if (RollHoles && __instance != null) { __instance.CancelInvoke("MakeAbilityAvailable"); __instance.MakeAbilityAvailable(); }
        }
        // no hole fall: the fall animation (and the fall damage and teleport that follow it) never starts
        public static bool FallPrefix()
        {
            if (RollHoles)
            {
                if (++s_falls <= 5) Log.LogInfo("no hole fall: fall skipped (#" + s_falls + ")");
                return false;
            }
            return true;
        }

        // ---------------- keys and per-frame work ----------------
        void Update()
        {
            try
            {
                if (Input.GetKeyDown(KeyCode.F1)) ToggleGod();
                if (Input.GetKeyDown(KeyCode.F2)) AddGold();
                if (Input.GetKeyDown(KeyCode.F3)) { UnlimitedGold = !UnlimitedGold; Say(T("Unlimited gold ", "Vàng vô hạn ") + OnOff(UnlimitedGold)); }
                if (Input.GetKeyDown(KeyCode.F4)) { RollHoles = !RollHoles; Say(T("No roll cooldown + no hole fall ", "Lăn không hồi chiêu + không rơi hố ") + OnOff(RollHoles)); if (RollHoles) MakeRollReady(); }
                if (Input.GetKeyDown(KeyCode.F5)) { Speed2x = !Speed2x; Say(T("Move speed x", "Tốc độ chạy x") + speedFactor + " " + OnOff(Speed2x)); }
                if (Input.GetKeyDown(KeyCode.F6)) { AutoMap = !AutoMap; Say(T("Automap ", "Tự mở bản đồ ") + OnOff(AutoMap)); nextMap = 0f; }
                if (Input.GetKeyDown(KeyCode.F7)) Heal();
                if (Input.GetKeyDown(KeyCode.F8)) { Potions = !Potions; Say(T("Unlimited potions ", "Thuốc vô hạn ") + OnOff(Potions)); }
                if (Input.GetKeyDown(KeyCode.F9)) showMenu = !showMenu;
                if (Input.GetKeyDown(KeyCode.F10)) TeleportEnd();
                if (Input.GetKeyDown(KeyCode.F11)) { vi = !vi; cfgLang.Value = vi ? "vi" : "en"; Say(vi ? "Menu: Tiếng Việt" : "Menu: English"); }
                if (Input.GetKeyDown(KeyCode.F12)) GiveItem();
                Tick();
            }
            catch (Exception e) { Logger.LogError("Update: " + e); }
        }

        string T(string en, string vn) { return vi ? vn : en; }
        static string OnOff(bool b) { return b ? "ON" : "OFF"; }
        void Say(string s) { toast = s; toastUntil = Time.realtimeSinceStartup + 4f; Logger.LogInfo(s); }

        HeroMerchant Will()
        {
            if (will != null) return will;
            if (Time.realtimeSinceStartup < nextFind) return null;
            nextFind = Time.realtimeSinceStartup + 0.5f;   // FindObjectOfType is slow: look twice a second at most
            will = (HeroMerchant)UnityEngine.Object.FindObjectOfType(typeof(HeroMerchant));
            return will;
        }

        void Tick()
        {
            HeroMerchant w = Will();
            if (w == null || w.heroMerchantStats == null || w.heroMerchantController == null) return;
            HeroMerchantStats st = w.heroMerchantStats;
            // god mode (game style): the game's own switch; re-assert "invincible" because short invincibility timers end with SetVencible()
            if (God && !GodBlock)
            {
                if (!w.IsGodModeEnabled()) w.SetGodMode();
                else if ((bool)st.currentHealth.variableStat) { st.currentHealth.variableStat = false; if (++s_reassert <= 10) Log.LogInfo("god: invincible flag set again (#" + s_reassert + ")"); }
            }
            // speed: the speed stat is clamped at 250, so scale the speed the controller really moves with
            if (Speed2x)
            {
                w.heroMerchantController.currentPlayerMoveSpeed = (float)st.speed.Value * speedFactor;
                wasSpeed = true;
            }
            else if (wasSpeed) { w.heroMerchantController.currentPlayerMoveSpeed = (float)st.speed.Value; wasSpeed = false; }
            if (Potions) FillPotion(w, false);
            if (AutoMap && Time.realtimeSinceStartup >= nextMap)
            {
                nextMap = Time.realtimeSinceStartup + 8f;
                RevealMap();
            }
        }

        void ToggleGod()
        {
            God = !God;
            HeroMerchant w = Will();
            if (God)
            {
                if (w != null && !GodBlock) w.SetGodMode();
                Say(T("God mode ON", "Bất tử BẬT") + (GodBlock ? " (block)" : ""));
            }
            else
            {
                if (w != null && w.IsGodModeEnabled()) w.SetNormalMode();
                Say(T("God mode OFF", "Bất tử TẮT"));
            }
        }

        void AddGold()
        {
            HeroMerchant w = Will();
            if (w == null) { Say(T("No player yet (load a save first)", "Chưa có nhân vật (hãy vào game trước)")); return; }
            int before = w.GetCurrentGold();
            w.addGold(cfgGold.Value);
            Say("+" + cfgGold.Value + T(" gold: ", " vàng: ") + before + " -> " + w.GetCurrentGold());
        }

        void MakeRollReady()
        {
            HeroMerchant w = Will();
            if (w == null || w.heroMerchantController == null || w.heroMerchantController.currentEquipedAbility == null) return;
            Ability a = w.heroMerchantController.currentEquipedAbility;
            a.CancelInvoke("MakeAbilityAvailable"); a.MakeAbilityAvailable();
        }

        void Heal()
        {
            HeroMerchant w = Will();
            if (w == null || w.heroMerchantStats == null) { Say(T("No player yet (load a save first)", "Chưa có nhân vật (hãy vào game trước)")); return; }
            if ((bool)w.heroMerchantStats.isDead) { Say(T("Dead: cannot heal", "Đã chết: không hồi máu được")); return; }
            w.heroMerchantStats.RecoverAllHealth();
            Say(T("Healed to full", "Đã hồi đầy máu"));
        }

        // keep the equipped potion stack full (never blocks item removal elsewhere)
        void FillPotion(HeroMerchant w, bool announce)
        {
            if (w.heroMerchantInventory == null) return;
            ItemStack p = w.heroMerchantInventory.GetEquippedItemByType(HeroMerchantInventory.EquipmentSlot.Potion);
            if (p == null)
            {
                // none equipped: equip the first potion found in the bag (at most once a second)
                if (Time.realtimeSinceStartup < nextEquip) return;
                nextEquip = Time.realtimeSinceStartup + 1f;
                HeroMerchantInventory inv = w.heroMerchantInventory;
                for (int i = 0; inv.slots != null && i < inv.slots.Length; i++)
                {
                    ItemStack s = inv.slots[i] != null ? inv.slots[i].item : null;
                    if (s != null && s.master != null && inv.GetEquipmentSlotsByItem(s.master).Contains(HeroMerchantInventory.EquipmentSlot.Potion))
                    {
                        if (inv.Equip(i)) { Logger.LogInfo("potions: equipped " + s.master.name); }
                        break;
                    }
                }
                return;
            }
            int max = p.MaxStack;
            if (max > 1 && p.Quantity < max) p.Quantity = max;
        }

        void GiveItem()
        {
            HeroMerchant w = Will();
            if (w == null) { Say(T("No player yet (load a save first)", "Chưa có nhân vật (hãy vào game trước)")); return; }
            string name = cfgGiveItem.Value;
            if (ItemDatabase.GetItemByName(name, GameManager.Instance.GetCurrentGamePlusLevel()) == null) { Say(T("Unknown item: ", "Không có vật phẩm: ") + name); return; }
            HUDDebug.GiveItemToWill(name, true);
            Say(T("Gave a full stack: ", "Đã thêm một chồng đầy: ") + name);
        }

        void RevealMap()
        {
            try
            {
                if (DungeonManager.Instance == null || HUDManager.Instance == null || HUDManager.Instance.minimap == null || miReveal == null) return;
                if (DungeonManager.Instance.dungeonRooms == null || DungeonManager.Instance.dungeonRooms.Count == 0) return;
                miReveal.Invoke(HUDManager.Instance.minimap, null);
                Logger.LogInfo("automap: rooms=" + DungeonManager.Instance.dungeonRooms.Count);
            }
            catch (Exception e) { Logger.LogWarning("automap: " + e.Message); }
        }

        void TeleportEnd()
        {
            HeroMerchant w = Will();
            if (w == null || DungeonManager.Instance == null || DungeonManager.Instance.currentDungeonRoom == null) { Say(T("Only inside a dungeon", "Chỉ dùng được trong hầm ngục")); return; }
            if (!FloorEndReachable()) { Say(T("This floor has no exit to go to", "Tầng này không có lối ra để tới")); return; }
            try { w.TeleportToFloorEnd(); Say(T("Teleported to the floor end", "Đã dịch chuyển tới cuối tầng")); }
            catch (Exception e) { Say(T("Teleport failed", "Dịch chuyển thất bại")); Logger.LogWarning("teleport: " + e.Message); }
        }

        // the game's TeleportToFloorEnd leaves the current room before it looks for the exit, so check the exit first (tutorial floors have none)
        static bool FloorEndReachable()
        {
            DungeonManager d = DungeonManager.Instance;
            if (d == null) return false;
            if (d.bossRoom != null)
            {
                DungeonDoor door = d.bossRoom.roomDoors.Find(delegate(DungeonDoor x) { return x; });
                return door != null && door.destinationRoom != null && door.playerEnterDestinyRoomPoint != null;
            }
            NextLevelDoor nl = d.GetComponentInChildren<NextLevelDoor>(true);
            return nl != null && nl.doorRoom != null && nl.doorRoom.cameraObjective != null;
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
                string[] names = {
                    T("F1  God mode", "F1  Bất tử"),
                    T("F2  +gold (press)", "F2  +vàng (nhấn)"),
                    T("F3  Unlimited gold", "F3  Vàng vô hạn"),
                    T("F4  No roll cooldown + no hole fall", "F4  Lăn không hồi chiêu + không rơi hố"),
                    T("F5  Move speed x2", "F5  Chạy nhanh x2"),
                    T("F6  Automap (rooms, chests)", "F6  Tự mở bản đồ (phòng, rương)"),
                    T("F7  Full heal (press)", "F7  Hồi đầy máu (nhấn)"),
                    T("F8  Unlimited potions", "F8  Thuốc vô hạn"),
                    T("F10 Teleport to floor end (press)", "F10 Tới cuối tầng (nhấn)"),
                    T("F12 Give item stack (press)", "F12 Thêm chồng vật phẩm (nhấn)") };
                bool?[] st = { God, (bool?)null, UnlimitedGold, RollHoles, Speed2x, AutoMap, (bool?)null, Potions, (bool?)null, (bool?)null };
                float x0 = 6f;
                float y0 = Screen.height / s * 0.30f;
                GUI.color = new Color(0f, 0f, 0f, 0.65f);
                GUI.DrawTexture(new Rect(x0, y0, 330, 44 + names.Length * 18 + 22), Texture2D.whiteTexture);
                GUI.color = Color.white;
                GUI.Label(new Rect(x0 + 6, y0 + 2, 320, 20), T("MOONLIGHTER TRAINER  (F9 hide, F11 VI/EN)", "MOONLIGHTER TRAINER  (F9 ẩn, F11 VI/EN)"));
                for (int i = 0; i < names.Length; i++)
                {
                    string tag = st[i].HasValue ? (st[i].Value ? "  [ON]" : "  [off]") : "";
                    GUI.color = (st[i].HasValue && st[i].Value) ? new Color(0.4f, 1f, 0.4f) : Color.white;
                    GUI.Label(new Rect(x0 + 6, y0 + 22 + i * 18, 330, 20), names[i] + tag);
                }
                GUI.color = new Color(1f, 0.85f, 0.4f);
                GUI.Label(new Rect(x0 + 6, y0 + 22 + names.Length * 18, 320, 20), T("Single-player only. Progress is saved.", "Chỉ chơi một người. Tiến trình được lưu."));
                GUI.color = Color.white;
            }
            if (Time.realtimeSinceStartup <= toastUntil)
            {
                GUI.color = Color.black; GUI.Label(new Rect(12, Screen.height / s - 38, 800, 24), toast);
                GUI.color = Color.white; GUI.Label(new Rect(11, Screen.height / s - 39, 800, 24), toast);
            }
        }

        void OnDestroy()
        {
            try { HeroMerchant w = will; if (w != null && w.IsGodModeEnabled()) w.SetNormalMode(); } catch { }
        }
    }
}
