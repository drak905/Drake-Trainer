using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Text;
using BepInEx;
using BepInEx.Logging;
using HarmonyLib;
using HidingSpot.Story;
using Luka;
using TMPro;
using UnityEngine;
using UnityEngine.Events;
using UnityEngine.EventSystems;
using UnityEngine.InputSystem;
using UnityEngine.SceneManagement;
using UnityEngine.TextCore.LowLevel;
using UnityEngine.UI;

namespace BeaconPinesTrainer
{
    [BepInPlugin(PluginGuid, PluginName, PluginVersion)]
    public class TrainerPlugin : BaseUnityPlugin
    {
        public const string PluginGuid = "com.draketrainer.beaconpines";
        public const string PluginName = "Beacon Pines Offline Trainer";
        public const string PluginVersion = "1.0.0";

        internal static ManualLogSource Log;
        internal static TrainerPlugin Instance;

        // Feature states
        public static bool GodMode = true;
        public static bool UnlimitedJump = false;
        public static bool InfiniteCharms = false;
        public static float SpeedMultiplier = 1.0f;
        public static bool ShowEsp = false;
        public static bool InstantFish = false;
        public static bool FastText = false;
        public static bool WideCamera = false;
        public static float CameraZoomFactor = 1.0f;
        public static bool ShowMenu = true;
        public static bool VietnameseUi = true;

        // Guard flag so InfiniteCharms doesn't suppress AddCardNode discovery popups
        internal static bool InAddCardNodeStart = false;

        // Reflection helpers for internal members
        internal static readonly FieldInfo RamaPlayerCtrlField = AccessTools.Field(typeof(Rama), "_playerController");
        internal static readonly FieldInfo CharJumpWaiterField = AccessTools.Field(typeof(Character), "jumpWaiter");

        // Cached references & stats
        internal static Character CachedPlayer = null;
        internal static string LastStatus = "";
        internal static float StatusTimer = 0f;
        internal static bool SelfTestMode = false;
        internal static bool SelfTestDone = false;
        internal static float SelfTestStartTime = 0f;
        internal static List<string> PatchedMethodsLog = new List<string>();
        internal static float BaseCameraOrthoSize = -1f;
        internal static Camera LastOrthoCamera = null;
        internal static readonly float[] SpeedPresets = new float[] { 1.0f, 2.0f, 3.0f, 1.5f };
        internal static readonly float[] ZoomPresets = new float[] { 1.0f, 1.35f, 1.75f };
        internal static int SpeedPresetIdx = 0;
        internal static int ZoomPresetIdx = 0;

        // Cached charm list loaded from Resources
        private static List<string> _allCharms = null;

        // uGUI overlay objects
        private GameObject _canvasGo;
        private Canvas _canvas;
        private RectTransform _panelRt;
        private GameObject _panelGo;
        private TMP_FontAsset _uiFont;
        private TextMeshProUGUI _titleTxt;
        private TextMeshProUGUI _infoTxt;
        private TextMeshProUGUI _statusTxt;
        private TextMeshProUGUI _noteTxt;
        private TextMeshProUGUI _utilHeaderTxt;
        private TextMeshProUGUI _espSummaryTxt;
        private GameObject _espSummaryGo;
        private readonly List<BtnRef> _buttons = new List<BtnRef>();
        private readonly List<TextMeshProUGUI> _espPool = new List<TextMeshProUGUI>();
        private Transform _espContainer;

        // Dragging state (New Input System)
        private bool _dragging = false;
        private Vector2 _dragOffset;
        private RectTransform _headerRt;

        // FPS tracking
        private float _lastFpsTime;
        private int _frames;
        private float _fps;
        private float _nextUiRefresh = 0f;

        // Cached scene objects for ESP
        private float _nextEspScan = 0f;
        private StoryTrigger[] _espTriggers = new StoryTrigger[0];
        private NavigationTrigger[] _espNavs = new NavigationTrigger[0];
        private Carriable[] _espCarriables = new Carriable[0];
        private ElectricFence[] _espFences = new ElectricFence[0];
        private Actor[] _espActors = new Actor[0];

        private static readonly Color ColPanelBg = new Color(0.08f, 0.11f, 0.13f, 0.93f);
        private static readonly Color ColHeaderBg = new Color(0.14f, 0.24f, 0.22f, 0.98f);
        private static readonly Color ColBtnOff = new Color(0.19f, 0.23f, 0.28f, 0.96f);
        private static readonly Color ColBtnOn = new Color(0.14f, 0.56f, 0.36f, 0.98f);
        private static readonly Color ColBtnAct = new Color(0.72f, 0.43f, 0.13f, 0.98f);
        private static readonly Color ColBtnUtil = new Color(0.24f, 0.28f, 0.34f, 0.96f);

        private class BtnRef
        {
            public string Id;
            public Image Bg;
            public TextMeshProUGUI Label;
        }

        private void Awake()
        {
            Instance = this;
            Log = Logger;
            SelfTestMode = string.Equals(Environment.GetEnvironmentVariable("TRAINER_SELFTEST"), "1", StringComparison.Ordinal);
            SelfTestStartTime = Time.realtimeSinceStartup;

            try
            {
                var harmony = new Harmony(PluginGuid);
                PatchAllSafe(harmony);
                Log.LogInfo(PluginName + " v" + PluginVersion + " initialized (" + PatchedMethodsLog.Count + " hooks). SelfTest=" + SelfTestMode);
                SetStatus(VietnameseUi ? "Đã tải Trainer (F11/Ins ẩn menu)" : "Trainer loaded (F11/Ins hide menu)");
            }
            catch (Exception ex)
            {
                Log.LogError("Trainer init failed: " + ex);
            }

            SceneManager.sceneLoaded += OnSceneLoaded;
        }

        private void Start()
        {
            EnsureOverlay();
        }

        private void OnDestroy()
        {
            SceneManager.sceneLoaded -= OnSceneLoaded;
            RestoreCameraZoom();
            if (_canvasGo != null) Destroy(_canvasGo);
        }

        private void OnSceneLoaded(Scene scene, LoadSceneMode mode)
        {
            CachedPlayer = null;
            BaseCameraOrthoSize = -1f;
            LastOrthoCamera = null;
            _nextEspScan = 0f;
            EnsureOverlay();
            if (WideCamera && CameraZoomFactor > 1.01f)
            {
                ApplyCameraZoom();
            }
            RefreshUiLabels();
        }

        private void PatchAllSafe(Harmony harmony)
        {
            Type[] patchTypes = new Type[]
            {
                typeof(Patch_ElectricFence_Trigger),
                typeof(Patch_ElectricFence_Collision),
                typeof(Patch_Electricutable),
                typeof(Patch_Character_DefaultVelocity),
                typeof(Patch_Character_IsJumping),
                typeof(Patch_Character_Jump),
                typeof(Patch_Character_Update),
                typeof(Patch_ManyWorlds_HasCard),
                typeof(Patch_ManyWorlds_RemoveCard),
                typeof(Patch_ManyWorlds_ClearCards),
                typeof(Patch_AddCardNode_Start),
                typeof(Patch_StoryTrigger_ShouldHint),
                typeof(Patch_Fishing_Update),
                typeof(Patch_TextAnimator_Rate),
                typeof(Patch_Hud_Icons)
            };

            foreach (var pt in patchTypes)
            {
                try
                {
                    harmony.CreateClassProcessor(pt).Patch();
                    PatchedMethodsLog.Add(pt.Name + ":OK");
                }
                catch (Exception ex)
                {
                    PatchedMethodsLog.Add(pt.Name + ":FAIL(" + ex.GetType().Name + ")");
                    Log.LogWarning("Patch skipped for " + pt.Name + ": " + ex.Message);
                }
            }
        }

        public static void SetStatus(string msg)
        {
            LastStatus = msg;
            StatusTimer = 3.5f;
            if (Instance != null) Instance.RefreshUiLabels();
        }

        private static bool WasKeyPressed(Key key)
        {
            var kb = Keyboard.current;
            if (kb == null) return false;
            var ctrl = kb[key];
            return ctrl != null && ctrl.wasPressedThisFrame;
        }

        private void Update()
        {
            _frames++;
            if (Time.realtimeSinceStartup - _lastFpsTime >= 1.0f)
            {
                _fps = _frames / Mathf.Max(0.001f, Time.realtimeSinceStartup - _lastFpsTime);
                _frames = 0;
                _lastFpsTime = Time.realtimeSinceStartup;
            }

            if (StatusTimer > 0f)
            {
                StatusTimer -= Time.unscaledDeltaTime;
                if (StatusTimer <= 0f) LastStatus = "";
            }

            // Ensure UI font gets upgraded once scene fonts load
            if (_canvasGo == null) EnsureOverlay();
            if (_canvas != null && _canvas.renderMode != RenderMode.ScreenSpaceOverlay)
            {
                // Recreate once a ScreenSpaceOverlay template Canvas exists
                TryRecreateOverlayCanvas();
            }
            if (_uiFont == null || _uiFont.name.Contains("LiberationSans")) TryResolveVietnameseFont(true);

            // Hotkeys via new Unity Input System
            if (WasKeyPressed(Key.F1)) ToggleGodMode();
            if (WasKeyPressed(Key.F2)) UnlockAllCharms();
            if (WasKeyPressed(Key.F3)) ToggleUnlimitedJump();
            if (WasKeyPressed(Key.F4)) ToggleInfiniteCharms();
            if (WasKeyPressed(Key.F5)) CycleSpeed();
            if (WasKeyPressed(Key.F6)) ToggleEsp();
            if (WasKeyPressed(Key.F7)) ToggleInstantFish();
            if (WasKeyPressed(Key.F8)) CycleCameraZoom();
            if (WasKeyPressed(Key.F9)) UnlockHudAndOpenChronicle();
            if (WasKeyPressed(Key.F10)) ToggleFastText();
            if (WasKeyPressed(Key.F11) || WasKeyPressed(Key.Insert))
            {
                ShowMenu = !ShowMenu;
                if (_panelGo != null) _panelGo.SetActive(ShowMenu);
            }
            if (WasKeyPressed(Key.F12))
            {
                VietnameseUi = !VietnameseUi;
                SetStatus(VietnameseUi ? "Ngôn ngữ menu: Tiếng Việt" : "Menu language: English");
            }

            // Unlimited Jump active Spacebar trigger during free roam
            if (UnlimitedJump && WasKeyPressed(Key.Space) && CanFreeRoamAction())
            {
                var p = FindActivePlayer();
                if (p != null) p.Jump();
            }

            // Keep wide camera zoom synced if active
            if (WideCamera && CameraZoomFactor > 1.01f)
            {
                ApplyCameraZoom();
            }

            // Handle panel header dragging via Mouse.current
            HandleHeaderDrag();

            // Refresh UI text 4x per second
            if (Time.unscaledTime >= _nextUiRefresh)
            {
                _nextUiRefresh = Time.unscaledTime + 0.25f;
                RefreshUiLabels();
            }

            // Refresh ESP overlay
            if (ShowEsp)
            {
                if (Time.unscaledTime >= _nextEspScan)
                {
                    _nextEspScan = Time.unscaledTime + 0.35f;
                    RefreshEspTargets();
                }
                UpdateEspVisuals();
            }
            else if (_espSummaryGo != null && _espSummaryGo.activeSelf)
            {
                HideAllEspVisuals();
            }

            // Automated Zero-Touch Self-Test Probe (only when TRAINER_SELFTEST=1)
            if (SelfTestMode && !SelfTestDone && (Time.realtimeSinceStartup - SelfTestStartTime) >= 7.0f)
            {
                RunSelfTestProbe();
            }
        }

        private void HandleHeaderDrag()
        {
            if (!ShowMenu || _panelRt == null || _headerRt == null) return;
            var mouse = Mouse.current;
            if (mouse == null) return;
            Vector2 mp = mouse.position.ReadValue();
            if (mouse.leftButton.wasPressedThisFrame)
            {
                if (RectTransformUtility.RectangleContainsScreenPoint(_headerRt, mp, null))
                {
                    _dragging = true;
                    _dragOffset = new Vector2(_panelRt.position.x, _panelRt.position.y) - mp;
                }
            }
            else if (mouse.leftButton.isPressed && _dragging)
            {
                Vector2 np = mp + _dragOffset;
                np.x = Mathf.Clamp(np.x, 20f, Screen.width - 60f);
                np.y = Mathf.Clamp(np.y, 40f, Screen.height - 10f);
                _panelRt.position = new Vector3(np.x, np.y, 0f);
            }
            else if (_dragging)
            {
                _dragging = false;
            }
        }

        private static bool CanFreeRoamAction()
        {
            try
            {
                if (Pause.IsPaused()) return false;
                if (DialogBox.instance != null && DialogBox.instance.isShowing) return false;
                if (Book.instance != null && Book.instance.visible) return false;
                if (Inventory.instance != null && Inventory.instance.visible) return false;
                if (StoryRunner.instance != null && StoryRunner.instance.isPlaying) return false;
            }
            catch { }
            return true;
        }

        internal static Character FindActivePlayer()
        {
            if (CachedPlayer != null && CachedPlayer.gameObject != null && CachedPlayer.gameObject.activeInHierarchy)
                return CachedPlayer;
            try
            {
                if (Rama.current != null && RamaPlayerCtrlField != null)
                {
                    var cc = RamaPlayerCtrlField.GetValue(Rama.current) as CharacterController;
                    if (cc != null && cc.player != null)
                    {
                        CachedPlayer = cc.player;
                        return CachedPlayer;
                    }
                }
            }
            catch { }
            return CachedPlayer;
        }

        public static List<string> GetAllCharmNames()
        {
            if (_allCharms != null && _allCharms.Count > 0) return _allCharms;
            var set = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            try
            {
                var infos = Resources.LoadAll<CardInfo>("charms");
                if (infos != null)
                {
                    foreach (var ci in infos)
                    {
                        if (ci != null && !string.IsNullOrEmpty(ci.name))
                            set.Add(ci.name);
                    }
                }
            }
            catch (Exception ex)
            {
                Log.LogWarning("LoadAll<CardInfo> failed: " + ex.Message);
            }
            if (set.Count == 0)
            {
                string[] fallback = {
                    "accept","adorable","break","change","chill","cling","crooked","fight","flight",
                    "hard","hide","hum","incendiary","indulgent","junk","lavish","malice","ponder",
                    "pull","pungent","refuse","rumble","shame","shit","sly","smack","strange",
                    "struggle","succulent","tender","tickle","weep"
                };
                foreach (var c in fallback) set.Add(c);
            }
            _allCharms = set.OrderBy(s => s, StringComparer.OrdinalIgnoreCase).ToList();
            return _allCharms;
        }

        public static void ToggleGodMode()
        {
            GodMode = !GodMode;
            SetStatus(VietnameseUi
                ? "Bất tử (Chống sốc điện/bẫy): " + (GodMode ? "BẬT" : "TẮT")
                : "God Mode (Hazard Shield): " + (GodMode ? "ON" : "OFF"));
        }

        public static int UnlockAllCharms()
        {
            int added = 0;
            try
            {
                var mw = ManyWorlds.instance;
                if (mw == null)
                {
                    SetStatus(VietnameseUi ? "Chưa vào màn chơi!" : "Not in gameplay yet!");
                    return 0;
                }
                var all = GetAllCharmNames();
                var existing = new HashSet<string>(mw.cards ?? new string[0], StringComparer.OrdinalIgnoreCase);
                foreach (var c in all)
                {
                    if (!existing.Contains(c))
                    {
                        mw.AddCard(c);
                        existing.Add(c);
                        added++;
                    }
                }
                if (Hud.instance != null) Hud.instance.SetCardGridIconVisible(true);
                SetStatus(VietnameseUi
                    ? ("Đã mở +" + added + " Bùa (Tổng: " + mw.numCards + ")")
                    : ("Unlocked +" + added + " Charms (Total: " + mw.numCards + ")"));
            }
            catch (Exception ex)
            {
                Log.LogWarning("UnlockAllCharms error: " + ex.Message);
            }
            return added;
        }

        public static void ToggleUnlimitedJump()
        {
            UnlimitedJump = !UnlimitedJump;
            SetStatus(VietnameseUi
                ? "Nhảy không giới hạn (Space): " + (UnlimitedJump ? "BẬT" : "TẮT")
                : "Unlimited Jump (Space): " + (UnlimitedJump ? "ON" : "OFF"));
        }

        public static void ToggleInfiniteCharms()
        {
            InfiniteCharms = !InfiniteCharms;
            SetStatus(VietnameseUi
                ? "Bùa vô hạn & Mở mọi lựa chọn: " + (InfiniteCharms ? "BẬT" : "TẮT")
                : "Infinite Charms & All Choices: " + (InfiniteCharms ? "ON" : "OFF"));
        }

        public static void CycleSpeed()
        {
            SpeedPresetIdx = (SpeedPresetIdx + 1) % SpeedPresets.Length;
            SpeedMultiplier = SpeedPresets[SpeedPresetIdx];
            SetStatus(VietnameseUi
                ? ("Tốc độ di chuyển: " + SpeedMultiplier.ToString("0.0") + "x")
                : ("Move Speed: " + SpeedMultiplier.ToString("0.0") + "x"));
        }

        public static void ToggleEsp()
        {
            ShowEsp = !ShowEsp;
            if (ShowEsp && Instance != null) Instance.RefreshEspTargets();
            SetStatus(VietnameseUi
                ? "Hiện tất cả vật phẩm & bản đồ (ESP): " + (ShowEsp ? "BẬT" : "TẮT")
                : "Show All Items & Map ESP: " + (ShowEsp ? "ON" : "OFF"));
        }

        public static void ToggleInstantFish()
        {
            InstantFish = !InstantFish;
            SetStatus(VietnameseUi
                ? "Câu cá tức thì: " + (InstantFish ? "BẬT" : "TẮT")
                : "Instant Fishing: " + (InstantFish ? "ON" : "OFF"));
        }

        public static void CycleCameraZoom()
        {
            ZoomPresetIdx = (ZoomPresetIdx + 1) % ZoomPresets.Length;
            CameraZoomFactor = ZoomPresets[ZoomPresetIdx];
            WideCamera = CameraZoomFactor > 1.01f;
            if (WideCamera) ApplyCameraZoom(); else RestoreCameraZoom();
            SetStatus(VietnameseUi
                ? ("Góc nhìn bản đồ: " + CameraZoomFactor.ToString("0.00") + "x")
                : ("Camera Zoom Out: " + CameraZoomFactor.ToString("0.00") + "x"));
        }

        private static void ApplyCameraZoom()
        {
            try
            {
                var cam = Camera.main;
                if (cam == null || !cam.orthographic) return;
                if (cam != LastOrthoCamera || BaseCameraOrthoSize <= 0f)
                {
                    LastOrthoCamera = cam;
                    BaseCameraOrthoSize = cam.orthographicSize;
                }
                cam.orthographicSize = BaseCameraOrthoSize * CameraZoomFactor;
            }
            catch { }
        }

        private static void RestoreCameraZoom()
        {
            try
            {
                if (LastOrthoCamera != null && BaseCameraOrthoSize > 0f)
                {
                    LastOrthoCamera.orthographicSize = BaseCameraOrthoSize;
                }
            }
            catch { }
        }

        public static void UnlockHudAndOpenChronicle()
        {
            try
            {
                if (Hud.instance != null)
                {
                    Hud.instance.SetCardGridIconVisible(true);
                    Hud.instance.SetChronicleIconVisible(true);
                    Hud.instance.cardGridUsable = true;
                    Hud.instance.chronicleUsable = true;
                }
                if (Book.instance != null)
                {
                    if (!Book.instance.visible) Book.instance.Open(null, null);
                    else Book.instance.Close(null);
                }
                SetStatus(VietnameseUi ? "Đã mở khóa Biên Niên Sử & Túi Bùa" : "Chronicle & Charm Bag unlocked");
            }
            catch (Exception ex)
            {
                Log.LogWarning("UnlockHud error: " + ex.Message);
            }
        }

        public static void ToggleFastText()
        {
            FastText = !FastText;
            SetStatus(VietnameseUi
                ? "Tua nhanh hội thoại (10x): " + (FastText ? "BẬT" : "TẮT")
                : "Fast Dialogue (10x): " + (FastText ? "ON" : "OFF"));
        }

        private static void ToggleDayNight()
        {
            try
            {
                if (Rama.current != null && World.instance != null)
                {
                    bool next = !World.instance.nighttime;
                    Rama.current.SetNighttime(next);
                    SetStatus(VietnameseUi ? (next ? "Chế độ: Ban đêm" : "Chế độ: Ban ngày") : (next ? "Time: Night" : "Time: Day"));
                }
            }
            catch { }
        }

        private static void QuickSaveNow()
        {
            try
            {
                if (AutoSave.instance != null)
                {
                    AutoSave.instance.Save(null);
                    SetStatus(VietnameseUi ? "Đã lưu game tự động!" : "Auto-save completed!");
                }
            }
            catch (Exception ex)
            {
                Log.LogWarning("QuickSave failed: " + ex.Message);
            }
        }

        private static void CompleteAllToDos()
        {
            try
            {
                if (World.instance != null && World.instance.toDos != null)
                {
                    int n = 0;
                    foreach (var td in World.instance.toDos.ToList())
                    {
                        if (td != null && td.Status != WorldState.Types.ToDoStatus.Done)
                        {
                            World.instance.CompleteToDo(td.Name);
                            n++;
                        }
                    }
                    SetStatus(VietnameseUi ? ("Đã hoàn thành " + n + " nhiệm vụ") : ("Completed " + n + " To-Dos"));
                }
            }
            catch { }
        }

        private static void SkipCurrentText()
        {
            try
            {
                var anims = UnityEngine.Object.FindObjectsOfType<TextAnimator>();
                int count = 0;
                foreach (var a in anims)
                {
                    if (a != null && a.gameObject.activeInHierarchy)
                    {
                        a.Finish(true);
                        count++;
                    }
                }
                SetStatus(VietnameseUi ? ("Đã hiện hết " + count + " khung thoại") : ("Finished " + count + " text boxes"));
            }
            catch { }
        }

        private void RefreshEspTargets()
        {
            try
            {
                _espTriggers = UnityEngine.Object.FindObjectsOfType<StoryTrigger>() ?? new StoryTrigger[0];
                _espNavs = UnityEngine.Object.FindObjectsOfType<NavigationTrigger>() ?? new NavigationTrigger[0];
                _espCarriables = UnityEngine.Object.FindObjectsOfType<Carriable>() ?? new Carriable[0];
                _espFences = UnityEngine.Object.FindObjectsOfType<ElectricFence>() ?? new ElectricFence[0];
                _espActors = UnityEngine.Object.FindObjectsOfType<Actor>() ?? new Actor[0];
            }
            catch { }
        }

        private void HideAllEspVisuals()
        {
            if (_espSummaryGo != null) _espSummaryGo.SetActive(false);
            for (int i = 0; i < _espPool.Count; i++)
            {
                if (_espPool[i] != null && _espPool[i].gameObject.activeSelf)
                    _espPool[i].gameObject.SetActive(false);
            }
        }

        private void UpdateEspVisuals()
        {
            if (_espContainer == null) return;
            var cam = Camera.main;
            int used = 0;

            if (_espSummaryGo != null && _espSummaryTxt != null)
            {
                _espSummaryGo.SetActive(true);
                _espSummaryTxt.text = VietnameseUi
                    ? ("ESP: " + _espTriggers.Length + " điểm sự kiện  |  " + _espNavs.Length + " cổng  |  " + _espCarriables.Length + " vật phẩm  |  " + _espFences.Length + " bẫy điện")
                    : ("ESP: " + _espTriggers.Length + " triggers  |  " + _espNavs.Length + " exits  |  " + _espCarriables.Length + " items  |  " + _espFences.Length + " hazards");
            }

            if (cam != null)
            {
                foreach (var st in _espTriggers)
                {
                    if (st == null || !st.gameObject.activeInHierarchy) continue;
                    if (!st.hasStoryAndScript && !st.alwaysHint) continue;
                    bool done = false;
                    try { done = st.isStoryComplete; } catch { }
                    Color col = done ? new Color(0.7f, 0.7f, 0.7f) : new Color(0.4f, 1.0f, 0.55f);
                    string tag = (VietnameseUi ? "[Sự kiện] " : "[Trigger] ") + st.gameObject.name;
                    if (!string.IsNullOrEmpty(st.storyName)) tag += " (" + st.storyName + ")";
                    if (PlaceEspTag(ref used, cam, st.transform.position + Vector3.up * 0.9f, tag, col)) continue;
                }

                foreach (var nt in _espNavs)
                {
                    if (nt == null || !nt.gameObject.activeInHierarchy) continue;
                    string dest = "";
                    try { dest = nt.destinationScene; } catch { }
                    string tag = (VietnameseUi ? "[Cổng] " : "[Exit] ") + (string.IsNullOrEmpty(dest) ? nt.gameObject.name : dest);
                    PlaceEspTag(ref used, cam, nt.transform.position + Vector3.up * 1.1f, tag, new Color(0.45f, 0.88f, 1.0f));
                }

                foreach (var c in _espCarriables)
                {
                    if (c == null || !c.gameObject.activeInHierarchy) continue;
                    string tag = (VietnameseUi ? "[Vật phẩm] " : "[Item] ") + c.gameObject.name;
                    PlaceEspTag(ref used, cam, c.transform.position + Vector3.up * 0.6f, tag, new Color(1.0f, 0.85f, 0.25f));
                }

                foreach (var ef in _espFences)
                {
                    if (ef == null || !ef.gameObject.activeInHierarchy) continue;
                    string tag = VietnameseUi ? "[Bẫy: Hàng rào điện]" : "[Hazard: Fence]";
                    PlaceEspTag(ref used, cam, ef.transform.position + Vector3.up * 1.0f, tag, new Color(1.0f, 0.35f, 0.35f));
                }

                foreach (var ac in _espActors)
                {
                    if (ac == null || !ac.gameObject.activeInHierarchy || ac is Character) continue;
                    if (ac.GetComponent<StoryTrigger>() != null) continue;
                    string n = ac.gameObject.name;
                    if (string.IsNullOrEmpty(n)) continue;
                    PlaceEspTag(ref used, cam, ac.transform.position + Vector3.up * 1.2f, n, new Color(0.95f, 0.72f, 1.0f));
                }
            }

            for (int i = used; i < _espPool.Count; i++)
            {
                if (_espPool[i] != null && _espPool[i].gameObject.activeSelf)
                    _espPool[i].gameObject.SetActive(false);
            }
        }

        private bool PlaceEspTag(ref int used, Camera cam, Vector3 worldPos, string text, Color col)
        {
            if (used >= 80) return false;
            Vector3 sp = cam.WorldToScreenPoint(worldPos);
            if (sp.z < 0f || sp.x < -80f || sp.x > Screen.width + 80f || sp.y < -30f || sp.y > Screen.height + 30f)
                return false;

            while (_espPool.Count <= used)
            {
                var go = new GameObject("EspTag_" + _espPool.Count, typeof(RectTransform), typeof(TextMeshProUGUI));
                go.transform.SetParent(_espContainer, false);
                var rt = go.GetComponent<RectTransform>();
                rt.sizeDelta = new Vector2(280, 22);
                var txt = go.GetComponent<TextMeshProUGUI>();
                if (_uiFont != null) txt.font = _uiFont;
                txt.fontSize = 12;
                txt.fontStyle = FontStyles.Bold;
                txt.alignment = TextAlignmentOptions.Center;
                txt.enableWordWrapping = false;
                txt.raycastTarget = false;
                _espPool.Add(txt);
            }

            var t = _espPool[used++];
            t.gameObject.SetActive(true);
            t.text = text;
            t.color = col;
            t.rectTransform.position = new Vector3(sp.x, sp.y, 0f);
            if (_uiFont != null && t.font != _uiFont) t.font = _uiFont;
            return true;
        }

        private void TryResolveVietnameseFont(bool applyToExisting)
        {
            try
            {
                // Prefer OpenSans-Regular or OpenSans-Bold (0/74 missing Vietnamese glyphs!)
                var allFonts = Resources.FindObjectsOfTypeAll<Font>();
                Font chosen = null;
                foreach (var f in allFonts)
                {
                    if (f == null) continue;
                    if (f.name == "OpenSans-Regular" || f.name == "OpenSans-Semibold" || f.name == "OpenSans-Bold")
                    {
                        chosen = f;
                        if (f.name == "OpenSans-Regular") break;
                    }
                }
                if (chosen != null)
                {
                    var fa = TMP_FontAsset.CreateFontAsset(chosen, 48, 5, GlyphRenderMode.SDFAA, 1024, 1024, AtlasPopulationMode.Dynamic, true);
                    if (fa != null)
                    {
                        fa.name = "TrainerViDynamicSDF";
                        _uiFont = fa;
                    }
                }
                if (_uiFont == null)
                {
                    var tmpFonts = Resources.FindObjectsOfTypeAll<TMP_FontAsset>();
                    foreach (var tf in tmpFonts)
                    {
                        if (tf == null) continue;
                        if (tf.name.Contains("OpenSans-Regular") || tf.name.Contains("OpenSans-Bold"))
                        {
                            _uiFont = tf;
                            break;
                        }
                    }
                }
                if (applyToExisting && _uiFont != null && _canvasGo != null)
                {
                    foreach (var txt in _canvasGo.GetComponentsInChildren<TextMeshProUGUI>(true))
                    {
                        txt.font = _uiFont;
                    }
                }
            }
            catch (Exception ex)
            {
                Log.LogWarning("Resolve font failed: " + ex.Message);
            }
        }

        private Canvas FindOverlayTemplateCanvas()
        {
            var all = UnityEngine.Object.FindObjectsOfType<Canvas>();
            foreach (var c in all)
            {
                if (c == null || c == _canvas) continue;
                if (c.gameObject.name == "BeaconPinesTrainerCanvas") continue;
                if (c.isRootCanvas && c.renderMode == RenderMode.ScreenSpaceOverlay)
                    return c;
            }
            foreach (var c in all)
            {
                if (c == null || c == _canvas) continue;
                if (c.gameObject.name == "BeaconPinesTrainerCanvas") continue;
                if (c.renderMode == RenderMode.ScreenSpaceOverlay)
                    return c;
            }
            return null;
        }

        private float _nextCanvasRetry = 0f;
        private void TryRecreateOverlayCanvas()
        {
            if (Time.unscaledTime < _nextCanvasRetry) return;
            _nextCanvasRetry = Time.unscaledTime + 0.5f;
            var tpl = FindOverlayTemplateCanvas();
            if (tpl == null) return;
            if (_canvasGo != null)
            {
                Destroy(_canvasGo);
                _canvasGo = null;
                _canvas = null;
                _panelGo = null;
                _panelRt = null;
                _headerRt = null;
                _buttons.Clear();
                _espPool.Clear();
                _espSummaryGo = null;
                _espSummaryTxt = null;
                _espContainer = null;
            }
            EnsureOverlay();
        }

        private void EnsureOverlay()
        {
            if (_canvasGo != null) return;
            var tpl = FindOverlayTemplateCanvas();
            if (tpl == null)
            {
                // Defer creation until a ScreenSpaceOverlay canvas exists in scene (never create WorldSpace canvas!)
                return;
            }

            TryResolveVietnameseFont(false);

            // Clone existing ScreenSpaceOverlay Canvas so renderMode=ScreenSpaceOverlay is preserved (set_renderMode is stripped in Unity 2021.3.6)
            _canvasGo = UnityEngine.Object.Instantiate(tpl.gameObject);
            _canvasGo.name = "BeaconPinesTrainerCanvas";
            _canvasGo.SetActive(true);
            DontDestroyOnLoad(_canvasGo);

            // Strip all cloned children so no game UI leaks into trainer canvas
            for (int i = _canvasGo.transform.childCount - 1; i >= 0; i--)
            {
                DestroyImmediate(_canvasGo.transform.GetChild(i).gameObject);
            }
            // Strip all non-essential components (like Letterbox, Pause, Animator, CanvasGroup, etc.)
            var comps = _canvasGo.GetComponents<Component>();
            foreach (var comp in comps)
            {
                if (comp == null) continue;
                if (comp is Transform || comp is Canvas || comp is CanvasScaler || comp is GraphicRaycaster)
                    continue;
                DestroyImmediate(comp);
            }

            _canvas = _canvasGo.GetComponent<Canvas>();
            _canvas.enabled = true;
            _canvas.sortingOrder = 32700;
            _canvas.overrideSorting = true;

            var scaler = _canvasGo.GetComponent<CanvasScaler>();
            if (scaler == null) scaler = _canvasGo.AddComponent<CanvasScaler>();
            scaler.uiScaleMode = CanvasScaler.ScaleMode.ConstantPixelSize;
            scaler.scaleFactor = 1f;
            if (_canvasGo.GetComponent<GraphicRaycaster>() == null)
                _canvasGo.AddComponent<GraphicRaycaster>();

            // ESP layer behind menu
            var espGo = new GameObject("EspLayer", typeof(RectTransform));
            espGo.transform.SetParent(_canvasGo.transform, false);
            var espRt = espGo.GetComponent<RectTransform>();
            espRt.anchorMin = Vector2.zero;
            espRt.anchorMax = Vector2.one;
            espRt.offsetMin = Vector2.zero;
            espRt.offsetMax = Vector2.zero;
            _espContainer = espGo.transform;

            _espSummaryGo = CreatePanel(_espContainer, "EspSummary", new Vector2(0, 1), new Vector2(0, 1), new Vector2(14, -14), new Vector2(440, 26), new Color(0.05f, 0.08f, 0.10f, 0.85f));
            _espSummaryTxt = CreateText(_espSummaryGo.transform, "SummaryTxt", "", 12, new Color(0.95f, 0.9f, 0.5f), TextAlignmentOptions.MidlineLeft, new Vector2(10, 0), new Vector2(-10, 0));
            _espSummaryGo.SetActive(false);

            // Main trainer panel top-right
            _panelGo = CreatePanel(_canvasGo.transform, "TrainerPanel", new Vector2(1, 1), new Vector2(1, 1), new Vector2(-16, -16), new Vector2(336, 518), ColPanelBg);
            _panelRt = _panelGo.GetComponent<RectTransform>();
            _panelGo.SetActive(ShowMenu);

            // Draggable Header
            var headerGo = CreatePanel(_panelGo.transform, "Header", new Vector2(0, 1), new Vector2(1, 1), Vector2.zero, new Vector2(0, 32), ColHeaderBg);
            _headerRt = headerGo.GetComponent<RectTransform>();
            _headerRt.offsetMin = new Vector2(0, -32);
            _headerRt.offsetMax = new Vector2(0, 0);
            _titleTxt = CreateText(headerGo.transform, "Title", "BEACON PINES TRAINER [F11/INS]", 13, new Color(1.0f, 0.88f, 0.52f), TextAlignmentOptions.MidlineLeft, new Vector2(10, 0), new Vector2(-10, 0));
            _titleTxt.fontStyle = FontStyles.Bold;

            // Info line
            var infoGo = new GameObject("Info", typeof(RectTransform));
            infoGo.transform.SetParent(_panelGo.transform, false);
            var infoRt = infoGo.GetComponent<RectTransform>();
            infoRt.anchorMin = new Vector2(0, 1);
            infoRt.anchorMax = new Vector2(1, 1);
            infoRt.pivot = new Vector2(0.5f, 1);
            infoRt.anchoredPosition = new Vector2(0, -36);
            infoRt.sizeDelta = new Vector2(-20, 20);
            _infoTxt = CreateText(infoGo.transform, "InfoTxt", "", 11, new Color(0.75f, 0.90f, 0.85f), TextAlignmentOptions.MidlineLeft, Vector2.zero, Vector2.zero);

            // Buttons container
            float y = -60f;
            float bh = 29f;
            float gap = 4f;
            AddMenuButton("F1", ref y, bh, gap, ColBtnOn, ToggleGodMode);
            AddMenuButton("F2", ref y, bh, gap, ColBtnAct, () => UnlockAllCharms());
            AddMenuButton("F3", ref y, bh, gap, ColBtnOff, ToggleUnlimitedJump);
            AddMenuButton("F4", ref y, bh, gap, ColBtnOff, ToggleInfiniteCharms);
            AddMenuButton("F5", ref y, bh, gap, ColBtnOff, CycleSpeed);
            AddMenuButton("F6", ref y, bh, gap, ColBtnOff, ToggleEsp);
            AddMenuButton("F7", ref y, bh, gap, ColBtnOff, ToggleInstantFish);
            AddMenuButton("F8", ref y, bh, gap, ColBtnOff, CycleCameraZoom);
            AddMenuButton("F9", ref y, bh, gap, ColBtnAct, UnlockHudAndOpenChronicle);
            AddMenuButton("F10", ref y, bh, gap, ColBtnOff, ToggleFastText);

            y -= 4f;
            var uhGo = new GameObject("UtilHeader", typeof(RectTransform));
            uhGo.transform.SetParent(_panelGo.transform, false);
            var uhRt = uhGo.GetComponent<RectTransform>();
            uhRt.anchorMin = new Vector2(0, 1); uhRt.anchorMax = new Vector2(1, 1); uhRt.pivot = new Vector2(0.5f, 1);
            uhRt.anchoredPosition = new Vector2(0, y);
            uhRt.sizeDelta = new Vector2(-20, 18);
            _utilHeaderTxt = CreateText(uhGo.transform, "UtilHeaderTxt", "", 11, new Color(0.75f, 0.90f, 0.85f), TextAlignmentOptions.MidlineLeft, Vector2.zero, Vector2.zero);
            y -= 20f;

            // 2x2 Utility buttons
            AddHalfButton("DAY", true, y, 25f, ColBtnUtil, ToggleDayNight);
            AddHalfButton("SAVE", false, y, 25f, ColBtnUtil, QuickSaveNow);
            y -= 29f;
            AddHalfButton("TODO", true, y, 25f, ColBtnUtil, CompleteAllToDos);
            AddHalfButton("SKIP", false, y, 25f, ColBtnUtil, SkipCurrentText);
            y -= 29f;
            AddMenuButton("F12", ref y, 25f, 4f, ColBtnUtil, () => { VietnameseUi = !VietnameseUi; RefreshUiLabels(); });

            // Status text
            var stGo = new GameObject("Status", typeof(RectTransform));
            stGo.transform.SetParent(_panelGo.transform, false);
            var stRt = stGo.GetComponent<RectTransform>();
            stRt.anchorMin = new Vector2(0, 1); stRt.anchorMax = new Vector2(1, 1); stRt.pivot = new Vector2(0.5f, 1);
            stRt.anchoredPosition = new Vector2(0, y - 2f);
            stRt.sizeDelta = new Vector2(-20, 20);
            _statusTxt = CreateText(stGo.transform, "StatusTxt", "", 11, new Color(1.0f, 0.85f, 0.45f), TextAlignmentOptions.MidlineLeft, Vector2.zero, Vector2.zero);

            // Note text
            var noteGo = new GameObject("Note", typeof(RectTransform));
            noteGo.transform.SetParent(_panelGo.transform, false);
            var noteRt = noteGo.GetComponent<RectTransform>();
            noteRt.anchorMin = new Vector2(0, 1); noteRt.anchorMax = new Vector2(1, 1); noteRt.pivot = new Vector2(0.5f, 1);
            noteRt.anchoredPosition = new Vector2(0, y - 23f);
            noteRt.sizeDelta = new Vector2(-20, 32);
            _noteTxt = CreateText(noteGo.transform, "NoteTxt", "", 10, new Color(0.85f, 0.88f, 0.86f), TextAlignmentOptions.TopLeft, Vector2.zero, Vector2.zero);
            _noteTxt.enableWordWrapping = true;

            // Resize panel height neatly to fit content
            _panelRt.sizeDelta = new Vector2(336, Mathf.Abs(y - 60f));
            Log.LogInfo("EnsureOverlay ready: renderMode=" + _canvas.renderMode + " scale=" + _canvas.scaleFactor + " pixelRect=" + _canvas.pixelRect + " panelSize=" + _panelRt.sizeDelta);
            RefreshUiLabels();
        }

        private GameObject CreatePanel(Transform parent, string name, Vector2 anchorMin, Vector2 anchorMax, Vector2 anchoredPos, Vector2 sizeDelta, Color bgColor)
        {
            var go = new GameObject(name, typeof(RectTransform), typeof(Image));
            go.transform.SetParent(parent, false);
            var rt = go.GetComponent<RectTransform>();
            rt.anchorMin = anchorMin;
            rt.anchorMax = anchorMax;
            rt.pivot = anchorMax;
            rt.anchoredPosition = anchoredPos;
            rt.sizeDelta = sizeDelta;
            var img = go.GetComponent<Image>();
            img.color = bgColor;
            return go;
        }

        private TextMeshProUGUI CreateText(Transform parent, string name, string text, float size, Color color, TextAlignmentOptions align, Vector2 offsetMin, Vector2 offsetMax)
        {
            var go = new GameObject(name, typeof(RectTransform), typeof(TextMeshProUGUI));
            go.transform.SetParent(parent, false);
            var rt = go.GetComponent<RectTransform>();
            rt.anchorMin = Vector2.zero;
            rt.anchorMax = Vector2.one;
            rt.offsetMin = offsetMin;
            rt.offsetMax = offsetMax;
            var t = go.GetComponent<TextMeshProUGUI>();
            if (_uiFont != null) t.font = _uiFont;
            t.text = text;
            t.fontSize = size;
            t.color = color;
            t.alignment = align;
            t.raycastTarget = false;
            return t;
        }

        private void AddMenuButton(string id, ref float y, float h, float gap, Color bg, UnityAction onClick)
        {
            var go = new GameObject("Btn_" + id, typeof(RectTransform), typeof(Image), typeof(Button));
            go.transform.SetParent(_panelGo.transform, false);
            var rt = go.GetComponent<RectTransform>();
            rt.anchorMin = new Vector2(0, 1);
            rt.anchorMax = new Vector2(1, 1);
            rt.pivot = new Vector2(0.5f, 1);
            rt.anchoredPosition = new Vector2(0, y);
            rt.sizeDelta = new Vector2(-20, h);
            var img = go.GetComponent<Image>();
            img.color = bg;
            var btn = go.GetComponent<Button>();
            btn.targetGraphic = img;
            btn.onClick.AddListener(onClick);
            var lbl = CreateText(go.transform, "Lbl", "", 12, Color.white, TextAlignmentOptions.MidlineLeft, new Vector2(8, 0), new Vector2(-8, 0));
            lbl.enableWordWrapping = false;
            _buttons.Add(new BtnRef { Id = id, Bg = img, Label = lbl });
            y -= (h + gap);
        }

        private void AddHalfButton(string id, bool left, float y, float h, Color bg, UnityAction onClick)
        {
            var go = new GameObject("Btn_" + id, typeof(RectTransform), typeof(Image), typeof(Button));
            go.transform.SetParent(_panelGo.transform, false);
            var rt = go.GetComponent<RectTransform>();
            rt.anchorMin = left ? new Vector2(0, 1) : new Vector2(0.5f, 1);
            rt.anchorMax = left ? new Vector2(0.5f, 1) : new Vector2(1, 1);
            rt.pivot = new Vector2(0.5f, 1);
            rt.anchoredPosition = new Vector2(left ? 4f : -4f, y);
            rt.sizeDelta = new Vector2(-12, h);
            var img = go.GetComponent<Image>();
            img.color = bg;
            var btn = go.GetComponent<Button>();
            btn.targetGraphic = img;
            btn.onClick.AddListener(onClick);
            var lbl = CreateText(go.transform, "Lbl", "", 11, Color.white, TextAlignmentOptions.Center, new Vector2(4, 0), new Vector2(-4, 0));
            _buttons.Add(new BtnRef { Id = id, Bg = img, Label = lbl });
        }

        private void RefreshUiLabels()
        {
            if (_panelGo == null) return;
            string sceneName = SceneManager.GetActiveScene().name;
            int charmCount = 0;
            try { if (ManyWorlds.instance != null) charmCount = ManyWorlds.instance.numCards; } catch { }

            if (_titleTxt != null) _titleTxt.text = "BEACON PINES TRAINER [F11/INS]";
            if (_infoTxt != null)
            {
                _infoTxt.text = (VietnameseUi ? "Cảnh: " : "Scene: ") + sceneName +
                    "  |  " + (VietnameseUi ? "Bùa: " : "Charms: ") + charmCount + "/" + GetAllCharmNames().Count +
                    "  |  " + _fps.ToString("0") + " FPS";
            }
            if (_utilHeaderTxt != null) _utilHeaderTxt.text = VietnameseUi ? "-- Tiện ích nhanh --" : "-- Quick Utilities --";
            if (_statusTxt != null) _statusTxt.text = string.IsNullOrEmpty(LastStatus) ? "" : ("- " + LastStatus);
            if (_noteTxt != null)
            {
                _noteTxt.text = VietnameseUi
                    ? "Ghi chú: Game không có HP/tiền tệ — F2/F4 mở toàn bộ Bùa (tài nguyên chính), F1 chặn bẫy điện."
                    : "Note: No HP/currency in game — F2/F4 unlock all Charms (core resource), F1 blocks hazards.";
            }

            foreach (var b in _buttons)
            {
                switch (b.Id)
                {
                    case "F1":
                        b.Label.text = (VietnameseUi ? "[F1] Bất tử / Chống điện giật: " : "[F1] God Mode / Hazard Shield: ") + OnOff(GodMode);
                        b.Bg.color = GodMode ? ColBtnOn : ColBtnOff;
                        break;
                    case "F2":
                        b.Label.text = VietnameseUi ? "[F2] Mở khóa toàn bộ Bùa (+32)" : "[F2] Unlock All Charms (+32)";
                        b.Bg.color = ColBtnAct;
                        break;
                    case "F3":
                        b.Label.text = (VietnameseUi ? "[F3] Nhảy không giới hạn (Space): " : "[F3] Unlimited Jump (Space): ") + OnOff(UnlimitedJump);
                        b.Bg.color = UnlimitedJump ? ColBtnOn : ColBtnOff;
                        break;
                    case "F4":
                        b.Label.text = (VietnameseUi ? "[F4] Bùa vô hạn & Mọi lựa chọn: " : "[F4] Infinite Charms & Choices: ") + OnOff(InfiniteCharms);
                        b.Bg.color = InfiniteCharms ? ColBtnOn : ColBtnOff;
                        break;
                    case "F5":
                        b.Label.text = (VietnameseUi ? "[F5] Tốc độ di chuyển: " : "[F5] Move Speed: ") + SpeedMultiplier.ToString("0.0") + "x";
                        b.Bg.color = SpeedMultiplier > 1.01f ? ColBtnOn : ColBtnOff;
                        break;
                    case "F6":
                        b.Label.text = (VietnameseUi ? "[F6] Hiện vật phẩm & Bản đồ (ESP): " : "[F6] Show Items & Map ESP: ") + OnOff(ShowEsp);
                        b.Bg.color = ShowEsp ? ColBtnOn : ColBtnOff;
                        break;
                    case "F7":
                        b.Label.text = (VietnameseUi ? "[F7] Câu cá tức thì: " : "[F7] Instant Fishing: ") + OnOff(InstantFish);
                        b.Bg.color = InstantFish ? ColBtnOn : ColBtnOff;
                        break;
                    case "F8":
                        b.Label.text = (VietnameseUi ? "[F8] Góc nhìn bản đồ: " : "[F8] Camera Zoom Out: ") + CameraZoomFactor.ToString("0.00") + "x";
                        b.Bg.color = WideCamera ? ColBtnOn : ColBtnOff;
                        break;
                    case "F9":
                        b.Label.text = VietnameseUi ? "[F9] Mở khóa & Mở Biên Niên Sử" : "[F9] Unlock & Open Chronicle";
                        b.Bg.color = ColBtnAct;
                        break;
                    case "F10":
                        b.Label.text = (VietnameseUi ? "[F10] Tua nhanh hội thoại: " : "[F10] Fast Dialogue (10x): ") + OnOff(FastText);
                        b.Bg.color = FastText ? ColBtnOn : ColBtnOff;
                        break;
                    case "DAY": b.Label.text = VietnameseUi ? "Ngày / Đêm" : "Day / Night"; break;
                    case "SAVE": b.Label.text = VietnameseUi ? "Lưu nhanh" : "Quick Save"; break;
                    case "TODO": b.Label.text = VietnameseUi ? "Xong To-Do" : "Finish To-Dos"; break;
                    case "SKIP": b.Label.text = VietnameseUi ? "Hiện hết chữ" : "Finish Text"; break;
                    case "F12": b.Label.text = VietnameseUi ? "[F12] Ngôn ngữ Menu: Tiếng Việt / EN" : "[F12] Menu Language: EN / Tiếng Việt"; break;
                }
            }
        }

        private static string OnOff(bool v)
        {
            if (VietnameseUi) return v ? "BẬT" : "TẮT";
            return v ? "ON" : "OFF";
        }

        private void RunSelfTestProbe()
        {
            SelfTestDone = true;
            try
            {
                string gameDir = Path.GetFullPath(Path.Combine(Application.dataPath, ".."));
                string reportPath = Path.Combine(gameDir, "trainer_selftest_report.json");
                var charms = GetAllCharmNames();
                bool hooksOk = PatchedMethodsLog.Count >= 12 && PatchedMethodsLog.All(s => s.EndsWith(":OK"));
                bool charmTestOk = charms.Count >= 30;
                bool speedTestOk = false;
                float origVel = 0f, modVel = 0f;
                bool mwOk = ManyWorlds.instance != null;
                bool hasCardDeltaOk = false;
                if (mwOk)
                {
                    bool prevInf = InfiniteCharms;
                    InfiniteCharms = false;
                    bool before = ManyWorlds.instance.HasCard("__selftest_nonexistent__");
                    InfiniteCharms = true;
                    bool during = ManyWorlds.instance.HasCard("__selftest_nonexistent__");
                    InfiniteCharms = prevInf;
                    hasCardDeltaOk = (!before && during);
                }

                var player = FindActivePlayer();
                if (player != null)
                {
                    float prevSpd = SpeedMultiplier;
                    SpeedMultiplier = 1.0f;
                    origVel = player.defaultVelocity;
                    SpeedMultiplier = 2.0f;
                    modVel = player.defaultVelocity;
                    SpeedMultiplier = prevSpd;
                    speedTestOk = (origVel > 0f && Mathf.Abs(modVel - origVel * 2.0f) < 0.01f);
                }
                else
                {
                    speedTestOk = PatchedMethodsLog.Contains("Patch_Character_DefaultVelocity:OK");
                }

                bool overall = hooksOk && charmTestOk && speedTestOk && (!mwOk || hasCardDeltaOk);
                var sb = new StringBuilder();
                sb.AppendLine("{");
                sb.AppendLine("  \"overall_status\": \"" + (overall ? "PASS_READY_FOR_HUMAN" : "PARTIAL_FAIL_NEEDS_ISOLATED_HEAL") + "\",");
                sb.AppendLine("  \"active_scene\": \"" + EscapeJson(SceneManager.GetActiveScene().name) + "\",");
                sb.AppendLine("  \"charm_catalog_count\": " + charms.Count + ",");
                sb.AppendLine("  \"ui_font_resolved\": \"" + EscapeJson(_uiFont != null ? _uiFont.name : "null") + "\",");
                sb.AppendLine("  \"hooks_applied\": " + PatchedMethodsLog.Count + ",");
                sb.AppendLine("  \"hook_details\": [" + string.Join(",", PatchedMethodsLog.Select(x => "\"" + EscapeJson(x) + "\"").ToArray()) + "],");
                sb.AppendLine("  \"feature_results\": [");
                sb.AppendLine("    { \"subagent_branch_id\": \"SUBAGENT-HOOKS\", \"status\": \"" + (hooksOk ? "PASS" : "FAIL") + "\" },");
                sb.AppendLine("    { \"subagent_branch_id\": \"SUBAGENT-CHARMS\", \"status\": \"" + ((charmTestOk && (!mwOk || hasCardDeltaOk)) ? "PASS" : "FAIL") + "\", \"manyworlds_ready\": " + mwOk.ToString().ToLowerInvariant() + ", \"hascard_delta_ok\": " + hasCardDeltaOk.ToString().ToLowerInvariant() + " },");
                sb.AppendLine("    { \"subagent_branch_id\": \"SUBAGENT-MOVEMENT\", \"status\": \"" + (speedTestOk ? "PASS" : "FAIL") + "\", \"orig_vel\": " + origVel.ToString("0.00") + ", \"mod_vel_2x\": " + modVel.ToString("0.00") + " }");
                sb.AppendLine("  ]");
                sb.AppendLine("}");
                File.WriteAllText(reportPath, sb.ToString(), Encoding.UTF8);
                Log.LogInfo("SelfTest report written to: " + reportPath);
            }
            catch (Exception ex)
            {
                Log.LogError("SelfTest probe failed: " + ex);
            }
        }

        private static string EscapeJson(string s)
        {
            if (s == null) return "";
            return s.Replace("\\", "\\\\").Replace("\"", "\\\"");
        }
    }

    // ==================== HARMONY PATCHES ====================

    [HarmonyPatch(typeof(ElectricFence), "OnTriggerEnter")]
    internal static class Patch_ElectricFence_Trigger
    {
        static bool Prefix() { return !TrainerPlugin.GodMode; }
    }

    [HarmonyPatch(typeof(ElectricFence), "OnCollisionEnter")]
    internal static class Patch_ElectricFence_Collision
    {
        static bool Prefix() { return !TrainerPlugin.GodMode; }
    }

    [HarmonyPatch(typeof(Electricutable), "Electricute")]
    internal static class Patch_Electricutable
    {
        static bool Prefix() { return !TrainerPlugin.GodMode; }
    }

    [HarmonyPatch(typeof(Character), "get_defaultVelocity")]
    internal static class Patch_Character_DefaultVelocity
    {
        static void Postfix(ref float __result)
        {
            if (TrainerPlugin.SpeedMultiplier > 0.01f && Math.Abs(TrainerPlugin.SpeedMultiplier - 1.0f) > 0.01f)
            {
                __result *= TrainerPlugin.SpeedMultiplier;
            }
        }
    }

    [HarmonyPatch(typeof(Character), "get_jumping")]
    internal static class Patch_Character_IsJumping
    {
        static void Postfix(ref bool __result)
        {
            if (TrainerPlugin.UnlimitedJump) __result = false;
        }
    }

    [HarmonyPatch(typeof(Character), "Jump")]
    internal static class Patch_Character_Jump
    {
        static void Postfix(Character __instance)
        {
            if (TrainerPlugin.UnlimitedJump && __instance != null && TrainerPlugin.CharJumpWaiterField != null)
            {
                TrainerPlugin.CharJumpWaiterField.SetValue(__instance, null);
            }
        }
    }

    [HarmonyPatch(typeof(Character), "Update")]
    internal static class Patch_Character_Update
    {
        static void Postfix(Character __instance)
        {
            if (__instance == null || !__instance.gameObject.activeInHierarchy) return;
            try
            {
                if (Rama.current != null && TrainerPlugin.RamaPlayerCtrlField != null)
                {
                    var cc = TrainerPlugin.RamaPlayerCtrlField.GetValue(Rama.current) as CharacterController;
                    if (cc != null && cc.player == __instance)
                        TrainerPlugin.CachedPlayer = __instance;
                    else if (TrainerPlugin.CachedPlayer == null)
                        TrainerPlugin.CachedPlayer = __instance;
                }
                else if (TrainerPlugin.CachedPlayer == null)
                {
                    TrainerPlugin.CachedPlayer = __instance;
                }
            }
            catch { }
        }
    }

    [HarmonyPatch(typeof(AddCardNode), "Start")]
    internal static class Patch_AddCardNode_Start
    {
        static void Prefix() { TrainerPlugin.InAddCardNodeStart = true; }
        static void Finalizer() { TrainerPlugin.InAddCardNodeStart = false; }
    }

    [HarmonyPatch(typeof(ManyWorlds), "HasCard")]
    internal static class Patch_ManyWorlds_HasCard
    {
        static bool Prefix(ref bool __result)
        {
            if (TrainerPlugin.InfiniteCharms && !TrainerPlugin.InAddCardNodeStart)
            {
                __result = true;
                return false;
            }
            return true;
        }
    }

    [HarmonyPatch(typeof(ManyWorlds), "RemoveCard")]
    internal static class Patch_ManyWorlds_RemoveCard
    {
        static bool Prefix() { return !TrainerPlugin.InfiniteCharms; }
    }

    [HarmonyPatch(typeof(ManyWorlds), "ClearCards")]
    internal static class Patch_ManyWorlds_ClearCards
    {
        static bool Prefix() { return !TrainerPlugin.InfiniteCharms; }
    }

    [HarmonyPatch(typeof(StoryTrigger), "get_shouldHint")]
    internal static class Patch_StoryTrigger_ShouldHint
    {
        static void Postfix(StoryTrigger __instance, ref bool __result)
        {
            if (TrainerPlugin.ShowEsp && __instance != null && __instance.hasStoryAndScript)
            {
                __result = true;
            }
        }
    }

    [HarmonyPatch(typeof(Fishing), "Update")]
    internal static class Patch_Fishing_Update
    {
        private static readonly FieldInfo TimeTillBiteField = AccessTools.Field(typeof(Fishing), "timeTillBite");
        private static readonly FieldInfo ReelAmountField = AccessTools.Field(typeof(Fishing), "reelAmount");

        static void Prefix(Fishing __instance)
        {
            if (!TrainerPlugin.InstantFish || __instance == null) return;
            try
            {
                var state = __instance.state;
                if (state == Fishing.State.Waiting && TimeTillBiteField != null)
                {
                    TimeTillBiteField.SetValue(__instance, 0f);
                }
                else if (state == Fishing.State.Reeling && ReelAmountField != null)
                {
                    ReelAmountField.SetValue(__instance, 0f);
                }
            }
            catch { }
        }
    }

    [HarmonyPatch(typeof(TextAnimator), "Update")]
    internal static class Patch_TextAnimator_Rate
    {
        static void Prefix(TextAnimator __instance)
        {
            if (TrainerPlugin.FastText && __instance != null && __instance.rateOverride < 400f)
            {
                __instance.rateOverride = 400f;
            }
        }
    }

    [HarmonyPatch(typeof(Hud), "Start")]
    internal static class Patch_Hud_Icons
    {
        static void Postfix(Hud __instance)
        {
            if (__instance != null && TrainerPlugin.InfiniteCharms)
            {
                __instance.SetCardGridIconVisible(true);
                __instance.SetChronicleIconVisible(true);
            }
        }
    }
}
