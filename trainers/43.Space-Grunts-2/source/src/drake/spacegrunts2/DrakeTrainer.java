package drake.spacegrunts2;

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
import com.orangepixel.spacegrunts2.Globals;
import com.orangepixel.spacegrunts2.World;
import com.orangepixel.spacegrunts2.ai.BulletEntityList;
import com.orangepixel.spacegrunts2.ai.EntitySprite;
import com.orangepixel.spacegrunts2.ai.MonsterEntityList;
import com.orangepixel.spacegrunts2.ai.PlayerEntity;
import com.orangepixel.spacegrunts2.myCanvas;
import com.orangepixel.spacegrunts2.ui.uicards;
import com.orangepixel.spacegrunts2.ui.uideck;
import com.orangepixel.spacegrunts2.worldgenerator.singletile;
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
 * Space Grunts 2 trainer v1. Game fields are public, so plain imports are enough (no reflection except the window listener).
 * Every entry point catches Throwable: a trainer bug must never stop the game.
 * The game is a turn based card roguelike: no money, no jump, no walk speed. See the README for the substitutes.
 */
public final class DrakeTrainer {
    static final String VERSION = "1.0";
    static final int ST_INGAME = 7, ST_BATTLE = 21, ST_PLAYCARD = 22, ST_SKILLS = 24, ST_DIALOG = 26, ST_MAP = 27;

    // ---- features -------------------------------------------------------------------
    static boolean god, unlimited, teleport, speed, showMap;
    static boolean menuOpen = true; // shown for the first seconds, then F9 toggles
    static boolean menuTouched;
    static final long startNs = System.nanoTime();

    // ---- config ---------------------------------------------------------------------
    static File dir;
    static boolean dev;
    /** God mode: the real maximum energy is kept in realMax and the hero gets this much while the cheat is on. */
    static final int GODMAX = 999;
    /** Distance (tiles) to a level exit or portal within which god mode is paused, so the level-end save holds real values. */
    static final int EXIT_NEAR = 3;
    static final int CARD_TELEPORT = 28, CARD_BEAMOUT = 44, CARD_KEY_RED = 11, CARD_KEY_BLUE = 12;
    static final int ENT_EXIT = 9, ENT_PORTAL = 27;

    // ---- state ----------------------------------------------------------------------
    static long frame;
    static final boolean[] prev = new boolean[12];
    static String toast = "";
    static long toastUntil;
    static boolean boosted;
    static int realMax;
    static boolean godPausedNearExit;
    static boolean skipRound; // speed: skip the monster round every second step
    static int lastState = -1;
    static long godAbsorbed;
    static long godFixes, unlimFixes, teleFixes, speedSkips, speedCards, mapFixes, exitPauses;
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
            dir = new File(base, "SpaceGrunts2Trainer");
            dir.mkdirs();
            File lf = new File(dir, "spacegrunts2_trainer.log");
            if (lf.length() > 1_000_000) lf.delete();
            logw = new PrintWriter(new java.io.OutputStreamWriter(new FileOutputStream(lf, true), StandardCharsets.UTF_8), true);
        } catch (Throwable e) {
            dir = new File("SpaceGrunts2Trainer");
        }
        log("---- Space Grunts 2 trainer v" + VERSION + " start; java " + System.getProperty("java.version")
            + "; dir " + dir.getAbsolutePath() + "; cwd " + new File("").getAbsolutePath()
            + "; loader " + DrakeTrainer.class.getClassLoader().getClass().getName()
            + "; game loader " + com.orangepixel.spacegrunts2.desktop.Main.class.getClassLoader().getClass().getName());
        loadIni();
    }

    static void loadIni() {
        File f = new File(dir, "spacegrunts2_trainer.ini");
        if (!f.exists()) {
            try {
                Files.write(f.toPath(), ("[trainer]\r\n# dev=1 turns on the dev command file (SpaceGrunts2Trainer\\dev_cmd.txt). Leave 0 for normal play.\r\ndev=0\r\n")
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
        log("dispose; fixes god=" + godFixes + " exitPauses=" + exitPauses + " unlimited=" + unlimFixes + " teleport=" + teleFixes
            + " speedSkips=" + speedSkips + " speedCards=" + speedCards + " map=" + mapFixes);
    }

    // ================================================================================
    static boolean playing() {
        int s = ArcadeCanvas.GameState;
        return myCanvas.myPlayer != null && (s == ST_INGAME || s == ST_BATTLE || s == ST_PLAYCARD || s == ST_SKILLS || s == ST_DIALOG || s == ST_MAP);
    }

    static boolean inLevel() {
        return ArcadeCanvas.GameState == ST_INGAME && myCanvas.myPlayer != null && !myCanvas.myPlayer.died;
    }

    static void say(String s) {
        toast = s;
        toastUntil = System.nanoTime() + 2_500_000_000L;
        log("toast: " + s);
    }

    static String onoff(boolean b) { return b ? "ON" : "off"; }

    // ================================================================================
    /** Runs before the game's own frame: god mode state is set here so the game's save at the end of a level sees real values. */
    static void beforeFrame() {
        try {
            godTick();
        } catch (Throwable e) {
            err("beforeFrame", e);
        }
    }

    static void afterFrame() {
        try {
            frame++;
            if (frame == 1) log("first frame hooked");
            int s = ArcadeCanvas.GameState;
            if (s != lastState) { log("state " + lastState + " -> " + s); lastState = s; }
            pollKeys();
            if (boosted) { // damage taken in this frame is wiped at once
                PlayerEntity p = myCanvas.myPlayer;
                if (p != null && p.energy < p.maxEnergy && p.maxEnergy == GODMAX) {
                    godAbsorbed += GODMAX - p.energy;
                    if (godFixes < 12) log("god: absorbed " + (GODMAX - p.energy) + " damage (state " + s + ", total " + godAbsorbed + ")");
                    p.energy = GODMAX; godFixes++;
                }
            }
            if (playing()) applyContinuous();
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
        PlayerEntity p = myCanvas.myPlayer;
        switch (n) {
            case 1: god = !god; say("God mode " + onoff(god)); if (!god) unboost("switched off"); break;
            case 2:
                if (inLevel() && p != null) {
                    int lv = p.levelXP, sp = p.skillPoints;
                    p.increaseXP(Math.max(1, p.targetXP - p.currentXP));
                    say("Level up: level " + lv + " -> " + p.levelXP + ", skill points " + sp + " -> " + p.skillPoints);
                } else say("F2: only when alive on the map");
                break;
            case 3:
                unlimited = !unlimited; say("Unlimited cards, items and keys " + onoff(unlimited));
                if (!unlimited) restoreCards();
                break;
            case 4:
                teleport = !teleport; say("Unlimited Teleport and Beam Out " + onoff(teleport));
                if (!teleport) restoreTeleport();
                break;
            case 5: speed = !speed; skipRound = true; say("Speed x2 (extra step / extra card) " + onoff(speed)); if (!speed) restoreSpeed(); break;
            case 6: showMap = !showMap; say("Show whole level " + onoff(showMap)); break;
            case 8:
                if (p != null && playing() && !p.died) {
                    int o = p.energy;
                    p.energy = p.maxEnergy;
                    p.isSick = false;
                    say("Full heal (" + o + " -> " + p.energy + ")");
                } else say("Full heal: only in a run");
                break;
            case 9: menuOpen = !menuOpen; menuTouched = true; log("menu " + (menuOpen ? "open" : "closed")); break;
            case 12: diag(); say("Log written: SpaceGrunts2Trainer\\spacegrunts2_trainer.log"); break;
            default: break; // F7, F10, F11: not used (F11 belongs to the Vietnamese pack)
        }
        log("key F" + n + " state=" + ArcadeCanvas.GameState + " flags god=" + god + " unlimited=" + unlimited + " teleport=" + teleport + " speed=" + speed + " map=" + showMap);
    }

    // ---- god mode ---------------------------------------------------------------------
    static boolean nearExit(PlayerEntity p) {
        if (World.doLevelDone) return true;
        int n = MonsterEntityList.myListMax;
        EntitySprite[] l = MonsterEntityList.myList;
        if (l == null) return false;
        for (int i = 0; i <= n && i < l.length; i++) {
            EntitySprite e = l[i];
            if (e == null || e.died || e.deleted) continue;
            if (e.myType != ENT_EXIT && !(e.myType == ENT_PORTAL && (e.subType == 0 || (e.subType >= 4 && e.subType <= 6)))) continue;
            if (Math.abs(e.tileX - p.tileX) <= EXIT_NEAR && Math.abs(e.tileY - p.tileY) <= EXIT_NEAR) return true;
        }
        return false;
    }

    static void godTick() {
        PlayerEntity p = myCanvas.myPlayer;
        if (p == null) { boosted = false; return; }
        if (!god || !playing() || p.died) { if (boosted) unboost(god ? "not in a run" : "off"); return; }
        if (nearExit(p)) {
            if (boosted) { unboost("near a level exit (the level-end save must hold real values)"); exitPauses++; }
            godPausedNearExit = true;
            return;
        }
        godPausedNearExit = false;
        if (!boosted) {
            realMax = p.maxEnergy;
            boosted = true;
            p.maxEnergy = GODMAX;
            p.energy = GODMAX;
            log("god boost on; real max energy " + realMax);
            return;
        }
        int m = p.maxEnergy;
        if (m != GODMAX) { // the game changed max energy while boosted
            if (m >= 2 * GODMAX - 50) realMax <<= 1;          // doubling card
            else if (m > GODMAX) realMax += m - GODMAX;        // +n card
            else realMax = m;                                  // new game or save load: the game's own value
            log("god: max energy changed by the game, real max now " + realMax);
            p.maxEnergy = GODMAX;
        }
        p.energy = GODMAX;
    }

    static void unboost(String why) {
        PlayerEntity p = myCanvas.myPlayer;
        if (boosted && p != null) {
            p.maxEnergy = realMax;
            p.energy = realMax; // back to a full real bar
            log("god boost off (" + why + "): energy " + p.energy + "/" + p.maxEnergy);
        }
        boosted = false;
    }

    // ---- continuous effects ---------------------------------------------------------
    static void applyContinuous() {
        PlayerEntity p = myCanvas.myPlayer;
        int st = ArcadeCanvas.GameState;
        if (unlimited && !p.died && frame % 4 == 0) applyUnlimited(p);
        if (teleport && !p.died && frame % 30 == 0 && st == ST_INGAME) applyTeleport(p);
        if (speed && !p.died) applySpeed(p, st);
        if (st == ST_BATTLE && (speed || unlimited)) { try { applyBattle(); } catch (Throwable e) { err("applyBattle", e); } }
        if (showMap && st == ST_INGAME && frame % 20 == 0) revealMap();
    }

    static void applyUnlimited(PlayerEntity p) {
        if (PlayerEntity.inventory != null) {
            for (uicards c : PlayerEntity.inventory) {
                if (c != null && c.inUse && c.myCardIdx >= 0 && c.cardTurns != uicards.turnINFINITE) { c.cardTurns = uicards.turnINFINITE; unlimFixes++; }
            }
        }
        if (World.playerDeck != null) {
            for (int i = 1; i <= World.playerDeckMax && i < World.playerDeck.length; i++) {
                uicards c = World.playerDeck[i];
                if (c != null && c.inUse && c.myCardIdx >= 0 && c.cardTurns > 0 && c.cardTurns != uicards.turnINFINITE) { c.cardTurns = uicards.turnINFINITE; unlimFixes++; }
            }
        }
        if (!World.hasRedKey) { World.hasRedKey = true; unlimFixes++; }
        if (!World.hasBlueKey) { World.hasBlueKey = true; unlimFixes++; }
    }

    static void restoreCards() {
        try {
            if (PlayerEntity.inventory != null) {
                for (uicards c : PlayerEntity.inventory) {
                    if (c != null && c.inUse && c.myCardIdx >= 0 && c.cardTurns == uicards.turnINFINITE && !(teleport && isTeleCard(c.myCardIdx))) c.cardTurns = defaultTurns(c.myCardIdx);
                }
            }
            if (World.playerDeck != null) {
                for (int i = 1; i <= World.playerDeckMax && i < World.playerDeck.length; i++) {
                    uicards c = World.playerDeck[i];
                    if (c != null && c.inUse && c.myCardIdx >= 0 && c.cardTurns == uicards.turnINFINITE && !(teleport && isTeleCard(c.myCardIdx))) c.cardTurns = defaultTurns(c.myCardIdx);
                }
            }
            // keys: back to what the deck really holds
            boolean red = false, blue = false;
            if (World.playerDeck != null) for (int i = 1; i <= World.playerDeckMax && i < World.playerDeck.length; i++) {
                uicards c = World.playerDeck[i];
                if (c != null && c.inUse) { if (c.myCardIdx == CARD_KEY_RED) red = true; if (c.myCardIdx == CARD_KEY_BLUE) blue = true; }
            }
            World.hasRedKey = red;
            World.hasBlueKey = blue;
        } catch (Throwable e) { err("restoreCards", e); }
    }

    static boolean isTeleCard(int idx) { return idx == CARD_TELEPORT || idx == CARD_BEAMOUT; }

    static int defaultTurns(int idx) {
        try { return Globals.itemProperties[idx][12]; } catch (Throwable e) { return 1; }
    }

    /** Keeps one Teleport and one Beam Out card in the deck and marks them as never used up. */
    static void applyTeleport(PlayerEntity p) {
        for (int want : new int[] { CARD_TELEPORT, CARD_BEAMOUT }) {
            uicards have = findDeckCard(want);
            if (have == null) {
                // added at the start of the deck, so the card is in the next hand
                if (World.addCardToDeck(want, false, true)) { teleFixes++; log("teleport: added card " + want + " to the deck"); have = findDeckCard(want); }
                else if (frame % 300 == 0) log("teleport: deck is full, card " + want + " not added");
            }
            if (have != null && have.cardTurns != uicards.turnINFINITE) { have.cardTurns = uicards.turnINFINITE; teleFixes++; }
        }
    }

    static uicards findDeckCard(int idx) {
        if (World.playerDeck == null) return null;
        for (int i = 1; i <= World.playerDeckMax && i < World.playerDeck.length; i++) {
            uicards c = World.playerDeck[i];
            if (c != null && c.inUse && c.myCardIdx == idx) return c;
        }
        return null;
    }

    static void restoreTeleport() {
        try {
            if (World.playerDeck == null) return;
            for (int i = 1; i <= World.playerDeckMax && i < World.playerDeck.length; i++) {
                uicards c = World.playerDeck[i];
                if (c != null && c.inUse && isTeleCard(c.myCardIdx) && c.cardTurns == uicards.turnINFINITE && !unlimited) c.cardTurns = defaultTurns(c.myCardIdx);
            }
        } catch (Throwable e) { err("restoreTeleport", e); }
    }

    /** Speed substitute. Map: the monster round runs every second step only. Card battle: every card in hand gives +1 card. */
    static void applySpeed(PlayerEntity p, int st) {
        if (st == ST_INGAME) {
            // GameStateTurn: 0 player, 1 wait for the walk animation, 2 monsters answer, 3 monsters move, 4 wait, 5 end of round.
            // At 2 the player's step is done (animation finished). Back to 0 means the monsters do not act this time.
            if (World.GameStateTurn == 2 && !World.doLevelDone && !World.GameEntitiesNeedRespond && BulletEntityList.doneAnimations) {
                if (skipRound) { World.GameStateTurn = 0; speedSkips++; }
                skipRound = !skipRound;
            }
        }
    }

    // ---- card battle turn counters (private statics of uideck, read by reflection) -------------
    static java.lang.reflect.Field fTurn, fRoundDone, fPlayed, fMax;
    static boolean battleFieldsTried, battleFieldsOk;

    static void battleFields() {
        if (battleFieldsTried) return;
        battleFieldsTried = true;
        try {
            fTurn = uideck.class.getDeclaredField("currentTurn");
            fRoundDone = uideck.class.getDeclaredField("currentRoundDone");
            fPlayed = uideck.class.getDeclaredField("currentTurnCardsPlayed");
            fMax = uideck.class.getDeclaredField("currentTurnCardsPlayedMax");
            fTurn.setAccessible(true); fRoundDone.setAccessible(true); fPlayed.setAccessible(true); fMax.setAccessible(true);
            battleFieldsOk = true;
        } catch (Throwable e) { log("battle fields not found: " + e); }
    }

    /**
     * Card battle. Speed: the player may play 2 cards in the first turn of each round (the game's own "+1 card" rule, applied once).
     * Cards at 999 never leave the hand, so a chain of "+1 card" cards could run past the 8 slots of uideck.playedCardsOwner and crash
     * the game (seen in the first live test, ArrayIndexOutOfBounds 8). The turn is therefore closed after 6 cards.
     */
    static void applyBattle() throws Exception {
        battleFields();
        if (!battleFieldsOk) return;
        if (fTurn.getInt(null) != 0 || fRoundDone.getBoolean(null)) return;
        int played = fPlayed.getInt(null), max = fMax.getInt(null);
        if (speed && played == 0 && max < 2) { fMax.setInt(null, 2); speedCards++; }
        else if ((unlimited || speed) && played >= 5 && max > played + 1) { fMax.setInt(null, played + 1); log("battle: turn closed after " + (played + 1) + " cards (slot limit)"); }
    }

    static void restoreSpeed() { /* nothing is changed permanently: the extra card is a counter that resets every round */ }

    static int lastWorldKey = -1;

    static void revealMap() {
        singletile[] t = World.tileMap;
        if (t == null) return;
        int n = 0;
        for (int i = 0; i < t.length; i++) {
            singletile s = t[i];
            if (s != null && s.inUse && !s.seenByPlayer) { s.seenByPlayer = true; if (s.alphaVisibility < 64) s.alphaVisibility = 64; n++; }
        }
        if (n > 0) { mapFixes++; World.recalculateFOV = true; if (mapFixes <= 5) log("map revealed: " + n + " tiles, level " + World.level + " world " + World.world); }
    }

    static void diag() {
        StringBuilder sb = new StringBuilder("diag: state=").append(ArcadeCanvas.GameState).append(" frame=").append(frame);
        try {
            PlayerEntity p = myCanvas.myPlayer;
            if (p != null) {
                sb.append(" level=").append(World.level).append(" world=").append(World.world).append(" turn=").append(World.GameStateTurn)
                  .append(" energy=").append(p.energy).append('/').append(p.maxEnergy).append(" realMax=").append(realMax).append(" boosted=").append(boosted)
                  .append(" died=").append(p.died).append(" pos=").append(p.tileX).append(',').append(p.tileY)
                  .append(" xp=").append(p.currentXP).append('/').append(p.targetXP).append(" lvl=").append(p.levelXP).append(" skillPts=").append(p.skillPoints)
                  .append(" atk/def/tech=").append(p.skillAttack).append('/').append(p.skillDefend).append('/').append(p.skillTech)
                  .append(" keys=").append(World.hasRedKey).append('/').append(World.hasBlueKey).append(" type=").append(p.myType);
                sb.append(" bag=");
                if (PlayerEntity.inventory != null) for (uicards c : PlayerEntity.inventory) if (c != null && c.inUse) sb.append(c.myCardIdx).append('x').append(c.cardTurns).append(' ');
                sb.append(" deck(").append(World.playerDeckMax).append("/").append(World.playerDeckPhysicalSize).append(")=");
                if (World.playerDeck != null) for (int i = 0; i <= World.playerDeckMax && i < World.playerDeck.length; i++) {
                    uicards c = World.playerDeck[i];
                    if (c != null && c.inUse) sb.append(c.myCardIdx).append('x').append(c.cardTurns).append(' ');
                }
            }
        } catch (Throwable e) { sb.append(" (error ").append(e).append(')'); }
        sb.append(" | god=").append(god).append(" unlimited=").append(unlimited).append(" teleport=").append(teleport)
          .append(" speed=").append(speed).append(" map=").append(showMap)
          .append(" | fixes god=").append(godFixes).append(" exitPauses=").append(exitPauses).append(" unlimited=").append(unlimFixes)
          .append(" teleport=").append(teleFixes).append(" speedSkips=").append(speedSkips).append(" speedCards=").append(speedCards).append(" map=").append(mapFixes);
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
                "SPACE GRUNTS 2 TRAINER v" + VERSION + "     F9 hide",
                "F1  God mode                    " + onoff(god),
                "F2  Level up (press)",
                "F3  Unlimited cards/items/keys  " + onoff(unlimited),
                "F4  Unlimited Teleport (jump)   " + onoff(teleport),
                "F5  Speed x2 (extra step/card)  " + onoff(speed),
                "F6  Show whole level            " + onoff(showMap),
                "F8  Full heal (press)",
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
            if (god) sb.append(godPausedNearExit ? " god(paused at exit)" : " GOD");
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
            font.draw(batch, "Space Grunts 2 Trainer: F9 = menu", 16f * s, 52f * s);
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
            PlayerEntity p = myCanvas.myPlayer;
            switch (t[0]) {
                case "hurt": { // raw damage like a monster hit: energy drops, death check as the game does it
                    int o = p.energy; p.energy -= Integer.parseInt(t[1]); if (p.energy <= 0) { p.energy = 0; p.setDied(); }
                    log("dev hurt: energy " + o + " -> " + p.energy + " died=" + p.died + " (god=" + god + " boosted=" + boosted + ")"); break;
                }
                case "set":
                    if ("energy".equals(t[1])) p.energy = Integer.parseInt(t[2]);
                    else if ("max".equals(t[1])) p.maxEnergy = Integer.parseInt(t[2]);
                    else if ("pts".equals(t[1])) p.skillPoints = Integer.parseInt(t[2]);
                    else if ("xp".equals(t[1])) p.currentXP = Integer.parseInt(t[2]);
                    break;
                case "give": log("dev give -> " + World.addCardToDeck(Integer.parseInt(t[1]), false, false)); break;
                case "turns": { uicards c = findDeckCard(Integer.parseInt(t[1])); if (c != null) c.cardTurns = Integer.parseInt(t[2]); log("dev turns -> " + (c != null)); break; }
                case "goto": p.setPosition(Integer.parseInt(t[1]) << 4, (Integer.parseInt(t[2]) << 4) - 2); World.recalculateFOV = true; break;
                case "key": onKey(Integer.parseInt(t[1])); break;
                case "notut": java.util.Arrays.fill(Globals.tutorialSeen, true); log("dev notut: " + Globals.tutorialSeen.length + " tutorials marked seen"); break;
                case "diag": diag(); break;
                case "shot": pendingShot = t[1]; pendingShotDelay = 3; break;
                case "state": log("dev state=" + ArcadeCanvas.GameState + " turn=" + World.GameStateTurn); break;
                case "fight": { // start a card battle with the nearest fightable monster, as walking into it does
                    EntitySprite best = null; int bd = 1 << 30;
                    for (int i = 0; i <= MonsterEntityList.myListMax; i++) {
                        EntitySprite e = MonsterEntityList.myList[i];
                        if (e == null || e.died || e.settings == null || e.settings.length < 13 || e.settings[12] == 0 || e.aiState >= 903) continue;
                        if (t.length > 1 && e.myType != Integer.parseInt(t[1])) continue;
                        int d = Math.abs(e.tileX - p.tileX) + Math.abs(e.tileY - p.tileY);
                        if (d < bd) { bd = d; best = e; }
                    }
                    if (best == null) { log("dev fight: no fightable monster"); break; }
                    log("dev fight: monster type " + best.myType + "/" + best.subType + " at " + best.tileX + "," + best.tileY + " distance " + bd + " energy " + best.energy);
                    com.orangepixel.spacegrunts2.ui.uideck.init(best, best.allowedActions);
                    com.orangepixel.spacegrunts2.ui.uideck.attackAlien(best.tileX, best.tileY, p.tileX, p.tileY);
                    break;
                }
                case "near": {
                    StringBuilder sb = new StringBuilder("dev near (fightable within 12):");
                    for (int i = 0; i <= MonsterEntityList.myListMax; i++) {
                        EntitySprite e = MonsterEntityList.myList[i];
                        if (e == null || e.died || e.settings == null || e.settings.length < 13 || e.settings[12] == 0) continue;
                        int d = Math.abs(e.tileX - p.tileX) + Math.abs(e.tileY - p.tileY);
                        if (d <= 12) sb.append(' ').append(e.myType).append('/').append(e.subType).append('@').append(e.tileX).append(',').append(e.tileY).append(" d").append(d);
                    }
                    log(sb.toString()); break;
                }
                case "hand": {
                    StringBuilder sb = new StringBuilder("dev hand (state " + ArcadeCanvas.GameState + " hero " + p.energy + "/" + p.maxEnergy + "):");
                    if (uideck.myCards != null) for (uicards c : uideck.myCards) if (c != null && c.inUse) sb.append(' ').append(c.myCardIdx).append(c.allowAnotherTurn ? "+" : "").append('x').append(c.cardTurns);
                    log(sb.toString()); break;
                }                case "gotoexit": {
                    for (int i = 0; i <= MonsterEntityList.myListMax; i++) {
                        EntitySprite e = MonsterEntityList.myList[i];
                        if (e != null && !e.died && e.myType == ENT_EXIT) {
                            p.setPosition((e.tileX - 2) << 4, ((e.tileY) << 4) - 2); World.recalculateFOV = true;
                            log("dev gotoexit: exit at " + e.tileX + "," + e.tileY + " sub " + e.subType + " ai " + e.aiState + "; hero now " + p.tileX + "," + p.tileY); break;
                        }
                    }
                    break;
                }
                case "finish": World.doLevelDone = true; log("dev finish: doLevelDone set; energy " + p.energy + "/" + p.maxEnergy); break;
                case "monsters": {
                    StringBuilder sb = new StringBuilder("dev monsters:");
                    for (int i = 0; i <= MonsterEntityList.myListMax; i++) { EntitySprite e = MonsterEntityList.myList[i]; if (e != null && !e.died) sb.append(' ').append(e.myType).append('/').append(e.subType).append('@').append(e.tileX).append(',').append(e.tileY); }
                    log(sb.toString()); break;
                }
                case "names": log("dev names: 28=" + Globals.itemNames[CARD_TELEPORT] + " 44=" + Globals.itemNames[CARD_BEAMOUT] + " 11=" + Globals.itemNames[11] + " 12=" + Globals.itemNames[12] + " 25=" + Globals.itemNames[25]); break;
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
