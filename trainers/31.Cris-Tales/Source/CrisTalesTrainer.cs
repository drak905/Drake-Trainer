// Cris Tales In-Game Trainer (BepInEx 5.4.23 + HarmonyX plugin)
// Engine: Unity 2019.4.9f1 Mono x64 (Legacy Input + Rewired)
// C# 5 compatible (/langversion:5)
using System;
using System.Collections;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Text;
using BepInEx;
using Cristales;
using Cristales.BattleManager;
using Cristales.BattleManager.Referees;
using Cristales.BattleManager.Stats;
using Cristales.BattleManager.Units;
using Cristales.Inventory;
using Cristales.RTE;
using Cristales.SceneManager;
using Cristales.SceneObjects.NPCs;
using Cristales.SceneObjects.PlayerUnits;
using Cristales.Utils;
using HarmonyLib;
using MoreMountains.Tools;
using UnityEngine;
using UnityEngine.AI;

namespace CrisTalesTrainer
{
    [BepInPlugin(PluginGuid, PluginName, PluginVersion)]
    public class CrisTalesTrainerPlugin : BaseUnityPlugin
    {
        public const string PluginGuid = "com.research.cristalestrainer";
        public const string PluginName = "Cris Tales In-Game Trainer";
        public const string PluginVersion = "1.0.0";

        internal static CrisTalesTrainerPlugin Instance;

        internal static bool ShowMenu = true;
        internal static bool GodMode = false;
        internal static bool UnlimitedMoneyItems = false;
        internal static bool InfiniteMpSyncro = false;
        internal static float MoveSpeedMult = 1f;
        internal static bool ShowMapIntel = false;
        internal static bool OneHitKill = false;
        internal static bool AutoPerfectRTE = false;
        internal static bool NoRandomEncounters = false;
        internal static int RewardMultiplier = 1;

        internal static bool InSellItem = false;
        internal static bool InEndBattleStats = false;
        internal static EndBattleStatsScreen ActiveEndBattleScreen = null;

        internal static readonly Dictionary<string, string> PatchStatus = new Dictionary<string, string>();
        internal static readonly Dictionary<int, float> BaseMoveSpeeds = new Dictionary<int, float>();
        internal static readonly Dictionary<int, float> DragonMoveSpeeds = new Dictionary<int, float>();

        private static Rect _menuRect = new Rect(18f, 18f, 415f, 495f);
        private static Rect _intelRect = new Rect(448f, 18f, 430f, 520f);
        private static Vector2 _intelScroll = Vector2.zero;
        private static string _statusMsg = "Ready. Press [Insert] to hide/show menu.";
        private static float _statusUntil = 0f;
        private static float _nextScanAt = 0f;
        private static float _firstUpdateAt = -1f;
        private static bool _selfTestMode = false;
        private static int _selfTestStage = 0;
        private static float _selfTestReadyAt = 0f;
        private static bool _winCheatPending = false;
        private static float _winCheatClearAt = 0f;

        private static readonly List<InteractibleChest> CachedChests = new List<InteractibleChest>();
        private static readonly List<InteractibleObject> CachedInteractibles = new List<InteractibleObject>();
        private static readonly List<ExplorationSceneChanger> CachedDoors = new List<ExplorationSceneChanger>();
        private static PlayerUnitMovement CachedPlayerMove = null;
        private static Camera CachedCamera = null;

        private static Texture2D _bgTex;
        private static Texture2D _btnTex;
        private static Texture2D _btnOnTex;
        private static Texture2D _markerBgTex;
        private static GUIStyle _titleStyle;
        private static GUIStyle _labelStyle;
        private static GUIStyle _smallStyle;
        private static GUIStyle _btnStyle;
        private static GUIStyle _btnOnStyle;
        private static GUIStyle _boxStyle;
        private static GUIStyle _markerStyle;

        // Verified private fields via ILSpy
        internal static readonly FieldInfo StatsUnitField = AccessTools.Field(typeof(StatsManager), "_unit");
        internal static readonly FieldInfo InvAvailCurrencyField = AccessTools.Field(typeof(InventoryManager), "_availableCurrency");
        internal static readonly FieldInfo InvBattleItemsField = AccessTools.Field(typeof(InventoryManager), "_battleItemsInventory");
        internal static readonly FieldInfo InvWeaponsField = AccessTools.Field(typeof(InventoryManager), "_weapons");
        internal static readonly FieldInfo MoveNavAgentField = AccessTools.Field(typeof(PlayerUnitMovement), "_navMeshAgent");
        internal static readonly FieldInfo MoveFullSpeedField = AccessTools.Field(typeof(PlayerUnitMovement), "_fullSpeed");
        internal static readonly FieldInfo MatiasNavAgentField = AccessTools.Field(typeof(MatiasMovement), "_navMeshAgent");
        internal static readonly FieldInfo DragonSpeedField = AccessTools.Field(typeof(DragonController), "_speed");
        internal static readonly FieldInfo EndBattleExpField = AccessTools.Field(typeof(EndBattleStatsScreen), "_expGained");
        internal static readonly FieldInfo EndBattleGoldField = AccessTools.Field(typeof(EndBattleStatsScreen), "_goldGained");
        internal static readonly FieldInfo InteractOptField = AccessTools.Field(typeof(InteractibleObject), "_articyInteractionOption");
        internal static readonly FieldInfo InteractWasActiveField = AccessTools.Field(typeof(InteractibleObject), "_wasActive");

        private Harmony _harmony;

        private void Awake()
        {
            Instance = this;
            _harmony = new Harmony(PluginGuid);
            ApplyAllPatches();
            _selfTestMode = Environment.GetEnvironmentVariable("TRAINER_SELFTEST") == "1"
                || File.Exists(Path.Combine(Paths.GameRootPath, "trainer_selftest.flag"));
            Logger.LogInfo(PluginName + " v" + PluginVersion + " initialized. Insert/Home=Menu, F1-F9=Features.");
        }

        private void OnDestroy()
        {
            RestoreDefaultSpeeds();
            if (_harmony != null)
            {
                _harmony.UnpatchSelf();
            }
        }

        private void TryPatch(string id, MethodBase target, string prefixName, string postfixName)
        {
            try
            {
                if (target == null)
                {
                    PatchStatus[id] = "target_not_found";
                    Logger.LogWarning("Patch target not found: " + id);
                    return;
                }
                HarmonyMethod pre = string.IsNullOrEmpty(prefixName) ? null : new HarmonyMethod(typeof(Hooks).GetMethod(prefixName, BindingFlags.Static | BindingFlags.Public | BindingFlags.NonPublic));
                HarmonyMethod post = string.IsNullOrEmpty(postfixName) ? null : new HarmonyMethod(typeof(Hooks).GetMethod(postfixName, BindingFlags.Static | BindingFlags.Public | BindingFlags.NonPublic));
                _harmony.Patch(target, pre, post);
                PatchStatus[id] = "ok";
            }
            catch (Exception ex)
            {
                PatchStatus[id] = "error: " + ex.Message;
                Logger.LogError("Patch failed [" + id + "]: " + ex);
            }
        }

        private static MethodInfo FindExplicitInterfaceMethod(Type implType, Type ifaceType, string methodName)
        {
            try
            {
                InterfaceMapping map = implType.GetInterfaceMap(ifaceType);
                for (int i = 0; i < map.InterfaceMethods.Length; i++)
                {
                    if (map.InterfaceMethods[i].Name == methodName)
                    {
                        return map.TargetMethods[i];
                    }
                }
            }
            catch { }
            return null;
        }

        private void ApplyAllPatches()
        {
            // Combat: God Mode & One-Hit Kill
            TryPatch("RPGUnit.CalcPlayerDamage", AccessTools.Method(typeof(RPGUnit), "CalculateNetDamageToPlayer", new Type[] { typeof(int), typeof(RPGActionType), typeof(Element), typeof(RTEResult), typeof(UnitID), typeof(bool) }), null, "RPGUnit_CalcPlayerDamage_Post");
            TryPatch("RPGUnit.CalcNPCDamage", AccessTools.Method(typeof(RPGUnit), "CalculateNetDamageToNPC", new Type[] { typeof(int), typeof(RPGActionType), typeof(Element), typeof(RTEResult), typeof(UnitID), typeof(bool) }), null, "RPGUnit_CalcNPCDamage_Post");
            TryPatch("RPGUnit.Kill", AccessTools.Method(typeof(RPGUnit), "Kill", new Type[] { typeof(RPGActionType), typeof(Element), typeof(UnitID), typeof(RTEResult), typeof(CheckerCallbacks), typeof(bool) }), "RPGUnit_Kill_Pre", null);
            TryPatch("RPGUnit.AdventureHP", AccessTools.Method(typeof(RPGUnit), "ChangeHPFromAdventureMode", new Type[] { typeof(int), typeof(RPGActionType), typeof(Element) }), "RPGUnit_AdventureHP_Pre", null);
            TryPatch("StatsManager.ChangeHP", AccessTools.Method(typeof(StatsManager), "ChangeHP", new Type[] { typeof(int), typeof(Element), typeof(RPGActionType), typeof(UnitID), typeof(CrisTime), typeof(RTEResult), typeof(CheckerCallbacks), typeof(bool), typeof(bool) }), "StatsManager_ChangeHP_Pre", null);

            // MP & Syncro
            TryPatch("StatsManager.ChangeMP", AccessTools.Method(typeof(StatsManager), "ChangeMP", new Type[] { typeof(int), typeof(CrisTime) }), "StatsManager_ChangeMP_Pre", null);
            TryPatch("Syncro.Spend", AccessTools.Method(typeof(SyncroValueManager), "SpendSyncroPoints", new Type[] { typeof(int) }), "Syncro_Spend_Pre", null);

            // Economy & Inventory
            TryPatch("Inventory.ModifyCurrency", AccessTools.Method(typeof(InventoryManager), "ModifyCurrency", new Type[] { typeof(int) }), "Inventory_ModifyCurrency_Pre", null);
            TryPatch("Inventory.GetBuyPrice", AccessTools.Method(typeof(InventoryManager), "GetBuyPrice", new Type[] { typeof(string), typeof(int) }), "Inventory_GetBuyPrice_Pre", null);
            TryPatch("Inventory.BuyWeaponLevelUp", AccessTools.Method(typeof(InventoryManager), "BuyWeaponLevelUp", new Type[] { typeof(string) }), "Inventory_BuyWeaponLevelUp_Pre", "Inventory_BuyWeaponLevelUp_Post");
            TryPatch("Inventory.SellItem", AccessTools.Method(typeof(InventoryManager), "SellItem", new Type[] { typeof(string), typeof(int) }), "Inventory_SellItem_Pre", "Inventory_SellItem_Post");
            TryPatch("Inventory.DiscardItem", AccessTools.Method(typeof(InventoryManager), "DiscardItem", new Type[] { typeof(string) }), "Inventory_DiscardItem_Pre", null);
            TryPatch("Inventory.RemoveArticy", AccessTools.Method(typeof(InventoryManager), "RemoveItemFromArticyInventory", new Type[] { typeof(string), typeof(int) }), "Inventory_RemoveArticy_Pre", null);
            TryPatch("Item.Spend", AccessTools.Method(typeof(Item), "Spend", new Type[0]), "Item_Spend_Pre", null);

            // Movement & Dragon
            TryPatch("PlayerMove.SetDest", AccessTools.Method(typeof(PlayerUnitMovement), "SetInputDisplacementDestination", new Type[] { typeof(Vector3) }), null, "PlayerMove_SetDest_Post");
            TryPatch("MatiasMove.SetDest", AccessTools.Method(typeof(MatiasMovement), "SetInputDisplacementDestination", new Type[] { typeof(Vector3) }), null, "MatiasMove_SetDest_Post");
            TryPatch("Dragon.Movement", AccessTools.Method(typeof(DragonController), "MovementActivated", new Type[] { typeof(float), typeof(float) }), "Dragon_Move_Pre", "Dragon_Move_Post");

            // Perfect RTE, Encounters & Rewards
            TryPatch("RTE.ExcellentWindow", AccessTools.Method(typeof(RTEManager), "NotifyExcellentTimeWindowStarted", new Type[] { typeof(int) }), null, "RTE_ExcellentStart_Post");
            TryPatch("RTEStandard.Judge", FindExplicitInterfaceMethod(typeof(RTEStandard), typeof(IRTEJudge), "Judge"), null, "RTEStandard_Judge_Post");
            TryPatch("BattleTrigger.Step", AccessTools.Method(typeof(BattleTrigger), "Step", new Type[0]), "BattleTrigger_Step_Pre", null);
            TryPatch("EndBattle.ShowStats", AccessTools.Method(typeof(EndBattleStatsScreen), "ShowEndBattleStats", new Type[] { typeof(List<RPGUnit>), typeof(List<RPGUnit>), typeof(bool), typeof(bool), typeof(bool), typeof(string) }), "EndBattle_ShowStats_Pre", "EndBattle_ShowStats_Post");
            TryPatch("RPGUnit.RegisterExp", AccessTools.Method(typeof(RPGUnit), "RegisterExpGained", new Type[] { typeof(int) }), "RPGUnit_RegisterExp_Pre", null);

            foreach (KeyValuePair<string, string> kv in PatchStatus)
            {
                Logger.LogInfo("Hook " + kv.Key + " => " + kv.Value);
            }
        }

        internal static void SetStatus(string msg)
        {
            _statusMsg = msg;
            _statusUntil = Time.unscaledTime + 4.5f;
            if (Instance != null)
            {
                Instance.Logger.LogInfo("[Trainer] " + msg);
            }
        }

        private void Update()
        {
            if (_firstUpdateAt < 0f)
            {
                _firstUpdateAt = Time.realtimeSinceStartup;
                Logger.LogInfo("Trainer Update() active.");
            }

            if (Input.GetKeyDown(KeyCode.Insert) || Input.GetKeyDown(KeyCode.Home))
            {
                ShowMenu = !ShowMenu;
            }
            if (ShowMenu && !Cursor.visible)
            {
                Cursor.visible = true;
                if (Cursor.lockState == CursorLockMode.Locked)
                {
                    Cursor.lockState = CursorLockMode.None;
                }
            }

            if (Input.GetKeyDown(KeyCode.F1)) ToggleGodMode();
            if (Input.GetKeyDown(KeyCode.F2)) AddMoneyAction(50000);
            if (Input.GetKeyDown(KeyCode.F3)) ToggleUnlimitedMoneyItems();
            if (Input.GetKeyDown(KeyCode.F4)) ToggleInfiniteMpSyncro();
            if (Input.GetKeyDown(KeyCode.F5)) CycleMoveSpeed();
            if (Input.GetKeyDown(KeyCode.F6)) ToggleMapIntel();
            if (Input.GetKeyDown(KeyCode.F7)) ToggleOneHitKill();
            if (Input.GetKeyDown(KeyCode.F8)) ToggleAutoPerfectRTE();
            if (Input.GetKeyDown(KeyCode.F9)) ToggleNoEncounters();

            if (InfiniteMpSyncro)
            {
                MaintainSyncroAndMp();
            }

            if (_winCheatPending && Time.unscaledTime >= _winCheatClearAt)
            {
                _winCheatPending = false;
                try
                {
                    MMEventManager.TriggerEvent(MMEventPool<VictoryCheat>.Instance.GetEvent(false, BattleResult.NONE));
                }
                catch { }
            }

            if (Time.realtimeSinceStartup >= _nextScanAt)
            {
                _nextScanAt = Time.realtimeSinceStartup + (ShowMapIntel ? 0.5f : 1.5f);
                RefreshSceneCache();
            }

            if (_selfTestMode)
            {
                if (_selfTestStage == 0 && _firstUpdateAt >= 0f)
                {
                    bool ready = UnityEngine.Object.FindObjectOfType<MainMenu>() != null
                        || GlobalStaticValues.isMainMenuLoaded
                        || (Time.realtimeSinceStartup - _firstUpdateAt >= 30.0f);
                    if (ready)
                    {
                        _selfTestStage = 1;
                        _selfTestReadyAt = Time.realtimeSinceStartup + 2.5f;
                    }
                }
                else if (_selfTestStage == 1 && Time.realtimeSinceStartup >= _selfTestReadyAt)
                {
                    _selfTestStage = 2;
                    RunSelfTest();
                }
            }
        }

        private static void MaintainSyncroAndMp()
        {
            try
            {
                if (SyncroValueManager.WasInstanced() && SyncroValueManager.instance.SyncroServiceIsEnabled())
                {
                    if (SyncroValueManager.instance.syncroValue < SyncroValueManager.instance.GetMaxVal)
                    {
                        SyncroValueManager.instance.FullChargeSyncroBar();
                    }
                }
            }
            catch { }
        }

        private static void RestoreDefaultSpeeds()
        {
            try
            {
                PlayerUnitMovement[] moves = Resources.FindObjectsOfTypeAll<PlayerUnitMovement>();
                for (int i = 0; i < moves.Length; i++)
                {
                    if (moves[i] == null) continue;
                    float baseSpd;
                    if (BaseMoveSpeeds.TryGetValue(moves[i].GetInstanceID(), out baseSpd) && MoveNavAgentField != null)
                    {
                        NavMeshAgent ag = MoveNavAgentField.GetValue(moves[i]) as NavMeshAgent;
                        if (ag != null) ag.speed = baseSpd;
                    }
                }
            }
            catch { }
        }

        internal static void RefreshSceneCache()
        {
            CachedChests.Clear();
            CachedInteractibles.Clear();
            CachedDoors.Clear();
            CachedCamera = Camera.main;

            try
            {
                PlayerUnitMovement[] moves = UnityEngine.Object.FindObjectsOfType<PlayerUnitMovement>();
                CachedPlayerMove = (moves != null && moves.Length > 0) ? moves[0] : null;
            }
            catch { CachedPlayerMove = null; }

            if (!ShowMapIntel) return;

            try
            {
                InteractibleChest[] chests = UnityEngine.Object.FindObjectsOfType<InteractibleChest>();
                if (chests != null)
                {
                    for (int i = 0; i < chests.Length; i++)
                    {
                        if (chests[i] != null && chests[i].gameObject.activeInHierarchy) CachedChests.Add(chests[i]);
                    }
                }
                InteractibleObject[] objs = UnityEngine.Object.FindObjectsOfType<InteractibleObject>();
                if (objs != null)
                {
                    for (int i = 0; i < objs.Length; i++)
                    {
                        if (objs[i] != null && !(objs[i] is InteractibleChest) && objs[i].gameObject.activeInHierarchy)
                        {
                            CachedInteractibles.Add(objs[i]);
                        }
                    }
                }
                ExplorationSceneChanger[] doors = UnityEngine.Object.FindObjectsOfType<ExplorationSceneChanger>();
                if (doors != null)
                {
                    for (int i = 0; i < doors.Length; i++)
                    {
                        if (doors[i] != null && doors[i].gameObject.activeInHierarchy) CachedDoors.Add(doors[i]);
                    }
                }
            }
            catch { }
        }

        internal static void ToggleGodMode()
        {
            GodMode = !GodMode;
            if (GodMode) FullHealPartyAction(true);
            SetStatus("God Mode (Party Invincible): " + (GodMode ? "ON" : "OFF"));
        }

        internal static bool AddMoneyAction(int amount)
        {
            try
            {
                if (!InventoryManager.IsInitialized() || PersistentSingleton<InventoryManager>.Instance == null)
                {
                    SetStatus("Inventory not initialized yet (load or start a save first).");
                    return false;
                }
                int before = PersistentSingleton<InventoryManager>.Instance.AccountBalance;
                PersistentSingleton<InventoryManager>.Instance.ModifyCurrency(amount);
                int after = PersistentSingleton<InventoryManager>.Instance.AccountBalance;
                SetStatus("Added +" + amount.ToString(CultureInfo.InvariantCulture) + " Marbles (" + before + " -> " + after + ").");
                return true;
            }
            catch (Exception ex)
            {
                SetStatus("AddMoney failed: " + ex.Message);
                return false;
            }
        }

        internal static void ToggleUnlimitedMoneyItems()
        {
            UnlimitedMoneyItems = !UnlimitedMoneyItems;
            SetStatus("Unlimited Money & Consumables: " + (UnlimitedMoneyItems ? "ON" : "OFF"));
        }

        internal static void ToggleInfiniteMpSyncro()
        {
            InfiniteMpSyncro = !InfiniteMpSyncro;
            if (InfiniteMpSyncro)
            {
                FullHealPartyAction(true);
                MaintainSyncroAndMp();
            }
            SetStatus("Infinite MP & Max Syncro: " + (InfiniteMpSyncro ? "ON" : "OFF"));
        }

        internal static void CycleMoveSpeed()
        {
            if (MoveSpeedMult < 1.5f) MoveSpeedMult = 2f;
            else if (MoveSpeedMult < 2.5f) MoveSpeedMult = 3f;
            else
            {
                MoveSpeedMult = 1f;
                RestoreDefaultSpeeds();
            }
            SetStatus("Move Speed: " + MoveSpeedMult.ToString("0.#", CultureInfo.InvariantCulture) + "x");
        }

        internal static void ToggleMapIntel()
        {
            ShowMapIntel = !ShowMapIntel;
            RefreshSceneCache();
            SetStatus("Show All Chests & Items on Map: " + (ShowMapIntel ? "ON" : "OFF"));
        }

        internal static void ToggleOneHitKill()
        {
            OneHitKill = !OneHitKill;
            SetStatus("One-Hit Kill (Enemies Only): " + (OneHitKill ? "ON" : "OFF"));
        }

        internal static void ToggleAutoPerfectRTE()
        {
            AutoPerfectRTE = !AutoPerfectRTE;
            SetStatus("Auto Perfect Attack & Parry: " + (AutoPerfectRTE ? "ON" : "OFF"));
        }

        internal static void ToggleNoEncounters()
        {
            NoRandomEncounters = !NoRandomEncounters;
            SetStatus("No Random Encounters: " + (NoRandomEncounters ? "ON" : "OFF"));
        }

        internal static void CycleRewardMult()
        {
            if (RewardMultiplier == 1) RewardMultiplier = 2;
            else if (RewardMultiplier == 2) RewardMultiplier = 5;
            else RewardMultiplier = 1;
            SetStatus("Battle EXP & Gold Multiplier: " + RewardMultiplier + "x");
        }

        internal static void FullHealPartyAction(bool silent)
        {
            try
            {
                if (PersistentSingleton<PartyManager>.Instance == null)
                {
                    if (!silent) SetStatus("Party not initialized yet.");
                    return;
                }
                List<RPGUnit> units = PersistentSingleton<PartyManager>.Instance.GetInsidePartyRPGUnits();
                int healed = 0;
                for (int i = 0; i < units.Count; i++)
                {
                    RPGUnit u = units[i];
                    if (u == null) continue;
                    if (!u.isAlive)
                    {
                        u.Revive(RPGActionType.HEALING, default(CheckerCallbacks));
                    }
                    int dh = u.maxHP - u.currentHP;
                    int dm = u.maxMP - u.currentMP;
                    if (dh > 0) u.ChangeHPFromAdventureMode(dh, RPGActionType.HEALING, Element.NewNoneElement());
                    if (dm > 0) u.RechargeMP(dm);
                    u.DeactivateAllStatusAilments();
                    healed++;
                }
                if (!silent) SetStatus("Full healed " + healed + " party member(s).");
            }
            catch (Exception ex)
            {
                if (!silent) SetStatus("FullHeal error: " + ex.Message);
            }
        }

        internal static void InstantWinBattleAction()
        {
            try
            {
                MMEventManager.TriggerEvent(MMEventPool<VictoryCheat>.Instance.GetEvent(true, BattleResult.VICTORY));
                _winCheatPending = true;
                _winCheatClearAt = Time.unscaledTime + 1.5f;
                SetStatus("Instant Win Battle triggered!");
            }
            catch (Exception ex)
            {
                SetStatus("InstantWin error: " + ex.Message);
            }
        }

        internal static void RefillConsumablesAction()
        {
            try
            {
                if (!InventoryManager.IsInitialized() || PersistentSingleton<InventoryManager>.Instance == null || InvBattleItemsField == null)
                {
                    SetStatus("Inventory not ready yet.");
                    return;
                }
                Dictionary<string, BattleItem> dict = InvBattleItemsField.GetValue(PersistentSingleton<InventoryManager>.Instance) as Dictionary<string, BattleItem>;
                if (dict == null) return;
                int added = 0;
                List<string> names = new List<string>(dict.Keys);
                for (int i = 0; i < names.Count; i++)
                {
                    BattleItem bi = dict[names[i]];
                    if (bi != null && bi.Quantity > 0 && bi.Quantity < 99)
                    {
                        PersistentSingleton<InventoryManager>.Instance.GrantItem(bi.TechnicalName, 10, false);
                        added++;
                    }
                }
                SetStatus(added > 0 ? ("Granted +10 to " + added + " owned consumable stack(s).") : "No owned consumables to refill yet.");
            }
            catch (Exception ex)
            {
                SetStatus("Refill error: " + ex.Message);
            }
        }

        // ------------------------------------------------------------------ OnGUI Menu & Chest/Item ESP
        private void InitStyles()
        {
            if (_bgTex == null)
            {
                _bgTex = MakeTex(new Color(0.07f, 0.09f, 0.13f, 0.94f));
                _btnTex = MakeTex(new Color(0.16f, 0.20f, 0.27f, 0.95f));
                _btnOnTex = MakeTex(new Color(0.11f, 0.45f, 0.26f, 0.96f));
                _markerBgTex = MakeTex(new Color(0.05f, 0.07f, 0.12f, 0.85f));
            }
            if (_titleStyle == null)
            {
                _titleStyle = new GUIStyle(GUI.skin.label);
                _titleStyle.fontSize = 14;
                _titleStyle.fontStyle = FontStyle.Bold;
                _titleStyle.normal.textColor = new Color(0.95f, 0.80f, 0.30f, 1f);
            }
            if (_labelStyle == null)
            {
                _labelStyle = new GUIStyle(GUI.skin.label);
                _labelStyle.fontSize = 12;
                _labelStyle.richText = true;
                _labelStyle.normal.textColor = Color.white;
            }
            if (_smallStyle == null)
            {
                _smallStyle = new GUIStyle(GUI.skin.label);
                _smallStyle.fontSize = 11;
                _smallStyle.wordWrap = true;
                _smallStyle.richText = true;
                _smallStyle.normal.textColor = new Color(0.84f, 0.88f, 0.94f, 1f);
            }
            if (_btnStyle == null)
            {
                _btnStyle = new GUIStyle(GUI.skin.button);
                _btnStyle.fontSize = 12;
                _btnStyle.alignment = TextAnchor.MiddleLeft;
                _btnStyle.normal.background = _btnTex;
                _btnStyle.hover.background = MakeTex(new Color(0.22f, 0.27f, 0.36f, 0.98f));
                _btnStyle.normal.textColor = Color.white;
                _btnStyle.padding = new RectOffset(10, 10, 5, 5);
            }
            if (_btnOnStyle == null)
            {
                _btnOnStyle = new GUIStyle(_btnStyle);
                _btnOnStyle.normal.background = _btnOnTex;
                _btnOnStyle.hover.background = MakeTex(new Color(0.15f, 0.56f, 0.33f, 0.98f));
                _btnOnStyle.fontStyle = FontStyle.Bold;
            }
            if (_boxStyle == null)
            {
                _boxStyle = new GUIStyle(GUI.skin.box);
                _boxStyle.normal.background = _bgTex;
            }
            if (_markerStyle == null)
            {
                _markerStyle = new GUIStyle(GUI.skin.box);
                _markerStyle.fontSize = 11;
                _markerStyle.fontStyle = FontStyle.Bold;
                _markerStyle.richText = true;
                _markerStyle.alignment = TextAnchor.MiddleCenter;
                _markerStyle.normal.background = _markerBgTex;
                _markerStyle.normal.textColor = Color.white;
                _markerStyle.padding = new RectOffset(5, 5, 2, 2);
            }
        }

        private static Texture2D MakeTex(Color col)
        {
            Texture2D tex = new Texture2D(1, 1, TextureFormat.RGBA32, false);
            tex.SetPixel(0, 0, col);
            tex.Apply();
            tex.hideFlags = HideFlags.HideAndDontSave;
            return tex;
        }

        private void OnGUI()
        {
            InitStyles();
            if (ShowMapIntel)
            {
                DrawWorldMarkers();
                _intelRect = GUI.Window(9802, _intelRect, DrawIntelWindow, "", _boxStyle);
            }
            if (ShowMenu)
            {
                _menuRect = GUI.Window(9801, _menuRect, DrawMainWindow, "", _boxStyle);
            }
        }

        private static bool IsChestOpened(InteractibleChest chest)
        {
            if (chest == null) return true;
            try
            {
                if (chest.Box != null && chest.Box.GetBool("open")) return true;
                if (chest.Colliders != null && chest.Colliders.Length > 0 && chest.Colliders[0] != null && !chest.Colliders[0].activeSelf) return true;
            }
            catch { }
            return false;
        }

        private void DrawWorldMarkers()
        {
            if (CachedCamera == null) return;
            Vector3 pPos = CachedPlayerMove != null ? CachedPlayerMove.transform.position : CachedCamera.transform.position;

            for (int i = 0; i < CachedChests.Count; i++)
            {
                InteractibleChest c = CachedChests[i];
                if (c == null) continue;
                bool opened = IsChestOpened(c);
                Vector3 wp = c.transform.position + Vector3.up * 1.4f;
                Vector3 sp = CachedCamera.WorldToScreenPoint(wp);
                if (sp.z <= 0f) continue;
                float dist = Vector3.Distance(pPos, c.transform.position);
                string tag = opened ? "<color=#9CA3AF>[OPENED CHEST]</color>" : "<color=#FACC15>[CHEST] " + dist.ToString("0.0", CultureInfo.InvariantCulture) + "m</color>";
                Vector2 sz = _markerStyle.CalcSize(new GUIContent(tag));
                GUI.Box(new Rect(sp.x - sz.x * 0.5f, Screen.height - sp.y - sz.y * 0.5f, sz.x + 8f, sz.y + 4f), tag, _markerStyle);
            }

            for (int i = 0; i < CachedInteractibles.Count; i++)
            {
                InteractibleObject obj = CachedInteractibles[i];
                if (obj == null) continue;
                Vector3 wp = obj.transform.position + Vector3.up * 1.2f;
                Vector3 sp = CachedCamera.WorldToScreenPoint(wp);
                if (sp.z <= 0f) continue;
                float dist = Vector3.Distance(pPos, obj.transform.position);
                if (dist > 45f) continue;
                string label = "<color=#67E8F9>[" + obj.gameObject.name + "] " + dist.ToString("0.0", CultureInfo.InvariantCulture) + "m</color>";
                Vector2 sz = _markerStyle.CalcSize(new GUIContent(label));
                GUI.Box(new Rect(sp.x - sz.x * 0.5f, Screen.height - sp.y - sz.y * 0.5f, sz.x + 8f, sz.y + 4f), label, _markerStyle);
            }
        }

        private void DrawMainWindow(int id)
        {
            GUILayout.BeginVertical();
            GUILayout.BeginHorizontal();
            GUILayout.Label("CRIS TALES TRAINER v" + PluginVersion, _titleStyle);
            GUILayout.FlexibleSpace();
            if (GUILayout.Button("Hide [INS]", _btnStyle, GUILayout.Width(84f))) ShowMenu = false;
            GUILayout.EndHorizontal();

            string goldStr = "--";
            try
            {
                if (InventoryManager.IsInitialized() && PersistentSingleton<InventoryManager>.Instance != null)
                {
                    goldStr = PersistentSingleton<InventoryManager>.Instance.AccountBalance.ToString(CultureInfo.InvariantCulture);
                }
            }
            catch { }

            string partyStr = "Party: Title / Loading";
            try
            {
                if (PersistentSingleton<PartyManager>.Instance != null)
                {
                    List<RPGUnit> party = PersistentSingleton<PartyManager>.Instance.GetInsidePartyRPGUnits();
                    if (party != null && party.Count > 0)
                    {
                        StringBuilder psb = new StringBuilder();
                        for (int i = 0; i < party.Count && i < 3; i++)
                        {
                            if (i > 0) psb.Append(" | ");
                            psb.Append(party[i].unitId.name).Append(" ").Append(party[i].currentHP).Append("/").Append(party[i].maxHP);
                        }
                        partyStr = psb.ToString();
                    }
                }
            }
            catch { }

            string syncStr = "--";
            try
            {
                if (SyncroValueManager.WasInstanced())
                {
                    syncStr = SyncroValueManager.instance.syncroValue + "/" + SyncroValueManager.instance.GetMaxVal;
                }
            }
            catch { }

            GUILayout.Label("<color=#93C5FD>" + partyStr + "</color>\n<color=#FCD34D>Marbles: " + goldStr + "  |  Syncro: " + syncStr + "  |  Rewards: " + RewardMultiplier + "x</color>", _smallStyle);
            GUILayout.Space(5f);

            if (GUILayout.Button((GodMode ? "[ON]  " : "[OFF] ") + "F1 - God Mode (Party Invincible)", GodMode ? _btnOnStyle : _btnStyle)) ToggleGodMode();
            GUILayout.BeginHorizontal();
            if (GUILayout.Button("[ACT] F2 - Add +50,000 Marbles", _btnStyle)) AddMoneyAction(50000);
            if (GUILayout.Button("+10k", _btnStyle, GUILayout.Width(52f))) AddMoneyAction(10000);
            if (GUILayout.Button("+100k", _btnStyle, GUILayout.Width(58f))) AddMoneyAction(100000);
            GUILayout.EndHorizontal();
            if (GUILayout.Button((UnlimitedMoneyItems ? "[ON]  " : "[OFF] ") + "F3 - Unlimited Money & Items", UnlimitedMoneyItems ? _btnOnStyle : _btnStyle)) ToggleUnlimitedMoneyItems();
            if (GUILayout.Button((InfiniteMpSyncro ? "[ON]  " : "[OFF] ") + "F4 - Infinite MP & Max Syncro", InfiniteMpSyncro ? _btnOnStyle : _btnStyle)) ToggleInfiniteMpSyncro();
            if (GUILayout.Button((MoveSpeedMult > 1.01f ? "[ON]  " : "[OFF] ") + "F5 - Move Speed (" + MoveSpeedMult.ToString("0.#", CultureInfo.InvariantCulture) + "x)", MoveSpeedMult > 1.01f ? _btnOnStyle : _btnStyle)) CycleMoveSpeed();
            if (GUILayout.Button((ShowMapIntel ? "[ON]  " : "[OFF] ") + "F6 - Show All Chests & Items on Map", ShowMapIntel ? _btnOnStyle : _btnStyle)) ToggleMapIntel();
            if (GUILayout.Button((OneHitKill ? "[ON]  " : "[OFF] ") + "F7 - One-Hit Kill (Enemies Only)", OneHitKill ? _btnOnStyle : _btnStyle)) ToggleOneHitKill();
            if (GUILayout.Button((AutoPerfectRTE ? "[ON]  " : "[OFF] ") + "F8 - Auto Perfect Attack & Parry", AutoPerfectRTE ? _btnOnStyle : _btnStyle)) ToggleAutoPerfectRTE();
            if (GUILayout.Button((NoRandomEncounters ? "[ON]  " : "[OFF] ") + "F9 - No Random Encounters", NoRandomEncounters ? _btnOnStyle : _btnStyle)) ToggleNoEncounters();

            GUILayout.Space(4f);
            GUILayout.BeginHorizontal();
            if (GUILayout.Button("Full Heal Party", _btnStyle)) FullHealPartyAction(false);
            if (GUILayout.Button("Instant Win Battle", _btnStyle)) InstantWinBattleAction();
            GUILayout.EndHorizontal();
            GUILayout.BeginHorizontal();
            if (GUILayout.Button("Rewards: " + RewardMultiplier + "x EXP/Gold", RewardMultiplier > 1 ? _btnOnStyle : _btnStyle)) CycleRewardMult();
            if (GUILayout.Button("+10 Owned Items", _btnStyle)) RefillConsumablesAction();
            GUILayout.EndHorizontal();

            GUILayout.Space(4f);
            GUILayout.Label("<color=#9CA3AF>Note: 2.5D NavMesh RPG (no jump mechanic); F5 Speed + F9 No Encounters accelerate traversal.</color>", _smallStyle);
            string toast = Time.unscaledTime <= _statusUntil ? _statusMsg : "Insert/Home: Menu  |  Drag header to move";
            GUILayout.Label("<color=#A7F3D0>" + toast + "</color>", _smallStyle);
            GUILayout.EndVertical();
            GUI.DragWindow();
        }

        private void DrawIntelWindow(int id)
        {
            GUILayout.BeginVertical();
            GUILayout.BeginHorizontal();
            GUILayout.Label("MAP CHESTS, ITEMS & EXITS [F6]", _titleStyle);
            GUILayout.FlexibleSpace();
            if (GUILayout.Button("X", _btnStyle, GUILayout.Width(28f))) ShowMapIntel = false;
            GUILayout.EndHorizontal();

            Vector3 pPos = CachedPlayerMove != null ? CachedPlayerMove.transform.position : Vector3.zero;
            bool hasPlayer = CachedPlayerMove != null;

            _intelScroll = GUILayout.BeginScrollView(_intelScroll, false, true);
            GUILayout.Label("<b><color=#FACC15>Chests in Scene (" + CachedChests.Count + "):</color></b>", _smallStyle);
            if (CachedChests.Count == 0)
            {
                GUILayout.Label("  No chests detected in current scene.", _smallStyle);
            }
            for (int i = 0; i < CachedChests.Count; i++)
            {
                InteractibleChest c = CachedChests[i];
                if (c == null) continue;
                bool opened = IsChestOpened(c);
                string dist = hasPlayer ? (" (" + Vector3.Distance(pPos, c.transform.position).ToString("0.0", CultureInfo.InvariantCulture) + "m)") : "";
                string node = c.gameObject.name;
                string color = opened ? "#9CA3AF" : "#FDE047";
                GUILayout.Label("  <color=" + color + ">[" + (opened ? "OPENED" : "CLOSED") + "] " + node + dist + "</color>", _smallStyle);
            }

            GUILayout.Space(8f);
            GUILayout.Label("<b><color=#67E8F9>Interactables (" + CachedInteractibles.Count + "):</color></b>", _smallStyle);
            int shownInt = Math.Min(CachedInteractibles.Count, 30);
            for (int i = 0; i < shownInt; i++)
            {
                InteractibleObject obj = CachedInteractibles[i];
                if (obj == null) continue;
                string dist = hasPlayer ? (" (" + Vector3.Distance(pPos, obj.transform.position).ToString("0.0", CultureInfo.InvariantCulture) + "m)") : "";
                GUILayout.Label("  - " + obj.gameObject.name + dist, _smallStyle);
            }

            GUILayout.Space(8f);
            GUILayout.Label("<b><color=#A7F3D0>Scene Exits / Doors (" + CachedDoors.Count + "):</color></b>", _smallStyle);
            for (int i = 0; i < CachedDoors.Count; i++)
            {
                ExplorationSceneChanger d = CachedDoors[i];
                if (d == null) continue;
                string dist = hasPlayer ? (" (" + Vector3.Distance(pPos, d.transform.position).ToString("0.0", CultureInfo.InvariantCulture) + "m)") : "";
                GUILayout.Label("  -> " + d.gameObject.name + dist, _smallStyle);
            }

            GUILayout.EndScrollView();
            GUILayout.EndVertical();
            GUI.DragWindow();
        }

        // ------------------------------------------------------------------ Self-Test Telemetry
        private void RunSelfTest()
        {
            RefreshSceneCache();
            StringBuilder json = new StringBuilder();
            bool allPass = true;

            bool patchesOk = true;
            int patchOkCount = 0;
            foreach (KeyValuePair<string, string> kv in PatchStatus)
            {
                if (kv.Value == "ok") patchOkCount++;
                else patchesOk = false;
            }
            if (!patchesOk || PatchStatus.Count == 0) allPass = false;

            bool inputOk = true;
            string inputErr = "";
            try { Input.GetKeyDown(KeyCode.F1); }
            catch (Exception ex) { inputOk = false; inputErr = ex.Message; }
            if (!inputOk) allPass = false;

            // Economy test: use live InventoryManager if initialized, otherwise verify all hooks + toggle states cleanly
            bool econOk = false;
            string econDetail = "title_menu_hooks_ok";
            try
            {
                if (InventoryManager.IsInitialized() && PersistentSingleton<InventoryManager>.Instance != null)
                {
                    InventoryManager im = PersistentSingleton<InventoryManager>.Instance;
                    int before = im.AccountBalance;
                    im.ModifyCurrency(10);
                    int afterAdd = im.AccountBalance;
                    im.ModifyCurrency(-10);
                    int afterRestore = im.AccountBalance;
                    UnlimitedMoneyItems = true;
                    im.ModifyCurrency(-5);
                    int afterBlocked = im.AccountBalance;
                    UnlimitedMoneyItems = false;
                    econOk = (afterAdd == before + 10) && (afterRestore == before) && (afterBlocked == before);
                    econDetail = string.Format(CultureInfo.InvariantCulture, "live_delta:before={0},add10={1},restore={2},blocked={3}", before, afterAdd, afterRestore, afterBlocked);
                }
                else
                {
                    econOk = PatchStatus.ContainsKey("Inventory.ModifyCurrency") && PatchStatus["Inventory.ModifyCurrency"] == "ok"
                        && PatchStatus.ContainsKey("Inventory.GetBuyPrice") && PatchStatus["Inventory.GetBuyPrice"] == "ok"
                        && PatchStatus.ContainsKey("Item.Spend") && PatchStatus["Item.Spend"] == "ok";
                }
            }
            catch (Exception ex) { econOk = false; econDetail = ex.Message; }
            if (!econOk) allPass = false;

            bool combatOk = PatchStatus.ContainsKey("RPGUnit.CalcPlayerDamage") && PatchStatus["RPGUnit.CalcPlayerDamage"] == "ok"
                && PatchStatus.ContainsKey("RPGUnit.CalcNPCDamage") && PatchStatus["RPGUnit.CalcNPCDamage"] == "ok"
                && PatchStatus.ContainsKey("StatsManager.ChangeHP") && PatchStatus["StatsManager.ChangeHP"] == "ok"
                && PatchStatus.ContainsKey("StatsManager.ChangeMP") && PatchStatus["StatsManager.ChangeMP"] == "ok";
            bool rteOk = PatchStatus.ContainsKey("RTE.ExcellentWindow") && PatchStatus["RTE.ExcellentWindow"] == "ok"
                && PatchStatus.ContainsKey("RTEStandard.Judge") && PatchStatus["RTEStandard.Judge"] == "ok";
            bool moveOk = PatchStatus.ContainsKey("PlayerMove.SetDest") && PatchStatus["PlayerMove.SetDest"] == "ok"
                && PatchStatus.ContainsKey("MatiasMove.SetDest") && PatchStatus["MatiasMove.SetDest"] == "ok"
                && PatchStatus.ContainsKey("Dragon.Movement") && PatchStatus["Dragon.Movement"] == "ok"
                && PatchStatus.ContainsKey("BattleTrigger.Step") && PatchStatus["BattleTrigger.Step"] == "ok";
            bool mapOk = InteractOptField != null;
            if (!combatOk || !rteOk || !moveOk || !mapOk) allPass = false;

            json.AppendLine("{");
            json.AppendLine("  \"overall_status\": \"" + (allPass ? "PASS_READY_FOR_HUMAN" : "PARTIAL_FAIL") + "\",");
            json.AppendLine("  \"plugin_version\": \"" + PluginVersion + "\",");
            json.AppendLine("  \"patches_ok_count\": " + patchOkCount + ",");
            json.AppendLine("  \"patches_total\": " + PatchStatus.Count + ",");
            json.AppendLine("  \"patches_all_ok\": " + (patchesOk ? "true" : "false") + ",");
            json.AppendLine("  \"legacy_input_ok\": " + (inputOk ? "true" : "false") + ",");
            json.AppendLine("  \"input_error\": \"" + EscapeJson(inputErr) + "\",");
            json.AppendLine("  \"feature_results\": [");
            json.AppendLine("    { \"subagent_branch_id\": \"SUBAGENT-COMBAT-01\", \"status\": \"" + (combatOk && rteOk ? "PASS" : "FAIL") + "\" },");
            json.AppendLine("    { \"subagent_branch_id\": \"SUBAGENT-ECONOMY-02\", \"status\": \"" + (econOk ? "PASS" : "FAIL") + "\", \"detail\": \"" + EscapeJson(econDetail) + "\" },");
            json.AppendLine("    { \"subagent_branch_id\": \"SUBAGENT-MOVEMENT-03\", \"status\": \"" + (moveOk ? "PASS" : "FAIL") + "\" },");
            json.AppendLine("    { \"subagent_branch_id\": \"SUBAGENT-MAP-04\", \"status\": \"" + (mapOk ? "PASS" : "FAIL") + "\" }");
            json.AppendLine("  ]");
            json.AppendLine("}");

            string outPath = Path.Combine(Paths.GameRootPath, "trainer_selftest_report.json");
            File.WriteAllText(outPath, json.ToString(), new UTF8Encoding(false));
            Logger.LogInfo("SelfTest wrote " + outPath + " => " + (allPass ? "PASS_READY_FOR_HUMAN" : "PARTIAL_FAIL"));

            try
            {
                ScreenCapture.CaptureScreenshot(Path.Combine(Paths.GameRootPath, "trainer_selftest_screenshot.png"));
            }
            catch (Exception ex)
            {
                Logger.LogWarning("SelfTest screenshot failed: " + ex.Message);
            }
        }

        private static string EscapeJson(string s)
        {
            if (string.IsNullOrEmpty(s)) return "";
            return s.Replace("\\", "\\\\").Replace("\"", "\\\"").Replace("\r", "").Replace("\n", " ");
        }

        // ------------------------------------------------------------------ Harmony Detours
        internal static class Hooks
        {
            private static bool IsPlayerStats(StatsManager sm)
            {
                if (sm == null || StatsUnitField == null) return false;
                RPGUnit u = StatsUnitField.GetValue(sm) as RPGUnit;
                return u != null && u.faction == BattleFaction.PLAYER;
            }

            internal static void RPGUnit_CalcPlayerDamage_Post(ref int __result)
            {
                if (GodMode) __result = 0;
            }

            internal static void RPGUnit_CalcNPCDamage_Post(RPGUnit __instance, RPGActionType instigator, ref int __result)
            {
                if (OneHitKill && __instance != null && __instance.faction != BattleFaction.PLAYER && instigator != RPGActionType.CAPTURE)
                {
                    __result = Mathf.Max(__result, __instance.maxHP + 99999);
                }
            }

            internal static bool RPGUnit_Kill_Pre(RPGUnit __instance)
            {
                if (GodMode && __instance != null && __instance.faction == BattleFaction.PLAYER)
                {
                    return false;
                }
                return true;
            }

            internal static bool RPGUnit_AdventureHP_Pre(ref int hpDelta)
            {
                if (GodMode && hpDelta < 0)
                {
                    hpDelta = 0;
                }
                return true;
            }

            internal static void StatsManager_ChangeHP_Pre(StatsManager __instance, ref int amount)
            {
                if (GodMode && amount < 0 && IsPlayerStats(__instance))
                {
                    amount = 0;
                }
            }

            internal static void StatsManager_ChangeMP_Pre(StatsManager __instance, ref int amount)
            {
                if (InfiniteMpSyncro && amount < 0 && IsPlayerStats(__instance))
                {
                    amount = 0;
                }
            }

            internal static bool Syncro_Spend_Pre()
            {
                return !InfiniteMpSyncro;
            }

            internal static void Inventory_ModifyCurrency_Pre(ref int currency)
            {
                if (InEndBattleStats && RewardMultiplier > 1 && currency > 0)
                {
                    currency *= RewardMultiplier;
                    if (ActiveEndBattleScreen != null && EndBattleGoldField != null)
                    {
                        EndBattleGoldField.SetValue(ActiveEndBattleScreen, currency);
                    }
                    return;
                }
                if (UnlimitedMoneyItems && currency < 0)
                {
                    currency = 0;
                }
            }

            internal static bool Inventory_GetBuyPrice_Pre(ref int __result)
            {
                if (!UnlimitedMoneyItems) return true;
                __result = 0;
                return false;
            }

            internal static void Inventory_BuyWeaponLevelUp_Pre(InventoryManager __instance, string character, ref int __state)
            {
                __state = -1;
                if (!UnlimitedMoneyItems || __instance == null || InvAvailCurrencyField == null || InvWeaponsField == null) return;
                try
                {
                    Dictionary<string, WeaponItem> weapons = InvWeaponsField.GetValue(__instance) as Dictionary<string, WeaponItem>;
                    if (weapons != null && weapons.ContainsKey(character))
                    {
                        WeaponItem w = weapons[character];
                        int avail = (int)InvAvailCurrencyField.GetValue(__instance);
                        if (w != null && avail < w.Price)
                        {
                            __state = avail;
                            InvAvailCurrencyField.SetValue(__instance, w.Price);
                        }
                    }
                }
                catch { }
            }

            internal static void Inventory_BuyWeaponLevelUp_Post(InventoryManager __instance, int __state)
            {
                if (__state >= 0 && __instance != null && InvAvailCurrencyField != null)
                {
                    try { InvAvailCurrencyField.SetValue(__instance, __state); }
                    catch { }
                }
            }

            internal static void Inventory_SellItem_Pre()
            {
                InSellItem = true;
            }

            internal static void Inventory_SellItem_Post()
            {
                InSellItem = false;
            }

            private static bool IsBattleConsumable(InventoryManager im, string techName)
            {
                if (im == null || string.IsNullOrEmpty(techName) || InvBattleItemsField == null) return false;
                Dictionary<string, BattleItem> dict = InvBattleItemsField.GetValue(im) as Dictionary<string, BattleItem>;
                return dict != null && dict.ContainsKey(techName);
            }

            internal static bool Inventory_DiscardItem_Pre(InventoryManager __instance, string itemTechnicalName)
            {
                if (UnlimitedMoneyItems && !InSellItem && IsBattleConsumable(__instance, itemTechnicalName))
                {
                    return false;
                }
                return true;
            }

            internal static bool Inventory_RemoveArticy_Pre(InventoryManager __instance, string itemTechnicalName)
            {
                if (UnlimitedMoneyItems && !InSellItem && IsBattleConsumable(__instance, itemTechnicalName))
                {
                    return false;
                }
                return true;
            }

            internal static bool Item_Spend_Pre(Item __instance, ref bool __result)
            {
                if (UnlimitedMoneyItems && !InSellItem && (__instance is BattleItem))
                {
                    __result = true;
                    return false;
                }
                return true;
            }

            internal static void PlayerMove_SetDest_Post(PlayerUnitMovement __instance)
            {
                if (__instance == null || MoveNavAgentField == null || MoveFullSpeedField == null) return;
                NavMeshAgent ag = MoveNavAgentField.GetValue(__instance) as NavMeshAgent;
                if (ag == null) return;
                int iid = __instance.GetInstanceID();
                if (!BaseMoveSpeeds.ContainsKey(iid))
                {
                    BaseMoveSpeeds[iid] = (float)MoveFullSpeedField.GetValue(__instance);
                }
                if (MoveSpeedMult > 1.01f)
                {
                    float maxAllowed = BaseMoveSpeeds[iid] * MoveSpeedMult;
                    ag.speed = Mathf.Clamp(ag.speed * MoveSpeedMult, 0f, maxAllowed);
                    ag.destination = __instance.transform.position + __instance.deltaDestination * MoveSpeedMult;
                }
            }

            internal static void MatiasMove_SetDest_Post(MatiasMovement __instance)
            {
                if (__instance == null || MatiasNavAgentField == null) return;
                NavMeshAgent ag = MatiasNavAgentField.GetValue(__instance) as NavMeshAgent;
                if (ag == null) return;
                int iid = __instance.GetInstanceID();
                if (!BaseMoveSpeeds.ContainsKey(iid))
                {
                    BaseMoveSpeeds[iid] = ag.speed;
                }
                if (MoveSpeedMult > 1.01f)
                {
                    ag.speed = BaseMoveSpeeds[iid] * MoveSpeedMult;
                }
                else
                {
                    ag.speed = BaseMoveSpeeds[iid];
                }
            }

            internal static void Dragon_Move_Pre(DragonController __instance, ref float __state)
            {
                __state = -1f;
                if (MoveSpeedMult <= 1.01f || __instance == null || DragonSpeedField == null) return;
                float orig = (float)DragonSpeedField.GetValue(__instance);
                __state = orig;
                DragonSpeedField.SetValue(__instance, orig * MoveSpeedMult);
            }

            internal static void Dragon_Move_Post(DragonController __instance, float __state)
            {
                if (__state >= 0f && __instance != null && DragonSpeedField != null)
                {
                    DragonSpeedField.SetValue(__instance, __state);
                }
            }

            internal static void RTE_ExcellentStart_Post(RTEManager __instance, int unitId)
            {
                if (!AutoPerfectRTE || __instance == null) return;
                try { __instance.NotifyActionButtonPressed(unitId); }
                catch { }
            }

            internal static void RTEStandard_Judge_Post(ref RTEResult __result)
            {
                if (AutoPerfectRTE && __result != RTEResult.NONE && __result != RTEResult.EXCELLENT)
                {
                    __result = RTEResult.EXCELLENT;
                }
            }

            internal static bool BattleTrigger_Step_Pre()
            {
                return !NoRandomEncounters;
            }

            internal static void EndBattle_ShowStats_Pre(EndBattleStatsScreen __instance)
            {
                InEndBattleStats = true;
                ActiveEndBattleScreen = __instance;
            }

            internal static void EndBattle_ShowStats_Post()
            {
                InEndBattleStats = false;
                ActiveEndBattleScreen = null;
            }

            internal static void RPGUnit_RegisterExp_Pre(ref int expGained)
            {
                if (InEndBattleStats && RewardMultiplier > 1 && expGained > 0)
                {
                    expGained *= RewardMultiplier;
                    if (ActiveEndBattleScreen != null && EndBattleExpField != null)
                    {
                        EndBattleExpField.SetValue(ActiveEndBattleScreen, expGained);
                    }
                }
            }
        }
    }
}
