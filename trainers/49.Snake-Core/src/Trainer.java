package drake.snakecore;

import com.badlogic.gdx.Gdx;
import com.badlogic.gdx.Input.Keys;
import com.badlogic.gdx.graphics.g2d.BitmapFont;
import com.badlogic.gdx.graphics.g2d.freetype.FreeTypeFontGenerator;
import com.badlogic.gdx.graphics.g2d.freetype.FreeTypeFontGenerator.FreeTypeFontParameter;
import com.badlogic.gdx.graphics.glutils.ShapeRenderer;
import com.orangepixel.snakecore.Globals;
import com.orangepixel.snakecore.World;
import com.orangepixel.snakecore.myCanvas;
import com.orangepixel.snakecore.ai.EntitySprite;
import com.orangepixel.snakecore.ai.MonsterEntityList;
import com.orangepixel.snakecore.ai.miniunit;
import com.orangepixel.snakecore.worldgenerator.WorldGenerator;
import com.orangepixel.utils.ArcadeCanvas;
import com.orangepixel.utils.GUI;
import com.orangepixel.utils.Render;
import java.io.StringReader;
import java.util.Properties;

public final class Trainer {
    private static boolean god, rich, items, fast, radar, vietnamese;
    private static boolean menu = true;
    private static final BitmapFont[] english = new BitmapFont[8];
    private static final BitmapFont[] vietnameseFonts = new BitmapFont[8];
    private static int fontCount;
    private static Properties strings;
    private static int lastState = -1;
    private static int noticeFrames;
    private static boolean tested;

    public static boolean god() { return god; }
    public static boolean collisionFailure(boolean failure) { return failure && !god; }
    public static int speed(int base) { return fast ? base * 2 : base; }
    public static int plasmaHudX(int original) {
        int width = GUI.calculateWidth(Integer.toString(World.coin), 1);
        return Math.min(original, Render.width - width - 7);
    }

    public static int keepShield(int next) { return items && next >= 0 ? next + 1 : next; }
    public static int pickupLifetime(int next, EntitySprite entity) {
        return items && entity.myType == 15 && next >= 0 ? next + 1 : next;
    }

    public static boolean blocked(miniunit unit, int direction) {
        if (!god || direction < 0 || direction > 3) return false;
        int x = (unit.x + 8) >> 4;
        int y = (unit.y + 16) >> 4;
        x += direction == 1 ? 1 : direction == 3 ? -1 : 0;
        y += direction == 2 ? 1 : direction == 0 ? -1 : 0;
        return x < 0 || x >= 96 || y < 0 || y >= 96 || World.isSolidTile(x, y);
    }

    public static String language(String original) {
        return vietnamese ? "vi" : original;
    }

    public static BitmapFont generateFonts(FreeTypeFontGenerator base, FreeTypeFontParameter parameter) {
        BitmapFont original = base.generateFont(parameter);
        var vietnameseGenerator = new FreeTypeFontGenerator(Gdx.files.internal("drake/snakecore/NotoSans.ttf"));
        try {
            String chars = parameter.characters;
            var glyphs = new StringBuilder(chars);
            for (char c = 0x00C0; c <= 0x01B0; c++) glyphs.append(c);
            for (char c = 0x1EA0; c <= 0x1EF9; c++) glyphs.append(c);
            parameter.characters = glyphs.toString();
            BitmapFont localized = vietnameseGenerator.generateFont(parameter);
            parameter.characters = chars;
            localized.getData().markupEnabled = true;
            english[fontCount] = original;
            vietnameseFonts[fontCount++] = localized;
        } finally {
            vietnameseGenerator.dispose();
        }
        return original;
    }

    public static String translate(String input) {
        if (!vietnamese || input == null || input.isEmpty()) return input;
        if (strings == null) {
            strings = new Properties();
            try {
                strings.load(new StringReader(Gdx.files.internal("drake/snakecore/ui_vi.properties").readString("UTF-8")));
            } catch (java.io.IOException e) {
                throw new IllegalStateException(e);
            }
        }
        String exact = strings.getProperty(input);
        if (exact != null) return exact;
        if (input.startsWith("PRESS ") && input.endsWith(" TO START"))
            return "NHẤN " + input.substring(6, input.length() - 9).trim() + " ĐỂ BẮT ĐẦU";
        if (input.startsWith("PRESS ") && input.endsWith(" TO CONTINUE"))
            return "NHẤN " + input.substring(6, input.length() - 12).trim() + " ĐỂ TIẾP TỤC";
        for (String prefix : new String[]{"Upgrade credits:", "Upgrade:", "Mode:", "TIME BONUS:", "Deaths left:", "Soldiers:", "Targets:"}) {
            if (input.startsWith(prefix)) return strings.getProperty(prefix, prefix) + input.substring(prefix.length());
        }
        return input.replace("]:SELECT[]", "]:CHỌN[]").replace("]:BACK[]", "]:VỀ[]")
            .replace("]CLOSE[]", "]ĐÓNG[]").replace(":OPTIONS", ":TÙY CHỌN");
    }

    private static void toggleLanguage() {
        vietnamese = !vietnamese;
        System.arraycopy(vietnamese ? vietnameseFonts : english, 0, GUI.fonts, 0, fontCount);
        Globals.fetchLocalization();
    }

    private static boolean canUsePlasma(int state) {
        return state == 7 || state == 18 || state == 19 || state == 20 || state == 23;
    }

    public static void frame() {
        if (!Globals.fetchedLocale || fontCount == 0) return;
        int state = ArcadeCanvas.GameState;
        if (Gdx.input.isKeyJustPressed(Keys.F1)) god = !god;
        if (Gdx.input.isKeyJustPressed(Keys.F2) && canUsePlasma(state)) {
            World.addCoin(Math.min(500, Integer.MAX_VALUE - Math.max(0, World.coin)));
            noticeFrames = 100;
        }
        if (Gdx.input.isKeyJustPressed(Keys.F3)) rich = !rich;
        if (Gdx.input.isKeyJustPressed(Keys.F4)) items = !items;
        if (Gdx.input.isKeyJustPressed(Keys.F5)) fast = !fast;
        if (Gdx.input.isKeyJustPressed(Keys.F6)) radar = !radar;
        if (Gdx.input.isKeyJustPressed(Keys.F7) && state == 7) heal();
        if (Gdx.input.isKeyJustPressed(Keys.F11)) menu = !menu;
        if (Gdx.input.isKeyJustPressed(Keys.F12)) toggleLanguage();
        if (rich && canUsePlasma(state) && World.coin < 9999) World.addCoin(9999 - World.coin);
        if (noticeFrames > 0) --noticeFrames;
        if (state == 5 && lastState != 5 && Boolean.getBoolean("drake.snakecore.selftest") && !tested) {
            tested = true;
            selfTest();
        }
        lastState = state;
        drawOverlay(state);
    }

    private static void heal() {
        for (miniunit unit : myCanvas.myArmy)
            if (unit.inUse && !unit.died) unit.increaseEnergy(unit.maxEnergy);
    }

    private static String status(boolean enabled) {
        return enabled ? "[GREEN]" + (vietnamese ? "BẬT" : "ON") + "[]" : vietnamese ? "TẮT" : "OFF";
    }

    private static void drawOverlay(int state) {
        boolean center = GUI.globalCentered, right = GUI.rightAlign, wrap = GUI.globalWrap;
        int alpha = Render.globalAlpha, red = Render.globalRed, green = Render.globalGreen, blue = Render.globalBlue;
        GUI.globalCentered = GUI.rightAlign = GUI.globalWrap = false;
        try {
            if (radar && state == 7) drawMap();
            if (menu && state >= 4 && state != 25) drawMenu(state);
        } finally {
            GUI.globalCentered = center;
            GUI.rightAlign = right;
            GUI.globalWrap = wrap;
            Render.setARGB(alpha, red, green, blue);
        }
    }

    private static void drawMenu(int state) {
        Render.setARGB(222, 12, 18, 30);
        Render.fillRect(6, 34, 185, 115);
        Render.setAlpha(255);
        String[] rows = vietnamese
            ? new String[]{"[CYAN]SNAKE CORE  /  TRAINER[]", "F1  Bất tử", "F2  +500 Plasma", "F3  Plasma vô hạn", "F4  Duy trì vật phẩm", "F5  Tốc độ đội hình ×2", "F6  Bản đồ vật phẩm", "F7  Hồi máu cả đội", "F11  Ẩn   F12  English"}
            : new String[]{"[CYAN]SNAKE CORE  /  TRAINER[]", "F1  God mode", "F2  +500 Plasma", "F3  Unlimited Plasma", "F4  Persistent pickups", "F5  Squad speed x2", "F6  Pickup map", "F7  Heal squad", "F11  Hide   F12  Vietnamese"};
        boolean[] states = {god, rich, items, fast, radar};
        int toggle = 0;
        for (int row = 0; row < rows.length; row++) {
            int y = 39 + row * 12;
            GUI.renderText(rows[row], 0, 12, y, 170, 0);
            if (row == 1 || row >= 3 && row <= 6)
                GUI.renderText(status(states[toggle++]), 0, 154, y, 32, 0);
            if (row == 2 && noticeFrames > 0 && canUsePlasma(state))
                GUI.renderText("[GREEN]+500[]", 0, 154, y, 32, 0);
        }
    }

    private static void drawMap() {
        int left = WorldGenerator.mapX, top = WorldGenerator.mapY;
        int width = WorldGenerator.screenWidth, height = WorldGenerator.screenHeight;
        if (width < 1 || height < 1) return;
        float scale = Math.min(4f, 89f / Math.max(width, height));
        int mapWidth = (int) Math.ceil(width * scale);
        int mapHeight = (int) Math.ceil(height * scale);
        int x = Render.width - mapWidth - 9, y = 35;
        Render.setARGB(233, 12, 18, 30);
        Render.fillRect(x - 4, y - 4, mapWidth + 8, mapHeight + 17);
        Render.endBatch();
        var shape = Render.shapeRenderer;
        shape.setProjectionMatrix(Render.camera.combined);
        shape.begin(ShapeRenderer.ShapeType.Filled);
        for (int row = 0; row < height; row++) {
            for (int col = 0; col < width; col++) {
                var tile = World.tileMap[left + col + (top + row) * 96];
                if (tile.tile == 0) shape.setColor(.13f, .19f, .25f, 1);
                else shape.setColor(.38f, .47f, .55f, 1);
                shape.rect(x + col * scale, y + row * scale, scale, scale);
            }
        }
        for (EntitySprite entity : MonsterEntityList.myList) {
            if (entity == null || entity.deleted || entity.died || (entity.myType != 15 && entity.myType != 12)) continue;
            shape.setColor(entity.myType == 15 && entity.subType == 5 ? .3f : 1, .8f, .25f, 1);
            dot(shape, entity, x, y, scale, left, top, width, height);
        }
        shape.setColor(.32f, .9f, 1, 1);
        dot(shape, myCanvas.myArmy[0], x, y, scale, left, top, width, height);
        shape.end();
        Render.setAlpha(255);
        GUI.renderText(vietnamese ? "VẬT PHẨM" : "PICKUPS", 0, x, y + mapHeight + 2, mapWidth, 0);
    }

    private static void dot(ShapeRenderer shape, EntitySprite entity, int x, int y, float scale,
                            int left, int top, int width, int height) {
        int col = ((entity.x + entity.w / 2) >> 4) - left;
        int row = ((entity.y + entity.h / 2) >> 4) - top;
        if (col >= 0 && col < width && row >= 0 && row < height)
            shape.rect(x + col * scale, y + row * scale, scale, scale);
    }

    private static void selfTest() {
        if (speed(16) != 16 || !collisionFailure(true) || keepShield(20) != 20)
            throw new AssertionError("Vanilla trainer defaults");
        fast = god = items = true;
        if (speed(16) != 32 || collisionFailure(true) || keepShield(20) != 21)
            throw new AssertionError("Trainer feature state");
        fast = god = items = false;
        toggleLanguage();
        if (!"vi".equals(language("en")) || !"CÀI ĐẶT".equals(translate("SETTINGS"))
                || !GUI.fonts[0].getData().hasGlyph('Ệ'))
            throw new AssertionError("Vietnamese text and glyphs");
        toggleLanguage();
        System.out.println("SNAKECORE_SELFTEST_PASS");
    }
}
