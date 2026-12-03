// Knightica Vietnamese Language Pack (BepInEx 5.4.23 + HarmonyX plugin)
// Runtime injection: zero modification to vanilla game executables or asset bundles.
// C# 5 compatible (/langversion:5)
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Text;
using BepInEx;
using BepInEx.Configuration;
using HarmonyLib;
using Kamgam.SettingsGenerator;
using TMPro;
using UnityEngine;
using UnityEngine.AddressableAssets;
using UnityEngine.Localization;
using UnityEngine.Localization.Settings;
using UnityEngine.Localization.Tables;
using UnityEngine.ResourceManagement.AsyncOperations;
using UnityEngine.TextCore.LowLevel;

namespace KnighticaVietnamese
{
    [BepInPlugin(PluginGuid, PluginName, PluginVersion)]
    public class KnighticaVietnamesePlugin : BaseUnityPlugin
    {
        public const string PluginGuid = "com.research.knighticavietnamese";
        public const string PluginName = "Knightica Vietnamese Language Pack";
        public const string PluginVersion = "1.0.0";
        internal const string LangCode = "vi";
        internal const string NativeName = "Ti\u1EBFng Vi\u1EC7t";

        internal static KnighticaVietnamesePlugin Instance;
        internal static string PluginDir;
        internal static ConfigEntry<string> CfgSelectedLanguage;
        internal static Locale ViLocale;

        internal static readonly Dictionary<string, string> ByKey = new Dictionary<string, string>();
        internal static readonly Dictionary<ulong, string> ByHash = new Dictionary<ulong, string>();
        internal static readonly Dictionary<string, string> PatchStatus = new Dictionary<string, string>();
        internal static readonly string[] TableNames = new string[] { "Codex", "Commanders", "Items", "Troops", "UI", "Worlds" };

        private Harmony _harmony;
        private float _firstUpdateAt = -1f;
        private float _nextProtectAt;
        private bool _appliedSavedLang;
        private bool _selfTestMode;
        private int _selfTestStage;
        private float _selfTestCaptureAt;

        internal static void Log(string msg) { if (Instance != null) Instance.Logger.LogInfo(msg); }
        internal static void Warn(string msg) { if (Instance != null) Instance.Logger.LogWarning(msg); }

        private void Awake()
        {
            Instance = this;
            PluginDir = Path.GetDirectoryName(Info.Location);

            CfgSelectedLanguage = Config.Bind("General", "SelectedLanguage", "", "Saved language override ('vi' keeps Tiếng Việt across restarts).");

            try
            {
                LoadEmbeddedTranslations();
            }
            catch (Exception ex)
            {
                Logger.LogError("Failed to load embedded translations: " + ex);
                return;
            }

            CreateViLocale();
            _harmony = new Harmony(PluginGuid);
            Patches.Apply(_harmony);

            _selfTestMode = Environment.GetEnvironmentVariable("VI_SELFTEST") == "1"
                || Environment.GetEnvironmentVariable("TRAINER_SELFTEST") == "1"
                || File.Exists(Path.Combine(Paths.GameRootPath, "vi_selftest.flag"));

            Logger.LogInfo(PluginName + " v" + PluginVersion + " loaded (" + ByKey.Count + " keyed, " + ByHash.Count + " hashed).");
        }

        private void OnDestroy()
        {
            if (_harmony != null) _harmony.UnpatchSelf();
        }

        private static void CreateViLocale()
        {
            if (ViLocale != null) return;
            ViLocale = Locale.CreateLocale(new LocaleIdentifier(LangCode));
            ViLocale.LocaleName = NativeName;
            ViLocale.name = "Vietnamese (vi)";
            ViLocale.SortOrder = 10001;
            ViLocale.hideFlags = HideFlags.HideAndDontSave;
        }

        private static void LoadEmbeddedTranslations()
        {
            Assembly asm = typeof(KnighticaVietnamesePlugin).Assembly;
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
                        int t3 = line.IndexOf('\t', t2 + 1);
                        if (t3 < 0) continue;
                        string table = line.Substring(2, t2 - 2);
                        string id = line.Substring(t2 + 1, t3 - t2 - 1);
                        string val = Unescape(line.Substring(t3 + 1));
                        ByKey[table + ":" + id] = val;
                    }
                    else if (line[0] == 'H' && line[1] == '\t')
                    {
                        int t2 = line.IndexOf('\t', 2);
                        if (t2 != 18) continue;
                        ulong h = Convert.ToUInt64(line.Substring(2, 16), 16);
                        string val = Unescape(line.Substring(19));
                        ByHash[h] = val;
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

        internal static ulong Fnv(string s)
        {
            ulong h = 0xcbf29ce484222325UL;
            for (int i = 0; i < s.Length; i++)
            {
                h ^= (ulong)s[i];
                h *= 0x100000001b3UL;
            }
            return h;
        }

        internal static string Lookup(string table, long keyId, string englishText)
        {
            string val;
            if (!string.IsNullOrEmpty(table) && ByKey.TryGetValue(table + ":" + keyId.ToString(CultureInfo.InvariantCulture), out val))
            {
                return val;
            }
            if (!string.IsNullOrEmpty(englishText) && ByHash.TryGetValue(Fnv(englishText), out val))
            {
                return val;
            }
            return null;
        }

        internal static void EnsureProviderAttached()
        {
            try
            {
                if (!LocalizationSettings.HasSettings) return;
                ILocalesProvider avail = LocalizationSettings.AvailableLocales;
                if (avail != null)
                {
                    List<Locale> list = avail.Locales;
                    if (list != null && list.Count > 0 && !HasViLocale(list))
                    {
                        list.Add(ViLocale);
                    }
                }
                LocalizedStringDatabase db = LocalizationSettings.StringDatabase;
                if (db != null && !(db.TableProvider is ViTableProvider))
                {
                    db.TableProvider = new ViTableProvider(db.TableProvider);
                    Log("Attached ViTableProvider to LocalizationSettings.StringDatabase.");
                }
            }
            catch (Exception ex)
            {
                Warn("EnsureProviderAttached: " + ex.Message);
            }
        }

        internal static bool HasViLocale(List<Locale> list)
        {
            for (int i = 0; i < list.Count; i++)
            {
                if (list[i] != null && list[i].Identifier.Code == LangCode) return true;
            }
            return false;
        }

        internal static bool IsVietnameseActive()
        {
            try
            {
                if (!LocalizationSettings.HasSettings) return false;
                Locale sel = LocalizationSettings.SelectedLocale;
                return sel != null && sel.Identifier.Code == LangCode;
            }
            catch { return false; }
        }

        private void Update()
        {
            if (_firstUpdateAt < 0f)
            {
                _firstUpdateAt = Time.realtimeSinceStartup;
                Logger.LogInfo("Vietnamese Update() active.");
            }
            if (Time.realtimeSinceStartup >= _nextProtectAt)
            {
                _nextProtectAt = Time.realtimeSinceStartup + 2.0f;
                ViFonts.ProtectAll();
                EnsureProviderAttached();
                ViFonts.ApplyFallbacks(IsVietnameseActive(), null);
            }

            if (!_appliedSavedLang && Time.realtimeSinceStartup - _firstUpdateAt > 0.5f)
            {
                if (LocalizationSettings.HasSettings && LocalizationSettings.InitializationOperation.IsDone)
                {
                    _appliedSavedLang = true;
                    EnsureProviderAttached();
                    bool wantForce = Environment.GetEnvironmentVariable("KN_VI_FORCE") == "1"
                        || File.Exists(Path.Combine(Paths.GameRootPath, "vi_force.flag"));
                    if (wantForce || CfgSelectedLanguage.Value == LangCode)
                    {
                        LocalizationSettings.SelectedLocale = ViLocale;
                        Language.NotifyLanguageChanged(ViLocale);
                        ViFonts.ApplyFallbacks(true, null);
                        Logger.LogInfo("Auto-selected Vietnamese locale (" + (wantForce ? "forced" : "saved") + ").");
                    }
                }
            }

            if (_selfTestMode)
            {
                if (_selfTestStage == 0 && Time.realtimeSinceStartup - _firstUpdateAt >= 3.0f
                    && LocalizationSettings.HasSettings && LocalizationSettings.InitializationOperation.IsDone)
                {
                    EnsureProviderAttached();
                    ViFonts.EnsureBuilt();
                    LocalizationSettings.SelectedLocale = ViLocale;
                    Language.NotifyLanguageChanged(ViLocale);
                    ViFonts.ApplyFallbacks(true, null);
                    _selfTestStage = 1;
                    _selfTestCaptureAt = Time.realtimeSinceStartup + 2.0f;
                }
                else if (_selfTestStage == 1 && Time.realtimeSinceStartup >= _selfTestCaptureAt)
                {
                    // Wait for MainMenuController (after shader compilation splash) up to 25s
                    bool menuReady = UnityEngine.Object.FindObjectOfType<MainMenuController>() != null
                        || (Time.realtimeSinceStartup - _firstUpdateAt >= 26.0f);
                    if (menuReady)
                    {
                        LocalizationSettings.SelectedLocale = ViLocale;
                        Language.NotifyLanguageChanged(ViLocale);
                        ViFonts.ApplyFallbacks(true, null);
                        _selfTestStage = 2;
                        _selfTestCaptureAt = Time.realtimeSinceStartup + 4.5f;
                    }
                }
                else if (_selfTestStage == 2 && Time.realtimeSinceStartup >= _selfTestCaptureAt)
                {
                    _selfTestStage = 3;
                    RunSelfTest();
                }
            }
        }

        private void RunSelfTest()
        {
            bool localePresent = false;
            bool hasTiengVietLabel = false;
            try
            {
                localePresent = HasViLocale(LocalizationSettings.AvailableLocales.Locales);
                LanguageConnectionSO[] conns = Resources.FindObjectsOfTypeAll<LanguageConnectionSO>();
                for (int i = 0; i < conns.Length; i++)
                {
                    if (conns[i] == null) continue;
                    IConnectionWithOptions<string> c = conns[i].GetConnection();
                    if (c == null) continue;
                    c.RefreshOptionLabels();
                    List<string> labels = c.GetOptionLabels();
                    if (labels != null && labels.Contains(NativeName)) { hasTiengVietLabel = true; break; }
                }
            }
            catch { }

            int tablesOk = 0;
            string sampleUI = "";
            string sampleItem = "";
            for (int i = 0; i < TableNames.Length; i++)
            {
                string tn = TableNames[i];
                StringTable t = ViTableProvider.GetOrBuildTable(tn);
                if (t != null && t.Count > 0)
                {
                    tablesOk++;
                    if (tn == "UI")
                    {
                        foreach (StringTableEntry e in t.Values)
                        {
                            if (!string.IsNullOrEmpty(e.Value)) { sampleUI = e.Value; break; }
                        }
                    }
                    else if (tn == "Items")
                    {
                        foreach (StringTableEntry e in t.Values)
                        {
                            if (!string.IsNullOrEmpty(e.Value)) { sampleItem = e.Value; break; }
                        }
                    }
                }
            }

            bool fontsOk = ViFonts.EnsureBuilt() && ViFonts.TotalMissingGlyphs == 0 && ViFonts.HasAnyFallbackAttached();

            bool patchesOk = true;
            foreach (KeyValuePair<string, string> kv in PatchStatus)
            {
                if (kv.Value != "ok") patchesOk = false;
            }

            bool pass = localePresent && tablesOk == TableNames.Length && fontsOk && patchesOk;

            StringBuilder sb = new StringBuilder();
            sb.AppendLine("{");
            sb.AppendLine("  \"overall_status\": \"" + (pass ? "PASS" : "FAIL") + "\",");
            sb.AppendLine("  \"locale_registered\": " + (localePresent ? "true" : "false") + ",");
            sb.AppendLine("  \"dropdown_has_tieng_viet\": " + (hasTiengVietLabel ? "true" : "false") + ",");
            sb.AppendLine("  \"tables_loaded\": " + tablesOk + ",");
            sb.AppendLine("  \"tables_expected\": " + TableNames.Length + ",");
            sb.AppendLine("  \"fonts_ok\": " + (fontsOk ? "true" : "false") + ",");
            sb.AppendLine("  \"missing_glyph_count\": " + ViFonts.TotalMissingGlyphs + ",");
            sb.AppendLine("  \"patches_ok\": " + (patchesOk ? "true" : "false") + ",");
            sb.AppendLine("  \"sample_ui\": \"" + EscapeJson(sampleUI) + "\",");
            sb.AppendLine("  \"sample_item\": \"" + EscapeJson(sampleItem) + "\"");
            sb.AppendLine("}");

            string outPath = Path.Combine(Paths.GameRootPath, "vi_selftest_report.json");
            File.WriteAllText(outPath, sb.ToString(), new UTF8Encoding(false));
            Logger.LogInfo("VI SelfTest wrote " + outPath + " => " + (pass ? "PASS" : "FAIL"));

            try
            {
                ScreenCapture.CaptureScreenshot(Path.Combine(Paths.GameRootPath, "vi_selftest_title.png"));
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

    // ------------------------------------------------------------------ Table Provider
    internal sealed class ViTableProvider : ITableProvider
    {
        private readonly ITableProvider _prev;
        private static readonly Dictionary<string, StringTable> TableCache = new Dictionary<string, StringTable>();
        private static bool _inProvide = false;

        public ViTableProvider(ITableProvider prev)
        {
            _prev = prev;
        }

        public AsyncOperationHandle<TTable> ProvideTableAsync<TTable>(string tableCollectionName, Locale locale) where TTable : LocalizationTable
        {
            if (!_inProvide && locale != null && locale.Identifier.Code == KnighticaVietnamesePlugin.LangCode && typeof(TTable) == typeof(StringTable))
            {
                StringTable viTable = GetOrBuildTable(tableCollectionName);
                if (viTable != null)
                {
                    TTable typed = (TTable)(object)viTable;
                    return Addressables.ResourceManager.CreateCompletedOperation<TTable>(typed, null);
                }
            }
            if (_prev != null)
            {
                return _prev.ProvideTableAsync<TTable>(tableCollectionName, locale);
            }
            return default(AsyncOperationHandle<TTable>);
        }

        internal static StringTable GetOrBuildTable(string tableCollectionName)
        {
            if (string.IsNullOrEmpty(tableCollectionName)) return null;
            StringTable cached;
            if (TableCache.TryGetValue(tableCollectionName, out cached) && cached != null)
            {
                return cached;
            }

            _inProvide = true;
            try
            {
                Locale enLocale = LocalizationSettings.AvailableLocales.GetLocale("en");
                if (enLocale == null)
                {
                    List<Locale> all = LocalizationSettings.AvailableLocales.Locales;
                    if (all != null && all.Count > 0) enLocale = all[0];
                }
                if (enLocale == null) return null;

                StringTable enTable = LocalizationSettings.StringDatabase.GetTable(tableCollectionName, enLocale);
                if (enTable == null) return null;

                StringTable viTable = UnityEngine.Object.Instantiate<StringTable>(enTable);
                viTable.name = tableCollectionName + "_vi";
                viTable.hideFlags = HideFlags.HideAndDontSave;
                viTable.LocaleIdentifier = KnighticaVietnamesePlugin.ViLocale.Identifier;

                int translated = 0;
                foreach (StringTableEntry entry in viTable.Values)
                {
                    if (entry == null) continue;
                    string v = KnighticaVietnamesePlugin.Lookup(tableCollectionName, entry.KeyId, entry.Value);
                    if (v != null)
                    {
                        entry.Value = v;
                        entry.FormatCache = null;
                        translated++;
                    }
                }

                TableCache[tableCollectionName] = viTable;
                KnighticaVietnamesePlugin.Log("Built StringTable '" + tableCollectionName + "_vi': " + translated + "/" + viTable.Count + " translated.");
                return viTable;
            }
            catch (Exception ex)
            {
                KnighticaVietnamesePlugin.Warn("GetOrBuildTable(" + tableCollectionName + ") failed: " + ex);
                return null;
            }
            finally
            {
                _inProvide = false;
            }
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
            new Style { Key = "Regular",    Ttf = "NotoSans-Regular.ttf",    AssetName = "KnVi_Regular" },
            new Style { Key = "Bold",       Ttf = "NotoSans-Bold.ttf",       AssetName = "KnVi_Bold" },
            new Style { Key = "SemiBold",   Ttf = "NotoSans-SemiBold.ttf",   AssetName = "KnVi_SemiBold" },
            new Style { Key = "BoldItalic", Ttf = "NotoSans-BoldItalic.ttf", AssetName = "KnVi_BoldItalic" },
        };

        private const string Letters = "\u0103\u00E2\u0111\u00EA\u00F4\u01A1\u01B0\u0102\u00C2\u0110\u00CA\u00D4\u01A0\u01AF\u00E0\u00E1\u1EA3\u00E3\u1EA1\u1EB1\u1EAF\u1EB3\u1EB5\u1EB7\u1EA7\u1EA5\u1EA9\u1EAB\u1EAD\u00E8\u00E9\u1EBB\u1EBD\u1EB9\u1EC1\u1EBF\u1EC3\u1EC5\u1EC7\u00EC\u00ED\u1EC9\u0129\u1ECB\u00F2\u00F3\u1ECF\u00F5\u1ECD\u1ED3\u1ED1\u1ED5\u1ED7\u1ED9\u1EDD\u1EDB\u1EDF\u1EE1\u1EE3\u00F9\u00FA\u1EE7\u0169\u1EE5\u1EEB\u1EE9\u1EED\u1EEF\u1EF1\u1EF3\u00FD\u1EF7\u1EF9\u1EF5\u00C0\u00C1\u1EA2\u00C3\u1EA0\u1EB0\u1EAE\u1EB2\u1EB4\u1EB6\u1EA6\u1EA4\u1EA8\u1EAA\u1EAC\u00C8\u00C9\u1EBA\u1EBC\u1EB8\u1EC0\u1EBE\u1EC2\u1EC4\u1EC6\u00CC\u00CD\u1EC8\u0128\u1ECA\u00D2\u00D3\u1ECE\u00D5\u1ECC\u1ED2\u1ED0\u1ED4\u1ED6\u1ED8\u1EDC\u1EDA\u1EDE\u1EE0\u1EE2\u00D9\u00DA\u1EE6\u0168\u1EE4\u1EEA\u1EE8\u1EEC\u1EEE\u1EF0\u1EF2\u00DD\u1EF6\u1EF8\u1EF4";
        internal static int TotalMissingGlyphs = 0;

        private static readonly FieldInfo TmpGlobalFallbacksField = typeof(TMP_Settings).GetField("m_fallbackFontAssets", BindingFlags.Instance | BindingFlags.NonPublic);
        private static readonly FieldInfo HandlerUsedFontsField = typeof(FontFallbackHandler).GetField("m_UsedFonts", BindingFlags.Instance | BindingFlags.NonPublic);

        internal static bool EnsureBuilt()
        {
            TMP_FontAsset[] all = Resources.FindObjectsOfTypeAll<TMP_FontAsset>();
            TMP_FontAsset baseReg = FindBase(all, "Sen SDF", "Platypi SDF");
            TMP_FontAsset baseBold = FindBase(all, "SourceSansPro-Bold SDF", "Sen SDF");
            TMP_FontAsset baseSemi = FindBase(all, "SourceSansPro-Semibold SDF", "Sen SDF");
            TMP_FontAsset baseBoldIt = FindBase(all, "SourceSansPro-BoldIt SDF", "SourceSansPro-Bold SDF");

            bool ok = true;
            TotalMissingGlyphs = 0;
            for (int i = 0; i < Styles.Length; i++)
            {
                Style st = Styles[i];
                if (st.Fallback != null) continue;
                TMP_FontAsset refFont = (st.Key == "Bold") ? baseBold : (st.Key == "SemiBold") ? baseSemi : (st.Key == "BoldItalic") ? baseBoldIt : baseReg;
                try
                {
                    st.Fallback = BuildFont(Path.Combine(KnighticaVietnamesePlugin.PluginDir, st.Ttf), st.AssetName, refFont);
                }
                catch (Exception ex)
                {
                    KnighticaVietnamesePlugin.Warn("BuildFont " + st.AssetName + ": " + ex.Message);
                }
                if (st.Fallback == null) ok = false;
            }
            return ok;
        }

        private static TMP_FontAsset FindBase(TMP_FontAsset[] all, string primary, string secondary)
        {
            for (int i = 0; i < all.Length; i++) if (all[i] != null && all[i].name == primary) return all[i];
            for (int i = 0; i < all.Length; i++) if (all[i] != null && all[i].name == secondary) return all[i];
            return all.Length > 0 ? all[0] : null;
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
            if (baseFa != null && baseFa.material != null)
            {
                Material m = new Material(baseFa.material);
                m.name = assetName + " Material";
                m.hideFlags = HideFlags.HideAndDontSave;
                Texture atlas = fa.atlasTexture;
                m.SetTexture(ShaderUtilities.ID_MainTex, atlas);
                m.SetFloat(ShaderUtilities.ID_TextureWidth, atlas.width);
                m.SetFloat(ShaderUtilities.ID_TextureHeight, atlas.height);
                m.SetFloat(ShaderUtilities.ID_GradientScale, pad + 1);
                fa.material = m;
            }
            string missing;
            fa.TryAddCharacters(Letters, out missing);
            if (!string.IsNullOrEmpty(missing))
            {
                TotalMissingGlyphs += missing.Length;
                KnighticaVietnamesePlugin.Warn(assetName + " missing glyphs: " + missing);
            }
            Protect(fa);
            KnighticaVietnamesePlugin.Log("Built TMP font " + assetName + " glyphs=" + fa.characterTable.Count);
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

        private static TMP_FontAsset PickFallbackFor(TMP_FontAsset target)
        {
            string nm = target != null && target.name != null ? target.name : "";
            if (nm.IndexOf("BoldIt", StringComparison.OrdinalIgnoreCase) >= 0) return Styles[3].Fallback ?? Styles[0].Fallback;
            if (nm.IndexOf("Semibold", StringComparison.OrdinalIgnoreCase) >= 0 || nm.IndexOf("SemiBold", StringComparison.OrdinalIgnoreCase) >= 0) return Styles[2].Fallback ?? Styles[0].Fallback;
            if (nm.IndexOf("Bold", StringComparison.OrdinalIgnoreCase) >= 0 || nm.IndexOf("Sen", StringComparison.OrdinalIgnoreCase) >= 0) return Styles[1].Fallback ?? Styles[0].Fallback;
            return Styles[0].Fallback;
        }

        private static bool IsOwnFont(TMP_FontAsset f)
        {
            for (int i = 0; i < Styles.Length; i++) if (Styles[i].Fallback == f) return true;
            return false;
        }

        internal static void ApplyFallbacks(bool viPriority, FontFallbackHandler handler)
        {
            if (!EnsureBuilt()) return;
            List<TMP_FontAsset> targets = new List<TMP_FontAsset>();
            if (handler != null && HandlerUsedFontsField != null)
            {
                TMP_FontAsset[] used = HandlerUsedFontsField.GetValue(handler) as TMP_FontAsset[];
                if (used != null)
                {
                    for (int i = 0; i < used.Length; i++) if (used[i] != null) targets.Add(used[i]);
                }
            }
            TMP_FontAsset[] all = Resources.FindObjectsOfTypeAll<TMP_FontAsset>();
            for (int i = 0; i < all.Length; i++)
            {
                TMP_FontAsset f = all[i];
                if (f != null && !IsOwnFont(f) && !targets.Contains(f)) targets.Add(f);
            }

            for (int i = 0; i < targets.Count; i++)
            {
                TMP_FontAsset f = targets[i];
                if (f.fallbackFontAssetTable == null) continue;
                TMP_FontAsset pick = PickFallbackFor(f);
                if (pick == null) continue;
                for (int s = 0; s < Styles.Length; s++)
                {
                    if (Styles[s].Fallback != null) f.fallbackFontAssetTable.Remove(Styles[s].Fallback);
                }
                if (viPriority) f.fallbackFontAssetTable.Insert(0, pick);
                else f.fallbackFontAssetTable.Add(pick);
            }

            try
            {
                TMP_Settings inst = TMP_Settings.instance;
                if (inst != null && TmpGlobalFallbacksField != null)
                {
                    List<TMP_FontAsset> glist = TmpGlobalFallbacksField.GetValue(inst) as List<TMP_FontAsset>;
                    if (glist == null) { glist = new List<TMP_FontAsset>(); TmpGlobalFallbacksField.SetValue(inst, glist); }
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
                    KnighticaVietnamesePlugin.PatchStatus[id] = "target_not_found";
                    KnighticaVietnamesePlugin.Warn("Missing patch target: " + id);
                    return;
                }
                HarmonyMethod preM = string.IsNullOrEmpty(pre) ? null : new HarmonyMethod(typeof(Patches).GetMethod(pre, BindingFlags.Static | BindingFlags.NonPublic));
                HarmonyMethod postM = string.IsNullOrEmpty(post) ? null : new HarmonyMethod(typeof(Patches).GetMethod(post, BindingFlags.Static | BindingFlags.NonPublic));
                h.Patch(target, preM, postM);
                KnighticaVietnamesePlugin.PatchStatus[id] = "ok";
            }
            catch (Exception ex)
            {
                KnighticaVietnamesePlugin.PatchStatus[id] = "error: " + ex.Message;
                KnighticaVietnamesePlugin.Warn("Patch error [" + id + "]: " + ex.Message);
            }
        }

        internal static void Apply(Harmony h)
        {
            Try(h, "LocalesProvider.Locales", AccessTools.PropertyGetter(typeof(LocalesProvider), "Locales"), null, "Locales_Post");
            Try(h, "LocalizationSettings.GetInit", AccessTools.Method(typeof(LocalizationSettings), "GetInitializationOperation"), null, "EnsureProvider_Post");
            Try(h, "StringDatabase.GetAllTables", AccessTools.Method(typeof(LocalizedDatabase<StringTable, StringTableEntry>), "GetAllTables", new Type[] { typeof(Locale) }), "GetAllTables_Pre", null);
            Try(h, "StringDatabase.GetTableAsync", AccessTools.Method(typeof(LocalizedDatabase<StringTable, StringTableEntry>), "GetTableAsync", new Type[] { typeof(TableReference), typeof(Locale) }), "EnsureProvider_Pre", null);
            Try(h, "FontFallbackHandler.Refresh", AccessTools.Method(typeof(FontFallbackHandler), "Refresh"), null, "FontFallback_Post");
            Try(h, "FontFallbackHandler.OnEnable", AccessTools.Method(typeof(FontFallbackHandler), "OnEnable"), null, "FontFallback_Post");
            Try(h, "LanguageConnection.Ctor", AccessTools.Constructor(typeof(LanguageConnection), new Type[] { typeof(LocalizationSettings) }), null, "LangConn_Ctor_Post");
            Try(h, "LanguageConnection.Set", AccessTools.Method(typeof(LanguageConnection), "Set", new Type[] { typeof(int) }), null, "LangConn_Set_Post");

            foreach (KeyValuePair<string, string> kv in KnighticaVietnamesePlugin.PatchStatus)
            {
                KnighticaVietnamesePlugin.Log("Patch " + kv.Key + " => " + kv.Value);
            }
        }

        private static void Locales_Post(ref List<Locale> __result)
        {
            if (__result != null && __result.Count > 0 && KnighticaVietnamesePlugin.ViLocale != null && !KnighticaVietnamesePlugin.HasViLocale(__result))
            {
                __result.Add(KnighticaVietnamesePlugin.ViLocale);
            }
        }

        private static void EnsureProvider_Pre()
        {
            KnighticaVietnamesePlugin.EnsureProviderAttached();
        }

        private static void EnsureProvider_Post()
        {
            KnighticaVietnamesePlugin.EnsureProviderAttached();
        }

        private static bool GetAllTables_Pre(Locale locale, ref AsyncOperationHandle<IList<StringTable>> __result)
        {
            Locale target = locale != null ? locale : (LocalizationSettings.HasSettings ? LocalizationSettings.SelectedLocale : null);
            if (target == null || target.Identifier.Code != KnighticaVietnamesePlugin.LangCode) return true;

            KnighticaVietnamesePlugin.EnsureProviderAttached();
            List<StringTable> list = new List<StringTable>();
            for (int i = 0; i < KnighticaVietnamesePlugin.TableNames.Length; i++)
            {
                StringTable t = ViTableProvider.GetOrBuildTable(KnighticaVietnamesePlugin.TableNames[i]);
                if (t != null) list.Add(t);
            }
            __result = Addressables.ResourceManager.CreateCompletedOperation<IList<StringTable>>(list, null);
            return false;
        }

        private static void FontFallback_Post(FontFallbackHandler __instance)
        {
            ViFonts.ApplyFallbacks(KnighticaVietnamesePlugin.IsVietnameseActive(), __instance);
        }

        private static void LangConn_Ctor_Post(LanguageConnection __instance)
        {
            if (__instance != null) __instance.RefreshOptionLabels();
        }

        private static void LangConn_Set_Post()
        {
            if (KnighticaVietnamesePlugin.CfgSelectedLanguage != null)
            {
                KnighticaVietnamesePlugin.CfgSelectedLanguage.Value = KnighticaVietnamesePlugin.IsVietnameseActive() ? KnighticaVietnamesePlugin.LangCode : "";
            }
        }
    }
}
