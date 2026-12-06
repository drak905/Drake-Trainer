/*
 * Decompiled with CFR 0.152.
 */
package com.orangepixel.utils;

import com.badlogic.gdx.Gdx;
import com.badlogic.gdx.Input;
import com.badlogic.gdx.graphics.Color;
import com.badlogic.gdx.graphics.Texture;
import com.badlogic.gdx.graphics.g2d.Batch;
import com.badlogic.gdx.graphics.g2d.BitmapFont;
import com.badlogic.gdx.graphics.g2d.GlyphLayout;
import com.badlogic.gdx.graphics.g2d.freetype.FreeTypeFontGenerator;
import com.orangepixel.controller.GameInput;
import com.orangepixel.spacegrunts2.Globals;
import com.orangepixel.utils.Audio;
import com.orangepixel.utils.GUIListener;
import com.orangepixel.utils.Render;
import java.util.regex.Pattern;

public class GUI {
    public static Texture guiImage;
    public static int textCenter;
    public static int menuSelectedItem;
    public static int menuSelectedItem2;
    public static String menuSelectionTitle;
    public static int groupdItemSelected;
    public static int avatarID;
    public static int lastLineCount;
    public static int lastLineWidth;
    public static boolean globalWrap;
    public static boolean globalCentered;
    public static boolean rightAlign;
    private static int fontYOffset;
    private static int fontWidth;
    private static int fontWidthSprite;
    public static int fontScale;
    private static int lastFontID;
    public static BitmapFont[] fonts;
    private static int fontLoadedCount;
    private static GlyphLayout layout;
    private static int lastWidthCalculated;
    private static int currentItem;
    public static int buttonHover;

    public static final void initGui(String fileName) {
        globalCentered = false;
        globalWrap = true;
        rightAlign = false;
        guiImage = new Texture(Gdx.files.internal(fileName), true);
        avatarID = 0;
        layout = new GlyphLayout();
        fonts = new BitmapFont[8];
        fontLoadedCount = -1;
    }

    public static final void loadFont(String fileName, Color mColor, int mSize, boolean hasBorder, boolean hasShadow) {
        if (fontLoadedCount == 8) {
            return;
        }
        FreeTypeFontGenerator generator = new FreeTypeFontGenerator(Gdx.files.internal(fileName));
        FreeTypeFontGenerator.FreeTypeFontParameter parameter = new FreeTypeFontGenerator.FreeTypeFontParameter();
        parameter.size = mSize;
        parameter.characters = ViText.EXTRA_CHARS;
        parameter.color = mColor;
        parameter.flip = true;
        parameter.genMipMaps = false;
        parameter.kerning = false;
        parameter.spaceY = 0;
        parameter.spaceX = 0;
        parameter.minFilter = Texture.TextureFilter.Nearest;
        parameter.magFilter = Texture.TextureFilter.Nearest;
        if (hasShadow) {
            parameter.shadowColor = Color.BLACK;
            parameter.shadowOffsetX = 1;
            parameter.shadowOffsetY = 1;
        }
        if (hasBorder) {
            parameter.borderColor = Color.BLACK;
            parameter.borderWidth = 1.0f;
        }
        GUI.fonts[++GUI.fontLoadedCount] = generator.generateFont(parameter);
        GUI.fonts[GUI.fontLoadedCount].getData().markupEnabled = true;
    }

    private static final void renderBar(int myX, int myY, int value, int minValue, int maxvalue) {
        float percent = 86.0f / (float)(maxvalue - minValue) * (float)(value - minValue);
        if (menuSelectedItem != menuSelectedItem2) {
            Render.setARGB(255, 96, 96, 96);
        } else {
            Render.setARGB(255, 240, 117, 8);
        }
        Render.fillRect(myX + 80, myY + 1, (int)percent, 9);
    }

    public static final int renderButton(int myx, int myy, int keyboardIDX, boolean renderBackground, int fontID) {
        return GUI.renderButton(myx, myy += (int)(GUI.layout.height / 2.0f) + (int)GUI.fonts[fontID].getData().ascent - 3, keyboardIDX, renderBackground);
    }

    public static final int renderButton(int myx, int myy, int keyboardIDX, boolean renderBackground) {
        if (guiImage == null) {
            Globals.debug("[ERROR]GUI: Image not initialised, make sure to call GUI.initGui()");
            return -1;
        }
        int w = 11;
        if (GameInput.keyboardConfig[keyboardIDX] == 111 || GameInput.keyboardConfig[keyboardIDX] == 61 || GameInput.keyboardConfig[keyboardIDX] == 62) {
            if (renderBackground) {
                Render.dest.set(myx, myy - 1, myx + 19, myy + 8);
                Render.src.set(160, 23, 179, 32);
                Render.drawBitmap(guiImage, false);
            }
            switch (GameInput.keyboardConfig[keyboardIDX]) {
                case 111: {
                    Render.dest.set(myx, myy - 1, myx + 18, myy + 8);
                    Render.src.set(60, 23, 78, 32);
                    Render.drawBitmap(guiImage, false);
                    break;
                }
                case 61: {
                    Render.dest.set(myx, myy - 1, myx + 18, myy + 8);
                    Render.src.set(189, 23, 207, 32);
                    Render.drawBitmap(guiImage, false);
                    break;
                }
                case 62: {
                    Render.dest.set(myx + 2, myy, myx + 16, myy + 6);
                    Render.src.set(0, 34, 15, 40);
                    Render.drawBitmap(guiImage, false);
                    break;
                }
            }
            return 19;
        }
        if (Input.Keys.toString(GameInput.keyboardConfig[keyboardIDX]).toLowerCase().contains("NUMPAD_")) {
            int CharValue = GameInput.keyboardConfig[keyboardIDX] - 144;
            Render.dest.set(myx + 8, myy + 1, myx + 14, myy + 8);
            Render.src.set(162 + CharValue * 6, 16, 167 + CharValue * 6, 23);
            Render.drawBitmap(guiImage, false);
            return 21;
        }
        if (GameInput.keyboardConfig[keyboardIDX] == 66) {
            if (renderBackground) {
                Render.dest.set(myx, myy - 1, myx + 9, myy + 8);
                Render.src.set(40, 23, 49, 32);
                Render.drawBitmap(guiImage, false);
            }
            Render.dest.set(myx + 1, myy + 1, myx + 7, myy + 8);
            Render.src.set(152, 25, 158, 32);
            Render.drawBitmap(guiImage, false);
        } else if (GameInput.keyboardConfig[keyboardIDX] == 21) {
            if (renderBackground) {
                Render.dest.set(myx, myy - 1, myx + 9, myy + 8);
                Render.src.set(40, 23, 49, 32);
                Render.drawBitmap(guiImage, false);
            }
            Render.dest.set(myx + 3, myy + 1, myx + 7, myy + 6);
            Render.src.set(129, 25, 133, 30);
            Render.drawBitmap(guiImage, false);
        } else if (GameInput.keyboardConfig[keyboardIDX] == 22) {
            if (renderBackground) {
                Render.dest.set(myx, myy - 1, myx + 9, myy + 8);
                Render.src.set(40, 23, 49, 32);
                Render.drawBitmap(guiImage, false);
            }
            Render.dest.set(myx + 3, myy + 1, myx + 7, myy + 6);
            Render.src.set(135, 25, 139, 30);
            Render.drawBitmap(guiImage, false);
        } else if (GameInput.keyboardConfig[keyboardIDX] == 19) {
            if (renderBackground) {
                Render.dest.set(myx, myy - 1, myx + 9, myy + 8);
                Render.src.set(40, 23, 49, 32);
                Render.drawBitmap(guiImage, false);
            }
            Render.dest.set(myx + 2, myy + 2, myx + 7, myy + 6);
            Render.src.set(179, 23, 184, 27);
            Render.drawBitmap(guiImage, false);
        } else if (GameInput.keyboardConfig[keyboardIDX] == 20) {
            if (renderBackground) {
                Render.dest.set(myx, myy - 1, myx + 9, myy + 8);
                Render.src.set(40, 23, 49, 32);
                Render.drawBitmap(guiImage, false);
            }
            Render.dest.set(myx + 2, myy + 2, myx + 7, myy + 6);
            Render.src.set(179, 28, 184, 32);
            Render.drawBitmap(guiImage, false);
        } else {
            if (GameInput.keyboardConfig[keyboardIDX] >= 131 && GameInput.keyboardConfig[keyboardIDX] <= 142) {
                if (renderBackground) {
                    Render.dest.set(myx, myy - 1, myx + 19, myy + 8);
                    Render.src.set(160, 23, 179, 32);
                    Render.drawBitmap(guiImage, false);
                }
                Render.dest.set(myx + 2, myy + 1, myx + 7, myy + 8);
                Render.src.set(30, 16, 35, 23);
                Render.drawBitmap(guiImage, false);
                int CharValue = GameInput.keyboardConfig[keyboardIDX] - 131;
                Render.dest.set(myx + 8, myy + 1, myx + 14, myy + 8);
                Render.src.set(162 + CharValue * 6, 16, 167 + CharValue * 6, 23);
                Render.drawBitmap(guiImage, false);
                return 21;
            }
            int CharValue = Input.Keys.toString(GameInput.keyboardConfig[keyboardIDX]).charAt(0);
            if (renderBackground) {
                Render.dest.set(myx, myy - 1, myx + 9, myy + 8);
                Render.src.set(40, 23, 49, 32);
                Render.drawBitmap(guiImage, false);
            }
            if (CharValue >= 65 && CharValue <= 91) {
                Render.dest.set(myx + 2, myy + 1, myx + 7, myy + 8);
                Render.src.set((CharValue -= 65) * 6, 16, CharValue * 6 + 5, 23);
                Render.drawBitmap(guiImage, false);
            } else if (CharValue >= 48 && CharValue <= 58) {
                Render.dest.set(myx + 2, myy + 1, myx + 7, myy + 8);
                Render.src.set(156 + (CharValue -= 48) * 6, 16, 161 + CharValue * 6, 23);
                Render.drawBitmap(guiImage, false);
            }
        }
        return w;
    }

    public static final void calculateFont(int fontID) {
        fontYOffset = fontID * 8;
        if (fontID == 3) {
            fontYOffset = 32;
            fontWidth = 7;
            fontWidthSprite = 7;
        } else if (fontID == 2) {
            fontWidth = 6;
            fontWidthSprite = 6;
        } else if (fontID == 4) {
            fontWidth = 7;
            fontWidthSprite = 7;
        } else if (fontID == 5 || fontID == 6) {
            fontWidth = 5;
            fontWidthSprite = 6;
        } else if (fontID == 7) {
            fontWidth = 10;
            fontWidthSprite = 12;
            fontYOffset = 56;
        } else {
            fontWidth = 4;
            fontWidthSprite = 6;
        }
    }

    public static final int calculateWidth(String myText, int fontID) {
        myText = ViText.tr(myText);
        return GUI.calcWidth(myText, fontID);
    }

    private static final int calcWidth(String myText, int fontID) {
        if (fontID > fontLoadedCount) {
            fontID = 0;
        }
        layout.setText(fonts[fontID], myText, 0, myText.length(), Color.WHITE, 2800.0f, 8, false, "");
        return (int)GUI.layout.width;
    }

    public static final int calculateHeight(String myText, int myWidth, int fontID) {
        myText = ViText.tr(myText);
        if (fontID > fontLoadedCount) {
            fontID = 0;
        }
        layout.setText(fonts[fontID], myText, 0, myText.length(), fonts[fontID].getColor(), myWidth, 8, true, null);
        return (int)GUI.layout.height;
    }

    public static final void fetchPossibleLength(String myText, int currentLength) {
    }

    public static final int getLastTextHeight() {
        return (int)GUI.layout.height;
    }

    public static final int getLastTextWidth() {
        return (int)GUI.layout.width;
    }

    public static final void setCentered(boolean doCenter) {
        globalCentered = doCenter;
    }

    public static final void setWrap(boolean doWrap) {
        globalWrap = doWrap;
    }

    public static final void setRightAligned(boolean doAlign) {
        rightAlign = doAlign;
    }

    public static final void renderText(String myText, int startCharacter, int myX, int myY, int myWidth, int fontID) {
        ViText.pollToggle();
        if (startCharacter == 0) {
            myText = ViText.tr(myText);
        } else if (startCharacter > myText.length()) {
            startCharacter = 0;
        }
        globalWrap = true;
        int hAlign = 10;
        if (myX == textCenter || globalCentered) {
            hAlign = 1;
        }
        if (rightAlign) {
            hAlign = 18;
        }
        if (fontID > fontLoadedCount) {
            fontID = 0;
        }
        lastFontID = fontID;
        if (Render.globalTexture != guiImage) {
            Render.endBatch();
            Render.startBatch(guiImage);
        }
        if (myX == textCenter) {
            myX = (Render.width >> 1) - (GUI.calculateWidth(myText, fontID) >> 1);
        }
        if (myText.indexOf("~") >= 0) {
            String[] parts = myText.split("~");
            for (int i = 0; i < parts.length; ++i) {
                if (i > 0) {
                    char charValue = parts[i].charAt(0);
                    parts[i] = parts[i].substring(1);
                    int centeredY = myY + (int)(GUI.layout.height / 2.0f) + (int)GUI.fonts[fontID].getData().ascent;
                    myX += GUI.renderButtonInfo(myX, centeredY, charValue);
                }
                fonts[fontID].setColor(1.0f, 1.0f, 1.0f, (float)Render.globalAlpha / 255.0f);
                layout.setText(fonts[fontID], parts[i], 0, parts[i].length(), fonts[fontID].getColor(), myWidth, hAlign, globalWrap, null);
                Render.setAlpha(Render.globalAlpha);
                fonts[fontID].draw((Batch)Render.batch, layout, (float)myX, (float)myY);
                myX = (int)((float)myX + GUI.layout.width);
            }
        } else {
            fonts[fontID].setColor(1.0f, 1.0f, 1.0f, (float)Render.globalAlpha / 255.0f);
            layout.setText(fonts[fontID], myText, startCharacter, myText.length(), fonts[fontID].getColor(), myWidth, hAlign, globalWrap, null);
            Render.setAlpha(Render.globalAlpha);
            fonts[fontID].draw((Batch)Render.batch, layout, (float)myX, (float)myY);
        }
        Render.endBatch();
    }

    public static final void renderText(String myText, int startCharacter, int myX, int myY, int myWidth, int myLineCount, int fontID) {
        GUI.renderText(myText, startCharacter, myX, myY, myWidth, fontID);
    }

    public static final void slowTick(String myText, int tickerLength, int myX, int myY, int myWidth, int fontID) {
        myText = ViText.tr(myText);
        if (tickerLength > myText.length()) {
            tickerLength = myText.length();
        }
        int hAlign = 10;
        if (myX == textCenter || globalCentered) {
            hAlign = 1;
        }
        if (rightAlign) {
            hAlign = 16;
        }
        if (fontID > fontLoadedCount) {
            fontID = 0;
        }
        lastFontID = fontID;
        if (Render.globalTexture != guiImage) {
            Render.endBatch();
            Render.startBatch(guiImage);
        }
        if (myX == textCenter) {
            myX = (Render.width >> 1) - (GUI.calculateWidth(myText, fontID) >> 1);
        }
        fonts[fontID].setColor(1.0f, 1.0f, 1.0f, (float)Render.globalAlpha / 255.0f);
        layout.setText(fonts[fontID], myText, 0, tickerLength, fonts[fontID].getColor(), myWidth, hAlign, true, null);
        Render.setAlpha(Render.globalAlpha);
        fonts[fontID].draw((Batch)Render.batch, layout, (float)myX, (float)myY);
        Render.endBatch();
    }

    public static final void renderMenuBar(int myX, int myY, int myW, boolean isSelected) {
        Render.setAlpha(255);
        if (isSelected) {
            Render.dest.set(myX -= 8, myY -= 2, myX + 180, myY + 16);
            Render.src.set(85, 38, 265, 54);
            Render.drawBitmap(guiImage, false);
        } else {
            Render.dest.set(myX -= 8, myY -= 2, myX + 180, myY + 16);
            Render.src.set(85, 54, 265, 70);
            Render.drawBitmap(guiImage, false);
        }
        Render.setAlpha(255);
    }

    public static final void renderMenuBarNarrow(int myX, int myY, int myW, boolean isSelected) {
        Render.setAlpha(255);
        if (isSelected) {
            Render.dest.set(myX -= 8, myY += 2, myX + 120, myY + 16);
            Render.src.set(144, 74, 264, 90);
            Render.drawBitmap(guiImage, false);
        } else {
            Render.dest.set(myX -= 8, myY += 2, myX + 120, myY + 16);
            Render.src.set(144, 90, 264, 106);
            Render.drawBitmap(guiImage, false);
        }
        Render.setAlpha(255);
    }

    public static final void renderMenuOptionThin(String title, int myX, int mY, GUIListener myListener) {
        GUI.setCentered(false);
        if (GameInput.touchReleased && GameInput.touchX >= (float)myX && GameInput.touchX <= (float)(myX + 160) && GameInput.touchY >= (float)(mY - 4) && GameInput.touchY <= (float)(mY + 14) && menuSelectedItem != menuSelectedItem2 && GameInput.touchReleased) {
            menuSelectedItem = menuSelectedItem2;
        } else if (GameInput.isTouchscreen) {
            menuSelectedItem = -1;
        }
        if (GameInput.isMouse && GameInput.cursorX >= (float)myX && GameInput.cursorX <= (float)(myX + 160) && GameInput.cursorY >= (float)(mY - 1) && GameInput.cursorY <= (float)(mY + 10)) {
            menuSelectedItem = menuSelectedItem2;
        } else if (GameInput.isMouse && menuSelectedItem == menuSelectedItem2) {
            menuSelectedItem = -1;
        }
        GUI.renderMenuBar(myX, mY, 112, menuSelectedItem == menuSelectedItem2);
        if (menuSelectedItem != menuSelectedItem2) {
            Render.setAlpha(128);
        }
        GUI.renderText(title, 0, myX + 16, mY, Render.width, 0);
        Render.setAlpha(255);
        if (menuSelectedItem == menuSelectedItem2 && (GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA] && !GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] || GameInput.isTouchscreen && GameInput.touchReleased || GameInput.mbLeft && !GameInput.mbLeftLocked || GameInput.keyboardPressed[GameInput.kbGUISelect] && !GameInput.keyboardLocked[GameInput.kbGUISelect] || GameInput.keyboardPressed[GameInput.kbAction] && !GameInput.keyboardLocked[GameInput.kbAction])) {
            GameInput.touchReleased = false;
            if (GameInput.mbLeft) {
                GameInput.mbLeftLocked = true;
            }
            if (GameInput.keyboardPressed[GameInput.kbGUISelect] || GameInput.keyboardPressed[GameInput.kbAction]) {
                GameInput.keyboardLocked[GameInput.kbGUISelect] = true;
                GameInput.keyboardLocked[GameInput.kbAction] = true;
            } else if (GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA]) {
                GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] = true;
            }
            Audio.playUISelect();
            menuSelectedItem = 0;
            myListener.onSelected();
        }
        ++menuSelectedItem2;
    }

    public static final void renderMenuOptionThinNarrow(String title, int myX, int mY, GUIListener myListener) {
        GUI.setCentered(false);
        if (GameInput.touchReleased && GameInput.touchX >= (float)myX && GameInput.touchX <= (float)(myX + 120) && GameInput.touchY >= (float)(mY - 4) && GameInput.touchY <= (float)(mY + 14) && menuSelectedItem != menuSelectedItem2 && GameInput.touchReleased) {
            menuSelectedItem = menuSelectedItem2;
        } else if (GameInput.isTouchscreen) {
            menuSelectedItem = -1;
        }
        if (GameInput.cursorX >= (float)myX && GameInput.cursorX <= (float)(myX + 120) && GameInput.cursorY >= (float)(mY - 1) && GameInput.cursorY <= (float)(mY + 10)) {
            menuSelectedItem = menuSelectedItem2;
        } else if (GameInput.isMouse && menuSelectedItem == menuSelectedItem2) {
            menuSelectedItem = -1;
        }
        GUI.renderMenuBarNarrow(myX, mY, 112, menuSelectedItem == menuSelectedItem2);
        if (menuSelectedItem != menuSelectedItem2) {
            Render.setAlpha(128);
        }
        GUI.renderText(title, 0, myX + 8, mY, Render.width, 0);
        Render.setAlpha(255);
        if (menuSelectedItem == menuSelectedItem2 && (GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA] && !GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] || GameInput.isTouchscreen && GameInput.touchReleased || GameInput.mbLeft && !GameInput.mbLeftLocked || GameInput.keyboardPressed[GameInput.kbGUISelect] && !GameInput.keyboardLocked[GameInput.kbGUISelect] || GameInput.keyboardPressed[GameInput.kbAction] && !GameInput.keyboardLocked[GameInput.kbAction])) {
            GameInput.touchReleased = false;
            if (GameInput.mbLeft) {
                GameInput.mbLeftLocked = true;
            }
            if (GameInput.keyboardPressed[GameInput.kbGUISelect] || GameInput.keyboardPressed[GameInput.kbAction]) {
                GameInput.keyboardLocked[GameInput.kbGUISelect] = true;
                GameInput.keyboardLocked[GameInput.kbAction] = true;
            } else if (GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA]) {
                GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] = true;
            }
            Audio.playUISelect();
            menuSelectedItem = 0;
            myListener.onSelected();
        }
        ++menuSelectedItem2;
    }

    public static final void renderMenuOptionProgress(String title, int myX, int myY, int Value2, int MinValue, int MaxValue, GUIListener myListener) {
        boolean mLeft = false;
        boolean mRight = false;
        if (GameInput.touchReleased && GameInput.touchX >= (float)(myX - 20) && GameInput.touchX <= (float)(myX + 200) && GameInput.touchY >= (float)myY && GameInput.touchY <= (float)(myY + 26)) {
            GameInput.touchReleased = false;
            menuSelectedItem = menuSelectedItem2;
            if (GameInput.touchX >= (float)(myX - 20) && GameInput.touchX <= (float)(myX + 48)) {
                mLeft = true;
            }
            if (GameInput.touchX >= (float)(myX + 148) && GameInput.touchX <= (float)(myX + 200)) {
                mRight = true;
            }
        }
        if (GameInput.isMouse) {
            if (GameInput.cursorX >= (float)(myX - 8) && GameInput.cursorX <= (float)(myX + 180) && GameInput.cursorY >= (float)(myY - 1) && GameInput.cursorY <= (float)(myY + 10)) {
                menuSelectedItem = menuSelectedItem2;
                if (GameInput.cursorX >= (float)(myX - 8) && GameInput.cursorX <= (float)(myX + 20) && GameInput.mbLeft && !GameInput.mbLeftLocked) {
                    mLeft = true;
                    GameInput.mbLeftLocked = true;
                }
                if (GameInput.cursorX >= (float)(myX + 164) && GameInput.cursorX <= (float)(myX + 180) && GameInput.mbLeft && !GameInput.mbLeftLocked) {
                    mRight = true;
                    GameInput.mbLeftLocked = true;
                }
            } else {
                menuSelectedItem = -1;
            }
        }
        GUI.setCentered(false);
        GUI.renderMenuBar(myX, myY, 112, menuSelectedItem == menuSelectedItem2);
        Render.setAlpha(255);
        GUI.renderBar(myX + 2, myY, Value2, MinValue, MaxValue);
        title = "  " + title;
        if (menuSelectedItem == menuSelectedItem2) {
            Render.src.set(278, 56, 289, 68);
        } else {
            Render.src.set(266, 56, 277, 68);
        }
        Render.dest.set(myX - 7, myY, myX + 11 - 7, myY + 12);
        Render.drawBitmap(guiImage, false);
        Render.dest.set(myX + 160, myY, myX + 160 + 11, myY + 12);
        Render.drawBitmap(guiImage, true);
        if (menuSelectedItem != menuSelectedItem2) {
            Render.setAlpha(128);
        }
        GUI.renderText(title, 0, myX, myY, Render.width, 0);
        Render.setAlpha(255);
        if (menuSelectedItem == menuSelectedItem2) {
            if (GameInput.anyLeftPressed(true, true)) {
                mLeft = true;
            }
            if (GameInput.anyRightPressed(true, true)) {
                mRight = true;
            }
            if (mLeft && Value2 > MinValue) {
                Audio.playUISelect();
                myListener.onPrevious();
            }
            if (mRight && Value2 < MaxValue) {
                Audio.playUISelect();
                myListener.onNext();
            }
        }
        ++menuSelectedItem2;
    }

    public static final void renderMenuOptionSelector(String title, int myX, int myY, GUIListener myListener) {
        boolean mLeft = false;
        boolean mRight = false;
        if (GameInput.touchReleased && GameInput.touchX >= (float)myX && GameInput.touchX <= (float)(myX + 112) && GameInput.touchY >= (float)myY && GameInput.touchY <= (float)(myY + 26)) {
            GameInput.touchReleased = false;
            if (menuSelectedItem != menuSelectedItem2) {
                menuSelectedItem = menuSelectedItem2;
            }
            if (GameInput.touchX >= (float)myX && GameInput.touchX <= (float)(myX + 24)) {
                mLeft = true;
            }
            if (GameInput.touchX >= (float)(myX + 98) && GameInput.touchX <= (float)(myX + 124)) {
                mRight = true;
            }
        }
        if (GameInput.isMouse) {
            if (GameInput.cursorX >= (float)myX && GameInput.cursorX <= (float)(myX + 160) && GameInput.cursorY >= (float)(myY - 1) && GameInput.cursorY <= (float)(myY + 10)) {
                menuSelectedItem = menuSelectedItem2;
                if (GameInput.cursorX >= (float)myX && GameInput.cursorX <= (float)(myX + 24) && GameInput.mbLeft && !GameInput.mbLeftLocked) {
                    GameInput.mbLeftLocked = true;
                    mLeft = true;
                }
                if (GameInput.cursorX >= (float)(myX + 98) && GameInput.cursorX <= (float)(myX + 112) && GameInput.mbLeft && !GameInput.mbLeftLocked) {
                    mRight = true;
                    GameInput.mbLeftLocked = true;
                }
            } else {
                menuSelectedItem = -1;
            }
        }
        GUI.renderMenuBar(myX, myY, 112, menuSelectedItem == menuSelectedItem2);
        if (menuSelectedItem != menuSelectedItem2) {
            Render.setAlpha(128);
        }
        GUI.renderText("< " + title + ":" + menuSelectionTitle, 0, myX + 4, myY, Render.width, 0);
        GUI.renderText(">", 0, myX + 106, myY, Render.width, 0);
        Render.setAlpha(255);
        if (menuSelectedItem == menuSelectedItem2) {
            if (GameInput.anyLeftPressed(true, true)) {
                mLeft = true;
            }
            if (GameInput.anyRightPressed(true, true)) {
                mRight = true;
            }
            if (mLeft) {
                myListener.onPrevious();
            }
            if (mRight) {
                myListener.onNext();
            }
        }
        ++menuSelectedItem2;
    }

    public static final void renderGroupList(String[] options, int myX, int myY, int selectedIdx, GUIListener myListener) {
        int oldItemSelected = groupdItemSelected = selectedIdx;
        for (int i = 0; i < options.length; ++i) {
            currentItem = i;
            if (menuSelectedItem2 == menuSelectedItem) {
                // empty if block
            }
            GUI.renderCheckboxOption(options[i], myX, myY, groupdItemSelected == i, new GUIListener(){

                @Override
                public void onSelected() {
                    super.onSelected();
                    groupdItemSelected = currentItem;
                }
            });
            myY += 20;
        }
        if (oldItemSelected != groupdItemSelected && myListener != null) {
            myListener.onSelected();
        }
    }

    public static final void renderCheckboxOption(String title, int myX, int myY, boolean set, GUIListener myListener) {
        boolean toggled = false;
        if (GameInput.touchReleased && GameInput.touchX >= (float)myX && GameInput.touchX <= (float)(myX + 160) && GameInput.touchY >= (float)myY && GameInput.touchY <= (float)(myY + 16)) {
            GameInput.touchReleased = false;
            if (menuSelectedItem != menuSelectedItem2) {
                menuSelectedItem = menuSelectedItem2;
            }
            toggled = true;
        }
        if (GameInput.isMouse) {
            if (GameInput.cursorX >= (float)myX && GameInput.cursorX <= (float)(myX + 160) && GameInput.cursorY >= (float)(myY - 1) && GameInput.cursorY <= (float)(myY + 10)) {
                menuSelectedItem = menuSelectedItem2;
                if (GameInput.mbLeft && !GameInput.mbLeftLocked) {
                    toggled = true;
                }
            } else {
                menuSelectedItem = -1;
            }
        }
        if (menuSelectedItem == menuSelectedItem2 && !GameInput.isTouchscreen && GameInput.anyButtonX(true, true)) {
            toggled = true;
        }
        GUI.renderMenuBar(myX, myY, 112, menuSelectedItem == menuSelectedItem2);
        if (menuSelectedItem != menuSelectedItem2) {
            Render.setAlpha(128);
        }
        if (set) {
            GUI.renderText("[X] " + title, 0, myX, myY, Render.width, 0);
        } else {
            GUI.renderText("[ ] " + title, 0, myX, myY, Render.width, 0);
        }
        Render.setAlpha(255);
        ++menuSelectedItem2;
        if (toggled && myListener != null) {
            myListener.onSelected();
        }
    }

    public static final void renderMenuOptionInputSetup(int myX, int mY, int keyIDX, int gamePadID) {
        GUI.renderMenuBar(myX, mY, 75, menuSelectedItem == menuSelectedItem2);
        if (menuSelectedItem != menuSelectedItem2) {
            Render.setAlpha(128);
        }
        if (keyIDX < 0) {
            GUI.renderText("reset default", 0, myX + 4, mY, Render.width, 0);
        } else if (gamePadID < 0) {
            GUI.renderText(GameInput.keyboardConfigNames[keyIDX], 0, myX + 4, mY, Render.width, 0);
            GUI.renderButton(myX + 100, mY, keyIDX, false, 0);
        } else {
            GUI.renderText(GameInput.gamepadConfigNames[gamePadID][keyIDX], 0, myX + 4, mY, Render.width, 0);
            if (GameInput.gamepads[gamePadID].mapping.visualKeyMapping != null && GameInput.gamepadConfig[gamePadID][keyIDX] < GameInput.gamepads[gamePadID].mapping.visualKeyMapping.length) {
                GUI.renderText(GameInput.gamepads[gamePadID].mapping.visualKeyMapping[GameInput.gamepadConfig[gamePadID][keyIDX]], 0, myX + 100, mY, 32, 0);
            } else {
                GUI.renderText(Integer.toString(GameInput.gamepadConfig[gamePadID][keyIDX]), 0, myX + 100, mY, 96, 0);
            }
        }
        Render.setAlpha(255);
    }

    public static final void renderMenuOptionShort(String caption, int myX, int mY, boolean Selected) {
        if (Selected) {
            GUI.renderMenuBar(myX, mY, 75, true);
        } else {
            Render.setAlpha(120);
        }
        GUI.renderText(caption, 0, myX + 4, mY, Render.width, 0);
        Render.setAlpha(255);
    }

    public static final boolean renderMenuButton(String title, boolean centered, int myX, int myY, GUIListener myListener) {
        boolean isSelected = false;
        if (GameInput.cursorX >= (float)myX && GameInput.cursorY > (float)myY && GameInput.cursorX <= (float)(myX + 80) && GameInput.cursorY < (float)(myY + 16)) {
            menuSelectedItem = menuSelectedItem2;
        } else if (GameInput.isMouse && menuSelectedItem == menuSelectedItem2) {
            menuSelectedItem = -1;
        }
        if (GameInput.touchX >= (float)myX && GameInput.touchY >= (float)myY && GameInput.touchX <= (float)(myX + 80) && GameInput.touchY <= (float)(myY + 16) && GameInput.touchReleased) {
            menuSelectedItem = menuSelectedItem2;
        } else if (GameInput.isTouchscreen) {
            menuSelectedItem = -1;
        }
        int tx = myX + 2;
        if (centered) {
            GUI.calculateFont(2);
            tx = myX + (39 - (GUI.calculateWidth(title, 2) >> 1));
        }
        if (menuSelectedItem2 == menuSelectedItem) {
            isSelected = true;
            Render.dest.set(myX, myY, myX + 78, myY + 16);
            Render.src.set(0, 56, 78, 72);
            Render.drawBitmap(guiImage, false);
            GUI.renderText(title, 0, tx, myY, 78, 0);
        } else {
            Render.dest.set(myX, myY, myX + 78, myY + 16);
            Render.src.set(0, 73, 78, 89);
            Render.drawBitmap(guiImage, false);
            Render.setAlpha(96);
            GUI.renderText(title, 0, tx, myY, 78, 0);
            Render.setAlpha(255);
        }
        if (menuSelectedItem2 == menuSelectedItem && myListener != null && (GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA] && !GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] || GameInput.gamepads[1].buttonPressed[GameInput.gpButtonA] && !GameInput.gamepads[1].buttonLocked[GameInput.gpButtonA] || GameInput.isTouchscreen && GameInput.touchReleased || GameInput.keyboardPressed[GameInput.kbAction] && !GameInput.keyboardLocked[GameInput.kbAction] || GameInput.mbLeft && !GameInput.mbLeftLocked)) {
            if (GameInput.keyboardPressed[GameInput.kbAction]) {
                GameInput.keyboardLocked[GameInput.kbAction] = true;
            } else if (GameInput.mbLeft) {
                GameInput.mbLeftLocked = true;
            } else {
                if (GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA]) {
                    GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] = true;
                }
                if (GameInput.gamepads[1].buttonPressed[GameInput.gpButtonA]) {
                    GameInput.gamepads[1].buttonLocked[GameInput.gpButtonA] = true;
                }
            }
            GameInput.touchReleased = false;
            Audio.playUISelect();
            myListener.onSelected();
            return true;
        }
        ++menuSelectedItem2;
        return isSelected;
    }

    public static final void handleMenuSelection() {
        if (menuSelectedItem > --menuSelectedItem2) {
            menuSelectedItem = 0;
        }
        if (GameInput.anyUpPressed(true, true)) {
            if (menuSelectedItem > 0) {
                --menuSelectedItem;
            }
            if (menuSelectedItem < 0) {
                menuSelectedItem = 0;
            } else {
                Audio.playUISelect();
            }
        }
        if (GameInput.anyDownPressed(true, true)) {
            if (menuSelectedItem < 0) {
                menuSelectedItem = 0;
            }
            if (menuSelectedItem < menuSelectedItem2) {
                ++menuSelectedItem;
                Audio.playUISelect();
            }
        }
    }

    public static final void renderDialog(String message, int charLength, int myX, int myY, String buttonLeft, String buttonMid, String buttonRight, GUIListener myListener) {
        Render.dest.set(myX, myY, myX + 158, myY + 48);
        Render.src.set(0, 171, 158, 219);
        Render.drawBitmap(guiImage, false);
        if (buttonLeft == "" && buttonRight == "") {
            buttonHover = 1;
        }
        GUI.renderText(message, 0, myX + 4, myY + 5, 152, 4, 0);
        if (buttonHover < 0) {
            if (!GameInput.anyButtonX(false, false)) {
                buttonHover = 0;
            }
        } else {
            if (GameInput.anyLeftPressed(true, true)) {
                if (--buttonHover < 0) {
                    buttonHover = 0;
                }
                if (buttonHover == 1 && (buttonMid == null || buttonMid == "")) {
                    --buttonHover;
                }
                if (buttonHover == 0 && (buttonLeft == null || buttonLeft == "")) {
                    buttonHover = 1;
                }
            }
            if (GameInput.anyRightPressed(true, true)) {
                if (++buttonHover == 1 && (buttonMid == null || buttonMid == "")) {
                    ++buttonHover;
                }
                if (buttonHover > 2) {
                    buttonHover = 2;
                }
                if (buttonHover == 2 && (buttonRight == null || buttonRight == "")) {
                    buttonHover = 1;
                }
            }
        }
        if (GameInput.isTouchscreen) {
            buttonHover = -1;
        }
        int ty = myY + 35;
        int tx = myX + 79 - 54;
        if (GameInput.isTouchscreen) {
            tx = 10;
            ty = Render.height - 24;
        }
        if (buttonLeft != null && buttonLeft != "") {
            if (GameInput.cursorX >= (float)tx && GameInput.cursorX <= (float)(tx + 30) && GameInput.cursorY >= (float)ty && GameInput.cursorY <= (float)(ty + 14)) {
                if (buttonHover != 0) {
                    buttonHover = 0;
                    Audio.playUISelect();
                }
            } else if (GameInput.isMouse && buttonHover == 0) {
                buttonHover = -1;
            }
            if (buttonHover == 0) {
                Render.dest.set(tx, ty, tx + 31, ty + 10);
                Render.src.set(0, 221, 31, 231);
                Render.drawBitmap(guiImage, false);
            } else {
                Render.dest.set(tx, ty, tx + 31, ty + 10);
                Render.src.set(32, 221, 63, 231);
                Render.drawBitmap(guiImage, false);
                Render.setAlpha(120);
            }
            GUI.renderText(buttonLeft, 0, tx + 8, ty + 2, 29, 0);
            Render.setAlpha(255);
        } else if (buttonHover == 0) {
            buttonHover = 1;
        }
        if ((buttonHover == 0 || GameInput.isTouchscreen) && (GameInput.keyboardPressed[GameInput.kbAction] && !GameInput.keyboardLocked[GameInput.kbAction] || GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA] && !GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] || GameInput.gamepads[1].buttonPressed[GameInput.gpButtonA] && !GameInput.gamepads[1].buttonLocked[GameInput.gpButtonA] || GameInput.touchReleased && GameInput.touchX >= (float)tx && GameInput.touchY >= (float)(ty - 8) && GameInput.touchX <= (float)(tx + 30) && GameInput.touchY <= (float)(ty + 20) || GameInput.cursorX >= (float)tx && GameInput.cursorX <= (float)(tx + 30) && GameInput.cursorY >= (float)(ty - 8) && GameInput.cursorY <= (float)(ty + 20) && GameInput.mbLeft && !GameInput.mbLeftLocked)) {
            if (GameInput.mbLeft) {
                GameInput.mbLeftLocked = true;
            } else if (GameInput.keyboardPressed[GameInput.kbAction]) {
                GameInput.keyboardLocked[GameInput.kbAction] = true;
            } else {
                if (GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA]) {
                    GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] = true;
                }
                if (GameInput.gamepads[1].buttonPressed[GameInput.gpButtonA]) {
                    GameInput.gamepads[1].buttonLocked[GameInput.gpButtonA] = true;
                }
            }
            GameInput.touchReleased = false;
            Audio.playUISelect();
            myListener.onButtonLeft();
        }
        tx = (Render.width >> 1) - 15;
        if (buttonMid != null && buttonMid != "") {
            if (GameInput.cursorX >= (float)tx && GameInput.cursorX <= (float)(tx + 30) && GameInput.cursorY >= (float)ty && GameInput.cursorY <= (float)(ty + 14)) {
                if (buttonHover != 1) {
                    buttonHover = 1;
                    Audio.playUISelect();
                }
            } else if (GameInput.isMouse && buttonHover == 1) {
                buttonHover = -1;
            }
            if (buttonHover == 1) {
                Render.dest.set(tx, ty, tx + 31, ty + 10);
                Render.src.set(0, 221, 31, 231);
                Render.drawBitmap(guiImage, false);
                Render.setAlpha(120);
            } else {
                Render.dest.set(tx, ty, tx + 31, ty + 10);
                Render.src.set(32, 221, 63, 231);
                Render.drawBitmap(guiImage, false);
            }
            GUI.renderText(buttonMid, 0, tx + 8, ty + 1, 29, 0);
            Render.setAlpha(255);
        }
        if ((buttonHover == 1 || GameInput.isTouchscreen) && (GameInput.keyboardPressed[GameInput.kbAction] && !GameInput.keyboardLocked[GameInput.kbAction] || GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA] && !GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] || GameInput.gamepads[1].buttonPressed[GameInput.gpButtonA] && !GameInput.gamepads[1].buttonLocked[GameInput.gpButtonA] || GameInput.touchReleased && GameInput.touchX >= (float)tx && GameInput.touchY >= (float)(ty - 8) && GameInput.touchX <= (float)(tx + 30) && GameInput.touchY <= (float)(ty + 20) || GameInput.cursorX >= (float)tx && GameInput.cursorX <= (float)(tx + 30) && GameInput.cursorY >= (float)(ty - 8) && GameInput.cursorY <= (float)(ty + 20) && GameInput.mbLeft && !GameInput.mbLeftLocked)) {
            if (GameInput.mbLeft) {
                GameInput.mbLeftLocked = true;
            } else if (GameInput.keyboardPressed[GameInput.kbAction]) {
                GameInput.keyboardLocked[GameInput.kbAction] = true;
            } else {
                if (GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA]) {
                    GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] = true;
                }
                if (GameInput.gamepads[1].buttonPressed[GameInput.gpButtonA]) {
                    GameInput.gamepads[1].buttonLocked[GameInput.gpButtonA] = true;
                }
            }
            GameInput.touchReleased = false;
            Audio.playUISelect();
            myListener.onButtonMid();
        }
        tx = (Render.width >> 1) + 25;
        if (GameInput.isTouchscreen) {
            tx = Render.width - 41;
        }
        if (buttonRight != null && buttonRight != "") {
            if (GameInput.cursorX >= (float)tx && GameInput.cursorX <= (float)(tx + 30) && GameInput.cursorY >= (float)ty && GameInput.cursorY <= (float)(ty + 14)) {
                if (buttonHover != 2) {
                    buttonHover = 2;
                }
            } else if (GameInput.isMouse && buttonHover == 2) {
                buttonHover = -1;
            }
            if (buttonHover == 2) {
                Render.dest.set(tx, ty, tx + 31, ty + 10);
                Render.src.set(0, 221, 31, 231);
                Render.drawBitmap(guiImage, false);
            } else {
                Render.dest.set(tx, ty, tx + 31, ty + 10);
                Render.src.set(32, 221, 63, 231);
                Render.setAlpha(120);
                Render.drawBitmap(guiImage, false);
            }
            GUI.renderText(buttonRight, 0, tx + 8, ty + 1, 29, 0);
            Render.setAlpha(255);
        }
        if (myListener != null && GameInput.anyBackPressed(true, true)) {
            myListener.onButtonRight();
        }
        if ((buttonHover == 2 || GameInput.isTouchscreen) && (GameInput.keyboardPressed[GameInput.kbAction] && !GameInput.keyboardLocked[GameInput.kbAction] || GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA] && !GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] || GameInput.gamepads[1].buttonPressed[GameInput.gpButtonA] && !GameInput.gamepads[1].buttonLocked[GameInput.gpButtonA] || GameInput.touchReleased && GameInput.touchX >= (float)tx && GameInput.touchY >= (float)(ty - 8) && GameInput.touchX <= (float)(tx + 30) && GameInput.touchY <= (float)(ty + 20) || GameInput.cursorX >= (float)tx && GameInput.cursorX <= (float)(tx + 30) && GameInput.cursorY >= (float)(ty - 8) && GameInput.cursorY <= (float)(ty + 20) && GameInput.mbLeft && !GameInput.mbLeftLocked)) {
            if (GameInput.mbLeft) {
                GameInput.mbLeftLocked = true;
            } else if (GameInput.keyboardPressed[GameInput.kbAction]) {
                GameInput.keyboardLocked[GameInput.kbAction] = true;
            } else {
                if (GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA]) {
                    GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] = true;
                }
                if (GameInput.gamepads[1].buttonPressed[GameInput.gpButtonA]) {
                    GameInput.gamepads[1].buttonLocked[GameInput.gpButtonA] = true;
                }
            }
            GameInput.touchReleased = false;
            Audio.playUISelect();
            myListener.onButtonRight();
        }
    }

    public static final void renderHoverButton(String title, int myX, int myY, GUIListener myListener) {
        int targetWidth;
        if (GameInput.cursorX >= (float)myX && GameInput.cursorX <= (float)(myX + 30) && GameInput.cursorY >= (float)myY && GameInput.cursorY <= (float)(myY + 14)) {
            if (buttonHover != 1) {
                buttonHover = 1;
            }
        } else if (GameInput.isMouse && buttonHover == 1) {
            buttonHover = -1;
        }
        if (GameInput.isTouchscreen) {
            buttonHover = 1;
        }
        if ((targetWidth = GUI.calculateWidth(title, 0)) < 31) {
            targetWidth = 31;
        }
        if (buttonHover == 1) {
            int tx = myX;
            Render.dest.set(myX, myY, myX + 15, myY + 10);
            Render.src.set(0, 221, 15, 231);
            Render.drawBitmap(guiImage, false);
            tx += 15;
            while (tx < myX + targetWidth - 16) {
                Render.dest.set(tx, myY, tx + 10, myY + 10);
                Render.src.set(8, 221, 18, 231);
                Render.drawBitmap(guiImage, false);
                if ((tx += 10) <= myX + targetWidth - 16) continue;
                tx = myX + targetWidth - 16;
            }
            Render.dest.set(tx, myY, tx + 16, myY + 10);
            Render.src.set(15, 221, 31, 231);
            Render.drawBitmap(guiImage, false);
        } else {
            int tx = myX;
            Render.dest.set(myX, myY, myX + 15, myY + 10);
            Render.src.set(32, 221, 47, 231);
            Render.drawBitmap(guiImage, false);
            tx += 15;
            while (tx < myX + targetWidth - 16) {
                Render.dest.set(tx, myY, tx + 10, myY + 10);
                Render.src.set(40, 221, 50, 231);
                Render.drawBitmap(guiImage, false);
                if ((tx += 10) <= myX + targetWidth - 16) continue;
                tx = myX + targetWidth - 16;
            }
            Render.dest.set(tx, myY, tx + 16, myY + 10);
            Render.src.set(46, 221, 63, 231);
            Render.drawBitmap(guiImage, false);
        }
        GUI.renderText(title, 0, myX + 8, myY + 2, 180, 0);
        if (buttonHover == 1 && (GameInput.touchReleased && GameInput.touchX >= (float)myX && GameInput.touchY >= (float)(myY - 8) && GameInput.touchX <= (float)(myX + 30) && GameInput.touchY <= (float)(myY + 20) || GameInput.cursorX >= (float)myX && GameInput.cursorX <= (float)(myX + 30) && GameInput.cursorY >= (float)(myY - 8) && GameInput.cursorY <= (float)(myY + 20) && GameInput.mbLeft && !GameInput.mbLeftLocked)) {
            if (GameInput.mbLeft) {
                GameInput.mbLeftLocked = true;
            } else {
                GameInput.touchReleased = false;
            }
            Audio.playUISelect();
            myListener.onSelected();
        }
    }

    public static final void renderXToContinue(GUIListener myListener) {
        if (GameInput.isTouchscreen || GameInput.isMouse) {
            int tx = (Render.width >> 1) - 15;
            int ty = Render.height - 24;
            GUI.renderHoverButton("okay", tx, ty, new GUIListener(myListener){

                @Override
                public void onSelected() {
                    this.subListener.onSelected();
                }
            });
        } else if (GameInput.isGamepad) {
            GUI.renderText(GameInput.gamepads[0].mapping.visualKeyMapping[GameInput.gamepads[0].mapping.BUTTON_A] + " to continue", 0, textCenter, Render.height - 24, 64, 0);
        } else if (GameInput.isKeyboard) {
            GUI.renderText("~4 to continue", 0, textCenter, Render.height - 24, 160, 0);
        }
        if (GameInput.anyButtonX(true, true) || GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA] && !GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] || GameInput.gamepads[1].buttonPressed[GameInput.gpButtonA] && !GameInput.gamepads[1].buttonLocked[GameInput.gpButtonA]) {
            if (GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA]) {
                GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] = true;
            }
            if (GameInput.gamepads[1].buttonPressed[GameInput.gpButtonA]) {
                GameInput.gamepads[1].buttonLocked[GameInput.gpButtonA] = true;
            }
            Audio.playUISelect();
            myListener.onSelected();
        }
    }

    public static final void renderNavigateInstructions(boolean movementInfo, boolean selectInfo, boolean backInfo, String selectText, String backText, GUIListener myListener) {
        if (GameInput.isTouchscreen || GameInput.isMouse) {
            int tx = Render.width - GUI.calculateWidth(backText, 0) - 8;
            int ty = Render.height - 24;
            if (GameInput.cursorX >= (float)(tx - 2) && GameInput.cursorX <= (float)(tx + 34) && GameInput.cursorY >= (float)(ty - 8) && GameInput.cursorY <= (float)(ty + 18)) {
                Render.setAlpha(200);
            } else {
                Render.setAlpha(64);
            }
            if (GameInput.touchReleased && GameInput.touchX >= (float)(tx - 8) && GameInput.touchX <= (float)(tx + 36) && GameInput.touchY >= (float)(ty - 8) && GameInput.touchY <= (float)(ty + 18) || !GameInput.mbLeftLocked && GameInput.cursorX >= (float)(tx - 2) && GameInput.cursorX <= (float)(tx + 34) && GameInput.cursorY >= (float)(ty - 8) && GameInput.cursorY <= (float)(ty + 18) && GameInput.mbLeft) {
                if (GameInput.mbLeft) {
                    GameInput.mbLeftLocked = true;
                } else {
                    GameInput.touchReleased = false;
                }
                Audio.playUISelect();
                if (myListener != null) {
                    myListener.onCancel();
                }
            }
            if (backInfo) {
                GUI.renderText(backText, 0, tx + 3, ty + 1, 64, 0);
            }
            Render.setAlpha(255);
        } else if (GameInput.isGamepad) {
            if (movementInfo) {
                if (selectInfo) {
                    GUI.renderText("~D " + GameInput.gamepads[0].mapping.visualKeyMapping[GameInput.gamepads[0].mapping.BUTTON_A] + ":" + selectText, 0, 16, Render.height - 24, 160, 0);
                } else {
                    GUI.renderText("~D", 0, 16, Render.height - 24, 160, 0);
                }
            } else if (selectInfo) {
                GUI.renderText("   " + GameInput.gamepads[0].mapping.visualKeyMapping[GameInput.gamepads[0].mapping.BUTTON_A] + ":" + selectText, 0, 16, Render.height - 24, 160, 0);
            }
            if (backInfo) {
                GUI.renderText(GameInput.gamepads[0].mapping.visualKeyMapping[GameInput.gamepads[0].mapping.BUTTON_B] + ":" + backText, 0, Render.width - 48, Render.height - 24, 64, 0);
            }
        } else if (GameInput.isKeyboard) {
            if (movementInfo) {
                if (selectInfo) {
                    GUI.renderText("~D " + selectText, 0, 16, Render.height - 24, 160, 0);
                } else {
                    GUI.renderText("~D", 0, 16, Render.height - 24, 160, 0);
                }
            } else if (selectInfo) {
                GUI.renderText("   ~4:" + selectText, 0, 16, Render.height - 24, 160, 0);
            }
            if (backInfo) {
                GUI.renderText("~6:" + backText, 0, Render.width - 58, Render.height - 24, 64, 0);
            }
        }
        if (GameInput.anyBackPressed(true, true)) {
            Audio.playUISelect();
            if (myListener != null) {
                myListener.onCancel();
            }
        }
    }

    public static final void setDefaultSelected(int defValue) {
        menuSelectedItem = defValue;
        if (GameInput.isTouchscreen || GameInput.isMouse) {
            menuSelectedItem = -1;
        }
    }

    public static final int findNextLineBreak(String myText, int startChar) {
        int i;
        char[] myChars = myText.toCharArray();
        for (i = startChar; i < myChars.length && myChars[i] != '|'; ++i) {
        }
        if (i < myChars.length) {
            return i;
        }
        return myChars.length;
    }

    public static final String stripFontInfo(String myText) {
        String[] parts = myText.split(Pattern.quote("^"));
        String result = parts[0];
        for (int i = 1; i < parts.length; ++i) {
            if (parts[i].length() <= 1) continue;
            result = result + parts[i].substring(2);
        }
        return result;
    }

    public static final int renderButtonInfo(int tx, int ty, int CharValue) {
        int w = 0;
        switch (CharValue - 48) {
            case 0: {
                Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                Render.src.set(0, 23, 9, 32);
                Render.drawBitmap(guiImage, false);
                w = 11;
                break;
            }
            case 1: {
                Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                Render.src.set(10, 23, 19, 32);
                Render.drawBitmap(guiImage, false);
                w = 11;
                break;
            }
            case 2: {
                Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                Render.src.set(20, 23, 29, 32);
                Render.drawBitmap(guiImage, false);
                w = 11;
                break;
            }
            case 3: {
                Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                Render.src.set(30, 23, 39, 32);
                Render.drawBitmap(guiImage, false);
                w = 11;
                break;
            }
            case 4: {
                w = GUI.renderButton(tx, ty, GameInput.kbAction, true);
                break;
            }
            case 5: {
                w = GUI.renderButton(tx, ty, GameInput.kbUse, true);
                break;
            }
            case 6: {
                w = GUI.renderButton(tx, ty, GameInput.kbCancel, true);
                break;
            }
            case 9: {
                Render.dest.set(tx, ty, tx + 5, ty + 6);
                Render.src.set(123, 25, 128, 31);
                Render.drawBitmap(guiImage, false);
                w = 7;
                break;
            }
            case 18: {
                Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                Render.src.set(247, 23, 256, 32);
                Render.drawBitmap(guiImage, false);
                w = 11;
                break;
            }
            case 19: {
                Render.dest.set(tx, ty + 1, tx + 6, ty + 7);
                Render.src.set(216, 23, 222, 29);
                Render.drawBitmap(guiImage, false);
                w = 8;
                break;
            }
            case 20: {
                Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                Render.src.set(141, 23, 150, 32);
                Render.drawBitmap(guiImage, false);
                w = 11;
                break;
            }
            case 32: {
                Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                Render.src.set(237, 23, 246, 32);
                Render.drawBitmap(guiImage, false);
                w = 11;
                break;
            }
            case 36: {
                Render.dest.set(tx, ty - 1, tx + 19, ty + 6);
                Render.src.set(89, 24, 108, 31);
                Render.drawBitmap(guiImage, false);
                w = 21;
                break;
            }
            case 43: {
                Render.dest.set(tx, ty, tx + 8, ty + 5);
                Render.src.set(237, 24, 245, 29);
                Render.drawBitmap(guiImage, false);
                w = 10;
                break;
            }
            case 45: {
                Render.dest.set(tx, ty, tx + 9, ty + 5);
                Render.src.set(227, 24, 236, 29);
                Render.drawBitmap(guiImage, false);
                w = 11;
                break;
            }
            case 52: {
                Render.dest.set(tx, ty, tx + 5, ty + 5);
                Render.src.set(179, 28, 184, 33);
                Render.drawBitmap(guiImage, false);
                w = 7;
                break;
            }
            case 60: {
                Render.dest.set(tx, ty, tx + 5, ty + 5);
                Render.src.set(129, 25, 134, 30);
                Render.drawBitmap(guiImage, false);
                w = 7;
                break;
            }
            case 66: {
                Render.dest.set(tx, ty, tx + 5, ty + 5);
                Render.src.set(135, 25, 140, 30);
                Render.drawBitmap(guiImage, false);
                w = 7;
                break;
            }
            case 69: {
                Render.dest.set(tx, ty, tx + 5, ty + 5);
                Render.src.set(179, 23, 184, 28);
                Render.drawBitmap(guiImage, false);
                w = 7;
                break;
            }
            case 71: {
                Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                Render.src.set(269, 38, 278, 47);
                Render.drawBitmap(guiImage, false);
                w = 11;
                break;
            }
            case 72: {
                Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                Render.src.set(278, 38, 287, 47);
                Render.drawBitmap(guiImage, false);
                w = 11;
                break;
            }
            case 73: {
                Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                Render.src.set(260, 38, 269, 47);
                Render.drawBitmap(guiImage, false);
                w = 11;
                break;
            }
            case 74: {
                Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                Render.src.set(287, 38, 295, 47);
                Render.drawBitmap(guiImage, false);
                w = 11;
            }
        }
        return w;
    }

    static {
        textCenter = -999;
        fontScale = 1;
        buttonHover = -1;
    }
}

