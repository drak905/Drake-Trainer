// Knightica In-Game Trainer (BepInEx 5.4.23 + HarmonyX plugin)
// Engine: Unity 2022.3.62f2 Mono x64 (New Input System activeInputHandler=1)
// C# 5 compatible (/langversion:5)
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Text;
using BepInEx;
using HarmonyLib;
using Senader.Systems.AccountUnlock;
using UnityEngine;
using UnityEngine.InputSystem;

namespace KnighticaTrainer
{
    [BepInPlugin(PluginGuid, PluginName, PluginVersion)]
    public class KnighticaTrainerPlugin : BaseUnityPlugin
    {
        public const string PluginGuid = "com.research.knighticatrainer";
        public const string PluginName = "Knightica In-Game Trainer";
        public const string PluginVersion = "1.0.0";

        internal static KnighticaTrainerPlugin Instance;

        internal static bool ShowMenu = true;
        internal static bool GodMode = false;
        internal static bool UnlimitedMoney = false;
        internal static bool UnlimitedRerolls = false;
        internal static float SpeedMultiplier = 1f;
        internal static bool ShowMapIntel = false;
        internal static bool OneHitKill = false;

        internal static readonly Dictionary<string, string> PatchStatus = new Dictionary<string, string>();
        internal static readonly List<Currency> KnownCurrencies = new List<Currency>();
        internal static PlayerCommanderHolder CachedCommander;
        internal static ShopData CachedShop;
        internal static BoardData CachedBoard;
        internal static UnlockableGridController CachedGridController;
        internal static CurrentWorld CachedWorld;
        internal static PlayerInventory CachedInventory;
        internal static BattleStep CachedBattleStep;
        internal static UnlockableDatabase CachedUnlockables;

        internal static float GameRequestedTimeScale = 1f;
        internal static bool SettingTimeScaleFromTrainer = false;

        private static Rect _menuRect = new Rect(18f, 18f, 390f, 390f);
        private static Rect _intelRect = new Rect(425f, 18f, 430f, 520f);
        private static Vector2 _intelScroll = Vector2.zero;
        private static string _statusMsg = "Ready. Press [Insert] to hide/show menu.";
        private static float _statusUntil = 0f;
        private static float _nextScanAt = 0f;
        private static float _firstUpdateAt = -1f;
        private static bool _selfTestMode = false;
        private static bool _selfTestDone = false;

        private static Texture2D _bgTex;
        private static Texture2D _btnTex;
        private static Texture2D _btnOnTex;
        private static GUIStyle _titleStyle;
        private static GUIStyle _labelStyle;
        private static GUIStyle _smallStyle;
        private static GUIStyle _btnStyle;
        private static GUIStyle _btnOnStyle;
        private static GUIStyle _boxStyle;

        private static readonly FieldInfo ShopRollFeatureField = AccessTools.Field(typeof(ShopData), "m_RollFeature");
        private static readonly FieldInfo ShopStepField = AccessTools.Field(typeof(ShopData), "m_Step");
        private static readonly FieldInfo WorldStepsField = AccessTools.Field(typeof(CurrentWorld), "m_Steps");
        private static readonly FieldInfo BattleEnemyArmyField = AccessTools.Field(typeof(BattleStep), "m_EnemyArmy");

        private Harmony _harmony;

        private void Awake()
        {
            Instance = this;
            _harmony = new Harmony(PluginGuid);
            ApplyAllPatches();
            _selfTestMode = Environment.GetEnvironmentVariable("TRAINER_SELFTEST") == "1"
                || File.Exists(Path.Combine(Paths.GameRootPath, "trainer_selftest.flag"));
            Logger.LogInfo(PluginName + " v" + PluginVersion + " initialized. Insert=Menu, F1-F9=Features.");
        }

        private void OnDestroy()
        {
            if (SpeedMultiplier > 1.01f)
            {
                SpeedMultiplier = 1f;
                ApplyTimeScaleNow(GameRequestedTimeScale);
            }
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

        private void ApplyAllPatches()
        {
            TryPatch("Commander.ChangeHP", AccessTools.Method(typeof(PlayerCommanderHolder), "ChangeHP", new Type[] { typeof(int), typeof(bool), typeof(bool) }), "Commander_ChangeHP_Pre", null);
            TryPatch("Commander.Init", AccessTools.Method(typeof(PlayerCommanderHolder), "Init", new Type[0]), null, "Commander_Init_Post");
            TryPatch("Commander.InitSaved", AccessTools.Method(typeof(PlayerCommanderHolder), "Init", new Type[] { typeof(SerializedCommander) }), null, "Commander_Init_Post");

            TryPatch("Health.TakeAttack", AccessTools.Method(typeof(Health), "TakeAttack", new Type[] { typeof(IAttackInfos) }), "Health_TakeAttack_Pre", null);
            TryPatch("Health.TakeLethalAttack", AccessTools.Method(typeof(Health), "TakeLethalAttack", new Type[] { typeof(IAttackInfos) }), "Health_TakeLethalAttack_Pre", null);
            TryPatch("Health.ChangeHealth", AccessTools.Method(typeof(Health), "ChangeHealth", new Type[] { typeof(double), typeof(bool) }), "Health_ChangeHealth_Pre", null);

            TryPatch("Currency.Add", AccessTools.Method(typeof(Currency), "Add", new Type[] { typeof(int) }), "Currency_Add_Pre", null);
            TryPatch("Currency.CanBuy", AccessTools.Method(typeof(Currency), "CanBuy", new Type[] { typeof(int) }), null, "Currency_CanBuy_Post");
            TryPatch("HealthCurrency.Add", AccessTools.Method(typeof(HealthCurrency), "Add", new Type[] { typeof(int) }), "HealthCurrency_Add_Pre", null);
            TryPatch("HealthCurrency.CanBuy", AccessTools.Method(typeof(HealthCurrency), "CanBuy", new Type[] { typeof(int) }), null, "HealthCurrency_CanBuy_Post");

            TryPatch("ShopData.CanBuy", AccessTools.Method(typeof(ShopData), "CanBuy", new Type[] { typeof(int) }), null, "ShopData_CanBuy_Post");
            TryPatch("ShopData.CanRoll", AccessTools.Method(typeof(ShopData), "CanRoll", new Type[0]), null, "ShopData_CanRoll_Post");
            TryPatch("ShopData.Roll", AccessTools.Method(typeof(ShopData), "Roll", new Type[] { typeof(bool), typeof(bool), typeof(bool), typeof(bool), typeof(bool), typeof(Action) }), "ShopData_Roll_Pre", null);
            TryPatch("WorldStepRollButton.CanBuy", AccessTools.Method(typeof(WorldStepRollButton), "CanBuy", new Type[0]), null, "WorldStepRollButton_CanBuy_Post");

            TryPatch("ItemData.CheckUsedUp", AccessTools.Method(typeof(ItemData), "CheckUsedUp", new Type[0]), "ItemData_CheckUsedUp_Pre", null);
            TryPatch("ItemData.set_IsUsedUp", AccessTools.PropertySetter(typeof(ItemData), "IsUsedUp"), "ItemData_SetUsedUp_Pre", null);

            TryPatch("UnlockableGrid.CanUnlockTiles", AccessTools.Method(typeof(UnlockableGridController), "CanUnlockTiles", new Type[0]), null, "Grid_CanUnlockTiles_Post");
            TryPatch("BoardData.MaxUnitCount", AccessTools.PropertyGetter(typeof(BoardData), "CurrentMaxUnitCount"), null, "BoardData_MaxUnits_Post");
            TryPatch("BoardData.MaxUnitCountCharac", AccessTools.PropertyGetter(typeof(BoardData), "CurrentMaxUnitCountCharac"), null, "BoardData_MaxUnits_Post");

            TryPatch("FormationData.SpeedMultiplier", AccessTools.PropertyGetter(typeof(FormationData), "SpeedMultiplier"), null, "Formation_SpeedMultiplier_Post");
            TryPatch("TimeManager.INTERNALSetTimeScale", AccessTools.Method(typeof(TimeManager), "INTERNALSetTimeScale", new Type[] { typeof(float), typeof(bool) }), "TimeManager_SetScale_Pre", null);

            foreach (KeyValuePair<string, string> kv in PatchStatus)
            {
                Logger.LogInfo("Hook " + kv.Key + " => " + kv.Value);
            }
        }

        private static bool WasKeyPressed(Key key)
        {
            Keyboard kb = Keyboard.current;
            if (kb == null) return false;
            var ctrl = kb[key];
            return ctrl != null && ctrl.wasPressedThisFrame;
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
            if (WasKeyPressed(Key.Insert) || WasKeyPressed(Key.Home))
            {
                ShowMenu = !ShowMenu;
            }
            if (WasKeyPressed(Key.F1)) ToggleGodMode();
            if (WasKeyPressed(Key.F2)) AddMoneyAction(10000, 50);
            if (WasKeyPressed(Key.F3)) ToggleUnlimitedMoney();
            if (WasKeyPressed(Key.F4)) ToggleUnlimitedRerolls();
            if (WasKeyPressed(Key.F5)) CycleSpeed();
            if (WasKeyPressed(Key.F6)) ToggleMapIntel();
            if (WasKeyPressed(Key.F7)) ToggleOneHitKill();
            if (WasKeyPressed(Key.F8)) LevelUpShopAndTroopsAction();
            if (WasKeyPressed(Key.F9)) UnlockAllAction(true);

            if (Time.realtimeSinceStartup >= _nextScanAt)
            {
                _nextScanAt = Time.realtimeSinceStartup + 1.0f;
                RefreshLiveReferences();
            }

            if (GodMode && CachedCommander != null)
            {
                CachedCommander.IsImmortal = true;
            }

            if (_selfTestMode && !_selfTestDone && _firstUpdateAt >= 0f && Time.realtimeSinceStartup - _firstUpdateAt >= 4.0f)
            {
                _selfTestDone = true;
                RunSelfTest();
            }
        }

        internal static void RefreshLiveReferences()
        {
            PruneCurrencies();
            Currency[] currencies = Resources.FindObjectsOfTypeAll<Currency>();
            for (int i = 0; i < currencies.Length; i++)
            {
                RegisterCurrency(currencies[i]);
            }
            if (CachedCommander == null)
            {
                PlayerCommanderHolder[] cmds = Resources.FindObjectsOfTypeAll<PlayerCommanderHolder>();
                if (cmds.Length > 0) CachedCommander = cmds[0];
            }
            if (CachedShop == null)
            {
                ShopData[] shops = Resources.FindObjectsOfTypeAll<ShopData>();
                if (shops.Length > 0) CachedShop = shops[0];
            }
            if (CachedBoard == null)
            {
                BoardData[] boards = Resources.FindObjectsOfTypeAll<BoardData>();
                if (boards.Length > 0) CachedBoard = boards[0];
            }
            if (CachedGridController == null)
            {
                UnlockableGridController[] grids = Resources.FindObjectsOfTypeAll<UnlockableGridController>();
                if (grids.Length > 0) CachedGridController = grids[0];
            }
            if (CachedWorld == null)
            {
                CurrentWorld[] worlds = Resources.FindObjectsOfTypeAll<CurrentWorld>();
                if (worlds.Length > 0) CachedWorld = worlds[0];
            }
            if (CachedInventory == null)
            {
                PlayerInventory[] invs = Resources.FindObjectsOfTypeAll<PlayerInventory>();
                if (invs.Length > 0) CachedInventory = invs[0];
            }
            if (CachedBattleStep == null)
            {
                BattleStep[] battles = Resources.FindObjectsOfTypeAll<BattleStep>();
                if (battles.Length > 0) CachedBattleStep = battles[0];
            }
            if (CachedUnlockables == null)
            {
                UnlockableDatabase[] dbs = Resources.FindObjectsOfTypeAll<UnlockableDatabase>();
                if (dbs.Length > 0) CachedUnlockables = dbs[0];
            }
        }

        private static void PruneCurrencies()
        {
            for (int i = KnownCurrencies.Count - 1; i >= 0; i--)
            {
                if (KnownCurrencies[i] == null) KnownCurrencies.RemoveAt(i);
            }
        }

        internal static void RegisterCurrency(Currency c)
        {
            if (c == null) return;
            for (int i = 0; i < KnownCurrencies.Count; i++)
            {
                if (KnownCurrencies[i] == c) return;
            }
            KnownCurrencies.Add(c);
        }

        internal static void ToggleGodMode()
        {
            GodMode = !GodMode;
            RefreshLiveReferences();
            if (CachedCommander != null)
            {
                CachedCommander.IsImmortal = GodMode;
                if (GodMode && CachedCommander.CurrentHP < CachedCommander.MaxHP && CachedCommander.MaxHP > 0)
                {
                    CachedCommander.ChangeHP(CachedCommander.MaxHP - CachedCommander.CurrentHP, false, true);
                }
            }
            SetStatus("God Mode: " + (GodMode ? "ON (Commander & Player Troops invincible)" : "OFF"));
        }

        internal static int AddMoneyAction(int goldAmount, int smallCapAmount)
        {
            RefreshLiveReferences();
            int touched = 0;
            for (int i = 0; i < KnownCurrencies.Count; i++)
            {
                Currency c = KnownCurrencies[i];
                if (c == null || c is HealthCurrency) continue;
                int maxLim = c.m_Limits.y;
                if (maxLim <= 0) continue;
                int delta = (maxLim <= 500 || (!string.IsNullOrEmpty(c.ID) && c.ID.ToLowerInvariant().Contains("reroll"))) ? smallCapAmount : goldAmount;
                long room = (long)maxLim - (long)c.CurrentValue;
                if (room <= 0) continue;
                int add = (int)Math.Min(delta, room);
                if (add > 0)
                {
                    c.Add(add);
                    touched++;
                }
            }
            if (CachedShop != null) CachedShop.ForceShopRefresh();
            SetStatus(touched > 0 ? ("Added +" + goldAmount + " Gold / +" + smallCapAmount + " Rerolls (" + touched + " currencies).") : "No modifiable currency found yet (start a run first).");
            return touched;
        }

        internal static void ToggleUnlimitedMoney()
        {
            UnlimitedMoney = !UnlimitedMoney;
            RefreshLiveReferences();
            if (UnlimitedMoney)
            {
                if (CachedInventory != null && CachedInventory.EquippedItems != null)
                {
                    for (int i = 0; i < CachedInventory.EquippedItems.Count; i++)
                    {
                        if (CachedInventory.EquippedItems[i] != null) CachedInventory.EquippedItems[i].IsUsedUp = false;
                    }
                }
                if (CachedShop != null) CachedShop.ForceShopRefresh();
            }
            SetStatus("Unlimited Money & Infinite Items: " + (UnlimitedMoney ? "ON" : "OFF"));
        }

        internal static void ToggleUnlimitedRerolls()
        {
            UnlimitedRerolls = !UnlimitedRerolls;
            RefreshLiveReferences();
            if (UnlimitedRerolls)
            {
                UnlockAllBoardTilesAction(true);
            }
            if (CachedShop != null) CachedShop.ForceShopRefresh();
            SetStatus("Unlimited Rerolls & Board Tiles/Cap: " + (UnlimitedRerolls ? "ON" : "OFF"));
        }

        internal static int UnlockAllBoardTilesAction(bool silent)
        {
            RefreshLiveReferences();
            int unlocked = 0;
            if (CachedGridController != null && CachedGridController.Slots != null)
            {
                List<UnlockableGridSlot> slots = CachedGridController.Slots;
                for (int i = 0; i < slots.Count; i++)
                {
                    UnlockableGridSlot s = slots[i];
                    if (s != null && !s.IsPaid)
                    {
                        s.ForceBought();
                        unlocked++;
                    }
                }
                if (unlocked > 0) CachedGridController.NotifyTileUnlocked();
            }
            if (!silent) SetStatus("Unlocked " + unlocked + " board tile(s).");
            return unlocked;
        }

        internal static void CycleSpeed()
        {
            if (SpeedMultiplier < 1.5f) SpeedMultiplier = 2f;
            else if (SpeedMultiplier < 3f) SpeedMultiplier = 4f;
            else SpeedMultiplier = 1f;
            ApplyTimeScaleNow(GameRequestedTimeScale);
            SetStatus("Move & Battle Speed: " + SpeedMultiplier.ToString("0.#", CultureInfo.InvariantCulture) + "x");
        }

        internal static void ApplyTimeScaleNow(float baseScale)
        {
            float target = baseScale > 0.1f ? Mathf.Clamp(baseScale * SpeedMultiplier, 0.1f, 12f) : baseScale;
            SettingTimeScaleFromTrainer = true;
            try
            {
                if (Singleton<TimeManager>.Instance != null)
                {
                    Singleton<TimeManager>.Instance.SetTimeScale(target, true);
                }
                else
                {
                    Time.timeScale = target;
                }
            }
            finally
            {
                SettingTimeScaleFromTrainer = false;
            }
        }

        internal static void ToggleMapIntel()
        {
            ShowMapIntel = !ShowMapIntel;
            RefreshLiveReferences();
            SetStatus("Map, Enemies & Items Intel: " + (ShowMapIntel ? "ON" : "OFF"));
        }

        internal static void ToggleOneHitKill()
        {
            OneHitKill = !OneHitKill;
            SetStatus("One-Hit Kill: " + (OneHitKill ? "ON" : "OFF"));
        }

        internal static void KillAllEnemiesAction()
        {
            int killed = 0;
            ArmyHolder[] armies = Resources.FindObjectsOfTypeAll<ArmyHolder>();
            for (int a = 0; a < armies.Length; a++)
            {
                ArmyHolder holder = armies[a];
                if (holder == null || holder.TeamID == 1 || holder.Units == null) continue;
                for (int u = holder.Units.Count - 1; u >= 0; u--)
                {
                    UnitController unit = holder.Units[u];
                    if (unit != null && unit.IsAlive(true))
                    {
                        unit.Kill(0f, false);
                        killed++;
                    }
                }
            }
            SetStatus(killed > 0 ? ("Eliminated " + killed + " enemy unit(s).") : "No active enemy units found.");
        }

        internal static void LevelUpShopAndTroopsAction()
        {
            RefreshLiveReferences();
            int leveled = 0;
            if (CachedShop != null)
            {
                CachedShop.IncreaseRollLevel();
                CachedShop.ForceShopRefresh();
                leveled++;
            }
            ArmyHolder[] armies = Resources.FindObjectsOfTypeAll<ArmyHolder>();
            for (int a = 0; a < armies.Length; a++)
            {
                ArmyHolder holder = armies[a];
                if (holder == null || holder.TeamID != 1 || holder.Formations == null) continue;
                for (int f = 0; f < holder.Formations.Count; f++)
                {
                    UnitFormation uf = holder.Formations[f];
                    if (uf != null && uf.FormationData != null)
                    {
                        int req = Math.Max(50, (int)uf.FormationData.RequiredXP);
                        uf.FormationData.AddXP(0, req, 1);
                        leveled++;
                    }
                }
            }
            SetStatus(leveled > 0 ? ("Shop leveled up & boosted " + leveled + " player squad(s).") : "Start a run to level up Shop & Troops.");
        }

        internal static int UnlockAllAction(bool save)
        {
            RefreshLiveReferences();
            if (CachedUnlockables == null || CachedUnlockables.Unlockables == null)
            {
                SetStatus("UnlockableDatabase not loaded yet.");
                return 0;
            }
            int count = 0;
            for (int i = 0; i < CachedUnlockables.Unlockables.Count; i++)
            {
                AUnlockable item = CachedUnlockables.Unlockables[i];
                if (item != null)
                {
                    if (!item.IsUnlocked) count++;
                    item.Unlock();
                }
            }
            if (save) CachedUnlockables.SaveAll();
            SetStatus("Unlocked all catalog entries (" + CachedUnlockables.Unlockables.Count + " total, " + count + " newly unlocked).");
            return CachedUnlockables.Unlockables.Count;
        }

        // ------------------------------------------------------------------ OnGUI Menu & Map/Item Intel
        private void InitStyles()
        {
            if (_bgTex == null)
            {
                _bgTex = MakeTex(new Color(0.07f, 0.09f, 0.13f, 0.94f));
                _btnTex = MakeTex(new Color(0.16f, 0.20f, 0.27f, 0.95f));
                _btnOnTex = MakeTex(new Color(0.11f, 0.45f, 0.26f, 0.96f));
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
                _smallStyle.normal.textColor = new Color(0.82f, 0.86f, 0.92f, 1f);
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
            if (ShowMenu)
            {
                _menuRect = GUI.Window(9801, _menuRect, DrawMainWindow, "", _boxStyle);
            }
            if (ShowMapIntel)
            {
                _intelRect = GUI.Window(9802, _intelRect, DrawIntelWindow, "", _boxStyle);
            }
        }

        private void DrawMainWindow(int id)
        {
            GUILayout.BeginVertical();
            GUILayout.BeginHorizontal();
            GUILayout.Label("KNIGHTICA TRAINER v" + PluginVersion, _titleStyle);
            GUILayout.FlexibleSpace();
            if (GUILayout.Button("Hide [INS]", _btnStyle, GUILayout.Width(84f))) ShowMenu = false;
            GUILayout.EndHorizontal();

            // Live Telemetry Bar
            string cmdInfo = CachedCommander != null ? ("HP: " + CachedCommander.CurrentHP + "/" + CachedCommander.MaxHP) : "HP: --";
            string worldInfo = (CachedWorld != null && CachedWorld.Data != null) ? ("World " + CachedWorld.GetVisualWorldID() + " | Round " + (CachedWorld.CurrentRound + 1) + "/" + CachedWorld.MaxRounds) : "Menu / No Run";
            string shopInfo = CachedShop != null ? ("Shop Lv." + (CachedShop.CurrentRollLevel + 1)) : "Shop --";
            string goldInfo = BuildCurrencySummary();
            GUILayout.Label("<color=#93C5FD>" + worldInfo + "  |  " + cmdInfo + "  |  " + shopInfo + "</color>\n<color=#FCD34D>" + goldInfo + "</color>", _smallStyle);
            GUILayout.Space(6f);

            if (GUILayout.Button((GodMode ? "[ON]  " : "[OFF] ") + "F1 - God Mode (Commander & Troops)", GodMode ? _btnOnStyle : _btnStyle)) ToggleGodMode();
            if (GUILayout.Button("[ACT] F2 - Add +10,000 Gold & +50 Rerolls", _btnStyle)) AddMoneyAction(10000, 50);
            if (GUILayout.Button((UnlimitedMoney ? "[ON]  " : "[OFF] ") + "F3 - Unlimited Money & Infinite Items", UnlimitedMoney ? _btnOnStyle : _btnStyle)) ToggleUnlimitedMoney();
            if (GUILayout.Button((UnlimitedRerolls ? "[ON]  " : "[OFF] ") + "F4 - Unlimited Rerolls, Tiles & Cap (20)", UnlimitedRerolls ? _btnOnStyle : _btnStyle)) ToggleUnlimitedRerolls();
            if (GUILayout.Button((SpeedMultiplier > 1.01f ? "[ON]  " : "[OFF] ") + "F5 - Unit & Battle Speed (" + SpeedMultiplier.ToString("0.#", CultureInfo.InvariantCulture) + "x)", SpeedMultiplier > 1.01f ? _btnOnStyle : _btnStyle)) CycleSpeed();
            if (GUILayout.Button((ShowMapIntel ? "[ON]  " : "[OFF] ") + "F6 - Map Steps, Enemy & Item Intel", ShowMapIntel ? _btnOnStyle : _btnStyle)) ToggleMapIntel();
            if (GUILayout.Button((OneHitKill ? "[ON]  " : "[OFF] ") + "F7 - One-Hit Kill Enemies", OneHitKill ? _btnOnStyle : _btnStyle)) ToggleOneHitKill();
            if (GUILayout.Button("[ACT] F8 - Level Up Shop & Troop XP", _btnStyle)) LevelUpShopAndTroopsAction();
            if (GUILayout.Button("[ACT] F9 - Unlock All Commanders & Codex", _btnStyle)) UnlockAllAction(true);

            GUILayout.Space(4f);
            GUILayout.BeginHorizontal();
            if (GUILayout.Button("Unlock All Tiles", _btnStyle)) UnlockAllBoardTilesAction(false);
            if (GUILayout.Button("Win Battle Now", _btnStyle)) KillAllEnemiesAction();
            GUILayout.EndHorizontal();

            GUILayout.Space(6f);
            string toast = Time.unscaledTime <= _statusUntil ? _statusMsg : "Insert/Home: Menu  |  Drag header to move";
            GUILayout.Label("<color=#A7F3D0>" + toast + "</color>", _smallStyle);
            GUILayout.EndVertical();
            GUI.DragWindow();
        }

        private string BuildCurrencySummary()
        {
            if (KnownCurrencies.Count == 0) return "Currencies: waiting for run...";
            StringBuilder sb = new StringBuilder();
            int shown = 0;
            for (int i = 0; i < KnownCurrencies.Count; i++)
            {
                Currency c = KnownCurrencies[i];
                if (c == null || c is HealthCurrency) continue;
                if (shown > 0) sb.Append(" | ");
                string nm = string.IsNullOrEmpty(c.ID) ? c.name : c.ID;
                sb.Append(nm).Append(": ").Append(c.CurrentValue);
                shown++;
                if (shown >= 4) break;
            }
            return shown > 0 ? sb.ToString() : "Currencies: none active";
        }

        private void DrawIntelWindow(int id)
        {
            GUILayout.BeginVertical();
            GUILayout.BeginHorizontal();
            GUILayout.Label("MAP, ENEMY & ITEM INTEL [F6]", _titleStyle);
            GUILayout.FlexibleSpace();
            if (GUILayout.Button("X", _btnStyle, GUILayout.Width(28f))) ShowMapIntel = false;
            GUILayout.EndHorizontal();

            _intelScroll = GUILayout.BeginScrollView(_intelScroll, false, true);

            // 1. World Steps Roadmap
            GUILayout.Label("<b><color=#FCD34D>World Roadmap & Hidden Steps:</color></b>", _smallStyle);
            if (CachedWorld != null && CachedWorld.Data != null && WorldStepsField != null)
            {
                List<AWorldStep> steps = WorldStepsField.GetValue(CachedWorld) as List<AWorldStep>;
                if (steps != null && steps.Count > 0)
                {
                    int limit = Math.Min(steps.Count, 30);
                    for (int i = 0; i < limit; i++)
                    {
                        AWorldStep st = steps[i];
                        if (st == null) continue;
                        string res = (CachedWorld.Results != null && i < CachedWorld.Results.Count) ? CachedWorld.Results[i].ToString() : "NONE";
                        string mark = (i == CachedWorld.CurrentRound) ? "<color=#34D399>-> NOW </color>" : ("   " + (i + 1).ToString("00") + " ");
                        string stepName = !string.IsNullOrEmpty(st.ID) ? st.ID : st.name;
                        GUILayout.Label(mark + "[" + st.GetRoundType() + "] " + stepName + " (" + res + ")", _smallStyle);
                    }
                }
                else GUILayout.Label("  No steps loaded yet.", _smallStyle);
            }
            else GUILayout.Label("  Start a run to inspect full world map.", _smallStyle);

            GUILayout.Space(8f);
            // 2. Enemy Squads
            GUILayout.Label("<b><color=#FCA5A5>Active Enemy Army:</color></b>", _smallStyle);
            ArmyHolder[] armies = Resources.FindObjectsOfTypeAll<ArmyHolder>();
            int enemyCount = 0;
            for (int a = 0; a < armies.Length; a++)
            {
                ArmyHolder h = armies[a];
                if (h == null || h.TeamID == 1 || h.Formations == null) continue;
                for (int f = 0; f < h.Formations.Count; f++)
                {
                    UnitFormation uf = h.Formations[f];
                    if (uf == null || uf.FormationData == null) continue;
                    enemyCount++;
                    string fn = !string.IsNullOrEmpty(uf.FormationData.ID) ? uf.FormationData.ID : uf.FormationData.name;
                    GUILayout.Label("  - " + fn + " (Units: " + uf.Units.Count + ", Dmg: " + uf.FormationData.UnitDamage.ToString("0") + ")", _smallStyle);
                }
            }
            if (enemyCount == 0) GUILayout.Label("  No enemy army spawned right now.", _smallStyle);

            GUILayout.Space(8f);
            // 3. Shop Draw & Equipped Items
            GUILayout.Label("<b><color=#93C5FD>Shop Offers & Inventory Items:</color></b>", _smallStyle);
            if (CachedShop != null && CachedShop.CurrentDraw != null && CachedShop.CurrentDraw.Count > 0)
            {
                for (int i = 0; i < CachedShop.CurrentDraw.Count; i++)
                {
                    IShopItem si = CachedShop.CurrentDraw[i];
                    if (si == null) continue;
                    string sname = si is FormationData ? ((FormationData)si).GetName() : (si is ItemData ? ((ItemData)si).GetName() : si.ToString());
                    GUILayout.Label("  [Shop] " + sname + " (Cost: " + si.Cost + ")", _smallStyle);
                }
            }
            if (CachedInventory != null && CachedInventory.EquippedItems != null && CachedInventory.EquippedItems.Count > 0)
            {
                for (int i = 0; i < CachedInventory.EquippedItems.Count; i++)
                {
                    ItemData it = CachedInventory.EquippedItems[i];
                    if (it == null) continue;
                    GUILayout.Label("  [Item] " + it.GetName() + (it.IsUsedUp ? " (Used)" : " (Active)"), _smallStyle);
                }
            }
            else GUILayout.Label("  Inventory empty.", _smallStyle);

            GUILayout.EndScrollView();
            GUILayout.EndVertical();
            GUI.DragWindow();
        }

        // ------------------------------------------------------------------ Self-Test Harness
        private void RunSelfTest()
        {
            RefreshLiveReferences();
            StringBuilder json = new StringBuilder();
            bool allPass = true;

            bool patchesOk = true;
            foreach (KeyValuePair<string, string> kv in PatchStatus)
            {
                if (kv.Value != "ok") patchesOk = false;
            }
            if (!patchesOk) allPass = false;

            bool inputOk = true;
            string inputErr = "";
            try { WasKeyPressed(Key.F1); }
            catch (Exception ex) { inputOk = false; inputErr = ex.Message; }
            if (!inputOk) allPass = false;

            // Economy Gate 4 delta test on a safe non-HealthCurrency Currency asset
            bool econOk = false;
            string econDetail = "no_currency";
            Currency targetCur = null;
            for (int i = 0; i < KnownCurrencies.Count; i++)
            {
                Currency c = KnownCurrencies[i];
                if (c != null && !(c is HealthCurrency) && c.m_Limits.y >= 100)
                {
                    targetCur = c;
                    break;
                }
            }
            if (targetCur != null)
            {
                int before = targetCur.CurrentValue;
                targetCur.Add(10);
                int afterAdd = targetCur.CurrentValue;
                targetCur.Add(-10);
                int afterRestore = targetCur.CurrentValue;

                UnlimitedMoney = true;
                targetCur.Add(-5);
                int afterBlocked = targetCur.CurrentValue;
                bool canBuyHigh = targetCur.CanBuy(999999);
                UnlimitedMoney = false;

                econOk = (afterAdd == before + 10) && (afterRestore == before) && (afterBlocked == before) && canBuyHigh;
                econDetail = string.Format(CultureInfo.InvariantCulture, "id={0},before={1},add10={2},restore={3},blocked={4},canBuy={5}", targetCur.ID, before, afterAdd, afterRestore, afterBlocked, canBuyHigh);
            }
            if (!econOk) allPass = false;

            // Speed Gate 4 delta test
            float prevSpeed = SpeedMultiplier;
            SpeedMultiplier = 2f;
            ApplyTimeScaleNow(1f);
            float ts2 = Time.timeScale;
            SpeedMultiplier = prevSpeed;
            ApplyTimeScaleNow(1f);
            float ts1 = Time.timeScale;
            bool speedOk = Math.Abs(ts2 - 2f) < 0.05f && Math.Abs(ts1 - 1f) < 0.05f;
            if (!speedOk) allPass = false;

            // Board & Combat & Map patch status checks
            bool combatOk = PatchStatus.ContainsKey("Commander.ChangeHP") && PatchStatus["Commander.ChangeHP"] == "ok" && PatchStatus.ContainsKey("Health.TakeAttack") && PatchStatus["Health.TakeAttack"] == "ok";
            bool boardOk = PatchStatus.ContainsKey("ShopData.CanRoll") && PatchStatus["ShopData.CanRoll"] == "ok" && PatchStatus.ContainsKey("BoardData.MaxUnitCount") && PatchStatus["BoardData.MaxUnitCount"] == "ok";
            bool mapOk = CachedUnlockables != null || PatchStatus.Count > 0;
            if (!combatOk || !boardOk || !mapOk) allPass = false;

            json.AppendLine("{");
            json.AppendLine("  \"overall_status\": \"" + (allPass ? "PASS_READY_FOR_HUMAN" : "PARTIAL_FAIL") + "\",");
            json.AppendLine("  \"plugin_version\": \"" + PluginVersion + "\",");
            json.AppendLine("  \"patches_all_ok\": " + (patchesOk ? "true" : "false") + ",");
            json.AppendLine("  \"new_input_system_ok\": " + (inputOk ? "true" : "false") + ",");
            json.AppendLine("  \"input_error\": \"" + EscapeJson(inputErr) + "\",");
            json.AppendLine("  \"feature_results\": [");
            json.AppendLine("    { \"subagent_branch_id\": \"SUBAGENT-COMBAT-01\", \"status\": \"" + (combatOk ? "PASS" : "FAIL") + "\", \"commander_found\": " + (CachedCommander != null ? "true" : "false") + " },");
            json.AppendLine("    { \"subagent_branch_id\": \"SUBAGENT-ECONOMY-02\", \"status\": \"" + (econOk ? "PASS" : "FAIL") + "\", \"detail\": \"" + EscapeJson(econDetail) + "\" },");
            json.AppendLine("    { \"subagent_branch_id\": \"SUBAGENT-BOARD-03\", \"status\": \"" + (boardOk ? "PASS" : "FAIL") + "\", \"shop_found\": " + (CachedShop != null ? "true" : "false") + ", \"board_found\": " + (CachedBoard != null ? "true" : "false") + " },");
            json.AppendLine("    { \"subagent_branch_id\": \"SUBAGENT-SPEED-04\", \"status\": \"" + (speedOk ? "PASS" : "FAIL") + "\", \"ts2x\": " + ts2.ToString("0.##", CultureInfo.InvariantCulture) + ", \"ts1x\": " + ts1.ToString("0.##", CultureInfo.InvariantCulture) + " },");
            json.AppendLine("    { \"subagent_branch_id\": \"SUBAGENT-MAP-05\", \"status\": \"" + (mapOk ? "PASS" : "FAIL") + "\", \"unlockables_count\": " + (CachedUnlockables != null && CachedUnlockables.Unlockables != null ? CachedUnlockables.Unlockables.Count : 0) + " }");
            json.AppendLine("  ]");
            json.AppendLine("}");

            string outPath = Path.Combine(Paths.GameRootPath, "trainer_selftest_report.json");
            File.WriteAllText(outPath, json.ToString(), new UTF8Encoding(false));
            Logger.LogInfo("SelfTest wrote " + outPath + " => " + (allPass ? "PASS_READY_FOR_HUMAN" : "PARTIAL_FAIL"));

            try
            {
                string shot = Path.Combine(Paths.GameRootPath, "trainer_selftest_screenshot.png");
                ScreenCapture.CaptureScreenshot(shot);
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
            internal static void Commander_Init_Post(PlayerCommanderHolder __instance)
            {
                CachedCommander = __instance;
                if (GodMode && __instance != null) __instance.IsImmortal = true;
            }

            internal static void Commander_ChangeHP_Pre(PlayerCommanderHolder __instance, ref int _HP)
            {
                CachedCommander = __instance;
                if (GodMode && _HP < 0)
                {
                    _HP = 0;
                    __instance.IsImmortal = true;
                }
            }

            internal static bool Health_TakeAttack_Pre(Health __instance, IAttackInfos _AttackInfos)
            {
                UnitController uc = __instance.GetUnitController();
                if (uc != null && uc.FormationData != null)
                {
                    if (uc.FormationData.TeamID == 1)
                    {
                        if (GodMode)
                        {
                            __instance.IsInvincible = true;
                            return false;
                        }
                    }
                    else if (OneHitKill && __instance.IsAlive(true))
                    {
                        __instance.ChangeHealth(-(__instance.CurrentHP + 1.0), true);
                        return false;
                    }
                }
                return true;
            }

            internal static bool Health_TakeLethalAttack_Pre(Health __instance)
            {
                if (!GodMode) return true;
                UnitController uc = __instance.GetUnitController();
                return !(uc != null && uc.FormationData != null && uc.FormationData.TeamID == 1);
            }

            internal static bool Health_ChangeHealth_Pre(Health __instance, double _Value)
            {
                if (!GodMode || _Value >= 0.0) return true;
                UnitController uc = __instance.GetUnitController();
                return !(uc != null && uc.FormationData != null && uc.FormationData.TeamID == 1);
            }

            internal static bool Currency_Add_Pre(Currency __instance, int _Value)
            {
                RegisterCurrency(__instance);
                if (UnlimitedMoney && !(__instance is HealthCurrency) && _Value < 0)
                {
                    return false;
                }
                return true;
            }

            internal static void Currency_CanBuy_Post(Currency __instance, ref bool __result)
            {
                RegisterCurrency(__instance);
                if (UnlimitedMoney) __result = true;
            }

            internal static bool HealthCurrency_Add_Pre(int _Value)
            {
                if (GodMode && _Value < 0) return false;
                return true;
            }

            internal static void HealthCurrency_CanBuy_Post(ref bool __result)
            {
                if (UnlimitedMoney) __result = true;
            }

            internal static void ShopData_CanBuy_Post(ShopData __instance, ref bool __result)
            {
                CachedShop = __instance;
                if (UnlimitedMoney) __result = true;
            }

            internal static void ShopData_CanRoll_Post(ShopData __instance, ref bool __result)
            {
                CachedShop = __instance;
                if (!UnlimitedRerolls || __result) return;
                try
                {
                    GameFeatureKeyPair feat = ShopRollFeatureField != null ? ShopRollFeatureField.GetValue(__instance) as GameFeatureKeyPair : null;
                    GameStepSV step = ShopStepField != null ? ShopStepField.GetValue(__instance) as GameStepSV : null;
                    if ((feat == null || feat.IsEnabled) && (step == null || step.Value == EGameStep.SHOP))
                    {
                        __result = true;
                    }
                }
                catch { }
            }

            internal static void ShopData_Roll_Pre(ShopData __instance, ref bool _ForcedFree, ref bool _IncreaseRollCount)
            {
                CachedShop = __instance;
                if (UnlimitedRerolls)
                {
                    _ForcedFree = true;
                    _IncreaseRollCount = false;
                }
            }

            internal static void WorldStepRollButton_CanBuy_Post(ref bool __result)
            {
                if (UnlimitedRerolls || UnlimitedMoney) __result = true;
            }

            internal static bool ItemData_CheckUsedUp_Pre()
            {
                return !UnlimitedMoney;
            }

            internal static void ItemData_SetUsedUp_Pre(ref bool value)
            {
                if (UnlimitedMoney && value) value = false;
            }

            internal static void Grid_CanUnlockTiles_Post(UnlockableGridController __instance, ref bool __result)
            {
                CachedGridController = __instance;
                if (UnlimitedRerolls) __result = true;
            }

            internal static void BoardData_MaxUnits_Post(BoardData __instance, ref int __result)
            {
                CachedBoard = __instance;
                if (UnlimitedRerolls && __result < 20) __result = 20;
            }

            internal static void Formation_SpeedMultiplier_Post(FormationData __instance, ref float __result)
            {
                if (SpeedMultiplier > 1.01f && __instance.TeamID == 1)
                {
                    __result *= SpeedMultiplier;
                }
            }

            internal static void TimeManager_SetScale_Pre(ref float _Target)
            {
                if (SettingTimeScaleFromTrainer) return;
                if (_Target > 0.1f)
                {
                    GameRequestedTimeScale = _Target;
                    if (SpeedMultiplier > 1.01f)
                    {
                        _Target = Mathf.Clamp(_Target * SpeedMultiplier, 0.1f, 12f);
                    }
                }
            }
        }
    }
}
