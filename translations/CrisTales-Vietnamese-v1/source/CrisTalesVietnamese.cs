// Cris Tales Vietnamese Language Pack (BepInEx 5.4.23 + HarmonyX plugin)
// Runtime injection: zero modification to vanilla game executables or asset bundles.
// C# 5 compatible (/langversion:5)
using System;
using System.Collections;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Text;
using Articy.Unity;
using BepInEx;
using BepInEx.Configuration;
using Cristales.LangLocalization;
using HarmonyLib;
using MoreMountains.Tools;
using TMPro;
using UnityEngine;
using UnityEngine.TextCore.LowLevel;

namespace CrisTalesVietnamese
{
    [BepInPlugin(PluginGuid, PluginName, PluginVersion)]
    public class CrisTalesVietnamesePlugin : BaseUnityPlugin
    {
        public const string PluginGuid = "com.research.cristalesvietnamese";
        public const string PluginName = "Cris Tales Vietnamese Language Pack";
        public const string PluginVersion = "1.0.0";
        internal const string NativeName = "Ti\u1EBFng Vi\u1EC7t";

        internal static CrisTalesVietnamesePlugin Instance;
        internal static string PluginDir;
        internal static ConfigEntry<bool> CfgViEnabled;
        internal static bool ViEnabled = true;

        internal static readonly Dictionary<string, string> ByKey = new Dictionary<string, string>();
        internal static readonly Dictionary<string, string> BySubtitle = new Dictionary<string, string>();
        internal static readonly Dictionary<string, string> EnBackup = new Dictionary<string, string>();
        internal static readonly Dictionary<string, string> PatchStatus = new Dictionary<string, string>();

        internal static readonly FieldInfo ArticyStringsField = AccessTools.Field(typeof(ArticyLocalizationManager), "mLocalizedStrings");
        internal static readonly FieldInfo LocCategoriesField = AccessTools.Field(typeof(LocalizationManager), "_categoriesFonts");
        internal static readonly MethodInfo ArticyDirOnLangMethod = AccessTools.Method(typeof(ArticyUnitDirectory), "OnLanguageChange", new Type[] { typeof(string), typeof(string) });
        internal static readonly MethodInfo SubParseMethod = AccessTools.Method(typeof(SubtitlesController), "ParseSubtitlesFile", new Type[] { typeof(TextAsset) });

        private Harmony _harmony;
        private float _firstUpdateAt = -1f;
        private float _nextProtectAt = 0f;
        private bool _selfTestMode = false;
        private int _selfTestStage = 0;
        private float _selfTestReadyAt = 0f;
        private bool _overlayBootApplied = false;

        private static string _toastMsg = "";
        private static float _toastUntil = 0f;
        private static Texture2D _toastBgTex;
        private static GUIStyle _toastStyle;

        internal static void Log(string msg) { if (Instance != null) Instance.Logger.LogInfo(msg); }
        internal static void Warn(string msg) { if (Instance != null) Instance.Logger.LogWarning(msg); }

        private void Awake()
        {
            Instance = this;
            PluginDir = Path.GetDirectoryName(Info.Location);
            CfgViEnabled = Config.Bind("General", "VietnameseEnabled", true, "Enable Vietnamese localization overlay (F10 toggles Tiếng Việt / English).");

            bool wantForce = Environment.GetEnvironmentVariable("CT_VI_FORCE") == "1"
                || File.Exists(Path.Combine(Paths.GameRootPath, "vi_force.flag"));
            ViEnabled = wantForce || CfgViEnabled.Value;

            try
            {
                LoadEmbeddedTranslations();
            }
            catch (Exception ex)
            {
                Logger.LogError("Failed to load embedded translations: " + ex);
                return;
            }

            _harmony = new Harmony(PluginGuid);
            Patches.Apply(_harmony);

            _selfTestMode = Environment.GetEnvironmentVariable("VI_SELFTEST") == "1"
                || Environment.GetEnvironmentVariable("TRAINER_SELFTEST") == "1"
                || File.Exists(Path.Combine(Paths.GameRootPath, "vi_selftest.flag"));

            if (_selfTestMode) ViEnabled = true;

            Logger.LogInfo(PluginName + " v" + PluginVersion + " loaded (" + ByKey.Count + " keys, " + BySubtitle.Count + " subtitles, active=" + ViEnabled + ").");
        }

        private void OnDestroy()
        {
            if (_harmony != null) _harmony.UnpatchSelf();
        }

        private static void LoadEmbeddedTranslations()
        {
            Assembly asm = typeof(CrisTalesVietnamesePlugin).Assembly;
            string res = null;
            string[] names = asm.GetManifestResourceNames();
            for (int i = 0; i < names.Length; i++)
            {
                if (names[i].EndsWith("vi.tsv")) { res = names[i]; break; }
            }
            if (res == null) throw new FileNotFoundException("Embedded vi.tsv resource not found.");

            using (StreamReader rd = new StreamReader(asm.GetManifestResourceStream(res), new UTF8Encoding(false)))
            {
                string line;
                while ((line = rd.ReadLine()) != null)
                {
                    if (line.Length < 4) continue;
                    if (line[0] == 'K' && line[1] == '\t')
                    {
                        int t2 = line.IndexOf('\t', 2);
                        if (t2 < 0) continue;
                        string key = line.Substring(2, t2 - 2);
                        string val = Unescape(line.Substring(t2 + 1));
                        ByKey[key] = val;
                    }
                    else if (line[0] == 'S' && line[1] == '\t')
                    {
                        int t2 = line.IndexOf('\t', 2);
                        if (t2 < 0) continue;
                        string nameLower = line.Substring(2, t2 - 2);
                        string val = Unescape(line.Substring(t2 + 1));
                        BySubtitle[nameLower] = val;
                    }
                }
            }
        }

        private static string Unescape(string s)
        {
            if (s.IndexOf('\\') < 0) return s;
            StringBuilder sb = new StringBuilder(s.Length);
            for (int i = 0; i < s.Length; i++)
            {
                char c = s[i];
                if (c == '\\' && i + 1 < s.Length)
                {
                    char n = s[++i];
                    sb.Append(n == 'n' ? '\n' : n == 'r' ? '\r' : n == 't' ? '\t' : n);
                }
                else sb.Append(c);
            }
            return sb.ToString();
        }

        internal static void ApplyOverlayToArticy(ArticyLocalizationManager mgr)
        {
            if (mgr == null || ArticyStringsField == null) return;
            Dictionary<string, string> dict = ArticyStringsField.GetValue(mgr) as Dictionary<string, string>;
            if (dict == null || dict.Count == 0) return;

            foreach (KeyValuePair<string, string> kv in dict)
            {
                if (!EnBackup.ContainsKey(kv.Key))
                {
                    EnBackup[kv.Key] = kv.Value;
                }
            }

            if (ViEnabled)
            {
                int applied = 0;
                foreach (KeyValuePair<string, string> kv in ByKey)
                {
                    if (dict.ContainsKey(kv.Key) || !kv.Key.StartsWith("$", StringComparison.Ordinal))
                    {
                        dict[kv.Key] = kv.Value;
                        applied++;
                    }
                }
                Log("Applied Vietnamese overlay to Articy mLocalizedStrings (" + applied + " entries).");
            }
            else
            {
                foreach (KeyValuePair<string, string> kv in EnBackup)
                {
                    dict[kv.Key] = kv.Value;
                }
                Log("Restored English strings in Articy mLocalizedStrings.");
            }
        }

        internal static void ToggleLanguage()
        {
            ViEnabled = !ViEnabled;
            if (CfgViEnabled != null) CfgViEnabled.Value = ViEnabled;

            try
            {
                if (ArticyDatabase.IsDatabaseAvailable())
                {
                    ApplyOverlayToArticy(ArticyDatabase.Localization);
                    if (ArticyUnitDirectory.WasInstanced() && ArticyDirOnLangMethod != null)
                    {
                        ArticyDirOnLangMethod.Invoke(ArticyUnitDirectory.instance, new object[] { "", "" });
                    }
                }
                if (PersistentSingleton<LocalizationManager>.Instance != null)
                {
                    LocalizationManager lm = PersistentSingleton<LocalizationManager>.Instance;
                    lm.ChangeLanguage("en");
                    if (ViEnabled)
                    {
                        ApplyViFontsToLocalizationManager(lm);
                    }
                    else
                    {
                        MethodInfo fill = AccessTools.Method(typeof(LocalizationManager), "FillFonts", new Type[] { typeof(string) });
                        if (fill != null) fill.Invoke(lm, new object[] { "en" });
                        ViFonts.ApplyFallbacks(false);
                    }
                }
                MMEventManager.TriggerEvent(MMEventPool<LocalizationManager.ChangeLanguageEvent>.Instance.GetEvent());
            }
            catch (Exception ex)
            {
                Warn("ToggleLanguage error: " + ex.Message);
            }

            _toastMsg = ViEnabled ? ("Ng\u00F4n ng\u1EEF: " + NativeName + " [F10]") : "Language: English [F10]";
            _toastUntil = Time.unscaledTime + 3.5f;
            Log(_toastMsg);
        }

        internal static void ApplyViFontsToLocalizationManager(LocalizationManager lm)
        {
            if (!ViEnabled || lm == null || LocCategoriesField == null) return;
            if (!ViFonts.EnsureBuilt()) return;
            LocalizationManager.FontsCategory cats = LocCategoriesField.GetValue(lm) as LocalizationManager.FontsCategory;
            if (cats == null) return;

            TMP_FontAsset reg = ViFonts.Styles[0].Fallback;
            TMP_FontAsset bold = ViFonts.Styles[1].Fallback ?? reg;
            TMP_FontAsset semi = ViFonts.Styles[2].Fallback ?? reg;

            if (reg != null)
            {
                cats.default_Font = reg;
                cats.dialogsText_Font = reg;
                cats.generalRegular_Font = reg;
            }
            if (bold != null)
            {
                cats.dialogsNpc_Font = bold;
                cats.generalBold_Font = bold;
            }
            if (semi != null)
            {
                cats.cinematics_Font = semi;
            }
            ViFonts.ApplyFallbacks(true);
        }

        private void Update()
        {
            if (_firstUpdateAt < 0f)
            {
                _firstUpdateAt = Time.realtimeSinceStartup;
                Logger.LogInfo("Vietnamese Update() active.");
            }

            if (Input.GetKeyDown(KeyCode.F10))
            {
                ToggleLanguage();
            }

            if (!_overlayBootApplied && ArticyDatabase.IsDatabaseAvailable() && ArticyDatabase.Localization != null)
            {
                Dictionary<string, string> dict = ArticyStringsField != null ? ArticyStringsField.GetValue(ArticyDatabase.Localization) as Dictionary<string, string> : null;
                if (dict != null && dict.Count > 0)
                {
                    _overlayBootApplied = true;
                    ApplyOverlayToArticy(ArticyDatabase.Localization);
                    if (ArticyUnitDirectory.WasInstanced() && ArticyDirOnLangMethod != null)
                    {
                        ArticyDirOnLangMethod.Invoke(ArticyUnitDirectory.instance, new object[] { "", "" });
                    }
                    if (PersistentSingleton<LocalizationManager>.Instance != null)
                    {
                        ApplyViFontsToLocalizationManager(PersistentSingleton<LocalizationManager>.Instance);
                    }
                    MMEventManager.TriggerEvent(MMEventPool<LocalizationManager.ChangeLanguageEvent>.Instance.GetEvent());
                }
            }

            if (Time.realtimeSinceStartup >= _nextProtectAt)
            {
                _nextProtectAt = Time.realtimeSinceStartup + 2.0f;
                ViFonts.ProtectAll();
                if (ViFonts.EnsureBuilt())
                {
                    ViFonts.ApplyFallbacks(ViEnabled);
                    if (ViEnabled && PersistentSingleton<LocalizationManager>.Instance != null)
                    {
                        ApplyViFontsToLocalizationManager(PersistentSingleton<LocalizationManager>.Instance);
                    }
                }
            }

            if (_selfTestMode)
            {
                if (_selfTestStage == 0 && _firstUpdateAt >= 0f)
                {
                    bool ready = UnityEngine.Object.FindObjectOfType<MainMenu>() != null
                        || GlobalStaticValues.isMainMenuLoaded
                        || (Time.realtimeSinceStartup - _firstUpdateAt >= 30.0f);
                    if (ready)
                    {
                        _selfTestStage = 1;
                        _selfTestReadyAt = Time.realtimeSinceStartup + 3.0f;
                    }
                }
                else if (_selfTestStage == 1 && Time.realtimeSinceStartup >= _selfTestReadyAt)
                {
                    _selfTestStage = 2;
                    RunSelfTest();
                }
            }
        }

        private void OnGUI()
        {
            if (Time.unscaledTime > _toastUntil || string.IsNullOrEmpty(_toastMsg)) return;
            if (_toastBgTex == null)
            {
                _toastBgTex = new Texture2D(1, 1, TextureFormat.RGBA32, false);
                _toastBgTex.SetPixel(0, 0, new Color(0.06f, 0.10f, 0.16f, 0.92f));
                _toastBgTex.Apply();
                _toastBgTex.hideFlags = HideFlags.HideAndDontSave;
            }
            if (_toastStyle == null)
            {
                _toastStyle = new GUIStyle(GUI.skin.box);
                _toastStyle.fontSize = 15;
                _toastStyle.fontStyle = FontStyle.Bold;
                _toastStyle.normal.background = _toastBgTex;
                _toastStyle.normal.textColor = new Color(0.98f, 0.85f, 0.35f, 1f);
                _toastStyle.padding = new RectOffset(14, 14, 8, 8);
            }
            GUIContent c = new GUIContent(_toastMsg);
            Vector2 sz = _toastStyle.CalcSize(c);
            GUI.Box(new Rect((Screen.width - sz.x) * 0.5f, 20f, sz.x + 10f, sz.y + 4f), c, _toastStyle);
        }

        private void RunSelfTest()
        {
            bool dbAvail = ArticyDatabase.IsDatabaseAvailable();
            if (dbAvail && ArticyDatabase.Localization != null)
            {
                ApplyOverlayToArticy(ArticyDatabase.Localization);
                if (ArticyUnitDirectory.WasInstanced() && ArticyDirOnLangMethod != null)
                {
                    ArticyDirOnLangMethod.Invoke(ArticyUnitDirectory.instance, new object[] { "", "" });
                }
            }

            bool fontsOk = ViFonts.EnsureBuilt() && ViFonts.TotalMissingGlyphs == 0 && ViFonts.HasAnyFallbackAttached();
            bool patchesOk = PatchStatus.Count > 0;
            foreach (KeyValuePair<string, string> kv in PatchStatus)
            {
                if (kv.Value != "ok") patchesOk = false;
            }

            string sampleDialogue = "";
            string sampleUi = "";
            try
            {
                if (dbAvail && ArticyDatabase.Localization != null)
                {
                    string tmp;
                    if (ArticyDatabase.Localization.TryLocalize("Ntt_051C35D3.LocalizationDictionary.Value_11", out tmp))
                    {
                        sampleDialogue = tmp;
                    }
                }
                if (L10nDictionary.WasInstanced() && L10nDictionary.Instance.HasString("Yes"))
                {
                    sampleUi = L10nDictionary.Instance.GetString("Yes");
                }
                else if (ByKey.ContainsKey("DFr_E197D88E.Text"))
                {
                    sampleUi = ByKey["DFr_E197D88E.Text"];
                }
            }
            catch { }

            bool dataOk = ByKey.Count >= 12000 && BySubtitle.Count == 5;
            bool overlayOk = !dbAvail || !string.IsNullOrEmpty(sampleDialogue);
            bool pass = dataOk && fontsOk && patchesOk && overlayOk;

            StringBuilder sb = new StringBuilder();
            sb.AppendLine("{");
            sb.AppendLine("  \"overall_status\": \"" + (pass ? "PASS" : "FAIL") + "\",");
            sb.AppendLine("  \"keys_loaded\": " + ByKey.Count + ",");
            sb.AppendLine("  \"subtitles_loaded\": " + BySubtitle.Count + ",");
            sb.AppendLine("  \"database_available\": " + (dbAvail ? "true" : "false") + ",");
            sb.AppendLine("  \"fonts_ok\": " + (fontsOk ? "true" : "false") + ",");
            sb.AppendLine("  \"missing_glyph_count\": " + ViFonts.TotalMissingGlyphs + ",");
            sb.AppendLine("  \"patches_ok\": " + (patchesOk ? "true" : "false") + ",");
            sb.AppendLine("  \"sample_articy\": \"" + EscapeJson(sampleDialogue) + "\",");
            sb.AppendLine("  \"sample_ui\": \"" + EscapeJson(sampleUi) + "\"");
            sb.AppendLine("}");

            string outPath = Path.Combine(Paths.GameRootPath, "vi_selftest_report.json");
            File.WriteAllText(outPath, sb.ToString(), new UTF8Encoding(false));
            Logger.LogInfo("VI SelfTest wrote " + outPath + " => " + (pass ? "PASS" : "FAIL"));

            try
            {
                ScreenCapture.CaptureScreenshot(Path.Combine(Paths.GameRootPath, "vi_selftest_screenshot.png"));
            }
            catch (Exception ex)
            {
                Warn("VI screenshot failed: " + ex.Message);
            }
        }

        private static string EscapeJson(string s)
        {
            if (string.IsNullOrEmpty(s)) return "";
            return s.Replace("\\", "\\\\").Replace("\"", "\\\"").Replace("\r", "").Replace("\n", " ");
        }
    }

    // ------------------------------------------------------------------ Fonts
    internal static class ViFonts
    {
        internal sealed class Style
        {
            public string Key;
            public string Ttf;
            public string AssetName;
            public TMP_FontAsset Fallback;
        }

        internal static readonly Style[] Styles = new Style[]
        {
            new Style { Key = "Regular",    Ttf = "NotoSans-Regular.ttf",    AssetName = "CtVi_Regular" },
            new Style { Key = "Bold",       Ttf = "NotoSans-Bold.ttf",       AssetName = "CtVi_Bold" },
            new Style { Key = "SemiBold",   Ttf = "NotoSans-SemiBold.ttf",   AssetName = "CtVi_SemiBold" },
            new Style { Key = "BoldItalic", Ttf = "NotoSans-BoldItalic.ttf", AssetName = "CtVi_BoldItalic" },
        };

        private const string Letters =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 .,;:!?\"'()-+*/%&@#$=_[]{}<>~`^|\\n" +
            "\u0103\u00E2\u0111\u00EA\u00F4\u01A1\u01B0\u0102\u00C2\u0110\u00CA\u00D4\u01A0\u01AF" +
            "\u00E0\u00E1\u1EA3\u00E3\u1EA1\u1EB1\u1EAF\u1EB3\u1EB5\u1EB7\u1EA7\u1EA5\u1EA9\u1EAB\u1EAD" +
            "\u00E8\u00E9\u1EBB\u1EBD\u1EB9\u1EC1\u1EBF\u1EC3\u1EC5\u1EC7\u00EC\u00ED\u1EC9\u0129\u1ECB" +
            "\u00F2\u00F3\u1ECF\u00F5\u1ECD\u1ED3\u1ED1\u1ED5\u1ED7\u1ED9\u1EDD\u1EDB\u1EDF\u1EE1\u1EE3" +
            "\u00F9\u00FA\u1EE7\u0169\u1EE5\u1EEB\u1EE9\u1EED\u1EEF\u1EF1\u1EF3\u00FD\u1EF7\u1EF9\u1EF5" +
            "\u00C0\u00C1\u1EA2\u00C3\u1EA0\u1EB0\u1EAE\u1EB2\u1EB4\u1EB6\u1EA6\u1EA4\u1EA8\u1EAA\u1EAC" +
            "\u00C8\u00C9\u1EBA\u1EBC\u1EB8\u1EC0\u1EBE\u1EC2\u1EC4\u1EC6\u00CC\u00CD\u1EC8\u0128\u1ECA" +
            "\u00D2\u00D3\u1ECE\u00D5\u1ECC\u1ED2\u1ED0\u1ED4\u1ED6\u1ED8\u1EDC\u1EDA\u1EDE\u1EE0\u1EE2" +
            "\u00D9\u00DA\u1EE6\u0168\u1EE4\u1EEA\u1EE8\u1EEC\u1EEE\u1EF0\u1EF2\u00DD\u1EF6\u1EF8\u1EF4";

        internal static int TotalMissingGlyphs = 0;
        private static readonly FieldInfo TmpGlobalFallbacksField = typeof(TMP_Settings).GetField("m_fallbackFontAssets", BindingFlags.Instance | BindingFlags.NonPublic);

        internal static bool EnsureBuilt()
        {
            TMP_FontAsset[] all = Resources.FindObjectsOfTypeAll<TMP_FontAsset>();
            TMP_FontAsset baseReg = FindBase(all, "Oswald-Light SDF - Romance", "LiberationSans SDF");
            TMP_FontAsset baseBold = FindBase(all, "Oswald-Bold SDF - Romance", "LiberationSans-Bold SDF");

            bool ok = true;
            TotalMissingGlyphs = 0;
            for (int i = 0; i < Styles.Length; i++)
            {
                Style st = Styles[i];
                if (st.Fallback != null) continue;
                TMP_FontAsset refFont = (st.Key == "Bold" || st.Key == "BoldItalic") ? baseBold : baseReg;
                try
                {
                    st.Fallback = BuildFont(Path.Combine(CrisTalesVietnamesePlugin.PluginDir, st.Ttf), st.AssetName, refFont);
                }
                catch (Exception ex)
                {
                    CrisTalesVietnamesePlugin.Warn("BuildFont " + st.AssetName + ": " + ex.Message);
                }
                if (st.Fallback == null) ok = false;
            }
            return ok;
        }

        private static TMP_FontAsset FindBase(TMP_FontAsset[] all, string primary, string secondary)
        {
            if (all == null || all.Length == 0) return null;
            for (int i = 0; i < all.Length; i++) if (all[i] != null && all[i].name == primary) return all[i];
            for (int i = 0; i < all.Length; i++) if (all[i] != null && all[i].name == secondary) return all[i];
            for (int i = 0; i < all.Length; i++) if (all[i] != null && !IsOwnFont(all[i]) && all[i].material != null) return all[i];
            return null;
        }

        private static TMP_FontAsset BuildFont(string ttfPath, string assetName, TMP_FontAsset baseFa)
        {
            if (!File.Exists(ttfPath)) throw new FileNotFoundException(ttfPath);
            int pt = 90, pad = 9, aw = 2048, ah = 2048;
            Font font = new Font(ttfPath);
            font.hideFlags = HideFlags.HideAndDontSave;
            TMP_FontAsset fa = TMP_FontAsset.CreateFontAsset(font, pt, pad, GlyphRenderMode.SDFAA, aw, ah, AtlasPopulationMode.Dynamic, true);
            if (fa == null) throw new Exception("CreateFontAsset returned null");
            fa.name = assetName;
            fa.hideFlags = HideFlags.HideAndDontSave;

            Material baseMat = (baseFa != null && baseFa.material != null) ? baseFa.material : null;
            if (baseMat != null)
            {
                Material m = new Material(baseMat);
                m.name = assetName + " Material";
                m.hideFlags = HideFlags.HideAndDontSave;
                Texture atlas = fa.atlasTexture;
                m.SetTexture(ShaderUtilities.ID_MainTex, atlas);
                m.SetFloat(ShaderUtilities.ID_TextureWidth, atlas.width);
                m.SetFloat(ShaderUtilities.ID_TextureHeight, atlas.height);
                m.SetFloat(ShaderUtilities.ID_GradientScale, pad + 1);
                fa.material = m;
            }
            else if (fa.material != null)
            {
                fa.material.hideFlags = HideFlags.HideAndDontSave;
            }

            string missing;
            fa.TryAddCharacters(Letters, out missing);
            if (!string.IsNullOrEmpty(missing))
            {
                TotalMissingGlyphs += missing.Length;
                CrisTalesVietnamesePlugin.Warn(assetName + " missing glyphs: " + missing);
            }
            Protect(fa);
            CrisTalesVietnamesePlugin.Log("Built TMP font " + assetName + " glyphs=" + fa.characterTable.Count);
            return fa;
        }

        internal static void Protect(TMP_FontAsset fa)
        {
            if (fa == null) return;
            fa.hideFlags = HideFlags.HideAndDontSave;
            if (fa.material != null) fa.material.hideFlags = HideFlags.HideAndDontSave;
            if (fa.sourceFontFile != null) fa.sourceFontFile.hideFlags = HideFlags.HideAndDontSave;
            Texture2D[] tex = fa.atlasTextures;
            if (tex != null)
            {
                for (int i = 0; i < tex.Length; i++) if (tex[i] != null) tex[i].hideFlags = HideFlags.HideAndDontSave;
            }
        }

        internal static void ProtectAll()
        {
            for (int i = 0; i < Styles.Length; i++) Protect(Styles[i].Fallback);
        }

        internal static bool IsOwnFont(TMP_FontAsset f)
        {
            if (f == null) return false;
            for (int i = 0; i < Styles.Length; i++) if (Styles[i].Fallback == f) return true;
            return false;
        }

        private static TMP_FontAsset PickFallbackFor(TMP_FontAsset target)
        {
            string nm = (target != null && target.name != null) ? target.name : "";
            if (nm.IndexOf("Bold", StringComparison.OrdinalIgnoreCase) >= 0 || nm.IndexOf("Black", StringComparison.OrdinalIgnoreCase) >= 0)
            {
                return Styles[1].Fallback ?? Styles[0].Fallback;
            }
            return Styles[0].Fallback;
        }

        internal static void ApplyFallbacks(bool viPriority)
        {
            if (!EnsureBuilt()) return;
            TMP_FontAsset[] all = Resources.FindObjectsOfTypeAll<TMP_FontAsset>();
            if (all != null)
            {
                for (int i = 0; i < all.Length; i++)
                {
                    TMP_FontAsset f = all[i];
                    if (f == null || IsOwnFont(f) || f.fallbackFontAssetTable == null) continue;
                    TMP_FontAsset pick = PickFallbackFor(f);
                    if (pick == null) continue;
                    for (int s = 0; s < Styles.Length; s++)
                    {
                        if (Styles[s].Fallback != null) f.fallbackFontAssetTable.Remove(Styles[s].Fallback);
                    }
                    if (viPriority) f.fallbackFontAssetTable.Insert(0, pick);
                    else f.fallbackFontAssetTable.Add(pick);
                }
            }

            try
            {
                TMP_Settings inst = TMP_Settings.instance;
                if (inst != null && TmpGlobalFallbacksField != null)
                {
                    List<TMP_FontAsset> glist = TmpGlobalFallbacksField.GetValue(inst) as List<TMP_FontAsset>;
                    if (glist == null)
                    {
                        glist = new List<TMP_FontAsset>();
                        TmpGlobalFallbacksField.SetValue(inst, glist);
                    }
                    for (int s = 0; s < Styles.Length; s++) if (Styles[s].Fallback != null) glist.Remove(Styles[s].Fallback);
                    if (Styles[0].Fallback != null)
                    {
                        if (viPriority) glist.Insert(0, Styles[0].Fallback);
                        else glist.Add(Styles[0].Fallback);
                    }
                }
            }
            catch { }
        }

        internal static bool HasAnyFallbackAttached()
        {
            TMP_FontAsset[] all = Resources.FindObjectsOfTypeAll<TMP_FontAsset>();
            if (all == null) return false;
            for (int i = 0; i < all.Length; i++)
            {
                TMP_FontAsset f = all[i];
                if (f != null && !IsOwnFont(f) && f.fallbackFontAssetTable != null)
                {
                    for (int s = 0; s < Styles.Length; s++)
                    {
                        if (Styles[s].Fallback != null && f.fallbackFontAssetTable.Contains(Styles[s].Fallback)) return true;
                    }
                }
            }
            return false;
        }
    }

    // ------------------------------------------------------------------ Harmony Patches
    internal static class Patches
    {
        private static void Try(Harmony h, string id, MethodBase target, string pre, string post)
        {
            try
            {
                if (target == null)
                {
                    CrisTalesVietnamesePlugin.PatchStatus[id] = "target_not_found";
                    CrisTalesVietnamesePlugin.Warn("Missing patch target: " + id);
                    return;
                }
                HarmonyMethod preM = string.IsNullOrEmpty(pre) ? null : new HarmonyMethod(typeof(Patches).GetMethod(pre, BindingFlags.Static | BindingFlags.NonPublic));
                HarmonyMethod postM = string.IsNullOrEmpty(post) ? null : new HarmonyMethod(typeof(Patches).GetMethod(post, BindingFlags.Static | BindingFlags.NonPublic));
                h.Patch(target, preM, postM);
                CrisTalesVietnamesePlugin.PatchStatus[id] = "ok";
            }
            catch (Exception ex)
            {
                CrisTalesVietnamesePlugin.PatchStatus[id] = "error: " + ex.Message;
                CrisTalesVietnamesePlugin.Warn("Patch error [" + id + "]: " + ex.Message);
            }
        }

        internal static void Apply(Harmony h)
        {
            Try(h, "LocMgr.ChangeLanguage", AccessTools.Method(typeof(LocalizationManager), "ChangeLanguage", new Type[] { typeof(string) }), "LocMgr_ChangeLanguage_Pre", null);
            Try(h, "LocMgr.CleanFonts", AccessTools.Method(typeof(LocalizationManager), "CleanFonts", new Type[0]), "LocMgr_CleanFonts_Pre", null);
            Try(h, "LocMgr.FillFonts", AccessTools.Method(typeof(LocalizationManager), "FillFonts", new Type[] { typeof(string) }), null, "LocMgr_FillFonts_Post");
            Try(h, "LocMgr.GetCurrentFont", AccessTools.Method(typeof(LocalizationManager), "GetCurrentFontByCategory", new Type[] { typeof(LocalizationManager.FontCategory) }), null, "LocMgr_GetCurrentFont_Post");
            Try(h, "Articy.SwitchLanguage", AccessTools.Method(typeof(ArticyLocalizationManager), "SwitchLanguage", new Type[] { typeof(string), typeof(bool) }), null, "Articy_SwitchOrLoad_Post");
            Try(h, "Articy.PackageLoaded", AccessTools.Method(typeof(ArticyLocalizationManager), "PackageLoaded", new Type[] { typeof(string) }), null, "Articy_SwitchOrLoad_Post");
            Try(h, "Articy.LocalizeInternal", AccessTools.Method(typeof(ArticyLocalizationManager), "LocalizeInternal", new Type[] { typeof(string), typeof(bool), typeof(bool).MakeByRefType(), typeof(object[]) }), null, "Articy_LocalizeInternal_Post");
            Try(h, "Subtitles.Start", AccessTools.Method(typeof(SubtitlesController), "StartSubtitles", new Type[] { typeof(string) }), "Subtitles_Start_Pre", null);

            foreach (KeyValuePair<string, string> kv in CrisTalesVietnamesePlugin.PatchStatus)
            {
                CrisTalesVietnamesePlugin.Log("Patch " + kv.Key + " => " + kv.Value);
            }
        }

        private static void LocMgr_ChangeLanguage_Pre(ref string newLang)
        {
            if (CrisTalesVietnamesePlugin.ViEnabled)
            {
                newLang = "en";
            }
        }

        private static void LocMgr_CleanFonts_Pre(LocalizationManager __instance)
        {
            if (__instance == null || CrisTalesVietnamesePlugin.LocCategoriesField == null) return;
            LocalizationManager.FontsCategory cats = CrisTalesVietnamesePlugin.LocCategoriesField.GetValue(__instance) as LocalizationManager.FontsCategory;
            if (cats == null) return;
            if (ViFonts.IsOwnFont(cats.default_Font)) cats.default_Font = null;
            if (ViFonts.IsOwnFont(cats.dialogsText_Font)) cats.dialogsText_Font = null;
            if (ViFonts.IsOwnFont(cats.dialogsNpc_Font)) cats.dialogsNpc_Font = null;
            if (ViFonts.IsOwnFont(cats.generalRegular_Font)) cats.generalRegular_Font = null;
            if (ViFonts.IsOwnFont(cats.generalBold_Font)) cats.generalBold_Font = null;
            if (ViFonts.IsOwnFont(cats.cinematics_Font)) cats.cinematics_Font = null;
        }

        private static void LocMgr_FillFonts_Post(LocalizationManager __instance)
        {
            if (CrisTalesVietnamesePlugin.ViEnabled)
            {
                CrisTalesVietnamesePlugin.ApplyViFontsToLocalizationManager(__instance);
            }
            else
            {
                ViFonts.ApplyFallbacks(false);
            }
        }

        private static void LocMgr_GetCurrentFont_Post(LocalizationManager.FontCategory tempCategory, ref TMP_FontAsset __result)
        {
            if (!CrisTalesVietnamesePlugin.ViEnabled) return;
            if (!ViFonts.EnsureBuilt()) return;
            if (tempCategory == LocalizationManager.FontCategory.DIALOGS_NPC || tempCategory == LocalizationManager.FontCategory.GENERAL_BOLD)
            {
                if (ViFonts.Styles[1].Fallback != null) __result = ViFonts.Styles[1].Fallback;
            }
            else if (tempCategory == LocalizationManager.FontCategory.CINEMATIC)
            {
                if (ViFonts.Styles[2].Fallback != null) __result = ViFonts.Styles[2].Fallback;
            }
            else
            {
                if (ViFonts.Styles[0].Fallback != null) __result = ViFonts.Styles[0].Fallback;
            }
        }

        private static void Articy_SwitchOrLoad_Post(ArticyLocalizationManager __instance)
        {
            CrisTalesVietnamesePlugin.ApplyOverlayToArticy(__instance);
        }

        private static void Articy_LocalizeInternal_Post(string aKey, ref bool aOutSucceeded, object[] aParams, ref string __result)
        {
            if (!CrisTalesVietnamesePlugin.ViEnabled || string.IsNullOrEmpty(aKey)) return;
            string vi;
            if (CrisTalesVietnamesePlugin.ByKey.TryGetValue(aKey, out vi))
            {
                aOutSucceeded = true;
                if (aParams != null && aParams.Length > 0)
                {
                    try { __result = string.Format(vi, aParams); return; }
                    catch { }
                }
                __result = vi;
            }
        }

        private static bool Subtitles_Start_Pre(SubtitlesController __instance, string cinematicName)
        {
            if (!CrisTalesVietnamesePlugin.ViEnabled || string.IsNullOrEmpty(cinematicName) || CrisTalesVietnamesePlugin.SubParseMethod == null)
            {
                return true;
            }
            string srt;
            if (!CrisTalesVietnamesePlugin.BySubtitle.TryGetValue(cinematicName.Trim().ToLowerInvariant(), out srt))
            {
                return true;
            }
            try
            {
                FieldInfo cinField = AccessTools.Field(typeof(SubtitlesController), "_cinematicName");
                if (cinField != null) cinField.SetValue(__instance, cinematicName);
                TextAsset ta = new TextAsset(srt);
                CrisTalesVietnamesePlugin.SubParseMethod.Invoke(__instance, new object[] { ta });
                UnityEngine.Object.Destroy(ta);
                MethodInfo wake = AccessTools.Method(typeof(SubtitlesController), "WakeUp");
                if (wake != null) wake.Invoke(__instance, null);
                return false;
            }
            catch (Exception ex)
            {
                CrisTalesVietnamesePlugin.Warn("Subtitles_Start_Pre fallback: " + ex.Message);
                return true;
            }
        }
    }
}
