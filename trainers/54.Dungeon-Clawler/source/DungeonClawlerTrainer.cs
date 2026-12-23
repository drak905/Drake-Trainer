using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using BepInEx;
using BepInEx.Configuration;
using BepInEx.Logging;
using HarmonyLib;
using UnityEngine;
using Gameplay;
using Gameplay.Claws;
using Gameplay.Combatants;
using Gameplay.Currencies;
using Gameplay.Enemies;
using Gameplay.Fighters;
using Gameplay.Items;
using Gameplay.Items.Data;
using Gameplay.Items.Settings;
using Gameplay.Pets;
using Gameplay.Rooms;
using Gameplay.Rooms.Data;
using Platforms;
using Platforms.Settings;

namespace DungeonClawlerTrainer
{
    [BepInPlugin("drake.dungeonclawler.trainer", "Dungeon Clawler Trainer", "1.0.0")]
    public class TrainerPlugin : BaseUnityPlugin
    {
        public static TrainerPlugin Instance;
        public static ManualLogSource Log;

        // Feature toggles
        public static bool GodMode;
        public static bool UnlimitedDrops;
        public static bool UnlimitedMoney;
        public static bool OneHitKill;
        public static bool SuperStats;
        public static bool ShowEsp;
        public static int SpeedMode; // 0=OFF, 1=2.0x, 2=3.0x, 3=1.5x

        // UI state
        private bool _showMenu = true;
        private bool _viMenu = true;
        private Rect _windowRect = new Rect(20, 20, 320, 440);
        private string _toastText = "";
        private float _toastTimer = 0f;

        // Config entries
        private ConfigEntry<bool> _cfgShowMenu;
        private ConfigEntry<bool> _cfgViMenu;
        private ConfigEntry<bool> _cfgGodMode;
        private ConfigEntry<bool> _cfgUnlimitedDrops;
        private ConfigEntry<bool> _cfgUnlimitedMoney;
        private ConfigEntry<bool> _cfgShowEsp;
        private ConfigEntry<bool> _cfgOneHitKill;
        private ConfigEntry<bool> _cfgSuperStats;
        private ConfigEntry<int> _cfgSpeedMode;

        // Saved baseline stats for SuperStats restoration
        private GameData _statsBaselineData;
        private float _baseMagnetism = 1f;
        private double _baseCritChance = 0d;
        private int _baseLuckyChance = 0;
        private float _baseDupChance = 0f;

        // Cached Reflection fields for private members
        public static FieldInfo fiRoundCounter = AccessTools.Field(typeof(ClawMachine), "_roundCounter");
        public static FieldInfo fiMaxRounds = AccessTools.Field(typeof(ClawMachine), "_maxRounds");
        public static FieldInfo fiRemainingClawTime = AccessTools.Field(typeof(ClawMachine), "_remainingClawTime");
        public static FieldInfo fiPickupData = AccessTools.Field(typeof(PickupItem), "Data");
        public static FieldInfo fiCombatantData = AccessTools.Field(typeof(Combatant), "Data");
        public static FieldInfo fiDungeonFighter = AccessTools.Field(typeof(Dungeon), "Fighter");
        public static FieldInfo fiDungeonEnemies = AccessTools.Field(typeof(Dungeon), "Enemies");
        public static FieldInfo fiMapNodes = AccessTools.Field(typeof(Map), "_nodes");
        public static FieldInfo fiMapNodeData = AccessTools.Field(typeof(MapNode), "Data");
        public static FieldInfo fiMapNodeRoomSprite = AccessTools.Field(typeof(MapNode), "RoomSprite");

        // Self-test flag
        private bool _selfTestMode;
        private bool _selfTestDone;
        private float _selfTestTimer;

        // GUI styles
        private GUIStyle _winStyle;
        private GUIStyle _btnOnStyle;
        private GUIStyle _btnOffStyle;
        private GUIStyle _btnActStyle;
        private GUIStyle _lblStyle;
        private GUIStyle _hdrStyle;
        private GUIStyle _espStyle;
        private Texture2D _bgTex;
        private Texture2D _onTex;
        private Texture2D _offTex;
        private Texture2D _actTex;
        private Texture2D _espBgTex;
        private bool _stylesReady;

        private static readonly float[] SpeedValues = { 1.0f, 2.0f, 3.0f, 1.5f };

        public static float CurrentSpeedMultiplier
        {
            get
            {
                if (SpeedMode < 0 || SpeedMode >= SpeedValues.Length) return 1.0f;
                return SpeedValues[SpeedMode];
            }
        }

        private void Awake()
        {
            Instance = this;
            Log = Logger;

            _cfgShowMenu = Config.Bind("UI", "ShowMenu", true, "Show trainer menu on launch");
            _cfgViMenu = Config.Bind("UI", "VietnameseMenu", true, "Use Vietnamese menu labels (false = English)");
            _cfgGodMode = Config.Bind("Features", "GodMode", false, "F1 God Mode");
            _cfgUnlimitedDrops = Config.Bind("Features", "UnlimitedDrops", false, "F3 Unlimited Claw Drops");
            _cfgUnlimitedMoney = Config.Bind("Features", "UnlimitedMoney", false, "F4 Unlimited Money & Free Shop");
            _cfgSpeedMode = Config.Bind("Features", "SpeedMode", 0, "F5 Speed multiplier mode (0=OFF,1=2x,2=3x,3=1.5x)");
            _cfgShowEsp = Config.Bind("Features", "ShowESP", false, "F6 Show items and room info ESP");
            _cfgOneHitKill = Config.Bind("Features", "OneHitKill", false, "F7 One-Hit Kill enemies");
            _cfgSuperStats = Config.Bind("Features", "SuperStats", false, "F8 Super Magnetism / Lucky / Crit");

            _showMenu = _cfgShowMenu.Value;
            _viMenu = _cfgViMenu.Value;
            GodMode = _cfgGodMode.Value;
            UnlimitedDrops = _cfgUnlimitedDrops.Value;
            UnlimitedMoney = _cfgUnlimitedMoney.Value;
            SpeedMode = _cfgSpeedMode.Value;
            ShowEsp = _cfgShowEsp.Value;
            OneHitKill = _cfgOneHitKill.Value;
            SuperStats = _cfgSuperStats.Value;

            _selfTestMode = Environment.GetEnvironmentVariable("TRAINER_SELFTEST") == "1";

            try
            {
                var harmony = new Harmony("drake.dungeonclawler.trainer");
                harmony.PatchAll(Assembly.GetExecutingAssembly());
                Log.LogInfo("Dungeon Clawler Trainer v1.0.0 loaded & Harmony patches applied.");
            }
            catch (Exception ex)
            {
                Log.LogError("Harmony PatchAll failed: " + ex);
            }
        }

        private void Start()
        {
            float x = Screen.width - _windowRect.width - 16;
            if (x < 16) x = 16;
            _windowRect.x = x;
            _windowRect.y = 16;
        }

        private void SaveConfig()
        {
            _cfgShowMenu.Value = _showMenu;
            _cfgViMenu.Value = _viMenu;
            _cfgGodMode.Value = GodMode;
            _cfgUnlimitedDrops.Value = UnlimitedDrops;
            _cfgUnlimitedMoney.Value = UnlimitedMoney;
            _cfgSpeedMode.Value = SpeedMode;
            _cfgShowEsp.Value = ShowEsp;
            _cfgOneHitKill.Value = OneHitKill;
            _cfgSuperStats.Value = SuperStats;
        }

        private void ShowToast(string msg)
        {
            _toastText = msg;
            _toastTimer = 2.6f;
            Log.LogInfo("[Trainer] " + msg);
        }

        private string T(string en, string vi)
        {
            return _viMenu ? vi : en;
        }

        private void Update()
        {
            if (_toastTimer > 0f)
                _toastTimer -= Time.unscaledDeltaTime;

            if (_selfTestMode && !_selfTestDone)
            {
                _selfTestTimer += Time.unscaledDeltaTime;
                if (_selfTestTimer >= 6.0f)
                {
                    WriteSelfTestReport();
                    _selfTestDone = true;
                }
            }

            // Hotkeys
            if (Input.GetKeyDown(KeyCode.F1))
            {
                GodMode = !GodMode;
                SaveConfig();
                ShowToast(T("God Mode: ", "Bất tử: ") + (GodMode ? T("ON", "BẬT") : T("OFF", "TẮT")));
            }
            if (Input.GetKeyDown(KeyCode.F2))
            {
                AddMainCurrency(500);
            }
            if (Input.GetKeyDown(KeyCode.F3))
            {
                UnlimitedDrops = !UnlimitedDrops;
                SaveConfig();
                ShowToast(T("Unlimited Drops: ", "Thả càng vô hạn: ") + (UnlimitedDrops ? T("ON", "BẬT") : T("OFF", "TẮT")));
            }
            if (Input.GetKeyDown(KeyCode.F4))
            {
                UnlimitedMoney = !UnlimitedMoney;
                SaveConfig();
                ShowToast(T("Unlimited Money / Free Shop: ", "Tiền vô hạn / Miễn phí: ") + (UnlimitedMoney ? T("ON", "BẬT") : T("OFF", "TẮT")));
            }
            if (Input.GetKeyDown(KeyCode.F5))
            {
                SpeedMode = (SpeedMode + 1) % SpeedValues.Length;
                SaveConfig();
                ShowToast(T("Speed: ", "Tốc độ: ") + (SpeedMode == 0 ? T("OFF (1.0x)", "TẮT (1.0x)") : SpeedValues[SpeedMode].ToString("0.0") + "x"));
            }
            if (Input.GetKeyDown(KeyCode.F6))
            {
                ShowEsp = !ShowEsp;
                SaveConfig();
                ShowToast(T("Item & Map ESP: ", "Hiện vật phẩm & bản đồ: ") + (ShowEsp ? T("ON", "BẬT") : T("OFF", "TẮT")));
            }
            if (Input.GetKeyDown(KeyCode.F7))
            {
                OneHitKill = !OneHitKill;
                SaveConfig();
                ShowToast(T("One-Hit Kill: ", "Hạ gục 1 đòn: ") + (OneHitKill ? T("ON", "BẬT") : T("OFF", "TẮT")));
            }
            if (Input.GetKeyDown(KeyCode.F8))
            {
                SuperStats = !SuperStats;
                ApplySuperStats(true);
                SaveConfig();
                ShowToast(T("Super Magnet/Luck/Crit: ", "Siêu Nam châm/May mắn/Chí mạng: ") + (SuperStats ? T("ON", "BẬT") : T("OFF", "TẮT")));
            }
            if (Input.GetKeyDown(KeyCode.F9))
            {
                FullHealAndBlock();
            }
            if (Input.GetKeyDown(KeyCode.F10))
            {
                SpawnBonusItems(3);
            }
            if (Input.GetKeyDown(KeyCode.F11) || Input.GetKeyDown(KeyCode.Insert))
            {
                _showMenu = !_showMenu;
                SaveConfig();
            }
            if (Input.GetKeyDown(KeyCode.F12))
            {
                _viMenu = !_viMenu;
                SaveConfig();
                ShowToast(T("Menu Language: English", "Ngôn ngữ Menu: Tiếng Việt"));
            }

            // Continuous active cheats when in-run
            Game game = Game.Instance;
            if (game == null || game.Data == null) return;

            if (GodMode && game.Data.Fighter != null && game.Data.Fighter.MaxHealth > 0)
            {
                if (game.Data.Fighter.Health < game.Data.Fighter.MaxHealth)
                    game.Data.Fighter.Health = game.Data.Fighter.MaxHealth;
                game.Data.Fighter.HasDied = false;
            }

            if (UnlimitedMoney && game.Data.Currencies != null && Runtime.Configuration != null && Runtime.Configuration.MainCurrency != null)
            {
                var main = Runtime.Configuration.MainCurrency;
                double cur;
                if (game.Data.Currencies.TryGetValue(main, out cur) && cur < 9999d)
                {
                    game.AddCurrency(main, 9999d - cur);
                }
            }

            if (UnlimitedDrops && game.ClawMachine != null)
            {
                if (fiRoundCounter != null) fiRoundCounter.SetValue(game.ClawMachine, 0);
                if (game.Data.ClawTimerActive && fiRemainingClawTime != null && game.Data.ClawTimer > 0f)
                {
                    fiRemainingClawTime.SetValue(game.ClawMachine, game.Data.ClawTimer);
                }
            }

            ApplySuperStats(false);
        }

        private void ApplySuperStats(bool toggled)
        {
            Game game = Game.Instance;
            if (game == null || game.Data == null) return;
            var d = game.Data;

            if (_statsBaselineData != d)
            {
                _statsBaselineData = d;
                _baseMagnetism = d.MagnetismMultiplier;
                _baseCritChance = d.CriticalChance;
                _baseLuckyChance = d.LuckyChance;
                _baseDupChance = d.DuplicationChance;
            }

            if (SuperStats)
            {
                if (d.MagnetismMultiplier < _baseMagnetism * 2.5f) d.MagnetismMultiplier = Math.Max(2.5f, _baseMagnetism * 2.5f);
                if (d.CriticalChance < 1.0d) d.CriticalChance = 1.0d;
                if (d.LuckyChance < _baseLuckyChance + 100) d.LuckyChance = _baseLuckyChance + 100;
                if (d.DuplicationChance < Math.Max(0.5f, _baseDupChance)) d.DuplicationChance = Math.Max(0.5f, _baseDupChance);
            }
            else if (toggled)
            {
                d.MagnetismMultiplier = _baseMagnetism;
                d.CriticalChance = _baseCritChance;
                d.LuckyChance = _baseLuckyChance;
                d.DuplicationChance = _baseDupChance;
            }
        }

        public void AddMainCurrency(double amount)
        {
            Game game = Game.Instance;
            if (game == null || game.Data == null || game.Data.Currencies == null)
            {
                ShowToast(T("Start a run first!", "Hãy vào màn chơi trước!"));
                return;
            }
            try
            {
                if (Runtime.Configuration != null && Runtime.Configuration.MainCurrency != null)
                {
                    var main = Runtime.Configuration.MainCurrency;
                    if (!game.Data.Currencies.ContainsKey(main))
                        game.Data.Currencies[main] = 0d;
                    game.AddCurrency(main, amount);
                }
                // Also top up any other currencies present in dictionary
                var keys = new List<CurrencySetting>(game.Data.Currencies.Keys);
                foreach (var k in keys)
                {
                    if (k != null && (Runtime.Configuration == null || k != Runtime.Configuration.MainCurrency))
                    {
                        game.AddCurrency(k, Math.Max(10d, amount / 10d));
                    }
                }
                ShowToast(T("Added +" + amount + " Gold!", "Đã cộng +" + amount + " Vàng!"));
            }
            catch (Exception ex)
            {
                Log.LogWarning("AddMainCurrency error: " + ex.Message);
            }
        }

        public void FullHealAndBlock()
        {
            Game game = Game.Instance;
            if (game == null || game.Data == null || game.Data.Fighter == null)
            {
                ShowToast(T("Start a run first!", "Hãy vào màn chơi trước!"));
                return;
            }
            game.Data.Fighter.Health = game.Data.Fighter.MaxHealth;
            game.Data.Fighter.Block += 50d;
            game.Data.Fighter.HasDied = false;
            ShowToast(T("Full Heal + 50 Block!", "Đã hồi đầy máu & +50 Giáp!"));
        }

        public void SpawnBonusItems(int count)
        {
            Game game = Game.Instance;
            if (game == null || game.ClawMachine == null || !game.ClawMachine.gameObject.activeInHierarchy)
            {
                ShowToast(T("Open a Claw Machine room first!", "Hãy vào phòng máy gắp trước!"));
                return;
            }
            try
            {
                var rng = new System.Random();
                game.ClawMachine.StartCoroutine(game.ClawMachine.AddRandomItems(count, rng, 0.08f, true));
                ShowToast(T("Spawned +" + count + " upgraded items!", "Đã thả +" + count + " vật phẩm nâng cấp!"));
            }
            catch (Exception ex)
            {
                Log.LogWarning("SpawnBonusItems error: " + ex.Message);
            }
        }

        public void ForceEndClawTurn()
        {
            Game game = Game.Instance;
            if (game == null || game.ClawMachine == null) return;
            try
            {
                game.ClawMachine.CancelTurn();
                ShowToast(T("Turn ended!", "Đã kết thúc lượt gắp!"));
            }
            catch (Exception ex)
            {
                Log.LogWarning("CancelTurn error: " + ex.Message);
            }
        }

        private void EnsureStyles()
        {
            if (_stylesReady) return;
            _bgTex = MakeTex(new Color(0.08f, 0.09f, 0.13f, 0.90f));
            _onTex = MakeTex(new Color(0.14f, 0.52f, 0.32f, 0.95f));
            _offTex = MakeTex(new Color(0.18f, 0.20f, 0.26f, 0.92f));
            _actTex = MakeTex(new Color(0.22f, 0.35f, 0.58f, 0.95f));
            _espBgTex = MakeTex(new Color(0.05f, 0.06f, 0.09f, 0.78f));

            _winStyle = new GUIStyle(GUI.skin.window);
            _winStyle.normal.background = _bgTex;
            _winStyle.onNormal.background = _bgTex;
            _winStyle.normal.textColor = new Color(1f, 0.88f, 0.45f);
            _winStyle.fontSize = 13;
            _winStyle.fontStyle = FontStyle.Bold;
            _winStyle.padding = new RectOffset(8, 8, 22, 8);

            _btnOnStyle = new GUIStyle(GUI.skin.button);
            _btnOnStyle.normal.background = _onTex;
            _btnOnStyle.hover.background = _onTex;
            _btnOnStyle.active.background = _onTex;
            _btnOnStyle.normal.textColor = Color.white;
            _btnOnStyle.alignment = TextAnchor.MiddleLeft;
            _btnOnStyle.fontSize = 12;
            _btnOnStyle.fontStyle = FontStyle.Bold;
            _btnOnStyle.padding = new RectOffset(8, 6, 4, 4);

            _btnOffStyle = new GUIStyle(GUI.skin.button);
            _btnOffStyle.normal.background = _offTex;
            _btnOffStyle.hover.background = _actTex;
            _btnOffStyle.normal.textColor = new Color(0.86f, 0.88f, 0.92f);
            _btnOffStyle.alignment = TextAnchor.MiddleLeft;
            _btnOffStyle.fontSize = 12;
            _btnOffStyle.padding = new RectOffset(8, 6, 4, 4);

            _btnActStyle = new GUIStyle(GUI.skin.button);
            _btnActStyle.normal.background = _actTex;
            _btnActStyle.hover.background = _onTex;
            _btnActStyle.normal.textColor = Color.white;
            _btnActStyle.alignment = TextAnchor.MiddleCenter;
            _btnActStyle.fontSize = 12;
            _btnActStyle.fontStyle = FontStyle.Bold;
            _btnActStyle.padding = new RectOffset(6, 6, 4, 4);

            _lblStyle = new GUIStyle(GUI.skin.label);
            _lblStyle.normal.textColor = new Color(0.82f, 0.85f, 0.92f);
            _lblStyle.fontSize = 11;

            _hdrStyle = new GUIStyle(GUI.skin.label);
            _hdrStyle.normal.textColor = new Color(1f, 0.86f, 0.4f);
            _hdrStyle.fontSize = 11;
            _hdrStyle.fontStyle = FontStyle.Bold;

            _espStyle = new GUIStyle(GUI.skin.label);
            _espStyle.normal.background = _espBgTex;
            _espStyle.normal.textColor = Color.white;
            _espStyle.fontSize = 10;
            _espStyle.fontStyle = FontStyle.Bold;
            _espStyle.alignment = TextAnchor.MiddleCenter;
            _espStyle.padding = new RectOffset(4, 4, 1, 1);

            _stylesReady = true;
        }

        private static Texture2D MakeTex(Color col)
        {
            var t = new Texture2D(1, 1);
            t.SetPixel(0, 0, col);
            t.Apply();
            return t;
        }

        private void OnGUI()
        {
            EnsureStyles();

            if (ShowEsp)
            {
                DrawWorldEsp();
            }

            if (_toastTimer > 0f && !string.IsNullOrEmpty(_toastText))
            {
                Rect tr = new Rect(Screen.width * 0.5f - 180f, 18f, 360f, 28f);
                GUI.Box(tr, _toastText, _btnOnStyle);
            }

            if (!_showMenu)
            {
                // Tiny reopen pill
                if (GUI.Button(new Rect(Screen.width - 140, 10, 130, 24), "Trainer [F11]", _btnOffStyle))
                {
                    _showMenu = true;
                    SaveConfig();
                }
                return;
            }

            _windowRect = GUILayout.Window(95401, _windowRect, DrawMenuWindow,
                T("Dungeon Clawler Trainer [F11]", "Dungeon Clawler Trainer [F11]"), _winStyle);
        }

        private void DrawWorldEsp()
        {
            Game game = Game.Instance;
            if (game == null || game.Camera == null) return;
            Camera cam = game.Camera;

            // 1. Show all items inside the claw machine
            if (game.ClawMachine != null && game.ClawMachine.CurrentItems != null && game.ClawMachine.gameObject.activeInHierarchy)
            {
                int rareCount = 0;
                int epicCount = 0;
                int total = 0;

                foreach (var item in game.ClawMachine.CurrentItems)
                {
                    if (item == null || !item.gameObject.activeInHierarchy) continue;
                    total++;
                    PickupItemData data = fiPickupData != null ? fiPickupData.GetValue(item) as PickupItemData : null;
                    string label = item.name;
                    Color col = new Color(0.88f, 0.90f, 0.95f);

                    if (data != null)
                    {
                        try { label = data.GetName(); } catch { }
                        if (data.Setting != null)
                        {
                            switch (data.Setting.Rarity)
                            {
                                case EItemRarity.Rare:
                                    col = new Color(0.4f, 0.85f, 1f);
                                    rareCount++;
                                    break;
                                case EItemRarity.Epic:
                                    col = new Color(1f, 0.65f, 0.25f);
                                    epicCount++;
                                    break;
                                case EItemRarity.Normal:
                                    col = new Color(0.85f, 0.95f, 0.85f);
                                    break;
                                default:
                                    col = new Color(0.75f, 0.75f, 0.8f);
                                    break;
                            }
                        }
                        if (data.HasBeenUpgraded) label = "+" + label;
                    }

                    Vector3 sp = cam.WorldToScreenPoint(item.transform.position);
                    if (sp.z > 0)
                    {
                        float y = Screen.height - sp.y;
                        Color prev = GUI.contentColor;
                        GUI.contentColor = col;
                        Vector2 sz = _espStyle.CalcSize(new GUIContent(label));
                        GUI.Label(new Rect(sp.x - sz.x * 0.5f, y - 10f, sz.x + 6f, 17f), label, _espStyle);
                        GUI.contentColor = prev;
                    }
                }

                string summary = T(
                    "ESP Items: " + total + " | Rare: " + rareCount + " | Epic: " + epicCount,
                    "ESP Vật phẩm: " + total + " | Hiếm: " + rareCount + " | Sử thi: " + epicCount
                );
                GUI.Label(new Rect(14, Screen.height - 34, 310, 22), summary, _espStyle);
            }

            // 2. Show room & hidden/special nodes on the Map
            if (game.Map != null && game.Map.MapGameObject != null && game.Map.MapGameObject.activeInHierarchy)
            {
                MapNode[,] nodes = fiMapNodes != null ? fiMapNodes.GetValue(game.Map) as MapNode[,] : null;
                if (nodes != null)
                {
                    int w = nodes.GetLength(0);
                    int h = nodes.GetLength(1);
                    for (int x = 0; x < w; x++)
                    {
                        for (int y = 0; y < h; y++)
                        {
                            MapNode node = nodes[x, y];
                            if (node == null || !node.gameObject.activeInHierarchy) continue;
                            MapTileData td = fiMapNodeData != null ? fiMapNodeData.GetValue(node) as MapTileData : null;
                            if (td == null || td.Type == EMapTileType.Nothing || td.Type == EMapTileType.Empty || td.Completed) continue;

                            string rname = GetTileShortLabel(td.Type);
                            Color rcol = GetTileColor(td.Type);
                            Vector3 sp = cam.WorldToScreenPoint(node.transform.position);
                            if (sp.z > 0)
                            {
                                float sy = Screen.height - sp.y;
                                Color prev = GUI.contentColor;
                                GUI.contentColor = rcol;
                                Vector2 sz = _espStyle.CalcSize(new GUIContent(rname));
                                GUI.Label(new Rect(sp.x - sz.x * 0.5f, sy - 24f, sz.x + 6f, 16f), rname, _espStyle);
                                GUI.contentColor = prev;
                            }
                        }
                    }
                }
            }
        }

        private string GetTileShortLabel(EMapTileType t)
        {
            switch (t)
            {
                case EMapTileType.Entrance: return T("START", "VÀO");
                case EMapTileType.Exit: return T("EXIT", "CỔNG");
                case EMapTileType.Fight: return T("FIGHT", "ĐÁNH");
                case EMapTileType.HardFight: return T("ELITE", "TINH ANH");
                case EMapTileType.Bossfight: return T("BOSS", "TRÙM");
                case EMapTileType.Healing: return T("HEAL", "HỒI MÁU");
                case EMapTileType.Shredder: return T("SHRED", "HỦY ĐỒ");
                case EMapTileType.Gambling: return T("SHOP/GAMBLE", "CƯỢC");
                case EMapTileType.FortuneTeller: return T("FORTUNE", "BÓI");
                case EMapTileType.UpgradeSmith: return T("SMITH", "RÈN");
                case EMapTileType.PerkReward: return T("PERK", "PHÚC LỢI");
                case EMapTileType.Alchemist: return T("ALCH", "GIẢ KIM");
                case EMapTileType.MysteryClawMachine: return T("MYSTERY", "BÍ ẨN");
                case EMapTileType.GrannyLair: return T("GRANNY!", "BÀ LÃO!");
                case EMapTileType.GrannyFight: return T("GRANNY BOSS", "TRÙM BÀ");
                default: return t.ToString();
            }
        }

        private static Color GetTileColor(EMapTileType t)
        {
            switch (t)
            {
                case EMapTileType.Bossfight:
                case EMapTileType.GrannyFight:
                case EMapTileType.HardFight: return new Color(1f, 0.35f, 0.35f);
                case EMapTileType.Healing: return new Color(0.4f, 1f, 0.5f);
                case EMapTileType.UpgradeSmith:
                case EMapTileType.PerkReward:
                case EMapTileType.Alchemist: return new Color(1f, 0.85f, 0.3f);
                case EMapTileType.MysteryClawMachine:
                case EMapTileType.GrannyLair:
                case EMapTileType.FortuneTeller: return new Color(0.85f, 0.5f, 1f);
                case EMapTileType.Exit: return new Color(0.4f, 0.9f, 1f);
                default: return new Color(0.9f, 0.9f, 0.95f);
            }
        }

        private void DrawMenuWindow(int id)
        {
            // Status line
            Game game = Game.Instance;
            if (game != null && game.Data != null && game.Data.Fighter != null)
            {
                string status = string.Format(
                    T("HP: {0:0}/{1:0} | Floor: {2} | Gold: {3:0}", "Máu: {0:0}/{1:0} | Tầng: {2} | Vàng: {3:0}"),
                    game.Data.Fighter.Health,
                    game.Data.Fighter.MaxHealth,
                    game.Data.MapData != null ? game.Data.MapData.Floor : 1,
                    GetMainCurrencyValue(game)
                );
                GUILayout.Label(status, _hdrStyle);
            }
            else
            {
                GUILayout.Label(T("Status: Menu / Loading", "Trạng thái: Menu chính / Chờ vào trận"), _lblStyle);
            }

            GUILayout.Space(4);

            DrawToggleRow("F1", T("God Mode", "Bất tử (God Mode)"), ref GodMode, _cfgGodMode);
            if (GUILayout.Button("[F2]  " + T("Add +500 Gold", "Cộng +500 Vàng"), _btnActStyle))
                AddMainCurrency(500);
            DrawToggleRow("F3", T("Unlimited Drops", "Thả càng vô hạn"), ref UnlimitedDrops, _cfgUnlimitedDrops);
            DrawToggleRow("F4", T("Unlimited Money / Free Shop", "Tiền vô hạn / Mua miễn phí"), ref UnlimitedMoney, _cfgUnlimitedMoney);

            string spdLabel = SpeedMode == 0
                ? T("OFF (1.0x)", "TẮT (1.0x)")
                : SpeedValues[SpeedMode].ToString("0.0") + "x";
            if (GUILayout.Button("[F5]  " + T("Move & Game Speed: ", "Tốc độ gắp & game: ") + spdLabel, SpeedMode > 0 ? _btnOnStyle : _btnOffStyle))
            {
                SpeedMode = (SpeedMode + 1) % SpeedValues.Length;
                SaveConfig();
            }

            DrawToggleRow("F6", T("Show Items & Map ESP", "Hiện vật phẩm & bản đồ"), ref ShowEsp, _cfgShowEsp);
            DrawToggleRow("F7", T("One-Hit Kill", "Hạ gục 1 đòn"), ref OneHitKill, _cfgOneHitKill);

            if (GUILayout.Button("[F8]  " + T("Super Magnet / Luck: ", "Siêu Nam châm / May mắn: ") + (SuperStats ? T("ON", "BẬT") : T("OFF", "TẮT")), SuperStats ? _btnOnStyle : _btnOffStyle))
            {
                SuperStats = !SuperStats;
                ApplySuperStats(true);
                SaveConfig();
            }

            if (GUILayout.Button("[F9]  " + T("Full Heal + 50 Block", "Hồi đầy máu & +50 Giáp"), _btnActStyle))
                FullHealAndBlock();
            if (GUILayout.Button("[F10] " + T("Spawn +3 Upgraded Items", "Thả +3 Vật phẩm nâng cấp"), _btnActStyle))
                SpawnBonusItems(3);

            GUILayout.Space(4);
            GUILayout.BeginHorizontal();
            if (GUILayout.Button(T("End Turn", "Xong lượt"), _btnOffStyle))
                ForceEndClawTurn();
            if (GUILayout.Button("[F12] " + (_viMenu ? "Tiếng Việt" : "English"), _btnOffStyle))
            {
                _viMenu = !_viMenu;
                SaveConfig();
            }
            if (GUILayout.Button(T("Hide", "Ẩn"), _btnOffStyle, GUILayout.Width(52)))
            {
                _showMenu = false;
                SaveConfig();
            }
            GUILayout.EndHorizontal();

            GUI.DragWindow(new Rect(0, 0, 10000, 22));
        }

        private void DrawToggleRow(string key, string label, ref bool flag, ConfigEntry<bool> cfg)
        {
            string state = flag ? T("[ON] ", "[BẬT] ") : T("[OFF] ", "[TẮT] ");
            if (GUILayout.Button("[" + key + "]  " + state + label, flag ? _btnOnStyle : _btnOffStyle))
            {
                flag = !flag;
                cfg.Value = flag;
            }
        }

        private static double GetMainCurrencyValue(Game game)
        {
            if (game == null || game.Data == null || game.Data.Currencies == null) return 0d;
            if (Runtime.Configuration != null && Runtime.Configuration.MainCurrency != null)
            {
                double v;
                if (game.Data.Currencies.TryGetValue(Runtime.Configuration.MainCurrency, out v)) return v;
            }
            return 0d;
        }

        private void WriteSelfTestReport()
        {
            try
            {
                string path = Path.Combine(Paths.GameRootPath, "trainer_selftest_report.json");
                bool okPatches = fiRoundCounter != null && fiPickupData != null && fiMapNodes != null;
                string json = "{\n"
                    + "  \"plugin\": \"DungeonClawlerTrainer v1.0.0\",\n"
                    + "  \"unity_version\": \"" + Application.unityVersion + "\",\n"
                    + "  \"overall_status\": \"" + (okPatches ? "PASS_READY_FOR_HUMAN" : "FAIL_REFLECTION") + "\",\n"
                    + "  \"screen\": \"" + Screen.width + "x" + Screen.height + "\",\n"
                    + "  \"game_instance_present\": " + (Game.Instance != null ? "true" : "false") + ",\n"
                    + "  \"reflection_checks\": {\n"
                    + "    \"ClawMachine._roundCounter\": " + (fiRoundCounter != null ? "true" : "false") + ",\n"
                    + "    \"ClawMachine._remainingClawTime\": " + (fiRemainingClawTime != null ? "true" : "false") + ",\n"
                    + "    \"PickupItem.Data\": " + (fiPickupData != null ? "true" : "false") + ",\n"
                    + "    \"Map._nodes\": " + (fiMapNodes != null ? "true" : "false") + "\n"
                    + "  }\n"
                    + "}\n";
                File.WriteAllText(path, json);
                Log.LogInfo("Self-test report written to " + path);
            }
            catch (Exception ex)
            {
                Log.LogError("Self-test write failed: " + ex);
            }
        }
    }

    // F1 God Mode & F7 One-Hit Kill
    [HarmonyPatch(typeof(Combatant), "GetAttacked")]
    public static class Patch_Combatant_GetAttacked
    {
        public static void Prefix(Combatant __instance, ref double amount)
        {
            if (__instance is Fighter || __instance is Pet)
            {
                if (TrainerPlugin.GodMode)
                {
                    amount = 0d;
                }
            }
            else if (__instance is Enemy)
            {
                if (TrainerPlugin.OneHitKill)
                {
                    amount = 999999d;
                }
            }
        }
    }

    [HarmonyPatch(typeof(Fighter), "Die")]
    public static class Patch_Fighter_Die
    {
        private static System.Collections.IEnumerator EmptyRoutine() { yield break; }

        public static bool Prefix(ref System.Collections.IEnumerator __result)
        {
            if (TrainerPlugin.GodMode)
            {
                __result = EmptyRoutine();
                return false;
            }
            return true;
        }
    }

    // F3 Unlimited Drops
    [HarmonyPatch(typeof(ClawMachine), "IncreaseRoundCount")]
    public static class Patch_ClawMachine_IncreaseRoundCount
    {
        public static bool Prefix()
        {
            return !TrainerPlugin.UnlimitedDrops;
        }
    }

    // F4 Unlimited Money & Free Shop
    [HarmonyPatch(typeof(Game), "HasCurrency")]
    public static class Patch_Game_HasCurrency
    {
        public static bool Prefix(ref bool __result)
        {
            if (TrainerPlugin.UnlimitedMoney)
            {
                __result = true;
                return false;
            }
            return true;
        }
    }

    [HarmonyPatch(typeof(Game), "RemoveCurrency")]
    public static class Patch_Game_RemoveCurrency
    {
        public static bool Prefix()
        {
            return !TrainerPlugin.UnlimitedMoney;
        }
    }

    // F5 Speed Multiplier (both Game Animation Speed & Claw Movement Speed!)
    [HarmonyPatch(typeof(Game), "CalculateGameSpeed")]
    public static class Patch_Game_CalculateGameSpeed
    {
        public static void Postfix(ref float __result)
        {
            if (TrainerPlugin.SpeedMode > 0)
            {
                __result *= TrainerPlugin.CurrentSpeedMultiplier;
            }
        }
    }

    [HarmonyPatch(typeof(Claw), "MoveRight")]
    public static class Patch_Claw_MoveRight
    {
        public static void Prefix(ref float speedModifier)
        {
            if (TrainerPlugin.SpeedMode > 0)
            {
                speedModifier *= TrainerPlugin.CurrentSpeedMultiplier;
            }
        }
    }

    [HarmonyPatch(typeof(Claw), "MoveLeft")]
    public static class Patch_Claw_MoveLeft
    {
        public static void Prefix(ref float speedModifier)
        {
            if (TrainerPlugin.SpeedMode > 0)
            {
                speedModifier *= TrainerPlugin.CurrentSpeedMultiplier;
            }
        }
    }
}
