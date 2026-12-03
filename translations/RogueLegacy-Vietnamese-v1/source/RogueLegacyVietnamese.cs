using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Drawing.Text;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;
using DS2DEngine;
using HarmonyLib;
using Microsoft.Xna.Framework;
using Microsoft.Xna.Framework.Graphics;
using Microsoft.Xna.Framework.Input;

using XnaColor = Microsoft.Xna.Framework.Color;
using XnaRect = Microsoft.Xna.Framework.Rectangle;
using GdiFont = System.Drawing.Font;
using GdiFontStyle = System.Drawing.FontStyle;
using GdiColor = System.Drawing.Color;
using GdiGraphics = System.Drawing.Graphics;

namespace RogueLegacyVietnamese
{
    public static class VietnameseBootstrap
    {
        public static void Init()
        {
            ViPlugin.Initialize();
        }
    }

    public static class ViPlugin
    {
        public const RogueCastle.LanguageType LANG_VI = (RogueCastle.LanguageType)9;

        public static bool Initialized = false;
        public static string GameRootDir;
        public static string ModDir;
        public static string ConfigPath;
        public static string LogPath;

        public static Dictionary<string, string> ViStrings = new Dictionary<string, string>(StringComparer.Ordinal);
        public static HashSet<char> ExtraChars = new HashSet<char>();

        public static SpriteFont ViSmall;
        public static SpriteFont ViRegular;
        public static SpriteFont ViBold;
        public static SpriteFont ViLarge;
        public static bool FontsReady = false;

        public static bool UseVietnamese = true;
        public static RogueCastle.Game CurrentGame;
        public static bool SelfTestRequested;
        public static bool SelfTestCompleted;
        public static bool AutoExitRequested;

        private static int _hookExpected = 0;
        private static int _hookApplied = 0;
        private static int _hookFailed = 0;
        private static double _startTime = -1;
        private static double _titleSettledAt = -1;
        private static int _frameCount = 0;
        private static RogueCastle.LanguageType _savedLangTemp;
        private static bool _suppressSaveSwap = false;

        // Reflection caches
        public static FieldInfo LocaleLangField;
        public static FieldInfo LocaleSpaceField;
        public static FieldInfo LangOptEnumField;
        public static FieldInfo LangOptStoredField;
        public static FieldInfo LangOptTextField;
        public static MethodInfo LangOptUpdateTextMethod;
        public static FieldInfo TextObjFontField;

        public static void Initialize()
        {
            if (Initialized) return;
            Initialized = true;

            try
            {
                string dllPath = typeof(ViPlugin).Assembly.Location;
                ModDir = Path.GetDirectoryName(dllPath);
                string parent = Path.GetDirectoryName(ModDir);
                GameRootDir = (string.Equals(Path.GetFileName(ModDir), "Mods", StringComparison.OrdinalIgnoreCase) && !string.IsNullOrEmpty(parent))
                    ? parent
                    : AppDomain.CurrentDomain.BaseDirectory;
                ConfigPath = Path.Combine(ModDir, "RogueLegacyVietnamese.cfg");
                LogPath = Path.Combine(ModDir, "RogueLegacyVietnamese.log");
                SelfTestRequested = string.Equals(Environment.GetEnvironmentVariable("VI_SELFTEST"), "1", StringComparison.OrdinalIgnoreCase);
                AutoExitRequested = string.Equals(Environment.GetEnvironmentVariable("RL_SELFTEST_AUTOEXIT"), "1", StringComparison.OrdinalIgnoreCase);

                File.WriteAllText(LogPath, "[RogueLegacyVietnamese] Init at " + DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss") +
                    " | GameRoot=" + GameRootDir + " | SelfTest=" + SelfTestRequested + Environment.NewLine);

                LoadEmbeddedStrings();
                LoadUserConfig();
                CacheReflection();
                InstallHarmonyPatches();
                Log("Loaded " + ViStrings.Count + " strings (" + ExtraChars.Count + " unique glyphs) | Hooks: " + _hookApplied + "/" + _hookExpected + " failed=" + _hookFailed);
            }
            catch (Exception ex)
            {
                Log("FATAL Init error: " + ex);
            }
        }

        private static void LoadEmbeddedStrings()
        {
            var asm = typeof(ViPlugin).Assembly;
            string resName = "RogueLegacyVietnamese.vi.tsv";
            using (Stream s = asm.GetManifestResourceStream(resName))
            {
                if (s == null)
                    throw new Exception("Missing embedded resource: " + resName);
                using (StreamReader sr = new StreamReader(s, Encoding.UTF8))
                {
                    string line;
                    while ((line = sr.ReadLine()) != null)
                    {
                        if (line.Length == 0) continue;
                        int tab = line.IndexOf('\t');
                        if (tab <= 0) continue;
                        string key = line.Substring(0, tab);
                        string val = line.Substring(tab + 1).Replace("\\n", "\n");
                        ViStrings[key] = val;
                        for (int i = 0; i < val.Length; i++)
                        {
                            char c = val[i];
                            if (c != '\n' && c != '\r')
                                ExtraChars.Add(c);
                        }
                    }
                }
            }
            string viLabel = "Tiếng Việt";
            for (int i = 0; i < viLabel.Length; i++) ExtraChars.Add(viLabel[i]);
        }

        private static void LoadUserConfig()
        {
            UseVietnamese = true;
            try
            {
                if (File.Exists(ConfigPath))
                {
                    string content = File.ReadAllText(ConfigPath, Encoding.UTF8).Trim();
                    if (content.IndexOf("Language=Vanilla", StringComparison.OrdinalIgnoreCase) >= 0)
                        UseVietnamese = false;
                    else if (content.IndexOf("Language=Vietnamese", StringComparison.OrdinalIgnoreCase) >= 0)
                        UseVietnamese = true;
                }
                else
                {
                    SaveUserConfig(true);
                }
            }
            catch (Exception ex) { Log("LoadConfig warn: " + ex.Message); }
        }

        public static void SaveUserConfig(bool isVi)
        {
            UseVietnamese = isVi;
            try
            {
                File.WriteAllText(ConfigPath, "Language=" + (isVi ? "Vietnamese" : "Vanilla") + Environment.NewLine, Encoding.UTF8);
            }
            catch (Exception ex) { Log("SaveConfig warn: " + ex.Message); }
        }

        private static void CacheReflection()
        {
            Type lbType = typeof(RogueCastle.Game).Assembly.GetType("RogueCastle.LocaleBuilder");
            if (lbType != null)
            {
                LocaleLangField = AccessTools.Field(lbType, "m_languageType");
                LocaleSpaceField = AccessTools.Field(lbType, "SPACE_SEPARATOR");
            }
            LangOptEnumField = AccessTools.Field(typeof(RogueCastle.LanguageOptionsObj), "m_languageType");
            LangOptStoredField = AccessTools.Field(typeof(RogueCastle.LanguageOptionsObj), "m_storedLanguageType");
            LangOptTextField = AccessTools.Field(typeof(RogueCastle.LanguageOptionsObj), "m_toggleText");
            LangOptUpdateTextMethod = AccessTools.Method(typeof(RogueCastle.LanguageOptionsObj), "UpdateText");
            TextObjFontField = AccessTools.Field(typeof(TextObj), "m_font");
        }

        private static void InstallHarmonyPatches()
        {
            var harmony = new Harmony("com.drake.roguelegacy.vietnamese");
            Assembly gameAsm = typeof(RogueCastle.Game).Assembly;
            Type lbType = gameAsm.GetType("RogueCastle.LocaleBuilder");

            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.Game), "LoadAllSpriteFonts"),
                null, new HarmonyMethod(typeof(ViPatches), "Game_LoadAllSpriteFonts_Postfix"));
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.Game), "LoadConfig"),
                null, new HarmonyMethod(typeof(ViPatches), "Game_LoadConfig_Postfix"));
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.Game), "SaveConfig"),
                new HarmonyMethod(typeof(ViPatches), "Game_SaveConfig_Prefix"),
                new HarmonyMethod(typeof(ViPatches), "Game_SaveConfig_Postfix"));
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.Game), "Update", new Type[] { typeof(GameTime) }),
                null, new HarmonyMethod(typeof(ViPatches), "Game_Update_Postfix"));
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.Game), "ChangeBitmapLanguage", new Type[] { typeof(SpriteObj), typeof(string) }),
                new HarmonyMethod(typeof(ViPatches), "Game_ChangeBitmapLanguage_Prefix"), null);

            PatchOne(harmony, AccessTools.Method(lbType, "set_languageType"),
                new HarmonyMethod(typeof(ViPatches), "Locale_SetLanguageType_Prefix"), null);
            PatchOne(harmony, AccessTools.Method(lbType, "getResourceStringCustomFemale", new Type[] { typeof(string), typeof(bool), typeof(bool) }),
                new HarmonyMethod(typeof(ViPatches), "Locale_GetResourceString_Prefix"), null);
            PatchOne(harmony, AccessTools.Method(lbType, "GetLanguageFont", new Type[] { typeof(TextObj) }),
                null, new HarmonyMethod(typeof(ViPatches), "Locale_GetLanguageFont_Postfix"));

            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.LanguageOptionsObj), "UpdateText"),
                new HarmonyMethod(typeof(ViPatches), "LangOpt_UpdateText_Prefix"), null);
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.LanguageOptionsObj), "ChangeLanguageUp"),
                new HarmonyMethod(typeof(ViPatches), "LangOpt_ChangeUp_Prefix"), null);
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.LanguageOptionsObj), "ChangeLanguageDown"),
                new HarmonyMethod(typeof(ViPatches), "LangOpt_ChangeDown_Prefix"), null);
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.LanguageOptionsObj), "HandleConfirm"),
                null, new HarmonyMethod(typeof(ViPatches), "LangOpt_HandleConfirm_Postfix"));

            PatchOne(harmony, AccessTools.Method(typeof(TextObj), "set_Text", new Type[] { typeof(string) }),
                new HarmonyMethod(typeof(ViPatches), "TextObj_SetText_Prefix"), null);
            PatchOne(harmony, AccessTools.Method(typeof(RogueCastle.KeyIconTextObj), "set_Text", new Type[] { typeof(string) }),
                new HarmonyMethod(typeof(ViPatches), "KeyIconTextObj_SetText_Prefix"), null);
        }

        private static void PatchOne(Harmony harmony, MethodBase target, HarmonyMethod prefix, HarmonyMethod postfix)
        {
            _hookExpected++;
            if (target == null)
            {
                _hookFailed++;
                Log("FAIL missing target #" + _hookExpected);
                return;
            }
            try
            {
                harmony.Patch(target, prefix, postfix);
                _hookApplied++;
                Log("OK " + (target.DeclaringType != null ? target.DeclaringType.Name : "?") + "." + target.Name);
            }
            catch (Exception ex)
            {
                _hookFailed++;
                Log("FAIL " + (target.DeclaringType != null ? target.DeclaringType.Name : "?") + "." + target.Name + ": " + ex.Message);
            }
        }

        public static void BuildVietnameseFonts(RogueCastle.Game game)
        {
            if (FontsReady || game == null || game.GraphicsDevice == null) return;
            try
            {
                string regTtf = FindFontPath("NotoSans-Regular.ttf");
                string boldTtf = FindFontPath("NotoSans-Bold.ttf");
                if (string.IsNullOrEmpty(regTtf))
                    throw new Exception("NotoSans-Regular.ttf not found");
                if (string.IsNullOrEmpty(boldTtf))
                    boldTtf = regTtf;

                List<char> charset = BuildCharset();
                GraphicsDevice gd = game.GraphicsDevice;

                ViSmall = ViFontBuilder.BuildSpriteFont(gd, regTtf, 18f, charset, GdiFontStyle.Regular);
                ViRegular = ViFontBuilder.BuildSpriteFont(gd, regTtf, 38f, charset, GdiFontStyle.Regular);
                ViBold = ViFontBuilder.BuildSpriteFont(gd, boldTtf, 46f, charset, GdiFontStyle.Bold);
                ViLarge = ViFontBuilder.BuildSpriteFont(gd, boldTtf, 68f, charset, GdiFontStyle.Bold);

                if (ViSmall != null) SpriteFontArray.SpriteFontList.Add(ViSmall);
                if (ViRegular != null) SpriteFontArray.SpriteFontList.Add(ViRegular);
                if (ViBold != null) SpriteFontArray.SpriteFontList.Add(ViBold);
                if (ViLarge != null) SpriteFontArray.SpriteFontList.Add(ViLarge);

                FontsReady = (ViSmall != null && ViRegular != null && ViBold != null && ViLarge != null);
                Log("Fonts built OK: " + FontsReady + " | Charset count=" + charset.Count +
                    " | ViRegular ls=" + (ViRegular != null ? ViRegular.LineSpacing : 0) +
                    " zero=" + (ViRegular != null ? ViRegular.MeasureString("0").X : 0));
            }
            catch (Exception ex)
            {
                Log("ERROR building Vietnamese fonts: " + ex);
            }
        }

        private static string FindFontPath(string fileName)
        {
            string[] candidates = new string[]
            {
                Path.Combine(ModDir, "RogueLegacyVietnamese\\" + fileName),
                Path.Combine(ModDir, fileName),
                Path.Combine(GameRootDir, "Mods\\RogueLegacyVietnamese\\" + fileName),
                Path.Combine(GameRootDir, "Mods\\" + fileName)
            };
            for (int i = 0; i < candidates.Length; i++)
            {
                if (File.Exists(candidates[i])) return candidates[i];
            }
            return null;
        }

        private static List<char> BuildCharset()
        {
            HashSet<char> set = new HashSet<char>();
            for (int c = 32; c <= 126; c++) set.Add((char)c);
            for (int c = 160; c <= 255; c++) set.Add((char)c);
            foreach (char c in ExtraChars) set.Add(c);
            string extraVi =
                "ÀÁÂÃÈÉÊÌÍÒÓÔÕÙÚÝàáâãèéêìíòóôõùúý" +
                "ĂăĐđĨĩŨũƠơƯư" +
                "ẠạẢảẤấẦầẨẩẪẫẬậẮắẰằẲẳẴẵẶặ" +
                "ẸẹẺẻẼẽẾếỀềỂểỄễỆệ" +
                "ỈỉỊị" +
                "ỌọỎỏỐốỒồỔổỖỗỘộỚớỜờỞởỠỡỢợ" +
                "ỤụỦủỨứỪừỬửỮữỰự" +
                "ỲỳỴỵỶỷỸỹ–—‘’“”…•";
            for (int i = 0; i < extraVi.Length; i++) set.Add(extraVi[i]);
            List<char> list = new List<char>(set);
            list.Sort();
            return list;
        }

        public static bool IsViFont(SpriteFont f)
        {
            return f != null && (f == ViSmall || f == ViRegular || f == ViBold || f == ViLarge);
        }

        public static bool IsNumericOnlyFont(SpriteFont f)
        {
            return f != null && (f == RogueCastle.Game.EnemyLevelFont || f == RogueCastle.Game.PlayerLevelFont || f == RogueCastle.Game.GoldFont);
        }

        public static SpriteFont MapToViFont(SpriteFont def)
        {
            if (!FontsReady) return def;
            if (def == null) return ViRegular;
            if (def == RogueCastle.Game.JunicodeLargeFont) return ViLarge;
            if (def == RogueCastle.Game.PixelArtFontBold) return ViBold;
            if (def == RogueCastle.Game.PixelArtFont || def == RogueCastle.Game.BitFont) return ViSmall;
            return ViRegular;
        }

        public static bool HasUnmappedChar(SpriteFont f, string s)
        {
            if (f == null || string.IsNullOrEmpty(s)) return false;
            var chars = f.Characters;
            for (int i = 0; i < s.Length; i++)
            {
                char c = s[i];
                if (c == '\n' || c == '\r' || c == '\t') continue;
                bool ok = false;
                for (int j = 0; j < chars.Count; j++)
                {
                    if (chars[j] == c) { ok = true; break; }
                }
                if (!ok && !f.DefaultCharacter.HasValue)
                    return true;
            }
            return false;
        }

        public static void EnsureVietnameseFontForTextObj(TextObj obj, string incomingText)
        {
            if (obj == null || !FontsReady) return;
            SpriteFont cur = obj.Font;
            if (cur == null) return;

            bool isViLang = GetCurrentLanguage() == LANG_VI;
            if (IsNumericOnlyFont(cur))
            {
                if (!HasUnmappedChar(cur, incomingText))
                    return;
                // Fallback if a non-digit crept into numeric font
                obj.ChangeFontNoDefault(ViSmall);
                return;
            }

            if (isViLang)
            {
                SpriteFont target = MapToViFont(obj.defaultFont ?? cur);
                if (cur != target)
                    obj.ChangeFontNoDefault(target);
            }
            else if (HasUnmappedChar(cur, incomingText))
            {
                obj.ChangeFontNoDefault(MapToViFont(obj.defaultFont ?? cur));
            }
        }

        public static RogueCastle.LanguageType GetCurrentLanguage()
        {
            if (LocaleLangField != null)
                return (RogueCastle.LanguageType)LocaleLangField.GetValue(null);
            return RogueCastle.LanguageType.English;
        }

        public static void SetCurrentLanguage(RogueCastle.LanguageType lang)
        {
            Type lbType = typeof(RogueCastle.Game).Assembly.GetType("RogueCastle.LocaleBuilder");
            PropertyInfo prop = AccessTools.Property(lbType, "languageType");
            if (prop != null) prop.SetValue(null, lang, null);
        }

        public static void OnSaveConfigPre()
        {
            if (_suppressSaveSwap) return;
            if (GetCurrentLanguage() == LANG_VI)
            {
                _savedLangTemp = LANG_VI;
                _suppressSaveSwap = true;
                if (LocaleLangField != null)
                    LocaleLangField.SetValue(null, RogueCastle.LanguageType.English);
            }
        }

        public static void OnSaveConfigPost()
        {
            if (_suppressSaveSwap && LocaleLangField != null)
            {
                LocaleLangField.SetValue(null, _savedLangTemp);
                _suppressSaveSwap = false;
            }
        }

        public static void HandleGameUpdate(RogueCastle.Game game, GameTime gameTime)
        {
            CurrentGame = game;
            _frameCount++;
            if (_startTime < 0) _startTime = gameTime.TotalGameTime.TotalSeconds;

            if (SelfTestRequested && !SelfTestCompleted)
                TryRunSelfTest(game, gameTime);
        }

        private static void TryRunSelfTest(RogueCastle.Game game, GameTime gameTime)
        {
            if (game == null || RogueCastle.Game.ScreenManager == null || !FontsReady) return;
            var cur = RogueCastle.Game.ScreenManager.CurrentScreen;
            double elapsed = gameTime.TotalGameTime.TotalSeconds - _startTime;

            // Wait until splash screen finishes parsing maps and reaches main game/title
            bool isSplash = cur == null || cur is RogueCastle.CDGSplashScreen || cur is RogueCastle.BlitWorksSplashScreen || cur is RogueCastle.LoadingScreen;
            if (isSplash && elapsed < 10.0) return;

            // Ensure TitleScreen is displayed for clean visual verification if new save pushed straight into tutorial
            if (!(cur is RogueCastle.TitleScreen) && elapsed < 10.0 && cur is RogueCastle.ProceduralLevelScreen)
            {
                SetCurrentLanguage(LANG_VI);
                CallRefreshAllText();
                RogueCastle.Game.ScreenManager.DisplayScreen(3, true);
                return;
            }

            if (cur is RogueCastle.TitleScreen && !RogueCastle.Game.ScreenManager.IsTransitioning)
            {
                if (_titleSettledAt < 0) _titleSettledAt = gameTime.TotalGameTime.TotalSeconds;
                if (gameTime.TotalGameTime.TotalSeconds - _titleSettledAt < 0.85) return;
            }
            else if (elapsed < 10.0)
            {
                return;
            }

            if (_frameCount < 45 || elapsed < 3.0) return;
            SelfTestCompleted = true;

            try
            {
                SetCurrentLanguage(LANG_VI);
                CallRefreshAllText();

                // 1. Verify every string in ViStrings + MeasureString
                int missingGlyphCount = 0;
                int measureFailCount = 0;
                foreach (var kv in ViStrings)
                {
                    if (HasUnmappedChar(ViRegular, kv.Value))
                        missingGlyphCount++;
                    try { ViRegular.MeasureString(kv.Value); }
                    catch { measureFailCount++; }
                }

                // 2. Verify LanguageOptionsObj includes "Tiếng Việt"
                bool dropdownHasVi = false;
                try
                {
                    var optScr = new RogueCastle.OptionsScreen();
                    var langOpt = new RogueCastle.LanguageOptionsObj(optScr);
                    langOpt.Initialize();
                    var setMethod = AccessTools.Method(typeof(RogueCastle.LanguageOptionsObj), "UpdateText");
                    LangOptEnumField.SetValue(langOpt, LANG_VI);
                    setMethod.Invoke(langOpt, null);
                    var tObj = LangOptTextField.GetValue(langOpt) as TextObj;
                    dropdownHasVi = (tObj != null && tObj.Text == "Tiếng Việt");
                    langOpt.Dispose();
                }
                catch (Exception ex) { Log("Dropdown selftest warn: " + ex.Message); }

                string sampleStart = ViStrings.ContainsKey("LOC_ID_TITLE_SCREEN_START") ? ViStrings["LOC_ID_TITLE_SCREEN_START"] : "";
                string sampleSword = ViStrings.ContainsKey("LOC_ID_BLACKSMITH_SCREEN_1") ? ViStrings["LOC_ID_BLACKSMITH_SCREEN_1"] : "";

                // Re-render one clean frame before screenshot
                string shotPath = Path.Combine(GameRootDir, "vi_selftest_title.png");
                CaptureBackBuffer(game.GraphicsDevice, shotPath);

                bool pass = (_hookFailed == 0) && FontsReady && (ViStrings.Count == 1619) && (missingGlyphCount == 0) && (measureFailCount == 0) && dropdownHasVi;

                string json = "{\n" +
                    "  \"status\": \"" + (pass ? "PASS" : "FAIL") + "\",\n" +
                    "  \"hooks_expected\": " + _hookExpected + ",\n" +
                    "  \"hooks_applied\": " + _hookApplied + ",\n" +
                    "  \"hooks_failed\": " + _hookFailed + ",\n" +
                    "  \"strings_loaded\": " + ViStrings.Count + ",\n" +
                    "  \"fonts_ok\": " + (FontsReady ? "true" : "false") + ",\n" +
                    "  \"missing_glyph_count\": " + missingGlyphCount + ",\n" +
                    "  \"measure_string_failures\": " + measureFailCount + ",\n" +
                    "  \"dropdown_has_tieng_viet\": " + (dropdownHasVi ? "true" : "false") + ",\n" +
                    "  \"sample_title_start\": \"" + EscapeJson(sampleStart) + "\",\n" +
                    "  \"screenshot\": \"" + EscapeJson(shotPath) + "\"\n" +
                    "}\n";

                string repPath = Path.Combine(GameRootDir, "vi_selftest_report.json");
                File.WriteAllText(repPath, json, Encoding.UTF8);
                Log("VI SelfTest completed: " + (pass ? "PASS" : "FAIL") + " -> " + repPath);
            }
            catch (Exception ex)
            {
                Log("VI SelfTest ERROR: " + ex);
            }
        }

        public static void CallRefreshAllText()
        {
            Type lbType = typeof(RogueCastle.Game).Assembly.GetType("RogueCastle.LocaleBuilder");
            MethodInfo m = AccessTools.Method(lbType, "RefreshAllText");
            if (m != null) m.Invoke(null, null);
        }

        private static void CaptureBackBuffer(GraphicsDevice gd, string outPath)
        {
            if (gd == null) return;
            var pp = gd.PresentationParameters;
            int w = pp.BackBufferWidth;
            int h = pp.BackBufferHeight;
            if (w <= 0 || h <= 0) return;
            XnaColor[] data = new XnaColor[w * h];
            gd.GetBackBufferData<XnaColor>(data);
            byte[] bgra = new byte[w * h * 4];
            for (int i = 0; i < data.Length; i++)
            {
                int o = i * 4;
                bgra[o + 0] = data[i].B;
                bgra[o + 1] = data[i].G;
                bgra[o + 2] = data[i].R;
                bgra[o + 3] = 255;
            }
            using (Bitmap bmp = new Bitmap(w, h, PixelFormat.Format32bppArgb))
            {
                BitmapData bd = bmp.LockBits(new System.Drawing.Rectangle(0, 0, w, h), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
                Marshal.Copy(bgra, 0, bd.Scan0, bgra.Length);
                bmp.UnlockBits(bd);
                bmp.Save(outPath, ImageFormat.Png);
            }
        }

        private static string EscapeJson(string s)
        {
            return s.Replace("\\", "\\\\").Replace("\"", "\\\"").Replace("\n", "\\n");
        }

        public static void Log(string msg)
        {
            try
            {
                if (!string.IsNullOrEmpty(LogPath))
                    File.AppendAllText(LogPath, "[" + DateTime.Now.ToString("HH:mm:ss") + "] " + msg + Environment.NewLine);
            }
            catch { }
        }
    }

    public static class ViPatches
    {
        public static void Game_LoadAllSpriteFonts_Postfix(RogueCastle.Game __instance)
        {
            ViPlugin.BuildVietnameseFonts(__instance);
        }

        public static void Game_LoadConfig_Postfix()
        {
            if (ViPlugin.UseVietnamese || ViPlugin.SelfTestRequested)
            {
                ViPlugin.SetCurrentLanguage(ViPlugin.LANG_VI);
            }
        }

        public static void Game_SaveConfig_Prefix()
        {
            ViPlugin.OnSaveConfigPre();
        }

        public static void Game_SaveConfig_Postfix()
        {
            ViPlugin.OnSaveConfigPost();
        }

        public static void Game_Update_Postfix(RogueCastle.Game __instance, GameTime gameTime)
        {
            ViPlugin.HandleGameUpdate(__instance, gameTime);
        }

        public static bool Game_ChangeBitmapLanguage_Prefix(SpriteObj sprite, string spriteName)
        {
            if (ViPlugin.GetCurrentLanguage() == ViPlugin.LANG_VI && sprite != null)
            {
                sprite.ChangeSprite(spriteName);
                return false;
            }
            return true;
        }

        public static bool Locale_SetLanguageType_Prefix(RogueCastle.LanguageType value)
        {
            if (value != ViPlugin.LANG_VI)
                return true;

            if (ViPlugin.LocaleLangField != null)
                ViPlugin.LocaleLangField.SetValue(null, ViPlugin.LANG_VI);
            if (ViPlugin.LocaleSpaceField != null)
                ViPlugin.LocaleSpaceField.SetValue(null, " ");

            var ci = new CultureInfo("en-US", false);
            ci.NumberFormat.CurrencyDecimalSeparator = ".";
            Type resType = typeof(RogueCastle.Game).Assembly.GetType("RogueCastle.Resources.LocStrings");
            if (resType != null)
            {
                var p = AccessTools.Property(resType, "Culture");
                if (p != null) p.SetValue(null, ci, null);
            }
            return false;
        }

        public static bool Locale_GetResourceString_Prefix(string stringID, bool isFemale, bool forceMale, ref string __result)
        {
            if (ViPlugin.GetCurrentLanguage() != ViPlugin.LANG_VI)
                return true;
            if (string.IsNullOrEmpty(stringID))
            {
                __result = "";
                return false;
            }

            if (isFemale && !forceMale)
            {
                string fVal;
                if (ViPlugin.ViStrings.TryGetValue(stringID + "_F", out fVal))
                {
                    __result = fVal;
                    return false;
                }
            }
            string val;
            if (ViPlugin.ViStrings.TryGetValue(stringID, out val))
            {
                __result = val;
                return false;
            }
            return true;
        }

        public static void Locale_GetLanguageFont_Postfix(TextObj textObj, ref SpriteFont __result)
        {
            if (ViPlugin.GetCurrentLanguage() != ViPlugin.LANG_VI || !ViPlugin.FontsReady || textObj == null)
                return;
            SpriteFont def = textObj.defaultFont;
            if (ViPlugin.IsNumericOnlyFont(def))
                return;
            __result = ViPlugin.MapToViFont(def);
        }

        public static bool LangOpt_UpdateText_Prefix(RogueCastle.LanguageOptionsObj __instance)
        {
            if (ViPlugin.LangOptEnumField == null || ViPlugin.LangOptTextField == null)
                return true;
            var cur = (RogueCastle.LanguageType)ViPlugin.LangOptEnumField.GetValue(__instance);
            if (cur != ViPlugin.LANG_VI)
                return true;

            var txt = ViPlugin.LangOptTextField.GetValue(__instance) as TextObj;
            if (txt != null)
            {
                if (ViPlugin.FontsReady)
                    txt.ChangeFontNoDefault(ViPlugin.ViRegular);
                txt.Text = "Tiếng Việt";
            }
            return false;
        }

        public static bool LangOpt_ChangeUp_Prefix(RogueCastle.LanguageOptionsObj __instance)
        {
            if (ViPlugin.LangOptEnumField == null || ViPlugin.LangOptUpdateTextMethod == null)
                return true;
            int cur = (int)(RogueCastle.LanguageType)ViPlugin.LangOptEnumField.GetValue(__instance);
            if (cur == 7)
                cur = (int)ViPlugin.LANG_VI;
            else if (cur == (int)ViPlugin.LANG_VI)
                cur = 0;
            else
                cur = (cur + 1 >= 8) ? (int)ViPlugin.LANG_VI : cur + 1;

            ViPlugin.LangOptEnumField.SetValue(__instance, (RogueCastle.LanguageType)cur);
            ViPlugin.LangOptUpdateTextMethod.Invoke(__instance, null);
            return false;
        }

        public static bool LangOpt_ChangeDown_Prefix(RogueCastle.LanguageOptionsObj __instance)
        {
            if (ViPlugin.LangOptEnumField == null || ViPlugin.LangOptUpdateTextMethod == null)
                return true;
            int cur = (int)(RogueCastle.LanguageType)ViPlugin.LangOptEnumField.GetValue(__instance);
            if (cur == 0)
                cur = (int)ViPlugin.LANG_VI;
            else if (cur == (int)ViPlugin.LANG_VI)
                cur = 7;
            else
                cur = cur - 1;

            ViPlugin.LangOptEnumField.SetValue(__instance, (RogueCastle.LanguageType)cur);
            ViPlugin.LangOptUpdateTextMethod.Invoke(__instance, null);
            return false;
        }

        public static void LangOpt_HandleConfirm_Postfix(RogueCastle.LanguageOptionsObj __instance)
        {
            bool isVi = (ViPlugin.GetCurrentLanguage() == ViPlugin.LANG_VI);
            ViPlugin.SaveUserConfig(isVi);
        }

        public static void TextObj_SetText_Prefix(TextObj __instance, string value)
        {
            ViPlugin.EnsureVietnameseFontForTextObj(__instance, value);
        }

        public static void KeyIconTextObj_SetText_Prefix(RogueCastle.KeyIconTextObj __instance, string value)
        {
            ViPlugin.EnsureVietnameseFontForTextObj(__instance, value);
        }
    }

    internal static class ViFontBuilder
    {
        private static readonly ConstructorInfo SpriteFontCtor = typeof(SpriteFont).GetConstructor(
            BindingFlags.Instance | BindingFlags.NonPublic | BindingFlags.Public,
            null,
            new Type[] {
                typeof(Texture2D),
                typeof(List<XnaRect>),
                typeof(List<XnaRect>),
                typeof(List<char>),
                typeof(int),
                typeof(float),
                typeof(List<Vector3>),
                typeof(char?)
            },
            null);

        public static SpriteFont BuildSpriteFont(GraphicsDevice gd, string fontFilePath, float emSizePx, List<char> chars, GdiFontStyle style)
        {
            if (SpriteFontCtor == null || !File.Exists(fontFilePath)) return null;
            PrivateFontCollection pfc = new PrivateFontCollection();
            pfc.AddFontFile(fontFilePath);
            if (pfc.Families.Length == 0) return null;

            using (GdiFont font = new GdiFont(pfc.Families[0], emSizePx, style, GraphicsUnit.Pixel))
            {
                int cellW = (int)Math.Ceiling(emSizePx * 2.2f) + 20;
                int cellH = (int)Math.Ceiling(emSizePx * 2.4f) + 20;
                int padX = 14;
                int padY = (int)Math.Ceiling(emSizePx * 0.50f) + 4;

                List<byte[]> masks = new List<byte[]>(chars.Count);
                List<int> minXs = new List<int>(chars.Count);
                List<int> minYs = new List<int>(chars.Count);
                List<int> gWs = new List<int>(chars.Count);
                List<int> gHs = new List<int>(chars.Count);
                List<float> advs = new List<float>(chars.Count);
                int globalMinY = int.MaxValue;
                int globalMaxY = 0;

                using (Bitmap tmp = new Bitmap(cellW, cellH, PixelFormat.Format32bppArgb))
                using (GdiGraphics gfx = GdiGraphics.FromImage(tmp))
                {
                    gfx.TextRenderingHint = TextRenderingHint.AntiAliasGridFit;
                    gfx.SmoothingMode = SmoothingMode.HighQuality;
                    StringFormat fmt = new StringFormat(StringFormat.GenericTypographic);
                    fmt.FormatFlags |= StringFormatFlags.MeasureTrailingSpaces | StringFormatFlags.NoWrap;

                    for (int i = 0; i < chars.Count; i++)
                    {
                        char ch = chars[i];
                        string s = ch.ToString();
                        float adv = gfx.MeasureString(s, font, new PointF(0f, 0f), fmt).Width;
                        if (adv < 1f) adv = emSizePx * 0.35f;
                        advs.Add(adv);

                        gfx.Clear(GdiColor.Black);
                        gfx.DrawString(s, font, Brushes.White, padX, padY, fmt);

                        BitmapData bd = tmp.LockBits(new System.Drawing.Rectangle(0, 0, cellW, cellH), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
                        byte[] raw = new byte[cellW * cellH * 4];
                        Marshal.Copy(bd.Scan0, raw, 0, raw.Length);
                        tmp.UnlockBits(bd);

                        int minX = cellW, maxX = -1, minY = cellH, maxY = -1;
                        for (int y = 0; y < cellH; y++)
                        {
                            for (int x = 0; x < cellW; x++)
                            {
                                int o = (y * cellW + x) * 4;
                                byte a = Math.Max(raw[o], Math.Max(raw[o + 1], raw[o + 2]));
                                if (a > 2)
                                {
                                    if (x < minX) minX = x;
                                    if (x > maxX) maxX = x;
                                    if (y < minY) minY = y;
                                    if (y > maxY) maxY = y;
                                }
                            }
                        }

                        if (maxX < minX)
                        {
                            minXs.Add(padX);
                            minYs.Add(padY);
                            gWs.Add(1);
                            gHs.Add(1);
                            masks.Add(new byte[1] { 0 });
                        }
                        else
                        {
                            int gw = maxX - minX + 1;
                            int gh = maxY - minY + 1;
                            byte[] m = new byte[gw * gh];
                            for (int y = 0; y < gh; y++)
                            {
                                for (int x = 0; x < gw; x++)
                                {
                                    int o = ((minY + y) * cellW + (minX + x)) * 4;
                                    m[y * gw + x] = Math.Max(raw[o], Math.Max(raw[o + 1], raw[o + 2]));
                                }
                            }
                            if (minY < globalMinY) globalMinY = minY;
                            if (maxY > globalMaxY) globalMaxY = maxY;
                            minXs.Add(minX);
                            minYs.Add(minY);
                            gWs.Add(gw);
                            gHs.Add(gh);
                            masks.Add(m);
                        }
                    }

                    int topAnchor = Math.Min(padY, globalMinY);
                    int lineSpacing = (int)Math.Ceiling(Math.Max(font.GetHeight(gfx), globalMaxY - topAnchor + 2));

                    int atlasW = 1024;
                    int atlasH = 512;
                    List<XnaRect> glyphRects = new List<XnaRect>(chars.Count);
                    List<XnaRect> cropRects = new List<XnaRect>(chars.Count);
                    List<Vector3> kernings = new List<Vector3>(chars.Count);

                    int curX = 2, curY = 2, rowH = 0;
                    for (int i = 0; i < chars.Count; i++)
                    {
                        int gw = gWs[i];
                        int gh = gHs[i];
                        if (curX + gw + 2 >= atlasW)
                        {
                            curX = 2;
                            curY += rowH + 2;
                            rowH = 0;
                        }
                        while (curY + gh + 2 >= atlasH)
                            atlasH *= 2;

                        glyphRects.Add(new XnaRect(curX, curY, gw, gh));
                        int offX = minXs[i] - padX;
                        cropRects.Add(new XnaRect(offX < 0 ? offX : 0, minYs[i] - topAnchor, 0, lineSpacing));
                        float lb = offX > 0 ? offX : 0f;
                        float rb = Math.Max(0f, advs[i] - (minXs[i] - padX) - gw);
                        kernings.Add(new Vector3(lb, (float)gw, rb));

                        curX += gw + 2;
                        if (gh > rowH) rowH = gh;
                    }

                    XnaColor[] texData = new XnaColor[atlasW * atlasH];
                    for (int i = 0; i < chars.Count; i++)
                    {
                        XnaRect r = glyphRects[i];
                        byte[] m = masks[i];
                        for (int y = 0; y < r.Height; y++)
                        {
                            for (int x = 0; x < r.Width; x++)
                            {
                                byte a = m[y * r.Width + x];
                                if (a > 0)
                                    texData[(r.Y + y) * atlasW + (r.X + x)] = new XnaColor((int)a, (int)a, (int)a, (int)a);
                            }
                        }
                    }

                    Texture2D tex = new Texture2D(gd, atlasW, atlasH, false, SurfaceFormat.Color);
                    tex.SetData(texData);
                    pfc.Dispose();

                    return (SpriteFont)SpriteFontCtor.Invoke(new object[] {
                        tex, glyphRects, cropRects, chars, lineSpacing, 0f, kernings, (char?)'?'
                    });
                }
            }
        }
    }
}
