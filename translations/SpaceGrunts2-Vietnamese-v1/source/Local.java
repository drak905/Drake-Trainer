package com.orangepixel.utils;

import com.badlogic.gdx.Gdx;
import com.badlogic.gdx.files.FileHandle;
import com.badlogic.gdx.utils.I18NBundle;
import com.orangepixel.spacegrunts2.Globals;
import java.util.Locale;

/** Space Grunts 2 Vietnamese pack: same API as the game's Local; loads locals/sg2vi (Vietnamese) or the game's own bundle (F11). */
public class Local {
    private static I18NBundle myBundle;

    public static final void init() {
        Local.initLanguage(null);
    }

    public static final void initLanguage(String language) {
        if (ViText.isVi()) {
            try {
                FileHandle vi = Gdx.files.internal("locals/sg2vi");
                myBundle = I18NBundle.createBundle(vi, Locale.ROOT);
                Globals.debug("Local initialised (vi)");
                return;
            } catch (Throwable t) {
                ViText.dbg("vi bundle failed: " + t);
            }
        }
        FileHandle baseFileHandle = Gdx.files.internal("locals/sg2");
        Locale myLoc = language == null ? Locale.getDefault() : new Locale(language);
        Globals.debug("Local initialised (" + myLoc.toString() + ")");
        myBundle = I18NBundle.createBundle(baseFileHandle, myLoc);
        Globals.debug("Bundle:" + myBundle.getLocale());
    }

    public static final String get(String key) {
        return myBundle.get(key);
    }

    public static final String format(String key, Object args) {
        return myBundle.format(key, args);
    }
}
