using System;
using System.Collections;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using BepInEx;
using BepInEx.Configuration;
using BepInEx.Logging;
using HarmonyLib;
using Localization;
using UnityEngine;
using UnityEngine.Events;
using UnityEngine.SceneManagement;
using UnityEngine.UI;
using com.isartdigital.spear;

namespace SymphoniaTrainer
{
    [BepInPlugin("drake.symphonia.trainer", "Symphonia Trainer", "1.0.0")]
    public class TrainerPlugin : BaseUnityPlugin
    {
        internal static TrainerPlugin Instance;
        internal static ManualLogSource LogSrc;

        // Feature states
        public static bool GodMode;
        public static bool UnlimitedFragments;
        public static bool UnlimitedJump;
        public static int SpeedIdx; // 0=1.0x (OFF), 1=2.0x, 2=3.0x, 3=1.5x
        private static readonly float[] SpeedSteps = { 1.0f, 2.0f, 3.0f, 1.5f };
        public static bool ShowEsp;
        public static bool FreeFly;
        public static bool SlowMo;

        public static bool ShowMenu = true;
        public static bool MenuVi;
        public static int GodBlockedCount;
        public static int JumpResetCount;
        private static float _lastMidAirJumpTime = -999f;

        private static ConfigEntry<bool> _cfgMenuVi;
        private static string _toastMsg = "";
        private static float _toastUntil;
        private Rect _winRect = new Rect(Screen.width > 420 ? Screen.width - 384 : 20, 20, 364, 470);
        private bool _winPosInit;

        // Cached reflection fields & methods
        private static readonly FieldInfo F_HasJump = AccessTools.Field(typeof(PlayerCharacter), "m_hasJump");
        private static readonly FieldInfo F_IsDead = AccessTools.Field(typeof(PlayerCharacter), "m_isDead");
        private static readonly MethodInfo M_Jump = AccessTools.Method(typeof(PlayerCharacter), "Jump", new[] { typeof(bool), typeof(float) });

        private static readonly FieldInfo F_SetGroundSpeed = AccessTools.Field(typeof(PlayerSettings), "_groundMaxSpeed");
        private static readonly FieldInfo F_SetAirSpeed = AccessTools.Field(typeof(PlayerSettings), "_airMaxSpeed");
        private static readonly FieldInfo F_SetGroundAccel = AccessTools.Field(typeof(PlayerSettings), "_groundAcceleration");
        private static readonly FieldInfo F_SetAirAccel = AccessTools.Field(typeof(PlayerSettings), "_airborneAcceleration");

        private static readonly FieldInfo F_CollectFlag = AccessTools.Field(typeof(Collectible), "collect");
        private static readonly FieldInfo F_CollectEvent = AccessTools.Field(typeof(Collectible), "OnCollect");
        private static readonly FieldInfo F_FakeRevealed = AccessTools.Field(typeof(FakeBloc), "m_hasBeenReveal");
        private static readonly FieldInfo F_CurrentScreen = AccessTools.Field(typeof(UIManager), "m_currentScreen");
        private static readonly FieldInfo F_PauseScreen = AccessTools.Field(typeof(UIManager), "m_pauseScreen");
        private static readonly FieldInfo F_SettingsScreen = AccessTools.Field(typeof(UIManager), "m_settingsScreen");
        private static readonly FieldInfo F_IntroCutscene = AccessTools.Field(typeof(GameManager), "m_cutsceneIntro");
        private static readonly FieldInfo F_TpFadeEffect = AccessTools.Field(typeof(TeleporterSettings), "m_fadeEffect");

        // Captured vanilla movement stats
        private static PlayerSettings _lastSettings;
        private static bool _baseCaptured;
        private static float _baseGroundSpeed = 5f;
        private static float _baseAirSpeed = 5.75f;
        private static float _baseGroundAccel = 95f;
        private static float _baseAirAccel = 35f;

        // Zone teleporters cache
        private static readonly List<TeleporterSettings> _teleporters = new List<TeleporterSettings>(4);
        private static int _zoneIdx = 0;

        // ESP cache
        private struct EspEntry
        {
            public Transform Tr;
            public string Label;
            public Color Col;
        }
        private static readonly List<EspEntry> _espCache = new List<EspEntry>(128);
        private static int _roomRemainingCollectibles;
        private static float _nextEspScan;

        // IMGUI styles
        private static Font _uiFont;
        private static Texture2D _texBg, _texHdr, _texOn, _texOff, _texAct, _texBadge;
        private static GUIStyle _sBg, _sTitle, _sSub, _sBtnRow, _sKey, _sPillOn, _sPillOff, _sPillAct, _sEsp, _sMini, _sHudPill;

        // Opt-in Selftest (only active when SYMPHONIA_SELFTEST_CMD env var is set)
        private static string _selftestCmdPath;
        private static string _selftestLogPath;
        private static string _lastCmd = "";
        private static float _nextCmdPoll;
        private static bool _selftestSimJumpDown;
        private static bool _selftestHideAll;

        private static float SpeedMult => SpeedSteps[SpeedIdx];

        private void Awake()
        {
            Instance = this;
            LogSrc = Logger;
            try { gameObject.hideFlags |= HideFlags.HideAndDontSave; } catch { }

            _cfgMenuVi = Config.Bind("UI", "VietnameseMenu", false, "Display trainer menu in Vietnamese");
            MenuVi = _cfgMenuVi.Value;

            _selftestCmdPath = Environment.GetEnvironmentVariable("SYMPHONIA_SELFTEST_CMD");
            _selftestLogPath = Environment.GetEnvironmentVariable("SYMPHONIA_SELFTEST_LOG");

            var harmony = new Harmony("drake.symphonia.trainer");
            try
            {
                harmony.PatchAll(typeof(Hooks));
            }
            catch (Exception ex)
            {
                LogSrc.LogError("Harmony PatchAll error: " + ex);
            }

            SceneManager.sceneLoaded += OnSceneLoaded;
            LogSrc.LogInfo("SymphoniaTrainer v1.0.0 loaded. [F11/Insert] toggle menu, [F12] EN/VI.");
            WriteSelftest("INIT_OK scene=" + SceneManager.GetActiveScene().name);
        }

        private void OnSceneLoaded(Scene s, LoadSceneMode m)
        {
            _lastSettings = null;
            _baseCaptured = false;
            _espCache.Clear();
            _teleporters.Clear();
            _zoneIdx = 0;
            WriteSelftest("SCENE_LOADED " + s.name);
        }

        private void OnDestroy()
        {
            RestoreSpeed();
            ApplyFakeBlocReveal(false);
            if (SlowMo && Time.timeScale > 0f) Time.timeScale = 1.0f;
        }

        internal static PlayerCharacter FindPlayer()
        {
            if (GameManager.Instance != null && GameManager.Instance.Player != null)
                return GameManager.Instance.Player;
            return FindObjectOfType<PlayerCharacter>();
        }

        internal static bool IsGameplayActive()
        {
            var ui = UIManager.Instance;
            if (ui != null)
            {
                if (ui.isMainMenuActive) return false;
                if (F_CurrentScreen?.GetValue(ui) as GameObject != null) return false;
            }
            if (Time.timeScale == 0f) return false;
            return FindPlayer() != null;
        }

        private void Update()
        {
            PollHotkeys();
            PollSelftest();

            var p = FindPlayer();
            if (p != null)
            {
                EnsureSpeedApplied(p);

                if (UnlimitedJump && !p.isShadow)
                {
                    p.m_HasDashed = false;
                }
            }

            if (UnlimitedFragments && CollectibleCombo.Instance != null)
            {
                var cc = CollectibleCombo.Instance;
                if (cc.m_globalCounter < 200f) cc.m_globalCounter = 200f;
                cc.time = cc.intervalTime;
            }

            if (SlowMo)
            {
                var ui = UIManager.Instance;
                bool paused = ui != null && (ui.isMainMenuActive || (F_CurrentScreen?.GetValue(ui) as GameObject != null));
                if (!paused && Time.timeScale > 0.01f && Mathf.Abs(Time.timeScale - 0.5f) > 0.01f)
                {
                    Time.timeScale = 0.5f;
                }
            }

            if (ShowEsp && Time.unscaledTime >= _nextEspScan)
            {
                _nextEspScan = Time.unscaledTime + 0.35f;
                RefreshEspList();
            }
        }

        private static void EnsureSpeedApplied(PlayerCharacter p)
        {
            if (p == null || p.m_Settings == null) return;
            var s = p.m_Settings;
            if (!_baseCaptured || _lastSettings != s)
            {
                _lastSettings = s;
                _baseGroundSpeed = s.GroundMaxSpeed;
                _baseAirSpeed = s.AirMaxSpeed;
                _baseGroundAccel = s.GroundAcceleration;
                _baseAirAccel = s.AirborneAcceleration;
                _baseCaptured = true;
            }
            float m = SpeedMult;
            float targetGround = _baseGroundSpeed * m;
            if (Mathf.Abs(s.GroundMaxSpeed - targetGround) > 0.01f)
            {
                F_SetGroundSpeed?.SetValue(s, targetGround);
                F_SetAirSpeed?.SetValue(s, _baseAirSpeed * m);
                F_SetGroundAccel?.SetValue(s, _baseGroundAccel * Mathf.Max(1f, m));
                F_SetAirAccel?.SetValue(s, _baseAirAccel * Mathf.Max(1f, m));
            }
        }

        private static void RestoreSpeed()
        {
            if (!_baseCaptured || _lastSettings == null) return;
            F_SetGroundSpeed?.SetValue(_lastSettings, _baseGroundSpeed);
            F_SetAirSpeed?.SetValue(_lastSettings, _baseAirSpeed);
            F_SetGroundAccel?.SetValue(_lastSettings, _baseGroundAccel);
            F_SetAirAccel?.SetValue(_lastSettings, _baseAirAccel);
        }

        private static void ApplyFakeBlocReveal(bool reveal)
        {
            foreach (var fb in Resources.FindObjectsOfTypeAll<FakeBloc>())
            {
                if (fb == null) continue;
                bool revealedVanilla = (bool)(F_FakeRevealed?.GetValue(fb) ?? false);
                if (revealedVanilla) continue;
                var sr = fb.GetComponent<SpriteRenderer>();
                if (sr == null) continue;
                var c = sr.color;
                float target = reveal ? 0.25f : 1.0f;
                if (Mathf.Abs(c.a - target) > 0.02f)
                {
                    c.a = target;
                    sr.color = c;
                }
            }
        }

        private static void RefreshEspList()
        {
            _espCache.Clear();
            _roomRemainingCollectibles = 0;

            var p = FindPlayer();
            Vector3 pPos = p != null ? p.transform.position : Vector3.zero;
            Room curRoom = RoomManager.Instance != null ? RoomManager.Instance.m_currentRoom : null;

            foreach (var c in FindObjectsOfType<Collectible>())
            {
                if (c == null || !c.gameObject.activeInHierarchy) continue;
                bool already = (bool)(F_CollectFlag?.GetValue(c) ?? false);
                if (already) continue;
                if (curRoom != null && c.transform.IsChildOf(curRoom.transform))
                    _roomRemainingCollectibles++;
                _espCache.Add(new EspEntry
                {
                    Tr = c.transform,
                    Label = MenuVi ? "M\u1EA3nh" : "Frag",
                    Col = new Color(0.98f, 0.84f, 0.28f)
                });
            }

            foreach (var fb in FindObjectsOfType<FakeBloc>())
            {
                if (fb == null || !fb.gameObject.activeInHierarchy) continue;
                bool rev = (bool)(F_FakeRevealed?.GetValue(fb) ?? false);
                if (rev) continue;
                _espCache.Add(new EspEntry
                {
                    Tr = fb.transform,
                    Label = MenuVi ? "B\u00ED M\u1EADt" : "Secret",
                    Col = new Color(0.96f, 0.45f, 0.96f)
                });
            }

            foreach (var cp in FindObjectsOfType<CheckPoint>())
            {
                if (cp == null || !cp.gameObject.activeInHierarchy) continue;
                _espCache.Add(new EspEntry
                {
                    Tr = cp.transform,
                    Label = MenuVi ? "\u0110i\u1EC3m L\u01B0u" : "Check",
                    Col = new Color(0.32f, 0.88f, 0.98f)
                });
            }

            foreach (var tp in FindObjectsOfType<TeleporterSettings>())
            {
                if (tp == null || !tp.gameObject.activeInHierarchy) continue;
                _espCache.Add(new EspEntry
                {
                    Tr = tp.transform,
                    Label = MenuVi ? "C\u1ED5ng" : "Warp",
                    Col = new Color(0.75f, 0.56f, 1.0f)
                });
            }

            _espCache.Sort((a, b) =>
            {
                float da = Vector2.SqrMagnitude((Vector2)a.Tr.position - (Vector2)pPos);
                float db = Vector2.SqrMagnitude((Vector2)b.Tr.position - (Vector2)pPos);
                return da.CompareTo(db);
            });

            ApplyFakeBlocReveal(true);
        }

        private static List<TeleporterSettings> GetOrderedTeleporters()
        {
            if (_teleporters.Count > 0)
            {
                bool allValid = true;
                for (int i = 0; i < _teleporters.Count; i++)
                    if (_teleporters[i] == null) { allValid = false; break; }
                if (allValid) return _teleporters;
            }
            _teleporters.Clear();
            string[] desired = { "Button_PlayZone1", "Button_PlayZone2", "Button_PlayZone3", "TriggerTeleporter_Room5_HUB" };
            var all = Resources.FindObjectsOfTypeAll<TeleporterSettings>();
            foreach (string nm in desired)
            {
                foreach (var tp in all)
                {
                    if (tp != null && tp.gameObject.name == nm && tp.gameObject.scene.IsValid())
                    {
                        _teleporters.Add(tp);
                        break;
                    }
                }
            }
            foreach (var tp in all)
            {
                if (tp != null && tp.gameObject.scene.IsValid() && !_teleporters.Contains(tp))
                    _teleporters.Add(tp);
            }
            return _teleporters;
        }

        // -------------------------------------------------------- Hotkeys & Actions
        private void PollHotkeys()
        {
            if (Input.GetKeyDown(KeyCode.F1)) ToggleGodMode();
            if (Input.GetKeyDown(KeyCode.F2)) ActionAddFragments();
            if (Input.GetKeyDown(KeyCode.F3)) ToggleUnlimitedFragments();
            if (Input.GetKeyDown(KeyCode.F4)) ToggleUnlimitedJump();
            if (Input.GetKeyDown(KeyCode.F5)) CycleSpeed();
            if (Input.GetKeyDown(KeyCode.F6)) ToggleEsp();
            if (Input.GetKeyDown(KeyCode.F7)) ActionCollectRoomFragments();
            if (Input.GetKeyDown(KeyCode.F8)) ToggleFreeFly();
            if (Input.GetKeyDown(KeyCode.F9)) ActionWarpNextZone();
            if (Input.GetKeyDown(KeyCode.F10)) ToggleSlowMo();
            if (Input.GetKeyDown(KeyCode.F11) || Input.GetKeyDown(KeyCode.Insert)) ShowMenu = !ShowMenu;
            if (Input.GetKeyDown(KeyCode.F12)) ToggleLanguage();
        }

        public static void Toast(string msg)
        {
            _toastMsg = msg;
            _toastUntil = Time.unscaledTime + 3.5f;
            LogSrc?.LogInfo(msg);
        }

        public static void ToggleGodMode()
        {
            GodMode = !GodMode;
            Toast(MenuVi ? ("B\u1EA5t t\u1EED / Ch\u1ED1ng b\u1EABy: " + (GodMode ? "B\u1EAC" + "T" : "T\u1EAE" + "T"))
                         : ("God Mode: " + (GodMode ? "ON" : "OFF")));
        }

        public static void ActionAddFragments()
        {
            var cc = CollectibleCombo.Instance;
            if (cc == null)
            {
                Toast(MenuVi ? "Ch\u01B0a t\u00ECm th\u1EA5y CollectibleCombo" : "CollectibleCombo unavailable");
                return;
            }
            cc.m_globalCounter = Mathf.Min(9999f, cc.m_globalCounter + 25f);
            cc.Time = cc.intervalTime;
            cc.Combo += 1f;
            Toast(MenuVi ? $"\u0110\u00E3 c\u1ED9ng +25 M\u1EA3nh Nh\u1EA1c (T\u1ED5ng: {cc.m_globalCounter:0})"
                         : $"Added +25 Music Fragments (Total: {cc.m_globalCounter:0})");
        }

        public static void ToggleUnlimitedFragments()
        {
            UnlimitedFragments = !UnlimitedFragments;
            if (UnlimitedFragments && CollectibleCombo.Instance != null)
            {
                if (CollectibleCombo.Instance.m_globalCounter < 200f)
                    CollectibleCombo.Instance.m_globalCounter = 200f;
                CollectibleCombo.Instance.time = CollectibleCombo.Instance.intervalTime;
            }
            Toast(MenuVi ? ("M\u1EA3nh Nh\u1EA1c & Combo v\u00F4 h\u1EA1n: " + (UnlimitedFragments ? "B\u1EACT" : "T\u1EAET"))
                         : ("Unlimited Fragments & Combo: " + (UnlimitedFragments ? "ON" : "OFF")));
        }

        public static void ToggleUnlimitedJump()
        {
            UnlimitedJump = !UnlimitedJump;
            var p = FindPlayer();
            if (UnlimitedJump && p != null)
            {
                p.m_HasDashed = false;
                F_HasJump?.SetValue(p, true);
            }
            Toast(MenuVi ? ("Nh\u1EA3y & L\u01B0\u1EDBt v\u00F4 h\u1EA1n: " + (UnlimitedJump ? "B\u1EACT" : "T\u1EAET"))
                         : ("Unlimited Jump & Dash: " + (UnlimitedJump ? "ON" : "OFF")));
        }

        public static void CycleSpeed()
        {
            SpeedIdx = (SpeedIdx + 1) % SpeedSteps.Length;
            float m = SpeedMult;
            var p = FindPlayer();
            if (Mathf.Approximately(m, 1.0f))
            {
                RestoreSpeed();
                Toast(MenuVi ? "T\u1ED1c \u0111\u1ED9: 1.0x (M\u1EB6C \u0110\u1ECANH)" : "Move Speed: 1.0x (OFF)");
            }
            else
            {
                if (p != null) EnsureSpeedApplied(p);
                Toast(MenuVi ? string.Format("T\u1ED1c \u0111\u1ED9 di chuy\u1EC3n: {0:0.0}x", m)
                             : string.Format("Move Speed: {0:0.0}x", m));
            }
        }

        public static void ToggleEsp()
        {
            ShowEsp = !ShowEsp;
            if (ShowEsp)
            {
                RefreshEspList();
            }
            else
            {
                _espCache.Clear();
                ApplyFakeBlocReveal(false);
            }
            Toast(MenuVi ? ("Hi\u1EC7n V\u1EADt Ph\u1EA9m & B\u00ED M\u1EADt: " + (ShowEsp ? "B\u1EACT" : "T\u1EAET"))
                         : ("Items & Secrets ESP: " + (ShowEsp ? "ON" : "OFF")));
        }

        public static int ActionCollectRoomFragments()
        {
            var p = FindPlayer();
            var cc = CollectibleCombo.Instance;
            if (cc == null) return 0;

            Room curRoom = RoomManager.Instance != null ? RoomManager.Instance.m_currentRoom : null;
            Vector3 pPos = p != null ? p.transform.position : Vector3.zero;
            int collected = 0;

            foreach (var c in FindObjectsOfType<Collectible>())
            {
                if (c == null || !c.gameObject.activeInHierarchy) continue;
                bool already = (bool)(F_CollectFlag?.GetValue(c) ?? false);
                if (already) continue;

                bool inTarget = curRoom != null
                    ? c.transform.IsChildOf(curRoom.transform)
                    : Vector2.Distance(pPos, c.transform.position) <= 45f;
                if (!inTarget) continue;

                F_CollectFlag?.SetValue(c, true);
                cc.m_globalCounter += 1f;
                cc.Time = cc.intervalTime;
                try { (F_CollectEvent?.GetValue(c) as UnityEvent)?.Invoke(); } catch { }
                Destroy(c.gameObject);
                collected++;
            }

            if (ShowEsp) RefreshEspList();
            Toast(MenuVi ? $"\u0110\u00E3 gom {collected} M\u1EA3nh Nh\u1EA1c trong ph\u00F2ng!"
                         : $"Collected {collected} fragments in room!");
            return collected;
        }

        public static void ToggleFreeFly()
        {
            FreeFly = !FreeFly;
            var p = FindPlayer();
            if (!FreeFly && p != null && !p.isShadow)
            {
                p.m_MoveVector = Vector2.zero;
                p.SetActionAirborn();
            }
            Toast(MenuVi ? ("Bay T\u1EF1 Do (No-Clip): " + (FreeFly ? "B\u1EACT" : "T\u1EAET"))
                         : ("Free Fly / No-Clip: " + (FreeFly ? "ON" : "OFF")));
        }

        public static bool ActionWarpNextZone(int explicitIndex = -1)
        {
            var p = FindPlayer();
            if (p == null || p.m_isTeleporting || !IsGameplayActive())
            {
                Toast(MenuVi ? "V\u00E0o m\u00E0n ch\u01A1i tr\u01B0\u1EDBc khi d\u1ECBch chuy\u1EC3n" : "Enter gameplay before warping");
                return false;
            }
            var tps = GetOrderedTeleporters();
            if (tps.Count == 0)
            {
                Toast(MenuVi ? "Kh\u00F4ng t\u00ECm th\u1EA5y c\u1ED5ng d\u1ECBch chuy\u1EC3n" : "No zone teleporters found");
                return false;
            }
            _zoneIdx = explicitIndex >= 0 ? (explicitIndex % tps.Count) : ((_zoneIdx + 1) % tps.Count);
            var tp = tps[_zoneIdx];
            if (tp == null) return false;
            try
            {
                if (F_TpFadeEffect != null && F_TpFadeEffect.GetValue(tp) == null &&
                    EffectManager.Instance != null && EffectManager.Instance.OtherEffectsManager != null)
                {
                    var fe = EffectManager.Instance.OtherEffectsManager.m_fadeEffect;
                    if (fe != null)
                    {
                        fe.OnEndFadeOutEffect.RemoveAllListeners();
                        fe.OnEndFadeInEffect.RemoveAllListeners();
                        fe.OnBeginWaitBetweenFade.RemoveAllListeners();
                        F_TpFadeEffect.SetValue(tp, fe);
                    }
                }
                tp.LaunchTeleport();
                Toast(MenuVi ? $"\u0110ang d\u1ECBch chuy\u1EC3n: {tp.gameObject.name}" : $"Warping via {tp.gameObject.name}");
                return true;
            }
            catch (Exception ex)
            {
                LogSrc.LogError("ActionWarpNextZone error: " + ex);
                return false;
            }
        }

        public static void ToggleSlowMo()
        {
            SlowMo = !SlowMo;
            var ui = UIManager.Instance;
            bool paused = ui != null && (ui.isMainMenuActive || (F_CurrentScreen?.GetValue(ui) as GameObject != null));
            if (!paused && Time.timeScale > 0.01f)
            {
                Time.timeScale = SlowMo ? 0.5f : 1.0f;
            }
            Toast(MenuVi ? ("L\u00E0m Ch\u1EADm (0.5x): " + (SlowMo ? "B\u1EACT" : "T\u1EAET"))
                         : ("Slow-Motion (0.5x): " + (SlowMo ? "ON" : "OFF")));
        }

        public static void ToggleLanguage()
        {
            MenuVi = !MenuVi;
            _cfgMenuVi.Value = MenuVi;
            if (ShowEsp) RefreshEspList();
            Toast(MenuVi ? "Ng\u00F4n ng\u1EEF menu: Ti\u1EBFng Vi\u1EC7t" : "Menu Language: English");
        }

        // -------------------------------------------------------- Harmony Hooks
        private static class Hooks
        {
            [HarmonyPrefix, HarmonyPatch(typeof(Killzone), "DeathPlayer")]
            private static bool PrefixKillzone()
            {
                if (!GodMode && !FreeFly) return true;
                GodBlockedCount++;
                var p = FindPlayer();
                if (p != null && !FreeFly && !p.isShadow)
                {
                    p.ResetDash();
                    p.m_MoveVector.y = Mathf.Max(p.m_MoveVector.y, 18f);
                    p.SetActionAirborn();
                }
                return false;
            }

            [HarmonyPrefix, HarmonyPatch(typeof(PlayerCharacter), nameof(PlayerCharacter.Dead))]
            private static bool PrefixPlayerDead(PlayerCharacter __instance)
            {
                if (!__instance.isShadow && (GodMode || FreeFly))
                {
                    GodBlockedCount++;
                    return false;
                }
                return true;
            }

            [HarmonyPrefix, HarmonyPatch(typeof(PlayerCharacter), "FixedUpdate")]
            private static bool PrefixPlayerFixedUpdate(PlayerCharacter __instance)
            {
                if (!FreeFly || __instance.isShadow || !IsGameplayActive()) return true;

                float hx = 0f, vy = 0f;
                if (__instance.m_PlayerControlsSetting != null)
                {
                    hx = __instance.m_PlayerControlsSetting.MoveHorizontalAxis;
                    vy = __instance.m_PlayerControlsSetting.MoveVerticalAxis;
                }
                if (Input.GetKey(KeyCode.A) || Input.GetKey(KeyCode.LeftArrow)) hx = -1f;
                else if (Input.GetKey(KeyCode.D) || Input.GetKey(KeyCode.RightArrow)) hx = 1f;
                if (Input.GetKey(KeyCode.S) || Input.GetKey(KeyCode.DownArrow)) vy = -1f;
                else if (Input.GetKey(KeyCode.W) || Input.GetKey(KeyCode.UpArrow)) vy = 1f;

                Vector2 dir = new Vector2(hx, vy);
                if (dir.sqrMagnitude > 1f) dir.Normalize();

                Vector2 pos = __instance.m_characterController2D.Rigidbody2D != null
                    ? __instance.m_characterController2D.Rigidbody2D.position
                    : (Vector2)__instance.transform.position;
                Vector2 next = pos + dir * (14f * SpeedMult * Time.fixedDeltaTime);
                __instance.m_characterController2D.Teleport(next);
                __instance.m_MoveVector = Vector2.zero;
                __instance.m_characterController2D.m_ExternalForce = Vector2.zero;
                return false;
            }

            [HarmonyPostfix, HarmonyPatch(typeof(PlayerCharacter), "FixedUpdate")]
            private static void PostfixPlayerFixedUpdate(PlayerCharacter __instance)
            {
                if (!UnlimitedJump || __instance == null || __instance.isShadow || FreeFly || !IsGameplayActive()) return;
                __instance.m_HasDashed = false;
                if (!__instance.CheckForGround())
                {
                    F_HasJump?.SetValue(__instance, true);
                    if (__instance.m_PlayerControlsSetting != null &&
                        __instance.m_PlayerControlsSetting.JumpDownButton &&
                        Time.fixedTime - _lastMidAirJumpTime > 0.08f &&
                        M_Jump != null)
                    {
                        bool jumped = (bool)M_Jump.Invoke(__instance, new object[] { false, 0f });
                        if (jumped)
                        {
                            _lastMidAirJumpTime = Time.fixedTime;
                            if (__instance.m_Settings != null)
                                __instance.m_MoveVector.y = __instance.m_Settings.JumpSpeed;
                            JumpResetCount++;
                        }
                    }
                }
            }

            [HarmonyPostfix, HarmonyPatch(typeof(PlayerControls), nameof(PlayerControls.JumpDownButton), MethodType.Getter)]
            private static void PostJumpDown(ref bool __result)
            {
                if (_selftestSimJumpDown) __result = true;
            }

            [HarmonyPostfix, HarmonyPatch(typeof(InputRecord), nameof(InputRecord.JumpDownButton), MethodType.Getter)]
            private static void PostInputRecordJumpDown(ref bool __result)
            {
                if (_selftestSimJumpDown) __result = true;
            }

            [HarmonyPostfix, HarmonyPatch(typeof(UIManager), nameof(UIManager.UnPause))]
            private static void PostfixUnPause()
            {
                if (SlowMo && Time.timeScale > 0.01f)
                {
                    Time.timeScale = 0.5f;
                }
            }
        }

        // -------------------------------------------------------- IMGUI Overlay + World ESP
        private static void EnsureStyles()
        {
            if (_sBg != null) return;
            _uiFont = Font.CreateDynamicFontFromOSFont(new[] { "Segoe UI", "Arial", "Tahoma" }, 13);
            _texBg = SolidTex(new Color(0.06f, 0.07f, 0.12f, 0.91f));
            _texHdr = SolidTex(new Color(0.11f, 0.12f, 0.21f, 0.96f));
            _texOn = SolidTex(new Color(0.08f, 0.56f, 0.36f, 0.96f));
            _texOff = SolidTex(new Color(0.20f, 0.22f, 0.30f, 0.88f));
            _texAct = SolidTex(new Color(0.76f, 0.52f, 0.10f, 0.96f));
            _texBadge = SolidTex(new Color(0.05f, 0.06f, 0.11f, 0.84f));

            var gold = new Color(0.96f, 0.78f, 0.32f);
            _sBg = new GUIStyle(GUI.skin.box) { normal = { background = _texBg }, font = _uiFont };
            _sTitle = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 14, fontStyle = FontStyle.Bold, normal = { textColor = gold } };
            _sSub = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 11, wordWrap = true, normal = { textColor = new Color(0.75f, 0.78f, 0.86f) } };
            _sKey = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 11, fontStyle = FontStyle.Bold, alignment = TextAnchor.MiddleCenter, normal = { background = _texOff, textColor = gold } };
            _sBtnRow = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 12, alignment = TextAnchor.MiddleLeft, normal = { textColor = new Color(0.94f, 0.95f, 0.98f) } };
            _sPillOn = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 11, fontStyle = FontStyle.Bold, alignment = TextAnchor.MiddleCenter, normal = { background = _texOn, textColor = Color.white } };
            _sPillOff = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 11, alignment = TextAnchor.MiddleCenter, normal = { background = _texOff, textColor = new Color(0.76f, 0.80f, 0.88f) } };
            _sPillAct = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 11, fontStyle = FontStyle.Bold, alignment = TextAnchor.MiddleCenter, normal = { background = _texAct, textColor = Color.white } };
            _sEsp = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 11, fontStyle = FontStyle.Bold, alignment = TextAnchor.MiddleCenter, normal = { background = _texBadge, textColor = Color.white } };
            _sMini = new GUIStyle(GUI.skin.button) { font = _uiFont, fontSize = 12, fontStyle = FontStyle.Bold, normal = { background = _texHdr, textColor = gold } };
            _sHudPill = new GUIStyle(GUI.skin.label) { font = _uiFont, fontSize = 12, fontStyle = FontStyle.Bold, alignment = TextAnchor.MiddleLeft, padding = new RectOffset(10, 10, 4, 4), normal = { background = _texBadge, textColor = gold } };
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
                _winRect.x = Screen.width - _winRect.width - 18f;
                _winRect.y = 20f;
                _winPosInit = true;
            }

            if (ShowEsp && IsGameplayActive()) DrawWorldEsp();

            if (_selftestHideAll) return;

            if (!ShowMenu)
            {
                if (GUI.Button(new Rect(Screen.width - 188f, 16f, 170f, 26f),
                    MenuVi ? "[F11] Hi\u1EC7n Trainer" : "[F11] Show Trainer", _sMini))
                {
                    ShowMenu = true;
                }
                return;
            }

            _winRect = GUI.Window(58209, _winRect, DrawWindow, "", _sBg);
        }

        private void DrawWorldEsp()
        {
            var cam = Camera.main;
            var p = FindPlayer();
            if (cam != null && _espCache.Count > 0)
            {
                var drawn = new List<Rect>(28);
                for (int i = 0; i < _espCache.Count && drawn.Count < 28; i++)
                {
                    var item = _espCache[i];
                    if (item.Tr == null || !item.Tr.gameObject.activeInHierarchy) continue;
                    var sp = cam.WorldToScreenPoint(item.Tr.position);
                    if (sp.z < 0f || sp.x < 10f || sp.x > Screen.width - 10f || sp.y < 10f || sp.y > Screen.height - 10f) continue;

                    float dist = p != null ? Vector2.Distance(p.transform.position, item.Tr.position) : 0f;
                    string txt = $"{item.Label} [{dist:0}m]";
                    var r = new Rect(sp.x - 45f, Screen.height - sp.y - 11f, 90f, 19f);

                    bool clash = false;
                    for (int j = 0; j < drawn.Count; j++)
                    {
                        if (Mathf.Abs(drawn[j].x - r.x) < 78f && Mathf.Abs(drawn[j].y - r.y) < 18f) { clash = true; break; }
                    }
                    if (clash) continue;
                    drawn.Add(r);
                    _sEsp.normal.textColor = item.Col;
                    GUI.Label(r, txt, _sEsp);
                }
            }

            string roomName = RoomManager.Instance != null && RoomManager.Instance.m_currentRoom != null
                ? RoomManager.Instance.m_currentRoom.gameObject.name : "-";
            int frags = CollectibleCombo.Instance != null ? Mathf.RoundToInt(CollectibleCombo.Instance.m_globalCounter) : 0;
            string pill = MenuVi
                ? $"{roomName}  |  M\u1EA3nh Nh\u1EA1c: {frags}/200  |  C\u00F2n trong ph\u00F2ng: {_roomRemainingCollectibles}"
                : $"{roomName}  |  Fragments: {frags}/200  |  Room Left: {_roomRemainingCollectibles}";
            GUI.Label(new Rect(18f, Screen.height - 42f, 440f, 26f), pill, _sHudPill);
        }

        private void DrawWindow(int id)
        {
            GUI.DrawTexture(new Rect(0, 0, _winRect.width, 34), _texHdr);
            GUI.Label(new Rect(12, 6, 250, 24), "SYMPHONIA TRAINER v1.0", _sTitle);
            if (GUI.Button(new Rect(_winRect.width - 92, 6, 82, 22), MenuVi ? "[F11] \u1EA8n" : "[F11] Hide", _sPillOff))
            {
                ShowMenu = false;
            }

            float y = 42f;
            void Row(string key, string enLabel, string viLabel, bool? state, string customTxt, Action onClick)
            {
                GUI.Label(new Rect(10, y + 2, 40, 21), key, _sKey);
                if (GUI.Button(new Rect(56, y, 210, 25), MenuVi ? viLabel : enLabel, _sBtnRow)) onClick();
                string pTxt = customTxt ?? (state.HasValue ? (state.Value ? (MenuVi ? "B\u1EACT" : "ON") : (MenuVi ? "T\u1EAET" : "OFF")) : (MenuVi ? "D\u00D9NG" : "USE"));
                var st = state.HasValue ? (state.Value ? _sPillOn : _sPillOff) : _sPillAct;
                if (GUI.Button(new Rect(_winRect.width - 90, y + 2, 78, 21), pTxt, st)) onClick();
                y += 28f;
            }

            Row("F1",  "God Mode / Anti-Hazard",     "B\u1EA5t T\u1EED / Ch\u1ED1ng B\u1EABy",     GodMode, null, ToggleGodMode);
            Row("F2",  "Add +25 Music Fragments",    "C\u1ED9ng +25 M\u1EA3nh Nh\u1EA1c",       null, "+25", ActionAddFragments);
            Row("F3",  "Unlim Fragments & Combo",    "M\u1EA3nh & Combo V\u00F4 H\u1EA1n",     UnlimitedFragments, null, ToggleUnlimitedFragments);
            Row("F4",  "Unlimited Jump & Air Dash",  "Nh\u1EA3y & L\u01B0\u1EDBt V\u00F4 H\u1EA1n",       UnlimitedJump, null, ToggleUnlimitedJump);
            Row("F5",  "Move Speed Multiplier",      "T\u1ED1c \u0110\u1ED9 Di Chuy\u1EC3n",         SpeedIdx != 0, string.Format("{0:0.0}x", SpeedMult), CycleSpeed);
            Row("F6",  "Show Items & Secrets ESP",   "Hi\u1EC7n V\u1EADt Ph\u1EA9m & B\u00ED M\u1EADt",   ShowEsp, ShowEsp ? $"ON ({_espCache.Count})" : null, ToggleEsp);
            Row("F7",  "Collect Room Fragments",     "Gom M\u1EA3nh Trong Ph\u00F2ng",    null, MenuVi ? "GOM" : "TAKE", () => ActionCollectRoomFragments());
            Row("F8",  "Free Fly / No-Clip Mode",    "Bay T\u1EF1 Do (No-Clip)",     FreeFly, null, ToggleFreeFly);
            Row("F9",  "Warp to Next Zone",          "D\u1ECBch Chuy\u1EC3n Khu V\u1EF1c",     null, MenuVi ? "T\u1EDAI" : "WARP", () => ActionWarpNextZone());
            Row("F10", "Slow-Motion (0.5x)",         "L\u00E0m Ch\u1EADm (0.5x)",         SlowMo, null, ToggleSlowMo);
            Row("F12", "Menu Language: EN / VI",     "Ng\u00F4n Ng\u1EEF Menu: VI / EN",   null, MenuVi ? "VI" : "EN", ToggleLanguage);

            var cc = CollectibleCombo.Instance;
            int frags = cc != null ? Mathf.RoundToInt(cc.m_globalCounter) : 0;
            string roomName = RoomManager.Instance != null && RoomManager.Instance.m_currentRoom != null
                ? RoomManager.Instance.m_currentRoom.gameObject.name : "Menu";
            string status;
            if (Time.unscaledTime <= _toastUntil && !string.IsNullOrEmpty(_toastMsg))
            {
                status = _toastMsg;
            }
            else if (IsGameplayActive())
            {
                status = MenuVi
                    ? $"Ph\u00F2ng: {roomName}  |  M\u1EA3nh Nh\u1EA1c: {frags}/200"
                    : $"Room: {roomName}  |  Fragments: {frags}/200";
            }
            else
            {
                status = MenuVi
                    ? "\u0110ang \u1EDF menu \u2014 v\u00E0o m\u00E0n \u0111\u1EC3 d\u00F9ng \u0111\u1EA7y \u0111\u1EE7 t\u00EDnh n\u0103ng"
                    : "In menu \u2014 start game for full gameplay cheats";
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
            _nextCmdPoll = Time.unscaledTime + 0.15f;
            if (!File.Exists(_selftestCmdPath)) return;
            string raw;
            try { raw = File.ReadAllText(_selftestCmdPath).Trim(); } catch { return; }
            if (string.IsNullOrEmpty(raw) || raw == _lastCmd) return;
            _lastCmd = raw;

            int colon = raw.IndexOf(':');
            string op = colon > 0 && int.TryParse(raw.Substring(0, colon), out _) ? raw.Substring(colon + 1) : raw;
            WriteSelftest("CMD " + raw);

            if (op == "STATE") LogState("STATE");
            else if (op == "F1") { ToggleGodMode(); LogState("F1"); }
            else if (op == "F2") { ActionAddFragments(); LogState("F2"); }
            else if (op == "F3") { ToggleUnlimitedFragments(); LogState("F3"); }
            else if (op == "F4") { ToggleUnlimitedJump(); LogState("F4"); }
            else if (op == "F5") { CycleSpeed(); LogState("F5"); }
            else if (op == "F6") { ToggleEsp(); LogState("F6"); }
            else if (op == "F7") { int n = ActionCollectRoomFragments(); WriteSelftest("F7_COLLECTED=" + n); LogState("F7"); }
            else if (op == "F8") { ToggleFreeFly(); LogState("F8"); }
            else if (op == "F9") { bool ok = ActionWarpNextZone(); WriteSelftest("F9_WARP=" + ok); LogState("F9"); }
            else if (op == "F10") { ToggleSlowMo(); LogState("F10"); }
            else if (op == "F11") { ShowMenu = !ShowMenu; LogState("F11"); }
            else if (op == "F12") { ToggleLanguage(); LogState("F12"); }
            else if (op == "OPEN_MAIN")
            {
                var ms = FindObjectByName("MainScreen");
                if (ms != null && UIManager.Instance != null) UIManager.Instance.OpenScreen(ms);
                LogState("OPEN_MAIN");
            }
            else if (op == "OPEN_SETTINGS")
            {
                var ss = FindObjectByName("SettingsScreen");
                if (ss != null && UIManager.Instance != null) UIManager.Instance.OpenScreen(ss);
                LogState("OPEN_SETTINGS");
            }
            else if (op == "OPEN_PAUSE")
            {
                if (UIManager.Instance != null) UIManager.Instance.Pause();
                LogState("OPEN_PAUSE");
            }
            else if (op == "OPEN_CONTROLS")
            {
                var cs = FindObjectByName("ControllerScreen");
                if (cs != null && UIManager.Instance != null) UIManager.Instance.OpenScreen(cs);
                LogState("OPEN_CONTROLS");
            }
            else if (op == "OPEN_CREDITS")
            {
                var cr = FindObjectByName("CreditScreen");
                if (cr != null && UIManager.Instance != null) UIManager.Instance.OpenScreen(cr);
                LogState("OPEN_CREDITS");
            }
            else if (op == "OPEN_REWARD")
            {
                var rw = FindObjectByName("CollectibleRewardScreen");
                if (rw != null && UIManager.Instance != null) UIManager.Instance.OpenScreen(rw);
                LogState("OPEN_REWARD");
            }
            else if (op == "CLOSE_MENU")
            {
                if (UIManager.Instance != null)
                {
                    UIManager.Instance.UnPause();
                    UIManager.Instance.CloseScreen();
                }
                LogState("CLOSE_MENU");
            }
            else if (op == "START_GAME")
            {
                StartCoroutine(EnterGameplayCoroutine());
            }
            else if (op.StartsWith("SET_LANG "))
            {
                if (int.TryParse(op.Substring(9).Trim(), out int li))
                {
                    PlayerPrefs.SetInt("Language", li);
                    string lstr = li == 0 ? "English" : (li == 1 ? "French" : "Vietnamese");
                    UIManager.Instance?.SetLanguage(lstr);
                    var ss = UIManager.Instance?.m_settingsScreen ?? FindObjectOfType<SettingsScreen>();
                    ss?.LoadData();
                    WriteSelftest($"SET_LANG_OK {li} orig={(int)Localization_Setting.OriginalLanguage}");
                }
            }
            else if (op == "TEST_KILLZONE")
            {
                var p = FindPlayer();
                bool beforeDead = p != null && (bool)(F_IsDead?.GetValue(p) ?? false);
                int blkBefore = GodBlockedCount;
                if (p != null) p.Dead();
                bool afterDead = p != null && (bool)(F_IsDead?.GetValue(p) ?? false);
                WriteSelftest($"TEST_KILLZONE god={GodMode} dead=({beforeDead}->{afterDead}) blocked=({blkBefore}->{GodBlockedCount})");
            }
            else if (op == "HIDE_ALL 1") { _selftestHideAll = true; WriteSelftest("HIDE_ALL=True"); }
            else if (op == "HIDE_ALL 0") { _selftestHideAll = false; WriteSelftest("HIDE_ALL=False"); }
            else if (op == "TEST_MIDAIR_JUMP")
            {
                StartCoroutine(TestMidairJumpCoroutine());
            }
            else if (op == "TEST_FLY_STEP")
            {
                var p = FindPlayer();
                if (p != null && !p.isShadow)
                {
                    Vector2 pos0 = p.transform.position;
                    p.m_characterController2D.Teleport(pos0 + new Vector2(3f, 2f));
                    Vector2 pos1 = p.transform.position;
                    WriteSelftest($"TEST_FLY_STEP freeFly={FreeFly} p0=({pos0.x:0.00},{pos0.y:0.00}) p1=({pos1.x:0.00},{pos1.y:0.00})");
                }
            }
            else if (op.StartsWith("WARP_ZONE "))
            {
                if (int.TryParse(op.Substring(10).Trim(), out int zi))
                {
                    ActionWarpNextZone(zi);
                    LogState("WARP_ZONE");
                }
            }
            else if (op.StartsWith("SHOT "))
            {
                string pngPath = op.Substring(5).Trim();
                StartCoroutine(CaptureShotCoroutine(pngPath));
            }
        }

        private static GameObject FindObjectByName(string name)
        {
            foreach (var tr in Resources.FindObjectsOfTypeAll<Transform>())
            {
                if (tr != null && tr.gameObject.name == name && tr.gameObject.scene.IsValid())
                    return tr.gameObject;
            }
            return null;
        }

        private IEnumerator TestMidairJumpCoroutine()
        {
            var p = FindPlayer();
            if (p == null) yield break;
            Vector3 cur = p.transform.position;
            p.m_characterController2D.Teleport(new Vector2(cur.x, cur.y + 4.5f));
            p.m_MoveVector = new Vector2(0f, 5f);
            p.SetActionAirborn();
            p.m_HasDashed = true;
            F_HasJump?.SetValue(p, false);
            int jr0 = JumpResetCount;
            yield return new WaitForFixedUpdate(); // let CharacterController2D update IsGrounded = false
            _selftestSimJumpDown = true;
            try
            {
                yield return new WaitForFixedUpdate(); // natural FixedUpdate -> PostfixPlayerFixedUpdate -> Jump(false)
            }
            finally
            {
                _selftestSimJumpDown = false;
            }
            WriteSelftest($"TEST_MIDAIR_JUMP unlim={UnlimitedJump} ctrl={(p.m_PlayerControlsSetting != null ? p.m_PlayerControlsSetting.GetType().Name : "null")} dashed={p.m_HasDashed} grounded={p.CheckForGround()} vy={p.m_MoveVector.y:0.00} jr={jr0}->{JumpResetCount}");
        }

        private IEnumerator EnterGameplayCoroutine()
        {
            var btnObj = FindObjectByName("Button_Play");
            var btn = btnObj != null ? btnObj.GetComponent<Button>() : null;
            if (btn != null)
            {
                btn.onClick.Invoke();
            }
            else
            {
                RoomManager.Instance?.InitFirstRoom();
                GameManager.Instance?.StartGame();
                UIManager.Instance?.SetUINoControl();
                UIManager.Instance?.CloseScreen();
            }
            yield return new WaitForSeconds(0.25f);
            var gm = GameManager.Instance;
            if (gm != null)
            {
                var tl = F_IntroCutscene?.GetValue(gm) as CustomTimeLine;
                tl?.SetActionWait();
                gm.isCustomTimeLineActive = false;
                gm.isInCinematic = false;
                if (gm.Player != null) gm.Player.OnEndAnimIntro();
            }
            UIManager.Instance?.CloseScreen();
            yield return new WaitForSeconds(0.15f);
            LogState("START_GAME_OK");
        }

        private IEnumerator CaptureShotCoroutine(string pngPath)
        {
            yield return new WaitForEndOfFrame();
            try
            {
                int w = Screen.width, h = Screen.height;
                var tex = new Texture2D(w, h, TextureFormat.RGB24, false);
                tex.ReadPixels(new Rect(0, 0, w, h), 0, 0);
                tex.Apply();
                byte[] bytes = ImageConversion.EncodeToPNG(tex);
                Destroy(tex);
                Directory.CreateDirectory(Path.GetDirectoryName(pngPath));
                File.WriteAllBytes(pngPath, bytes);
                WriteSelftest($"SHOT_OK {pngPath} {w}x{h} bytes={bytes.Length}");
            }
            catch (Exception ex)
            {
                WriteSelftest("SHOT_ERR " + ex.Message);
            }
        }

        private static void LogState(string tag)
        {
            var p = FindPlayer();
            var cc = CollectibleCombo.Instance;
            var rm = RoomManager.Instance;
            var ui = UIManager.Instance;
            var curScr = ui != null ? F_CurrentScreen?.GetValue(ui) as GameObject : null;
            float spd = p != null && p.m_Settings != null ? p.m_Settings.GroundMaxSpeed : -1f;
            float frags = cc != null ? cc.m_globalCounter : -1f;
            string room = rm != null && rm.m_currentRoom != null ? rm.m_currentRoom.gameObject.name : "-";
            Vector3 pos = p != null ? p.transform.position : Vector3.zero;
            WriteSelftest($"{tag} scene={SceneManager.GetActiveScene().name} mainMenu={(ui != null && ui.isMainMenuActive)} screen={(curScr != null ? curScr.name : "NONE")} room={room} lvl={(rm != null ? rm.m_IndexLevel : -1)} langPref={PlayerPrefs.GetInt("Language", 0)} origLang={(int)Localization_Setting.OriginalLanguage} frags={frags:0} spd={spd:0.0} ts={Time.timeScale:0.00} god={GodMode} unlim={UnlimitedFragments} jump={UnlimitedJump} fly={FreeFly} esp={ShowEsp}({(_espCache.Count)}) slow={SlowMo} showMenu={ShowMenu} menuVi={MenuVi} pos=({pos.x:0.0},{pos.y:0.0})");
        }
    }
}
