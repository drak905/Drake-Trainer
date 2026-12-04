// NuhVietnamese - adds Vietnamese as the 12th language of Next Up Hero (BepInEx 5 + Harmony, Unity 2017.1 Mono, C# 5).
// No game file is edited. Texts are added to the game's own I2 Localization source at start-up.
using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Text;
using BepInEx;
using BepInEx.Logging;
using HarmonyLib;
using I2.Loc;
using UnityEngine;

namespace NuhVietnamese
{
    [BepInPlugin("nuh.vietnamese", "Next Up Hero Vietnamese", "1.0.0")]
    public class VietnamesePlugin : BaseUnityPlugin
    {
        internal const string LangName = "Vietnamese";
        internal static ManualLogSource Log;
        internal static string Dir;               // BepInEx\plugins\NuhVietnamese\  (data folder next to the dll)
        internal static Dictionary<string, string> Terms = new Dictionary<string, string>();
        internal static bool Dev;                 // NUHVI_DEV=1 : extra logging for the author, never needed by players
        internal static VietnamesePlugin Instance;
        float _scan;

        void Awake()
        {
            Log = Logger;
            Instance = this;
            Dev = Environment.GetEnvironmentVariable("NUHVI_DEV") == "1";
            string dll = Info.Location;
            Dir = Path.Combine(Path.GetDirectoryName(dll), "NuhVietnamese");
            LoadTerms();
            Harmony h = new Harmony("nuh.vietnamese");
            try { Patches.Apply(h); } catch (Exception e) { Log.LogError("patching failed: " + e); }
            ViFonts.Init();
            Log.LogInfo("NuhVietnamese 1.0.0 loaded, " + Terms.Count + " Vietnamese terms, data folder " + Dir);
        }

        static string Unescape(string s)
        {
            if (s.IndexOf('\\') < 0) return s;
            StringBuilder b = new StringBuilder(s.Length);
            for (int i = 0; i < s.Length; i++)
            {
                char c = s[i];
                if (c == '\\' && i + 1 < s.Length)
                {
                    char n = s[++i];
                    if (n == 'n') b.Append('\n');
                    else if (n == 't') b.Append('\t');
                    else if (n == '\\') b.Append('\\');
                    else { b.Append('\\'); b.Append(n); }
                }
                else b.Append(c);
            }
            return b.ToString();
        }

        static void LoadTerms()
        {
            string p = Path.Combine(Dir, "vi_terms.tsv");
            if (!File.Exists(p)) { Log.LogWarning("vi_terms.tsv not found at " + p); return; }
            foreach (string line in File.ReadAllLines(p, new UTF8Encoding(false)))
            {
                if (line.Length == 0) continue;
                int t = line.IndexOf('\t');
                if (t <= 0) continue;
                Terms[line.Substring(0, t)] = Unescape(line.Substring(t + 1));
            }
        }

        // names of "Vietnamese" shown in each existing language column (same order as the game's I2 languages)
        static readonly string[] NameInLang = new string[]
        {
            "VIETNAMESE", "VIETNAMIEN", "VIETNAMITA", "VIETNAMESISCH", "VIETNAMITA", "ВЬЕТНАМСКИЙ",
            "VİETNAMCA", "WIETNAMSKI", "VIETNAMITA", "越南语", "ベトナム語"
        };

        internal static void Inject(LanguageSource src)
        {
            try
            {
                if (src == null || src.mTerms == null || src.mTerms.Count < 500) return;
                if (src.GetLanguageIndex(LangName, false, false) >= 0) return;
                int before = src.mLanguages.Count;
                src.AddLanguage(LangName, "vi");
                int idx = src.mLanguages.Count - 1;
                int translated = 0, fallback = 0;
                for (int i = 0; i < src.mTerms.Count; i++)
                {
                    TermData td = src.mTerms[i];
                    string vi;
                    if (Terms.TryGetValue(td.Term, out vi) && !string.IsNullOrEmpty(vi)) translated++;
                    else { vi = td.Languages.Length > 0 ? td.Languages[0] : ""; fallback++; }
                    td.Languages[idx] = vi;
                }
                // the language-name term used by the title-screen language picker: "Language/" + SupportedLanguages.End
                TermData ln = new TermData();
                ln.Term = "Language/End";
                ln.Languages = new string[src.mLanguages.Count];
                ln.Languages_Touch = new string[src.mLanguages.Count];
                ln.Flags = new byte[src.mLanguages.Count];
                for (int i = 0; i < ln.Languages.Length; i++)
                {
                    ln.Languages[i] = i < NameInLang.Length ? NameInLang[i] : "TIẾNG VIỆT";
                    ln.Languages_Touch[i] = string.Empty;
                }
                ln.Languages[idx] = "TIẾNG VIỆT";
                src.mTerms.Add(ln);
                src.mDictionary["Language/End"] = ln;
                Log.LogInfo("I2: added language '" + LangName + "' (index " + idx + ", was " + before + " languages), terms translated " + translated + ", English fallback " + fallback);
            }
            catch (Exception e) { Log.LogError("Inject failed: " + e); }
        }

        internal static bool IsVi()
        {
            try { return LocalizationManager.CurrentLanguage == LangName; } catch { return false; }
        }

        void Update()
        {
            if (Dev) DevTools.Frame();
            // safety net: a source that was registered before our patch ran
            _scan -= Time.unscaledDeltaTime;
            if (_scan <= 0f)
            {
                _scan = 0.5f;
                try
                {
                    for (int i = 0; i < LocalizationManager.Sources.Count; i++) Inject(LocalizationManager.Sources[i]);
                }
                catch { }
                ViFonts.Tick();
                if (Dev) DevTools.Tick();
            }
        }
    }
}
