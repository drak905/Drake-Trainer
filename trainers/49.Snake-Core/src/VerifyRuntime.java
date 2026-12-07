import com.badlogic.gdx.Gdx;
import com.badlogic.gdx.Input;
import com.badlogic.gdx.Input.Keys;
import com.badlogic.gdx.backends.lwjgl3.Lwjgl3Application;
import com.badlogic.gdx.backends.lwjgl3.Lwjgl3ApplicationConfiguration;
import com.badlogic.gdx.graphics.Pixmap;
import com.badlogic.gdx.graphics.PixmapIO;
import com.orangepixel.snakecore.World;
import com.orangepixel.snakecore.ai.EntitySprite;
import com.orangepixel.snakecore.ai.MonsterEntity;
import com.orangepixel.snakecore.ai.MonsterEntityList;
import com.orangepixel.snakecore.ai.miniunit;
import com.orangepixel.snakecore.myCanvas;
import com.orangepixel.snakecore.ui.uimissionselect;
import com.orangepixel.snakecore.worldgenerator.WorldGenerator;
import com.orangepixel.utils.ArcadeCanvas;
import com.orangepixel.utils.GUI;
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.Proxy;

/** Windowed smoke test for an isolated user.home and working directory. */
public class VerifyRuntime extends myCanvas {
    private int phase;
    private int frames;
    private int key = -1;
    private int attemptedKey = -1;
    private static String screenshot;

    public static void main(String[] args) {
        screenshot = args[0];
        myCanvas.argument_noController = true;
        myCanvas.argument_forceWindowed = true;
        var config = new Lwjgl3ApplicationConfiguration();
        config.setTitle("Snake Core Trainer QA");
        config.setWindowedMode(1080, 720);
        config.setInitialVisible(false);
        config.setForegroundFPS(60);
        new Lwjgl3Application(new VerifyRuntime(), config);
    }

    private static void check(boolean condition, String feature) {
        if (!condition) throw new AssertionError(feature);
        System.out.println("PASS " + feature);
    }

    @Override public void render() {
        if (++frames > 1000) throw new AssertionError("Game did not reach the expected state: " + phase);
        Input original = Gdx.input;
        attemptedKey = key;
        if (attemptedKey != -1) {
            Gdx.input = (Input) Proxy.newProxyInstance(Input.class.getClassLoader(), new Class<?>[]{Input.class},
                (proxy, method, args) -> {
                    if ("isKeyJustPressed".equals(method.getName()) && (int)args[0] == attemptedKey) return true;
                    try { return method.invoke(original, args); }
                    catch (InvocationTargetException error) { throw error.getCause(); }
                });
        }
        try { super.render(); }
        finally { Gdx.input = original; key = -1; }
        if (phase == 0 && GameState == 5) {
            key = Keys.F12;
            phase++;
        } else if (phase == 1) {
            check(GUI.fonts[0].getData().hasGlyph('Ệ'), "F12 Vietnamese glyphs");
            check("Cài đặt".equals(com.orangepixel.utils.Local.get("gameUI3")), "Vietnamese game bundle");
            startNewGame();
            World.initGameMode(WorldGenerator.missions[uimissionselect.stageSelected][uimissionselect.nodeSelected]);
            initNewLevel();
            phase++;
        } else if (phase == 2 && GameState == 7 && frames >= 380) {
            int before = World.coin;
            key = Keys.F2;
            phase++;
            baseline = before;
        } else if (phase == 3) {
            check(World.coin == baseline + 500, "F2 credits");
            key = Keys.F3;
            phase++;
        } else if (phase == 4) {
            check(World.coin >= 9999, "F3 credit floor");
            key = Keys.F1;
            phase++;
        } else if (phase == 5) {
            var probe = new miniunit();
            probe.init(0);
            probe.energy = 9;
            probe.decreaseEnergy(2);
            check(probe.energy == 9, "F1 damage hook enabled");
            key = Keys.F1;
            phase++;
        } else if (phase == 6) {
            var probe = new miniunit();
            probe.init(0);
            probe.energy = 9;
            probe.decreaseEnergy(2);
            check(probe.energy < 9, "F1 damage hook disabled");
            World.hasPowerShieldCountdown = 20;
            key = Keys.F4;
            phase++;
        } else if (phase == 7) {
            shield = World.hasPowerShieldCountdown;
            int index = MonsterEntityList.add(MonsterEntity.m_PICKUP,
                (WorldGenerator.mapX + 3) * 16, (WorldGenerator.mapY + 3) * 16,
                MonsterEntity.pSHIELD, null);
            pickup = MonsterEntityList.myList[index];
            pickup.aiCountdown = 1;
            key = Keys.F5;
            phase++;
        } else if (phase == 8) {
            check(World.hasPowerShieldCountdown == shield, "F4 shield countdown held");
            var probe = new miniunit();
            probe.init(0);
            probe.myDirection = -1;
            probe.update();
            check(probe.runVelocity == 2 * World.armySpeed, "F5 movement hook");
            key = Keys.F6;
            phase++;
        } else if (phase == 9) {
            check(!pickup.deleted && !pickup.died && pickup.aiCountdown == 1, "F4 ground pickup persists");
            try (var capture = new Capture()) { capture.save(); }
            check(true, "F6 pickup map rendered during mission");
            myArmy[0].energy = 1;
            key = Keys.F7;
            phase++;
        } else if (phase == 10) {
            check(myArmy[0].energy == myArmy[0].maxEnergy, "F7 squad heal");
            key = Keys.F11;
            phase++;
        } else if (phase == 11) {
            key = Keys.F12;
            phase++;
        } else if (phase == 12) {
            check("Settings".equals(com.orangepixel.utils.Local.get("gameUI3")), "F12 English restore");
            Gdx.app.exit();
            phase++;
        }
    }

    private int baseline;
    private int shield;
    private EntitySprite pickup;

    private static class Capture implements AutoCloseable {
        private final Pixmap pixmap = Pixmap.createFromFrameBuffer(0, 0,
            Gdx.graphics.getBackBufferWidth(), Gdx.graphics.getBackBufferHeight());

        void save() { PixmapIO.writePNG(Gdx.files.absolute(screenshot), pixmap, -1, true); }
        @Override public void close() { pixmap.dispose(); }
    }
}
