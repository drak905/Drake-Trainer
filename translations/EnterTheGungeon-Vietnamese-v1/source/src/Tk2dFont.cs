// Vietnamese font for tk2dTextMesh (NPC dialogue boxes, world text), built from the same atlas as the Daikon Forge font.
using System;
using System.Collections.Generic;
using System.IO;
using UnityEngine;

namespace EtGVietnamese
{
    static class ViTk2d
    {
        static tk2dFontData data;
        static bool tried;
        const float Unit = 1f / 16f; // the game draws 16 px per world unit

        public static tk2dFontData Get()
        {
            if (data != null) return data;
            if (tried) return null;
            tried = true;
            try
            {
                string id = Environment.GetEnvironmentVariable("ETGVI_TK2D");
                if (string.IsNullOrEmpty(id)) id = "font";
                string png = Path.Combine(VietnamesePlugin.Dir, id + ".png"), js = Path.Combine(VietnamesePlugin.Dir, id + ".json");
                if (!File.Exists(png) || !File.Exists(js)) { VietnamesePlugin.Log.LogWarning("tk2d font: " + id + ".png/json missing"); return null; }
                FontMetrics m = FontMetrics.Load(js);
                Texture2D tex = new Texture2D(2, 2, TextureFormat.RGBA32, false);
                tex.LoadImage(File.ReadAllBytes(png));
                tex.filterMode = FilterMode.Point;
                tex.wrapMode = TextureWrapMode.Clamp;
                tk2dFont tpl = (ResourceCache.Acquire("Alternate Fonts/PixelaCYR_15_TK2D") as GameObject).GetComponent<tk2dFont>();
                Material mat = new Material(tpl.data.material);
                mat.mainTexture = tex;

                GameObject go = new GameObject("EtGViTk2dFont");
                UnityEngine.Object.DontDestroyOnLoad(go);
                tk2dFontData d = go.AddComponent<tk2dFontData>();
                d.version = 2;
                d.lineHeight = m.LineHeight * Unit;
                d.texelSize = new Vector2(Unit, Unit);
                d.material = mat;
                d.needMaterialInstance = false;
                d.hasPlatformData = false;
                d.managedFont = false;
                d.isPacked = false;
                d.premultipliedAlpha = tpl.data.premultipliedAlpha;
                d.textureGradients = false;
                d.gradientCount = 1;
                d.kerning = new tk2dFontKerning[0];
                d.useDictionary = true;
                Dictionary<int, tk2dFontChar> dict = new Dictionary<int, tk2dFontChar>();
                float largest = 0f;
                foreach (int[] g in m.Glyphs)
                {
                    tk2dFontChar c = new tk2dFontChar();
                    float top = (m.LineHeight - g[6]) * Unit;
                    float bottom = (m.LineHeight - (g[6] + g[4])) * Unit;
                    c.p0 = new Vector3(g[5] * Unit, top, 0f);
                    c.p1 = new Vector3((g[5] + g[3]) * Unit, bottom, 0f);
                    c.uv0 = new Vector3((float)g[1] / m.W, 1f - (float)g[2] / m.H, 0f);
                    c.uv1 = new Vector3((float)(g[1] + g[3]) / m.W, 1f - (float)(g[2] + g[4]) / m.H, 0f);
                    c.flipped = false;
                    c.gradientUv = new Vector2[0];
                    c.advance = g[7] * Unit;
                    c.channel = 0;
                    dict[g[0]] = c;
                    if (c.advance > largest) largest = c.advance;
                }
                tk2dFontChar tt;
                if (dict.TryGetValue((int)'T', out tt))
                    VietnamesePlugin.Log.LogInfo("tk2d T: p0=" + tt.p0 + " p1=" + tt.p1 + " uv0=" + tt.uv0 + " uv1=" + tt.uv1 + " adv=" + tt.advance + " tex=" + tex.width + "x" + tex.height + " fmt=" + tex.format + " metrics W,H=" + m.W + "," + m.H + " tplshader=" + tpl.data.material.shader.name + " tplTex=" + (tpl.data.material.mainTexture == null ? "null" : tpl.data.material.mainTexture.width + "x" + tpl.data.material.mainTexture.height));
                // FormatText falls back to char 0 for unknown characters, and reads control characters: give every code below 256 an entry.
                tk2dFontChar space;
                dict.TryGetValue(32, out space);
                for (int ci = 0; ci < 256; ci++)
                {
                    if (dict.ContainsKey(ci)) continue;
                    tk2dFontChar e = new tk2dFontChar();
                    e.p0 = Vector3.zero; e.p1 = Vector3.zero; e.uv0 = Vector3.zero; e.uv1 = Vector3.zero;
                    e.gradientUv = new Vector2[0]; e.flipped = false; e.channel = 0;
                    e.advance = (ci == 160 && space != null) ? space.advance : 0f;
                    dict[ci] = e;
                }
                d.charDict = dict;
                d.SetDictionary(dict);
                d.chars = new tk2dFontChar[0];
                d.largestWidth = largest;
                data = d;
                VietnamesePlugin.Log.LogInfo("tk2d font ready: glyphs=" + dict.Count + " lineHeight=" + d.lineHeight);
            }
            catch (Exception e) { VietnamesePlugin.Log.LogError("tk2d font: " + e); }
            return data;
        }
    }
}
