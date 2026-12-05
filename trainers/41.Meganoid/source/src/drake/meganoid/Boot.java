package drake.meganoid;

/**
 * Wrapper main class. The launcher (app\Meganoid.json) starts this class instead of the
 * game's DesktopLauncher. We start a small watcher thread, then call the real main.
 * Nothing here may stop the game from starting: every trainer error is caught and logged.
 */
public final class Boot {
    private Boot() {}

    public static void main(String[] args) throws Exception {
        try {
            Trainer.init();
            Thread t = new Thread(Boot::watch, "MeganoidTrainer-hook");
            t.setDaemon(true);
            t.start();
        } catch (Throwable e) {
            Trainer.log("Boot init failed: " + e);
        }
        com.orangepixel.meganoid2017.DesktopLauncher.main(args);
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
                        if (!(orig instanceof Hook)) {
                            f.set(w, new Hook(orig));
                            Trainer.log("hook installed (listener " + orig.getClass().getName() + ")");
                        }
                        return;
                    }
                }
                Thread.sleep(50);
            }
            Trainer.log("hook: window not found within 60 s");
        } catch (Throwable e) {
            Trainer.log("hook failed: " + e);
        }
    }
}
