package drake.spacegrunts;

import com.orangepixel.spacegrunts.DrakeHook;
import com.orangepixel.spacegrunts.DrakeTrainer;

/**
 * Wrapper main class. config.json starts this class instead of the game's Main.
 * We start a small watcher thread, then call the real main.
 * Nothing here may stop the game from starting: every trainer error is caught and logged.
 */
public final class Boot {
    private Boot() {}

    public static void main(String[] args) {
        try {
            DrakeTrainer.init();
            Thread t = new Thread(Boot::watch, "SpaceGruntsTrainer-hook");
            t.setDaemon(true);
            t.start();
        } catch (Throwable e) {
            try { DrakeTrainer.log("Boot init failed: " + e); } catch (Throwable ignore) {}
        }
        com.orangepixel.spacegrunts.Main.main(args);
    }

    /** Waits for the libGDX window, then swaps its listener for our wrapper. */
    private static void watch() {
        try {
            for (int i = 0; i < 1200; i++) { // up to 60 s
                if (com.badlogic.gdx.Gdx.graphics instanceof com.badlogic.gdx.backends.lwjgl3.Lwjgl3Graphics) {
                    com.badlogic.gdx.backends.lwjgl3.Lwjgl3Window w =
                        ((com.badlogic.gdx.backends.lwjgl3.Lwjgl3Graphics) com.badlogic.gdx.Gdx.graphics).getWindow();
                    if (w != null) {
                        java.lang.reflect.Field f = com.badlogic.gdx.backends.lwjgl3.Lwjgl3Window.class.getDeclaredField("listener");
                        f.setAccessible(true);
                        com.badlogic.gdx.ApplicationListener orig = (com.badlogic.gdx.ApplicationListener) f.get(w);
                        if (!(orig instanceof DrakeHook)) {
                            f.set(w, new DrakeHook(orig));
                            DrakeTrainer.log("hook installed (listener " + orig.getClass().getName() + ")");
                        }
                        return;
                    }
                }
                Thread.sleep(50);
            }
            DrakeTrainer.log("hook: window not found within 60 s");
        } catch (Throwable e) {
            DrakeTrainer.log("hook failed: " + e);
        }
    }
}
