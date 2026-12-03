// Enter the Gungeon - Vietnamese language pack (BepInEx 5 plugin, net35, C# 5).
// Reuses the unused RUBEL_TEST language slot. No game file is edited.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;
using BepInEx;
using BepInEx.Logging;
using HarmonyLib;
using UnityEngine;

namespace EtGVietnamese
{
    [BepInPlugin("com.drake.etg.vietnamese", "EtG Vietnamese", "1.0.0")]
    public class VietnamesePlugin : BaseUnityPlugin
    {
        internal static ManualLogSource Log;
        internal static string Dir;
        internal static bool ViActive;
        internal const StringTableManager.GungeonSupportedLanguages VI = StringTableManager.GungeonSupportedLanguages.RUBEL_TEST;
        const string Guid = "com.drake.etg.vietnamese";
        float t0;
        bool autoDone, dumpDone;

        void Awake()
        {
            Log = Logger;
            Dir = Path.GetDirectoryName(Info.Location);
            t0 = Time.realtimeSinceStartup;
            Log.LogInfo("EtG Vietnamese 1.0.0 loading from " + Dir);
            if (Environment.GetEnvironmentVariable("ETGVI_SKIPINTRO") == "1") Foyer.DoIntroSequence = false; // dev only: go straight to the main menu
            Harmony h = new Harmony(Guid);
            Patches.Apply(h);
        }

        // Dev-only helpers, driven by environment variables (never set for a normal player).
        void Update()
        {
            float t = Time.realtimeSinceStartup - t0;
            try
            {
                if (!dumpDone && t > 12f && Environment.GetEnvironmentVariable("ETGVI_DUMP") == "1")
                {
                    dumpDone = true;
                    Dev.DumpCounts();
                }
                if (!autoDone && t > 16f && Environment.GetEnvironmentVariable("ETGVI_AUTOLANG") == "1")
                {
                    autoDone = true;
                    Log.LogInfo("DEV: switching language to Vietnamese slot");
                    GameManager.Options.CurrentLanguage = VI;
                }
            }
            catch (Exception e) { Log.LogError("Update: " + e); autoDone = dumpDone = true; }
        }
    }

    static class Dev
    {
        public static void DumpCounts()
        {
            string[] names = { "CoreTable", "ItemTable", "EnemyTable", "IntroTable" };
            foreach (string n in names)
            {
                PropertyInfo p = typeof(StringTableManager).GetProperty(n);
                Dictionary<string, StringTableManager.StringCollection> d = (Dictionary<string, StringTableManager.StringCollection>)p.GetValue(null, null);
                int s = 0;
                foreach (KeyValuePair<string, StringTableManager.StringCollection> kv in d) s += kv.Value.Count();
                VietnamesePlugin.Log.LogInfo("DUMP " + n + ": keys=" + d.Count + " entries=" + s);
            }
            MethodInfo ms = typeof(StringTableManager).GetMethod("LoadSynergyTable", BindingFlags.NonPublic | BindingFlags.Static);
            Dictionary<string, StringTableManager.StringCollection> sd = (Dictionary<string, StringTableManager.StringCollection>)ms.Invoke(null, new object[] { "english_items" });
            int ss = 0;
            foreach (KeyValuePair<string, StringTableManager.StringCollection> kv in sd) ss += kv.Value.Count();
            VietnamesePlugin.Log.LogInfo("DUMP SynergyTable: keys=" + sd.Count + " entries=" + ss);
            TextAsset ui = StringTableManager.GetBackupUIDataFile();
            List<List<string>> rows = Csv.Parse(ui.text);
            VietnamesePlugin.Log.LogInfo("DUMP ui csv: header=" + string.Join(",", rows[0].ToArray()) + " rows=" + (rows.Count - 1));
            VietnamesePlugin.Log.LogInfo("DUMP language now=" + GameManager.Options.CurrentLanguage);
        }
    }

    static class Csv
    {
        // Same rules as dfLanguageManager.parseLine/parseDataFile.
        public static List<List<string>> Parse(string raw)
        {
            string data = raw.Replace("\r\n", "\n").Trim();
            List<List<string>> rows = new List<List<string>>();
            int index = 0;
            while (index < data.Length)
            {
                List<string> values = new List<string>();
                StringBuilder sb = new StringBuilder(256);
                bool q = false;
                for (; index < data.Length; index++)
                {
                    char c = data[index];
                    if (c == '"')
                    {
                        if (!q) q = true;
                        else if (index + 1 < data.Length && data[index + 1] == c) { index++; sb.Append(c); }
                        else q = false;
                        continue;
                    }
                    if (c == ',')
                    {
                        if (q) { sb.Append(c); continue; }
                        values.Add(sb.ToString()); sb.Length = 0; continue;
                    }
                    if (c == '\n')
                    {
                        if (q) { sb.Append(c); continue; }
                        index++;
                        break;
                    }
                    sb.Append(c);
                }
                if (sb.Length > 0) values.Add(sb.ToString());
                if (values.Count > 0) rows.Add(values);
            }
            return rows;
        }
    }

    static class Patches
    {
        static FieldInfo fCurFile = AccessTools.Field(typeof(StringTableManager), "m_currentFile");
        static FieldInfo fCurSub = AccessTools.Field(typeof(StringTableManager), "m_currentSubDirectory");
        static FieldInfo fStrings = AccessTools.Field(typeof(dfLanguageManager), "strings");
        static FieldInfo fBackup = AccessTools.Field(typeof(dfLanguageManager), "backupDataFile");
        static FieldInfo fLblLabelOptions = AccessTools.Field(typeof(BraveOptionsMenuItem), "labelOptions");
        static List<List<string>> uiRows;

        static void P(Harmony h, MethodBase orig, string pre, string post)
        {
            if (orig == null) { VietnamesePlugin.Log.LogError("patch target missing for " + (pre ?? post)); return; }
            try
            {
                HarmonyMethod a = pre == null ? null : new HarmonyMethod(typeof(Patches).GetMethod(pre, BindingFlags.Static | BindingFlags.NonPublic | BindingFlags.Public));
                HarmonyMethod b = post == null ? null : new HarmonyMethod(typeof(Patches).GetMethod(post, BindingFlags.Static | BindingFlags.NonPublic | BindingFlags.Public));
                h.Patch(orig, a, b);
                VietnamesePlugin.Log.LogInfo("patched " + orig.DeclaringType.Name + "." + orig.Name);
            }
            catch (Exception e) { VietnamesePlugin.Log.LogError("patch failed " + orig.Name + ": " + e); }
        }

        public static void Apply(Harmony h)
        {
            Type stm = typeof(StringTableManager);
            BindingFlags all = BindingFlags.Static | BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic;
            P(h, AccessTools.Method(stm, "SetNewLanguage"), "SetNewLanguage_Pre", "SetNewLanguage_Post");
            P(h, AccessTools.Method(stm, "LoadTables"), "LoadCore_Pre", null);
            P(h, AccessTools.Method(stm, "LoadItemsTable"), "LoadItems_Pre", null);
            P(h, AccessTools.Method(stm, "LoadEnemiesTable"), "LoadEnemies_Pre", null);
            P(h, AccessTools.Method(stm, "LoadSynergyTable"), "LoadSynergies_Pre", null);
            P(h, AccessTools.Method(stm, "LoadIntroTable"), "LoadIntro_Pre", null);
            P(h, AccessTools.Method(stm, "LoadUITable"), "LoadUi_Pre", null);
            P(h, AccessTools.Method(stm, "GetUIDataFile"), "GetUIDataFile_Pre", null);
            P(h, AccessTools.Method(typeof(dfLanguageManager), "parseDataFile"), "ParseDataFile_Pre", "ParseDataFile_Post");
            Type bo = typeof(BraveOptionsMenuItem);
            P(h, AccessTools.Method(bo, "IntToLanguage"), "IntToLanguage_Pre", null);
            P(h, AccessTools.Method(bo, "LanguageToInt"), "LanguageToInt_Pre", null);
            P(h, AccessTools.Method(bo, "DetermineAvailableOptions"), null, "DetermineOptions_Post");
            P(h, AccessTools.Method(bo, "UpdateSelectedLabelText"), null, "UpdateSelectedLabel_Post");
            if (Environment.GetEnvironmentVariable("ETGVI_NOCHK") == null) P(h, AccessTools.Method(typeof(dfLabel), "CheckFontsForLanguage"), null, "LabelCheck_Post");
            if (Environment.GetEnvironmentVariable("ETGVI_NOCHK") == null) P(h, AccessTools.Method(typeof(dfButton), "CheckFontsForLanguage"), null, "ButtonCheck_Post");
            P(h, AccessTools.PropertySetter(typeof(dfLabel), "Font"), "LabelSetFont_Pre", null);
            P(h, AccessTools.PropertySetter(typeof(dfButton), "Font"), "ButtonSetFont_Pre", null);
            P(h, AccessTools.PropertySetter(typeof(dfLabel), "Atlas"), "LabelSetAtlas_Pre", null);
            P(h, AccessTools.PropertySetter(typeof(dfInteractiveBase), "Atlas"), "ButtonSetAtlas_Pre", null);
            P(h, AccessTools.PropertyGetter(typeof(dfAtlas), "Item"), null, "AtlasItem_Post");
            P(h, AccessTools.Method(typeof(tk2dTextMesh), "CheckFontsForLanguage"), null, "Tk2dFont_Post");
        }

        // ---- language switch ----
        public static bool SetNewLanguage_Pre(StringTableManager.GungeonSupportedLanguages language, bool force)
        {
            if (language != VietnamesePlugin.VI) return true;
            if (!(force || StringTableManager.CurrentLanguage != language)) return false;
            VietnamesePlugin.ViActive = true;
            fCurFile.SetValue(null, "vietnamese");
            fCurSub.SetValue(null, "vietnamese_items");
            uiRows = null;
            StringTableManager.ReloadAllTables();
            dfLanguageManager.ChangeGungeonLanguage();
            JournalEntry.ReloadDataSemaphore++;
            VietnamesePlugin.Log.LogInfo("language -> Vietnamese (slot RUBEL_TEST)");
            return false;
        }

        public static void SetNewLanguage_Post(StringTableManager.GungeonSupportedLanguages language)
        {
            if (language != VietnamesePlugin.VI) VietnamesePlugin.ViActive = false;
        }

        // ---- text loaders (same format as the game's own loaders) ----
        static Dictionary<string, StringTableManager.StringCollection> ParseTxt(string file)
        {
            Dictionary<string, StringTableManager.StringCollection> dict = new Dictionary<string, StringTableManager.StringCollection>();
            string path = Path.Combine(VietnamesePlugin.Dir, file);
            if (!File.Exists(path)) { VietnamesePlugin.Log.LogWarning("missing text file " + file + " (English fallback)"); return dict; }
            string text = File.ReadAllText(path, new UTF8Encoding(false));
            StringReader sr = new StringReader(text);
            StringTableManager.StringCollection cur = null;
            string line;
            int keys = 0, entries = 0;
            while ((line = sr.ReadLine()) != null)
            {
                if (line.StartsWith("//")) continue;
                if (line.StartsWith("#"))
                {
                    cur = new StringTableManager.ComplexStringCollection();
                    if (!dict.ContainsKey(line)) { dict.Add(line, cur); keys++; }
                    continue;
                }
                if (cur == null) continue;
                string[] a = line.Split('|');
                if (a.Length == 1) cur.AddString(a[0], 1f);
                else cur.AddString(a[1], float.Parse(a[0], NumberStyles.Any, CultureInfo.InvariantCulture.NumberFormat));
                entries++;
            }
            VietnamesePlugin.Log.LogInfo("loaded " + file + ": keys=" + keys + " entries=" + entries);
            return dict;
        }

        public static bool LoadCore_Pre(string currentFile, ref Dictionary<string, StringTableManager.StringCollection> __result)
        {
            if (currentFile != "vietnamese") return true;
            __result = ParseTxt("core.txt"); return false;
        }
        public static bool LoadItems_Pre(string subDirectory, ref Dictionary<string, StringTableManager.StringCollection> __result)
        {
            if (subDirectory != "vietnamese_items") return true;
            __result = ParseTxt("items.txt"); return false;
        }
        public static bool LoadEnemies_Pre(string subDirectory, ref Dictionary<string, StringTableManager.StringCollection> __result)
        {
            if (subDirectory != "vietnamese_items") return true;
            __result = ParseTxt("enemies.txt"); return false;
        }
        public static bool LoadSynergies_Pre(string subDirectory, ref Dictionary<string, StringTableManager.StringCollection> __result)
        {
            if (subDirectory != "vietnamese_items") return true;
            __result = ParseTxt("synergies.txt"); return false;
        }
        public static bool LoadIntro_Pre(string subDirectory, ref Dictionary<string, StringTableManager.StringCollection> __result)
        {
            if (subDirectory != "vietnamese_items") return true;
            __result = ParseTxt("intro.txt"); return false;
        }
        public static bool LoadUi_Pre(string subDirectory, ref Dictionary<string, StringTableManager.StringCollection> __result)
        {
            if (subDirectory != "vietnamese_items") return true;
            __result = new Dictionary<string, StringTableManager.StringCollection>(); return false;
        }

        // ---- UI csv (menus) ----
        public static bool GetUIDataFile_Pre(ref TextAsset __result)
        {
            if (!VietnamesePlugin.ViActive) return true;
            __result = StringTableManager.GetBackupUIDataFile(); // non-null placeholder; ParseDataFile_Pre does the real work
            return false;
        }

        static List<List<string>> LoadUiRows()
        {
            if (uiRows != null) return uiRows;
            string path = Path.Combine(VietnamesePlugin.Dir, "ui.csv");
            if (!File.Exists(path)) { VietnamesePlugin.Log.LogWarning("missing ui.csv (English fallback)"); uiRows = new List<List<string>>(); return uiRows; }
            uiRows = Csv.Parse(File.ReadAllText(path, new UTF8Encoding(false)));
            VietnamesePlugin.Log.LogInfo("loaded ui.csv rows=" + (uiRows.Count - 1));
            return uiRows;
        }

        public static bool ParseDataFile_Pre(dfLanguageManager __instance)
        {
            if (!VietnamesePlugin.ViActive) return true;
            Dictionary<string, string> strings = (Dictionary<string, string>)fStrings.GetValue(__instance);
            List<List<string>> rows = LoadUiRows();
            for (int i = 1; i < rows.Count; i++)
            {
                List<string> r = rows[i];
                if (r.Count > 1 && r[1].Length > 0) strings[r[0]] = r[1];
            }
            TextAsset backup = (TextAsset)fBackup.GetValue(__instance);
            if (backup != null)
            {
                List<List<string>> en = Csv.Parse(backup.text);
                for (int i = 1; i < en.Count; i++)
                {
                    List<string> r = en[i];
                    if (!strings.ContainsKey(r[0])) strings[r[0]] = r.Count > 1 ? r[1] : string.Empty;
                }
            }
            strings["#LANGUAGE_VIETNAMESE"] = "TI\u1EBENG VI\u1EC6T";
            return false;
        }

        public static void ParseDataFile_Post(dfLanguageManager __instance)
        {
            Dictionary<string, string> strings = (Dictionary<string, string>)fStrings.GetValue(__instance);
            if (strings != null) strings["#LANGUAGE_VIETNAMESE"] = "TI\u1EBENG VI\u1EC6T";
        }

        // ---- options menu: 12th entry ----
        public static bool IntToLanguage_Pre(int index, ref StringTableManager.GungeonSupportedLanguages __result)
        {
            if (index != 11) return true;
            __result = VietnamesePlugin.VI; return false;
        }
        public static bool LanguageToInt_Pre(StringTableManager.GungeonSupportedLanguages language, ref int __result)
        {
            if (language != VietnamesePlugin.VI) return true;
            __result = 11; return false;
        }
        public static void DetermineOptions_Post(BraveOptionsMenuItem __instance)
        {
            if (__instance.optionType != BraveOptionsMenuItem.BraveOptionsOptionType.LANGUAGE) return;
            string[] lo = __instance.labelOptions;
            if (lo == null || lo.Length != 11) return;
            string[] n = new string[12];
            Array.Copy(lo, n, 11);
            n[11] = "#LANGUAGE_VIETNAMESE";
            __instance.labelOptions = n;
            // The game's DetermineAvailableOptions resets the index to 0 because its own list has 11 entries and the saved
            // language (index 11) is out of range: restore it, or the row shows ENGLISH while the game is Vietnamese.
            if (IsVi())
            {
                fSelIdx.SetValue(__instance, 11);
                AccessTools.Method(typeof(BraveOptionsMenuItem), "UpdateSelectedLabelText").Invoke(__instance, null);
            }
        }

        // The "TIẾNG VIỆT" entry must be readable while another language (default pixel font) is active:
        // give just that label the Vietnamese font, and put the original font back for the other entries.
        static FieldInfo fSelIdx = AccessTools.Field(typeof(BraveOptionsMenuItem), "m_selectedIndex");
        class LabelDefault { public dfFontBase Font; public float Scale; public dfAtlas Atlas; }
        static Dictionary<int, LabelDefault> langLabelDefaults = new Dictionary<int, LabelDefault>();

        public static void UpdateSelectedLabel_Post(BraveOptionsMenuItem __instance)
        {
            if (__instance.optionType != BraveOptionsMenuItem.BraveOptionsOptionType.LANGUAGE) return;
            dfLabel l = __instance.selectedLabelControl;
            string[] lo = __instance.labelOptions;
            if (l == null || lo == null) return;
            int idx = (int)fSelIdx.GetValue(__instance);
            if (idx < 0 || idx >= lo.Length) return;
            int id = l.GetInstanceID();
            if (lo[idx] == "#LANGUAGE_VIETNAMESE")
            {
                dfFont vf = ViAtlas.Get(l.Atlas);
                if (vf == null || ReferenceEquals(l.Font, vf)) return;
                LabelDefault d = new LabelDefault();
                d.Font = l.Font; d.Scale = l.TextScale; d.Atlas = l.Atlas;
                langLabelDefaults[id] = d;
                l.Font = vf;
                l.Atlas = ViAtlas.Atlas;
            }
            else if (!IsVi() && ViAtlas.IsVi(l.Font))
            {
                LabelDefault d;
                if (langLabelDefaults.TryGetValue(id, out d)) { l.Font = d.Font; l.Atlas = d.Atlas; l.TextScale = d.Scale; }
            }
        }

        // ---- fonts ----
        static bool IsVi() { return GameManager.Options != null && GameManager.Options.CurrentLanguage == VietnamesePlugin.VI; }

        public static void Tk2dFont_Post(tk2dTextMesh __instance)
        {
            if (!IsVi()) return;
            tk2dFontData f = ViTk2d.Get();
            if (f == null || __instance.font == f) return;
            __instance.font = f;
            __instance.Init(true);
        }

        // Any font the game assigns to a label or button while Vietnamese is active becomes the Vietnamese font
        // (covers CheckFontsForLanguage and the places that pick OtherLanguageFont / DefaultFont themselves),
        // and the control switches to the font's atlas, as the game does for its own alternate-language fonts.
        // The language switch leaves the default font in place (it is not replaced for this language), so set ours after the check.
        public static void LabelCheck_Post(dfLabel __instance)
        {
            if (!IsVi() || __instance.PreventFontChanges || ViAtlas.IsVi(__instance.Font)) return;
            dfFont vf = ViAtlas.Get(__instance.Atlas);
            if (vf == null) return;
            __instance.Font = vf;
            __instance.Atlas = ViAtlas.Atlas;
        }

        public static void ButtonCheck_Post(dfButton __instance)
        {
            if (!IsVi() || ViAtlas.IsVi(__instance.Font)) return;
            dfFont vf = ViAtlas.Get(__instance.Atlas);
            if (vf == null) return;
            __instance.Font = vf;
            __instance.Atlas = ViAtlas.Atlas;
        }

        // Returns false (skips the setter) when the control already has this Vietnamese font: the game re-assigns its own font on every
        // Invalidate/CheckFontsForLanguage, and running the setter again would Invalidate again, without end (stack overflow after a language pick).
        public static bool LabelSetFont_Pre(dfLabel __instance, ref dfFontBase value)
        {
            if (value == null || ViAtlas.IsVi(value) || !IsVi() || __instance.PreventFontChanges) return true;
            if (ViAtlas.IsVi(__instance.Font)) return false;
            dfFont vf = ViAtlas.Get(__instance.Atlas);
            if (vf == null) return true;
            value = vf;
            __instance.Atlas = ViAtlas.Atlas;
            return true;
        }

        public static bool ButtonSetFont_Pre(dfButton __instance, ref dfFontBase value)
        {
            if (value == null || ViAtlas.IsVi(value) || !IsVi()) return true;
            if (ViAtlas.IsVi(__instance.Font)) return false;
            dfFont vf = ViAtlas.Get(__instance.Atlas);
            if (vf == null) return true;
            value = vf;
            __instance.Atlas = ViAtlas.Atlas;
            return true;
        }

        // The game assigns the default font's atlas right after a font change: keep the Vietnamese atlas for Vietnamese fonts.
        public static void LabelSetAtlas_Pre(dfLabel __instance, ref dfAtlas value)
        {
            if (ViAtlas.Atlas == null || value == null || ReferenceEquals(value, ViAtlas.Atlas) || !IsVi()) return;
            if (ViAtlas.IsVi(__instance.Font)) { ViAtlas.AddSource(value); value = ViAtlas.Atlas; }
        }

        public static void ButtonSetAtlas_Pre(dfInteractiveBase __instance, ref dfAtlas value)
        {
            if (ViAtlas.Atlas == null || value == null || ReferenceEquals(value, ViAtlas.Atlas) || !IsVi()) return;
            dfButton b = __instance as dfButton;
            if (b != null && ViAtlas.IsVi(b.Font)) { ViAtlas.AddSource(value); value = ViAtlas.Atlas; }
        }

        // Sprites that Vietnamese labels need (coin, key, backgrounds ...) are copied on demand into the font atlas.
        public static void AtlasItem_Post(dfAtlas __instance, string __0, ref dfAtlas.ItemInfo __result)
        {
            if (__result != null || ViAtlas.Atlas == null || !ReferenceEquals(__instance, ViAtlas.Atlas)) return;
            if (string.IsNullOrEmpty(__0)) return;
            __result = ViAtlas.Lazy(__0);
        }
    }
}
