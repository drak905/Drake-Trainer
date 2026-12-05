// Moonlighter Vietnamese (BepInEx 5 + Harmony). No game file is edited.
// Adds "Vietnamese" (vi) as a 14th language of the game's I2 Localization source, in memory, at start-up.
// Texts come from MoonlighterVietnamese\vi.tsv (term TAB text). Any term missing there shows the English text.
// Built with csc.exe (C# 5): no ?. / nameof / string interpolation.
using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Text;
using BepInEx;
using BepInEx.Logging;
using HarmonyLib;
using I2.Loc;

namespace MoonlighterVietnamese
{
    [BepInPlugin("com.drake.moonlighter.vietnamese", "Moonlighter Vietnamese", "1.0.0")]
    public class Plugin : BaseUnityPlugin
    {
        internal static ManualLogSource Log;
        internal static string DataDir;
        internal const string LangName = "Vietnamese";
        internal const string LangCode = "vi";
        internal const string VietFont = "Fairfax";          // FONT_BIG / FONT_SMALL for vi (has all 134 Vietnamese letters)
        internal static Dictionary<string, string> Texts = new Dictionary<string, string>(StringComparer.Ordinal);
        internal static bool Injected;
        internal static bool Dev = Environment.GetEnvironmentVariable("MLVI_UNITYLOG") == "1";

        void Awake()
        {
            Log = Logger;
            string dll = Info.Location;
            DataDir = Path.Combine(Path.GetDirectoryName(dll), "MoonlighterVietnamese");
            if (Environment.GetEnvironmentVariable("MLVI_UNITYLOG") == "1")
            {
                string lf = Path.Combine(Paths.BepInExRootPath, "unity_log.txt");
                UnityEngine.Application.logMessageReceivedThreaded += delegate(string c, string st, UnityEngine.LogType ty)
                {
                    try { File.AppendAllText(lf, "[" + ty + "] " + c + (ty == UnityEngine.LogType.Log ? "" : "\n" + st) + "\n"); } catch { }
                };
            }
            LoadTexts();
            Harmony h = new Harmony("com.drake.moonlighter.vietnamese");
            try
            {
                MethodBase add = AccessTools.Method(typeof(LocalizationManager), "AddSource", new Type[] { typeof(LanguageSourceData) });
                h.Patch(add, null, new HarmonyMethod(typeof(Patches).GetMethod("AddSourcePostfix")));
                Log.LogInfo("patched LocalizationManager.AddSource");
            }
            catch (Exception e) { Log.LogError("patch AddSource failed: " + e); }
            try
            {
                MethodBase a = AccessTools.Method(typeof(FontSizeManager), "Awake");
                h.Patch(a, new HarmonyMethod(typeof(Patches).GetMethod("FontSizeManagerAwakePrefix")), null);
                MethodBase b = AccessTools.Method(typeof(FontSizeLocalize), "Awake");
                h.Patch(b, new HarmonyMethod(typeof(Patches).GetMethod("FontSizeLocalizeAwakePrefix")), null);
                Log.LogInfo("patched FontSizeManager/FontSizeLocalize.Awake");
            }
            catch (Exception e) { Log.LogError("patch FontSize failed: " + e); }
            // the source may already be registered when the plugin loads (it is not at start-up, but be safe)
            try
            {
                for (int i = 0; i < LocalizationManager.Sources.Count; i++) Inject(LocalizationManager.Sources[i]);
            }
            catch (Exception e) { Log.LogWarning("early inject: " + e.Message); }
        }

        float diagT;
        void Update()
        {
            if (Environment.GetEnvironmentVariable("MLVI_UNITYLOG") != "1") return;
            diagT += UnityEngine.Time.unscaledDeltaTime;
            bool k = UnityEngine.Input.anyKey;
            if (k || diagT > 3f)
            {
                diagT = 0;
                try
                {
                    string d = "";
                    try { d = " devices=" + InControl.InputManager.Devices.Count + " active=" + InControl.InputManager.ActiveDevice.Name + " enabled=" + InControl.InputManager.Enabled; } catch (Exception e) { d = " icErr=" + e.Message; }
                    try
                    {
                        if (!k)
                        {
                            const BindingFlags BF = BindingFlags.Instance | BindingFlags.Static | BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.FlattenHierarchy;
                            MainMenuPanel mp = (MainMenuPanel)UnityEngine.Object.FindObjectOfType(typeof(MainMenuPanel));
                            string ex = "";
                            if (mp != null)
                            {
                                FieldInfo fb = typeof(MainMenuPanel).GetField("blockInput", BF) ?? typeof(MainMenuPanel).BaseType.GetField("blockInput", BF);
                                ex += " blockInput=" + (fb != null ? fb.GetValue(mp) : "?");
                                FieldInfo fr = typeof(MainMenuPanel).GetField("receiveInput", BF) ?? typeof(MainMenuPanel).BaseType.GetField("receiveInput", BF);
                                ex += " receiveInput=" + (fr != null ? fr.GetValue(mp) : "?");
                                ex += " infoPopupActive=" + InfoPopUp.Active;
                            }
                            UnityEngine.EventSystems.EventSystem es = UnityEngine.EventSystems.EventSystem.current;
                            ex += " es=" + (es != null ? (es.currentSelectedGameObject != null ? es.currentSelectedGameObject.name : "none-selected") + " mod=" + (es.currentInputModule != null ? es.currentInputModule.GetType().Name : "nomodule") : "noES");
                            ex += " curInv=" + (GUIManager.Instance != null && GUIManager.Instance.currentInventory != null ? GUIManager.Instance.currentInventory.GetType().Name : "none");
                            File.AppendAllText(Path.Combine(Paths.BepInExRootPath, "unity_log.txt"), "[DIAG2]" + ex + "\n");
                        }
                    }
                    catch (Exception e2) { File.AppendAllText(Path.Combine(Paths.BepInExRootPath, "unity_log.txt"), "[DIAG2err] " + e2.Message + "\n"); }
                    try
                    {
                        if (k && GUIManager.Instance != null && GUIManager.Instance.input != null)
                        {
                            string a = " guiDPad=" + GUIManager.Instance.input.DPad.Value + " guiLStick=" + GUIManager.Instance.input.LeftStick.Value + " act1=" + GUIManager.Instance.input.Action1.IsPressed;
                            a += " downKey=" + UnityEngine.Input.GetKey(UnityEngine.KeyCode.DownArrow) + " retKey=" + UnityEngine.Input.GetKey(UnityEngine.KeyCode.Return);
                            a += " invDLs=" + InControl.InputManager.Devices.Count + " ctl=" + (InControl.InputManager.ActiveDevice != null ? InControl.InputManager.ActiveDevice.GetType().Name : "null");
                            if (InputActionsManager.Instance != null) a += " moveAct=" + InputActionsManager.Instance.actions.LeftStick.Value;
                            File.AppendAllText(Path.Combine(Paths.BepInExRootPath, "unity_log.txt"), "[DIAG3]" + a + "\n");
                        }
                    }
                    catch (Exception e3) { File.AppendAllText(Path.Combine(Paths.BepInExRootPath, "unity_log.txt"), "[DIAG3err] " + e3.Message + "\n"); }
                    File.AppendAllText(Path.Combine(Paths.BepInExRootPath, "unity_log.txt"), "[DIAG] t=" + UnityEngine.Time.realtimeSinceStartup.ToString("F1") + " anyKey=" + k + " focused=" + UnityEngine.Application.isFocused + " ts=" + UnityEngine.Time.timeScale + d + "\n");
                }
                catch { }
            }
        }

        static string Unescape(string s)
        {
            if (s.IndexOf('\\') < 0) return s;
            StringBuilder sb = new StringBuilder(s.Length);
            for (int i = 0; i < s.Length; i++)
            {
                char c = s[i];
                if (c == '\\' && i + 1 < s.Length)
                {
                    char n = s[i + 1];
                    if (n == 'n') { sb.Append('\n'); i++; continue; }
                    if (n == 't') { sb.Append('\t'); i++; continue; }
                    if (n == 'r') { sb.Append('\r'); i++; continue; }
                    if (n == '\\') { sb.Append('\\'); i++; continue; }
                }
                sb.Append(c);
            }
            return sb.ToString();
        }

        static void LoadTexts()
        {
            string f = Path.Combine(DataDir, "vi.tsv");
            if (!File.Exists(f)) { Log.LogWarning("vi.tsv not found: " + f); return; }
            string[] lines = File.ReadAllLines(f, new UTF8Encoding(false));
            for (int i = 0; i < lines.Length; i++)
            {
                string ln = lines[i];
                if (ln.Length == 0 || ln[0] == '#') continue;
                int tab = ln.IndexOf('\t');
                if (tab <= 0) continue;
                Texts[ln.Substring(0, tab)] = Unescape(ln.Substring(tab + 1));
            }
            Log.LogInfo("vi.tsv: " + Texts.Count + " texts");
        }

        internal static void Inject(LanguageSourceData src)
        {
            if (src == null || Injected) return;
            if (src.GetTermData("LANGUAGE") == null || src.mLanguages.Count < 3) return;   // only the game's I2Languages source
            for (int i = 0; i < src.mLanguages.Count; i++)
                if (src.mLanguages[i].Name == LangName) { Injected = true; return; }
            int en = -1;
            for (int i = 0; i < src.mLanguages.Count; i++)
                if (src.mLanguages[i].Code == "en-US") { en = i; break; }
            if (en < 0) { Log.LogWarning("English column not found, no Vietnamese added"); return; }
            int n = src.mLanguages.Count;
            int fromPack = 0, fromEnglish = 0;
            for (int i = 0; i < src.mTerms.Count; i++)
            {
                TermData t = src.mTerms[i];
                string[] ls = t.Languages;
                string[] nl = new string[Math.Max(ls.Length, n) + 1];
                Array.Copy(ls, nl, ls.Length);
                byte[] fl = t.Flags;
                byte[] nf = new byte[nl.Length];
                Array.Copy(fl, nf, Math.Min(fl.Length, nf.Length));
                string val = null;
                string term = t.Term;
                if (term == "FONT_BIG" || term == "FONT_SMALL" || term == "MOBILE/FONT_PRICES") val = VietFont;
                else if (!Texts.TryGetValue(term, out val)) val = null;
                if (val != null) { if (term != "FONT_BIG" && term != "FONT_SMALL" && term != "MOBILE/FONT_PRICES") fromPack++; }
                else { val = (en < ls.Length) ? ls[en] : ""; fromEnglish++; }
                nl[n] = val;
                t.Languages = nl;
                t.Flags = nf;
            }
            LanguageData ld = new LanguageData();
            ld.Name = LangName;
            ld.Code = LangCode;
            ld.Flags = 0;
            ld.SetCanBeUnLoaded(false);
            ld.SetLoaded(true);
            src.mLanguages.Add(ld);
            Injected = true;
            Log.LogInfo("added language " + LangName + " (" + LangCode + ") as column " + n + ": " + fromPack + " terms from the pack, " + fromEnglish + " fall back to English, " + src.mTerms.Count + " terms");
        }
    }

    public static class Patches
    {
        public static void AddSourcePostfix(LanguageSourceData Source)
        {
            try { Plugin.Inject(Source); }
            catch (Exception e) { Plugin.Log.LogError("inject failed: " + e); }
        }

        static int FindEnglish(FontSizeManager.FontSizeEntry[] e)
        {
            for (int i = 0; i < e.Length; i++)
                if (e[i].language != null && e[i].language.StartsWith("English")) return i;
            return e.Length > 0 ? 0 : -1;
        }

        public static void FontSizeManagerAwakePrefix(FontSizeManager __instance)
        {
            try
            {
                FontSizeManager.FontSizeEntry[] e = __instance.entries;
                if (e == null) return;
                if (Plugin.Dev) { string s = "FontSizeManager default=" + __instance.defaultFontSize + "/" + __instance.defaultFontLineSpacing + " entries:"; for (int i = 0; i < e.Length; i++) s += " [" + e[i].language + " " + e[i].fontSize + " " + e[i].lineSpacing + "]"; Plugin.Log.LogInfo(s); }
                for (int i = 0; i < e.Length; i++) if (e[i].language == Plugin.LangName) return;
                int en = FindEnglish(e);
                if (en < 0) return;
                FontSizeManager.FontSizeEntry v = e[en];
                v.language = Plugin.LangName;
                FontSizeManager.FontSizeEntry[] ne = new FontSizeManager.FontSizeEntry[e.Length + 1];
                Array.Copy(e, ne, e.Length);
                ne[e.Length] = v;
                __instance.entries = ne;
            }
            catch (Exception ex) { Plugin.Log.LogWarning("FontSizeManager: " + ex.Message); }
        }

        public static void FontSizeLocalizeAwakePrefix(FontSizeLocalize __instance)
        {
            try
            {
                FontSizeLocalize.FontSizeEntry[] e = __instance.entries;
                if (e == null || e.Length == 0) return;
                if (Plugin.Dev) { string s = "FontSizeLocalize " + __instance.gameObject.name + " base=" + __instance.fontSize + "/" + __instance.lineSpacing + " entries:"; for (int i = 0; i < e.Length; i++) s += " [" + e[i].language + " " + e[i].fontSize + " " + e[i].lineSpacing + "]"; Plugin.Log.LogInfo(s); }
                for (int i = 0; i < e.Length; i++) if (e[i].language == Plugin.LangName) return;
                int en = 0;
                for (int i = 0; i < e.Length; i++)
                    if (e[i].language != null && e[i].language.StartsWith("English")) { en = i; break; }
                FontSizeLocalize.FontSizeEntry v = e[en];
                v.language = Plugin.LangName;
                FontSizeLocalize.FontSizeEntry[] ne = new FontSizeLocalize.FontSizeEntry[e.Length + 1];
                Array.Copy(e, ne, e.Length);
                ne[e.Length] = v;
                __instance.entries = ne;
            }
            catch (Exception ex) { Plugin.Log.LogWarning("FontSizeLocalize: " + ex.Message); }
        }
    }
}

