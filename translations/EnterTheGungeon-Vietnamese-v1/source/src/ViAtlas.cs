// One Vietnamese bitmap font (rendered offline from the shipped OFL TTF: font.png + font.json) for all Daikon Forge text.
// Like the game's own alternate-language fonts, the font has its own atlas texture and labels switch to it while Vietnamese
// is active. Sprites that text needs (coin, key, backgrounds ...) are copied on demand from the label's original atlas.
using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using HarmonyLib;
using UnityEngine;

namespace EtGVietnamese
{
    static class ViAtlas
    {
        public const int W = 1024, H = 1024;
        public static dfAtlas Atlas;
        public static dfFont Font;
        static Texture2D tex;
        static int glyphH;
        static List<dfAtlas> sources = new List<dfAtlas>();
        static Dictionary<dfAtlas, Texture2D> readable = new Dictionary<dfAtlas, Texture2D>();
        static HashSet<string> misses = new HashSet<string>();
        static FieldInfo fItems = AccessTools.Field(typeof(dfAtlas), "items");
        static FieldInfo fMaterial = AccessTools.Field(typeof(dfAtlas), "material");
        static int curX, curY, rowH;
        static bool tried;

        public static bool IsVi(dfFontBase f) { return Font != null && ReferenceEquals(f, Font); }

        public static void AddSource(dfAtlas a)
        {
            if (a == null || ReferenceEquals(a, Atlas) || sources.Contains(a)) return;
            sources.Add(a);
        }

        // Build on first use; 'sourceAtlas' is the atlas of the label that asks (material/shader template).
        public static dfFont Get(dfAtlas sourceAtlas)
        {
            AddSource(sourceAtlas);
            if (Font != null) return Font;
            if (tried || sourceAtlas == null) return null;
            tried = true;
            try
            {
                string png = Path.Combine(VietnamesePlugin.Dir, "font.png"), js = Path.Combine(VietnamesePlugin.Dir, "font.json");
                FontMetrics m = FontMetrics.Load(js);
                Texture2D sheet = new Texture2D(2, 2, TextureFormat.RGBA32, false);
                sheet.LoadImage(File.ReadAllBytes(png));
                glyphH = sheet.height;
                tex = new Texture2D(W, H, TextureFormat.RGBA32, false);
                tex.filterMode = FilterMode.Point;
                tex.wrapMode = TextureWrapMode.Clamp;
                tex.SetPixels32(new Color32[W * H]);
                tex.SetPixels32(0, H - sheet.height, sheet.width, sheet.height, sheet.GetPixels32());
                tex.Apply(false);
                curX = 0; curY = 0; rowH = 0;

                Material mat = new Material(sourceAtlas.Material);
                mat.mainTexture = tex;
                GameObject go = new GameObject("EtGViFont");
                UnityEngine.Object.DontDestroyOnLoad(go);
                dfAtlas atlas = go.AddComponent<dfAtlas>();
                fMaterial.SetValue(atlas, mat);
                List<dfAtlas.ItemInfo> items = new List<dfAtlas.ItemInfo>();
                dfAtlas.ItemInfo it = new dfAtlas.ItemInfo();
                it.name = "etgvi_font";
                it.region = new Rect(0f, 1f - (float)sheet.height / H, (float)sheet.width / W, (float)sheet.height / H);
                it.sizeInPixels = new Vector2(sheet.width, sheet.height);
                items.Add(it);
                fItems.SetValue(atlas, items);
                atlas.RebuildIndexes();
                Atlas = atlas;

                dfFont font = go.AddComponent<dfFont>();
                SetF(font, "atlas", atlas);
                SetF(font, "sprite", "etgvi_font");
                SetF(font, "face", "EtGVi");
                SetF(font, "size", 16);              // same nominal size as the game's 16 px fonts: TextScale stays as designed
                SetF(font, "lineHeight", m.LineHeight);
                SetF(font, "padding", new int[4]);
                SetF(font, "spacing", new int[] { 1, 1 });
                font.Glyphs.Clear();
                foreach (int[] g in m.Glyphs)
                {
                    dfFont.GlyphDefinition d = new dfFont.GlyphDefinition();
                    d.id = g[0]; d.x = g[1]; d.y = g[2]; d.width = g[3]; d.height = g[4]; d.xoffset = g[5]; d.yoffset = g[6]; d.xadvance = g[7];
                    font.Glyphs.Add(d);
                }
                font.Glyphs.Sort();
                font.OnEnable();
                Font = font;
                VietnamesePlugin.Log.LogInfo("font: bitmap atlas " + W + "x" + H + ", glyphs=" + m.Glyphs.Count + ", lineHeight=" + m.LineHeight + ", template shader=" + mat.shader.name);
            }
            catch (Exception e) { VietnamesePlugin.Log.LogError("font: " + e); }
            return Font;
        }

        static void SetF(object o, string field, object v)
        {
            FieldInfo f = AccessTools.Field(o.GetType(), field);
            if (f == null) throw new Exception("field " + field + " not found on " + o.GetType().Name);
            f.SetValue(o, v);
        }

        static Texture2D Readable(dfAtlas src)
        {
            Texture2D t;
            if (readable.TryGetValue(src, out t)) return t;
            Texture st = src.Texture;
            RenderTexture rt = RenderTexture.GetTemporary(st.width, st.height, 0, RenderTextureFormat.ARGB32);
            Graphics.Blit(st, rt);
            RenderTexture prev = RenderTexture.active;
            RenderTexture.active = rt;
            t = new Texture2D(st.width, st.height, TextureFormat.RGBA32, false);
            t.ReadPixels(new Rect(0, 0, st.width, st.height), 0, 0);
            t.Apply(false);
            RenderTexture.active = prev;
            RenderTexture.ReleaseTemporary(rt);
            readable[src] = t;
            return t;
        }

        // Called when a sprite name is not in the Vietnamese atlas: copy it from the first source atlas that has it.
        public static dfAtlas.ItemInfo Lazy(string key)
        {
            if (Atlas == null || misses.Contains(key)) return null;
            try
            {
                for (int i = 0; i < sources.Count; i++)
                {
                    dfAtlas.ItemInfo s = sources[i][key];
                    if (s == null) continue;
                    Texture2D rt = Readable(sources[i]);
                    int sx = Mathf.RoundToInt(s.region.x * rt.width), sy = Mathf.RoundToInt(s.region.y * rt.height);
                    int sw = Mathf.RoundToInt(s.region.width * rt.width), sh = Mathf.RoundToInt(s.region.height * rt.height);
                    if (sw <= 0 || sh <= 0) break;
                    if (curX + sw > W) { curX = 0; curY += rowH + 1; rowH = 0; }
                    if (curY + sh > H - glyphH - 1) { VietnamesePlugin.Log.LogWarning("font atlas full, sprite '" + key + "' not copied"); break; }
                    tex.SetPixels32(curX, curY, sw, sh, SubPixels(rt, sx, sy, sw, sh));
                    tex.Apply(false);
                    dfAtlas.ItemInfo n = new dfAtlas.ItemInfo();
                    n.name = key;
                    n.region = new Rect((float)curX / W, (float)curY / H, (float)sw / W, (float)sh / H);
                    n.border = s.border;
                    n.rotated = s.rotated;
                    n.sizeInPixels = s.sizeInPixels;
                    curX += sw + 1; rowH = Mathf.Max(rowH, sh);
                    ((List<dfAtlas.ItemInfo>)fItems.GetValue(Atlas)).Add(n);
                    Atlas.RebuildIndexes();
                    return n;
                }
            }
            catch (Exception e) { VietnamesePlugin.Log.LogError("sprite copy '" + key + "': " + e.Message); }
            misses.Add(key);
            return null;
        }

        static Color32[] SubPixels(Texture2D t, int x, int y, int w, int h)
        {
            return ToC32(t.GetPixels(x, y, w, h));
        }
        static Color32[] ToC32(Color[] c)
        {
            Color32[] r = new Color32[c.Length];
            for (int i = 0; i < c.Length; i++) r[i] = c[i];
            return r;
        }
    }
}
