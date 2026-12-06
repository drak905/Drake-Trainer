package drake.spacegrunts2;

import com.badlogic.gdx.ApplicationListener;

/** Wraps the game's ApplicationListener. Game first, then trainer. */
public final class DrakeHook implements ApplicationListener {
    private final ApplicationListener g;

    public DrakeHook(ApplicationListener g) { this.g = g; }

    @Override public void create() { g.create(); }
    @Override public void resize(int w, int h) { g.resize(w, h); }
    @Override public void pause() { g.pause(); }
    @Override public void resume() { g.resume(); }
    @Override public void dispose() { g.dispose(); DrakeTrainer.shutdown(); }

    @Override
    public void render() {
        DrakeTrainer.beforeFrame();
        g.render();
        DrakeTrainer.afterFrame();
    }
}
