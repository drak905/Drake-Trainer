using System;
using System.Collections;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Text;
using BepInEx;
using BepInEx.Configuration;
using BepInEx.Logging;
using HarmonyLib;
using Localization;
using Localization.Tools;
using UnityEngine;
using UnityEngine.Events;
using UnityEngine.SceneManagement;
using UnityEngine.UI;
using com.isartdigital.spear;

namespace SymphoniaVietnamese
{
    [BepInPlugin("drake.symphonia.vietnamese", "Symphonia Vietnamese Language Pack", "1.0.0")]
    public class VietnamesePlugin : BaseUnityPlugin
    {
        public const int ViLangIndex = 2; // Maps cleanly onto unused Languages.Spanish slot
        public const string ViLanguageLabel = "Ti\u1EBFng Vi\u1EC7t";

        internal static ManualLogSource LogSrc;
        internal static string AssetsDir;
        internal static readonly Dictionary<int, string> ViDict = new Dictionary<int, string>();
        internal static Font ViSerifFont;
        internal static Sprite ViControlsSprite;
        internal static Sprite OrigControlsSprite;
        private static ConfigEntry<bool> _cfgAutoDefaultVi;

        private static bool _allowLangChange;
        private static readonly Dictionary<int, Font> _origTextFonts = new Dictionary<int, Font>();
        private static readonly Dictionary<int, Vector2> _origTextSizes = new Dictionary<int, Vector2>();
        private static readonly Dictionary<int, int> _origFontSizes = new Dictionary<int, int>();

        private static readonly Dictionary<string, string> _placeViMap = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
        {
            { "Heart of Symphonia", "Tr\u00E1i Tim Symphonia" },
            { "C\u0153ur de Symphonia", "Tr\u00E1i Tim Symphonia" },
            { "Illuminated Orchestra", "D\u00E0n Nh\u1EA1c \u00C1nh S\u00E1ng" },
            { "Orchestre Illumin\u00E9", "D\u00E0n Nh\u1EA1c \u00C1nh S\u00E1ng" },
            { "Sleeping Hamlet", "Ng\u00F4i L\u00E0ng Say Ng\u1EE7" },
            { "Hameau Endormi", "Ng\u00F4i L\u00E0ng Say Ng\u1EE7" },
            { "Slumbering Palace", "Cung \u0110i\u1EC7n Ng\u1EE7 Y\u00EAn" },
            { "Palais Ensommeill\u00E9", "Cung \u0110i\u1EC7n Ng\u1EE7 Y\u00EAn" },
            { "The Edge of the Realm", "R\u00ECa C\u00F5i V\u01B0\u01A1ng Qu\u1ED1c" },
            { "Limites du Royaume", "R\u00ECa C\u00F5i V\u01B0\u01A1ng Qu\u1ED1c" }
        };

        private static readonly string[] _viRanks =
        {
            "Ngh\u1EC7 s\u0129 v\u0129 c\u1EA7m t\u1EADp s\u1EF1",
            "Nh\u1EA1c c\u00F4ng t\u00E0i hoa",
            "B\u1EADc th\u1EA7y di\u1EC5n t\u1EA5u",
            "Nh\u00E0 so\u1EA1n nh\u1EA1c ki\u1EC7t xu\u1EA5t",
            "Huy\u1EC1n tho\u1EA1i Symphonia"
        };

        // Cached reflection fields
        private static readonly FieldInfo F_HText = AccessTools.Field(typeof(HorizontalSelection), "m_text");
        private static readonly FieldInfo F_HElements = AccessTools.Field(typeof(HorizontalSelection), "elements");
        private static readonly FieldInfo F_HIndex = AccessTools.Field(typeof(HorizontalSelection), "index");
        private static readonly FieldInfo F_PlaceText = AccessTools.Field(typeof(PlaceIndication), "m_text");
        private static readonly FieldInfo F_RankLimit = AccessTools.Field(typeof(CollectibleCounterScreen), "m_rankLimit");
        private static readonly FieldInfo F_NobleText = AccessTools.Field(typeof(CollectibleCounterScreen), "m_nobleTitleText");
        private static readonly FieldInfo F_CollectText = AccessTools.Field(typeof(CollectibleCounterScreen), "m_collectibleCounterText");
        private static readonly FieldInfo F_CtrlPC = AccessTools.Field(typeof(ControllerScreen), "m_controllerPC");
        private static readonly FieldInfo F_CtrlJoy = AccessTools.Field(typeof(ControllerScreen), "m_controllerSwitchJoyCon");
        private static readonly FieldInfo F_CtrlPro = AccessTools.Field(typeof(ControllerScreen), "m_controllerSwitchPro");

        private void Awake()
        {
            LogSrc = Logger;
            AssetsDir = Path.Combine(Path.GetDirectoryName(Info.Location), "SymphoniaVI");
            _cfgAutoDefaultVi = Config.Bind("General", "SelectVietnameseOnFirstLaunch", true,
                "Switch active game language to Tieng Viet on first run after installing the pack.");

            LoadTsv(Path.Combine(AssetsDir, "vi.tsv"));
            new Harmony("drake.symphonia.vietnamese").PatchAll(typeof(Hooks));
            SceneManager.sceneLoaded += (_, __) => ApplyFontsAndSelections();
            LogSrc.LogInfo($"SymphoniaVietnamese v1.0.0 loaded ({ViDict.Count} entries from {AssetsDir}).");
        }

        private static void LoadTsv(string path)
        {
            ViDict.Clear();
            if (!File.Exists(path))
            {
                LogSrc.LogError("Missing translation table: " + path);
                return;
            }
            foreach (string rawLine in File.ReadAllLines(path, Encoding.UTF8))
            {
                if (string.IsNullOrEmpty(rawLine)) continue;
                int tab = rawLine.IndexOf('\t');
                if (tab <= 0) continue;
                if (!int.TryParse(rawLine.Substring(0, tab).Trim(), out int id)) continue;
                string val = rawLine.Substring(tab + 1)
                    .Replace("\\n", "\n")
                    .Replace("\\\\", "\\");
                ViDict[id] = val;
            }
        }

        internal static bool IsVietnameseActive()
        {
            return PlayerPrefs.GetInt("Language", 0) == ViLangIndex ||
                   Localization_Setting.OriginalLanguage == (Languages)ViLangIndex;
        }

        internal static Font EnsureViFont()
        {
            if (ViSerifFont != null) return ViSerifFont;
            try
            {
                ViSerifFont = Font.CreateDynamicFontFromOSFont(
                    new[] { "Palatino Linotype", "Times New Roman", "Cambria", "Segoe UI", "Arial" }, 40);
                if (ViSerifFont != null)
                {
                    ViSerifFont.hideFlags = HideFlags.HideAndDontSave;
                    LogSrc.LogInfo("Created Vietnamese dynamic serif font: " + string.Join(", ", ViSerifFont.fontNames ?? new string[0]));
                }
            }
            catch (Exception ex)
            {
                LogSrc.LogError("Failed creating dynamic OS font: " + ex);
            }
            return ViSerifFont;
        }

        internal static Sprite EnsureViControlsSprite()
        {
            if (ViControlsSprite != null) return ViControlsSprite;
            string pngPath = Path.Combine(AssetsDir, "UI_ControlsVI_XBox.png");
            if (!File.Exists(pngPath))
            {
                LogSrc.LogWarning("Controls texture not found: " + pngPath);
                return null;
            }
            try
            {
                byte[] data = File.ReadAllBytes(pngPath);
                var tex = new Texture2D(2, 2, TextureFormat.RGBA32, false);
                if (!ImageConversion.LoadImage(tex, data, false))
                {
                    LogSrc.LogError("ImageConversion.LoadImage failed on " + pngPath);
                    return null;
                }
                tex.name = "UI_ControlsVI_XBox";
                tex.hideFlags = HideFlags.HideAndDontSave;
                ViControlsSprite = Sprite.Create(
                    tex,
                    new Rect(0, 0, tex.width, tex.height),
                    new Vector2(0.5f, 0.5f),
                    100f);
                ViControlsSprite.name = "UI_ControlsVI_XBox_Sprite";
                ViControlsSprite.hideFlags = HideFlags.HideAndDontSave;
                LogSrc.LogInfo($"Loaded VI controls sprite ({tex.width}x{tex.height})");
            }
            catch (Exception ex)
            {
                LogSrc.LogError("Failed loading UI_ControlsVI_XBox.png: " + ex);
            }
            return ViControlsSprite;
        }

        internal static void ApplyFontAndLayoutToText(Text t, bool useVi)
        {
            if (t == null) return;
            int id = t.GetInstanceID();
            if (!_origTextFonts.ContainsKey(id) && t.font != null && t.font != ViSerifFont)
            {
                _origTextFonts[id] = t.font;
            }
            if (!_origTextSizes.ContainsKey(id) && t.rectTransform != null)
            {
                _origTextSizes[id] = t.rectTransform.sizeDelta;
            }
            if (!_origFontSizes.ContainsKey(id))
            {
                _origFontSizes[id] = t.fontSize;
            }

            if (useVi)
            {
                var vf = EnsureViFont();
                if (vf != null && t.font != vf) t.font = vf;

                string goName = t.gameObject.name;
                string pName = t.transform.parent != null ? t.transform.parent.name : "";
                string gpName = (t.transform.parent != null && t.transform.parent.parent != null) ? t.transform.parent.parent.name : "";
                bool isMultiLineCredit = goName.StartsWith("Text_ThankYou", StringComparison.OrdinalIgnoreCase);
                bool isTopBanner = pName == "Top" && (gpName.Contains("Pause") || gpName.Contains("Credit"));
                if (isMultiLineCredit)
                {
                    t.horizontalOverflow = HorizontalWrapMode.Wrap;
                    t.verticalOverflow = VerticalWrapMode.Overflow;
                }
                else
                {
                    if (isTopBanner && _origFontSizes.TryGetValue(id, out int origFs) && origFs > 20)
                    {
                        t.fontSize = Mathf.RoundToInt(origFs * 0.65f);
                    }
                    t.horizontalOverflow = HorizontalWrapMode.Overflow;
                    t.verticalOverflow = VerticalWrapMode.Overflow;
                    if (t.rectTransform != null && _origTextSizes.TryGetValue(id, out Vector2 origSize))
                    {
                        float prefW = t.preferredWidth;
                        if (prefW > 0f)
                        {
                            float targetW = Mathf.Max(origSize.x, prefW + 14f);
                            if (Mathf.Abs(t.rectTransform.sizeDelta.x - targetW) > 1f)
                            {
                                t.rectTransform.sizeDelta = new Vector2(targetW, origSize.y);
                            }
                        }
                    }
                }
            }
            else
            {
                if (_origTextFonts.TryGetValue(id, out Font orig) && orig != null && t.font != orig)
                {
                    t.font = orig;
                }
                if (_origFontSizes.TryGetValue(id, out int origFs) && t.fontSize != origFs)
                {
                    t.fontSize = origFs;
                }
                if (t.rectTransform != null && _origTextSizes.TryGetValue(id, out Vector2 origSize))
                {
                    t.rectTransform.sizeDelta = origSize;
                }
            }
        }

        internal static void EnsureLanguageOption(HorizontalSelection hs)
        {
            if (hs == null || hs.dataName != "Language") return;
            var list = F_HElements?.GetValue(hs) as List<SelectionElement>;
            if (list == null) return;
            bool hasVi = false;
            for (int i = 0; i < list.Count; i++)
            {
                if (list[i] != null && list[i].m_newText == ViLanguageLabel)
                {
                    hasVi = true;
                    break;
                }
            }
            if (!hasVi)
            {
                var el = new SelectionElement
                {
                    m_newText = ViLanguageLabel,
                    OnSelect = new UnityEvent()
                };
                el.OnSelect.AddListener(() =>
                {
                    _allowLangChange = true;
                    try { UIManager.Instance?.SetLanguage("Vietnamese"); }
                    finally { _allowLangChange = false; }
                });
                list.Add(el);
            }
        }

        internal static void UpdateHorizontalSelectionLabels(HorizontalSelection hs, bool useVi)
        {
            if (hs == null) return;
            EnsureLanguageOption(hs);
            var list = F_HElements?.GetValue(hs) as List<SelectionElement>;
            var txt = F_HText?.GetValue(hs) as Text;
            int idx = F_HIndex != null ? (int)F_HIndex.GetValue(hs) : 0;

            if ((hs.dataName == "ShakeScreen" || hs.dataName == "Joy") && list != null && list.Count >= 2)
            {
                if (useVi)
                {
                    list[0].m_newText = "B\u1EADt";
                    list[1].m_newText = "T\u1EAFt";
                }
                else
                {
                    list[0].m_newText = "On";
                    list[1].m_newText = "Off";
                }
            }
            if (txt != null)
            {
                if (list != null && idx >= 0 && idx < list.Count && list[idx] != null)
                {
                    txt.text = list[idx].m_newText;
                }
                ApplyFontAndLayoutToText(txt, useVi);
            }
        }

        internal static void ApplyFontsAndSelections()
        {
            bool useVi = IsVietnameseActive();
            try
            {
                foreach (var t in Resources.FindObjectsOfTypeAll<Text>())
                {
                    ApplyFontAndLayoutToText(t, useVi);
                }
                foreach (var hs in Resources.FindObjectsOfTypeAll<HorizontalSelection>())
                {
                    UpdateHorizontalSelectionLabels(hs, useVi);
                }
            }
            catch { }
        }

        internal static void ApplyActiveLanguage(UIManager ui, int langIndex)
        {
            if (ui == null) return;
            _allowLangChange = true;
            try
            {
                if (langIndex == 0) ui.SetLanguage("English");
                else if (langIndex == 1) ui.SetLanguage("French");
                else ui.SetLanguage("Vietnamese");
            }
            finally
            {
                _allowLangChange = false;
            }
        }

        private static class Hooks
        {
            [HarmonyPostfix, HarmonyPatch(typeof(Localization_ParseXML), nameof(Localization_ParseXML.LoadDictionary_XML))]
            private static void PostLoadDict(ref Dictionary<int, Dictionary<Languages, string>> __result)
            {
                if (__result == null) return;
                int injected = 0;
                foreach (var kv in ViDict)
                {
                    if (!__result.TryGetValue(kv.Key, out var langMap))
                    {
                        langMap = new Dictionary<Languages, string>();
                        __result[kv.Key] = langMap;
                    }
                    langMap[(Languages)ViLangIndex] = kv.Value;
                    injected++;
                }
                LogSrc.LogInfo($"Injected Vietnamese slot ({ViLangIndex}) into {injected} LocalizationData keys.");
            }

            [HarmonyPostfix, HarmonyPatch(typeof(UIManager), "Start")]
            private static void PostUIManagerStart(UIManager __instance)
            {
                EnsureViFont();
                if (_cfgAutoDefaultVi.Value)
                {
                    _cfgAutoDefaultVi.Value = false;
                    PlayerPrefs.SetInt("Language", ViLangIndex);
                    PlayerPrefs.Save();
                }
                int lang = PlayerPrefs.GetInt("Language", 0);
                if (lang == ViLangIndex)
                {
                    Localization_Setting.OriginalLanguage = (Languages)ViLangIndex;
                    ApplyActiveLanguage(__instance, ViLangIndex);
                }
                else
                {
                    ApplyFontsAndSelections();
                }
            }

            [HarmonyPrefix, HarmonyPatch(typeof(UIManager), "WaitForLocalisationInit")]
            private static bool PrefixWaitForLocInit(UIManager __instance, ref IEnumerator __result)
            {
                __result = FastLocalisationInit(__instance);
                return false;
            }

            private static IEnumerator FastLocalisationInit(UIManager ui)
            {
                yield return new WaitForSeconds(0.25f);
                if (ui != null)
                {
                    ApplyActiveLanguage(ui, PlayerPrefs.GetInt("Language", 0));
                }
            }

            [HarmonyPrefix, HarmonyPatch(typeof(Localization_EventManager), nameof(Localization_EventManager.ChangeLanguage))]
            private static void PrefixChangeLanguage(ref Languages lang)
            {
                if (!_allowLangChange && PlayerPrefs.GetInt("Language", 0) == ViLangIndex && lang != (Languages)ViLangIndex)
                {
                    LogSrc.LogWarning($"Blocked unexpected ChangeLanguage({lang}) while Language==2; forcing Spanish(VI). Stack:\n{new StackTrace(1, false)}");
                    lang = (Languages)ViLangIndex;
                }
            }

            [HarmonyPrefix, HarmonyPatch(typeof(UIManager), nameof(UIManager.SetLanguage))]
            private static bool PrefixSetLanguage(ref string languageName)
            {
                if (!_allowLangChange && PlayerPrefs.GetInt("Language", 0) == ViLangIndex &&
                    !string.Equals(languageName, "Vietnamese", StringComparison.OrdinalIgnoreCase) &&
                    !string.Equals(languageName, "Spanish", StringComparison.OrdinalIgnoreCase) &&
                    !string.Equals(languageName, ViLanguageLabel, StringComparison.OrdinalIgnoreCase))
                {
                    languageName = "Vietnamese";
                }

                if (string.Equals(languageName, "Vietnamese", StringComparison.OrdinalIgnoreCase) ||
                    string.Equals(languageName, "Spanish", StringComparison.OrdinalIgnoreCase) ||
                    string.Equals(languageName, ViLanguageLabel, StringComparison.OrdinalIgnoreCase))
                {
                    if (PlayerPrefs.GetInt("Language", 0) != ViLangIndex)
                    {
                        PlayerPrefs.SetInt("Language", ViLangIndex);
                    }
                    EnsureViFont();
                    Localization_Setting.OriginalLanguage = (Languages)ViLangIndex;
                    _allowLangChange = true;
                    try { Localization_EventManager.ChangeLanguage((Languages)ViLangIndex); }
                    finally { _allowLangChange = false; }
                    ApplyFontsAndSelections();
                    return false;
                }
                return true;
            }

            [HarmonyPostfix, HarmonyPatch(typeof(UIManager), nameof(UIManager.SetLanguage))]
            private static void PostSetLanguage(string languageName)
            {
                if (string.Equals(languageName, "English", StringComparison.OrdinalIgnoreCase))
                {
                    Localization_Setting.OriginalLanguage = Languages.English;
                    ApplyFontsAndSelections();
                }
                else if (string.Equals(languageName, "French", StringComparison.OrdinalIgnoreCase))
                {
                    Localization_Setting.OriginalLanguage = Languages.French;
                    ApplyFontsAndSelections();
                }
            }

            [HarmonyPostfix, HarmonyPatch(typeof(Localization_TextComponent), nameof(Localization_TextComponent.SetText))]
            private static void PostSetText(Localization_TextComponent __instance)
            {
                if (__instance != null && __instance.m_text != null)
                {
                    ApplyFontAndLayoutToText(__instance.m_text, IsVietnameseActive());
                }
            }

            [HarmonyPostfix, HarmonyPatch(typeof(SelectableScreen), "OnEnable")]
            private static void PostSelectableOnEnable()
            {
                ApplyFontsAndSelections();
            }

            [HarmonyPostfix, HarmonyPatch(typeof(SelectableScreen), nameof(SelectableScreen.SelectText))]
            private static void PostSelectText(Text textSelected)
            {
                if (textSelected != null)
                {
                    ApplyFontAndLayoutToText(textSelected, IsVietnameseActive());
                }
            }

            [HarmonyPostfix, HarmonyPatch(typeof(SettingsScreen), nameof(SettingsScreen.SelectRightText))]
            private static void PostSelectRightText(Text textSelected)
            {
                if (textSelected != null)
                {
                    ApplyFontAndLayoutToText(textSelected, IsVietnameseActive());
                }
            }

            [HarmonyPrefix, HarmonyPatch(typeof(HorizontalSelection), "OnEnable")]
            private static void PrefixHSOnEnable(HorizontalSelection __instance)
            {
                EnsureLanguageOption(__instance);
            }

            [HarmonyPostfix, HarmonyPatch(typeof(HorizontalSelection), "OnEnable")]
            private static void PostHSOnEnable(HorizontalSelection __instance)
            {
                UpdateHorizontalSelectionLabels(__instance, IsVietnameseActive());
            }

            [HarmonyPrefix, HarmonyPatch(typeof(HorizontalSelection), nameof(HorizontalSelection.ForceSelectElement))]
            private static void PrefixForceSelect(HorizontalSelection __instance, ref int indexElementToActivate)
            {
                EnsureLanguageOption(__instance);
                var list = F_HElements?.GetValue(__instance) as List<SelectionElement>;
                if (list != null && list.Count > 0)
                {
                    indexElementToActivate = Mathf.Clamp(indexElementToActivate, 0, list.Count - 1);
                }
            }

            [HarmonyPostfix, HarmonyPatch(typeof(HorizontalSelection), nameof(HorizontalSelection.ForceSelectElement))]
            private static void PostForceSelect(HorizontalSelection __instance)
            {
                UpdateHorizontalSelectionLabels(__instance, IsVietnameseActive());
            }

            [HarmonyPrefix, HarmonyPatch(typeof(HorizontalSelection), "SwitchSelection")]
            private static void PrefixSwitchSelection(HorizontalSelection __instance)
            {
                if (__instance != null && __instance.dataName == "Language")
                {
                    _allowLangChange = true;
                }
            }

            [HarmonyPostfix, HarmonyPatch(typeof(HorizontalSelection), "SwitchSelection")]
            private static void PostSwitchSelection(HorizontalSelection __instance)
            {
                try
                {
                    if (__instance != null && __instance.dataName == "Language")
                    {
                        int idx = F_HIndex != null ? (int)F_HIndex.GetValue(__instance) : 0;
                        PlayerPrefs.SetInt("Language", idx);
                        ApplyActiveLanguage(UIManager.Instance, idx);
                    }
                    else
                    {
                        UpdateHorizontalSelectionLabels(__instance, IsVietnameseActive());
                    }
                }
                finally
                {
                    _allowLangChange = false;
                }
            }

            [HarmonyPrefix, HarmonyPatch(typeof(PlaceIndication), nameof(PlaceIndication.UpdateText))]
            private static bool PrefixPlaceIndication(PlaceIndication __instance, PlaceIndicationData data)
            {
                var txt = F_PlaceText?.GetValue(__instance) as Text;
                if (txt == null) return true;
                bool useVi = PlayerPrefs.GetInt("Language", 0) == ViLangIndex;
                if (!useVi || data == null)
                {
                    ApplyFontAndLayoutToText(txt, false);
                    return true;
                }

                string viName = null;
                if (!string.IsNullOrEmpty(data.English) && _placeViMap.TryGetValue(data.English.Trim(), out viName)) { }
                else if (!string.IsNullOrEmpty(data.French) && _placeViMap.TryGetValue(data.French.Trim(), out viName)) { }
                if (string.IsNullOrEmpty(viName)) viName = data.English ?? data.French ?? "";

                txt.text = viName;
                ApplyFontAndLayoutToText(txt, true);
                return false;
            }

            [HarmonyPostfix, HarmonyPatch(typeof(CollectibleCounterScreen), "OnEnable")]
            private static void PostCollectibleCounter(CollectibleCounterScreen __instance)
            {
                bool useVi = PlayerPrefs.GetInt("Language", 0) == ViLangIndex;
                var nobleTxt = F_NobleText?.GetValue(__instance) as Text;
                var cntTxt = F_CollectText?.GetValue(__instance) as Text;
                if (!useVi || nobleTxt == null)
                {
                    ApplyFontAndLayoutToText(nobleTxt, false);
                    ApplyFontAndLayoutToText(cntTxt, false);
                    return;
                }

                var limits = F_RankLimit?.GetValue(__instance) as List<int>;
                float collected = CollectibleCombo.Instance != null ? CollectibleCombo.Instance.m_globalCounter : 0f;
                int index = 0;
                if (limits != null)
                {
                    for (int i = 0; i < limits.Count && !(collected < limits[i]); i++)
                    {
                        index = i + 1;
                    }
                }
                index = Mathf.Clamp(index, 0, _viRanks.Length - 1);
                nobleTxt.text = _viRanks[index];
                ApplyFontAndLayoutToText(nobleTxt, true);
                ApplyFontAndLayoutToText(cntTxt, true);
            }

            [HarmonyPrefix, HarmonyPatch(typeof(ControllerScreen), "OnEnable")]
            private static bool PrefixControllerScreen(ControllerScreen __instance)
            {
                var pc = F_CtrlPC?.GetValue(__instance) as List<GameObject>;
                var joy = F_CtrlJoy?.GetValue(__instance) as List<GameObject>;
                var pro = F_CtrlPro?.GetValue(__instance) as List<GameObject>;

                if (pc != null && pc.Count > 0 && pc[0] != null)
                {
                    var img = pc[0].GetComponent<Image>() ?? pc[0].GetComponentInChildren<Image>(true);
                    if (img != null && OrigControlsSprite == null && img.sprite != null && img.sprite != ViControlsSprite)
                    {
                        OrigControlsSprite = img.sprite;
                    }
                    if (PlayerPrefs.GetInt("Language", 0) == ViLangIndex)
                    {
                        for (int i = 0; i < pc.Count; i++) if (pc[i] != null) pc[i].SetActive(false);
                        if (joy != null) for (int i = 0; i < joy.Count; i++) if (joy[i] != null) joy[i].SetActive(false);
                        if (pro != null) for (int i = 0; i < pro.Count; i++) if (pro[i] != null) pro[i].SetActive(false);

                        var viSpr = EnsureViControlsSprite();
                        if (img != null && viSpr != null) img.sprite = viSpr;
                        pc[0].SetActive(true);
                        return false;
                    }
                    if (img != null && OrigControlsSprite != null && img.sprite != OrigControlsSprite)
                    {
                        img.sprite = OrigControlsSprite;
                    }
                }
                return true;
            }
        }
    }
}
