/*
 * Decompiled with CFR 0.152.
 */
package com.orangepixel.utils;

import com.badlogic.gdx.Gdx;
import com.badlogic.gdx.Input;
import com.badlogic.gdx.graphics.Texture;
import com.orangepixel.utils.ArcadeCanvas;
import com.orangepixel.utils.Rect;
import com.orangepixel.utils.Render;
import java.util.Locale;

public class GUI {
    public static final int keyboardConfig_left = 0;
    public static final int keyboardConfig_right = 1;
    public static final int keyboardConfig_up = 2;
    public static final int keyboardConfig_down = 3;
    public static final int keyboardConfig_select = 4;
    public static final int keyboardConfig_cancel = 5;
    public static final int keyboardConfig_inventory = 6;
    public static final int keyboardConfig_map = 7;
    public static final int keyboardConfig_weapon1 = 8;
    public static final int keyboardConfig_weapon2 = 9;
    public static final int keyboardConfig_weapon3 = 10;
    public static final int keyboardConfig_weapon4 = 11;
    public static String[] keyboardConfigNames = new String[]{"left", "right", "up", "down", "select", "cancel", "inventory", "map", "weapon 1", "weapon 2", "weapon 3", "melee"};
    public static int[] keyboardConfig = new int[]{21, 22, 19, 20, 52, 111, 37, 41, 8, 9, 10, 11};
    public static int[] keyboardConfigDefault = new int[]{21, 22, 19, 20, 52, 111, 37, 41, 8, 9, 10, 11};
    public static int menuPickedItem;
    public static int menuSelectedItem;
    public static int menuSelectedItem2;
    public static int menuSelectedItemCharacter;
    private static Rect dest;
    private static Rect src;
    private static Texture guiSprite;

    public static final void initGUI(String fName) {
        guiSprite = new Texture(Gdx.files.internal(fName), true);
        ViText.init();
    }

    // ---- Space Grunts Vietnamese pack: extra glyphs live below the original sheet (y >= 32) ----
    private static final int VI_CELL_W = 7;
    private static final int VI_CELL_H = 12;
    private static final int VI_ZONE = 3;      // source glyph row 0 sits at band row 3
    private static final int VI_BAND_Y0 = 32;

    private static boolean hasViMarks(String upper) {
        for (int k = 0; k < upper.length(); k++) {
            if (upper.charAt(k) > 0xBF && ViText.viIndex(upper.charAt(k)) >= 0) {
                return true;
            }
        }
        return false;
    }

    /** advance of one character in Vietnamese mode (used only to measure words for wrapping) */
    private static int viAdvance(char c, int fontID) {
        if (c == ' ') {
            return 3;
        }
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c > 0xBF) {
            return fontID == 2 ? 6 : 4;
        }
        return c == '?' ? 5 : 3;
    }

    private static int viWordWidth(char[] chars, int from, int fontID) {
        int w = 0;
        for (int k = from; k < chars.length && chars[k] != ' ' && chars[k] != '|'; k++) {
            if (chars[k] == '~') {
                w += 10;
                k++;
            } else {
                w += viAdvance(chars[k], fontID);
            }
        }
        return w;
    }

    public static final void renderText(String myText, int startCharacter, int myX, int myY, int myWidth, int myLineCount, int fontID) {
        int i;
        ViText.pollToggle();
        myText = ViText.tr(myText);
        boolean vi = ViText.viMode;
        String convertedText = myText.toUpperCase(Locale.ENGLISH);
        char[] myChars = convertedText.toCharArray();
        int lineStep = vi && GUI.hasViMarks(convertedText) ? 8 : 7;
        int tx = myX;
        int ty = myY;
        int tLineCount = 0;
        int yOffset = 0;
        yOffset = fontID * 8;
        if (tx == -1) {
            if (fontID == 2) {
                int ty2 = 0;
                for (i = 0; i < myChars.length; ++i) {
                    if (myChars[i] != ' ') continue;
                    ++ty2;
                }
                tx = (Render.width >> 1) - (myChars.length - ty2) * 3;
                tx -= ty2;
            } else {
                tx = (Render.width >> 1) - myChars.length * 2;
            }
            if (myText.indexOf("~") > 0) {
                tx += 4;
            }
            myX = tx;
        }
        block32: for (i = startCharacter; i < myChars.length; ++i) {
            int CharValue = myChars[i];
            int wordLength = 0;
            for (int wordID = i; myChars[wordID] != ' ' && wordID < myChars.length - 1; ++wordID) {
                ++wordLength;
            }
            boolean doWrap;
            if (vi) {
                // exact word width; a one-line text (count 0) is never cut; no wrap at the start of a line
                doWrap = myLineCount > 0 && tx > myX && tx + GUI.viWordWidth(myChars, i, fontID) > myX + myWidth;
            } else {
                doWrap = tx + wordLength * 5 > myX + myWidth;
            }
            if (doWrap) {
                tx = myX;
                ty += lineStep;
                if (++tLineCount >= myLineCount) {
                    return;
                }
            }
            switch (CharValue) {
                case 32: {
                    tx += 3;
                    continue block32;
                }
                case 33: {
                    dest.set(++tx, ty, tx + 3, ty + 7);
                    src.set(247, yOffset, 250, yOffset + 7);
                    Render.drawBitmap(guiSprite, src, dest);
                    tx += 3;
                    continue block32;
                }
                case 39: {
                    dest.set(++tx, ty, tx + 4, ty + 4);
                    src.set(236, yOffset, 240, yOffset + 4);
                    Render.drawBitmap(guiSprite, src, dest);
                    tx += 3;
                    continue block32;
                }
                case 40: {
                    dest.set(++tx, ty, tx + 2, ty + 6);
                    src.set(223, yOffset, 225, yOffset + 6);
                    Render.drawBitmap(guiSprite, src, dest);
                    tx += 3;
                    continue block32;
                }
                case 41: {
                    dest.set(++tx, ty, tx + 2, ty + 6);
                    src.set(228, yOffset, 230, yOffset + 6);
                    Render.drawBitmap(guiSprite, src, dest);
                    tx += 3;
                    continue block32;
                }
                case 43: {
                    dest.set(++tx, ty + 2, tx + 3, ty + 5);
                    src.set(79, 25, 82, 28);
                    Render.drawBitmap(guiSprite, src, dest);
                    tx += 4;
                    continue block32;
                }
                case 45: {
                    dest.set(++tx, ty + 3, tx + 3, ty + 4);
                    src.set(79, 26, 82, 27);
                    Render.drawBitmap(guiSprite, src, dest);
                    tx += 3;
                    continue block32;
                }
                case 46: {
                    dest.set(++tx, ty, tx + 3, ty + 7);
                    src.set(232, yOffset, 235, yOffset + 7);
                    Render.drawBitmap(guiSprite, src, dest);
                    tx += 3;
                    continue block32;
                }
                case 47: {
                    dest.set(++tx, ty + 1, tx + 3, ty + 6);
                    src.set(84, 24, 87, 29);
                    Render.drawBitmap(guiSprite, src, dest);
                    tx += 3;
                    continue block32;
                }
                case 58: {
                    dest.set(++tx, ty, tx + 3, ty + 7);
                    src.set(250, yOffset, 253, yOffset + 7);
                    Render.drawBitmap(guiSprite, src, dest);
                    tx += 3;
                    continue block32;
                }
                case 60: {
                    dest.set(tx, ty, tx + 4, ty + 7);
                    src.set(129, 24, 133, 31);
                    Render.drawBitmap(guiSprite, src, dest);
                    tx += 5;
                    continue block32;
                }
                case 62: {
                    dest.set(tx, ty, tx + 4, ty + 7);
                    src.set(135, 24, 139, 31);
                    Render.drawBitmap(guiSprite, src, dest);
                    tx += 5;
                    continue block32;
                }
                case 63: {
                    dest.set(++tx, ty, tx + 5, ty + 7);
                    src.set(241, yOffset, 246, yOffset + 7);
                    Render.drawBitmap(guiSprite, src, dest);
                    tx += 5;
                    continue block32;
                }
                case 124: {
                    tx = myX;
                    ty += lineStep;
                    if (++tLineCount < myLineCount) continue block32;
                    return;
                }
                case 126: {
                    CharValue = myChars[++i];
                    switch (CharValue - 48) {
                        case 0: {
                            dest.set(tx, ty - 1, tx + 9, ty + 8);
                            src.set(0, 23, 9, 32);
                            Render.drawBitmap(guiSprite, src, dest);
                            break;
                        }
                        case 1: {
                            dest.set(tx, ty - 1, tx + 9, ty + 8);
                            src.set(10, 23, 19, 32);
                            Render.drawBitmap(guiSprite, src, dest);
                            break;
                        }
                        case 2: {
                            dest.set(tx, ty - 1, tx + 9, ty + 8);
                            src.set(20, 23, 29, 32);
                            Render.drawBitmap(guiSprite, src, dest);
                            break;
                        }
                        case 3: {
                            dest.set(tx, ty - 1, tx + 9, ty + 8);
                            src.set(30, 23, 39, 32);
                            Render.drawBitmap(guiSprite, src, dest);
                            break;
                        }
                        case 4: {
                            tx += GUI.renderButton(tx, ty, 4, true);
                            break;
                        }
                        case 5: {
                            tx += GUI.renderButton(tx, ty, 6, true);
                            break;
                        }
                        case 6: {
                            tx += GUI.renderButton(tx, ty, 5, true);
                            break;
                        }
                        case 7: {
                            tx += GUI.renderButton(tx, ty, 7, true);
                            break;
                        }
                        case 8: {
                            tx += GUI.renderButton(tx, ty, 7, true);
                            break;
                        }
                        case 9: {
                            dest.set(tx, ty - 1, tx + 9, ty + 8);
                            src.set(118, 23, 127, 31);
                            Render.drawBitmap(guiSprite, src, dest);
                            break;
                        }
                        case 19: {
                            ++tx;
                            if (ArcadeCanvas.worldTicks % 30 < 15) {
                                dest.set(tx, ty, tx + 3, ty + 5);
                                src.set(228, 23, 231, 28);
                                Render.drawBitmap(guiSprite, src, dest);
                            }
                            tx += 4;
                            break;
                        }
                        case 20: {
                            dest.set(tx, ty - 1, tx + 9, ty + 8);
                            src.set(141, 23, 150, 32);
                            Render.drawBitmap(guiSprite, src, dest);
                        }
                    }
                    tx += 10;
                    continue block32;
                }
                default: {
                    if (CharValue > 191) {
                        int viIdx = ViText.viIndex((char)CharValue);
                        if (viIdx >= 0) {
                            if (vi && fontID >= 0 && fontID <= 2) {
                                int viX = viIdx * VI_CELL_W;
                                int viY = VI_BAND_Y0 + fontID * VI_CELL_H;
                                dest.set(tx, ty - VI_ZONE, tx + VI_CELL_W, ty - VI_ZONE + VI_CELL_H);
                                src.set(viX, viY, viX + VI_CELL_W, viY + VI_CELL_H);
                                Render.drawBitmap(guiSprite, src, dest);
                                tx += fontID == 2 ? 6 : 4;
                                continue block32;
                            }
                            CharValue = ViText.baseLetter((char)CharValue);
                        }
                    }
                    if (CharValue > 64 && CharValue < 91) {
                        if ((CharValue -= 65) == 12 || CharValue == 22) {
                            ++tx;
                        }
                        dest.set(tx, ty, tx + 5, ty + 7);
                        src.set(CharValue * 6, yOffset, CharValue * 6 + 5, yOffset + 7);
                        Render.drawBitmap(guiSprite, src, dest);
                        if (CharValue == 12 || CharValue == 22) {
                            ++tx;
                        }
                        if (fontID == 2) {
                            tx += 6;
                            continue block32;
                        }
                        tx += 4;
                        continue block32;
                    }
                    if (CharValue <= 47 || CharValue >= 58) continue block32;
                    dest.set(tx, ty, tx + 5, ty + 7);
                    src.set(156 + (CharValue -= 48) * 6, yOffset, 156 + CharValue * 6 + 5, yOffset + 7);
                    Render.drawBitmap(guiSprite, src, dest);
                    if (fontID == 2) {
                        tx += 6;
                        continue block32;
                    }
                    tx += 4;
                }
            }
        }
    }

    public static final int renderButton(int myx, int myy, int keyboardIDX, boolean renderBackground) {
        if (keyboardConfig[keyboardIDX] == 111 || keyboardConfig[keyboardIDX] == 61) {
            if (renderBackground) {
                dest.set(myx, myy - 1, myx + 18, myy + 8);
                src.set(160, 23, 178, 32);
                Render.drawBitmap(guiSprite, src, dest);
            }
            switch (keyboardConfig[keyboardIDX]) {
                case 111: {
                    dest.set(myx, myy - 1, myx + 18, myy + 8);
                    src.set(60, 23, 78, 32);
                    Render.drawBitmap(guiSprite, src, dest);
                    break;
                }
                case 61: {
                    dest.set(myx, myy - 1, myx + 18, myy + 8);
                    src.set(100, 23, 118, 32);
                    Render.drawBitmap(guiSprite, src, dest);
                    break;
                }
            }
            return 9;
        }
        if (keyboardConfig[keyboardIDX] == 66) {
            if (renderBackground) {
                dest.set(myx, myy - 1, myx + 9, myy + 8);
                src.set(40, 23, 49, 32);
                Render.drawBitmap(guiSprite, src, dest);
            }
            dest.set(myx + 1, myy + 1, myx + 7, myy + 8);
            src.set(152, 25, 158, 32);
            Render.drawBitmap(guiSprite, src, dest);
        } else if (keyboardConfig[keyboardIDX] == 21) {
            if (renderBackground) {
                dest.set(myx, myy - 1, myx + 9, myy + 8);
                src.set(40, 23, 49, 32);
                Render.drawBitmap(guiSprite, src, dest);
            }
            dest.set(myx + 3, myy + 1, myx + 7, myy + 6);
            src.set(129, 25, 133, 30);
            Render.drawBitmap(guiSprite, src, dest);
        } else if (keyboardConfig[keyboardIDX] == 22) {
            if (renderBackground) {
                dest.set(myx, myy - 1, myx + 9, myy + 8);
                src.set(40, 23, 49, 32);
                Render.drawBitmap(guiSprite, src, dest);
            }
            dest.set(myx + 3, myy + 1, myx + 7, myy + 6);
            src.set(135, 25, 139, 30);
            Render.drawBitmap(guiSprite, src, dest);
        } else if (keyboardConfig[keyboardIDX] == 19) {
            if (renderBackground) {
                dest.set(myx, myy - 1, myx + 9, myy + 8);
                src.set(40, 23, 49, 32);
                Render.drawBitmap(guiSprite, src, dest);
            }
            dest.set(myx + 2, myy + 2, myx + 7, myy + 6);
            src.set(179, 23, 184, 27);
            Render.drawBitmap(guiSprite, src, dest);
        } else if (keyboardConfig[keyboardIDX] == 20) {
            if (renderBackground) {
                dest.set(myx, myy - 1, myx + 9, myy + 8);
                src.set(40, 23, 49, 32);
                Render.drawBitmap(guiSprite, src, dest);
            }
            dest.set(myx + 2, myy + 2, myx + 7, myy + 6);
            src.set(179, 28, 184, 32);
            Render.drawBitmap(guiSprite, src, dest);
        } else {
            if (keyboardConfig[keyboardIDX] >= 131 && keyboardConfig[keyboardIDX] <= 142) {
                dest.set(myx + 2, myy + 1, myx + 7, myy + 8);
                src.set(30, 16, 35, 23);
                Render.drawBitmap(guiSprite, src, dest);
                int CharValue = keyboardConfig[keyboardIDX] - 131;
                dest.set(myx + 8, myy + 1, myx + 14, myy + 8);
                src.set(162 + CharValue * 6, 16, 167 + CharValue * 6, 23);
                Render.drawBitmap(guiSprite, src, dest);
                return 9;
            }
            int CharValue = Input.Keys.toString(keyboardConfig[keyboardIDX]).charAt(0);
            if (renderBackground) {
                dest.set(myx, myy - 1, myx + 9, myy + 8);
                src.set(40, 23, 49, 32);
                Render.drawBitmap(guiSprite, src, dest);
            }
            if (CharValue >= 65 && CharValue <= 91) {
                dest.set(myx + 2, myy + 1, myx + 7, myy + 8);
                src.set((CharValue -= 65) * 6, 16, CharValue * 6 + 5, 23);
                Render.drawBitmap(guiSprite, src, dest);
            } else if (CharValue >= 48 && CharValue <= 58) {
                dest.set(myx + 2, myy + 1, myx + 7, myy + 8);
                src.set(156 + (CharValue -= 48) * 6, 16, 161 + CharValue * 6, 23);
                Render.drawBitmap(guiSprite, src, dest);
            }
        }
        return 0;
    }

    static {
        dest = new Rect();
        src = new Rect();
    }
}

