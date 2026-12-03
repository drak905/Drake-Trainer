using System;
using System.Reflection;
using HarmonyLib;
using I2.Loc;
using NEON.UI.Base;

namespace NaVi
{
    // Menu entry: the language list is hard coded in Awake (9 names). Add ours as the last one.
    [HarmonyPatch(typeof(UIMenuSwitcherLanguageValueSource), "Awake")]
    static class P_MenuAwake
    {
        static void Postfix(UIMenuSwitcherLanguageValueSource __instance)
        {
            if (!__instance.Values.Contains(NeonAbyssVietnamese.MenuLabel)) __instance.Values.Add(NeonAbyssVietnamese.MenuLabel);
        }
    }

    // menu name -> I2 language name (the game maps the 9 known names and falls back to English for the rest)
    [HarmonyPatch(typeof(NEON.UI.MainScreen.Options.GamePlay.GamePlaySettingsHandler), "LanguageReverseMapping")]
    static class P_ReverseMapping
    {
        static bool Prefix(string setting, ref string __result)
        {
            if (setting == NeonAbyssVietnamese.MenuLabel)
            {
                NeonAbyssVietnamese.EnsureLanguage();
                __result = NeonAbyssVietnamese.LangName;
                return false;
            }
            return true;
        }
    }

    // saved language name -> menu entry (the game maps unknown names to ENGLISH)
    [HarmonyPatch(typeof(NEON.UI.MainScreen.Options.Base.SettingsHandlerBase), "InitWithLanguge")]
    static class P_InitWithLanguage
    {
        static bool Prefix(UIMenuSwitcher switcher, string target)
        {
            if (target != NeonAbyssVietnamese.LangName) return true;
            var comp = switcher.GetComponent<UIMenuSwitcherLanguageValueSource>();
            if (comp == null) return true;
            int idx = comp.Values.IndexOf(NeonAbyssVietnamese.MenuLabel);
            if (idx < 0) return true;
            switcher.SwitchTo(idx);
            return false;
        }
    }

    // a saved "Vietnamese" can reach the setter before our first Update: register the language right then
    [HarmonyPatch(typeof(LocalizationManager), "set_CurrentLanguage")]
    static class P_SetLanguage
    {
        static void Prefix(string value)
        {
            if (value == NeonAbyssVietnamese.LangName) NeonAbyssVietnamese.EnsureLanguage();
        }
    }
}
