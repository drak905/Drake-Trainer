// Wizard of Legend - Vietnamese language pack (BepInEx 5 + Harmony plugin).
// No game file is changed. The plugin
//  * adds a 10th language ("Tiếng Việt", enum value 10) to the game's own language list and menu,
//  * serves its own UITexts/SkillsInfo/ItemsInfo/OutfitsInfo/Dialog/Speakers _vi.json files (plugin\lang) when the game asks
//    the asset bundle for "..._vi.json",
//  * gives the new language the game's own NotoSans-Medium font (it has all Vietnamese letters) with tuned size multipliers,
//  * never writes the new enum value into GameSettings.gs (the saved language stays English; the real choice lives in
//    BepInEx\config\com.drake.wol.vietnamese.cfg), so removing the plugin can never leave the game with an unknown language.
using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Runtime.Serialization;
using System.Text;
using BepInEx;
using BepInEx.Configuration;
using HarmonyLib;
using UnityEngine;

namespace WolVi
{
    [BepInPlugin("com.drake.wol.vietnamese", "Wizard of Legend Vietnamese", "1.0.0")]
    public class WolVietnamese : BaseUnityPlugin
    {
        public const ChaosLang Vi = (ChaosLang)10;
        public const string ViLabel = "Tiếng Việt";
        internal static WolVietnamese Inst;
        internal static BepInEx.Logging.ManualLogSource Log;
        internal static string Dir;
        internal static ConfigEntry<bool> UseVi;
        static readonly Dictionary<string, TextAsset> cache = new Dictionary<string, TextAsset>();
        static bool registered;

        void Awake()
        {
            Inst = this;
            Log = Logger;
            Dir = Path.GetDirectoryName(Info.Location);
            UseVi = Config.Bind("General", "Vietnamese", false, "true = the game starts in Vietnamese. Written by the plugin when you pick the language in Options.");
            // TextManager's static constructor loads fonts from the asset bundle, so no TextManager method may be patched
            // (Harmony runs the type initializer) before ChaosBundle.LoadBundle() has finished. Patch only LoadBundle now.
            H = new Harmony("com.drake.wol.vietnamese");
            if (ChaosBundle.bundleLoaded) ApplyGamePatches();
            else H.CreateClassProcessor(typeof(P_LoadBundle)).Patch();
            Logger.LogInfo("Wizard of Legend Vietnamese 1.0.0 loaded. Vietnamese=" + UseVi.Value);
#if DEV
            gameObject.AddComponent<DevControl>();
#endif
        }

        static Harmony H;
        static bool patched;
        internal static void ApplyGamePatches()
        {
            if (patched) return;
            patched = true;
            foreach (Type t in new[] { typeof(P_TextSource), typeof(P_SetLanguage), typeof(P_OptionsOnEnable), typeof(P_GetUIText),
                                       typeof(P_LoadSettings), typeof(P_SaveSettings) })
            {
                try { H.CreateClassProcessor(t).Patch(); }
                catch (Exception e) { Log.LogError("patch " + t.Name + " failed: " + e); }
            }
#if DEV
            try { H.CreateClassProcessor(typeof(P_NoEpic)).Patch(); } catch (Exception e) { Log.LogError("P_NoEpic: " + e); }
#endif
            Log.LogInfo("game patches applied");
        }

        // ---- language registration (idempotent) -----------------------------------------------------------------------
        internal static void EnsureRegistered()
        {
            if (registered) return;
            try
            {
                if (!Globals.availableLangList.Contains(Vi)) Globals.availableLangList.Insert(1, Vi);   // right after English
                Globals.langSubStrDict[Vi] = "_vi.json";
                FieldInfo fd = typeof(TextManager).GetField("fontDict", BindingFlags.NonPublic | BindingFlags.Static);
                System.Collections.IDictionary dict = (System.Collections.IDictionary)fd.GetValue(null);
                if (!dict.Contains(Vi))
                {
                    Type ft = typeof(TextManager).GetNestedType("FontOptions", BindingFlags.NonPublic);
                    object ru = dict[ChaosLang.Russian];                       // NotoSans-Medium.ttf from the game's own bundle
                    object fo = FormatterServices.GetUninitializedObject(ft);
                    ft.GetField("font").SetValue(fo, ft.GetField("font").GetValue(ru));
                    Set(ft, fo, "multiplier", Cfg.Multiplier);
                    Set(ft, fo, "lineSpacingMultiplier", Cfg.LineSpacing);
                    Set(ft, fo, "overheadMultiplier", Cfg.Overhead);
                    Set(ft, fo, "dialogMultiplier", Cfg.Dialog);
                    Set(ft, fo, "spellBookMultiplier", Cfg.SpellBook);
                    Set(ft, fo, "relicChestMultiplier", Cfg.RelicChest);
                    Set(ft, fo, "optionsMultiplier", Cfg.Options);
                    Set(ft, fo, "trophyMultiplier", Cfg.Trophy);
                    dict[Vi] = fo;
                }
                registered = true;
                Log.LogInfo("Vietnamese language registered (list index " + Globals.availableLangList.IndexOf(Vi) + ")");
            }
            catch (Exception e) { Log.LogError("register failed: " + e); }
        }
        static void Set(Type t, object o, string field, float v) { t.GetField(field).SetValue(o, v); }

        public static TextAsset GetTextAsset(string assetPath)
        {
            if (assetPath != null && assetPath.EndsWith("_vi.json", StringComparison.OrdinalIgnoreCase))
            {
                TextAsset ta = Serve(assetPath);
                if (ta != null) return ta;
            }
            return ChaosBundle.Get<TextAsset>(assetPath);
        }

        internal static TextAsset Serve(string assetPath)
        {
            string file = Path.GetFileName(assetPath);                          // e.g. UITexts_vi.json
            TextAsset ta;
            if (cache.TryGetValue(file, out ta) && ta != null) return ta;
            string p = Path.Combine(Path.Combine(Dir, "lang"), file);
            if (!File.Exists(p)) { Log.LogWarning("missing " + p); return null; }
            ta = new TextAsset(File.ReadAllText(p, new UTF8Encoding(false)));
            ta.hideFlags = HideFlags.HideAndDontSave;
            cache[file] = ta;
            return ta;
        }
    }

    // Size multipliers for the new language (start = the game's Russian entry, which uses the same font; tuned in game).
    static class Cfg
    {
        public const float Multiplier = 0.72f, LineSpacing = 1.06f, Overhead = 0.65f, Dialog = 0.62f, SpellBook = 0.80f,
                           RelicChest = 0.80f, Options = 0.72f, Trophy = 0.66f;
    }

    // ---- serve "..._vi.json" from the plugin folder instead of the asset bundle --------------------------------------
    // The six loaders (4 in TextManager, 2 in DialogManager) all call ChaosBundle.Get<TextAsset>(path).text. A transpiler
    // swaps only that call for WolVietnamese.GetTextAsset, which answers "..._vi.json" itself and forwards everything else.
    [HarmonyPatch]
    static class P_TextSource
    {
        static IEnumerable<MethodBase> TargetMethods()
        {
            foreach (string n in new[] { "LoadUIJSON", "LoadSkillJSON", "LoadItemJSON", "LoadOutfitJSON" })
                yield return AccessTools.Method(typeof(TextManager), n);
            yield return AccessTools.Method(typeof(DialogManager), "InitSpeakerDictionary");
            yield return AccessTools.Method(typeof(DialogManager), "InitDialogDictionary");
        }
        static IEnumerable<CodeInstruction> Transpiler(IEnumerable<CodeInstruction> code)
        {
            MethodInfo mine = typeof(WolVietnamese).GetMethod("GetTextAsset", BindingFlags.Public | BindingFlags.Static);
            int n = 0;
            foreach (CodeInstruction ci in code)
            {
                MethodInfo mi = ci.operand as MethodInfo;
                if (mi != null && mi.IsGenericMethod && mi.DeclaringType == typeof(ChaosBundle) && mi.Name == "Get"
                    && mi.GetGenericArguments()[0] == typeof(TextAsset))
                { ci.opcode = System.Reflection.Emit.OpCodes.Call; ci.operand = mine; n++; }
                yield return ci;
            }
            if (n != 1) WolVietnamese.Log.LogWarning("text-source transpiler replaced " + n + " calls (expected 1)");
        }
    }

    [HarmonyPatch(typeof(ChaosBundle), "LoadBundle")]
    static class P_LoadBundle { static void Postfix() { WolVietnamese.ApplyGamePatches(); } }

    // ---- register the language before the game first uses it ---------------------------------------------------------
    [HarmonyPatch(typeof(TextManager), "SetLanguage")]
    static class P_SetLanguage { static void Prefix() { WolVietnamese.EnsureRegistered(); } }

    [HarmonyPatch(typeof(OptionsMenu), "OnEnable")]
    static class P_OptionsOnEnable { static void Prefix() { WolVietnamese.EnsureRegistered(); } }

    // label of the new language in the options menu (the game builds the key "language-" + enum value = "language-10")
    [HarmonyPatch(typeof(TextManager), "GetUIText")]
    static class P_GetUIText
    {
        static bool Prefix(string givenID, ref string __result)
        {
            if (givenID == "language-10") { __result = WolVietnamese.ViLabel; return false; }
            return true;
        }
    }

    // ---- saved settings: the file only ever holds English; the real choice is in the plugin's .cfg ------------------------
    [HarmonyPatch(typeof(GameDataManager), "LoadSettings")]
    static class P_LoadSettings
    {
        static void Postfix()
        {
            GameSettings gs = GameDataManager.gameSettings;
            if (gs == null) return;
            if (WolVietnamese.UseVi.Value && gs.chaosLang == ChaosLang.English) gs.chaosLang = WolVietnamese.Vi;
            else if (gs.chaosLang != ChaosLang.English && gs.chaosLang != WolVietnamese.Vi) WolVietnamese.UseVi.Value = false;
        }
    }

    [HarmonyPatch(typeof(GameDataManager), "SaveSettings")]
    static class P_SaveSettings
    {
        static void Prefix(out bool __state)
        {
            __state = false;
            GameSettings gs = GameDataManager.gameSettings;
            if (gs == null) return;
            bool vi = gs.chaosLang == WolVietnamese.Vi;
            if (WolVietnamese.UseVi.Value != vi) WolVietnamese.UseVi.Value = vi;
            if (vi) { gs.chaosLang = ChaosLang.English; __state = true; }
        }
        static void Postfix(bool __state)
        {
            if (__state && GameDataManager.gameSettings != null) GameDataManager.gameSettings.chaosLang = WolVietnamese.Vi;
        }
    }
}
