package drake.meganoid;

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
import com.orangepixel.controller.GameInput;
import com.orangepixel.meganoid.World;
import com.orangepixel.meganoid.ai.PlayerEntity;
import com.orangepixel.meganoid.myCanvas;
import com.orangepixel.utils.ArcadeCanvas;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.PrintWriter;
import java.lang.reflect.Field;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.HashMap;
import java.util.Map;
import java.util.Properties;

/**
 * Meganoid trainer v1. All game state is public statics, so this is plain field access.
 * Two private fields (didDoubleJump, counterSpeedX) are reached by reflection.
 * Every entry point catches Throwable: a trainer bug must never stop the game.
 */
public final class Trainer {
    static final String VERSION = "1.0";

    // ---- features -------------------------------------------------------------------
    static boolean god, uMoney, uJump, uItems, speed, show;
    static boolean menuOpen = true; // shown for the first seconds, then F9 toggles
    static long startNs = System.nanoTime();

    // ---- config ---------------------------------------------------------------------
    static File dir;
    static int speedMode = 1;      // 1 = player only (walk speed), 2 = whole game runs twice per frame
    static boolean dev = false;    // dev command file, off by default
    static int moneyCap = 999;     // the HUD shows 3 digits

    /** Ammo caps. Index into PlayerEntity.inventory, value = cap (zapper 24, plasma 80, rockets 16 are the game's own caps). */
    static final int[][] AMMO = {{1, 9}, {8, 24}, {9, 9}, {10, 80}, {12, 16}, {24, 9}};

    // ---- state ----------------------------------------------------------------------
    static long frame;
    static final boolean[] prev = new boolean[12];
    static String toast = "";
    static long toastUntil;
    static Field fDouble, fCounter;
    static int jumpOrig = -1, visorOrig = -1;
    static boolean godBlocked;
    static int lastLivesGod;
    static long godFixes, moneyFixes, jumpFixes, itemFixes, speedFixes;
    static final Map<String, Integer> errCount = new HashMap<>();
    static PrintWriter logw;

    // ---- overlay --------------------------------------------------------------------
    static SpriteBatch batch;
    static BitmapFont font;
    static Texture white;
    static boolean overlayBroken;
    static final Matrix4 proj = new Matrix4();

    // ---- dev ------------------------------------------------------------------------
    static long measureStartFrame = -1, measureFrames;
    static float measureX0, measureY0;
    static String pendingShot;
    static int pendingShotDelay;

    private Trainer() {}

    // ================================================================================
    static void init() {
        try {
            File jar = new File(Trainer.class.getProtectionDomain().getCodeSource().getLocation().toURI());
            File base = jar.isFile() ? jar.getParentFile() : jar;
            dir = new File(base, "MeganoidTrainer");
            dir.mkdirs();
            File lf = new File(dir, "meganoid_trainer.log");
            if (lf.length() > 1_000_000) lf.delete();
            logw = new PrintWriter(new java.io.OutputStreamWriter(new FileOutputStream(lf, true), StandardCharsets.UTF_8), true);
        } catch (Throwable e) {
            dir = new File("MeganoidTrainer");
        }
        log("---- Meganoid trainer v" + VERSION + " start; java " + System.getProperty("java.version") + "; dir " + dir.getAbsolutePath());
        loadIni();
        try {
            fDouble = PlayerEntity.class.getDeclaredField("didDoubleJump");
            fDouble.setAccessible(true);
            fCounter = PlayerEntity.class.getDeclaredField("counterSpeedX");
            fCounter.setAccessible(true);
        } catch (Throwable e) {
            log("reflection failed: " + e);
        }
    }

    static void loadIni() {
        File f = new File(dir, "meganoid_trainer.ini");
        if (!f.exists()) {
            try {
                Files.write(f.toPath(), ("[trainer]\r\n# speed_mode=1 : player only (walk speed x2).  2 : whole game runs twice per frame (enemies too)\r\nspeed_mode=1\r\n"
                    + "money_cap=999\r\n# dev=1 turns on the dev command file (MeganoidTrainer\\dev_cmd.txt). Leave 0 for normal play.\r\ndev=0\r\n").getBytes(StandardCharsets.UTF_8));
            } catch (Throwable ignore) {}
        }
        try (FileInputStream in = new FileInputStream(f)) {
            Properties p = new Properties();
            p.load(in); // "[trainer]" parses as a key with empty value; harmless
            speedMode = Math.max(1, Math.min(2, Integer.parseInt(p.getProperty("speed_mode", "1").trim())));
            moneyCap = Math.max(1, Math.min(999, Integer.parseInt(p.getProperty("money_cap", "999").trim())));
            dev = "1".equals(p.getProperty("dev", "0").trim());
        } catch (Throwable e) {
            log("ini read failed (defaults used): " + e);
        }
        log("config: speed_mode=" + speedMode + " money_cap=" + moneyCap + " dev=" + dev);
    }

    static synchronized void log(String s) {
        try {
            if (logw != null) logw.println(new java.text.SimpleDateFormat("HH:mm:ss.SSS").format(new java.util.Date()) + " " + s);
        } catch (Throwable ignore) {}
    }

    static void err(String where, Throwable e) {
        int n = errCount.merge(where, 1, Integer::sum);
        if (n <= 3) log("error in " + where + " (#" + n + "): " + e);
    }

    static void shutdown() {
        log("dispose; fixes god=" + godFixes + " money=" + moneyFixes + " jump=" + jumpFixes + " items=" + itemFixes + " speed=" + speedFixes);
    }

    // ================================================================================
    static boolean inLevel() {
        return ArcadeCanvas.GameState == 6 && myCanvas.myPlayer != null && myCanvas.myWorld != null;
    }

    static boolean wantsDoubleStep() {
        return speed && speedMode == 2 && inLevel() && !myCanvas.myPlayer.died;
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
            measureTick();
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
        switch (n) {
            case 1: god = !god; say("God mode " + onoff(god)); if (!god) godBlocked = false; break;
            case 2:
                if (lvl) { int o = World.diamonds; World.diamonds = Math.min(moneyCap, o + 100); say("+100 diamonds (" + o + " -> " + World.diamonds + ")"); }
                else say("+100 diamonds: only inside a level");
                break;
            case 3: uMoney = !uMoney; say("Unlimited diamonds " + onoff(uMoney)); break;
            case 4: uJump = !uJump; say("Unlimited jump " + onoff(uJump)); if (!uJump) restoreJump(); break;
            case 5: uItems = !uItems; say("Unlimited items " + onoff(uItems)); break;
            case 6: speed = !speed; say("Speed x2 " + onoff(speed) + (speedMode == 1 ? " (player)" : " (whole game)")); break;
            case 7: show = !show; say("Show hidden items + lights " + onoff(show)); if (!show) restoreVisor(); break;
            case 8:
                if (lvl && !myCanvas.myPlayer.died) { PlayerEntity p = myCanvas.myPlayer; int o = p.lives; p.lives = p.maxLives; say("Full heal (" + o + " -> " + p.lives + ")"); }
                else say("Full heal: only when alive in a level");
                break;
            case 9: menuOpen = !menuOpen; menuTouched = true; log("menu " + (menuOpen ? "open" : "closed")); break;
            case 12: diag(); say("Log written: MeganoidTrainer\\meganoid_trainer.log"); break;
            default: break; // F10, F11: not used (F11 belongs to the Vietnamese pack)
        }
        log("key F" + n + " state=" + ArcadeCanvas.GameState + " flags god=" + god + " money=" + uMoney + " jump=" + uJump + " items=" + uItems + " speed=" + speed + " show=" + show);
    }

    static String onoff(boolean b) { return b ? "ON" : "off"; }

    // ---- continuous effects ---------------------------------------------------------
    static void applyContinuous() throws Exception {
        PlayerEntity p = myCanvas.myPlayer;
        if (god && !p.died) {
            if (p.invincableCountdown < 3) { p.invincableCountdown = 3; godFixes++; }
            if (p.lives < p.maxLives) { p.lives = p.maxLives; godFixes++; }
        }
        if (uMoney && World.diamonds < moneyCap) { World.diamonds = moneyCap; moneyFixes++; }
        if (uJump) {
            if (jumpOrig < 0) jumpOrig = PlayerEntity.inventory[2];
            if (PlayerEntity.inventory[2] < 1) PlayerEntity.inventory[2] = 1;
            if (fDouble != null && fDouble.getBoolean(p)) { fDouble.setBoolean(p, false); jumpFixes++; }
        }
        if (uItems) {
            int[] inv = PlayerEntity.inventory;
            for (int[] a : AMMO) if (inv[a[0]] < a[1]) { inv[a[0]] = a[1]; itemFixes++; }
        }
        if (speed && speedMode == 1 && !p.died && fCounter != null) {
            int c = fCounter.getInt(p);
            if (p.leftPressed && c <= 0 && c >= -22) { fCounter.setInt(p, -24); speedFixes++; }
            else if (p.rightPressed && c >= 0 && c <= 22) { fCounter.setInt(p, 24); speedFixes++; }
        }
        if (show) {
            if (visorOrig < 0) visorOrig = PlayerEntity.inventory[16];
            if (PlayerEntity.inventory[16] < 1) PlayerEntity.inventory[16] = 1;
            if (World.isDark) World.isDark = false;
        }
    }

    static void restoreJump() {
        try {
            if (jumpOrig == 0 && PlayerEntity.inventory[2] == 1) PlayerEntity.inventory[2] = 0;
        } catch (Throwable ignore) {}
        jumpOrig = -1;
    }

    static void restoreVisor() {
        try {
            if (visorOrig == 0 && PlayerEntity.inventory[16] == 1) PlayerEntity.inventory[16] = 0;
        } catch (Throwable ignore) {}
        visorOrig = -1;
    }

    static void diag() {
        StringBuilder sb = new StringBuilder("diag: state=").append(ArcadeCanvas.GameState).append(" frame=").append(frame);
        try {
            PlayerEntity p = myCanvas.myPlayer;
            if (p != null) {
                sb.append(" lives=").append(p.lives).append('/').append(p.maxLives).append(" inv_cd=").append(p.invincableCountdown)
                  .append(" died=").append(p.died).append(" x=").append(p.x).append(" y=").append(p.y);
                sb.append(" diamonds=").append(World.diamonds).append(" dark=").append(World.isDark);
                sb.append(" inv=");
                for (int i = 0; i < 31; i++) if (PlayerEntity.inventory[i] != 0) sb.append(i).append(':').append(PlayerEntity.inventory[i]).append(' ');
            }
        } catch (Throwable e) { sb.append(" (error ").append(e).append(')'); }
        sb.append(" | god=").append(god).append(" money=").append(uMoney).append(" jump=").append(uJump).append(" items=").append(uItems)
          .append(" speed=").append(speed).append(" show=").append(show)
          .append(" | fixes god=").append(godFixes).append(" money=").append(moneyFixes).append(" jump=").append(jumpFixes)
          .append(" items=").append(itemFixes).append(" speed=").append(speedFixes);
        log(sb.toString());
    }

    // ---- overlay --------------------------------------------------------------------
    static void drawOverlay() {
        if (overlayBroken || Gdx.graphics == null) return;
        long now = System.nanoTime();
        boolean toastOn = now < toastUntil;
        boolean hint = (now - startNs) < 12_000_000_000L;
        boolean any = god || uMoney || uJump || uItems || speed || show;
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
                "MEGANOID TRAINER v" + VERSION + "     F9 hide",
                "F1  God mode              " + onoff(god),
                "F2  +100 diamonds         (press)",
                "F3  Unlimited diamonds    " + onoff(uMoney),
                "F4  Unlimited jump        " + onoff(uJump),
                "F5  Unlimited items       " + onoff(uItems),
                "F6  Speed x2              " + onoff(speed) + (speedMode == 1 ? " (player)" : " (game)"),
                "F7  Show hidden items + lights  " + onoff(show),
                "F8  Full heal             (press)",
                "F12 Write log",
                "Cheats are saved in your run save.",
            };
            float w = 300f * s, h = rows.length * lh + 14f * s, x = 16f * s, top = H - 16f * s;
            batch.setColor(0f, 0f, 0f, 0.72f);
            batch.draw(white, x, top - h, w, h);
            batch.setColor(Color.WHITE);
            for (int i = 0; i < rows.length; i++) {
                boolean on = (i == 1 && god) || (i == 3 && uMoney) || (i == 4 && uJump) || (i == 5 && uItems) || (i == 6 && speed) || (i == 7 && show);
                font.setColor(i == 0 ? Color.YELLOW : on ? Color.GREEN : i == rows.length - 1 ? Color.GRAY : Color.WHITE);
                font.draw(batch, rows[i], x + 8f * s, top - 8f * s - i * lh);
            }
        } else if (any) {
            StringBuilder sb = new StringBuilder("TRAINER:");
            if (god) sb.append(" GOD");
            if (uMoney) sb.append(" $");
            if (uJump) sb.append(" JUMP");
            if (uItems) sb.append(" ITEMS");
            if (speed) sb.append(" SPEED");
            if (show) sb.append(" SHOW");
            font.setColor(0.6f, 1f, 0.6f, 0.9f);
            font.draw(batch, sb.toString(), 16f * s, 26f * s);
        }
        if (toastOn) {
            font.setColor(Color.YELLOW);
            font.draw(batch, toast, 16f * s, 52f * s);
        } else if (hint && !menuOpen) {
            font.setColor(Color.WHITE);
            font.draw(batch, "Meganoid Trainer: F9 = menu", 16f * s, 52f * s);
        }
        batch.end();
        // auto-hide the start-up menu after 12 s so it does not sit on the game forever
        if (menuOpen && (now - startNs) > 12_000_000_000L && !menuTouched) menuOpen = false;
    }

    static boolean menuTouched;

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
            switch (t[0]) {
                case "newgame": myCanvas.initNewGame(); break;
                case "hold":
                    GameInput.keyboardPressed[GameInput.kbLeft] = "left".equals(t[1]);
                    GameInput.keyboardPressed[GameInput.kbRight] = "right".equals(t[1]);
                    break;
                case "hurt": { PlayerEntity p = myCanvas.myPlayer; int o = p.lives; p.hitMe(null); log("dev hurt: lives " + o + " -> " + p.lives + " died=" + p.died + " (god=" + god + ")"); break; }
                case "set": if ("diamonds".equals(t[1])) World.diamonds = Integer.parseInt(t[2]); else if ("lives".equals(t[1])) myCanvas.myPlayer.lives = Integer.parseInt(t[2]);
                            else if ("inv".equals(t[1])) PlayerEntity.inventory[Integer.parseInt(t[2])] = Integer.parseInt(t[3]); break;
                case "key": onKey(Integer.parseInt(t[1])); break;
                case "diag": diag(); break;
                case "shot": pendingShot = t[1]; pendingShotDelay = 3; break;
                case "measure": measureFrames = Integer.parseInt(t[1]); measureStartFrame = frame;
                    measureX0 = myCanvas.myPlayer.floatX; measureY0 = myCanvas.myPlayer.floatY; break;
                case "trace": traceLeft = Integer.parseInt(t[1]); traceSb.setLength(0); break;
                case "call": // call <static no-arg method of myCanvas>
                    myCanvas.class.getMethod(t[1]).invoke(null); break;
                case "state": log("dev state=" + ArcadeCanvas.GameState + " inLevel=" + inLevel()); break;
                default: log("dev: unknown command");
            }
        } catch (Throwable e) { err("devRun", e); }
    }

    static int traceLeft;
    static final StringBuilder traceSb = new StringBuilder();

    static void measureTick() {
        if (traceLeft > 0) {
            PlayerEntity p = myCanvas.myPlayer;
            traceSb.append(String.format("%.2f,%.2f ", p.floatX / 16f, p.floatY / 16f));
            if (--traceLeft == 0) log("trace(x,y px per frame, speed=" + speed + " mode=" + speedMode + "): " + traceSb);
        }
        if (measureStartFrame >= 0 && frame - measureStartFrame >= measureFrames) {
            PlayerEntity p = myCanvas.myPlayer;
            log("measure: frames=" + measureFrames + " dx(px)=" + (p.floatX - measureX0) / 16f + " dy(px)=" + (p.floatY - measureY0) / 16f
                + " per_frame=" + ((p.floatX - measureX0) / 16f / measureFrames) + " speed=" + speed + " mode=" + speedMode);
            measureStartFrame = -1;
        }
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
