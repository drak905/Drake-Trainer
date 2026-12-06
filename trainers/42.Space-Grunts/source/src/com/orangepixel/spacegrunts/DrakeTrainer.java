package com.orangepixel.spacegrunts;

import com.badlogic.gdx.Gdx;
import com.badlogic.gdx.Input;
import com.badlogic.gdx.files.FileHandle;
import com.badlogic.gdx.graphics.Color;
import com.badlogic.gdx.graphics.Pixmap;
import com.badlogic.gdx.graphics.PixmapIO;
import com.badlogic.gdx.graphics.Texture;
import com.badlogic.gdx.graphics.g2d.BitmapFont;
import com.badlogic.gdx.graphics.g2d.SpriteBatch;
import com.badlogic.gdx.math.Matrix4;
import com.badlogic.gdx.utils.ScreenUtils;
import com.orangepixel.utils.ArcadeCanvas;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.HashMap;
import java.util.Map;
import java.util.Properties;

/**
 * Space Grunts trainer v1. This class lives in the game's own package (same class loader, jar not sealed),
 * so package-private fields (myCanvas.myPlayer, Player.lives ...) are plain field access.
 * Every entry point catches Throwable: a trainer bug must never stop the game.
 * The game is turn based: no money, no jump, no walk speed. See the README for the substitutes.
 */
public final class DrakeTrainer {
    static final String VERSION = "1.0";
    static final int IN_GAME = 43; // ArcadeCanvas.INGAME

    // ---- features -------------------------------------------------------------------
    static boolean god, unlimited, teleport, speed, showMap;
    static boolean menuOpen = true; // shown for the first seconds, then F9 toggles
    static boolean menuTouched;
    static final long startNs = System.nanoTime();

    // ---- config ---------------------------------------------------------------------
    static File dir;
    static boolean dev;
    static final int AMMO_CAP = 99;
    static final int KEYCARD_FLOOR = 9;
    /** Items made permanent (ItemTurns == 100) by F3: big absorber, small absorber, triple shot, shot doubler, battle suit, super regen, gas mask, invisibility. */
    static final int[] ITEMS = {13, 9, 15, 10, 27, 28, 32, 17};
    static final int TELEPORTER = 16, BEACON = 21;

    // ---- state ----------------------------------------------------------------------
    static long frame;
    static final boolean[] prev = new boolean[12];
    static String toast = "";
    static long toastUntil;
    static final int[] itemOrig = new int[ITEMS.length];
    static boolean itemsTaken;
    static boolean skipMonsters; // speed: monsters skip every second round
    static int lastLevel = -1, lastAge = Integer.MAX_VALUE;
    static long godFixes, unlimFixes, teleFixes, speedSkips, mapFixes;
    static final Map<String, Integer> errCount = new HashMap<>();
    static PrintWriter logw;

    // ---- overlay --------------------------------------------------------------------
    static SpriteBatch batch;
    static BitmapFont font;
    static Texture white;
    static boolean overlayBroken;
    static final Matrix4 proj = new Matrix4();

    // ---- dev ------------------------------------------------------------------------
    static String pendingShot;
    static int pendingShotDelay;

    private DrakeTrainer() {}

    // ================================================================================
    public static void init() {
        try {
            File jar = new File(DrakeTrainer.class.getProtectionDomain().getCodeSource().getLocation().toURI());
            File base = jar.isFile() ? jar.getParentFile() : jar;
            dir = new File(base, "SpaceGruntsTrainer");
            dir.mkdirs();
            File lf = new File(dir, "spacegrunts_trainer.log");
            if (lf.length() > 1_000_000) lf.delete();
            logw = new PrintWriter(new java.io.OutputStreamWriter(new FileOutputStream(lf, true), StandardCharsets.UTF_8), true);
        } catch (Throwable e) {
            dir = new File("SpaceGruntsTrainer");
        }
        log("---- Space Grunts trainer v" + VERSION + " start; java " + System.getProperty("java.version")
            + "; dir " + dir.getAbsolutePath() + "; cwd " + new File("").getAbsolutePath()
            + "; loader " + DrakeTrainer.class.getClassLoader().getClass().getName()
            + "; game loader " + com.orangepixel.spacegrunts.Main.class.getClassLoader().getClass().getName());
        loadIni();
    }

    static void loadIni() {
        File f = new File(dir, "spacegrunts_trainer.ini");
        if (!f.exists()) {
            try {
                Files.write(f.toPath(), ("[trainer]\r\n# dev=1 turns on the dev command file (SpaceGruntsTrainer\\dev_cmd.txt). Leave 0 for normal play.\r\ndev=0\r\n")
                    .getBytes(StandardCharsets.UTF_8));
            } catch (Throwable ignore) {}
        }
        try (FileInputStream in = new FileInputStream(f)) {
            Properties p = new Properties();
            p.load(in); // "[trainer]" parses as a key with empty value; harmless
            dev = "1".equals(p.getProperty("dev", "0").trim());
        } catch (Throwable e) {
            log("ini read failed (defaults used): " + e);
        }
        log("config: dev=" + dev);
    }

    public static synchronized void log(String s) {
        try {
            if (logw != null) logw.println(new java.text.SimpleDateFormat("HH:mm:ss.SSS").format(new java.util.Date()) + " " + s);
        } catch (Throwable ignore) {}
    }

    static void err(String where, Throwable e) {
        int n = errCount.merge(where, 1, Integer::sum);
        if (n <= 3) log("error in " + where + " (#" + n + "): " + e);
    }

    static void shutdown() {
        log("dispose; fixes god=" + godFixes + " unlimited=" + unlimFixes + " teleporter=" + teleFixes + " speedSkips=" + speedSkips + " map=" + mapFixes);
    }

    // ================================================================================
    static boolean inLevel() {
        return ArcadeCanvas.GameState == IN_GAME && myCanvas.myPlayer != null && myCanvas.myWorld != null;
    }

    static void say(String s) {
        toast = s;
        toastUntil = System.nanoTime() + 2_500_000_000L;
        log("toast: " + s);
    }

    // ================================================================================
    static void afterFrame() {
        try {
            frame++;
            if (frame == 1) log("first frame hooked");
            pollKeys();
            if (inLevel()) applyContinuous();
            if (dev && frame % 20 == 0) devPoll();
        } catch (Throwable e) {
            err("afterFrame", e);
        }
        try {
            drawOverlay();
        } catch (Throwable e) {
            err("overlay", e);
            overlayBroken = true;
        }
        try {
            shotTick();
        } catch (Throwable e) {
            err("shot", e);
        }
    }

    // ---- keys ------------------------------------------------------------------------
    static void pollKeys() {
        for (int i = 0; i < 12; i++) {
            boolean d = Gdx.input.isKeyPressed(Input.Keys.F1 + i);
            if (d && !prev[i]) onKey(i + 1);
            prev[i] = d;
        }
    }

    static void onKey(int n) {
        boolean lvl = inLevel();
        Player p = lvl ? myCanvas.myPlayer : null;
        switch (n) {
            case 1: god = !god; say("God mode " + onoff(god)); break;
            case 2:
                if (p != null && !p.Died) {
                    p.newLevelUpPoints++;
                    p.keyCardCount += 2;
                    say("+1 level-up point, +2 key cards (points " + p.newLevelUpPoints + ", cards " + p.keyCardCount + ")");
                } else say("F2: only when alive in a level");
                break;
            case 3: unlimited = !unlimited; say("Unlimited ammo, key cards, items " + onoff(unlimited)); if (!unlimited) restoreItems(); break;
            case 4: teleport = !teleport; say("Unlimited teleporter " + onoff(teleport)); break;
            case 5: speed = !speed; skipMonsters = true; say("Speed x2 (extra turn) " + onoff(speed)); break;
            case 6: showMap = !showMap; lastLevel = -1; say("Show whole map " + onoff(showMap)); break;
            case 8:
                if (p != null && !p.Died) { int o = p.lives; p.lives = p.maxlives; say("Full heal (" + o + " -> " + p.lives + ")"); }
                else say("Full heal: only when alive in a level");
                break;
            case 9: menuOpen = !menuOpen; menuTouched = true; log("menu " + (menuOpen ? "open" : "closed")); break;
            case 12: diag(); say("Log written: SpaceGruntsTrainer\\spacegrunts_trainer.log"); break;
            default: break; // F7, F10, F11: not used (F11 belongs to the Vietnamese pack)
        }
        log("key F" + n + " state=" + ArcadeCanvas.GameState + " flags god=" + god + " unlimited=" + unlimited + " teleporter=" + teleport + " speed=" + speed + " map=" + showMap);
    }

    static String onoff(boolean b) { return b ? "ON" : "off"; }

    // ---- continuous effects ---------------------------------------------------------
    static void applyContinuous() {
        Player p = myCanvas.myPlayer;
        TileMap w = myCanvas.myWorld;
        if (god && !p.Died) {
            // every damage source goes through Player.hit(), which returns at once while invincableCounter > 0
            if (p.invincableCounter < 3) { p.invincableCounter = 3; godFixes++; }
            if (p.lives < p.maxlives) { p.lives = p.maxlives; godFixes++; }
        }
        if (unlimited && !p.Died) {
            if (p.shells < AMMO_CAP) { p.shells = AMMO_CAP; unlimFixes++; }
            if (p.frag < AMMO_CAP) { p.frag = AMMO_CAP; unlimFixes++; }
            if (p.plasma < AMMO_CAP) { p.plasma = AMMO_CAP; unlimFixes++; }
            if (p.keyCardCount < KEYCARD_FLOOR) { p.keyCardCount = KEYCARD_FLOOR; unlimFixes++; }
            if (!itemsTaken) { for (int i = 0; i < ITEMS.length; i++) itemOrig[i] = p.ItemTurns[ITEMS[i] - 9]; itemsTaken = true; }
            for (int it : ITEMS) if (p.ItemTurns[it - 9] != 100) { p.ItemTurns[it - 9] = 100; unlimFixes++; }
        }
        if (teleport && !p.Died && !p.doTeleport) {
            // jump substitute: always keep a teleporter and a home beacon in the inventory (one is used up per use)
            if (!p.hasItem(TELEPORTER) && p.addItem(TELEPORTER, 0, w)) teleFixes++;
            if (!p.hasItem(BEACON) && p.addItem(BEACON, 0, w)) teleFixes++;
        }
        if (speed && !p.Died && w.currentTurn == 4 && w.turnSwitchCountdown == 0 && !w.blockAllTurns) {
            // speed substitute: the monster round runs every second time only, so the player acts twice per monster round.
            // This is the same path the game's own time-warp items use (skip case 4, go on to turn 5).
            if (skipMonsters) { w.swapTurn(); speedSkips++; }
            skipMonsters = !skipMonsters;
        }
        if (showMap) {
            if (w.level != lastLevel || w.worldAge < lastAge) { w.lightAllAreas(); w.hasOrbAtlas = true; mapFixes++; log("map revealed, level " + w.level); }
            lastLevel = w.level;
            lastAge = w.worldAge;
        }
    }

    static void restoreItems() {
        try {
            if (itemsTaken && inLevel()) {
                Player p = myCanvas.myPlayer;
                for (int i = 0; i < ITEMS.length; i++) if (p.ItemTurns[ITEMS[i] - 9] == 100) p.ItemTurns[ITEMS[i] - 9] = itemOrig[i];
            }
        } catch (Throwable ignore) {}
        itemsTaken = false;
    }

    static void diag() {
        StringBuilder sb = new StringBuilder("diag: state=").append(ArcadeCanvas.GameState).append(" frame=").append(frame);
        try {
            Player p = myCanvas.myPlayer;
            TileMap w = myCanvas.myWorld;
            if (p != null && w != null) {
                sb.append(" level=").append(w.level).append(" turn=").append(w.currentTurn).append(" cd=").append(w.turnSwitchCountdown)
                  .append(" lives=").append(p.lives).append('/').append(p.maxlives).append(" invc=").append(p.invincableCounter).append(" died=").append(p.Died)
                  .append(" pos=").append(p.myTileX).append(',').append(p.myTileY)
                  .append(" ammo=").append(p.shells).append('/').append(p.frag).append('/').append(p.plasma)
                  .append(" cards=").append(p.keyCardCount).append(" lvlpts=").append(p.newLevelUpPoints).append(" xplevel=").append(p.level)
                  .append(" totalTurns=").append(p.totalTurns).append(" avatar=").append(p.avatarid).append(" atlas=").append(w.hasOrbAtlas);
                sb.append(" inv=");
                for (int i = 0; i < p.inventoryMAX; i++) if (p.inventoryItems[i] != -1) sb.append(p.inventoryItems[i]).append(' ');
                sb.append(" turns=");
                for (int i = 0; i < p.ItemTurns.length; i++) if (p.ItemTurns[i] != 0) sb.append(i + 9).append(':').append(p.ItemTurns[i]).append(' ');
            }
        } catch (Throwable e) { sb.append(" (error ").append(e).append(')'); }
        sb.append(" | god=").append(god).append(" unlimited=").append(unlimited).append(" teleporter=").append(teleport)
          .append(" speed=").append(speed).append(" map=").append(showMap)
          .append(" | fixes god=").append(godFixes).append(" unlimited=").append(unlimFixes).append(" teleporter=").append(teleFixes)
          .append(" speedSkips=").append(speedSkips).append(" map=").append(mapFixes);
        log(sb.toString());
    }

    // ---- overlay --------------------------------------------------------------------
    static void drawOverlay() {
        if (overlayBroken || Gdx.graphics == null) return;
        long now = System.nanoTime();
        boolean toastOn = now < toastUntil;
        boolean hint = (now - startNs) < 12_000_000_000L;
        boolean any = god || unlimited || teleport || speed || showMap;
        if (!menuOpen && !toastOn && !hint && !any) return;
        if (batch == null) {
            batch = new SpriteBatch();
            font = new BitmapFont();
            Pixmap pm = new Pixmap(1, 1, Pixmap.Format.RGBA8888);
            pm.setColor(Color.WHITE);
            pm.fill();
            white = new Texture(pm);
            pm.dispose();
        }
        int W = Gdx.graphics.getBackBufferWidth(), H = Gdx.graphics.getBackBufferHeight();
        Gdx.gl.glViewport(0, 0, W, H);
        proj.setToOrtho2D(0, 0, W, H);
        batch.setProjectionMatrix(proj);
        float s = H / 720f;
        font.getData().setScale(Math.max(0.8f, s));
        float lh = 20f * s;
        batch.begin();
        if (menuOpen) {
            String[] rows = {
                "SPACE GRUNTS TRAINER v" + VERSION + "     F9 hide",
                "F1  God mode                    " + onoff(god),
                "F2  +1 level-up pt, +2 key cards (press)",
                "F3  Unlimited ammo/cards/items  " + onoff(unlimited),
                "F4  Unlimited teleporter (jump) " + onoff(teleport),
                "F5  Speed x2 (extra turn)       " + onoff(speed),
                "F6  Show whole map              " + onoff(showMap),
                "F8  Full heal                   (press)",
                "F12 Write log",
                "Cheats are saved in your run save.",
            };
            float w = 330f * s, h = rows.length * lh + 14f * s, x = 16f * s, top = H - 16f * s;
            batch.setColor(0f, 0f, 0f, 0.72f);
            batch.draw(white, x, top - h, w, h);
            batch.setColor(Color.WHITE);
            for (int i = 0; i < rows.length; i++) {
                boolean on = (i == 1 && god) || (i == 3 && unlimited) || (i == 4 && teleport) || (i == 5 && speed) || (i == 6 && showMap);
                font.setColor(i == 0 ? Color.YELLOW : on ? Color.GREEN : i == rows.length - 1 ? Color.GRAY : Color.WHITE);
                font.draw(batch, rows[i], x + 8f * s, top - 8f * s - i * lh);
            }
        } else if (any) {
            StringBuilder sb = new StringBuilder("TRAINER:");
            if (god) sb.append(" GOD");
            if (unlimited) sb.append(" UNLIM");
            if (teleport) sb.append(" TELE");
            if (speed) sb.append(" SPEED");
            if (showMap) sb.append(" MAP");
            font.setColor(0.6f, 1f, 0.6f, 0.9f);
            font.draw(batch, sb.toString(), 16f * s, 26f * s);
        }
        if (toastOn) {
            font.setColor(Color.YELLOW);
            font.draw(batch, toast, 16f * s, 52f * s);
        } else if (hint && !menuOpen) {
            font.setColor(Color.WHITE);
            font.draw(batch, "Space Grunts Trainer: F9 = menu", 16f * s, 52f * s);
        }
        batch.end();
        // auto-hide the start-up menu after 12 s so it does not sit on the game forever
        if (menuOpen && (now - startNs) > 12_000_000_000L && !menuTouched) menuOpen = false;
    }

    // ---- dev commands (dev=1 only) ----------------------------------------------------
    static void devPoll() {
        File f = new File(dir, "dev_cmd.txt");
        if (!f.exists()) return;
        try {
            java.util.List<String> lines = Files.readAllLines(f.toPath(), StandardCharsets.UTF_8);
            Files.delete(f.toPath());
            for (String l0 : lines) for (String ln : l0.split(";")) { ln = ln.trim(); if (!ln.isEmpty()) devRun(ln); }
        } catch (Throwable e) { err("devPoll", e); }
    }

    static void devRun(String ln) {
        String[] t = ln.split("\\s+");
        log("dev: " + ln);
        try {
            Player p = myCanvas.myPlayer;
            TileMap w = myCanvas.myWorld;
            switch (t[0]) {
                case "hurt": { int o = p.lives; p.hit(Integer.parseInt(t[1]), 0, w); log("dev hurt: lives " + o + " -> " + p.lives + " died=" + p.Died + " (god=" + god + ")"); break; }
                case "set":
                    if ("lives".equals(t[1])) p.lives = Integer.parseInt(t[2]);
                    else if ("ammo".equals(t[1])) { p.shells = Integer.parseInt(t[2]); p.frag = Integer.parseInt(t[2]); p.plasma = Integer.parseInt(t[2]); }
                    else if ("cards".equals(t[1])) p.keyCardCount = Integer.parseInt(t[2]);
                    else if ("pts".equals(t[1])) p.newLevelUpPoints = Integer.parseInt(t[2]);
                    else if ("turns".equals(t[1])) p.ItemTurns[Integer.parseInt(t[2]) - 9] = Integer.parseInt(t[3]);
                    break;
                case "dropitem": { int idx = p.getItemIDX(Integer.parseInt(t[1])); if (idx >= 0) p.delItem(idx); break; }
                case "additem": log("dev additem -> " + p.addItem(Integer.parseInt(t[1]), 0, w)); break;
                case "useitem": { int idx = p.getItemIDX(Integer.parseInt(t[1])); if (idx >= 0) p.activateInventoryItem(w, idx, false); break; }
                case "notut": for (int i = 0; i < myCanvas.activePlayer.tutorialShown.length; i++) myCanvas.activePlayer.tutorialShown[i] = true; break;
                case "key": onKey(Integer.parseInt(t[1])); break;
                case "diag": diag(); break;
                case "shot": pendingShot = t[1]; pendingShotDelay = 3; break;
                case "state": log("dev state=" + ArcadeCanvas.GameState + " inLevel=" + inLevel()); break;
                default: log("dev: unknown command");
            }
        } catch (Throwable e) { err("devRun", e); }
    }

    static void shotTick() {
        if (pendingShot == null) return;
        if (--pendingShotDelay > 0) return;
        String name = pendingShot;
        pendingShot = null;
        int W = Gdx.graphics.getBackBufferWidth(), H = Gdx.graphics.getBackBufferHeight();
        byte[] px = ScreenUtils.getFrameBufferPixels(0, 0, W, H, true); // true = flip so the PNG is upright
        for (int i = 3; i < px.length; i += 4) px[i] = (byte) 255;
        Pixmap pm = new Pixmap(W, H, Pixmap.Format.RGBA8888);
        com.badlogic.gdx.utils.BufferUtils.copy(px, 0, pm.getPixels(), px.length);
        FileHandle fh = Gdx.files.absolute(new File(dir, name + ".png").getAbsolutePath());
        PixmapIO.writePNG(fh, pm);
        pm.dispose();
        log("shot saved " + fh.path());
    }
}
