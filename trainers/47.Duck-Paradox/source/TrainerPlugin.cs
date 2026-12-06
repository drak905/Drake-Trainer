using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using BepInEx;
using BepInEx.Configuration;
using BepInEx.Logging;
using HarmonyLib;
using UnityEngine;
using UnityEngine.InputSystem;
using UnityEngine.SceneManagement;
using UnityEngine.Tilemaps;

namespace DuckParadoxTrainer
{
    [BepInPlugin("drake.duckparadox.trainer", "Duck Paradox Trainer", "1.0.0")]
    public class TrainerPlugin : BaseUnityPlugin
    {
        internal static TrainerPlugin Instance;
        internal static ManualLogSource LogSrc;

        // Feature toggles
        public static bool GodMode;
        public static bool UnlimitedResources;
        public static bool UnlimitedJump;
        public static int SpeedIdx; // 0=OFF(1x), 1=2.0x, 2=3.0x, 3=1.5x
        private static readonly float[] SpeedSteps = { 1.0f, 2.0f, 3.0f, 1.5f };
        public static bool ShowEsp;
        public static bool OneHitKill;

        public static bool ShowMenu = true;
        public static bool MenuVi;
        public static int GodBlockedCount;
        public static int OhkCount;
        public static int JumpResetCount;

        private static ConfigEntry<bool> _cfgMenuVi;
        private static string _toastMsg = "";
        private static float _toastUntil;
        private Rect _winRect = new Rect(Screen.width > 420 ? Screen.width - 376 : 20, 20, 356, 468);
        private bool _winPosInit;

        // Cached reflection fields for private mechanics
        private static readonly FieldInfo F_CurMoveSpeed = AccessTools.Field(typeof(PlayerModeDefault), "curMovementSpeed");
        private static readonly FieldInfo F_MaxHorzVel = AccessTools.Field(typeof(PlayerModeDefault), "maxHorzVelocity");
        private static readonly FieldInfo F_DuckUpgradedMax = AccessTools.Field(typeof(PlayerModeDuck), "upgradedMaxSpeed");
        private static readonly FieldInfo F_DoubleJump = AccessTools.Field(typeof(PlayerModeDefault), "doubleJump");
        private static readonly FieldInfo F_DashCharges = AccessTools.Field(typeof(PlayerModeDefault), "dashCharges");
        private static readonly FieldInfo F_TmSoulsAbsorbed = AccessTools.Field(typeof(TimeMachine), "soulsAbsorbed");
        private static readonly FieldInfo F_TmDuckReturned = AccessTools.Field(typeof(TimeMachine), "duckReturned");
        private static readonly MethodInfo M_TmCharge = AccessTools.Method(typeof(TimeMachine), "ChargeTimeMachine");
        private static readonly FieldInfo F_GunDiscoCharged = AccessTools.Field(typeof(PlayerAimGun), "m_DiscoBallCharged");
        private static readonly FieldInfo F_GunPocketCharged = AccessTools.Field(typeof(PlayerAimGun), "m_PocketDuckinatorCharged");
        private static readonly FieldInfo F_GunPocketCd = AccessTools.Field(typeof(PlayerAimGun), "pocketDuckinatorCooldown");
        private static readonly FieldInfo F_HideTilemapRef = AccessTools.Field(typeof(HideTilemap), "tilemap");

        private static Player _cachedPlayer;
        private static float _baseDefaultCurSpeed = -1f;
        private static float _baseDefaultMaxHorz = -1f;
        private static float _baseDefaultMaxSpeed = -1f;
        private static float _baseDuckMaxSpeed = -1f;
        private static float _baseDuckDragSpeed = -1f;
        private static float _lastEffectiveMoveSpeed;

        private static readonly List<EspEntry> _espCache = new List<EspEntry>(64);
        private static float _nextEspScan;
        private static float _nextSecretScan;

        // GUI styles & textures
        private static Font _uiFont;
        private static Texture2D _texBg, _texHdr, _texOn, _texOff, _texAct, _texBadge;
        private static GUIStyle _sBg, _sTitle, _sSub, _sBtnRow, _sKey, _sPillOn, _sPillOff, _sPillAct, _sEsp, _sMini;

        // Selftest instrumentation (only active if DP_SELFTEST_CMD env var is set)
        private static string _selftestCmdPath;
        private static string _selftestLogPath;
        private static string _lastCmd = "";
        private static float _nextCmdPoll;

        private struct EspEntry
        {
            public Transform Tr;
            public string Label;
            public Color Col;
        }

        private void Awake()
        {
            Instance = this;
            LogSrc = Logger;
            try { gameObject.hideFlags |= HideFlags.HideAndDontSave; } catch { }
            _cfgMenuVi = Config.Bind("UI", "VietnameseMenu", false, "Display trainer menu in Vietnamese");
            MenuVi = _cfgMenuVi.Value;

            _selftestCmdPath = Environment.GetEnvironmentVariable("DP_SELFTEST_CMD");
            _selftestLogPath = Environment.GetEnvironmentVariable("DP_SELFTEST_LOG");

            var harmony = new Harmony("drake.duckparadox.trainer");
            try
            {
                harmony.PatchAll(typeof(Hooks));
            }
            catch (Exception ex)
            {
                LogSrc.LogError("Harmony PatchAll error: " + ex);
            }
            SceneManager.sceneLoaded += OnSceneLoaded;
            LogSrc.LogInfo("DuckParadoxTrainer v1.0.0 loaded. [F11/Insert] toggle menu, [F12] EN/VI.");
            WriteSelftest("INIT_OK scene=" + SceneManager.GetActiveScene().name);
        }

        private void OnSceneLoaded(Scene s, LoadSceneMode m)
        {
            _cachedPlayer = null;
            _baseDefaultCurSpeed = -1f;
            _espCache.Clear();
            WriteSelftest("SCENE_LOADED " + s.name);
        }

        private static Player FindPlayer()
        {
            if (_cachedPlayer != null) return _cachedPlayer;
            _cachedPlayer = FindObjectOfType<Player>();
            return _cachedPlayer;
        }

        private static float SpeedMult => SpeedSteps[SpeedIdx];

        private void Update()
        {
            PollHotkeys();
            PollSelftest();

            var p = FindPlayer();
            if (p != null)
            {
                if (GodMode)
                {
                    p.godMode = true;
                }

                if (UnlimitedResources)
                {
                    MaintainUnlimitedResources(p);
                }

                if (UnlimitedJump && p.pmDefault != null)
                {
                    MaintainUnlimitedJump(p.pmDefault);
                }
            }

            if (ShowEsp && Time.unscaledTime >= _nextEspScan)
            {
                _nextEspScan = Time.unscaledTime + 0.35f;
                RefreshEspList();
            }

            if (Time.unscaledTime >= _nextSecretScan)
            {
                _nextSecretScan = Time.unscaledTime + 0.5f;
                ApplySecretTilemapAlpha(ShowEsp ? 0.22f : 1.0f);
            }
        }

        private static void MaintainUnlimitedResources(Player p)
        {
            if (p.fuelState != null)
            {
                if (p.fuelState.maxFuel < 100f) p.fuelState.maxFuel = 100f;
                p.fuelState.currentFuel = p.fuelState.maxFuel;
            }
            var gs = GameStateService.Instance;
            if (gs != null && gs.GameState != null && gs.Lives < 9)
            {
                gs.Lives = 9;
            }
            if (!p.shieldIsActive && !Player.dead)
            {
                try { p.ActivateShield(); } catch { }
            }
            if (p.playerAimGun != null)
            {
                if (p.playerAimGun.gigaLaserCharges < 9) p.playerAimGun.gigaLaserCharges = 9;
                if (p.playerAimGun.explosiveBulletCharges < 9) p.playerAimGun.explosiveBulletCharges = 9;
                try
                {
                    F_GunPocketCd?.SetValue(p.playerAimGun, 0f);
                    F_GunDiscoCharged?.SetValue(p.playerAimGun, true);
                    F_GunPocketCharged?.SetValue(p.playerAimGun, true);
                }
                catch { }
            }
            var pts = p.PointsScriptSurvivalMode ?? FindObjectOfType<PointsScript>();
            if (pts != null && pts.scoreValue < 99999)
            {
                pts.scoreValue = 99999;
            }
        }

        private static void MaintainUnlimitedJump(PlayerModeDefault pmd)
        {
            F_DoubleJump?.SetValue(pmd, true);
            if (pmd.upgradeExtraJumps < 99) pmd.upgradeExtraJumps = 99;
            F_DashCharges?.SetValue(pmd, Mathf.Max(1, pmd.maxDashCharges));
            RiftSlash.groundCharge = true;
        }

        private static void ApplySecretTilemapAlpha(float alpha)
        {
            foreach (var h in FindObjectsOfType<HideTilemap>())
            {
                if (h == null) continue;
                var tm = F_HideTilemapRef?.GetValue(h) as Tilemap ?? h.GetComponent<Tilemap>();
                if (tm != null && Mathf.Abs(tm.color.a - alpha) > 0.05f)
                {
                    var c = tm.color;
                    c.a = alpha;
                    tm.color = c;
                }
            }
        }

        private static void RefreshEspList()
        {
            _espCache.Clear();
            void AddMany<T>(string tagEn, string tagVi, Color col, Func<T, bool> filter = null) where T : Component
            {
                foreach (var o in FindObjectsOfType<T>())
                {
                    if (o == null || !o.gameObject.activeInHierarchy) continue;
                    if (filter != null && !filter(o)) continue;
                    _espCache.Add(new EspEntry { Tr = o.transform, Label = MenuVi ? tagVi : tagEn, Col = col });
                }
            }
            AddMany<Duck>("Duck", "Vit", new Color(1f, 0.85f, 0.2f));
            AddMany<Duckling>("Duckling", "VitCon", new Color(1f, 0.92f, 0.45f));
            AddMany<WeaponPickUp>("Item", "VatPham", new Color(0.22f, 0.9f, 0.55f), w => !w.used);
            AddMany<PickUpOneUse>("Pickup", "Nhat", new Color(0.22f, 0.9f, 0.55f));
            AddMany<shieldPickUp>("Shield", "Khien", new Color(0.35f, 0.78f, 1f));
            AddMany<KronoBit>("Kronit", "Kronit", new Color(0.38f, 0.88f, 1f), k => !k.fake);
            AddMany<SecretPathBlock>("Secret", "BiMat", new Color(0.95f, 0.55f, 1f));
            AddMany<TimeMachine>("TimeMach", "CoMay", new Color(0.75f, 0.55f, 1f));
            AddMany<LevelPortal>("Portal", "Cong", new Color(0.75f, 0.55f, 1f));
        }

        private static bool WasKeyPressed(KeyCode kc, Key inputSysKey)
        {
            try
            {
                if (Input.GetKeyDown(kc)) return true;
            }
            catch { }
            try
            {
                var kb = Keyboard.current;
                if (kb != null && kb[inputSysKey].wasPressedThisFrame) return true;
            }
            catch { }
            return false;
        }

        private void PollHotkeys()
        {
            if (WasKeyPressed(KeyCode.F1, Key.F1)) ToggleGodMode();
            if (WasKeyPressed(KeyCode.F2, Key.F2)) ActionAddResources();
            if (WasKeyPressed(KeyCode.F3, Key.F3)) ToggleUnlimitedResources();
            if (WasKeyPressed(KeyCode.F4, Key.F4)) ToggleUnlimitedJump();
            if (WasKeyPressed(KeyCode.F5, Key.F5)) CycleSpeed();
            if (WasKeyPressed(KeyCode.F6, Key.F6)) ToggleEsp();
            if (WasKeyPressed(KeyCode.F7, Key.F7)) ToggleOhk();
            if (WasKeyPressed(KeyCode.F8, Key.F8)) ActionFullHeal();
            if (WasKeyPressed(KeyCode.F9, Key.F9)) ActionChargeTimeMachine();
            if (WasKeyPressed(KeyCode.F10, Key.F10)) ActionKillAllEnemies();
            if (WasKeyPressed(KeyCode.F11, Key.F11) || WasKeyPressed(KeyCode.Insert, Key.Insert)) ShowMenu = !ShowMenu;
            if (WasKeyPressed(KeyCode.F12, Key.F12)) ToggleLanguage();
        }

        // -------------------------------------------------------- Actions
        public static void Toast(string msg)
        {
            _toastMsg = msg;
            _toastUntil = Time.unscaledTime + 3.5f;
            LogSrc?.LogInfo(msg);
        }

        public static void ToggleGodMode()
        {
            GodMode = !GodMode;
            var p = FindPlayer();
            if (p != null) p.godMode = GodMode;
            Toast(MenuVi ? ("Bat tu: " + (GodMode ? "BAT" : "TAT")) : ("God Mode: " + (GodMode ? "ON" : "OFF")));
        }

        public static void ActionAddResources()
        {
            var p = FindPlayer();
            var gs = GameStateService.Instance;
            int added = 0;
            if (gs != null && gs.GameState != null)
            {
                gs.Lives = Mathf.Min(99, gs.Lives + 5);
                added++;
            }
            var pts = p?.PointsScriptSurvivalMode ?? FindObjectOfType<PointsScript>();
            if (pts != null)
            {
                pts.scoreValue += 10000;
                added++;
            }
            if (p != null && p.fuelState != null)
            {
                p.fuelState.currentFuel = Mathf.Max(100f, p.fuelState.maxFuel);
                added++;
            }
            var tm = FindObjectOfType<TimeMachine>();
            if (tm != null && !tm.isCharged)
            {
                try { tm.chargeEnergyWithKronos(50); } catch { }
            }
            Toast(MenuVi ? "Da cong +10.000 Diem / +5 Mang / Day Nang Luong" : "Added +10,000 Pts / +5 Lives / Full Fuel");
        }

        public static void ToggleUnlimitedResources()
        {
            UnlimitedResources = !UnlimitedResources;
            var p = FindPlayer();
            if (UnlimitedResources && p != null) MaintainUnlimitedResources(p);
            Toast(MenuVi ? ("Tai nguyen vo han: " + (UnlimitedResources ? "BAT" : "TAT")) : ("Unlimited Fuel/Lives/Pts: " + (UnlimitedResources ? "ON" : "OFF")));
        }

        public static void ToggleUnlimitedJump()
        {
            UnlimitedJump = !UnlimitedJump;
            var p = FindPlayer();
            if (p?.pmDefault != null)
            {
                if (UnlimitedJump) MaintainUnlimitedJump(p.pmDefault);
                else p.pmDefault.upgradeExtraJumps = GameStateService.Instance != null ? GameStateService.Instance.GetUpgradeStack(Player.upgradeIdx_02_DuckPack) : 0;
            }
            Toast(MenuVi ? ("Nhay & Luot vo han: " + (UnlimitedJump ? "BAT" : "TAT")) : ("Unlimited Jump & Dash: " + (UnlimitedJump ? "ON" : "OFF")));
        }

        public static void CycleSpeed()
        {
            SpeedIdx = (SpeedIdx + 1) % SpeedSteps.Length;
            float m = SpeedMult;
            if (Mathf.Approximately(m, 1.0f))
            {
                RestoreSpeed();
                Toast(MenuVi ? "Toc do: 1.0x (MAC DINH)" : "Move Speed: 1.0x (OFF)");
            }
            else
            {
                Toast(MenuVi ? string.Format("Toc do: {0:0.0}x", m) : string.Format("Move Speed: {0:0.0}x", m));
            }
        }

        private static void RestoreSpeed()
        {
            var p = FindPlayer();
            if (p == null) return;
            if (p.pmDefault != null && _baseDefaultCurSpeed > 0f)
            {
                F_CurMoveSpeed?.SetValue(p.pmDefault, _baseDefaultCurSpeed);
                F_MaxHorzVel?.SetValue(p.pmDefault, _baseDefaultMaxHorz);
                p.pmDefault.maxSpeed = _baseDefaultMaxSpeed;
            }
            if (p.pmDuck != null && _baseDuckMaxSpeed > 0f)
            {
                p.pmDuck.maxSpeed = _baseDuckMaxSpeed;
                p.pmDuck.dragSpeed = _baseDuckDragSpeed;
            }
        }

        public static void ToggleEsp()
        {
            ShowEsp = !ShowEsp;
            if (ShowEsp) RefreshEspList();
            else
            {
                _espCache.Clear();
                ApplySecretTilemapAlpha(1.0f);
            }
            Toast(MenuVi ? ("Hien vat pham & Bi mat: " + (ShowEsp ? "BAT" : "TAT")) : ("Show Items & Secrets ESP: " + (ShowEsp ? "ON" : "OFF")));
        }

        public static void ToggleOhk()
        {
            OneHitKill = !OneHitKill;
            Toast(MenuVi ? ("Danh 1 phat chet: " + (OneHitKill ? "BAT" : "TAT")) : ("One-Hit Kill: " + (OneHitKill ? "ON" : "OFF")));
        }

        public static void ActionFullHeal()
        {
            var p = FindPlayer();
            var gs = GameStateService.Instance;
            if (gs != null && gs.GameState != null && gs.Lives < 3) gs.Lives = 3;
            if (p != null)
            {
                if (p.fuelState != null)
                {
                    if (p.fuelState.maxFuel < 100f) p.fuelState.maxFuel = 100f;
                    p.fuelState.currentFuel = p.fuelState.maxFuel;
                }
                if (!p.shieldIsActive && !Player.dead)
                {
                    try { p.ActivateShield(); } catch { }
                }
            }
            foreach (var ox in FindObjectsOfType<OxygenComponent>()) ox.ResetOxygen();
            Toast(MenuVi ? "Da hoi day Mang, Khien & Nang Luong" : "Full Heal, Shield & Fuel Restored");
        }

        public static void ActionChargeTimeMachine()
        {
            var tm = FindObjectOfType<TimeMachine>();
            if (tm == null)
            {
                Toast(MenuVi ? "Khong tim thay Co May Thoi Gian" : "No TimeMachine in this scene");
                return;
            }
            F_TmDuckReturned?.SetValue(tm, true);
            F_TmSoulsAbsorbed?.SetValue(tm, Mathf.Max(1, tm.soulsNeeded));
            if (!tm.isCharged) M_TmCharge?.Invoke(tm, null);
            Toast(MenuVi ? "Da sac day Co May Thoi Gian!" : "Time Machine Charged!");
        }

        public static int ActionKillAllEnemies()
        {
            int n = 0;
            foreach (var e in FindObjectsOfType<Enemy>())
            {
                if (e != null && !e.cagedDuck && !e.dead)
                {
                    e.shieldIsActive = false;
                    e.TakeDamage(999999, null);
                    n++;
                }
            }
            foreach (var b in FindObjectsOfType<BossHealth>())
            {
                if (b != null && !b.IsDead)
                {
                    b.ApplyDamage(999999);
                    n++;
                }
            }
            Toast(MenuVi ? $"Da ha {n} ke dich / boss" : $"Eliminated {n} enemies / bosses");
            return n;
        }

        public static void ToggleLanguage()
        {
            MenuVi = !MenuVi;
            _cfgMenuVi.Value = MenuVi;
            if (ShowEsp) RefreshEspList();
            Toast(MenuVi ? "Ngon ngu menu: Tieng Viet" : "Menu Language: English");
        }

        // -------------------------------------------------------- Harmony Hooks
        private static class Hooks
        {
            [HarmonyPrefix, HarmonyPatch(typeof(Player), nameof(Player.TakeDamage))]
            private static bool PrefixPlayerTakeDamage(Player __instance)
            {
                if (!GodMode) return true;
                GodBlockedCount++;
                if (__instance.godModeShield != null) __instance.godModeShield.SetActive(true);
                return false;
            }

            [HarmonyPrefix, HarmonyPatch(typeof(Player), nameof(Player.die))]
            private static bool PrefixPlayerDie()
            {
                if (!GodMode) return true;
                GodBlockedCount++;
                return false;
            }

            [HarmonyPrefix, HarmonyPatch(typeof(OxygenComponent), nameof(OxygenComponent.LoseOxygen))]
            private static bool PrefixLoseOxygen()
            {
                return !GodMode;
            }

            [HarmonyPrefix, HarmonyPatch(typeof(Player), nameof(Player.ConsumeFuel))]
            private static bool PrefixConsumeFuel(int amount)
            {
                if (UnlimitedResources && amount > 0) return false;
                return true;
            }

            [HarmonyPrefix, HarmonyPatch(typeof(PlayerModeDefault), nameof(PlayerModeDefault.ExecuteInputJump))]
            private static void PrefixJump(PlayerModeDefault __instance, bool _canceled)
            {
                if (UnlimitedJump && !_canceled)
                {
                    MaintainUnlimitedJump(__instance);
                    JumpResetCount++;
                }
            }

            [HarmonyPrefix, HarmonyPatch(typeof(PlayerModeDefault), "HandleMovement")]
            private static void PrefixMove(PlayerModeDefault __instance, out float[] __state)
            {
                float cur = (float)(F_CurMoveSpeed?.GetValue(__instance) ?? 330f);
                float maxH = (float)(F_MaxHorzVel?.GetValue(__instance) ?? 21.3f);
                float maxS = __instance.maxSpeed;
                __state = new[] { cur, maxH, maxS };
                if (_baseDefaultCurSpeed < 0f && cur > 10f)
                {
                    _baseDefaultCurSpeed = cur;
                    _baseDefaultMaxHorz = maxH;
                    _baseDefaultMaxSpeed = maxS;
                }
                if (SpeedIdx != 0)
                {
                    float m = SpeedMult;
                    _lastEffectiveMoveSpeed = cur * m;
                    F_CurMoveSpeed?.SetValue(__instance, cur * m);
                    F_MaxHorzVel?.SetValue(__instance, maxH * m);
                    __instance.maxSpeed = maxS * m;
                }
                else
                {
                    _lastEffectiveMoveSpeed = cur;
                }
            }

            [HarmonyPostfix, HarmonyPatch(typeof(PlayerModeDefault), "HandleMovement")]
            private static void PostfixMove(PlayerModeDefault __instance, float[] __state)
            {
                if (__state == null) return;
                F_CurMoveSpeed?.SetValue(__instance, __state[0]);
                F_MaxHorzVel?.SetValue(__instance, __state[1]);
                __instance.maxSpeed = __state[2];
            }

            [HarmonyPrefix, HarmonyPatch(typeof(PlayerModeDuck), "HandleMovement")]
            private static void PrefixDuckMove(PlayerModeDuck __instance, out float[] __state)
            {
                float upg = (float)(F_DuckUpgradedMax?.GetValue(__instance) ?? __instance.maxSpeed);
                __state = new[] { upg, __instance.maxSpeed, __instance.dragSpeed };
                if (_baseDuckMaxSpeed < 0f && __instance.maxSpeed > 10f)
                {
                    _baseDuckMaxSpeed = __instance.maxSpeed;
                    _baseDuckDragSpeed = __instance.dragSpeed;
                }
                if (SpeedIdx != 0)
                {
                    float m = SpeedMult;
                    F_DuckUpgradedMax?.SetValue(__instance, upg * m);
                    __instance.maxSpeed *= m;
                    __instance.dragSpeed *= m;
                }
            }

            [HarmonyPostfix, HarmonyPatch(typeof(PlayerModeDuck), "HandleMovement")]
            private static void PostfixDuckMove(PlayerModeDuck __instance, float[] __state)
            {
                if (__state == null) return;
                F_DuckUpgradedMax?.SetValue(__instance, __state[0]);
                __instance.maxSpeed = __state[1];
                __instance.dragSpeed = __state[2];
            }

            [HarmonyPrefix, HarmonyPatch(typeof(Enemy), nameof(Enemy.TakeDamage))]
            private static void PrefixEnemyDamage(Enemy __instance, ref int damage)
            {
                if (OneHitKill && damage > 0 && !__instance.cagedDuck)
                {
                    __instance.shieldIsActive = false;
                    __instance.lastDamage = -999f;
                    damage = 999999;
                    OhkCount++;
                }
            }

            [HarmonyPrefix, HarmonyPatch(typeof(BossHealth), nameof(BossHealth.ApplyDamage))]
            private static void PrefixBossDamage(ref int _damage)
            {
                if (OneHitKill && _damage > 0)
                {
                    _damage = 999999;
                    OhkCount++;
                }
            }
        }

        // -------------------------------------------------------- IMGUI Overlay + World ESP
        private static void EnsureStyles()
        {
            if (_sBg != null) return;
            _uiFont = Font.CreateDynamicFontFromOSFont(new[] { "Segoe UI", "Arial", "Tahoma" }, 13);
            _texBg = SolidTex(new Color(0.06f, 0.09f, 0.16f, 0.90f));
            _texHdr = SolidTex(new Color(0.09f, 0.14f, 0.25f, 0.95f));
            _texOn = SolidTex(new Color(0.06f, 0.55f, 0.35f, 0.95f));
            _texOff = SolidTex(new Color(0.20f, 0.25f, 0.33f, 0.85f));
            _texAct = SolidTex(new Color(0.75f, 0.48f, 0.06f, 0.95f));
            _texBadge = SolidTex(new Color(0.05f, 0.08f, 0.15f, 0.82f));

            _sBg = new GUIStyle(GUI.skin.box) { normal = { background = _texBg }, font = _uiFont };
            _sTitle = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 14, fontStyle = FontStyle.Bold, normal = { textColor = new Color(0.22f, 0.74f, 0.97f) } };
            _sSub = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 11, normal = { textColor = new Color(0.62f, 0.70f, 0.82f) } };
            _sKey = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 11, fontStyle = FontStyle.Bold, alignment = TextAnchor.MiddleCenter, normal = { background = _texOff, textColor = new Color(0.98f, 0.75f, 0.14f) } };
            _sBtnRow = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 12, alignment = TextAnchor.MiddleLeft, normal = { textColor = new Color(0.92f, 0.95f, 0.98f) } };
            _sPillOn = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 11, fontStyle = FontStyle.Bold, alignment = TextAnchor.MiddleCenter, normal = { background = _texOn, textColor = Color.white } };
            _sPillOff = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 11, alignment = TextAnchor.MiddleCenter, normal = { background = _texOff, textColor = new Color(0.75f, 0.82f, 0.90f) } };
            _sPillAct = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 11, fontStyle = FontStyle.Bold, alignment = TextAnchor.MiddleCenter, normal = { background = _texAct, textColor = Color.white } };
            _sEsp = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 11, fontStyle = FontStyle.Bold, alignment = TextAnchor.MiddleCenter, normal = { background = _texBadge, textColor = Color.white } };
            _sMini = new GUIStyle(GUI.skin.button) { font = _uiFont, fontSize = 12, fontStyle = FontStyle.Bold, normal = { background = _texHdr, textColor = new Color(0.22f, 0.74f, 0.97f) } };
        }

        private static Texture2D SolidTex(Color c)
        {
            var t = new Texture2D(1, 1, TextureFormat.RGBA32, false);
            t.SetPixel(0, 0, c);
            t.Apply();
            DontDestroyOnLoad(t);
            return t;
        }

        private void OnGUI()
        {
            EnsureStyles();
            if (!_winPosInit && Screen.width > 420)
            {
                _winRect.x = Screen.width - _winRect.width - 20f;
                _winRect.y = 200f;
                _winPosInit = true;
            }

            if (ShowEsp) DrawWorldEsp();

            if (!ShowMenu)
            {
                if (GUI.Button(new Rect(_winRect.x + _winRect.width - 170f, 16f, 170f, 26f),
                    MenuVi ? "[F11] Hiện Trainer" : "[F11] Show Trainer", _sMini))
                {
                    ShowMenu = true;
                }
                return;
            }

            _winRect = GUI.Window(46905, _winRect, DrawWindow, "", _sBg);
        }

        private void DrawWorldEsp()
        {
            var cam = Camera.main;
            var p = FindPlayer();
            if (cam == null || _espCache.Count == 0) return;

            var drawn = new List<Rect>(24);
            for (int i = 0; i < _espCache.Count && drawn.Count < 24; i++)
            {
                var item = _espCache[i];
                if (item.Tr == null || !item.Tr.gameObject.activeInHierarchy) continue;
                var sp = cam.WorldToScreenPoint(item.Tr.position);
                if (sp.z < 0f || sp.x < 8f || sp.x > Screen.width - 8f || sp.y < 8f || sp.y > Screen.height - 8f) continue;

                float dist = p != null ? Vector2.Distance(p.transform.position, item.Tr.position) : 0f;
                string txt = $"{item.Label} [{dist:0}m]";
                var r = new Rect(sp.x - 42f, Screen.height - sp.y - 11f, 84f, 19f);

                bool clash = false;
                for (int j = 0; j < drawn.Count; j++)
                {
                    if (Mathf.Abs(drawn[j].x - r.x) < 76f && Mathf.Abs(drawn[j].y - r.y) < 18f) { clash = true; break; }
                }
                if (clash) continue;
                drawn.Add(r);
                _sEsp.normal.textColor = item.Col;
                GUI.Label(r, txt, _sEsp);
            }
        }

        private void DrawWindow(int id)
        {
            GUI.DrawTexture(new Rect(0, 0, _winRect.width, 34), _texHdr);
            GUI.Label(new Rect(12, 6, 220, 24), "DUCK PARADOX TRAINER v1.0", _sTitle);
            if (GUI.Button(new Rect(_winRect.width - 92, 6, 82, 22), MenuVi ? "[F11] Ẩn" : "[F11] Hide", _sPillOff))
            {
                ShowMenu = false;
            }

            float y = 42f;
            void Row(string key, string enLabel, string viLabel, bool? state, string customTxt, Action onClick)
            {
                GUI.Label(new Rect(10, y + 2, 42, 21), key, _sKey);
                if (GUI.Button(new Rect(58, y, 200, 25), MenuVi ? viLabel : enLabel, _sBtnRow)) onClick();
                string pTxt = customTxt ?? (state.HasValue ? (state.Value ? (MenuVi ? "BẬT" : "ON") : (MenuVi ? "TẮT" : "OFF")) : (MenuVi ? "DÙNG" : "USE"));
                var st = state.HasValue ? (state.Value ? _sPillOn : _sPillOff) : _sPillAct;
                if (GUI.Button(new Rect(_winRect.width - 90, y + 2, 78, 21), pTxt, st)) onClick();
                y += 28f;
            }

            Row("F1",  "God Mode (No Damage)",       "Bất Tử (Chặn Sát Thương)", GodMode, null, ToggleGodMode);
            Row("F2",  "Add +10k Pts / +5 Lives",    "Cộng +10k Điểm / +5 Mạng", null, "+10k / +5", ActionAddResources);
            Row("F3",  "Unlim Fuel / Lives / Pts",   "Năng Lượng & Mạng Vô Hạn", UnlimitedResources, null, ToggleUnlimitedResources);
            Row("F4",  "Unlimited Jump & Air Dash",  "Nhảy & Lướt Vô Hạn",       UnlimitedJump, null, ToggleUnlimitedJump);
            Row("F5",  "Move Speed Multiplier",      "Tốc Độ Di Chuyển",         SpeedIdx != 0, string.Format("{0:0.0}x", SpeedMult), CycleSpeed);
            Row("F6",  "Show Items & Secrets ESP",   "Hiện Vật Phẩm & Bí Mật",   ShowEsp, ShowEsp ? $"ON ({_espCache.Count})" : null, ToggleEsp);
            Row("F7",  "One-Hit Kill Enemies/Boss",  "Đánh 1 Phát Chết Quái",    OneHitKill, null, ToggleOhk);
            Row("F8",  "Full Heal, Shield & Fuel",   "Hồi Đầy Máu & Khiên",      null, MenuVi ? "HỒI" : "HEAL", ActionFullHeal);
            Row("F9",  "Charge Time Machine",        "Sạc Đầy Cỗ Máy Thời Gian", null, MenuVi ? "SẠC" : "CHARGE", ActionChargeTimeMachine);
            Row("F10", "Kill All Enemies / Boss",    "Diệt Mọi Quái & Trùm",     null, MenuVi ? "DIỆT" : "KILL", () => ActionKillAllEnemies());
            Row("F12", "Menu Language: EN / VI",     "Ngôn Ngữ Menu: VI / EN",   null, MenuVi ? "VI" : "EN", ToggleLanguage);

            var p = FindPlayer();
            var gs = GameStateService.Instance;
            string status;
            if (Time.unscaledTime <= _toastUntil && !string.IsNullOrEmpty(_toastMsg))
            {
                status = _toastMsg;
            }
            else if (p != null && gs != null && gs.GameState != null)
            {
                int ptsVal = (p.PointsScriptSurvivalMode ?? FindObjectOfType<PointsScript>())?.scoreValue ?? 0;
                status = MenuVi
                    ? $"Mạng: {gs.Lives}  |  NL: {p.fuelState?.currentFuel:0}/{p.fuelState?.maxFuel:0}  |  Điểm: {ptsVal}"
                    : $"Lives: {gs.Lives}  |  Fuel: {p.fuelState?.currentFuel:0}/{p.fuelState?.maxFuel:0}  |  Pts: {ptsVal}";
            }
            else
            {
                status = MenuVi ? "Đang ở menu — vào màn để kích hoạt nhân vật" : "Menu idle — enter a level to control player";
            }

            GUI.Label(new Rect(12, y + 6, _winRect.width - 24, 34), status, _sSub);
            float needH = y + 44f;
            if (Mathf.Abs(_winRect.height - needH) > 2f) _winRect.height = needH;
            GUI.DragWindow(new Rect(0, 0, _winRect.width, 34));
        }

        // -------------------------------------------------------- Opt-in Selftest Harness
        private static void WriteSelftest(string line)
        {
            if (string.IsNullOrEmpty(_selftestLogPath)) return;
            try
            {
                File.AppendAllText(_selftestLogPath, $"[{Time.unscaledTime:0.00}] {line}\n");
            }
            catch { }
        }

        private void PollSelftest()
        {
            if (string.IsNullOrEmpty(_selftestCmdPath) || Time.unscaledTime < _nextCmdPoll) return;
            _nextCmdPoll = Time.unscaledTime + 0.3f;
            if (!File.Exists(_selftestCmdPath)) return;
            string raw;
            try { raw = File.ReadAllText(_selftestCmdPath).Trim(); } catch { return; }
            if (string.IsNullOrEmpty(raw) || raw == _lastCmd) return;
            _lastCmd = raw;

            int colon = raw.IndexOf(':');
            string op = colon > 0 && int.TryParse(raw.Substring(0, colon), out _) ? raw.Substring(colon + 1) : raw;
            WriteSelftest("CMD " + raw);

            if (op.StartsWith("SCENE:"))
            {
                SceneManager.LoadScene(op.Substring(6));
            }
            else if (op == "OPEN_SETTINGS")
            {
                var sc = FindObjectOfType<SettingsController>(true);
                var mm = FindObjectOfType<MainMenu>(true);
                if (sc != null) sc.OpenSettings(null);
                WriteSelftest("SETTINGS_OPEN=" + (sc != null));
            }
            else if (op.StartsWith("LANG:"))
            {
                if (int.TryParse(op.Substring(5), out int li))
                {
                    var ls = Localization.LocalizationService.Instance;
                    ls?.SetLanguage((Localization.eSupportedLanguage)li);
                    WriteSelftest("LANG_SET=" + li + " sample=" + ls?.GetTextWithKey("STG_LanguageOptions"));
                }
            }
            else if (op.StartsWith("HUD:"))
            {
                ShowMenu = op.EndsWith("1");
                WriteSelftest("HUD=" + ShowMenu);
            }
            else if (op.StartsWith("MENU_LANG:"))
            {
                MenuVi = op.EndsWith("vi");
                WriteSelftest("MENU_VI=" + MenuVi);
            }
            else if (op == "RUN_SUITE")
            {
                RunLiveSuite();
            }
            else if (op == "COMBAT_TEST")
            {
                if (!OneHitKill) ToggleOhk();
                var es = FindObjectsOfType<Enemy>();
                var bs = FindObjectsOfType<BossHealth>();
                int aE = 0, aB = 0;
                bool eOhk = false, bOhk = false;
                foreach (var e in es)
                {
                    if (e != null && !e.cagedDuck && !e.dead)
                    {
                        aE++;
                        if (!eOhk) { e.TakeDamage(1, null); eOhk = e.dead || e.health <= 0; }
                    }
                }
                foreach (var b in bs)
                {
                    if (b != null && !b.IsDead)
                    {
                        aB++;
                        if (!bOhk) { b.ApplyDamage(1); bOhk = b.IsDead; }
                    }
                }
                int f10 = ActionKillAllEnemies();
                WriteSelftest($"COMBAT_RESULT enemies={aE} eOhk={eOhk} bosses={aB} bOhk={bOhk} f10={f10} ohkCount={OhkCount}");
            }
            else if (op == "STATE")
            {
                var p = FindPlayer();
                var tm = FindObjectOfType<TimeMachine>();
                var ls = Localization.LocalizationService.Instance;
                WriteSelftest($"STATE scene={SceneManager.GetActiveScene().name} player={p != null} tm={tm != null} lang={(ls != null ? (int)ls.CurrentLang : -1)} esp={_espCache.Count}");
            }
        }

        private static void RunLiveSuite()
        {
            var p = FindPlayer();
            var gs = GameStateService.Instance;
            if (p == null || gs == null || gs.GameState == null)
            {
                WriteSelftest("SUITE_ERR missing player/GameState");
                return;
            }

            // 1. F1 God Mode + F8 Full Heal
            if (!GodMode) ToggleGodMode();
            int l0 = gs.Lives;
            bool sh0 = p.shieldIsActive;
            int blk0 = GodBlockedCount;
            p.TakeDamage(1);
            int lGod = gs.Lives;
            int blk1 = GodBlockedCount;

            ToggleGodMode(); // OFF
            p.TakeDamage(1);
            int lHurt = gs.Lives;
            bool shHurt = p.shieldIsActive;
            ActionFullHeal(); // F8 restore
            int lHealed = gs.Lives;
            bool shHealed = p.shieldIsActive;
            ToggleGodMode(); // leave ON
            WriteSelftest($"CHECK_F1_F8 lives=({l0}->god:{lGod}->off:{lHurt}->heal:{lHealed}) shield=({sh0}->{shHurt}->{shHealed}) blocked=({blk0}->{blk1})");

            // 2. F2 + F3 Resources
            var pts = p.PointsScriptSurvivalMode ?? FindObjectOfType<PointsScript>();
            int pts0 = pts != null ? pts.scoreValue : -1;
            int lv0 = gs.Lives;
            ActionAddResources();
            int pts1 = pts != null ? pts.scoreValue : -1;
            int lv1 = gs.Lives;
            if (!UnlimitedResources) ToggleUnlimitedResources();
            float fuelBeforeConsume = p.fuelState.currentFuel;
            p.ConsumeFuel(50);
            float fuelAfterConsume = p.fuelState.currentFuel;
            WriteSelftest($"CHECK_F2_F3 pts=({pts0}->{pts1}) lives=({lv0}->{lv1}) fuel_consume50=({fuelBeforeConsume:0}->{fuelAfterConsume:0})");

            // 3. F4 Unlimited Jump
            if (!UnlimitedJump) ToggleUnlimitedJump();
            int jr0 = JumpResetCount;
            p.pmDefault?.ExecuteInputJump(false);
            p.pmDefault?.ExecuteInputJump(false);
            int jr1 = JumpResetCount;
            int extraJ = p.pmDefault != null ? p.pmDefault.upgradeExtraJumps : -1;
            WriteSelftest($"CHECK_F4 extraJumps={extraJ} jumpResets=({jr0}->{jr1})");

            // 5. F5 Speed
            SpeedIdx = 0; RestoreSpeed();
            p.pmDefault?.SendMessage("HandleMovement", SendMessageOptions.DontRequireReceiver);
            float baseSpd = _lastEffectiveMoveSpeed;
            CycleSpeed(); p.pmDefault?.SendMessage("HandleMovement", SendMessageOptions.DontRequireReceiver); float s2 = _lastEffectiveMoveSpeed;
            CycleSpeed(); p.pmDefault?.SendMessage("HandleMovement", SendMessageOptions.DontRequireReceiver); float s3 = _lastEffectiveMoveSpeed;
            CycleSpeed(); p.pmDefault?.SendMessage("HandleMovement", SendMessageOptions.DontRequireReceiver); float s15 = _lastEffectiveMoveSpeed;
            CycleSpeed(); p.pmDefault?.SendMessage("HandleMovement", SendMessageOptions.DontRequireReceiver); float sOff = _lastEffectiveMoveSpeed;
            CycleSpeed(); // leave 2.0x active for screenshot
            WriteSelftest($"CHECK_F5 baseMove={baseSpd:0.0} 2x={s2:0.0} 3x={s3:0.0} 1.5x={s15:0.0} off={sOff:0.0} mult={SpeedMult:0.0}");

            // 5. F6 ESP + F7 OHK + F9 TimeMachine + F10 KillAll
            if (!ShowEsp) ToggleEsp();
            ApplySecretTilemapAlpha(0.22f);
            if (!OneHitKill) ToggleOhk();

            var enemies = FindObjectsOfType<Enemy>();
            int activeE = 0;
            bool firstKilled = false;
            foreach (var e in enemies)
            {
                if (e != null && !e.cagedDuck && !e.dead)
                {
                    activeE++;
                    if (!firstKilled)
                    {
                        e.TakeDamage(1, null);
                        firstKilled = e.dead || e.health <= 0;
                    }
                }
            }
            int killedByF10 = ActionKillAllEnemies();
            var tm = FindObjectOfType<TimeMachine>();
            bool tmCharged = false;
            if (tm != null) { ActionChargeTimeMachine(); tmCharged = tm.isCharged; }

            WriteSelftest($"CHECK_F6_F7_F9_F10 esp={_espCache.Count} activeEnemies={activeE} ohkKilled={firstKilled} ohkCount={OhkCount} f10Killed={killedByF10} hasTM={tm != null} tmCharged={tmCharged}");
            WriteSelftest("SUITE_DONE");
        }
    }
}
