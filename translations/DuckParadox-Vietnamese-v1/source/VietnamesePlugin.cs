using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Text;
using BepInEx;
using BepInEx.Configuration;
using BepInEx.Logging;
using HarmonyLib;
using Localization;
using TMPro;
using UnityEngine;
using UnityEngine.SceneManagement;
using UnityEngine.TextCore.LowLevel;

namespace DuckParadoxVietnamese
{
    [BepInPlugin("drake.duckparadox.vietnamese", "Duck Paradox Vietnamese Language Pack", "1.0.0")]
    public class VietnamesePlugin : BaseUnityPlugin
    {
        public const int ViLangIndex = 10;
        internal static ManualLogSource LogSrc;
        internal static string AssetsDir;
        internal static readonly Dictionary<string, string> ViDict = new Dictionary<string, string>(StringComparer.Ordinal);
        internal static TMP_FontAsset ViFont;
        private static ConfigEntry<bool> _cfgAutoDefaultVi;

        private static readonly FieldInfo F_RuntimeDict = AccessTools.Field(typeof(LocalizationService), "m_RuntimeDictionary");
        private static readonly FieldInfo F_CurrentLang = AccessTools.Field(typeof(LocalizationService), "m_Current");
        private static readonly MethodInfo M_ChangeLanguage = AccessTools.Method(typeof(SettingsController), "ChangeLanguage", new[] { typeof(int) });

        private static readonly string AllViChars =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.,:;!?\"'()-+*/%=_@#&[]{}<>~|\\^` " +
            "\u00C0\u00C1\u1EA2\u00C3\u1EA0\u0102\u1EB0\u1EAE\u1EB2\u1EB4\u1EB6\u00C2\u1EA6\u1EA4\u1EA8\u1EAA\u1EAC" +
            "\u00C8\u00C9\u1EBA\u1EBC\u1EB8\u00CA\u1EC0\u1EBE\u1EC2\u1EC4\u1EC6" +
            "\u00CC\u00CD\u1EC8\u0128\u1ECA\u00D2\u00D3\u1ECE\u00D5\u1ECC\u00D4\u1ED2\u1ED0\u1ED4\u1ED6\u1ED8\u01A0\u1EDC\u1EDA\u1EDE\u1EE0\u1EE2" +
            "\u00D9\u00DA\u1EE6\u0168\u1EE4\u01AF\u1EEA\u1EE8\u1EEC\u1EEE\u1EF0\u1EF2\u00DD\u1EF6\u1EF8\u1EF4\u0110" +
            "\u00E0\u00E1\u1EA3\u00E3\u1EA1\u0103\u1EB1\u1EAF\u1EB3\u1EB5\u1EB7\u00E2\u1EA7\u1EA5\u1EA9\u1EAB\u1EAD" +
            "\u00E8\u00E9\u1EBB\u1EBD\u1EB9\u00EA\u1EC1\u1EBF\u1EC3\u1EC5\u1EC7" +
            "\u00EC\u00ED\u1EC9\u0129\u1ECB\u00F2\u00F3\u1ECF\u00F5\u1ECD\u00F4\u1ED3\u1ED1\u1ED5\u1ED7\u1ED9\u01A1\u1EDD\u1EDB\u1EDF\u1EE1\u1EE3" +
            "\u00F9\u00FA\u1EE7\u0169\u1EE5\u01B0\u1EEB\u1EE9\u1EED\u1EEF\u1EF1\u1EF3\u00FD\u1EF7\u1EF9\u1EF5\u0111\u00A9\u2013\u2014";

        private void Awake()
        {
            LogSrc = Logger;
            AssetsDir = Path.Combine(Path.GetDirectoryName(Info.Location), "DuckParadoxVI");
            _cfgAutoDefaultVi = Config.Bind("General", "SelectVietnameseOnFirstLaunch", true,
                "Switch active game language to Tiếng Việt on first run after installing the pack.");

            LoadTsv(Path.Combine(AssetsDir, "vi.tsv"));
            new Harmony("drake.duckparadox.vietnamese").PatchAll(typeof(Hooks));
            SceneManager.sceneLoaded += (_, __) => AttachFallbacks();
            LogSrc.LogInfo($"DuckParadoxVietnamese v1.0.0 loaded ({ViDict.Count} entries from {AssetsDir}).");
        }

        private static void LoadTsv(string path)
        {
            if (!File.Exists(path))
            {
                LogSrc.LogError("Missing translation table: " + path);
                return;
            }
            ViDict.Clear();
            foreach (string rawLine in File.ReadAllLines(path, Encoding.UTF8))
            {
                if (string.IsNullOrEmpty(rawLine)) continue;
                int tab = rawLine.IndexOf('\t');
                if (tab <= 0) continue;
                string key = rawLine.Substring(0, tab);
                string val = rawLine.Substring(tab + 1)
                    .Replace("\\n", "\n")
                    .Replace("\\\\", "\\");
                ViDict[key] = val;
            }
        }

        private static bool EnsureViFont()
        {
            if (ViFont != null) return true;
            string ttfPath = Path.Combine(AssetsDir, "BeVietnamPro-Bold.ttf");
            if (!File.Exists(ttfPath))
            {
                LogSrc.LogError("Missing font file: " + ttfPath);
                return false;
            }
            try
            {
                TMP_FontAsset[] all = Resources.FindObjectsOfTypeAll<TMP_FontAsset>();
                TMP_FontAsset baseFa = null;
                if (all != null)
                {
                    foreach (var f in all)
                    {
                        if (f != null && f.material != null && (baseFa == null || f.name.Contains("LanaPixel") || f.name.Contains("LiberationSans")))
                        {
                            baseFa = f;
                            if (f.name.Contains("LiberationSans SDF")) break;
                        }
                    }
                }

                var osFont = new Font(ttfPath);
                osFont.hideFlags = HideFlags.HideAndDontSave;
                int pad = 6;
                var fa = TMP_FontAsset.CreateFontAsset(osFont, 64, pad, GlyphRenderMode.SDFAA, 1024, 1024, AtlasPopulationMode.Dynamic, true);
                if (fa == null) throw new Exception("CreateFontAsset returned null");
                fa.name = "BeVietnamPro-Bold-VI";

                if (baseFa != null && baseFa.material != null)
                {
                    var mat = new Material(baseFa.material);
                    mat.name = fa.name + " Material";
                    Texture atlas = fa.atlasTexture;
                    mat.SetTexture(ShaderUtilities.ID_MainTex, atlas);
                    mat.SetFloat(ShaderUtilities.ID_TextureWidth, atlas.width);
                    mat.SetFloat(ShaderUtilities.ID_TextureHeight, atlas.height);
                    mat.SetFloat(ShaderUtilities.ID_GradientScale, pad + 1);
                    fa.material = mat;
                }

                fa.TryAddCharacters(AllViChars, out string missing);
                ProtectFont(fa);
                ViFont = fa;
                LogSrc.LogInfo($"Built TMP font {fa.name} glyphs={fa.characterTable.Count} missing={missing?.Length ?? 0}");
                AttachFallbacks();
                return true;
            }
            catch (Exception ex)
            {
                LogSrc.LogError("Font creation failed: " + ex);
                return false;
            }
        }

        private static void ProtectFont(TMP_FontAsset fa)
        {
            if (fa == null) return;
            fa.hideFlags = HideFlags.HideAndDontSave;
            if (fa.material != null) fa.material.hideFlags = HideFlags.HideAndDontSave;
            if (fa.sourceFontFile != null) fa.sourceFontFile.hideFlags = HideFlags.HideAndDontSave;
            if (fa.atlasTextures != null)
            {
                foreach (var tx in fa.atlasTextures)
                    if (tx != null) tx.hideFlags = HideFlags.HideAndDontSave;
            }
        }

        private static void AttachFallbacks()
        {
            if (ViFont == null) return;
            try
            {
                if (TMP_Settings.fallbackFontAssets != null && !TMP_Settings.fallbackFontAssets.Contains(ViFont))
                    TMP_Settings.fallbackFontAssets.Add(ViFont);
                foreach (var fa in Resources.FindObjectsOfTypeAll<TMP_FontAsset>())
                {
                    if (fa == null || fa == ViFont) continue;
                    if (fa.fallbackFontAssetTable == null)
                        fa.fallbackFontAssetTable = new List<TMP_FontAsset>();
                    if (!fa.fallbackFontAssetTable.Contains(ViFont))
                        fa.fallbackFontAssetTable.Add(ViFont);
                }
            }
            catch { }
        }

        private static class Hooks
        {
            [HarmonyPostfix, HarmonyPatch(typeof(LocalizationService), "Awake")]
            private static void PostLocAwake(LocalizationService __instance)
            {
                EnsureViFont();
                var dict = F_RuntimeDict?.GetValue(__instance) as Dictionary<string, List<string>>;
                if (dict != null)
                {
                    int populated = 0;
                    foreach (var kv in dict)
                    {
                        var list = kv.Value;
                        if (list == null) continue;
                        string viText = ViDict.TryGetValue(kv.Key, out string found)
                            ? found
                            : (list.Count > 0 ? list[0] : kv.Key);
                        while (list.Count < ViLangIndex) list.Add(list.Count > 0 ? list[0] : "");
                        if (list.Count == ViLangIndex) list.Add(viText);
                        else list[ViLangIndex] = viText;
                        populated++;
                    }
                    LogSrc.LogInfo($"Injected Vietnamese slot ({ViLangIndex}) into {populated} LocalizationService keys.");
                }

                int savedLang = PlayerPrefs.GetInt("Lang", -1);
                if (savedLang == ViLangIndex)
                {
                    F_CurrentLang?.SetValue(__instance, (eSupportedLanguage)ViLangIndex);
                }
                else if (_cfgAutoDefaultVi.Value)
                {
                    _cfgAutoDefaultVi.Value = false;
                    __instance.SetLanguage((eSupportedLanguage)ViLangIndex);
                }
            }

            [HarmonyPrefix, HarmonyPatch(typeof(LocalizationFontCollection), nameof(LocalizationFontCollection.GetFontAsset))]
            private static bool PrefixGetFontAsset(eSupportedLanguage _lang, ref TMP_FontAsset __result)
            {
                if ((int)_lang == ViLangIndex && EnsureViFont())
                {
                    __result = ViFont;
                    return false;
                }
                return true;
            }

            [HarmonyPrefix, HarmonyPatch(typeof(SettingsController), nameof(SettingsController.PrevLanguage))]
            private static bool PrefixPrevLang(SettingsController __instance)
            {
                if (LocalizationService.Instance == null || M_ChangeLanguage == null) return true;
                UIAudioManager.Instance?.PlayUIBtnSFX(ButtonChoiceForSFXOption._SettingsMenuLanguageArrowLeftClick);
                int cur = (int)LocalizationService.Instance.CurrentLang - 1;
                if (cur < 0) cur = ViLangIndex;
                M_ChangeLanguage.Invoke(__instance, new object[] { cur });
                return false;
            }

            [HarmonyPrefix, HarmonyPatch(typeof(SettingsController), nameof(SettingsController.NextLanguage))]
            private static bool PrefixNextLang(SettingsController __instance)
            {
                if (LocalizationService.Instance == null || M_ChangeLanguage == null) return true;
                UIAudioManager.Instance?.PlayUIBtnSFX(ButtonChoiceForSFXOption._SettingsMenuLanguageArrowRightClick);
                int cur = (int)LocalizationService.Instance.CurrentLang + 1;
                if (cur > ViLangIndex) cur = 0;
                M_ChangeLanguage.Invoke(__instance, new object[] { cur });
                return false;
            }

            [HarmonyPostfix, HarmonyPatch(typeof(TimeMachine), "ChargeTimeMachine")]
            private static void PostChargeTM(TimeMachine __instance)
            {
                if (LocalizationService.Instance != null && (int)LocalizationService.Instance.CurrentLang == ViLangIndex && __instance.soulsText != null)
                {
                    if (ViFont != null) __instance.soulsText.font = ViFont;
                    __instance.soulsText.text = "S\u1EB5n s\u00E0ng!";
                }
            }
        }
    }
}
