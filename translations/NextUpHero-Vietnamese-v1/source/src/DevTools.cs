using System;
using System.Collections.Generic;
using System.Reflection;
using System.Text;
using I2.Loc;
using TMPro;
using UnityEngine;
using UnityEngine.UI;

namespace NuhVietnamese
{
    // Author-only diagnostics (NUHVI_DEV=1). Logs fonts and what the UI uses, so the pack can be sized to the real game.
    internal static class DevTools
    {
        static HashSet<int> seenTmp = new HashSet<int>();
        static HashSet<int> seenFont = new HashSet<int>();
        static string lastTextSummary = "";
        static float t0 = -1f;
        static bool autoDone;

        public static void Tick()
        {
            if (t0 < 0) t0 = Time.realtimeSinceStartup;
            try
            {
                string auto = Environment.GetEnvironmentVariable("NUHVI_AUTOLANG");
                if (!string.IsNullOrEmpty(auto) && !autoDone && Time.realtimeSinceStartup - t0 > 25f)
                {
                    autoDone = true;
                    LocalizationManager.CurrentLanguage = auto;
                    VietnamesePlugin.Log.LogInfo("DEV autolang -> " + auto + " now " + SafeLang());
                }
                foreach (TMP_FontAsset f in Resources.FindObjectsOfTypeAll<TMP_FontAsset>())
                {
                    if (!seenTmp.Add(f.GetInstanceID())) continue;
                    StringBuilder b = new StringBuilder();
                    b.Append("DEV TMPFONT name=").Append(f.name).Append(" type=").Append(f.fontAssetType);
                    b.Append(" atlas=").Append(f.atlas != null ? f.atlas.name + " " + f.atlas.width + "x" + f.atlas.height + " " + f.atlas.format : "null");
                    FaceInfo fi = f.fontInfo;
                    if (fi != null)
                    {
                        foreach (FieldInfo fld in typeof(FaceInfo).GetFields(BindingFlags.Public | BindingFlags.Instance))
                            b.Append(' ').Append(fld.Name).Append('=').Append(fld.GetValue(fi));
                    }
                    b.Append(" glyphs=").Append(f.characterDictionary != null ? f.characterDictionary.Count : -1);
                    b.Append(" fallbacks=");
                    if (f.fallbackFontAssets != null) foreach (TMP_FontAsset fb in f.fallbackFontAssets) b.Append(fb != null ? fb.name : "null").Append(',');
                    Material m = f.material;
                    if (m != null)
                    {
                        b.Append(" mat=").Append(m.name).Append(" shader=").Append(m.shader != null ? m.shader.name : "null");
                        foreach (string pn in new string[] { "_GradientScale", "_TextureWidth", "_TextureHeight", "_ScaleRatioA", "_ScaleRatioB", "_ScaleRatioC", "_WeightNormal", "_WeightBold", "_FaceDilate", "_OutlineWidth", "_Padding" })
                            if (m.HasProperty(pn)) b.Append(' ').Append(pn).Append('=').Append(m.GetFloat(pn));
                        Texture mt = m.mainTexture;
                        b.Append(" matTex=").Append(mt != null ? mt.name : "null");
                    }
                    VietnamesePlugin.Log.LogInfo(b.ToString());
                }
                foreach (Font f in Resources.FindObjectsOfTypeAll<Font>())
                {
                    if (!seenFont.Add(f.GetInstanceID())) continue;
                    VietnamesePlugin.Log.LogInfo("DEV FONT name=" + f.name + " dynamic=" + f.dynamic + " size=" + f.fontSize + " lineHeight=" + f.lineHeight + " ascent=" + f.ascent);
                }
                Dictionary<string, int> cnt = new Dictionary<string, int>();
                int tmpCount = 0;
                foreach (Text t in Resources.FindObjectsOfTypeAll<Text>())
                {
                    string k = "Text:" + (t.font != null ? t.font.name : "null");
                    int c; cnt.TryGetValue(k, out c); cnt[k] = c + 1;
                }
                foreach (TMP_Text t in Resources.FindObjectsOfTypeAll<TMP_Text>())
                {
                    tmpCount++;
                    string k = "TMP:" + (t.font != null ? t.font.name : "null") + "/" + (t.fontSharedMaterial != null ? t.fontSharedMaterial.name : "null");
                    int c; cnt.TryGetValue(k, out c); cnt[k] = c + 1;
                }
                StringBuilder sb = new StringBuilder();
                List<string> keys = new List<string>(cnt.Keys); keys.Sort();
                foreach (string k in keys) sb.Append(k).Append('=').Append(cnt[k]).Append("; ");
                string s = sb.ToString();
                if (s != lastTextSummary) { lastTextSummary = s; VietnamesePlugin.Log.LogInfo("DEV TEXTS t=" + (int)(Time.realtimeSinceStartup - t0) + " lang=" + SafeLang() + " " + s); }
            }
            catch (Exception e) { VietnamesePlugin.Log.LogWarning("DevTools: " + e.Message); }
        }

        // Author-only: F12 on the title screen runs the game's own offline routine (the servers of this 2018 game do not answer),
        // so the menus can be reached in the scratch copy. Not part of the pack behaviour.
        public static void Frame()
        {
            if (!Input.GetKeyDown(KeyCode.F12)) return;
            try
            {
                TitleScreenUI ui = UnityEngine.Object.FindObjectOfType<TitleScreenUI>();
                if (ui == null) return;
                MethodInfo m = typeof(TitleScreenUI).GetMethod("StartOfflineConnectionRoutine", BindingFlags.Instance | BindingFlags.NonPublic | BindingFlags.Public);
                ui.StopAllCoroutines();
                ui.StartCoroutine((System.Collections.IEnumerator)m.Invoke(ui, null));
                VietnamesePlugin.Log.LogInfo("DEV F12: game's offline routine started");
            }
            catch (Exception e) { VietnamesePlugin.Log.LogWarning("DEV F12: " + e.Message); }
        }

        static string SafeLang() { try { return LocalizationManager.CurrentLanguage; } catch { return "?"; } }
    }
}
