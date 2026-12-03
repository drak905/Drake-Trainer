using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Text;
using BepInEx;
using BepInEx.Configuration;
using BepInEx.Logging;
using HarmonyLib;
using I2.Loc;
using TMPro;
using UnityEngine;

// Neon Abyss Vietnamese language pack (BepInEx 5 plugin). No game file is edited.
// It adds the language "Vietnamese" (code "vi") to the I2 Localization source at run time and fills it from
// vi.txt (term<TAB>text, \n \t \\ escaped) that sits next to this dll. Terms without a Vietnamese text use English.
namespace NaVi
{
    [BepInPlugin("com.drake.neonabyss.vietnamese", "Neon Abyss Vietnamese", "1.0.0")]
    public class NeonAbyssVietnamese : BaseUnityPlugin
    {
        public const string LangName = "Vietnamese";
        public const string LangCode = "vi";
        public const string MenuLabel = "TI\u1ebeNG VI\u1ec6T";

        public static ManualLogSource Log;
        public static string Dir;
        public static ConfigEntry<bool> DumpTerms;
        public static ConfigEntry<string> FontSmall, FontBig, FontSmallNoPixel;
        static bool done;

        void Awake()
        {
            Log = Logger;
            Dir = Path.GetDirectoryName(Info.Location);
            DumpTerms = Config.Bind("Dev", "DumpTerms", false, "Write every I2 term of every language to terms_dump.csv next to the dll (once per start).");
            FontSmall = Config.Bind("Font", "SmallFont", "Fonts & Materials/LiberationSans SDF", "TMP font asset used for the small (12 px) text in Vietnamese.");
            FontBig = Config.Bind("Font", "BigFont", "Fonts & Materials/LiberationSans SDF", "TMP font asset used for the big text in Vietnamese.");
            FontSmallNoPixel = Config.Bind("Font", "SmallFontNoPixel", "Fonts & Materials/LiberationSans SDF", "TMP font asset used for the non-pixel small text in Vietnamese.");
            try
            {
                var h = new Harmony("com.drake.neonabyss.vietnamese");
                h.PatchAll(typeof(NeonAbyssVietnamese).Assembly);
                Log.LogInfo("patches applied");
            }
            catch (Exception e) { Log.LogError("patch failed: " + e); }
#if DEV
            gameObject.AddComponent<DevControl>();
#endif
            gameObject.AddComponent<Runner>();
            gameObject.AddComponent<FontFix>();
        }

        // ---- language registration -------------------------------------------------------------------------------
        public static LanguageSourceData FindSource()
        {
            if (LocalizationManager.Sources == null) return null;
            foreach (var s in LocalizationManager.Sources)
                if (s != null && s.mLanguages != null && s.mLanguages.Count > 0 && s.mTerms != null && s.mTerms.Count > 100) return s;
            return null;
        }

        public static int EnsureLanguage()
        {
            var src = FindSource();
            if (src == null) return -1;
            int idx = src.GetLanguageIndex(LangName, false, false);
            if (idx >= 0) return idx;
            if (done) return -1;
            done = true;
            try
            {
                src.AddLanguage(LangName, LangCode);
                idx = src.GetLanguageIndex(LangName, false, false);
                int en = src.GetLanguageIndexFromCode("en-US", false, false);
                if (en < 0) en = src.GetLanguageIndex("English", false, false);
                Fill(src, idx, en);
                Log.LogInfo("language " + LangName + " added at index " + idx + " (english index " + en + ")");
            }
            catch (Exception e) { Log.LogError("EnsureLanguage failed: " + e); idx = -1; }
            return idx;
        }

        static string Unesc(string s)
        {
            if (s.IndexOf('\\') < 0) return s;
            var sb = new StringBuilder(s.Length);
            for (int i = 0; i < s.Length; i++)
            {
                char c = s[i];
                if (c == '\\' && i + 1 < s.Length)
                {
                    char n = s[++i];
                    if (n == 'n') sb.Append('\n');
                    else if (n == 't') sb.Append('\t');
                    else if (n == 'r') sb.Append('\r');
                    else sb.Append(n);
                }
                else sb.Append(c);
            }
            return sb.ToString();
        }

        public static int FilledFromFile, FilledFromEnglish;

        static void Fill(LanguageSourceData src, int vi, int en)
        {
            var map = new Dictionary<string, string>();
            string f = Path.Combine(Dir, "vi.txt");
            if (File.Exists(f))
            {
                foreach (string line in File.ReadAllLines(f, new UTF8Encoding(false)))
                {
                    if (line.Length == 0 || line[0] == '#') continue;
                    int t = line.IndexOf('\t');
                    if (t <= 0) continue;
                    map[line.Substring(0, t)] = Unesc(line.Substring(t + 1));
                }
            }
            else Log.LogWarning("vi.txt not found next to the plugin: " + f);
            foreach (TermData td in src.mTerms)
            {
                if (td == null || td.Languages == null || vi >= td.Languages.Length) continue;
                string v;
                if (map.TryGetValue(td.Term, out v) && !string.IsNullOrEmpty(v)) { td.Languages[vi] = v; FilledFromFile++; }
                else
                {
                    string e = (en >= 0 && en < td.Languages.Length) ? td.Languages[en] : null;
                    td.Languages[vi] = e;
                    if (!string.IsNullOrEmpty(e)) FilledFromEnglish++;
                }
                if (td.Flags != null && vi < td.Flags.Length) td.Flags[vi] = 0;
                if (td.Term == "UI/smallFont" && !string.IsNullOrEmpty(FontSmall.Value)) td.Languages[vi] = FontSmall.Value;
                else if (td.Term == "UI/BigFont" && !string.IsNullOrEmpty(FontBig.Value)) td.Languages[vi] = FontBig.Value;
                else if (td.Term == "UI/smallFont_nopixel" && !string.IsNullOrEmpty(FontSmallNoPixel.Value)) td.Languages[vi] = FontSmallNoPixel.Value;
            }
            Log.LogInfo("filled " + FilledFromFile + " terms from vi.txt, " + FilledFromEnglish + " from English");
        }

        public static void Dump()
        {
            var src = FindSource();
            if (src == null) return;
            var sb = new StringBuilder();
            sb.Append("term,type,description");
            foreach (var l in src.mLanguages) sb.Append(",").Append(Csv(l.Name + "|" + l.Code));
            sb.Append("\n");
            foreach (TermData td in src.mTerms)
            {
                sb.Append(Csv(td.Term)).Append(",").Append(td.TermType).Append(",").Append(Csv(td.Description));
                for (int i = 0; i < src.mLanguages.Count; i++)
                    sb.Append(",").Append(Csv(td.Languages != null && i < td.Languages.Length ? td.Languages[i] : ""));
                sb.Append("\n");
            }
            string p = Path.Combine(Dir, "terms_dump.csv");
            File.WriteAllText(p, sb.ToString(), new UTF8Encoding(true));
            Log.LogInfo("dumped " + src.mTerms.Count + " terms x " + src.mLanguages.Count + " languages to " + p);
        }

        static string Csv(string s)
        {
            if (s == null) return "";
            if (s.IndexOfAny(new[] { ',', '"', '\n', '\r' }) < 0) return s;
            return "\"" + s.Replace("\"", "\"\"") + "\"";
        }
    }

    // The game's own "LiberationSans SDF" holds only ~250 glyphs and its tiny dynamic fallback fails to add many Vietnamese
    // letters (shown as boxes). This puts one bigger run-time TMP font, built from the game's LiberationSans font file
    // (SIL OFL), in front of the fallback list of every LiberationSans SDF asset. Vietnamese uses that asset as its only font.
    public class FontFix : MonoBehaviour
    {
        const string Letters = "\u00c0\u00c1\u00c2\u00c3\u00c8\u00c9\u00ca\u00cc\u00cd\u00d2\u00d3\u00d4\u00d5\u00d9\u00da\u00dd\u0102\u0110\u0128\u0168\u01a0\u01af\u00e0\u00e1\u00e2\u00e3\u00e8\u00e9\u00ea\u00ec\u00ed\u00f2\u00f3\u00f4\u00f5\u00f9\u00fa\u00fd\u0103\u0111\u0129\u0169\u01a1\u01b0";
        float next;
        TMP_FontAsset vi;
        bool failed;

        void Update()
        {
            if (failed || Time.unscaledTime < next) return;
            next = Time.unscaledTime + 2f;
            try
            {
                if (vi == null)
                {
                    Font f = null;
                    foreach (var o in Resources.FindObjectsOfTypeAll(typeof(Font))) if (o.name == "LiberationSans") { f = (Font)o; break; }
                    if (f == null) return;
                    vi = TMP_FontAsset.CreateFontAsset(f);
                    if (vi == null) { failed = true; NeonAbyssVietnamese.Log.LogWarning("font: CreateFontAsset returned null"); return; }
                    vi.name = "NaVi Vietnamese";
                    var sb = new StringBuilder(Letters);
                    for (int c = 0x1ea0; c <= 0x1ef9; c++) sb.Append((char)c);
                    try { string miss; vi.TryAddCharacters(sb.ToString(), out miss); if (!string.IsNullOrEmpty(miss)) NeonAbyssVietnamese.Log.LogWarning("font: not added: " + miss); }
                    catch (Exception e) { NeonAbyssVietnamese.Log.LogWarning("font: pre-add failed (will add on demand): " + e.Message); }
                    NeonAbyssVietnamese.Log.LogInfo("font: built NaVi Vietnamese from LiberationSans");
                }
                foreach (var o in Resources.FindObjectsOfTypeAll(typeof(TMP_FontAsset)))
                {
                    var a = (TMP_FontAsset)o;
                    if (a == vi || !a.name.StartsWith("LiberationSans SDF") || a.name.EndsWith("Fallback")) continue;
                    // The asset's own material has an orange face colour that tints all Vietnamese text (white became orange). Make it white.
                    if (a.material != null && a.material.HasProperty("_FaceColor") && a.material.GetColor("_FaceColor") != Color.white) a.material.SetColor("_FaceColor", Color.white);
                    if (a.fallbackFontAssetTable == null) a.fallbackFontAssetTable = new List<TMP_FontAsset>();
                    if (!a.fallbackFontAssetTable.Contains(vi)) { a.fallbackFontAssetTable.Insert(0, vi); NeonAbyssVietnamese.Log.LogInfo("font: fallback set on " + a.name + " #" + a.GetInstanceID()); }
                }
            }
            catch (Exception e) { failed = true; NeonAbyssVietnamese.Log.LogError("FontFix failed: " + e); }
        }
    }

    // Polls until the I2 source is loaded, then registers the language (and dumps if asked).
    public class Runner : MonoBehaviour
    {
        float next;
        bool dumped;
        void Update()
        {
            if (Time.unscaledTime < next) return;
            next = Time.unscaledTime + 0.5f;
            if (NeonAbyssVietnamese.FindSource() == null) return;
            if (!dumped && NeonAbyssVietnamese.DumpTerms.Value) { dumped = true; NeonAbyssVietnamese.Dump(); }
            NeonAbyssVietnamese.EnsureLanguage();
            if (NeonAbyssVietnamese.FindSource().GetLanguageIndex(NeonAbyssVietnamese.LangName, false, false) >= 0 && !NeonAbyssVietnamese.DumpTerms.Value)
                enabled = false;
        }
    }
}
