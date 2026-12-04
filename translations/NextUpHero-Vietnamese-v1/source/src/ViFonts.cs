using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using TMPro;
using UnityEngine;
using UnityEngine.UI;

namespace NuhVietnamese
{
    // One font for every Vietnamese label: Exo 2 (SIL OFL), the family the game already uses.
    //  * TextMesh Pro labels: while Vietnamese is the language, the game's own Exo/Exo2/Bungee TMP font assets are switched IN PLACE
    //    to pre-baked Exo 2 SDF atlases (same material presets keep their outline/underlay look). Reverted when another language is chosen.
    //  * UnityEngine.UI.Text labels: font replaced by the same Exo 2 as a dynamic font while Vietnamese is active.
    internal static class ViFonts
    {
        class Baked
        {
            public int P, Pad, AW, AH;
            public Texture2D Atlas;
            public List<TMP_Glyph> Glyphs = new List<TMP_Glyph>();
        }

        class Swap
        {
            public TMP_FontAsset Fa;
            public FaceInfo OrigFace;
            public List<TMP_Glyph> OrigGlyphs;
            public KerningTable OrigKern;
            public Texture2D OrigAtlas;
            public List<MatState> Mats = new List<MatState>();
            public bool Active;
        }

        class MatState { public Material M; public Texture Tex; public float Grad, TW, TH; }

        static Baked regular, bold;
        static bool loadTried;
        static Dictionary<int, Swap> swaps = new Dictionary<int, Swap>();
        static bool applied;
        static int lastFontCount = -1;
        static float matScan;
        static FieldInfo fGlyphList = typeof(TMP_FontAsset).GetField("m_glyphInfoList", BindingFlags.NonPublic | BindingFlags.Instance);
        static FieldInfo fKern = typeof(TMP_FontAsset).GetField("m_kerningInfo", BindingFlags.NonPublic | BindingFlags.Instance);

        // UI.Text
        static Font textRegular, textBold;
        static bool textFontTried;
        static Dictionary<int, Font> textOrig = new Dictionary<int, Font>();

        [DllImport("gdi32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        static extern int AddFontResourceEx(string lpszFilename, uint fl, IntPtr pdv);

        public static void Init() { }

        static Baked Load(string tag)
        {
            string txt = Path.Combine(VietnamesePlugin.Dir, "tmp_" + tag + ".txt");
            string bin = Path.Combine(VietnamesePlugin.Dir, "tmp_" + tag + ".bin");
            if (!File.Exists(txt) || !File.Exists(bin)) { VietnamesePlugin.Log.LogWarning("font data missing: " + txt); return null; }
            Baked b = new Baked();
            string[] lines = File.ReadAllLines(txt);
            string[] h = lines[0].Split(' ');
            foreach (string kv in h)
            {
                if (kv.StartsWith("pointsize=")) b.P = int.Parse(kv.Substring(10));
                else if (kv.StartsWith("padding=")) b.Pad = int.Parse(kv.Substring(8));
                else if (kv.StartsWith("atlas="))
                {
                    string[] wh = kv.Substring(6).Split('x');
                    b.AW = int.Parse(wh[0]); b.AH = int.Parse(wh[1]);
                }
            }
            for (int i = 1; i < lines.Length; i++)
            {
                if (lines[i].Length == 0) continue;
                string[] f = lines[i].Split(' ');
                TMP_Glyph g = new TMP_Glyph();
                g.id = int.Parse(f[0]);
                g.x = float.Parse(f[1], CultureInfo.InvariantCulture);
                g.y = float.Parse(f[2], CultureInfo.InvariantCulture);
                g.width = float.Parse(f[3], CultureInfo.InvariantCulture);
                g.height = float.Parse(f[4], CultureInfo.InvariantCulture);
                g.xOffset = float.Parse(f[5], CultureInfo.InvariantCulture);
                g.yOffset = float.Parse(f[6], CultureInfo.InvariantCulture);
                g.xAdvance = float.Parse(f[7], CultureInfo.InvariantCulture);
                g.scale = 1f;
                b.Glyphs.Add(g);
            }
            byte[] raw = File.ReadAllBytes(bin);
            Texture2D t = new Texture2D(b.AW, b.AH, TextureFormat.Alpha8, false);
            t.name = "NuhVi " + tag + " SDF Atlas";
            t.filterMode = FilterMode.Bilinear;
            t.wrapMode = TextureWrapMode.Clamp;
            t.LoadRawTextureData(raw);
            t.Apply(false, true);
            b.Atlas = t;
            VietnamesePlugin.Log.LogInfo("font atlas " + tag + ": " + b.Glyphs.Count + " glyphs, " + b.AW + "x" + b.AH + ", pointsize " + b.P + ", padding " + b.Pad);
            return b;
        }

        static bool EnsureLoaded()
        {
            if (!loadTried)
            {
                loadTried = true;
                try { regular = Load("regular"); bold = Load("bold"); }
                catch (Exception e) { VietnamesePlugin.Log.LogError("font load: " + e); }
            }
            return regular != null && bold != null;
        }

        // which baked weight replaces which game font asset (null = leave alone: CJK fonts and anything unknown)
        static Baked Pick(string name)
        {
            if (name == null) return null;
            if (name.StartsWith("NuhVi")) return null;
            if (name.IndexOf("SourceHan", StringComparison.OrdinalIgnoreCase) >= 0) return null;
            if (name.IndexOf("Bold", StringComparison.OrdinalIgnoreCase) >= 0 || name.StartsWith("Bungee")) return bold;
            if (name.StartsWith("Exo") || name.StartsWith("LiberationSans")) return regular;
            return null;
        }

        static FaceInfo Scaled(FaceInfo o, Baked b)
        {
            float r = b.P / o.PointSize;
            FaceInfo n = new FaceInfo();
            n.Name = o.Name; n.PointSize = b.P; n.Scale = o.Scale; n.CharacterCount = o.CharacterCount;
            n.LineHeight = o.LineHeight * r; n.Baseline = o.Baseline * r; n.Ascender = o.Ascender * r;
            n.CapHeight = o.CapHeight * r; n.Descender = o.Descender * r; n.CenterLine = o.CenterLine * r;
            n.SuperscriptOffset = o.SuperscriptOffset * r; n.SubscriptOffset = o.SubscriptOffset * r; n.SubSize = o.SubSize;
            n.Underline = o.Underline * r; n.UnderlineThickness = o.UnderlineThickness * r;
            n.strikethrough = o.strikethrough * r; n.strikethroughThickness = o.strikethroughThickness * r;
            n.TabWidth = 0f; n.Padding = b.Pad; n.AtlasWidth = b.AW; n.AtlasHeight = b.AH;
            return n;
        }

        static void SwapIn(TMP_FontAsset fa, Baked b)
        {
            Swap s = new Swap();
            s.Fa = fa;
            s.OrigFace = fa.fontInfo;
            s.OrigGlyphs = (List<TMP_Glyph>)fGlyphList.GetValue(fa);
            s.OrigKern = fa.kerningInfo;
            s.OrigAtlas = fa.atlas;
            if (s.OrigFace == null || s.OrigFace.PointSize <= 0f || s.OrigGlyphs == null) return;
            fa.AddFaceInfo(Scaled(s.OrigFace, b));
            TMP_Glyph[] arr = b.Glyphs.ToArray();
            fa.AddGlyphInfo(arr);
            fa.AddKerningInfo(new KerningTable());
            fa.atlas = b.Atlas;
            fa.ReadFontDefinition();
            s.Active = true;
            swaps[fa.GetInstanceID()] = s;
            VietnamesePlugin.Log.LogInfo("font swapped to Exo 2 (" + (b == bold ? "bold" : "regular") + "): " + fa.name);
        }

        static void SwapBack(Swap s)
        {
            if (s.Fa == null) return;
            s.Fa.AddFaceInfo(s.OrigFace);
            fGlyphList.SetValue(s.Fa, s.OrigGlyphs);
            s.Fa.AddKerningInfo(s.OrigKern);
            s.Fa.atlas = s.OrigAtlas;
            s.Fa.ReadFontDefinition();
            foreach (MatState m in s.Mats)
            {
                if (m.M == null) continue;
                m.M.SetTexture("_MainTex", m.Tex);
                m.M.SetFloat("_GradientScale", m.Grad);
                m.M.SetFloat("_TextureWidth", m.TW);
                m.M.SetFloat("_TextureHeight", m.TH);
            }
            s.Mats.Clear();
            s.Active = false;
        }

        static void FixMaterials(bool force)
        {
            // every material that still draws one of the original atlases (presets, instances made by labels) gets the Vietnamese atlas
            Dictionary<Texture, Swap> byAtlas = new Dictionary<Texture, Swap>();
            foreach (Swap s in swaps.Values) if (s.Active && s.OrigAtlas != null) byAtlas[s.OrigAtlas] = s;
            if (byAtlas.Count == 0) return;
            foreach (Material m in Resources.FindObjectsOfTypeAll<Material>())
            {
                if (m == null || !m.HasProperty("_MainTex") || !m.HasProperty("_GradientScale")) continue;
                Texture t = m.GetTexture("_MainTex");
                Swap s;
                if (t == null || !byAtlas.TryGetValue(t, out s)) continue;
                MatState st = new MatState();
                st.M = m; st.Tex = t; st.Grad = m.GetFloat("_GradientScale"); st.TW = m.GetFloat("_TextureWidth"); st.TH = m.GetFloat("_TextureHeight");
                s.Mats.Add(st);
                Baked b = s.Fa.atlas == bold.Atlas ? bold : regular;
                m.SetTexture("_MainTex", b.Atlas);
                m.SetFloat("_GradientScale", b.Pad + 1);
                m.SetFloat("_TextureWidth", b.AW);
                m.SetFloat("_TextureHeight", b.AH);
                TMPro.ShaderUtilities.UpdateShaderRatios(m);
            }
        }

        static void RefreshLabels()
        {
            foreach (TMP_Text t in Resources.FindObjectsOfTypeAll<TMP_Text>())
            {
                if (t == null || !t.gameObject.activeInHierarchy) continue;
                try { t.ForceMeshUpdate(); } catch { }
            }
        }

        // Called right before the game switches language (SetLanguageAndCode prefix) and from Tick.
        public static void OnLanguage(bool vi)
        {
            try
            {
                if (vi) ApplyAll(true); else RevertAll();
            }
            catch (Exception e) { VietnamesePlugin.Log.LogError("fonts: " + e); }
        }

        static void ApplyAll(bool refresh)
        {
            if (!EnsureLoaded()) return;
            bool any = false;
            foreach (TMP_FontAsset fa in Resources.FindObjectsOfTypeAll<TMP_FontAsset>())
            {
                if (fa == null || swaps.ContainsKey(fa.GetInstanceID())) continue;
                Baked b = Pick(fa.name);
                if (b == null) continue;
                SwapIn(fa, b); any = true;
            }
            matScan -= 0.5f;
            if (any || !applied || matScan <= 0f) { FixMaterials(true); matScan = 2f; if (any && refresh) RefreshLabels(); }
            applied = true;
            SwapTexts();
        }

        static void RevertAll()
        {
            if (!applied && textOrig.Count == 0) return;
            foreach (Swap s in new List<Swap>(swaps.Values)) if (s.Active) SwapBack(s);
            swaps.Clear();
            applied = false;
            RestoreTexts();
            RefreshLabels();
            VietnamesePlugin.Log.LogInfo("fonts reverted to the game's own");
        }

        // ---------------------------------------------------------------- UnityEngine.UI.Text
        static void EnsureTextFonts()
        {
            if (textFontTried) return;
            textFontTried = true;
            try
            {
                // Preferred: the game's own Exo2 Font assets (bundle "font", full Vietnamese coverage, same family as the TMP atlases).
                textRegular = BundleFont("Exo2-Regular");
                textBold = BundleFont("Exo2-Bold");
                if (textRegular != null && textBold != null)
                {
                    VietnamesePlugin.Log.LogInfo("Text fonts: game bundle Exo2-Regular/Exo2-Bold");
                    return;
                }
                textRegular = textBold = null;
                string r = Path.Combine(VietnamesePlugin.Dir, "NuhExo2-Regular.ttf");
                string b = Path.Combine(VietnamesePlugin.Dir, "NuhExo2-Bold.ttf");
                int n1 = AddFontResourceEx(r, 0x10, IntPtr.Zero);   // FR_PRIVATE: only this process sees them, nothing is installed
                int n2 = AddFontResourceEx(b, 0x10, IntPtr.Zero);
                textRegular = Font.CreateDynamicFontFromOSFont("NuhExo2 Regular", 16);
                textBold = Font.CreateDynamicFontFromOSFont("NuhExo2 Bold", 16);
                VietnamesePlugin.Log.LogInfo("Text fonts: AddFontResourceEx " + n1 + "/" + n2 + " regular=" + (textRegular != null) + " bold=" + (textBold != null));
                if (textRegular != null)
                {
                    textRegular.RequestCharactersInTexture("Tiếng Việt ạảấầẩẫậơư", 16);
                    CharacterInfo ci;
                    VietnamesePlugin.Log.LogInfo("Text font has U+1EA1: " + textRegular.GetCharacterInfo('\u1EA1', out ci, 16));
                }
            }
            catch (Exception e) { VietnamesePlugin.Log.LogError("Text fonts: " + e); }
        }

        static Font BundleFont(string name)
        {
            try
            {
                foreach (System.Reflection.Assembly a in AppDomain.CurrentDomain.GetAssemblies())
                {
                    Type tm = a.GetType("AssetBundles.AssetBundleManager");
                    if (tm == null) continue;
                    System.Reflection.FieldInfo fi = tm.GetField("_loadedAssetBundles", System.Reflection.BindingFlags.Static | System.Reflection.BindingFlags.NonPublic | System.Reflection.BindingFlags.Public);
                    if (fi == null) continue;
                    System.Collections.IDictionary d = fi.GetValue(null) as System.Collections.IDictionary;
                    if (d == null) continue;
                    foreach (object lab in d.Values)
                    {
                        System.Reflection.FieldInfo bf = lab.GetType().GetField("m_AssetBundle");
                        AssetBundle ab = bf != null ? bf.GetValue(lab) as AssetBundle : null;
                        if (ab == null) continue;
                        Font f = ab.LoadAsset<Font>(name);
                        if (f != null) return f;
                    }
                }
            }
            catch (Exception e) { VietnamesePlugin.Log.LogWarning("BundleFont " + name + ": " + e.Message); }
            return null;
        }

        static void SwapTexts()
        {
            EnsureTextFonts();
            if (textRegular == null || textBold == null) return;
            foreach (Text t in Resources.FindObjectsOfTypeAll<Text>())
            {
                if (t == null) continue;
                Font f = t.font;
                if (f == textRegular || f == textBold) continue;
                int id = t.GetInstanceID();
                if (!textOrig.ContainsKey(id)) textOrig[id] = f;
                bool isBold = (f != null && (f.name.IndexOf("Bold", StringComparison.OrdinalIgnoreCase) >= 0 || f.name.StartsWith("Bungee"))) || t.fontStyle == FontStyle.Bold || t.fontStyle == FontStyle.BoldAndItalic;
                t.font = isBold ? textBold : textRegular;
            }
        }

        static void RestoreTexts()
        {
            if (textOrig.Count == 0) return;
            foreach (Text t in Resources.FindObjectsOfTypeAll<Text>())
            {
                Font f;
                if (t != null && textOrig.TryGetValue(t.GetInstanceID(), out f)) t.font = f;
            }
            textOrig.Clear();
        }

        // Called twice a second by the plugin.
        public static void Tick()
        {
            try
            {
                if (VietnamesePlugin.IsVi()) ApplyAll(true);
                else if (applied || textOrig.Count > 0) RevertAll();
            }
            catch (Exception e) { VietnamesePlugin.Log.LogError("fonts tick: " + e); }
        }
    }
}
