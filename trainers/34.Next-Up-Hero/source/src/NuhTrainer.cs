// Next Up Hero offline trainer v1 (BepInEx 5 + Harmony). Game: Unity 2017.1.3 Mono, v1.0.5.
// Every feature works ONLY in the game's own offline mode (PhotonNetwork.offlineMode and PlayFabManager.offlineModeActive).
// Online: the menu shows "online: trainer off" and nothing is changed.
// shortcut: no mouse clicks on the menu (hotkeys only); upgrade if a clickable menu is wanted.
using System;
using System.Collections;
using System.Collections.Generic;
using System.Reflection;
using BepInEx;
using BepInEx.Configuration;
using Common.BroadcastEventSystem;
using HarmonyLib;
using UnityEngine;

namespace NuhTrainerNs
{
    [BepInPlugin("com.drake.nuh.trainer", "Next Up Hero Trainer", "1.0.0")]
    public class NuhTrainer : BaseUnityPlugin
    {
        // ---- state ----
        internal static NuhTrainer I;
        internal static bool God, UnlTokens, UnlDash, Speed, Markers, Wide, OneHit;
        static bool menuOn = true, vi = true;
        static ConfigEntry<int> cfgTokens;
        static ConfigEntry<float> cfgSpeed, cfgWide;
        static ConfigEntry<bool> cfgMenu;
        static ConfigEntry<string> cfgLang;
        static string lastMsg = ""; static float lastMsgT;
        static int godBlocked, oneHitCount;
        static int floorPrestige, floorGrand;
        static bool wideApplied;
        static float lastOfflineT = -10f;
        static float nextTokenCheck, nextMarkerScan;
        static List<MarkerInfo> markers = new List<MarkerInfo>();
        static Texture2D white;

        struct MarkerInfo { public Transform t; public string kind; public Color c; }

        // ---- guard (D1): offline only ----
        internal static bool Active
        {
            get
            {
                try
                {
                    var pf = PlayFabManager.Instance;
                    return PhotonNetwork.offlineMode && pf != null && pf.offlineModeActive && !pf.ServerExists;
                }
                catch (Exception) { return false; }
            }
        }

        void Awake()
        {
            I = this;
            cfgTokens = Config.Bind<int>("Trainer", "TokensPerPress", 1000, "Amount of Prestige and Grand tokens added by F3 (offline only)");
            cfgSpeed = Config.Bind<float>("Trainer", "SpeedFactor", 2f, "Move speed factor for F6");
            cfgWide = Config.Bind<float>("Trainer", "WideCameraZoom", 75f, "Orthographic size for the wide camera (game default 30)");
            cfgMenu = Config.Bind<bool>("Trainer", "ShowMenuAtStart", true, "Show the overlay menu at start (F9 toggles)");
            cfgLang = Config.Bind<string>("Trainer", "MenuLanguage", "vi", "vi or en (Shift+F9 switches)");
            menuOn = cfgMenu.Value; vi = cfgLang.Value != "en";
            try
            {
                var h = new Harmony("com.drake.nuh.trainer");
                Patch(h, typeof(HeroHealthComponent), "ChangeHealth", "GodPre", true);
                Patch(h, typeof(EnemyHealthComponent), "ChangeHealth", "OneHitPre", true);
                Patch(h, typeof(BossHealthComponent), "ChangeHealth", "OneHitPre", true);
                Patch(h, typeof(TurretBossHealth), "ChangeHealth", "OneHitPre", true);
                Patch(h, typeof(HeroController), "get_CurrentModifiedSpeed", "SpeedPost", false);
                Patch(h, typeof(HUD), "IsDashAvailable", "DashAvailPost", false);
                Patch(h, typeof(HUD), "DashUsed", "DashUsedPre", true);
                Patch(h, typeof(TitleScreenUI), "OnStart", "OnStartPre", true);
                Logger.LogInfo("NuhTrainer 1.0.0 loaded; patches ok");
            }
            catch (Exception e) { Logger.LogError("patch failed: " + e); }
        }

        void Patch(Harmony h, Type t, string method, string patchName, bool prefix)
        {
            var m = t.GetMethod(method, BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.DeclaredOnly);
            if (m == null) { Logger.LogError("method not found: " + t.Name + "." + method); return; }
            var p = new HarmonyMethod(typeof(NuhTrainer).GetMethod(patchName, BindingFlags.Static | BindingFlags.NonPublic | BindingFlags.Public));
            if (prefix) h.Patch(m, p, null); else h.Patch(m, null, p);
        }

        // ---- patches ----
        static bool GodPre(int healthChange)
        {
            if (God && Active && healthChange < 0)
            {
                godBlocked++;
                if (godBlocked <= 40 || godBlocked % 50 == 0) I.Logger.LogInfo("god: blocked " + (-healthChange) + " damage (#" + godBlocked + ")");
                return false;
            }
            return true;
        }
        static void OneHitPre(HealthComponent __instance, ref int healthChange)
        {
            if (OneHit && Active && healthChange < 0)
            {
                int old = healthChange;
                healthChange = -(__instance.currentHealth + __instance.buffHealth + 1);
                oneHitCount++;
                if (oneHitCount <= 40) I.Logger.LogInfo("one-hit: " + old + " -> " + healthChange + " on " + __instance.name);
            }
        }
        static void SpeedPost(ref float __result)
        {
            if (Speed && Active) __result *= cfgSpeed.Value;
        }
        static void DashAvailPost(ref bool __result)
        {
            if (UnlDash && Active) __result = true;
        }
        static int dashKept;
        static bool DashUsedPre()
        {
            if (UnlDash && Active) { dashKept++; if (dashKept <= 20) I.Logger.LogInfo("dash: meter kept full (#" + dashKept + ")"); return false; }
            return true;
        }

        // ---- helpers ----
        static HeroController LocalHero()
        {
            var go = GameObject.FindGameObjectWithTag("Player");
            return go != null ? go.GetComponent<HeroController>() : null;
        }
        static void Msg(string en, string vn)
        {
            lastMsg = vi ? vn : en; lastMsgT = Time.realtimeSinceStartup;
            I.Logger.LogInfo("msg: " + en);
        }
        static string T(string en, string vn) { return vi ? vn : en; }

        static void Toggle(ref bool flag, string en, string vn)
        {
            flag = !flag;
            I.Logger.LogInfo("toggle " + en + " = " + flag + " (active=" + Active + ")");
            Msg(en + (flag ? ": ON" : ": OFF"), vn + (flag ? ": BẬT" : ": TẮT"));
        }

        // ---- per-frame ----
        void Update()
        {
            bool shift = Input.GetKey(KeyCode.LeftShift) || Input.GetKey(KeyCode.RightShift);
            for (int n = 1; n <= 12; n++)
                if (Input.GetKeyDown((KeyCode)((int)KeyCode.F1 + n - 1))) Press(n == 9 && shift ? 90 : n);
            if (!Active) { RestoreCamera(); return; }

            if (UnlTokens && Time.realtimeSinceStartup > nextTokenCheck) { nextTokenCheck = Time.realtimeSinceStartup + 0.2f; HoldTokens(); }
            if (Wide) ApplyWide(); else RestoreCamera();
            if (Markers && Time.realtimeSinceStartup > nextMarkerScan) { nextMarkerScan = Time.realtimeSinceStartup + 0.5f; ScanMarkers(); }
        }

        // One entry point per F-key (n = 1..12, F9 is the menu key and is handled in Update). The test helper calls this too.
        internal static void Press(int n)
        {
            I.Logger.LogInfo("key F" + (n == 90 ? "9 (Shift)" : n.ToString()));
            if (n == 9) { menuOn = !menuOn; I.Logger.LogInfo("menu visible = " + menuOn); return; }
            if (n == 90) { vi = !vi; I.Logger.LogInfo("menu language = " + (vi ? "vi" : "en")); return; }
            if (n == 12) { GoOffline(); return; }
            if (!Active)
            {
                I.Logger.LogInfo("key ignored: online or not offline yet (trainer off)");
                Msg("Online: trainer off (F12 = offline)", "Online: trainer tắt (F12 = offline)");
                return;
            }
            switch (n)
            {
                case 1: Toggle(ref God, "God mode", "Bất tử"); break;
                case 2: Heal(); break;
                case 3: AddTokens(); break;
                case 4: Toggle(ref UnlTokens, "Unlimited tokens", "Token không giảm"); floorPrestige = StatsManager.Instance.PrestigeCoins; floorGrand = StatsManager.Instance.GrandCoins; break;
                case 5: Toggle(ref UnlDash, "Unlimited dash", "Lướt vô hạn"); break;
                case 6: Toggle(ref Speed, "Move speed x" + cfgSpeed.Value, "Tốc độ chạy x" + cfgSpeed.Value); break;
                case 7: Toggle(ref Markers, "Pickup markers", "Đánh dấu vật phẩm"); break;
                case 8: Toggle(ref Wide, "Wide camera", "Camera rộng"); break;
                case 10: Toggle(ref OneHit, "One-hit kill", "Diệt 1 đòn"); break;
                case 11: UnlockItems(); break;
            }
        }

        // ---- title screen: enter the game's own offline mode (no server call) ----
        // Click-to-start on the title screen: without Epic launcher credentials the game's online login can only fail,
        // so the click goes offline instead and no server is contacted. With launcher credentials the game's own flow runs.
        static bool OnStartPre()
        {
            try
            {
                var pf = PlayFabManager.Instance;
                bool noId = pf == null || string.IsNullOrEmpty(pf.EpicStoreAccountId);
                if (Active || noId || Input.GetKey(KeyCode.F12))
                {
                    I.Logger.LogInfo("start: going offline instead of online login (noEpicId=" + noId + ", active=" + Active + ")");
                    GoOffline(true);
                    return false;
                }
                I.Logger.LogInfo("start: Epic credentials present, game's own online flow runs (trainer off)");
            }
            catch (Exception e) { I.Logger.LogError("OnStartPre: " + e); }
            return true;
        }

        static void GoOffline() { GoOffline(false); }
        static void GoOffline(bool force)
        {
            try
            {
                if (Active && !force) { Msg("Already offline", "Đã ở chế độ offline"); return; }
                if (Time.realtimeSinceStartup - lastOfflineT < 1.5f) return;
                lastOfflineT = Time.realtimeSinceStartup;
                var ui = UnityEngine.Object.FindObjectOfType<TitleScreenUI>();
                if (ui == null) { Msg("Open the title screen first", "Hãy ở màn hình tiêu đề"); I.Logger.LogInfo("offline: no TitleScreenUI"); return; }
                var m = typeof(TitleScreenUI).GetMethod("StartOfflineConnectionRoutine", BindingFlags.Instance | BindingFlags.NonPublic | BindingFlags.Public);
                ui.StopAllCoroutines();
                ui.StartCoroutine((IEnumerator)m.Invoke(ui, null));
                I.Logger.LogInfo("offline: started the game's own offline connection routine");
                Msg("Going offline...", "Đang vào chế độ offline...");
            }
            catch (Exception e) { I.Logger.LogError("offline failed: " + e); }
        }

        // ---- features ----
        static void Heal()
        {
            var hero = LocalHero();
            if (hero == null || hero.HealthComponent == null) { Msg("No hero in the level", "Chưa có nhân vật"); return; }
            var hc = hero.HealthComponent;
            int before = hc.currentHealth;
            var add = typeof(HealthComponent).GetMethod("AddHealth", BindingFlags.Instance | BindingFlags.NonPublic | BindingFlags.Public);
            add.Invoke(hc, new object[] { hc.MaxHealth });
            I.Logger.LogInfo("heal: " + before + " -> " + hc.currentHealth + " / " + hc.MaxHealth);
            Msg("Healed " + before + " -> " + hc.currentHealth, "Hồi máu " + before + " -> " + hc.currentHealth);
        }

        static void AddTokens()
        {
            var sm = StatsManager.Instance;
            if (sm == null) return;
            int n = cfgTokens.Value; var hero = LocalHero();
            int p0 = sm.PrestigeCoins, g0 = sm.GrandCoins;
            EventManager.Instance.Fire(new CollectibleEvent(Collectible.CollectableType.TokenPrestige, n, hero));
            EventManager.Instance.Fire(new CollectibleEvent(Collectible.CollectableType.TokenGrand, n, hero));
            floorPrestige = sm.PrestigeCoins; floorGrand = sm.GrandCoins;
            I.Logger.LogInfo("tokens: prestige " + p0 + " -> " + sm.PrestigeCoins + ", grand " + g0 + " -> " + sm.GrandCoins);
            Msg("+" + n + " tokens", "+" + n + " token");
        }

        static void HoldTokens()
        {
            var sm = StatsManager.Instance; if (sm == null) return;
            int p = sm.PrestigeCoins, g = sm.GrandCoins;
            if (p < floorPrestige) { EventManager.Instance.Fire(new CollectibleEvent(Collectible.CollectableType.TokenPrestige, floorPrestige - p, null)); I.Logger.LogInfo("unlimited tokens: prestige restored " + p + " -> " + sm.PrestigeCoins); }
            else floorPrestige = p;
            if (g < floorGrand) { EventManager.Instance.Fire(new CollectibleEvent(Collectible.CollectableType.TokenGrand, floorGrand - g, null)); I.Logger.LogInfo("unlimited tokens: grand restored " + g + " -> " + sm.GrandCoins); }
            else floorGrand = g;
        }

        // D2: items are unlocked in the offline save only, through the game's own offline SaveEquipment path
        static void UnlockItems()
        {
            try
            {
                var dm = DataManager.Instance;
                var f = typeof(DataManager).GetField("_equipmentData", BindingFlags.Instance | BindingFlags.NonPublic);
                var dict = (IDictionary)f.GetValue(dm);
                var sm = StatsManager.Instance;
                int before = CountItems(sm);
                var ids = new List<string>();
                foreach (object k in dict.Keys) ids.Add((string)k);
                foreach (string id in ids) { if (!string.IsNullOrEmpty(id)) sm.SaveEquipment(id); }
                int after = CountItems(sm);
                I.Logger.LogInfo("items: unlocked " + before + " -> " + after + " of " + ids.Count + " equipment ids");
                Msg("Items unlocked " + before + " -> " + after, "Mở khóa vật phẩm " + before + " -> " + after);
            }
            catch (Exception e) { I.Logger.LogError("unlock items failed: " + e); }
        }
        static int CountItems(StatsManager sm)
        {
            int n = 0;
            foreach (string fn in new string[] { "_attackItems", "_defenseItems", "_accessoryItems" })
            {
                var f = typeof(StatsManager).GetField(fn, BindingFlags.Instance | BindingFlags.NonPublic);
                var c = f.GetValue(sm) as IEnumerable; if (c != null) foreach (object o in c) n++;
            }
            return n;
        }

        // D3: no map in this game; wide camera + pickup markers are the closest match
        static void ApplyWide()
        {
            var cf = CameraFollow.Instance; if (cf == null) return;
            cf.targetZoom = cfgWide.Value;
            cf.ChangeZoomLevel(cfgWide.Value);
            wideApplied = true;
        }
        static void RestoreCamera()
        {
            if (!wideApplied) return;
            wideApplied = false;
            var cf = CameraFollow.Instance; if (cf == null) return;
            cf.targetZoom = cf.minZoom; cf.ChangeZoomLevel(cf.minZoom);
        }

        static void ScanMarkers()
        {
            markers.Clear();
            foreach (var c in UnityEngine.Object.FindObjectsOfType<Collectible>())
            {
                if (c == null || !c.gameObject.activeInHierarchy) continue;
                var info = new MarkerInfo(); info.t = c.transform;
                if (c is EquipmentCollectible) { info.kind = T("ITEM", "VẬT PHẨM"); info.c = new Color(1f, 0.85f, 0.1f); }
                else { info.kind = T("token", "token"); info.c = new Color(0.4f, 1f, 1f); }
                markers.Add(info);
                if (markers.Count > 250) return;
            }
            foreach (var ch in UnityEngine.Object.FindObjectsOfType<CollectibleChest>())
            {
                if (ch == null || !ch.gameObject.activeInHierarchy) continue;
                var info = new MarkerInfo(); info.t = ch.transform; info.kind = T("CHEST", "RƯƠNG"); info.c = new Color(1f, 0.5f, 0.1f);
                markers.Add(info);
            }
        }

        // ---- overlay ----
        void OnGUI()
        {
            if (white == null) { white = new Texture2D(1, 1); white.SetPixel(0, 0, Color.white); white.Apply(); }
            float s = Mathf.Max(0.8f, Screen.height / 720f);
            if (Markers && Active && UnityEngine.Event.current.type == EventType.Repaint) DrawMarkers(s);
            if (!menuOn) return;
            var lines = new List<string>();
            bool on = Active;
            lines.Add("NEXT UP HERO TRAINER v1");
            lines.Add(on ? T("OFFLINE: trainer on", "OFFLINE: trainer bật") : T("ONLINE / not offline: trainer off", "ONLINE / chưa offline: trainer tắt"));
            if (!on) lines.Add(T("[F12] go offline (title screen)", "[F12] vào chế độ offline (màn hình tiêu đề)"));
            lines.Add(Row("F1", T("God mode", "Bất tử"), God));
            lines.Add("[F2] " + T("Heal", "Hồi đầy máu"));
            lines.Add("[F3] " + T("Add tokens +", "Thêm token +") + cfgTokens.Value);
            lines.Add(Row("F4", T("Unlimited tokens", "Token không giảm"), UnlTokens));
            lines.Add(Row("F5", T("Unlimited dash", "Lướt vô hạn"), UnlDash));
            lines.Add(Row("F6", T("Move speed x", "Tốc độ chạy x") + cfgSpeed.Value, Speed));
            lines.Add(Row("F7", T("Pickup markers", "Đánh dấu vật phẩm"), Markers));
            lines.Add(Row("F8", T("Wide camera", "Camera rộng"), Wide));
            lines.Add(Row("F10", T("One-hit kill", "Diệt 1 đòn"), OneHit));
            lines.Add("[F11] " + T("Unlock all items", "Mở khóa mọi vật phẩm"));
            lines.Add("[F9] " + T("menu  (Shift+F9 language)", "menu  (Shift+F9 đổi ngôn ngữ)"));
            if (lastMsg.Length > 0 && Time.realtimeSinceStartup - lastMsgT < 6f) lines.Add("> " + lastMsg);

            var style = new GUIStyle(GUI.skin.label); style.fontSize = Mathf.RoundToInt(14 * s); style.normal.textColor = Color.white;
            style.richText = false; style.wordWrap = false;
            float lh = 22f * s; float w = 400f * s; float h = lh * lines.Count + 10f * s;
            float x = 8f * s, y = 120f * s;
            GUI.color = new Color(0f, 0f, 0f, 0.62f); GUI.DrawTexture(new Rect(x - 4, y - 4, w, h), white); GUI.color = Color.white;
            for (int i = 0; i < lines.Count; i++)
            {
                string ln = lines[i];
                style.normal.textColor = i == 1 ? (on ? new Color(0.4f, 1f, 0.4f) : new Color(1f, 0.5f, 0.4f)) : (ln.IndexOf(": ON") >= 0 || ln.IndexOf(": BẬT") >= 0 ? new Color(0.4f, 1f, 0.4f) : (i == 0 ? new Color(1f, 0.9f, 0.3f) : Color.white));
                GUI.Label(new Rect(x, y + i * lh, w, lh), ln, style);
            }
        }
        static string Row(string key, string name, bool flag) { return "[" + key + "] " + name + ": " + (flag ? T("ON", "BẬT") : T("OFF", "TẮT")); }

        static void DrawMarkers(float s)
        {
            Camera cam = (CameraFollow.Instance != null && CameraFollow.Instance.levelCamera != null) ? CameraFollow.Instance.levelCamera : Camera.main;
            if (cam == null) return;
            var style = new GUIStyle(GUI.skin.label); style.fontSize = Mathf.RoundToInt(12 * s); style.fontStyle = FontStyle.Bold;
            float W = Screen.width, H = Screen.height, m = 24f * s;
            var hero = LocalHero(); Vector3 hp = hero != null ? hero.transform.position : Vector3.zero;
            foreach (var mk in markers)
            {
                if (mk.t == null) continue;
                Vector3 sp = cam.WorldToScreenPoint(mk.t.position);
                float gx = sp.x, gy = H - sp.y; bool off = sp.z < 0f || gx < m || gx > W - m || gy < m || gy > H - m;
                gx = Mathf.Clamp(gx, m, W - m); gy = Mathf.Clamp(gy, m, H - m);
                GUI.color = mk.c;
                GUI.DrawTexture(new Rect(gx - 5 * s, gy - 5 * s, 10 * s, 10 * s), white);
                style.normal.textColor = mk.c;
                string txt = mk.kind; if (off && hero != null) txt += " " + Mathf.RoundToInt(Vector3.Distance(hp, mk.t.position)) + "m";
                if (gx > W * 0.5f) { style.alignment = TextAnchor.MiddleRight; GUI.Label(new Rect(gx - 147 * s, gy - 10 * s, 140 * s, 20 * s), txt, style); }
                else { style.alignment = TextAnchor.MiddleLeft; GUI.Label(new Rect(gx + 7 * s, gy - 10 * s, 140 * s, 20 * s), txt, style); }
            }
            GUI.color = Color.white;
        }
    }
}
