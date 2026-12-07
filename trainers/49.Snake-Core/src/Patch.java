import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Map;
import java.util.jar.JarFile;
import java.util.function.Consumer;
import jdk.internal.org.objectweb.asm.*;
import jdk.internal.org.objectweb.asm.tree.*;

public class Patch implements Opcodes {
    private static final String GAME = "com/orangepixel/snakecore/";
    private static final String UTIL = "com/orangepixel/utils/";
    private static final String WORLD = GAME + "World";
    private static final String UNIT = GAME + "ai/miniunit";
    private static final String TRAINER = "drake/snakecore/Trainer";
    private static final String PARAM = "com/badlogic/gdx/graphics/g2d/freetype/FreeTypeFontGenerator";
    private static final String FONT_SIG = "(L" + PARAM + "$FreeTypeFontParameter;)Lcom/badlogic/gdx/graphics/g2d/BitmapFont;";

    public static void main(String[] args) throws IOException {
        Map<String, Consumer<ClassNode>> classes = Map.of(
            GAME + "myCanvas", Patch::canvas,
            UNIT, Patch::unit,
            WORLD, Patch::world,
            GAME + "Globals", Patch::globals,
            GAME + "ai/MonsterEntity", Patch::monster,
            UTIL + "GUI", Patch::gui
        );
        try (var jar = new JarFile(args[0])) {
            for (var entry : classes.entrySet()) {
                var name = entry.getKey() + ".class";
                var node = new ClassNode();
                try (var source = jar.getInputStream(jar.getJarEntry(name))) {
                    new ClassReader(source).accept(node, ClassReader.EXPAND_FRAMES);
                }
                entry.getValue().accept(node);
                var output = new ClassWriter(ClassWriter.COMPUTE_FRAMES);
                node.accept(output);
                var destination = Path.of(args[1], name);
                Files.createDirectories(destination.getParent());
                Files.write(destination, output.toByteArray());
            }
        }
    }

    private static MethodNode method(ClassNode node, String name, String desc) {
        return node.methods.stream().filter(m -> m.name.equals(name) && m.desc.equals(desc))
            .findFirst().orElseThrow(() -> new IllegalStateException(node.name + "." + name + desc));
    }

    private static MethodInsnNode call(String method, String desc) {
        return new MethodInsnNode(INVOKESTATIC, TRAINER, method, desc);
    }

    private static void checked(int actual, int desired, String name) {
        if (actual != desired) throw new IllegalStateException(name + " matched " + actual + " times, expected " + desired);
        System.out.println(name + " matched " + actual);
    }

    private static int field(MethodNode method, int opcode, String owner, String name, String hook, String desc) {
        int count = 0;
        for (AbstractInsnNode insn : method.instructions.toArray()) {
            if (!(insn instanceof FieldInsnNode f) || f.getOpcode() != opcode
                    || !f.owner.equals(owner) || !f.name.equals(name)) continue;
            if (opcode == GETSTATIC) method.instructions.insert(f, call(hook, desc));
            else method.instructions.insertBefore(f, call(hook, desc));
            ++count;
        }
        return count;
    }

    private static void canvas(ClassNode node) {
        MethodNode render = method(node, "renderPostLights", "()V");
        int count = 0;
        for (var insn : render.instructions.toArray()) {
            if (insn.getOpcode() != RETURN) continue;
            render.instructions.insertBefore(insn, call("frame", "()V"));
            ++count;
        }
        checked(count, 1, "overlay render");
        checked(field(method(node, "GameLoop", "()V"), PUTSTATIC, WORLD, "doGameOver",
            "collisionFailure", "(Z)Z"), 1, "squad collision");
        var hud = method(node, "renderHud", "()V");
        count = 0;
        for (var insn : hud.instructions.toArray()) {
            if (insn.getOpcode() != ISUB || !(insn.getPrevious() instanceof IntInsnNode pixels)
                    || pixels.operand != 32 || !(pixels.getPrevious() instanceof FieldInsnNode width)
                    || !width.owner.equals(UTIL + "Render") || !width.name.equals("width")) continue;
            hud.instructions.insert(insn, call("plasmaHudX", "(I)I"));
            ++count;
        }
        checked(count, 1, "Plasma HUD position");
    }

    private static void earlyReturn(MethodNode method, InsnList condition) {
        var vanilla = new LabelNode();
        condition.add(new JumpInsnNode(IFEQ, vanilla));
        condition.add(new InsnNode(RETURN));
        condition.add(vanilla);
        method.instructions.insert(condition);
    }

    private static void unit(ClassNode node) {
        for (var signature : new String[][]{{"die", "()V"}, {"decreaseEnergy", "(I)V"}}) {
            var condition = new InsnList();
            condition.add(call("god", "()Z"));
            earlyReturn(method(node, signature[0], signature[1]), condition);
        }
        var movement = method(node, "update", "()V");
        checked(field(movement, GETSTATIC, WORLD, "armySpeed", "speed", "(I)I"), 1, "squad velocity");
        checked(field(movement, PUTSTATIC, WORLD, "doGameOver", "collisionFailure", "(Z)Z"), 1, "hazard collision");
        var condition = new InsnList();
        condition.add(new VarInsnNode(ALOAD, 0));
        condition.add(new VarInsnNode(ILOAD, 1));
        condition.add(call("blocked", "(L" + UNIT + ";I)Z"));
        earlyReturn(method(node, "nextDirection", "(I)V"), condition);
    }

    private static void world(ClassNode node) {
        checked(field(method(node, "update", "()V"), PUTSTATIC, WORLD, "hasPowerShieldCountdown",
            "keepShield", "(I)I"), 1, "shield countdown");
    }

    private static void monster(ClassNode node) {
        MethodNode update = method(node, "update", "(L" + UNIT + ";L" + WORLD + ";)V");
        int count = 0;
        for (var insn : update.instructions.toArray()) {
            if (!(insn instanceof FieldInsnNode f) || f.getOpcode() != PUTFIELD || !f.name.equals("aiCountdown")
                    || f.getPrevious().getOpcode() != ISUB) continue;
            update.instructions.insertBefore(f, new VarInsnNode(ALOAD, 0));
            update.instructions.insertBefore(f, call("pickupLifetime", "(IL" + GAME + "ai/EntitySprite;)I"));
            ++count;
        }
        checked(count, 11, "pickup countdown decrement sites");
    }

    private static void globals(ClassNode node) {
        var fetch = method(node, "fetchLocalization", "()V");
        int count = 0;
        for (var insn : fetch.instructions.toArray()) {
            if (!(insn instanceof LdcInsnNode l) || !"en".equals(l.cst)) continue;
            fetch.instructions.insert(l, call("language", "(Ljava/lang/String;)Ljava/lang/String;"));
            ++count;
        }
        checked(count, 1, "locale selection");
    }

    private static void gui(ClassNode node) {
        var font = method(node, "loadFont", "(Ljava/lang/String;Lcom/badlogic/gdx/graphics/Color;IZZI)V");
        int count = 0;
        for (var insn : font.instructions.toArray()) {
            if (!(insn instanceof MethodInsnNode m) || !m.owner.equals(PARAM) || !m.name.equals("generateFont")
                    || !m.desc.equals(FONT_SIG)) continue;
            font.instructions.set(m, call("generateFonts", "(L" + PARAM + ";" + FONT_SIG.substring(1)));
            ++count;
        }
        checked(count, 1, "Vietnamese font");
        for (var signature : new String[][]{{"renderText", "(Ljava/lang/String;IIIII)V"},
                {"calculateWidth", "(Ljava/lang/String;I)I"}, {"calculateHeight", "(Ljava/lang/String;II)I"}}) {
            var target = method(node, signature[0], signature[1]);
            var translation = new InsnList();
            translation.add(new VarInsnNode(ALOAD, 0));
            translation.add(call("translate", "(Ljava/lang/String;)Ljava/lang/String;"));
            translation.add(new VarInsnNode(ASTORE, 0));
            target.instructions.insert(translation);
        }
    }
}
