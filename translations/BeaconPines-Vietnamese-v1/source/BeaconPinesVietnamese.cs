using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using BepInEx;
using BepInEx.Logging;
using HarmonyLib;
using HidingSpot.Story;
using TMPro;
using UnityEngine;
using UnityEngine.SceneManagement;
using UnityEngine.TextCore.LowLevel;

namespace BeaconPinesVietnamese
{
    [BepInPlugin(PluginGuid, PluginName, PluginVersion)]
    public class VietnamesePlugin : BaseUnityPlugin
    {
        public const string PluginGuid = "com.draketrainer.beaconpines.vi";
        public const string PluginName = "Beacon Pines Vietnamese Localization";
        public const string PluginVersion = "1.0.0";

        internal static VietnamesePlugin Instance;
        internal static ManualLogSource Log;
        internal static readonly Dictionary<string, string> Strings = new Dictionary<string, string>(StringComparer.Ordinal);
        internal static readonly Dictionary<string, string> StringsTrimmed = new Dictionary<string, string>(StringComparer.Ordinal);
        internal static readonly Dictionary<string, string> Charms = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
        internal static readonly Dictionary<string, string> UiStrings = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);

        private static bool _fallbacksApplied = false;
        private static readonly List<TMP_FontAsset> _createdFallbacks = new List<TMP_FontAsset>();
        private static readonly HashSet<int> _patchedFontIds = new HashSet<int>();
        private float _nextSweep = 0f;
        private int _translatedCount = 0;

        private void Awake()
        {
            Instance = this;
            Log = Logger;
            LoadDictionaries();
            InitBuiltInUiDictionary();

            try
            {
                var harmony = new Harmony(PluginGuid);
                PatchSafe(harmony, typeof(Patch_StatementNode_Start));
                PatchSafe(harmony, typeof(Patch_BookTextNode_Start));
                PatchSafe(harmony, typeof(Patch_BookChoiceNode_Start));
                PatchSafe(harmony, typeof(Patch_StatementChoiceNode_Start));
                PatchSafe(harmony, typeof(Patch_AddToDoNode_Start));
                PatchSafe(harmony, typeof(Patch_SetBubbleTextNode_OnStart));
                PatchSafe(harmony, typeof(Patch_Card_Initialize));
                PatchSafe(harmony, typeof(Patch_StoryTree_Highlight));
                PatchSafe(harmony, typeof(Patch_TMP_SetText));
                Log.LogInfo("Vietnamese pack loaded: " + Strings.Count + " lines, " + Charms.Count + " charms, " + UiStrings.Count + " UI terms.");
            }
            catch (Exception ex)
            {
                Log.LogError("Vietnamese init failed: " + ex);
            }

            SceneManager.sceneLoaded += OnSceneLoaded;
            EnsureFontFallbacks();
            SweepSceneUiTexts();
        }

        private void OnDestroy()
        {
            SceneManager.sceneLoaded -= OnSceneLoaded;
        }

        private void OnSceneLoaded(Scene scene, LoadSceneMode mode)
        {
            _fallbacksApplied = false;
            EnsureFontFallbacks();
            SweepSceneUiTexts();
        }

        private void Update()
        {
            if (Time.unscaledTime >= _nextSweep)
            {
                _nextSweep = Time.unscaledTime + 0.5f;
                EnsureFontFallbacks();
                SweepSceneUiTexts();
            }
        }

        private static void PatchSafe(Harmony harmony, Type t)
        {
            try { harmony.CreateClassProcessor(t).Patch(); }
            catch (Exception ex) { Log.LogWarning("Skip patch " + t.Name + ": " + ex.Message); }
        }

        private void LoadDictionaries()
        {
            string dir = Path.GetDirectoryName(Info.Location);
            string strPath = Path.Combine(dir, "vi_strings.tsv");
            if (File.Exists(strPath))
            {
                int loaded = 0;
                foreach (var rawLine in File.ReadAllLines(strPath, Encoding.UTF8))
                {
                    if (string.IsNullOrEmpty(rawLine) || rawLine.StartsWith("#")) continue;
                    int tab = rawLine.IndexOf('\t');
                    if (tab <= 0) continue;
                    string key = Unescape(rawLine.Substring(0, tab));
                    string val = Unescape(rawLine.Substring(tab + 1));
                    if (!string.IsNullOrEmpty(key) && !string.IsNullOrEmpty(val))
                    {
                        Strings[key] = val;
                        string tk = key.Trim();
                        if (!StringsTrimmed.ContainsKey(tk)) StringsTrimmed[tk] = val.Trim();
                        loaded++;
                    }
                }
                Log.LogInfo("Loaded " + loaded + " strings from vi_strings.tsv");
            }
            else
            {
                Log.LogWarning("Missing vi_strings.tsv at " + strPath);
            }

            string charmPath = Path.Combine(dir, "vi_charms.tsv");
            if (File.Exists(charmPath))
            {
                foreach (var rawLine in File.ReadAllLines(charmPath, Encoding.UTF8))
                {
                    if (string.IsNullOrEmpty(rawLine) || rawLine.StartsWith("#")) continue;
                    int tab = rawLine.IndexOf('\t');
                    if (tab <= 0) continue;
                    string k = rawLine.Substring(0, tab).Trim();
                    string v = rawLine.Substring(tab + 1).Trim();
                    if (!string.IsNullOrEmpty(k) && !string.IsNullOrEmpty(v))
                        Charms[k] = v;
                }
            }
        }

        private static string Unescape(string s)
        {
            return s.Replace("\\r", "\r").Replace("\\n", "\n").Replace("\\t", "\t").Replace("\\\\", "\\");
        }

        private void InitBuiltInUiDictionary()
        {
            string[,] pairs = new string[,] {
                { "Play", "Chơi" },
                { "New Game", "Chơi mới" },
                { "Continue", "Tiếp tục" },
                { "Resume", "Tiếp tục" },
                { "Options", "Tùy chọn" },
                { "Settings", "Cài đặt" },
                { "Audio", "Âm thanh" },
                { "Video", "Hình ảnh" },
                { "Controls", "Điều khiển" },
                { "Quit", "Thoát" },
                { "Exit", "Thoát" },
                { "Back", "Quay lại" },
                { "Cancel", "Hủy" },
                { "Confirm", "Xác nhận" },
                { "Yes", "Có" },
                { "No", "Không" },
                { "OK", "Đồng ý" },
                { "Reset", "Đặt lại" },
                { "Reset Game", "Chơi lại từ đầu" },
                { "Reset Progress", "Xóa tiến trình" },
                { "Are you sure?", "Bạn có chắc không?" },
                { "Master Volume", "Âm lượng tổng" },
                { "Main Volume", "Âm lượng chính" },
                { "Music", "Nhạc nền" },
                { "Music Volume", "Âm lượng nhạc" },
                { "Voice Over", "Giọng kể" },
                { "Voice Over Volume", "Âm lượng giọng kể" },
                { "Text Speed", "Tốc độ chữ" },
                { "Text Volume", "Âm lượng chữ" },
                { "Resolution", "Độ phân giải" },
                { "Fullscreen", "Toàn màn hình" },
                { "Windowed", "Cửa sổ" },
                { "Apply", "Áp dụng" },
                { "Paused", "Tạm dừng" },
                { "Pause", "Tạm dừng" },
                { "Press any button to continue", "Nhấn phím bất kỳ để tiếp tục" },
                { "Press any key to continue", "Nhấn phím bất kỳ để tiếp tục" },
                { "Click to continue", "Nhấp để tiếp tục" },
                { "Loading...", "Đang tải..." },
                { "Loading", "Đang tải" },
                { "Save", "Lưu" },
                { "Load", "Tải" },
                { "Auto Save", "Tự động lưu" },
                { "Last Save", "Lần lưu gần nhất" },
                { "Charms", "Bùa" },
                { "To-Do", "Việc cần làm" },
                { "To-Dos", "Việc cần làm" },
                { "To Do", "Việc cần làm" },
                { "The Chronicle", "Biên Niên Sử" },
                { "Chronicle", "Biên Niên Sử" },
                { "Inventory", "Túi đồ" },
                { "Interact", "Tương tác" },
                { "Move", "Di chuyển" },
                { "Fast Forward", "Tua nhanh" },
                { "Skip", "Bỏ qua" },
                { "Replay", "Chơi lại" },
                { "Credits", "Đội ngũ sản xuất" },
                { "Thank you for playing!", "Cảm ơn bạn đã chơi!" },
                { "The End", "Hết" },
                { "Default", "Mặc định" },
                { "On", "Bật" },
                { "Off", "Tắt" },
                { "Close", "Đóng" },
                { "Open", "Mở" },
                { "Grab", "Cầm" },
                { "Drop", "Thả" },
                { "Throw", "Ném" },
                { "Chill", "Thư giãn" },
                { "Inspect", "Kiểm tra" },
                { "Read", "Đọc" },
                { "Speak", "Nói chuyện" },
                { "Talk", "Nói chuyện" },
                { "Enter", "Đi vào" },
                { "Leave", "Rời đi" },
                { "Next", "Tiếp" },
                { "Previous", "Trước" },
                { "Chapter", "Chương" }
            };
            for (int i = 0; i < pairs.GetLength(0); i++)
            {
                UiStrings[pairs[i, 0]] = pairs[i, 1];
            }
        }

        internal static string TranslateStory(string src)
        {
            if (string.IsNullOrEmpty(src)) return src;
            string tr;
            if (Strings.TryGetValue(src, out tr)) return tr;
            string trimmed = src.Trim();
            if (StringsTrimmed.TryGetValue(trimmed, out tr))
            {
                int lead = src.Length - src.TrimStart().Length;
                int trail = src.Length - src.TrimEnd().Length;
                string prefix = lead > 0 ? src.Substring(0, lead) : "";
                string suffix = trail > 0 ? src.Substring(src.Length - trail) : "";
                return prefix + tr + suffix;
            }
            return src;
        }

        internal static string TranslateCharm(string name)
        {
            if (string.IsNullOrEmpty(name)) return name;
            string tr;
            if (Charms.TryGetValue(name.Trim(), out tr)) return tr;
            return name;
        }

        internal static string TranslateUi(string src)
        {
            if (string.IsNullOrEmpty(src)) return src;
            string t = src.Trim();
            if (t.Length == 0 || t.Length > 140) return src;
            string tr;
            if (UiStrings.TryGetValue(t, out tr)) return tr;
            if (Charms.TryGetValue(t, out tr)) return tr;
            if (StringsTrimmed.TryGetValue(t, out tr)) return tr;
            return src;
        }

        internal void EnsureFontFallbacksIfNeeded()
        {
            if (!_fallbacksApplied || _createdFallbacks.Count == 0) EnsureFontFallbacks();
        }

        private void EnsureFontFallbacks()
        {
            try
            {
                if (_createdFallbacks.Count == 0)
                {
                    string[] preferred = { "OpenSans-Regular", "OpenSans-Bold", "Merriweather-Regular" };
                    var fonts = Resources.FindObjectsOfTypeAll<Font>();
                    foreach (var pName in preferred)
                    {
                        foreach (var f in fonts)
                        {
                            if (f != null && f.name == pName)
                            {
                                var fa = TMP_FontAsset.CreateFontAsset(f, 48, 5, GlyphRenderMode.SDFAA, 1024, 1024, AtlasPopulationMode.Dynamic, true);
                                if (fa != null)
                                {
                                    fa.name = pName + "_VI_Fallback";
                                    DontDestroyOnLoad(fa);
                                    _createdFallbacks.Add(fa);
                                    Log.LogInfo("Created Vietnamese dynamic SDF fallback: " + fa.name);
                                }
                                break;
                            }
                        }
                    }
                }

                if (_createdFallbacks.Count == 0) return;

                // Register globally in TMP_Settings.fallbackFontAssets
                var globalList = TMP_Settings.fallbackFontAssets;
                if (globalList != null)
                {
                    foreach (var fb in _createdFallbacks)
                    {
                        if (!globalList.Contains(fb)) globalList.Add(fb);
                    }
                }

                // Attach to every loaded TMP_FontAsset (Caveat, Slabo27px, Limelight, etc.)
                var allTmp = Resources.FindObjectsOfTypeAll<TMP_FontAsset>();
                foreach (var fa in allTmp)
                {
                    if (fa == null) continue;
                    int id = fa.GetInstanceID();
                    if (_patchedFontIds.Contains(id) || _createdFallbacks.Contains(fa)) continue;
                    if (fa.fallbackFontAssetTable == null)
                        fa.fallbackFontAssetTable = new List<TMP_FontAsset>();
                    foreach (var fb in _createdFallbacks)
                    {
                        if (!fa.fallbackFontAssetTable.Contains(fb))
                            fa.fallbackFontAssetTable.Add(fb);
                    }
                    _patchedFontIds.Add(id);
                }

                _fallbacksApplied = true;
            }
            catch (Exception ex)
            {
                if (!_fallbacksApplied) Log.LogWarning("Font fallback warning: " + ex.Message);
            }
        }

        private void SweepSceneUiTexts()
        {
            try
            {
                var tmps = UnityEngine.Object.FindObjectsOfType<TextMeshProUGUI>();
                foreach (var t in tmps)
                {
                    if (t == null || string.IsNullOrEmpty(t.text)) continue;
                    // Skip trainer canvas so trainer manages its own VI/EN labels
                    if (t.transform.root != null && t.transform.root.name == "BeaconPinesTrainerCanvas") continue;
                    string orig = t.text;
                    string tr = TranslateUi(orig);
                    if (tr != orig)
                    {
                        t.text = tr;
                        _translatedCount++;
                    }
                }
            }
            catch { }
        }
    }

    [HarmonyPatch(typeof(StatementNode), "Start")]
    internal static class Patch_StatementNode_Start
    {
        static void Prefix(StatementNode __instance)
        {
            if (__instance != null && !string.IsNullOrEmpty(__instance.text))
                __instance.text = VietnamesePlugin.TranslateStory(__instance.text);
        }
    }

    [HarmonyPatch(typeof(BookTextNode), "Start")]
    internal static class Patch_BookTextNode_Start
    {
        static void Prefix(BookTextNode __instance)
        {
            if (__instance != null && !string.IsNullOrEmpty(__instance.text))
                __instance.text = VietnamesePlugin.TranslateStory(__instance.text);
        }
    }

    [HarmonyPatch(typeof(BookChoiceNode), "Start")]
    internal static class Patch_BookChoiceNode_Start
    {
        static void Prefix(BookChoiceNode __instance)
        {
            if (__instance != null && !string.IsNullOrEmpty(__instance.text))
                __instance.text = VietnamesePlugin.TranslateStory(__instance.text);
        }
    }

    [HarmonyPatch(typeof(StatementChoiceNode), "Start")]
    internal static class Patch_StatementChoiceNode_Start
    {
        static void Prefix(StatementChoiceNode __instance)
        {
            if (__instance != null && !string.IsNullOrEmpty(__instance.text))
                __instance.text = VietnamesePlugin.TranslateStory(__instance.text);
        }
    }

    [HarmonyPatch(typeof(AddToDoNode), "Start")]
    internal static class Patch_AddToDoNode_Start
    {
        static void Prefix(AddToDoNode __instance)
        {
            if (__instance != null && !string.IsNullOrEmpty(__instance.text))
                __instance.text = VietnamesePlugin.TranslateStory(__instance.text);
        }
    }

    [HarmonyPatch(typeof(SetBubbleTextNode), "OnStart")]
    internal static class Patch_SetBubbleTextNode_OnStart
    {
        static void Prefix(SetBubbleTextNode __instance)
        {
            if (__instance == null) return;
            var f = AccessTools.Field(typeof(SetBubbleTextNode), "text");
            if (f == null) return;
            var s = f.GetValue(__instance) as string;
            if (!string.IsNullOrEmpty(s))
                f.SetValue(__instance, VietnamesePlugin.TranslateStory(s));
        }
    }

    [HarmonyPatch(typeof(Card), "Initialize", new Type[] { typeof(CardInfo), typeof(Card.DisplayType) })]
    internal static class Patch_Card_Initialize
    {
        private static readonly System.Reflection.FieldInfo CardTextField = AccessTools.Field(typeof(Card), "text");
        static void Postfix(Card __instance, CardInfo cardInfo)
        {
            if (__instance == null || cardInfo == null || CardTextField == null) return;
            var tm = CardTextField.GetValue(__instance) as TextMeshProUGUI;
            if (tm != null) tm.text = VietnamesePlugin.TranslateCharm(cardInfo.name);
        }
    }

    [HarmonyPatch(typeof(StoryTree), "Highlight", new Type[] { typeof(TurningPoint), typeof(bool), typeof(bool) })]
    internal static class Patch_StoryTree_Highlight
    {
        static void Postfix(StoryTree __instance)
        {
            if (__instance != null && __instance.turningPointTitle != null && !string.IsNullOrEmpty(__instance.turningPointTitle.text))
            {
                __instance.turningPointTitle.text = VietnamesePlugin.TranslateUi(__instance.turningPointTitle.text);
            }
        }
    }

    [HarmonyPatch(typeof(TMP_Text), "set_text")]
    internal static class Patch_TMP_SetText
    {
        static void Prefix(TMP_Text __instance, ref string value)
        {
            if (string.IsNullOrEmpty(value) || __instance == null) return;
            if (__instance.transform.root != null && __instance.transform.root.name == "BeaconPinesTrainerCanvas") return;
            if (VietnamesePlugin.Instance != null) VietnamesePlugin.Instance.EnsureFontFallbacksIfNeeded();
            string tr = VietnamesePlugin.TranslateUi(value);
            if (tr != value) value = tr;
        }
    }
}
