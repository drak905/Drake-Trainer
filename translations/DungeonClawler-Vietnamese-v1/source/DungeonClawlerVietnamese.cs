using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using BepInEx;
using BepInEx.Configuration;
using BepInEx.Logging;
using HarmonyLib;
using I2.Loc;
using TMPro;
using UnityEngine;
using UnityEngine.TextCore.LowLevel;
using Gameplay;
using Platforms;
using Platforms.Settings;

namespace DungeonClawlerVietnamese
{
    [BepInPlugin("drake.dungeonclawler.vietnamese", "Dungeon Clawler Vietnamese", "1.0.0")]
    public class VietnamesePlugin : BaseUnityPlugin
    {
        public static VietnamesePlugin Instance;
        public static ManualLogSource Log;

        private const string LangName = "Vietnamese";
        private const string LangCode = "vi";

        private static ConfigEntry<bool> _autoSelectVi;
        private static Dictionary<string, string> _viTerms = new Dictionary<string, string>(StringComparer.Ordinal);
        private static bool _injected;
        private static bool _fontsApplied;
        private static TMP_FontAsset _viRegularFont;
        private static TMP_FontAsset _viBoldFont;
        private static string _pluginDir;
        private static bool _didAutoSwitch;

        private void Awake()
        {
            Instance = this;
            Log = Logger;
            _pluginDir = Path.GetDirectoryName(typeof(VietnamesePlugin).Assembly.Location);

            _autoSelectVi = Config.Bind("Language", "AutoSelectVietnamese", true,
                "Automatically switch game language to Vietnamese (vi) on startup if available.");

            LoadTranslations();

            try
            {
                var harmony = new Harmony("drake.dungeonclawler.vietnamese");
                harmony.PatchAll(typeof(VietnamesePlugin).Assembly);
                Log.LogInfo("Dungeon Clawler Vietnamese v1.0.0 loaded (" + _viTerms.Count + " terms).");
            }
            catch (Exception ex)
            {
                Log.LogError("Harmony PatchAll failed: " + ex);
            }
        }

        private void LoadTranslations()
        {
            _viTerms.Clear();
            string tsvPath = Path.Combine(_pluginDir, "vi_strings.tsv");
            if (!File.Exists(tsvPath))
            {
                Log.LogWarning("vi_strings.tsv not found at " + tsvPath);
                return;
            }
            string[] lines = File.ReadAllLines(tsvPath, Encoding.UTF8);
            foreach (string rawLine in lines)
            {
                if (string.IsNullOrEmpty(rawLine) || rawLine.StartsWith("#")) continue;
                int tab = rawLine.IndexOf('\t');
                if (tab <= 0) continue;
                string key = Unescape(rawLine.Substring(0, tab));
                string val = Unescape(rawLine.Substring(tab + 1));
                if (!string.IsNullOrEmpty(key))
                    _viTerms[key] = val;
            }
            Log.LogInfo("Loaded " + _viTerms.Count + " Vietnamese translation entries.");
        }

        private static string Unescape(string s)
        {
            if (s.IndexOf('\\') < 0) return s;
            var sb = new StringBuilder(s.Length);
            for (int i = 0; i < s.Length; i++)
            {
                char c = s[i];
                if (c == '\\' && i + 1 < s.Length)
                {
                    char n = s[i + 1];
                    if (n == 'n') { sb.Append('\n'); i++; continue; }
                    if (n == 'r') { sb.Append('\r'); i++; continue; }
                    if (n == 't') { sb.Append('\t'); i++; continue; }
                    if (n == '\\') { sb.Append('\\'); i++; continue; }
                }
                sb.Append(c);
            }
            return sb.ToString();
        }

        private void Update()
        {
            if (!_injected)
            {
                TryInjectVietnamese();
            }
            if (!_fontsApplied && Runtime.Configuration != null)
            {
                EnsureVietnameseFonts();
            }
        }

        public static void TryInjectVietnamese()
        {
            if (LocalizationManager.Sources == null || LocalizationManager.Sources.Count == 0) return;

            int injectedCount = 0;
            foreach (var src in LocalizationManager.Sources)
            {
                if (src == null || src.mLanguages == null || src.mTerms == null) continue;

                int viIdx = -1;
                for (int i = 0; i < src.mLanguages.Count; i++)
                {
                    if (string.Equals(src.mLanguages[i].Code, LangCode, StringComparison.OrdinalIgnoreCase) ||
                        string.Equals(src.mLanguages[i].Name, LangName, StringComparison.OrdinalIgnoreCase))
                    {
                        viIdx = i;
                        break;
                    }
                }

                if (viIdx < 0)
                {
                    var ld = new LanguageData();
                    ld.Name = LangName;
                    ld.Code = LangCode;
                    ld.Flags = 0;
                    src.mLanguages.Add(ld);
                    viIdx = src.mLanguages.Count - 1;
                }

                foreach (var td in src.mTerms)
                {
                    if (td == null || td.Term == null) continue;
                    if (td.Languages == null || td.Languages.Length <= viIdx)
                    {
                        var grown = new string[src.mLanguages.Count];
                        if (td.Languages != null)
                            Array.Copy(td.Languages, grown, td.Languages.Length);
                        td.Languages = grown;
                    }
                    string vi;
                    if (_viTerms.TryGetValue(td.Term, out vi) && !string.IsNullOrEmpty(vi))
                    {
                        td.Languages[viIdx] = vi;
                        injectedCount++;
                    }
                    else if (string.IsNullOrEmpty(td.Languages[viIdx]) && td.Languages.Length > 0)
                    {
                        td.Languages[viIdx] = td.Languages[0];
                    }
                }

                src.UpdateDictionary(false);
            }

            _injected = true;
            Log.LogInfo("Injected Vietnamese ('vi') into I2 Localization (" + injectedCount + " translated terms).");

            EnsureVietnameseFonts();

            if (!_didAutoSwitch && _autoSelectVi != null && _autoSelectVi.Value)
            {
                _didAutoSwitch = true;
                SwitchToVietnamese();
            }
        }

        public static void SwitchToVietnamese()
        {
            try
            {
                if (Runtime.Settings != null && Runtime.Settings.ActiveSettings != null)
                {
                    Runtime.Settings.ActiveSettings.LanguageCode = LangCode;
                    Runtime.Settings.ApplySettings();
                }
                else
                {
                    LocalizationManager.SetLanguageAndCode(LangName, LangCode, true, false);
                }
                EnsureVietnameseFonts();
                Log.LogInfo("Switched active game language to Vietnamese (vi).");
            }
            catch (Exception ex)
            {
                Log.LogWarning("SwitchToVietnamese failed: " + ex.Message);
            }
        }

        private static TMP_FontAsset CreateDynamicFont(string ttfPath, string assetName)
        {
            var mi = typeof(TMP_FontAsset).GetMethod(
                "CreateFontAsset",
                new Type[]
                {
                    typeof(string), typeof(int), typeof(int), typeof(int),
                    typeof(UnityEngine.TextCore.LowLevel.GlyphRenderMode),
                    typeof(int), typeof(int),
                    typeof(TMPro.AtlasPopulationMode), typeof(bool)
                });
            if (mi != null)
            {
                var fa = mi.Invoke(null, new object[]
                {
                    ttfPath, 0, 64, 8,
                    UnityEngine.TextCore.LowLevel.GlyphRenderMode.SDFAA,
                    1024, 1024,
                    TMPro.AtlasPopulationMode.Dynamic, true
                }) as TMP_FontAsset;
                if (fa != null)
                {
                    fa.name = assetName;
                    UnityEngine.Object.DontDestroyOnLoad(fa);
                    return fa;
                }
            }
            var fallback = TMP_FontAsset.CreateFontAsset(new Font(ttfPath));
            if (fallback != null)
            {
                fallback.name = assetName;
                UnityEngine.Object.DontDestroyOnLoad(fallback);
            }
            return fallback;
        }

        public static void EnsureVietnameseFonts()
        {
            try
            {
                if (_viRegularFont == null)
                {
                    string regPath = Path.Combine(_pluginDir, "NotoSans-Regular.ttf");
                    if (!File.Exists(regPath)) regPath = @"C:\Windows\Fonts\segoeui.ttf";
                    if (File.Exists(regPath))
                        _viRegularFont = CreateDynamicFont(regPath, "DC_VI_Regular_SDF");
                }
                if (_viBoldFont == null)
                {
                    string boldPath = Path.Combine(_pluginDir, "NotoSans-Bold.ttf");
                    if (!File.Exists(boldPath)) boldPath = @"C:\Windows\Fonts\segoeuib.ttf";
                    if (File.Exists(boldPath))
                        _viBoldFont = CreateDynamicFont(boldPath, "DC_VI_Bold_SDF");
                    else
                        _viBoldFont = _viRegularFont;
                }

                if (_viRegularFont == null) return;

                if (Runtime.Configuration != null)
                {
                    AttachFallback(Runtime.Configuration.RegularFontOrder != null ? Runtime.Configuration.RegularFontOrder.MainFont : null, _viRegularFont);
                    AttachFallback(Runtime.Configuration.BoldFontOrder != null ? Runtime.Configuration.BoldFontOrder.MainFont : null, _viBoldFont);
                    _fontsApplied = true;
                }

                if (TMP_Settings.fallbackFontAssets != null && !TMP_Settings.fallbackFontAssets.Contains(_viRegularFont))
                {
                    TMP_Settings.fallbackFontAssets.Insert(0, _viRegularFont);
                }
            }
            catch (Exception ex)
            {
                Log.LogWarning("EnsureVietnameseFonts error: " + ex.Message);
            }
        }

        private static void AttachFallback(TMP_FontAsset main, TMP_FontAsset fallback)
        {
            if (main == null || fallback == null) return;
            var list = main.fallbackFontAssetTable;
            if (list == null)
            {
                list = new List<TMP_FontAsset>();
                main.fallbackFontAssetTable = list;
            }
            if (!list.Contains(fallback))
            {
                list.Insert(0, fallback);
            }
        }
    }

    // Ensure Vietnamese fallback font survives every PlatformSettings.ApplySettings() call
    [HarmonyPatch(typeof(PlatformSettings), "ApplySettings")]
    public static class Patch_PlatformSettings_ApplySettings
    {
        public static void Postfix()
        {
            VietnamesePlugin.EnsureVietnameseFonts();
        }
    }

    // Display "Tiếng Việt" cleanly in Options -> Language chooser while keeping I2 internal name "Vietnamese"
    [HarmonyPatch(typeof(UI.OptionsMenu.LanguageSetting), "ToString")]
    public static class Patch_LanguageSetting_ToString
    {
        public static void Postfix(ref string __result)
        {
            if (__result == "Vietnamese")
            {
                __result = "Tiếng Việt";
            }
        }
    }
}
