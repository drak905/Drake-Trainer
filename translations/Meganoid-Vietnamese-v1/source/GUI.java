/*
 * Decompiled with CFR 0.152.
 */
package com.orangepixel.utils;

import com.badlogic.gdx.Gdx;
import com.badlogic.gdx.Input;
import com.badlogic.gdx.graphics.Texture;
import com.orangepixel.controller.GameInput;
import com.orangepixel.meganoid.Globals;
import com.orangepixel.utils.Audio;
import com.orangepixel.utils.GUIListener;
import com.orangepixel.utils.Render;
import java.util.Locale;

public class GUI {
    public static Texture guiImage;
    public static final int textCenter = -999;
    public static final int rightCenter = -998;
    public static int menuSelectedItem;
    public static int menuSelectedItem2;
    public static String menuSelectionTitle;
    public static int avatarID;
    private static int fontYOffset;
    private static int fontHeight;
    private static int fontWidth;
    private static int fontWidthSprite;
    public static int buttonHover;

    public static final void initGui(String fileName) {
        guiImage = new Texture(Gdx.files.internal(fileName), true);
        avatarID = 0;
        ViText.init();
    }

    // ---- Meganoid Vietnamese pack: extended glyphs live in the lower half of uipcfont.png (y >= 256) ----
    private static final int VI_CELL_W = 7;
    private static final int VI_CELL_H = 12;
    private static final int VI_ZONE = 3;     // glyph row 0 sits at band row 3
    private static final int VI_BAND_Y0 = 256;
    private static final int VI_BIG_Y0 = 256 + 5 * 12;

    /** band index of a font style in the extended area, -1 if the style has no accent glyphs */
    private static int viBand(int fontID) {
        switch (fontID) {
            case 0: return 0;
            case 1: return 1;
            case 2: return 2;
            case 5: return 3;
            case 6: return 4;
            default: return -1;
        }
    }

    private static boolean hasViMarks(String upper) {
        for (int i = 0; i < upper.length(); i++) {
            if (upper.charAt(i) > 0xBF && ViText.viIndex(upper.charAt(i)) >= 0) {
                return true;
            }
        }
        return false;
    }

    private static final void renderBar(int myX, int myY, int value, int maxvalue) {
        Render.setARGB(255, 174, 179, 180);
        float percent = 62.0f / (float)maxvalue * (float)value;
        GUI.renderText("<", 0, myX, myY, 16, 0, 0);
        Render.fillRect(myX + 6, myY, (int)percent, 5);
        GUI.renderText(">", 0, myX + 69, myY, 16, 0, 0);
    }

    public static final int renderButton(int myx, int myy, int keyboardIDX, boolean renderBackground) {
        if (guiImage == null) {
            Globals.debug("[ERROR]GUI: Image not initialised, make sure to call GUI.initGui()");
            return -1;
        }
        if (GameInput.keyboardConfig[keyboardIDX] == 111 || GameInput.keyboardConfig[keyboardIDX] == 61) {
            if (renderBackground) {
                Render.dest.set(myx, myy - 1, myx + 18, myy + 8);
                Render.src.set(160, 23, 178, 32);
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
                    Render.dest.set(myx, myy - 1, myx + 15, myy + 8);
                    Render.src.set(190, 23, 205, 32);
                    Render.drawBitmap(guiImage, false);
                    break;
                }
            }
            return 19;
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
                    Render.dest.set(myx, myy - 1, myx + 18, myy + 8);
                    Render.src.set(160, 23, 178, 32);
                    Render.drawBitmap(guiImage, false);
                }
                Render.dest.set(myx + 2, myy + 1, myx + 7, myy + 8);
                Render.src.set(30, 16, 35, 23);
                Render.drawBitmap(guiImage, false);
                int CharValue = GameInput.keyboardConfig[keyboardIDX] - 131;
                Render.dest.set(myx + 8, myy + 1, myx + 14, myy + 8);
                Render.src.set(162 + CharValue * 6, 16, 167 + CharValue * 6, 23);
                Render.drawBitmap(guiImage, false);
                return 16;
            }
            if (GameInput.keyboardConfig[keyboardIDX] == 62) {
                if (renderBackground) {
                    Render.dest.set(myx, myy - 1, myx + 18, myy + 8);
                    Render.src.set(160, 23, 178, 32);
                    Render.drawBitmap(guiImage, false);
                }
                Render.dest.set(myx + 2, myy + 1, myx + 7, myy + 8);
                Render.src.set(108, 16, 113, 23);
                Render.drawBitmap(guiImage, false);
                Render.dest.set(myx + 8, myy + 1, myx + 13, myy + 8);
                Render.src.set(90, 16, 95, 23);
                Render.drawBitmap(guiImage, false);
                Render.dest.set(myx + 14, myy + 1, myx + 20, myy + 8);
                Render.src.set(12, 16, 17, 23);
                Render.drawBitmap(guiImage, false);
            } else {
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
        }
        return 0;
    }

    public static final void calculateFont(int fontID) {
        fontYOffset = fontID * 8;
        fontHeight = 7;
        if (fontID == 3) {
            fontYOffset = 32;
            fontWidth = 7;
            fontWidthSprite = 7;
        } else if (fontID == 2) {
            fontWidth = 6;
            fontWidthSprite = 6;
        } else if (fontID == 5 || fontID == 6) {
            fontWidth = 5;
            fontWidthSprite = 6;
        } else if (fontID == 7) {
            fontWidth = 8;
            fontWidthSprite = 12;
            fontHeight = 14;
            fontYOffset = 56;
        } else {
            fontWidth = 5;
            fontWidthSprite = 6;
        }
    }

    public static final int calculateWidth(String myText, int fontID) {
        return GUI.calcWidth(ViText.tr(myText), fontID);
    }

    private static final int calcWidth(String myText, int fontID) {
        int i;
        String convertedText = myText.toUpperCase(Locale.ENGLISH);
        char[] myChars = convertedText.toCharArray();
        int targetWidth = 0;
        GUI.calculateFont(fontID);
        if (fontID > 1) {
            int ty2 = 0;
            for (i = 0; i < myChars.length; ++i) {
                if (myChars[i] != ' ') continue;
                ++ty2;
            }
            targetWidth += (myChars.length - ty2) * fontWidth;
            targetWidth += ty2 * 3;
        } else {
            targetWidth = myChars.length * fontWidth;
        }
        int mandw = 0;
        for (i = 0; i < myChars.length; ++i) {
            if (myChars[i] != 'M' && myChars[i] != 'W') continue;
            mandw += 2;
        }
        targetWidth += mandw;
        if (myText.indexOf("~") > 0) {
            targetWidth += 4;
        }
        return targetWidth;
    }

    public static final void fetchPossibleLength(String myText, int currentLength) {
    }

    public static final void renderText(String myText, int startCharacter, int myX, int myY, int myWidth, int myLineCount, int fontID) {
        GUI.renderText(myText, startCharacter, myX, myY, myWidth, myLineCount, -1, fontID);
    }

    public static final void renderText(String myText, int startCharacter, int myX, int myY, int myWidth, int myLineCount, int myCharCount, int fontID) {
        if (guiImage == null) {
            Globals.debug("gui Image not initialised, make sure to call initGui()");
            return;
        }
        ViText.pollToggle();
        String englishText = myText;
        myText = ViText.tr(englishText);
        if (myText != englishText) {
            // translated text has another length: keep typewriter counts in step
            if (myCharCount < 0 || myCharCount >= englishText.length()) {
                myCharCount = myText.length();
            } else {
                myCharCount = (int)((long)myCharCount * (long)myText.length() / (long)Math.max(1, englishText.length()));
            }
        }
        if (myCharCount < 0 || myCharCount > myText.length()) {
            myCharCount = myText.length();
        }
        String convertedText = myText.toUpperCase(Locale.ENGLISH);
        char[] myChars = convertedText.toCharArray();
        char[] myOriginalChars = myText.toCharArray();
        int tx = myX;
        int ty = myY;
        int tLineCount = 0;
        int viBand = ViText.viMode ? GUI.viBand(fontID) : -1;
        boolean viMarks = ViText.viMode && GUI.hasViMarks(convertedText);
        int lineStepWrap = viMarks ? 9 : 8;
        int lineStepBreak = viMarks ? 9 : 7;
        GUI.calculateFont(fontID);
        if (tx == -999) {
            myX = tx = (Render.width >> 1) - (GUI.calcWidth(myText, fontID) >> 1);
        } else if (tx == -998) {
            myX = tx = startCharacter - GUI.calcWidth(myText, fontID);
            startCharacter = 0;
        }
        block45: for (int i = startCharacter; i < myCharCount; ++i) {
            int wordID;
            int CharValue = myChars[i];
            int wordLength = 0;
            for (wordID = i; myChars[wordID] != ' ' && wordID < myChars.length - 1; ++wordID) {
                ++wordLength;
            }
            if (tx + GUI.calcWidth(myText.substring(i, wordID), fontID) > myX + myWidth) {
                tx = myX;
                ty += lineStepWrap;
                if (++tLineCount >= myLineCount) {
                    return;
                }
            }
            switch (CharValue) {
                case 9: {
                    int newTX;
                    for (newTX = myX + 75; newTX < tx; newTX += 75) {
                    }
                    tx = newTX;
                    continue block45;
                }
                case 32: {
                    tx += 3;
                    continue block45;
                }
                case 33: {
                    Render.dest.set(++tx, ty, tx + 3, ty + fontHeight);
                    Render.src.set(247, fontYOffset, 250, fontYOffset + fontHeight);
                    Render.drawBitmap(guiImage, false);
                    tx += 3;
                    continue block45;
                }
                case 38: {
                    CharValue = myChars[++i];
                    avatarID = CharValue - 48;
                    continue block45;
                }
                case 39: {
                    Render.dest.set(++tx, ty, tx + 4, ty + 4);
                    Render.src.set(236, fontYOffset, 240, fontYOffset + 4);
                    Render.drawBitmap(guiImage, false);
                    tx += 3;
                    continue block45;
                }
                case 40: {
                    Render.dest.set(++tx, ty, tx + 2, ty + 6);
                    Render.src.set(223, fontYOffset, 225, fontYOffset + 6);
                    Render.drawBitmap(guiImage, false);
                    tx += 3;
                    continue block45;
                }
                case 41: {
                    Render.dest.set(++tx, ty, tx + 2, ty + 6);
                    Render.src.set(228, fontYOffset, 230, fontYOffset + 6);
                    Render.drawBitmap(guiImage, false);
                    tx += 3;
                    continue block45;
                }
                case 43: {
                    Render.dest.set(++tx, ty + 2, tx + 3, ty + 5);
                    Render.src.set(79, 25, 82, 28);
                    Render.drawBitmap(guiImage, false);
                    tx += 4;
                    continue block45;
                }
                case 44: {
                    Render.dest.set(tx, ty + 5, tx + 2, ty + 8);
                    Render.src.set(254, fontYOffset + 4, 256, fontYOffset + 7);
                    Render.drawBitmap(guiImage, false);
                    tx += 3;
                    continue block45;
                }
                case 45: {
                    Render.dest.set(++tx, ty + 3, tx + 3, ty + 4);
                    Render.src.set(79, 26, 82, 27);
                    Render.drawBitmap(guiImage, false);
                    tx += 3;
                    continue block45;
                }
                case 46: {
                    Render.dest.set(++tx, ty, tx + 3, ty + 7);
                    Render.src.set(232, fontYOffset, 235, fontYOffset + 7);
                    Render.drawBitmap(guiImage, false);
                    tx += 3;
                    continue block45;
                }
                case 47: {
                    Render.dest.set(++tx, ty + 1, tx + 4, ty + 6);
                    Render.src.set(84, 24, 88, 29);
                    Render.drawBitmap(guiImage, false);
                    tx += 4;
                    continue block45;
                }
                case 58: {
                    Render.dest.set(++tx, ty, tx + 3, ty + 7);
                    Render.src.set(250, fontYOffset, 253, fontYOffset + 7);
                    Render.drawBitmap(guiImage, false);
                    tx += 3;
                    continue block45;
                }
                case 59: {
                    Render.dest.set(++tx, ty, tx + 3, ty + 7);
                    Render.src.set(253, fontYOffset, 256, fontYOffset + 7);
                    Render.drawBitmap(guiImage, false);
                    tx += 3;
                    continue block45;
                }
                case 60: {
                    Render.dest.set(tx, ty, tx + 4, ty + 7);
                    Render.src.set(129, 24, 133, 31);
                    Render.drawBitmap(guiImage, false);
                    tx += 5;
                    continue block45;
                }
                case 62: {
                    Render.dest.set(tx, ty, tx + 4, ty + 7);
                    Render.src.set(135, 24, 139, 31);
                    Render.drawBitmap(guiImage, false);
                    tx += 5;
                    continue block45;
                }
                case 63: {
                    Render.dest.set(++tx, ty, tx + 5, ty + 7);
                    Render.src.set(241, fontYOffset, 246, fontYOffset + 7);
                    Render.drawBitmap(guiImage, false);
                    tx += 5;
                    continue block45;
                }
                case 94: {
                    CharValue = myChars[++i];
                    fontID = CharValue - 48;
                    GUI.calculateFont(fontID);
                    continue block45;
                }
                case 95: {
                    Render.dest.set(++tx, ty + 6, tx + 3, ty + 7);
                    Render.src.set(79, 26, 82, 27);
                    Render.drawBitmap(guiImage, false);
                    tx += 3;
                    continue block45;
                }
                case 124: {
                    tx = myX;
                    ty += lineStepBreak;
                    if (++tLineCount < myLineCount) continue block45;
                    return;
                }
                case 126: {
                    CharValue = myOriginalChars[++i];
                    switch (CharValue - 48) {
                        case 0: {
                            Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                            Render.src.set(0, 23, 9, 32);
                            Render.drawBitmap(guiImage, false);
                            break;
                        }
                        case 1: {
                            Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                            Render.src.set(10, 23, 19, 32);
                            Render.drawBitmap(guiImage, false);
                            break;
                        }
                        case 2: {
                            Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                            Render.src.set(20, 23, 29, 32);
                            Render.drawBitmap(guiImage, false);
                            break;
                        }
                        case 3: {
                            Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                            Render.src.set(30, 23, 39, 32);
                            Render.drawBitmap(guiImage, false);
                            break;
                        }
                        case 4: {
                            tx += GUI.renderButton(tx, ty, GameInput.kbAction, true);
                            break;
                        }
                        case 5: {
                            break;
                        }
                        case 6: {
                            tx += GUI.renderButton(tx, ty, GameInput.kbCancel, true);
                            break;
                        }
                        case 9: {
                            Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                            Render.src.set(118, 23, 127, 31);
                            Render.drawBitmap(guiImage, false);
                            break;
                        }
                        case 18: {
                            Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                            Render.src.set(247, 23, 256, 32);
                            Render.drawBitmap(guiImage, false);
                            break;
                        }
                        case 19: {
                            Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                            Render.src.set(227, 23, 236, 32);
                            Render.drawBitmap(guiImage, false);
                            break;
                        }
                        case 20: {
                            Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                            Render.src.set(141, 23, 150, 32);
                            Render.drawBitmap(guiImage, false);
                            break;
                        }
                        case 32: {
                            Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                            Render.src.set(237, 23, 246, 32);
                            Render.drawBitmap(guiImage, false);
                            break;
                        }
                        case 36: {
                            Render.dest.set(tx, ty - 1, tx + 19, ty + 6);
                            Render.src.set(89, 24, 108, 31);
                            Render.drawBitmap(guiImage, false);
                            tx += 10;
                            break;
                        }
                        case 43: {
                            Render.dest.set(tx, ty, tx + 8, ty + 5);
                            Render.src.set(264, 40, 272, 45);
                            Render.drawBitmap(guiImage, false);
                            break;
                        }
                        case 45: {
                            Render.dest.set(tx, ty, tx + 9, ty + 5);
                            Render.src.set(254, 40, 263, 45);
                            Render.drawBitmap(guiImage, false);
                            break;
                        }
                        case 52: {
                            Render.dest.set(tx, ty, tx + 5, ty + 5);
                            Render.src.set(179, 28, 184, 33);
                            Render.drawBitmap(guiImage, false);
                            break;
                        }
                        case 60: {
                            Render.dest.set(tx, ty, tx + 5, ty + 6);
                            Render.src.set(129, 25, 134, 31);
                            Render.drawBitmap(guiImage, false);
                            break;
                        }
                        case 66: {
                            Render.dest.set(tx, ty, tx + 5, ty + 6);
                            Render.src.set(135, 25, 140, 31);
                            Render.drawBitmap(guiImage, false);
                            break;
                        }
                        case 69: {
                            Render.dest.set(tx, ty, tx + 5, ty + 5);
                            Render.src.set(179, 23, 184, 28);
                            Render.drawBitmap(guiImage, false);
                        }
                    }
                    tx += 10;
                    continue block45;
                }
                case 125: {
                    CharValue = myChars[++i];
                    Render.dest.set(tx, ty - 1, tx + 9, ty + 8);
                    Render.src.set(40, 23, 49, 32);
                    Render.drawBitmap(guiImage, false);
                    tx += 2;
                }
                default: {
                    if (CharValue > 191) {
                        int viIdx = ViText.viIndex((char)CharValue);
                        if (viIdx >= 0) {
                            if (fontID == 7 && ViText.viMode) {
                                // big 2x font: VI glyphs are the style-0 cells scaled 2x (36 per row, 14x24)
                                int bigX = (viIdx % 36) * 14;
                                int bigY = VI_BIG_Y0 + (viIdx / 36) * 24;
                                int bigOff = CharValue == 272 ? -2 : 0;
                                Render.dest.set(tx + bigOff, ty - 6, tx + bigOff + 14, ty - 6 + 24);
                                Render.src.set(bigX, bigY, bigX + 14, bigY + 24);
                                Render.drawBitmap(guiImage, false);
                                tx += fontWidth;
                                continue block45;
                            }
                            if (viBand >= 0) {
                                int viX = viIdx * VI_CELL_W;
                                int viY = VI_BAND_Y0 + viBand * VI_CELL_H;
                                int viOff = CharValue == 272 ? -1 : 0;
                                Render.dest.set(tx + viOff, ty - VI_ZONE, tx + viOff + VI_CELL_W, ty - VI_ZONE + VI_CELL_H);
                                Render.src.set(viX, viY, viX + VI_CELL_W, viY + VI_CELL_H);
                                Render.drawBitmap(guiImage, false);
                                tx += fontWidth;
                                continue block45;
                            }
                            CharValue = ViText.baseLetter((char)CharValue);
                        }
                    }
                    if (CharValue > 64 && CharValue < 91) {
                        CharValue -= 65;   // CFR had folded this into the condition below, which skipped it for fonts 2 and 3
                        // Vietnamese pack: in the big font the M and W glyphs are 12 wide, the game cuts them to 9 (they look like N);
                        // in Vietnamese mode draw them whole (needed for "ĐIỂM", "MÀN")
                        boolean bigMW = fontID == 7 && ViText.viMode && (CharValue == 12 || CharValue == 22);
                        if (bigMW) {
                            fontWidth += 4;
                        } else if (fontID != 2 && fontID != 3 && (CharValue == 12 || CharValue == 22)) {
                            ++tx;
                            ++fontWidth;
                        }
                        Render.dest.set(tx, ty, tx + fontWidth, ty + fontHeight);
                        Render.src.set(CharValue * fontWidthSprite, fontYOffset, CharValue * fontWidthSprite + fontWidth, fontYOffset + fontHeight);
                        Render.drawBitmap(guiImage, false);
                        if (bigMW) {
                            fontWidth -= 4;
                            tx += 4;
                        } else if (fontID != 2 && fontID != 3 && (CharValue == 12 || CharValue == 22)) {
                            --fontWidth;
                            ++tx;
                        }
                        tx += fontWidth;
                        continue block45;
                    }
                    if (CharValue > 47 && CharValue < 58) {
                        CharValue -= 48;
                        Render.dest.set(tx, ty, tx + fontWidth, ty + fontHeight);
                        Render.src.set((CharValue += 26) * fontWidthSprite, fontYOffset, CharValue * fontWidthSprite + fontWidth, fontYOffset + fontHeight);
                        Render.drawBitmap(guiImage, false);
                        tx += fontWidth;
                        continue block45;
                    }
                    tx += fontWidth;
                }
            }
        }
    }

    static final void renderMenuBar(int myX, int myY, int myW, boolean isSelected) {
        if (isSelected) {
            Render.setAlpha(255);
            Render.dest.set(myX, myY - 1, myX + myW, myY + 9);
            if (myW == 160) {
                Render.src.set(270, 17, 430, 27);
            } else {
                Render.src.set(355, 6, 431, 16);
            }
            Render.drawBitmap(guiImage, false);
        }
        Render.setAlpha(255);
    }

    public static final void renderMenuOptionThin(String title, int myX, int mY, GUIListener myListener) {
        if (GameInput.touchReleased && GameInput.touchX >= (float)myX && GameInput.touchX <= (float)(myX + 80) && GameInput.touchY >= (float)(mY - 4) && GameInput.touchY <= (float)(mY + 14) && menuSelectedItem != menuSelectedItem2 && GameInput.touchReleased) {
            menuSelectedItem = menuSelectedItem2;
        } else if (GameInput.isTouchscreen) {
            menuSelectedItem = -1;
        }
        if (GameInput.cursorX >= (float)myX && GameInput.cursorX <= (float)(myX + 80) && GameInput.cursorY >= (float)mY && GameInput.cursorY <= (float)(mY + 14)) {
            menuSelectedItem = menuSelectedItem2;
        } else if (GameInput.isMouse && menuSelectedItem == menuSelectedItem2) {
            menuSelectedItem = -1;
        }
        GUI.renderMenuBar(myX, mY, 160, menuSelectedItem == menuSelectedItem2);
        if (menuSelectedItem != menuSelectedItem2) {
            Render.setAlpha(128);
        }
        GUI.renderText(title, 0, myX + 4, mY, Render.width, 1, 0);
        Render.setAlpha(255);
        if (menuSelectedItem == menuSelectedItem2 && (GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA] && !GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] || GameInput.isTouchscreen && GameInput.touchReleased || GameInput.mbLeft && !GameInput.mbLeftLocked || GameInput.keyboardPressed[GameInput.kbAction] && !GameInput.keyboardLocked[GameInput.kbAction])) {
            GameInput.touchReleased = false;
            if (GameInput.keyboardPressed[GameInput.kbAction]) {
                GameInput.keyboardLocked[GameInput.kbAction] = true;
            } else if (GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA]) {
                GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] = true;
            }
            menuSelectedItem = 0;
            myListener.onSelected();
        }
        ++menuSelectedItem2;
    }

    public static final void renderMenuOptionProgress(String title, int myX, int myY, int Value2, int MaxValue, GUIListener myListener) {
        boolean mLeft = false;
        boolean mRight = false;
        if (GameInput.touchReleased && GameInput.touchX >= (float)myX && GameInput.touchX <= (float)(myX + 160) && GameInput.touchY >= (float)myY && GameInput.touchY <= (float)(myY + 16)) {
            GameInput.touchReleased = false;
            if (menuSelectedItem != menuSelectedItem2) {
                menuSelectedItem = menuSelectedItem2;
            }
            if (GameInput.touchX >= (float)(myX + 78) && GameInput.touchX <= (float)(myX + 100)) {
                mLeft = true;
            }
            if (GameInput.touchX >= (float)(myX + 140) && GameInput.touchX <= (float)(myX + 160)) {
                mRight = true;
            }
        }
        if (GameInput.isMouse) {
            if (GameInput.cursorX >= (float)myX && GameInput.cursorX <= (float)(myX + 160) && GameInput.cursorY >= (float)myY && GameInput.cursorY <= (float)(myY + 10)) {
                menuSelectedItem = menuSelectedItem2;
                if (GameInput.cursorX >= (float)(myX + 78) && GameInput.cursorX <= (float)(myX + 100) && GameInput.mbLeft && !GameInput.mbLeftLocked) {
                    mLeft = true;
                    GameInput.mbLeftLocked = true;
                }
                if (GameInput.cursorX >= (float)(myX + 140) && GameInput.cursorX <= (float)(myX + 160) && GameInput.mbLeft && !GameInput.mbLeftLocked) {
                    mRight = true;
                    GameInput.mbLeftLocked = true;
                }
            } else {
                menuSelectedItem = -1;
            }
        }
        GUI.renderMenuBar(myX, myY, 160, menuSelectedItem == menuSelectedItem2);
        if (menuSelectedItem != menuSelectedItem2) {
            Render.setAlpha(128);
        }
        GUI.renderText(title, 0, myX + 4, myY, Render.width, 1, 0);
        Render.setAlpha(255);
        GUI.renderBar(myX + 160 - 69, myY + 1, Value2, MaxValue);
        if (menuSelectedItem == menuSelectedItem2) {
            if (GameInput.anyLeftPressed(true, true)) {
                mLeft = true;
            }
            if (GameInput.anyRightPressed(true, true)) {
                mRight = true;
            }
            if (mLeft && Value2 > 0) {
                myListener.onPrevious();
            }
            if (mRight && Value2 < MaxValue) {
                myListener.onNext();
            }
        }
        ++menuSelectedItem2;
    }

    public static final void renderMenuOptionSelector(String title, int myX, int myY, GUIListener myListener) {
        boolean mLeft = false;
        boolean mRight = false;
        if (GameInput.touchReleased && GameInput.touchX >= (float)myX && GameInput.touchX <= (float)(myX + 196) && GameInput.touchY >= (float)myY && GameInput.touchY <= (float)(myY + 26)) {
            GameInput.touchReleased = false;
            if (menuSelectedItem != menuSelectedItem2) {
                menuSelectedItem = menuSelectedItem2;
            }
            if (GameInput.touchX >= (float)(myX + 140) && GameInput.touchX <= (float)(myX + 180)) {
                mRight = true;
            } else if (GameInput.touchX >= (float)(myX + 100 - GUI.calculateWidth(menuSelectionTitle, 0)) && GameInput.touchX <= (float)(myX + 128)) {
                mLeft = true;
            }
        }
        if (GameInput.isMouse) {
            if (GameInput.cursorX >= (float)myX && GameInput.cursorX <= (float)(myX + 160) && GameInput.cursorY >= (float)myY && GameInput.cursorY <= (float)(myY + 10)) {
                menuSelectedItem = menuSelectedItem2;
                if (GameInput.cursorX >= (float)(myX + 78) && GameInput.cursorX <= (float)(myX + 100) && GameInput.mbLeft && !GameInput.mbLeftLocked) {
                    GameInput.mbLeftLocked = true;
                    mLeft = true;
                }
                if (GameInput.cursorX >= (float)(myX + 140) && GameInput.cursorX <= (float)(myX + 160) && GameInput.mbLeft && !GameInput.mbLeftLocked) {
                    mRight = true;
                    GameInput.mbLeftLocked = true;
                }
            } else {
                menuSelectedItem = -1;
            }
        }
        GUI.renderMenuBar(myX, myY, 160, menuSelectedItem == menuSelectedItem2);
        if (menuSelectedItem != menuSelectedItem2) {
            Render.setAlpha(128);
        }
        GUI.renderText(title, 0, myX + 4, myY, Render.width, 1, 0);
        GUI.renderText("<   " + menuSelectionTitle, 0, myX + 160 - 32 - GUI.calculateWidth(menuSelectionTitle, 0), myY, Render.width, 1, 0);
        GUI.renderText(">", 0, myX + 160 - 8, myY, Render.width, 1, 0);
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

    public static final void renderMenuOptionInputSetup(int myX, int mY, int keyIDX, int gamePadID) {
        GUI.renderMenuBar(myX, mY, 75, menuSelectedItem == menuSelectedItem2);
        if (menuSelectedItem != menuSelectedItem2) {
            Render.setAlpha(128);
        }
        if (keyIDX < 0) {
            GUI.renderText("reset default", 0, myX + 4, mY, Render.width, 1, 0);
        } else if (gamePadID < 0) {
            GUI.renderText(GameInput.keyboardConfigNames[keyIDX], 0, myX + 4, mY, Render.width, 1, 0);
            GUI.renderButton(myX + 65, mY, keyIDX, false);
        } else {
            GUI.renderText(GameInput.gamepadConfigNames[gamePadID][keyIDX], 0, myX + 4, mY, Render.width, 1, 0);
            if (GameInput.gamepads[gamePadID].mapping.visualKeyMapping != null && GameInput.gamepadConfig[gamePadID][keyIDX] < GameInput.gamepads[gamePadID].mapping.visualKeyMapping.length) {
                GUI.renderText(GameInput.gamepads[gamePadID].mapping.visualKeyMapping[GameInput.gamepadConfig[gamePadID][keyIDX]], 0, myX + 65, mY, 32, 1, 0);
            } else {
                GUI.renderText(Integer.toString(GameInput.gamepadConfig[gamePadID][keyIDX]), 0, myX + 65, mY, 32, 1, 0);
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
        GUI.renderText(caption, 0, myX + 4, mY, Render.width, 1, 0);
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
            Render.src.set(270, 0, 348, 16);
            Render.drawBitmap(guiImage, false);
            GUI.renderText(title, 0, tx, myY + 5, 190, 0, 2);
        } else {
            Render.setAlpha(100);
            GUI.renderText(title, 0, tx, myY + 5, 190, 0, 2);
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
            myListener.onSelected();
            return true;
        }
        ++menuSelectedItem2;
        return isSelected;
    }

    public static final void handleMenuSelection() {
        --menuSelectedItem2;
        if (GameInput.anyUpPressed(true, true)) {
            if (menuSelectedItem > 0) {
                --menuSelectedItem;
            }
            if (menuSelectedItem < 0) {
                menuSelectedItem = 0;
            }
            Audio.playSound(Audio.FX_UISELECT);
        }
        if (GameInput.anyDownPressed(true, true)) {
            if (menuSelectedItem < 0) {
                menuSelectedItem = 0;
            }
            if (menuSelectedItem < menuSelectedItem2) {
                ++menuSelectedItem;
            }
            Audio.playSound(Audio.FX_UISELECT);
        }
    }

    public static final void renderDialog(String message, int charLength, int myX, int myY, String buttonLeft, String buttonMid, String buttonRight, GUIListener myListener) {
        Render.dest.set(myX, myY, myX + 158, myY + 48);
        Render.src.set(0, 171, 158, 219);
        Render.drawBitmap(guiImage, false);
        if (buttonLeft == "" && buttonRight == "") {
            buttonHover = 1;
        }
        GUI.renderText(message, 0, myX + 4, myY + 5, 152, 4, charLength, 0);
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
            GUI.renderText(buttonLeft, 0, tx + 8, ty + 2, 29, 0, 0);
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
            myListener.onButtonLeft();
        }
        tx = (Render.width >> 1) - 15;
        if (buttonMid != null && buttonMid != "") {
            if (GameInput.cursorX >= (float)tx && GameInput.cursorX <= (float)(tx + 30) && GameInput.cursorY >= (float)ty && GameInput.cursorY <= (float)(ty + 14)) {
                if (buttonHover != 1) {
                    buttonHover = 1;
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
            GUI.renderText(buttonMid, 0, tx + 8, ty + 1, 29, 0, 0);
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
            GUI.renderText(buttonRight, 0, tx + 8, ty + 1, 29, 0, 0);
            Render.setAlpha(255);
        }
        if (myListener != null && GameInput.backPressed && !GameInput.backLocked) {
            GameInput.backLocked = true;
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
        GUI.renderText(title, 0, myX + 8, myY + 2, 180, 0, 0);
        if (buttonHover == 1 && (GameInput.touchReleased && GameInput.touchX >= (float)myX && GameInput.touchY >= (float)(myY - 8) && GameInput.touchX <= (float)(myX + 30) && GameInput.touchY <= (float)(myY + 20) || GameInput.cursorX >= (float)myX && GameInput.cursorX <= (float)(myX + 30) && GameInput.cursorY >= (float)(myY - 8) && GameInput.cursorY <= (float)(myY + 20) && GameInput.mbLeft && !GameInput.mbLeftLocked)) {
            if (GameInput.mbLeft) {
                GameInput.mbLeftLocked = true;
            } else {
                GameInput.touchReleased = false;
            }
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
            GUI.renderText(GameInput.getVisualMapping(0, GameInput.gpButtonA, "~0") + " to continue", 0, -999, Render.height - 24, 64, 0, 0);
        } else if (GameInput.isKeyboard) {
            GUI.renderText("~4 to continue", 0, -999, Render.height - 24, 160, 0, 0);
        }
        if (GameInput.anyButtonX(true, true) || GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA] && !GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] || GameInput.gamepads[1].buttonPressed[GameInput.gpButtonA] && !GameInput.gamepads[1].buttonLocked[GameInput.gpButtonA]) {
            if (GameInput.gamepads[0].buttonPressed[GameInput.gpButtonA]) {
                GameInput.gamepads[0].buttonLocked[GameInput.gpButtonA] = true;
            }
            if (GameInput.gamepads[1].buttonPressed[GameInput.gpButtonA]) {
                GameInput.gamepads[1].buttonLocked[GameInput.gpButtonA] = true;
            }
            myListener.onSelected();
        }
    }

    public static final void renderNavigateInstructions(boolean movementInfo, boolean backInfo, String backText, GUIListener myListener) {
        if (GameInput.isTouchscreen || GameInput.isMouse) {
            int tx = Render.width - 36;
            int ty = Render.height - 24;
            if (GameInput.isTouchscreen || GameInput.cursorX >= (float)(tx - 2) && GameInput.cursorX <= (float)(tx + 34) && GameInput.cursorY >= (float)(ty - 8) && GameInput.cursorY <= (float)(ty + 18)) {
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
                if (myListener != null) {
                    myListener.onSelected();
                }
            }
            if (backInfo) {
                GUI.renderText(backText, 0, tx + 3, ty + 1, 29, 0, 0);
            }
            Render.setAlpha(255);
        } else if (GameInput.isGamepad) {
            if (movementInfo) {
                GUI.renderText("~D " + GameInput.getVisualMapping(0, GameInput.gpButtonA, "~0") + ":select", 0, 16, Render.height - 24, 160, 0, 0);
            }
            if (backInfo) {
                GUI.renderText(GameInput.getVisualMapping(0, GameInput.gpButtonB, "~1") + ":" + backText, 0, Render.width - 48, Render.height - 24, 64, 0, 0);
            }
        } else if (GameInput.isKeyboard) {
            if (movementInfo) {
                GUI.renderText("~D ~4:select", 0, 16, Render.height - 24, 160, 0, 0);
            }
            if (backInfo) {
                GUI.renderText("~6:" + backText, 0, Render.width - 58, Render.height - 24, 64, 0, 0);
            }
        }
        if (GameInput.anyBackPressed(true, true)) {
            if (GameInput.backPressed) {
                GameInput.backLocked = true;
            }
            if (GameInput.gamepads[0].buttonPressed[GameInput.gpButtonB]) {
                GameInput.gamepads[0].buttonLocked[GameInput.gpButtonB] = true;
            }
            if (GameInput.gamepads[1].buttonPressed[GameInput.gpButtonB]) {
                GameInput.gamepads[1].buttonLocked[GameInput.gpButtonB] = true;
            }
            if (myListener != null) {
                myListener.onSelected();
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

    static {
        buttonHover = -1;
    }
}

