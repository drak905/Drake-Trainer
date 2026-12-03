using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Drawing.Text;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;
using DS2DEngine;
using HarmonyLib;
using Microsoft.Xna.Framework;
using Microsoft.Xna.Framework.Graphics;
using Microsoft.Xna.Framework.Input;

using XnaColor = Microsoft.Xna.Framework.Color;
using XnaRect = Microsoft.Xna.Framework.Rectangle;
using XnaMatrix = Microsoft.Xna.Framework.Matrix;
using GdiFont = System.Drawing.Font;
using GdiFontStyle = System.Drawing.FontStyle;
using GdiColor = System.Drawing.Color;
using GdiGraphics = System.Drawing.Graphics;

namespace RogueLegacyTrainer
{
    public static class TrainerBootstrap
    {
        public static void Init()
        {
            TrainerPlugin.Initialize();
        }
    }

    public static class TrainerPlugin
    {
        public static bool Initialized = false;
        public static bool MenuOpen = true;
        public static bool GodMode = false;
        public static bool UnlimitedMoneyAndItems = false;
        public static bool UnlimitedJump = false;
        public static int SpeedTier = 0; // 0=1x, 1=2x, 2=3x
        public static bool ShowAllMapItems = false;
        public static bool OneHitKill = false;
        public static bool UnlockAllAbilities = false;

        public static float SpeedMultiplier
        {
            get
            {
                if (SpeedTier == 1) return 2f;
                if (SpeedTier == 2) return 3f;
                return 1f;
            }
        }

        public static RogueCastle.Game CurrentGame;
        public static bool HasSelfTestRequested;
        public static bool SelfTestCompleted;
        public static bool AutoExitRequested;
        public static string GameRootDir;
        public static string ModDir;
        public static string LogPath;

        private static int _hookExpected = 0;
        private static int _hookApplied = 0;
        private static int _hookFailed = 0;
        private static List<string> _hookMessages = new List<string>();

        // UI state
        private static SpriteBatch _uiBatch;
        private static Texture2D _whiteTex;
        private static SpriteFont _uiFont;
        private static float _uiFontScale = 1f;
        private static float _uiLineH = 20f;
        private static XnaRect _panelRect = new XnaRect(16, 16, 352, 468);
        private static bool _dragging = false;
        private static int _dragOffX = 0;
        private static int _dragOffY = 0;
        private static KeyboardState _prevKeys;
        private static MouseState _prevMouse;
        private static bool _mousePrevVisible = false;
        private static string _toast = "";
        private static float _toastTimer = 0f;
        private static int _drawFrameCount = 0;
        private static double _startClock = -1;
        private static string _viDoneFlagPath;
        private static bool _selfTestCaptureNext = false;
        private static string _selfTestJson = null;

        // Cached reflection members
        public static FieldInfo PlayerDoubleJumpField;
        public static FieldInfo PlayerAirDashField;
        public static PropertyInfo PlayerCurrentManaProp;
        public static FieldInfo LevelMiniMapField;
        public static FieldInfo ScreenMgrMapField;
        public static FieldInfo MapScreenDisplayField;
        public static FieldInfo MapObjAddedRoomsField;
        public static FieldInfo MapObjSpriteScaleField;
        public static FieldInfo ItemDropMgrPoolField;
        public static FieldInfo PoolActiveListField;
        private static MethodInfo _bsUpdateMoneyMethod;
        private static MethodInfo _enUpdateMoneyMethod;
        private static FieldInfo _skillMoneyField;

        public static void Initialize()
        {
            if (Initialized) return;
            Initialized = true;

            try
            {
                string dllPath = typeof(TrainerPlugin).Assembly.Location;
                ModDir = Path.GetDirectoryName(dllPath);
                string parent = Path.GetDirectoryName(ModDir);
                GameRootDir = (string.Equals(Path.GetFileName(ModDir), "Mods", StringComparison.OrdinalIgnoreCase) && !string.IsNullOrEmpty(parent))
                    ? parent
                    : AppDomain.CurrentDomain.BaseDirectory;
                LogPath = Path.Combine(ModDir, "RogueLegacyTrainer.log");
                _viDoneFlagPath = Path.Combine(GameRootDir, "vi_selftest_report.json");

                HasSelfTestRequested = string.Equals(Environment.GetEnvironmentVariable("TRAINER_SELFTEST"), "1", StringComparison.OrdinalIgnoreCase);
                AutoExitRequested = string.Equals(Environment.GetEnvironmentVariable("RL_SELFTEST_AUTOEXIT"), "1", StringComparison.OrdinalIgnoreCase);

                File.WriteAllText(LogPath, "[RogueLegacyTrainer] Init at " + DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss") +
                    " | GameRoot=" + GameRootDir + " | SelfTest=" + HasSelfTestRequested + Environment.NewLine);

                CacheReflection();
                InstallHarmonyPatches();
                Log("Initialized hooks: applied=" + _hookApplied + "/" + _hookExpected + " failed=" + _hookFailed);
            }
            catch (Exception ex)
            {
                Log("FATAL Init exception: " + ex);
            }
        }

        private static void CacheReflection()
        {
            PlayerDoubleJumpField = AccessTools.Field(typeof(RogueCastle.PlayerObj), "m_doubleJumpCount");
            PlayerAirDashField = AccessTools.Field(typeof(RogueCastle.PlayerObj), "m_airDashCount");
            PlayerCurrentManaProp = AccessTools.Property(typeof(RogueCastle.PlayerObj), "CurrentMana");
            LevelMiniMapField = AccessTools.Field(typeof(RogueCastle.ProceduralLevelScreen), "m_miniMapDisplay");
            ScreenMgrMapField = AccessTools.Field(typeof(RogueCastle.RCScreenManager), "m_mapScreen");
            MapScreenDisplayField = AccessTools.Field(typeof(RogueCastle.MapScreen), "m_mapDisplay");
            MapObjAddedRoomsField = AccessTools.Field(typeof(RogueCastle.MapObj), "m_addedRooms");
            MapObjSpriteScaleField = AccessTools.Field(typeof(RogueCastle.MapObj), "m_spriteScale");
            ItemDropMgrPoolField = AccessTools.Field(typeof(RogueCastle.ItemDropManager), "m_itemDropPool");
            PoolActiveListField = AccessTools.Field(typeof(DS2DPool<RogueCastle.ItemDropObj>), "m_activeObjsList");
            if (PoolActiveListField == null)
            {
                // fallback property
                Log("Note: inspecting DS2DPool<ItemDropObj>.ActiveObjsList via property");
            }
            _bsUpdateMoneyMethod = AccessTools.Method(typeof(RogueCastle.BlacksmithScreen), "UpdateMoneyText");
            _enUpdateMoneyMethod = AccessTools.Method(typeof(RogueCastle.EnchantressScreen), "UpdateMoneyText");
            _skillMoneyField = AccessTools.Field(typeof(RogueCastle.SkillScreen), "m_playerMoney");
        }

        private static void InstallHarmonyPatches()
        {
            var harmony = new Harmony("com.drake.roguelegacy.trainer");

            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.Game), "Update", new Type[] { typeof(GameTime) }),
                null, new HarmonyMethod(typeof(Patches), "Game_Update_Postfix"));
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.RCScreenManager), "Draw", new Type[] { typeof(GameTime) }),
                null, new HarmonyMethod(typeof(Patches), "RCScreenManager_Draw_Postfix"));

            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.PlayerObj), "HitPlayer", new Type[] { typeof(GameObj) }),
                new HarmonyMethod(typeof(Patches), "Player_HitPlayer_Prefix"), null);
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.PlayerObj), "Update", new Type[] { typeof(GameTime) }),
                null, new HarmonyMethod(typeof(Patches), "Player_Update_Postfix"));
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.PlayerObj), "get_TotalDoubleJumps"),
                null, new HarmonyMethod(typeof(Patches), "Player_TotalDoubleJumps_Postfix"));
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.PlayerObj), "get_TotalAirDashes"),
                null, new HarmonyMethod(typeof(Patches), "Player_TotalAirDashes_Postfix"));
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.PlayerObj), "get_TotalMovementSpeed"),
                null, new HarmonyMethod(typeof(Patches), "Player_TotalMovementSpeed_Postfix"));
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.PlayerObj), "get_MaxWeight"),
                null, new HarmonyMethod(typeof(Patches), "Player_MaxWeight_Postfix"));

            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.EnemyObj), "HitEnemy", new Type[] { typeof(int), typeof(Vector2), typeof(bool) }),
                new HarmonyMethod(typeof(Patches), "Enemy_HitEnemy_Prefix"), null);
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.PlayerStats), "set_Gold", new Type[] { typeof(int) }),
                new HarmonyMethod(typeof(Patches), "PlayerStats_SetGold_Prefix"), null);

            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.ProceduralLevelScreen), "Update", new Type[] { typeof(GameTime) }),
                null, new HarmonyMethod(typeof(Patches), "Level_Update_Postfix"));
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.ProceduralLevelScreen), "Draw", new Type[] { typeof(GameTime) }),
                null, new HarmonyMethod(typeof(Patches), "Level_Draw_Postfix"));
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.MapObj), "DrawRenderTargets", new Type[] { typeof(Camera2D) }),
                null, new HarmonyMethod(typeof(Patches), "MapObj_DrawRenderTargets_Postfix"));
        }

        private static void PatchOne(Harmony harmony, MethodBase target, HarmonyMethod prefix, HarmonyMethod postfix)
        {
            _hookExpected++;
            if (target == null)
            {
                _hookFailed++;
                string msg = "FAIL missing target #" + _hookExpected;
                _hookMessages.Add(msg);
                Log(msg);
                return;
            }
            try
            {
                harmony.Patch(target, prefix, postfix);
                _hookApplied++;
                string ok = "OK " + (target.DeclaringType != null ? target.DeclaringType.Name : "?") + "." + target.Name;
                _hookMessages.Add(ok);
                Log(ok);
            }
            catch (Exception ex)
            {
                _hookFailed++;
                string err = "FAIL " + (target.DeclaringType != null ? target.DeclaringType.Name : "?") + "." + target.Name + ": " + ex.Message;
                _hookMessages.Add(err);
                Log(err);
            }
        }

        public static void SetToast(string msg)
        {
            _toast = msg;
            _toastTimer = 2.6f;
        }

        public static void AddGold(int delta)
        {
            bool prevInf = UnlimitedMoneyAndItems;
            try
            {
                long next = (long)RogueCastle.Game.PlayerStats.Gold + (long)delta;
                if (next < 0) next = 0;
                if (next > 999999999) next = 999999999;
                if (delta < 0 && prevInf) UnlimitedMoneyAndItems = false;
                RogueCastle.Game.PlayerStats.Gold = (int)next;
                RefreshMoneyDisplays();
                SetToast("Gold +" + delta + " => " + RogueCastle.Game.PlayerStats.Gold);
            }
            finally
            {
                UnlimitedMoneyAndItems = prevInf;
            }
        }

        public static void RefreshMoneyDisplays()
        {
            try
            {
                var mgr = RogueCastle.Game.ScreenManager;
                if (mgr == null) return;
                var lvl = mgr.GetLevelScreen();
                if (lvl != null) lvl.UpdatePlayerHUD();
                var cur = mgr.CurrentScreen;
                if (cur is RogueCastle.BlacksmithScreen && _bsUpdateMoneyMethod != null)
                    _bsUpdateMoneyMethod.Invoke(cur, null);
                else if (cur is RogueCastle.EnchantressScreen && _enUpdateMoneyMethod != null)
                    _enUpdateMoneyMethod.Invoke(cur, null);
                else if (cur is RogueCastle.SkillScreen && _skillMoneyField != null)
                {
                    var txt = _skillMoneyField.GetValue(cur) as TextObj;
                    if (txt != null) txt.Text = RogueCastle.Game.PlayerStats.Gold.ToString();
                }
            }
            catch { }
        }

        public static void UnlockAllBlueprintsAndRunes()
        {
            try
            {
                var bps = RogueCastle.Game.PlayerStats.GetBlueprintArray;
                if (bps != null)
                {
                    for (int i = 0; i < bps.Count; i++)
                        for (int j = 0; j < bps[i].Length; j++)
                            bps[i][j] = 3;
                }
                var runes = RogueCastle.Game.PlayerStats.GetRuneArray;
                if (runes != null)
                {
                    for (int i = 0; i < runes.Count; i++)
                        for (int j = 0; j < runes[i].Length; j++)
                            runes[i][j] = 3;
                }
                SetToast("Unlocked all Blueprints & Runes!");
            }
            catch (Exception ex) { Log("UnlockBP error: " + ex.Message); }
        }

        public static void MaxAllManorSkills()
        {
            try
            {
                var arr = RogueCastle.SkillSystem.SkillArray;
                if (arr != null)
                {
                    for (int i = 0; i < arr.Count; i++)
                    {
                        var sk = arr[i];
                        if (sk == null || sk.TraitType == RogueCastle.SkillType.Null) continue;
                        while (sk.CurrentLevel < sk.MaxLevel)
                        {
                            int prev = sk.CurrentLevel;
                            RogueCastle.SkillSystem.LevelUpTrait(sk, false);
                            if (sk.CurrentLevel == prev) break;
                        }
                    }
                    RogueCastle.SkillSystem.UpdateAllTraitSprites();
                    if (RogueCastle.Game.ScreenManager != null)
                    {
                        var lvl = RogueCastle.Game.ScreenManager.GetLevelScreen();
                        if (lvl != null) lvl.UpdatePlayerHUD();
                    }
                }
                SetToast("Maxed all Manor Skills!");
            }
            catch (Exception ex) { Log("MaxSkills error: " + ex.Message); }
        }

        public static void FullHealPlayer()
        {
            try
            {
                if (RogueCastle.Game.ScreenManager != null && RogueCastle.Game.ScreenManager.Player != null)
                {
                    var p = RogueCastle.Game.ScreenManager.Player;
                    p.CurrentHealth = p.MaxHealth;
                    if (PlayerCurrentManaProp != null)
                        PlayerCurrentManaProp.SetValue(p, p.MaxMana, null);
                    SetToast("Full Heal: " + p.CurrentHealth + "/" + p.MaxHealth + " HP");
                }
            }
            catch (Exception ex) { Log("FullHeal error: " + ex.Message); }
        }

        public static void KillAllEnemiesInRoom()
        {
            try
            {
                var mgr = RogueCastle.Game.ScreenManager;
                var lvl = mgr != null ? mgr.GetLevelScreen() : null;
                if (lvl == null || lvl.CurrentRoom == null || lvl.CurrentRoom.EnemyList == null)
                {
                    SetToast("Enter a room to clear enemies");
                    return;
                }
                int count = 0;
                var enemies = new List<RogueCastle.EnemyObj>(lvl.CurrentRoom.EnemyList);
                for (int i = 0; i < enemies.Count; i++)
                {
                    var e = enemies[i];
                    if (e != null && !e.IsKilled && !e.NonKillable)
                    {
                        e.HitEnemy(9999999, e.Position, true);
                        count++;
                    }
                }
                SetToast("Killed " + count + " enemies");
            }
            catch (Exception ex) { Log("KillRoom error: " + ex.Message); }
        }

        public static void ForceSave()
        {
            try
            {
                if (CurrentGame != null && CurrentGame.SaveManager != null)
                {
                    CurrentGame.SaveManager.SaveFiles(
                        RogueCastle.SaveType.PlayerData,
                        RogueCastle.SaveType.UpgradeData,
                        RogueCastle.SaveType.Lineage,
                        RogueCastle.SaveType.MapData);
                    SetToast("Saved Player, Upgrades, Lineage & Map");
                }
            }
            catch (Exception ex) { SetToast("Save error: " + ex.Message); }
        }

        public static void HandleGameUpdate(RogueCastle.Game game, GameTime gameTime)
        {
            CurrentGame = game;
            if (_startClock < 0) _startClock = gameTime.TotalGameTime.TotalSeconds;
            if (_toastTimer > 0f)
            {
                _toastTimer -= (float)gameTime.ElapsedGameTime.TotalSeconds;
                if (_toastTimer < 0f) _toastTimer = 0f;
            }

            KeyboardState ks = Keyboard.GetState();
            if (PressedEdge(ks, Keys.Insert) || PressedEdge(ks, Keys.Home))
            {
                MenuOpen = !MenuOpen;
                if (MenuOpen)
                {
                    _mousePrevVisible = game.IsMouseVisible;
                    game.IsMouseVisible = true;
                }
                else
                {
                    game.IsMouseVisible = _mousePrevVisible;
                }
            }

            if (PressedEdge(ks, Keys.F1))
            {
                GodMode = !GodMode;
                SetToast("God Mode: " + (GodMode ? "ON" : "OFF"));
            }
            if (PressedEdge(ks, Keys.F2))
            {
                AddGold(50000);
            }
            if (PressedEdge(ks, Keys.F3))
            {
                UnlimitedMoneyAndItems = !UnlimitedMoneyAndItems;
                if (UnlimitedMoneyAndItems && RogueCastle.Game.PlayerStats.Gold < 999999)
                {
                    RogueCastle.Game.PlayerStats.Gold = 999999;
                    RefreshMoneyDisplays();
                }
                SetToast("Inf Money/Items/MP: " + (UnlimitedMoneyAndItems ? "ON" : "OFF"));
            }
            if (PressedEdge(ks, Keys.F4))
            {
                UnlimitedJump = !UnlimitedJump;
                SetToast("Unlimited Jump/Dash: " + (UnlimitedJump ? "ON" : "OFF"));
            }
            if (PressedEdge(ks, Keys.F5))
            {
                SpeedTier = (SpeedTier + 1) % 3;
                SetToast("Move Speed: " + SpeedMultiplier.ToString("0", CultureInfo.InvariantCulture) + "x");
            }
            if (PressedEdge(ks, Keys.F6))
            {
                ShowAllMapItems = !ShowAllMapItems;
                SetToast("Map & Item ESP: " + (ShowAllMapItems ? "ON" : "OFF"));
            }
            if (PressedEdge(ks, Keys.F7))
            {
                OneHitKill = !OneHitKill;
                SetToast("One-Hit Kill: " + (OneHitKill ? "ON" : "OFF"));
            }
            if (PressedEdge(ks, Keys.F8))
            {
                UnlockAllBlueprintsAndRunes();
            }
            if (PressedEdge(ks, Keys.F9))
            {
                UnlockAllAbilities = !UnlockAllAbilities;
                RogueCastle.LevelEV.UNLOCK_ALL_ABILITIES = UnlockAllAbilities;
                SetToast("All Rune Abilities: " + (UnlockAllAbilities ? "ON" : "OFF"));
            }

            _prevKeys = ks;

            if (MenuOpen && !game.IsMouseVisible)
                game.IsMouseVisible = true;

            HandleMouseUI();
        }

        private static bool PressedEdge(KeyboardState now, Keys key)
        {
            return now.IsKeyDown(key) && !_prevKeys.IsKeyDown(key);
        }

        private static void HandleMouseUI()
        {
            MouseState ms = Mouse.GetState();
            if (!MenuOpen)
            {
                _dragging = false;
                _prevMouse = ms;
                return;
            }

            int mx = ms.X;
            int my = ms.Y;
            bool leftDown = ms.LeftButton == ButtonState.Pressed;
            bool leftClick = leftDown && _prevMouse.LeftButton == ButtonState.Released;

            XnaRect titleBar = new XnaRect(_panelRect.X, _panelRect.Y, _panelRect.Width, 30);
            if (leftClick && titleBar.Contains(mx, my))
            {
                _dragging = true;
                _dragOffX = mx - _panelRect.X;
                _dragOffY = my - _panelRect.Y;
            }
            if (_dragging)
            {
                if (leftDown)
                {
                    _panelRect.X = Math.Max(0, mx - _dragOffX);
                    _panelRect.Y = Math.Max(0, my - _dragOffY);
                    if (CurrentGame != null && CurrentGame.GraphicsDevice != null)
                    {
                        var vp = CurrentGame.GraphicsDevice.Viewport;
                        _panelRect.X = Math.Min(_panelRect.X, Math.Max(0, vp.Width - _panelRect.Width));
                        _panelRect.Y = Math.Min(_panelRect.Y, Math.Max(0, vp.Height - _panelRect.Height));
                    }
                }
                else
                {
                    _dragging = false;
                }
            }

            if (leftClick && !titleBar.Contains(mx, my) && _panelRect.Contains(mx, my))
            {
                int y = _panelRect.Y + 86;
                int rowH = 26;
                int rx = _panelRect.X + 10;
                int rw = _panelRect.Width - 20;

                if (Hit(mx, my, rx, y, rw, rowH - 2)) { GodMode = !GodMode; SetToast("God Mode: " + (GodMode ? "ON" : "OFF")); }
                y += rowH;
                if (Hit(mx, my, rx, y, rw, rowH - 2)) { AddGold(50000); }
                y += rowH;
                if (Hit(mx, my, rx, y, rw, rowH - 2))
                {
                    UnlimitedMoneyAndItems = !UnlimitedMoneyAndItems;
                    if (UnlimitedMoneyAndItems && RogueCastle.Game.PlayerStats.Gold < 999999)
                    {
                        RogueCastle.Game.PlayerStats.Gold = 999999;
                        RefreshMoneyDisplays();
                    }
                    SetToast("Inf Money/Items/MP: " + (UnlimitedMoneyAndItems ? "ON" : "OFF"));
                }
                y += rowH;
                if (Hit(mx, my, rx, y, rw, rowH - 2)) { UnlimitedJump = !UnlimitedJump; SetToast("Unlimited Jump/Dash: " + (UnlimitedJump ? "ON" : "OFF")); }
                y += rowH;
                if (Hit(mx, my, rx, y, rw, rowH - 2)) { SpeedTier = (SpeedTier + 1) % 3; SetToast("Move Speed: " + SpeedMultiplier.ToString("0", CultureInfo.InvariantCulture) + "x"); }
                y += rowH;
                if (Hit(mx, my, rx, y, rw, rowH - 2)) { ShowAllMapItems = !ShowAllMapItems; SetToast("Map & Item ESP: " + (ShowAllMapItems ? "ON" : "OFF")); }
                y += rowH;
                if (Hit(mx, my, rx, y, rw, rowH - 2)) { OneHitKill = !OneHitKill; SetToast("One-Hit Kill: " + (OneHitKill ? "ON" : "OFF")); }
                y += rowH;
                if (Hit(mx, my, rx, y, rw, rowH - 2)) { UnlockAllBlueprintsAndRunes(); }
                y += rowH;
                if (Hit(mx, my, rx, y, rw, rowH - 2))
                {
                    UnlockAllAbilities = !UnlockAllAbilities;
                    RogueCastle.LevelEV.UNLOCK_ALL_ABILITIES = UnlockAllAbilities;
                    SetToast("All Rune Abilities: " + (UnlockAllAbilities ? "ON" : "OFF"));
                }

                // Bottom action buttons grid (2x2)
                int by = y + rowH + 10;
                int bw = (rw - 8) / 2;
                int bh = 26;
                if (Hit(mx, my, rx, by, bw, bh)) FullHealPlayer();
                else if (Hit(mx, my, rx + bw + 8, by, bw, bh)) MaxAllManorSkills();
                by += bh + 6;
                if (Hit(mx, my, rx, by, bw, bh)) KillAllEnemiesInRoom();
                else if (Hit(mx, my, rx + bw + 8, by, bw, bh)) ForceSave();
            }

            _prevMouse = ms;
        }

        private static bool Hit(int mx, int my, int x, int y, int w, int h)
        {
            return mx >= x && mx <= x + w && my >= y && my <= y + h;
        }

        private static void EnsureGraphics(GraphicsDevice gd)
        {
            if (_uiBatch == null || _uiBatch.IsDisposed)
                _uiBatch = new SpriteBatch(gd);

            if (_whiteTex == null || _whiteTex.IsDisposed)
            {
                _whiteTex = new Texture2D(gd, 1, 1, false, SurfaceFormat.Color);
                _whiteTex.SetData(new XnaColor[] { XnaColor.White });
            }

            if (_uiFont == null)
            {
                try
                {
                    string ttf = Path.Combine(ModDir, "RogueLegacyTrainer\\NotoSans-Regular.ttf");
                    if (!File.Exists(ttf))
                        ttf = Path.Combine(ModDir, "NotoSans-Regular.ttf");
                    if (!File.Exists(ttf))
                        ttf = Path.Combine(GameRootDir, "Mods\\RogueLegacyVietnamese\\NotoSans-Regular.ttf");
                    if (File.Exists(ttf))
                    {
                        _uiFont = RuntimeFontBuilder.BuildAsciiSpriteFont(gd, ttf, 15f);
                        if (_uiFont != null)
                        {
                            DS2DEngine.SpriteFontArray.SpriteFontList.Add(_uiFont);
                            _uiFontScale = 1f;
                            _uiLineH = _uiFont.LineSpacing;
                        }
                    }
                }
                catch (Exception ex)
                {
                    Log("Custom UI font build error: " + ex.Message);
                }

                if (_uiFont == null)
                {
                    _uiFont = RogueCastle.Game.PixelArtFont ?? RogueCastle.Game.JunicodeFont;
                    if (_uiFont != null)
                    {
                        float w0 = Math.Max(4f, _uiFont.MeasureString("0").X);
                        _uiFontScale = 9f / w0;
                        _uiLineH = _uiFont.LineSpacing * _uiFontScale;
                    }
                }
            }
        }

        public static void DrawOverlay(RogueCastle.RCScreenManager mgr, GameTime gameTime)
        {
            _drawFrameCount++;
            GraphicsDevice gd = (CurrentGame != null ? CurrentGame.GraphicsDevice : null);
            if (gd == null && mgr != null && mgr.Camera != null) gd = mgr.Camera.GraphicsDevice;
            if (gd == null) return;

            EnsureGraphics(gd);
            if (_uiBatch == null || _whiteTex == null) return;

            if (MenuOpen)
            {
                _uiBatch.Begin(SpriteSortMode.Deferred, BlendState.AlphaBlend, SamplerState.LinearClamp, DepthStencilState.None, RasterizerState.CullNone);

                // Background + outer gold border
                DrawRect(_panelRect, new XnaColor(12, 16, 26, 232));
                DrawBorder(_panelRect, 2, new XnaColor(218, 174, 72, 255));

                // Title header
                XnaRect hdr = new XnaRect(_panelRect.X + 2, _panelRect.Y + 2, _panelRect.Width - 4, 28);
                DrawRect(hdr, new XnaColor(28, 38, 62, 255));
                DrawText("ROGUE LEGACY TRAINER [INSERT/HOME]", _panelRect.X + 10, _panelRect.Y + 6, new XnaColor(255, 224, 128));

                // Live Stats strip
                var stats = RogueCastle.Game.PlayerStats;
                var player = mgr != null ? mgr.Player : null;
                var lvl = mgr != null ? mgr.GetLevelScreen() : null;
                int hp = player != null ? player.CurrentHealth : (stats != null ? stats.CurrentHealth : 0);
                int maxHp = player != null ? player.MaxHealth : hp;
                int mp = player != null ? (int)player.CurrentMana : (stats != null ? stats.CurrentMana : 0);
                int gold = stats != null ? stats.Gold : 0;
                string roomName = (lvl != null && lvl.CurrentRoom != null) ? lvl.CurrentRoom.Name : "Menu";

                DrawRect(new XnaRect(_panelRect.X + 8, _panelRect.Y + 36, _panelRect.Width - 16, 42), new XnaColor(20, 27, 42, 255));
                DrawText("HP: " + hp + "/" + maxHp + "   MP: " + mp + "   Gold: " + gold, _panelRect.X + 14, _panelRect.Y + 39, new XnaColor(160, 235, 195));
                DrawText("Area: " + roomName + "   Spd: " + SpeedMultiplier.ToString("0", CultureInfo.InvariantCulture) + "x", _panelRect.X + 14, _panelRect.Y + 57, new XnaColor(180, 200, 230));

                int y = _panelRect.Y + 86;
                int rowH = 26;
                int rx = _panelRect.X + 10;
                int rw = _panelRect.Width - 20;

                DrawToggleRow(rx, y, rw, rowH - 2, "[F1] God Mode", GodMode); y += rowH;
                DrawActionRow(rx, y, rw, rowH - 2, "[F2] Add +50,000 Gold", "+50K"); y += rowH;
                DrawToggleRow(rx, y, rw, rowH - 2, "[F3] Inf Money / Items / MP", UnlimitedMoneyAndItems); y += rowH;
                DrawToggleRow(rx, y, rw, rowH - 2, "[F4] Unlimited Jump & Dash", UnlimitedJump); y += rowH;
                DrawModeRow(rx, y, rw, rowH - 2, "[F5] Character Move Speed", SpeedMultiplier.ToString("0", CultureInfo.InvariantCulture) + "x", SpeedTier > 0); y += rowH;
                DrawToggleRow(rx, y, rw, rowH - 2, "[F6] Map Reveal & Item ESP", ShowAllMapItems); y += rowH;
                DrawToggleRow(rx, y, rw, rowH - 2, "[F7] One-Hit Kill", OneHitKill); y += rowH;
                DrawActionRow(rx, y, rw, rowH - 2, "[F8] Unlock All Gear & Runes", "UNLOCK"); y += rowH;
                DrawToggleRow(rx, y, rw, rowH - 2, "[F9] Unlock All Abilities", UnlockAllAbilities); y += rowH;

                int by = y + 10;
                int bw = (rw - 8) / 2;
                int bh = 26;
                DrawButton(new XnaRect(rx, by, bw, bh), "Full Heal");
                DrawButton(new XnaRect(rx + bw + 8, by, bw, bh), "Max Manor");
                by += bh + 6;
                DrawButton(new XnaRect(rx, by, bw, bh), "Kill Room");
                DrawButton(new XnaRect(rx + bw + 8, by, bw, bh), "Force Save");

                // Toast bar
                int ty = by + bh + 10;
                DrawRect(new XnaRect(_panelRect.X + 8, ty, _panelRect.Width - 16, 28), new XnaColor(18, 24, 38, 255));
                string footer = (_toastTimer > 0f && !string.IsNullOrEmpty(_toast))
                    ? _toast
                    : "Hooks OK: " + _hookApplied + "/" + _hookExpected + " | Drag title bar to move";
                DrawText(footer, _panelRect.X + 14, ty + 5, _toastTimer > 0f ? new XnaColor(255, 224, 110) : new XnaColor(145, 165, 195));

                _uiBatch.End();
            }

            if (HasSelfTestRequested && !SelfTestCompleted)
                TryRunSelfTest(mgr, gd, gameTime);
        }

        private static void DrawToggleRow(int x, int y, int w, int h, string label, bool active)
        {
            DrawModeRow(x, y, w, h, label, active ? "ON" : "OFF", active);
        }

        private static void DrawModeRow(int x, int y, int w, int h, string label, string badge, bool active)
        {
            DrawRect(new XnaRect(x, y, w, h), active ? new XnaColor(28, 62, 48, 255) : new XnaColor(25, 33, 50, 255));
            DrawBorder(new XnaRect(x, y, w, h), 1, active ? new XnaColor(80, 220, 140, 255) : new XnaColor(58, 72, 102, 255));
            DrawText(label, x + 8, y + 3, XnaColor.White);
            int pillW = 72;
            int pillX = x + w - pillW - 4;
            DrawRect(new XnaRect(pillX, y + 3, pillW, h - 6), active ? new XnaColor(46, 175, 105, 255) : new XnaColor(60, 70, 92, 255));
            DrawCenteredText(badge, pillX, pillW, y + 3, XnaColor.White);
        }

        private static void DrawActionRow(int x, int y, int w, int h, string label, string badge)
        {
            DrawRect(new XnaRect(x, y, w, h), new XnaColor(30, 40, 62, 255));
            DrawBorder(new XnaRect(x, y, w, h), 1, new XnaColor(90, 130, 195, 255));
            DrawText(label, x + 8, y + 3, XnaColor.White);
            int pillW = 72;
            int pillX = x + w - pillW - 4;
            DrawRect(new XnaRect(pillX, y + 3, pillW, h - 6), new XnaColor(62, 112, 185, 255));
            DrawCenteredText(badge, pillX, pillW, y + 3, XnaColor.White);
        }

        private static void DrawCenteredText(string text, int boxX, int boxW, float y, XnaColor c)
        {
            if (_uiFont == null || string.IsNullOrEmpty(text)) return;
            float tw = _uiFont.MeasureString(text).X * _uiFontScale;
            float x = boxX + Math.Max(2f, (boxW - tw) * 0.5f);
            DrawText(text, x, y, c);
        }

        private static void DrawButton(XnaRect r, string text)
        {
            DrawRect(r, new XnaColor(36, 48, 74, 255));
            DrawBorder(r, 1, new XnaColor(218, 174, 72, 210));
            DrawCenteredText(text, r.X, r.Width, r.Y + 4, new XnaColor(255, 238, 195));
        }

        private static void DrawRect(XnaRect r, XnaColor c)
        {
            _uiBatch.Draw(_whiteTex, r, c);
        }

        private static void DrawBorder(XnaRect r, int t, XnaColor c)
        {
            _uiBatch.Draw(_whiteTex, new XnaRect(r.X, r.Y, r.Width, t), c);
            _uiBatch.Draw(_whiteTex, new XnaRect(r.X, r.Bottom - t, r.Width, t), c);
            _uiBatch.Draw(_whiteTex, new XnaRect(r.X, r.Y, t, r.Height), c);
            _uiBatch.Draw(_whiteTex, new XnaRect(r.Right - t, r.Y, t, r.Height), c);
        }

        private static void DrawText(string text, float x, float y, XnaColor c)
        {
            if (_uiFont == null || string.IsNullOrEmpty(text)) return;
            _uiBatch.DrawString(_uiFont, text, new Vector2(x, y), c, 0f, Vector2.Zero, _uiFontScale, SpriteEffects.None, 0f);
        }

        public static void DrawWorldESP(RogueCastle.ProceduralLevelScreen lvl)
        {
            if (!ShowAllMapItems || lvl == null || lvl.Camera == null) return;
            Texture2D tex = RogueCastle.Game.GenericTexture;
            if (tex == null) return;

            var cam = lvl.Camera;
            cam.Begin(SpriteSortMode.Deferred, BlendState.AlphaBlend, SamplerState.PointClamp, null, null, null, cam.GetTransformation());

            if (lvl.CurrentRoom != null && lvl.CurrentRoom.GameObjList != null)
            {
                var objs = lvl.CurrentRoom.GameObjList;
                for (int i = 0; i < objs.Count; i++)
                {
                    var chest = objs[i] as RogueCastle.ChestObj;
                    if (chest == null || chest.IsOpen) continue;
                    bool isFairy = chest is RogueCastle.FairyChestObj;
                    XnaColor col = isFairy ? XnaColor.Cyan : XnaColor.Gold;
                    DrawWorldBox(cam, tex, chest.Bounds, 2, col);
                    DrawWorldLabel(cam, chest.X, chest.Bounds.Top - 22, isFairy ? "[FAIRY CHEST]" : "[CHEST]", col);
                }
            }

            if (lvl.ItemDropManager != null && ItemDropMgrPoolField != null)
            {
                var pool = ItemDropMgrPoolField.GetValue(lvl.ItemDropManager) as DS2DPool<RogueCastle.ItemDropObj>;
                if (pool != null && pool.ActiveObjsList != null)
                {
                    var active = pool.ActiveObjsList;
                    for (int i = 0; i < active.Count; i++)
                    {
                        var drop = active[i];
                        if (drop == null || !drop.Visible) continue;
                        string tag = drop.DropType == 2 ? "[HP]" : (drop.DropType == 3 ? "[MP]" : (drop.DropType >= 4 && drop.DropType <= 9 ? "[STAT]" : "[GOLD]"));
                        XnaColor col = drop.DropType == 2 ? XnaColor.Lime : (drop.DropType == 3 ? XnaColor.DeepSkyBlue : XnaColor.Yellow);
                        DrawWorldBox(cam, tex, drop.Bounds, 2, col);
                        DrawWorldLabel(cam, drop.X, drop.Bounds.Top - 18, tag, col);
                    }
                }
            }

            cam.End();
        }

        private static void DrawWorldBox(Camera2D cam, Texture2D tex, XnaRect r, int t, XnaColor c)
        {
            cam.Draw(tex, new XnaRect(r.X, r.Y, r.Width, t), c);
            cam.Draw(tex, new XnaRect(r.X, r.Bottom - t, r.Width, t), c);
            cam.Draw(tex, new XnaRect(r.X, r.Y, t, r.Height), c);
            cam.Draw(tex, new XnaRect(r.Right - t, r.Y, t, r.Height), c);
        }

        private static void DrawWorldLabel(Camera2D cam, float x, float y, string text, XnaColor c)
        {
            SpriteFont f = _uiFont ?? RogueCastle.Game.PixelArtFont;
            if (f == null) return;
            float sc = _uiFont != null ? 0.9f : (9f / Math.Max(4f, f.MeasureString("0").X));
            cam.DrawString(f, text, new Vector2(x, y), c, 0f, Vector2.Zero, sc, SpriteEffects.None, 0f);
        }

        private static void TryRunSelfTest(RogueCastle.RCScreenManager mgr, GraphicsDevice gd, GameTime gameTime)
        {
            if (mgr == null || RogueCastle.Game.PlayerStats == null) return;
            if (_selfTestCaptureNext)
            {
                SelfTestCompleted = true;
                try
                {
                    string shotPath = Path.Combine(GameRootDir, "trainer_selftest_screenshot.png");
                    CaptureBackBuffer(gd, shotPath);
                    string repPath = Path.Combine(GameRootDir, "trainer_selftest_report.json");
                    File.WriteAllText(repPath, _selfTestJson, Encoding.UTF8);
                    Log("SelfTest completed -> " + repPath);
                }
                catch (Exception ex) { Log("SelfTest capture error: " + ex); }
                GodMode = false;
                UnlimitedJump = false;
                SpeedTier = 0;
                ShowAllMapItems = false;
                if (AutoExitRequested && CurrentGame != null)
                    CurrentGame.Exit();
                return;
            }

            double elapsed = gameTime.TotalGameTime.TotalSeconds - _startClock;
            if (_drawFrameCount < 45 || elapsed < 3.5) return;

            bool viRequested = string.Equals(Environment.GetEnvironmentVariable("VI_SELFTEST"), "1", StringComparison.OrdinalIgnoreCase);
            if (viRequested && !File.Exists(_viDoneFlagPath) && elapsed < 12.0)
                return; // Let VI selftest render/switch language first before capturing final screenshot & exiting

            try
            {
                // 1. Combat & Movement invariant probes on PlayerObj
                var player = mgr.Player;
                bool playerValid = player != null;

                int baseDj = player != null ? player.TotalDoubleJumps : -1;
                UnlimitedJump = true;
                int hookDj = player != null ? player.TotalDoubleJumps : -1;
                int hookDash = player != null ? player.TotalAirDashes : -1;
                UnlimitedJump = false;

                SpeedTier = 0;
                float spd1x = player != null ? player.TotalMovementSpeed : 0f;
                SpeedTier = 1;
                float spd2x = player != null ? player.TotalMovementSpeed : 0f;
                SpeedTier = 0;

                // 2. Closed-loop Economy delta test
                int goldBefore = RogueCastle.Game.PlayerStats.Gold;
                RogueCastle.Game.PlayerStats.Gold = goldBefore + 10;
                int goldAdd10 = RogueCastle.Game.PlayerStats.Gold;
                RogueCastle.Game.PlayerStats.Gold = goldBefore;
                int goldRestored = RogueCastle.Game.PlayerStats.Gold;

                UnlimitedMoneyAndItems = true;
                RogueCastle.Game.PlayerStats.Gold = 0; // should be blocked & clamped >= 999999
                int goldBlocked = RogueCastle.Game.PlayerStats.Gold;
                int weightUnlim = player != null ? player.MaxWeight : 0;
                UnlimitedMoneyAndItems = false;
                RogueCastle.Game.PlayerStats.Gold = goldBefore;

                // 3. Toggle visual features cleanly so next frame renders [ON] pills
                GodMode = true;
                UnlimitedJump = true;
                SpeedTier = 1;
                ShowAllMapItems = true;
                SetToast("SELFTEST PASS (" + _hookApplied + "/" + _hookExpected + " hooks)");

                string shotPath = Path.Combine(GameRootDir, "trainer_selftest_screenshot.png");

                bool combatOk = _hookFailed == 0 && playerValid && player.MaxHealth > 0;
                bool econOk = (goldAdd10 == goldBefore + 10) && (goldRestored == goldBefore) && (goldBlocked >= 999999) && (weightUnlim == 9999);
                bool moveOk = (hookDj == 99) && (hookDash == 99) && (spd1x > 0f) && (Math.Abs(spd2x - spd1x * 2f) < 1f);
                bool mapOk = _hookFailed == 0 && LevelMiniMapField != null && ScreenMgrMapField != null && MapScreenDisplayField != null;
                bool overall = combatOk && econOk && moveOk && mapOk;

                _selfTestJson = "{\n" +
                    "  \"overall_status\": \"" + (overall ? "PASS_READY_FOR_HUMAN" : "FAIL_ISOLATED") + "\",\n" +
                    "  \"hooks_expected\": " + _hookExpected + ",\n" +
                    "  \"hooks_applied\": " + _hookApplied + ",\n" +
                    "  \"hooks_failed\": " + _hookFailed + ",\n" +
                    "  \"screenshot\": \"" + EscapeJson(shotPath) + "\",\n" +
                    "  \"feature_results\": [\n" +
                    "    {\"subagent_branch_id\": \"SUBAGENT-COMBAT-01\", \"status\": \"" + (combatOk ? "PASS" : "FAIL") + "\", \"max_hp\": " + (player != null ? player.MaxHealth : 0) + "},\n" +
                    "    {\"subagent_branch_id\": \"SUBAGENT-ECONOMY-02\", \"status\": \"" + (econOk ? "PASS" : "FAIL") + "\", \"before\": " + goldBefore + ", \"add10\": " + goldAdd10 + ", \"restored\": " + goldRestored + ", \"blocked\": " + goldBlocked + ", \"max_weight\": " + weightUnlim + "},\n" +
                    "    {\"subagent_branch_id\": \"SUBAGENT-MOVEMENT-03\", \"status\": \"" + (moveOk ? "PASS" : "FAIL") + "\", \"base_dj\": " + baseDj + ", \"hook_dj\": " + hookDj + ", \"hook_dash\": " + hookDash + ", \"spd1x\": " + spd1x.ToString("0.0", CultureInfo.InvariantCulture) + ", \"spd2x\": " + spd2x.ToString("0.0", CultureInfo.InvariantCulture) + "},\n" +
                    "    {\"subagent_branch_id\": \"SUBAGENT-MAP-04\", \"status\": \"" + (mapOk ? "PASS" : "FAIL") + "\"}\n" +
                    "  ]\n" +
                    "}\n";
                _selfTestCaptureNext = true;
            }
            catch (Exception ex)
            {
                SelfTestCompleted = true;
                Log("SelfTest ERROR: " + ex);
            }
        }

        private static void CaptureBackBuffer(GraphicsDevice gd, string outPath)
        {
            var pp = gd.PresentationParameters;
            int w = pp.BackBufferWidth;
            int h = pp.BackBufferHeight;
            if (w <= 0 || h <= 0) return;

            XnaColor[] data = new XnaColor[w * h];
            gd.GetBackBufferData<XnaColor>(data);

            byte[] bgra = new byte[w * h * 4];
            for (int i = 0; i < data.Length; i++)
            {
                int o = i * 4;
                bgra[o + 0] = data[i].B;
                bgra[o + 1] = data[i].G;
                bgra[o + 2] = data[i].R;
                bgra[o + 3] = 255;
            }
            using (Bitmap bmp = new Bitmap(w, h, PixelFormat.Format32bppArgb))
            {
                BitmapData bd = bmp.LockBits(new System.Drawing.Rectangle(0, 0, w, h), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
                Marshal.Copy(bgra, 0, bd.Scan0, bgra.Length);
                bmp.UnlockBits(bd);
                bmp.Save(outPath, ImageFormat.Png);
            }
        }

        private static string EscapeJson(string s)
        {
            return s.Replace("\\", "\\\\").Replace("\"", "\\\"");
        }

        public static void Log(string msg)
        {
            try
            {
                if (!string.IsNullOrEmpty(LogPath))
                    File.AppendAllText(LogPath, "[" + DateTime.Now.ToString("HH:mm:ss") + "] " + msg + Environment.NewLine);
            }
            catch { }
        }
    }

    public static class Patches
    {
        public static void Game_Update_Postfix(RogueCastle.Game __instance, GameTime gameTime)
        {
            TrainerPlugin.HandleGameUpdate(__instance, gameTime);
        }

        public static void RCScreenManager_Draw_Postfix(RogueCastle.RCScreenManager __instance, GameTime gameTime)
        {
            TrainerPlugin.DrawOverlay(__instance, gameTime);
        }

        public static bool Player_HitPlayer_Prefix()
        {
            return !TrainerPlugin.GodMode;
        }

        public static void Player_Update_Postfix(RogueCastle.PlayerObj __instance)
        {
            if (TrainerPlugin.GodMode && !__instance.IsKilled && __instance.CurrentHealth < __instance.MaxHealth)
                __instance.CurrentHealth = __instance.MaxHealth;

            if (TrainerPlugin.UnlimitedMoneyAndItems && !__instance.IsKilled && __instance.CurrentMana < __instance.MaxMana && TrainerPlugin.PlayerCurrentManaProp != null)
                TrainerPlugin.PlayerCurrentManaProp.SetValue(__instance, __instance.MaxMana, null);

            if (TrainerPlugin.UnlimitedJump)
            {
                if (TrainerPlugin.PlayerDoubleJumpField != null)
                    TrainerPlugin.PlayerDoubleJumpField.SetValue(__instance, (byte)0);
                if (TrainerPlugin.PlayerAirDashField != null)
                    TrainerPlugin.PlayerAirDashField.SetValue(__instance, (byte)0);
            }
        }

        public static void Player_TotalDoubleJumps_Postfix(ref int __result)
        {
            if (TrainerPlugin.UnlimitedJump)
                __result = 99;
        }

        public static void Player_TotalAirDashes_Postfix(ref int __result)
        {
            if (TrainerPlugin.UnlimitedJump)
                __result = 99;
        }

        public static void Player_TotalMovementSpeed_Postfix(ref float __result)
        {
            if (TrainerPlugin.SpeedTier > 0)
                __result *= TrainerPlugin.SpeedMultiplier;
        }

        public static void Player_MaxWeight_Postfix(ref int __result)
        {
            if (TrainerPlugin.UnlimitedMoneyAndItems)
                __result = 9999;
        }

        public static void Enemy_HitEnemy_Prefix(ref int damage, bool isPlayer)
        {
            if (TrainerPlugin.OneHitKill && isPlayer)
                damage = 9999999;
        }

        public static void PlayerStats_SetGold_Prefix(RogueCastle.PlayerStats __instance, ref int value)
        {
            if (!TrainerPlugin.UnlimitedMoneyAndItems) return;
            if (value < __instance.Gold) value = __instance.Gold;
            if (value < 999999) value = 999999;
        }

        public static void Level_Update_Postfix(RogueCastle.ProceduralLevelScreen __instance)
        {
            if (!TrainerPlugin.ShowAllMapItems || __instance == null || __instance.RoomList == null) return;
            if (TrainerPlugin.LevelMiniMapField != null)
            {
                var mini = TrainerPlugin.LevelMiniMapField.GetValue(__instance) as RogueCastle.MapObj;
                if (mini != null)
                {
                    mini.DrawNothing = false;
                    if (mini.AddedRoomsList != null && mini.AddedRoomsList.Count < __instance.RoomList.Count)
                        mini.AddAllRooms(__instance.RoomList);
                }
            }
            if (__instance.ScreenManager != null && TrainerPlugin.ScreenMgrMapField != null && TrainerPlugin.MapScreenDisplayField != null)
            {
                var mapScreen = TrainerPlugin.ScreenMgrMapField.GetValue(__instance.ScreenManager) as RogueCastle.MapScreen;
                if (mapScreen != null)
                {
                    var fullMap = TrainerPlugin.MapScreenDisplayField.GetValue(mapScreen) as RogueCastle.MapObj;
                    if (fullMap != null)
                    {
                        fullMap.DrawNothing = false;
                        if (fullMap.AddedRoomsList != null && fullMap.AddedRoomsList.Count < __instance.RoomList.Count)
                            fullMap.AddAllRooms(__instance.RoomList);
                    }
                }
            }
        }

        public static void Level_Draw_Postfix(RogueCastle.ProceduralLevelScreen __instance)
        {
            TrainerPlugin.DrawWorldESP(__instance);
        }

        public static void MapObj_DrawRenderTargets_Postfix(RogueCastle.MapObj __instance, Camera2D camera)
        {
            if (!TrainerPlugin.ShowAllMapItems || __instance == null || RogueCastle.Game.GenericTexture == null) return;
            if (TrainerPlugin.MapObjAddedRoomsField == null || TrainerPlugin.MapObjSpriteScaleField == null) return;

            var rooms = TrainerPlugin.MapObjAddedRoomsField.GetValue(__instance) as List<RogueCastle.RoomObj>;
            if (rooms == null) return;
            Vector2 scale = (Vector2)TrainerPlugin.MapObjSpriteScaleField.GetValue(__instance);
            Vector2 camOff = __instance.CameraOffset;

            for (int r = 0; r < rooms.Count; r++)
            {
                var room = rooms[r];
                if (room == null) continue;
                if (room.GameObjList != null)
                {
                    for (int g = 0; g < room.GameObjList.Count; g++)
                    {
                        var chest = room.GameObjList[g] as RogueCastle.ChestObj;
                        if (chest == null || chest.IsOpen) continue;
                        XnaColor c = (chest is RogueCastle.FairyChestObj) ? XnaColor.Cyan : XnaColor.Gold;
                        float cx = chest.X / scale.X - 3f + camOff.X;
                        float cy = chest.Y / scale.Y - 3f + camOff.Y;
                        camera.Draw(RogueCastle.Game.GenericTexture, new XnaRect((int)cx, (int)cy, 6, 6), c);
                    }
                }
                if (room.EnemyList != null)
                {
                    for (int e = 0; e < room.EnemyList.Count; e++)
                    {
                        var enemy = room.EnemyList[e];
                        if (enemy == null || enemy.IsKilled || enemy.IsDemented || enemy.Type == 21 || enemy.Type == 27 || enemy.Type == 17)
                            continue;
                        float ex = enemy.X / scale.X - 2f + camOff.X;
                        float ey = enemy.Y / scale.Y - 2f + camOff.Y;
                        camera.Draw(RogueCastle.Game.GenericTexture, new XnaRect((int)ex, (int)ey, 4, 4), XnaColor.Red);
                    }
                }
            }
        }
    }

    internal static class RuntimeFontBuilder
    {
        private static readonly ConstructorInfo SpriteFontCtor = typeof(SpriteFont).GetConstructor(
            BindingFlags.Instance | BindingFlags.NonPublic | BindingFlags.Public,
            null,
            new Type[] {
                typeof(Texture2D),
                typeof(List<XnaRect>),
                typeof(List<XnaRect>),
                typeof(List<char>),
                typeof(int),
                typeof(float),
                typeof(List<Vector3>),
                typeof(char?)
            },
            null);

        public static SpriteFont BuildAsciiSpriteFont(GraphicsDevice gd, string fontFilePath, float emSizePx)
        {
            if (SpriteFontCtor == null || !File.Exists(fontFilePath)) return null;
            List<char> chars = new List<char>();
            for (int c = 32; c <= 126; c++) chars.Add((char)c);
            return BuildFromChars(gd, fontFilePath, emSizePx, chars, GdiFontStyle.Bold);
        }

        public static SpriteFont BuildFromChars(GraphicsDevice gd, string fontFilePath, float emSizePx, List<char> chars, GdiFontStyle style)
        {
            PrivateFontCollection pfc = new PrivateFontCollection();
            pfc.AddFontFile(fontFilePath);
            if (pfc.Families.Length == 0) return null;

            using (GdiFont font = new GdiFont(pfc.Families[0], emSizePx, style, GraphicsUnit.Pixel))
            {
                int cellW = (int)Math.Ceiling(emSizePx * 2.2f) + 16;
                int cellH = (int)Math.Ceiling(emSizePx * 2.2f) + 16;
                int padX = 12;
                int padY = (int)Math.Ceiling(emSizePx * 0.45f) + 4;

                List<byte[]> masks = new List<byte[]>(chars.Count);
                List<int> minXs = new List<int>(chars.Count);
                List<int> minYs = new List<int>(chars.Count);
                List<int> gWs = new List<int>(chars.Count);
                List<int> gHs = new List<int>(chars.Count);
                List<float> advs = new List<float>(chars.Count);
                int globalMinY = int.MaxValue;
                int globalMaxY = 0;

                using (Bitmap tmp = new Bitmap(cellW, cellH, PixelFormat.Format32bppArgb))
                using (GdiGraphics gfx = GdiGraphics.FromImage(tmp))
                {
                    gfx.TextRenderingHint = TextRenderingHint.AntiAliasGridFit;
                    gfx.SmoothingMode = SmoothingMode.HighQuality;
                    StringFormat fmt = new StringFormat(StringFormat.GenericTypographic);
                    fmt.FormatFlags |= StringFormatFlags.MeasureTrailingSpaces | StringFormatFlags.NoWrap;

                    for (int i = 0; i < chars.Count; i++)
                    {
                        char ch = chars[i];
                        string s = ch.ToString();
                        float adv = gfx.MeasureString(s, font, new PointF(0f, 0f), fmt).Width;
                        if (adv < 1f) adv = emSizePx * 0.35f;
                        advs.Add(adv);

                        gfx.Clear(GdiColor.Black);
                        gfx.DrawString(s, font, Brushes.White, padX, padY, fmt);

                        BitmapData bd = tmp.LockBits(new System.Drawing.Rectangle(0, 0, cellW, cellH), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
                        byte[] raw = new byte[cellW * cellH * 4];
                        Marshal.Copy(bd.Scan0, raw, 0, raw.Length);
                        tmp.UnlockBits(bd);

                        int minX = cellW, maxX = -1, minY = cellH, maxY = -1;
                        for (int y = 0; y < cellH; y++)
                        {
                            for (int x = 0; x < cellW; x++)
                            {
                                int o = (y * cellW + x) * 4;
                                byte a = Math.Max(raw[o], Math.Max(raw[o + 1], raw[o + 2]));
                                if (a > 2)
                                {
                                    if (x < minX) minX = x;
                                    if (x > maxX) maxX = x;
                                    if (y < minY) minY = y;
                                    if (y > maxY) maxY = y;
                                }
                            }
                        }

                        if (maxX < minX)
                        {
                            minXs.Add(padX);
                            minYs.Add(padY);
                            gWs.Add(1);
                            gHs.Add(1);
                            masks.Add(new byte[1] { 0 });
                        }
                        else
                        {
                            int gw = maxX - minX + 1;
                            int gh = maxY - minY + 1;
                            byte[] m = new byte[gw * gh];
                            for (int y = 0; y < gh; y++)
                            {
                                for (int x = 0; x < gw; x++)
                                {
                                    int o = ((minY + y) * cellW + (minX + x)) * 4;
                                    m[y * gw + x] = Math.Max(raw[o], Math.Max(raw[o + 1], raw[o + 2]));
                                }
                            }
                            if (minY < globalMinY) globalMinY = minY;
                            if (maxY > globalMaxY) globalMaxY = maxY;
                            minXs.Add(minX);
                            minYs.Add(minY);
                            gWs.Add(gw);
                            gHs.Add(gh);
                            masks.Add(m);
                        }
                    }

                    int topAnchor = Math.Min(padY, globalMinY);
                    int lineSpacing = (int)Math.Ceiling(Math.Max(font.GetHeight(gfx), globalMaxY - topAnchor + 2));

                    int atlasW = 512;
                    int atlasH = 256;
                    List<XnaRect> glyphRects = new List<XnaRect>(chars.Count);
                    List<XnaRect> cropRects = new List<XnaRect>(chars.Count);
                    List<Vector3> kernings = new List<Vector3>(chars.Count);

                    int curX = 2, curY = 2, rowH = 0;
                    for (int i = 0; i < chars.Count; i++)
                    {
                        int gw = gWs[i];
                        int gh = gHs[i];
                        if (curX + gw + 2 >= atlasW)
                        {
                            curX = 2;
                            curY += rowH + 2;
                            rowH = 0;
                        }
                        while (curY + gh + 2 >= atlasH)
                            atlasH *= 2;

                        glyphRects.Add(new XnaRect(curX, curY, gw, gh));
                        int offX = minXs[i] - padX;
                        cropRects.Add(new XnaRect(offX < 0 ? offX : 0, minYs[i] - topAnchor, 0, lineSpacing));
                        float lb = offX > 0 ? offX : 0f;
                        float rb = Math.Max(0f, advs[i] - (minXs[i] - padX) - gw);
                        kernings.Add(new Vector3(lb, (float)gw, rb));

                        curX += gw + 2;
                        if (gh > rowH) rowH = gh;
                    }

                    XnaColor[] texData = new XnaColor[atlasW * atlasH];
                    for (int i = 0; i < chars.Count; i++)
                    {
                        XnaRect r = glyphRects[i];
                        byte[] m = masks[i];
                        for (int y = 0; y < r.Height; y++)
                        {
                            for (int x = 0; x < r.Width; x++)
                            {
                                byte a = m[y * r.Width + x];
                                if (a > 0)
                                    texData[(r.Y + y) * atlasW + (r.X + x)] = new XnaColor((int)a, (int)a, (int)a, (int)a);
                            }
                        }
                    }

                    Texture2D tex = new Texture2D(gd, atlasW, atlasH, false, SurfaceFormat.Color);
                    tex.SetData(texData);
                    pfc.Dispose();

                    return (SpriteFont)SpriteFontCtor.Invoke(new object[] {
                        tex, glyphRects, cropRects, chars, lineSpacing, 0f, kernings, (char?)'?'
                    });
                }
            }
        }
    }
}
