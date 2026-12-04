using System;
using System.Reflection;
using HarmonyLib;
using I2.Loc;
using UnityEngine;
using UnityEngine.UI;

namespace NuhVietnamese
{
    // Harmony patches. The game's language picker (TitleScreenUI) cycles the enum SupportedLanguages (English..Japanese, End).
    // We use the unused enum value End (= 11) as the slot of Vietnamese, so no save breaks: the saved language is the string "Vietnamese".
    internal static class Patches
    {
        const int Japanese = 10, English = 0, VietnameseSlot = 11;
        static FieldInfo fNew, fCur;

        public static void Apply(Harmony h)
        {
            Type tit = typeof(TitleScreenUI);
            fNew = AccessTools.Field(tit, "_newLanguage");
            fCur = AccessTools.Field(tit, "_currentLanguage");
            if (fNew == null || fCur == null) throw new Exception("TitleScreenUI language fields not found");

            h.Patch(AccessTools.Method(typeof(LocalizationManager), "AddSource"), null, new HarmonyMethod(typeof(Patches), "AddSource_Post"));
            h.Patch(AccessTools.Method(typeof(LocalizationManager), "SetLanguageAndCode"), new HarmonyMethod(typeof(Patches), "SetLang_Pre"));
            h.Patch(AccessTools.Method(tit, "NextLanguage"), new HarmonyMethod(typeof(Patches), "Next_Pre"));
            h.Patch(AccessTools.Method(tit, "PrevLanguage"), new HarmonyMethod(typeof(Patches), "Prev_Pre"));
            h.Patch(AccessTools.Method(tit, "SelectLanguageOption"), new HarmonyMethod(typeof(Patches), "Select_Pre"));
            h.Patch(AccessTools.Method(tit, "SetNewLanguage"), null, new HarmonyMethod(typeof(Patches), "SetNew_Post"));
            VietnamesePlugin.Log.LogInfo("Harmony: language picker patched");
        }

        public static void AddSource_Post(LanguageSource Source)
        {
            VietnamesePlugin.Inject(Source);
        }

        // Fonts are switched before the game re-localizes every label, so no label is ever built with the wrong glyph table.
        public static void SetLang_Pre(string LanguageName)
        {
            ViFonts.OnLanguage(LanguageName == VietnamesePlugin.LangName);
        }

        static void ShowTerm(TitleScreenUI ui, int lang, string trigger)
        {
            SupportedLanguages l = (SupportedLanguages)lang;
            ui.LanguageSelectionText.GetComponentInChildren<Localize>().Term = "Language/" + l;
            ui.languageAnim.SetTrigger(trigger);
        }

        // Next: ... Japanese -> Vietnamese -> English. Everything else is the game's own code.
        public static bool Next_Pre(TitleScreenUI __instance)
        {
            int n = (int)fNew.GetValue(__instance);
            if (n == Japanese || n == VietnameseSlot)
            {
                n = (n == Japanese) ? VietnameseSlot : English;
                fNew.SetValue(__instance, (SupportedLanguages)n);
                ShowTerm(__instance, n, "Right");
                return false;
            }
            return true;
        }

        // Prev: English -> Vietnamese -> Japanese.
        public static bool Prev_Pre(TitleScreenUI __instance)
        {
            int n = (int)fNew.GetValue(__instance);
            if (n == English || n == VietnameseSlot)
            {
                n = (n == English) ? VietnameseSlot : Japanese;
                fNew.SetValue(__instance, (SupportedLanguages)n);
                ShowTerm(__instance, n, "Left");
                return false;
            }
            return true;
        }

        // The game never reads the saved language into _currentLanguage; with Vietnamese saved, open the picker on Vietnamese.
        public static void Select_Pre(TitleScreenUI __instance)
        {
            try
            {
                if (GameSave.currentSave != null && GameSave.currentSave.currentLanguage == VietnamesePlugin.LangName)
                    fCur.SetValue(__instance, (SupportedLanguages)VietnameseSlot);
            }
            catch (Exception e) { VietnamesePlugin.Log.LogWarning("Select_Pre: " + e.Message); }
        }

        // The game ran LocalizationManager.CurrentLanguage = "End" (no such language, ignored) and saved "End".
        public static void SetNew_Post(TitleScreenUI __instance)
        {
            try
            {
                SupportedLanguages cur = (SupportedLanguages)fCur.GetValue(__instance);
                if ((int)cur != VietnameseSlot) return;
                LocalizationManager.CurrentLanguage = VietnamesePlugin.LangName;
                GameSave.currentSave.currentLanguage = VietnamesePlugin.LangName;
                GameSave.SaveGame();
                VietnamesePlugin.Log.LogInfo("Language set to Vietnamese and saved");
            }
            catch (Exception e) { VietnamesePlugin.Log.LogError("SetNew_Post: " + e); }
        }
    }
}
