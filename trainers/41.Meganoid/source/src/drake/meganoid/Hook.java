package drake.meganoid;

import com.badlogic.gdx.ApplicationListener;

/** Wraps the game's ApplicationListener. Game first, then trainer. */
final class Hook implements ApplicationListener {
    private final ApplicationListener g;

    Hook(ApplicationListener g) { this.g = g; }

    @Override public void create() { g.create(); }
    @Override public void resize(int w, int h) { g.resize(w, h); }
    @Override public void pause() { g.pause(); }
    @Override public void resume() { g.resume(); }
    @Override public void dispose() { g.dispose(); Trainer.shutdown(); }

    @Override
    public void render() {
        g.render();
        try {
            if (Trainer.wantsDoubleStep()) g.render(); // speed mode 2: whole game x2
        } catch (Throwable e) {
            Trainer.err("render2", e);
        }
        Trainer.afterFrame();
    }
}
