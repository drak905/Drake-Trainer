#if DEV
// Development-only helper (compiled only with /define:DEV, never shipped): reads commands from <plugin dir>\vi_cmd.txt
// so a test run can take screenshots with Unity's own capture (no desktop screenshot, no key sending needed).
//   shot <name>        save <plugin dir>\shots\<name>.png
//   lang vi|en         switch language like the options menu does and go to the title screen
//   selftest           write vi_selftest_report.json
//   dialog <ID>        show a dialog entry
//   level <Name>       GameController.LoadLevel(Name)
using System;
using System.Collections;
using System.IO;
using System.Text;
using UnityEngine;

namespace WolVi
{
    // Test runs only: the F: install is not registered with the Epic launcher, so the game never gets an Epic login token
    // and waits for it forever (black screen). With this patch EpicManager reports "login failed", which the game handles
    // (it then uses the account-less save folder = the persistentDataPath root, never the owner's Epic-id profile).
    [HarmonyLib.HarmonyPatch(typeof(EpicManager), "Start")]
    static class P_NoEpic
    {
        static bool Prefix() { EpicManager.loginStatus = LoginStatus.FAIL; return false; }
    }

    public class DevControl : MonoBehaviour
    {
        string cmdPath, shotDir;
        float next;
        void Start()
        {
            cmdPath = Path.Combine(WolVietnamese.Dir, "vi_cmd.txt");
            shotDir = Path.Combine(WolVietnamese.Dir, "shots");
            Directory.CreateDirectory(shotDir);
        }
        void Update()
        {
            if (Time.unscaledTime < next) return;
            next = Time.unscaledTime + 0.5f;
            if (!File.Exists(cmdPath)) return;
            string[] lines;
            try { lines = File.ReadAllLines(cmdPath); File.Delete(cmdPath); } catch { return; }
            foreach (string l in lines) { if (l.Trim().Length > 0) StartCoroutine(Run(l.Trim())); }
        }
        IEnumerator Run(string line)
        {
            string[] a = line.Split(new[] { ' ' }, 2);
            string r = "ok";
            try
            {
                switch (a[0])
                {
                    case "shot": ScreenCapture.CaptureScreenshot(Path.Combine(shotDir, a[1] + ".png")); break;
                    case "lang": SetLang(a[1] == "vi" ? WolVietnamese.Vi : ChaosLang.English); break;
                    case "selftest": SelfTest(); break;
                    case "dialog": r = GameUI.dialogManager.DisplayDialog(a[1]).ToString(); break;
                    case "level": GameController.LoadLevel(a[1]); break;
                    case "unlock": Resources.FindObjectsOfTypeAll<DebugMenu>()[0].UnlockEverything(); break;
                    case "item": r = GameController.activePlayers[0].inventory.AddItem(a[1], true, true).ToString(); break;
                    case "skill": { string[] s = a[1].Split(' '); GameController.activePlayers[0].AssignSkillSlot(int.Parse(s[0]), s[1]); break; }
                    case "death": GameUI.deathSummary.Activate(); break;
                    case "summary": GameController.levelSummary.Activate("Hub"); break;
                    case "ls":
                        {
                            var sb = new StringBuilder();
                            foreach (Transform t in Resources.FindObjectsOfTypeAll<Transform>())
                                if (t.gameObject.scene.IsValid() && t.gameObject.activeInHierarchy && t.name.IndexOf(a[1], StringComparison.OrdinalIgnoreCase) >= 0)
                                    sb.Append(t.name + "@" + t.position + "; ");
                            r = sb.ToString(); break;
                        }
                    case "tp":
                        {
                            foreach (Transform t in Resources.FindObjectsOfTypeAll<Transform>())
                                if (t.gameObject.scene.IsValid() && t.gameObject.activeInHierarchy && t.name == a[1])
                                { GameController.activePlayers[0].transform.position = t.position + new Vector3(0f, -1.2f, 0f); break; }
                            break;
                        }
                    default: r = "unknown"; break;
                }
            }
            catch (Exception e) { r = "ERR " + e; }
            WolVietnamese.Log.LogInfo("cmd [" + line + "] -> " + r);
            yield return null;
        }
        static void SetLang(ChaosLang l)
        {
            WolVietnamese.EnsureRegistered();
            GameDataManager.gameSettings.chaosLang = l;
            TextManager.SetLanguage(l);
            if (GameUI.dialogManager != null) GameUI.dialogManager.InitDialogDicts(l);
            GameDataManager.SaveSettings();
            GameController.LoadLevel("TitleScreen");
        }
        void SelfTest()
        {
            WolVietnamese.EnsureRegistered();
            var sb = new StringBuilder("{\n");
            ChaosLang old = TextManager.currentLanguage;
            TextManager.SetLanguage(WolVietnamese.Vi);
            sb.Append("\"currentLanguage\": " + (int)TextManager.currentLanguage + ",\n");
            sb.Append("\"listIndex\": " + Globals.availableLangList.IndexOf(WolVietnamese.Vi) + ",\n");
            sb.Append("\"ui_options\": " + J(TextManager.GetUIText("titleScreen-options")) + ",\n");
            sb.Append("\"ui_label\": " + J(TextManager.GetUIText("language-10")) + ",\n");
            sb.Append("\"skill\": " + J(TextManager.GetSkillName("FlameStrikeBasic")) + ",\n");
            sb.Append("\"skillDesc\": " + J(TextManager.GetSkillDescription("FlameStrikeBasic", true)) + ",\n");
            sb.Append("\"item\": " + J(TextManager.GetItemName("HealingPotion")) + ",\n");
            sb.Append("\"itemDesc\": " + J(TextManager.GetItemDescription("HealingPotion")) + ",\n");
            sb.Append("\"outfit\": " + J(TextManager.GetOutfitName("Hope")) + ",\n");
            sb.Append("\"notFound_sample\": " + J(TextManager.GetUIText("zz-missing")) + ",\n");
            sb.Append("\"fontMultiplier\": " + TextManager.CurrentFontSizeMultiplier + ",\n");
            sb.Append("\"savedLangWouldBe\": " + (WolVietnamese.UseVi.Value ? "\"vi (cfg)\"" : "\"cfg off\"") + "\n}\n");
            File.WriteAllText(Path.Combine(WolVietnamese.Dir, "vi_selftest_report.json"), sb.ToString(), new UTF8Encoding(false));
            TextManager.SetLanguage(old);
        }
        static string J(string s) { return "\"" + (s ?? "").Replace("\\", "\\\\").Replace("\"", "\\\"").Replace("\n", "\\n") + "\""; }
    }
}
#endif
