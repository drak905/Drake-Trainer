// Reader for font.json (metrics of the bitmap atlas rendered offline from the OFL TTF; used for the tk2d dialogue font).
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Text;
using HarmonyLib;
using UnityEngine;

namespace EtGVietnamese
{
    // Tiny JSON reader for the flat font.json written by gen_atlas.py (no external library, net35).
    static class MiniJson
    {
        public static Dictionary<string, object> ParseObject(string s)
        {
            int i = 0; return (Dictionary<string, object>)Val(s, ref i);
        }
        static void Ws(string s, ref int i) { while (i < s.Length && char.IsWhiteSpace(s[i])) i++; }
        static object Val(string s, ref int i)
        {
            Ws(s, ref i);
            char c = s[i];
            if (c == '{')
            {
                i++; Dictionary<string, object> d = new Dictionary<string, object>();
                Ws(s, ref i);
                if (s[i] == '}') { i++; return d; }
                while (true)
                {
                    Ws(s, ref i); string k = (string)Val(s, ref i); Ws(s, ref i); i++; // ':'
                    d[k] = Val(s, ref i); Ws(s, ref i);
                    if (s[i] == ',') { i++; continue; }
                    i++; return d;
                }
            }
            if (c == '[')
            {
                i++; List<object> l = new List<object>();
                Ws(s, ref i);
                if (s[i] == ']') { i++; return l; }
                while (true)
                {
                    l.Add(Val(s, ref i)); Ws(s, ref i);
                    if (s[i] == ',') { i++; continue; }
                    i++; return l;
                }
            }
            if (c == '"')
            {
                i++; StringBuilder sb = new StringBuilder();
                while (s[i] != '"') { if (s[i] == '\\') { i++; } sb.Append(s[i]); i++; }
                i++; return sb.ToString();
            }
            int st = i;
            while (i < s.Length && ",}] \r\n\t".IndexOf(s[i]) < 0) i++;
            return double.Parse(s.Substring(st, i - st), CultureInfo.InvariantCulture);
        }
        public static int I(object o) { return (int)Math.Round((double)o); }
    }

    class FontMetrics
    {
        public int Size, LineHeight, Base, W, H;
        public List<int[]> Glyphs = new List<int[]>(); // id,x,y,w,h,xo,yo,xadv
        public static FontMetrics Load(string jsonPath)
        {
            Dictionary<string, object> d = MiniJson.ParseObject(File.ReadAllText(jsonPath, new UTF8Encoding(false)));
            FontMetrics m = new FontMetrics();
            m.Size = MiniJson.I(d["size"]); m.LineHeight = MiniJson.I(d["lineHeight"]); m.Base = MiniJson.I(d["base"]);
            m.W = MiniJson.I(d["scaleW"]); m.H = MiniJson.I(d["scaleH"]);
            foreach (object o in (List<object>)d["glyphs"])
            {
                Dictionary<string, object> g = (Dictionary<string, object>)o;
                m.Glyphs.Add(new int[] { MiniJson.I(g["id"]), MiniJson.I(g["x"]), MiniJson.I(g["y"]), MiniJson.I(g["w"]), MiniJson.I(g["h"]), MiniJson.I(g["xo"]), MiniJson.I(g["yo"]), MiniJson.I(g["xadv"]) });
            }
            return m;
        }
    }
}
