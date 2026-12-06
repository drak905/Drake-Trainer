package com.orangepixel.utils;

import java.io.BufferedReader;
import java.io.File;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.PrintWriter;
import java.io.FileWriter;
import java.nio.charset.StandardCharsets;
import java.text.Normalizer;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.Properties;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * Space Grunts Vietnamese pack: translation table (English -> Vietnamese, English if missing).
 * Used by the shadowed GUI class. F11 switches Vietnamese/English at run time.
 */
public final class ViText {
    /** The 67 Vietnamese capitals that have their own glyph in the extended font sheet (order = sheet order). */
    public static final String VI_CHARS =
        "\u00C0\u00C1\u1EA2\u00C3\u1EA0\u0102\u1EB0\u1EAE\u1EB2\u1EB4\u1EB6\u00C2\u1EA6\u1EA4\u1EA8\u1EAA\u1EAC"
      + "\u00C8\u00C9\u1EBA\u1EBC\u1EB8\u00CA\u1EC0\u1EBE\u1EC2\u1EC4\u1EC6"
      + "\u00CC\u00CD\u1EC8\u0128\u1ECA"
      + "\u00D2\u00D3\u1ECE\u00D5\u1ECC\u00D4\u1ED2\u1ED0\u1ED4\u1ED6\u1ED8\u01A0\u1EDC\u1EDA\u1EDE\u1EE0\u1EE2"
      + "\u00D9\u00DA\u1EE6\u0168\u1EE4\u01AF\u1EEA\u1EE8\u1EEC\u1EEE\u1EF0"
      + "\u1EF2\u00DD\u1EF6\u1EF8\u1EF4"
      + "\u0110";

    public static volatile boolean viMode = true;

    private static final HashMap<String, String> MAP = new HashMap<String, String>();
    private static final HashMap<String, String> CACHE = new HashMap<String, String>();
    private static final List<Object[]> RULES = new ArrayList<Object[]>();   // {Pattern, String template}
    private static final HashSet<String> MISSED = new HashSet<String>();
    private static boolean loaded = false;
    private static boolean debug = false;
    private static PrintWriter log;
    private static long toggleFrame = -1;
    private static final Pattern LEAD = Pattern.compile("^((?:[\\s<>:;|]|~.|\\}.|&.|\\^.)*)");
    private static final Pattern TRAIL = Pattern.compile("((?:[\\s<>:;|]|~.|\\}.)*)$");

    private ViText() {
    }

    public static synchronized void init() {
        if (loaded) {
            return;
        }
        loaded = true;
        try {
            File flag = new File("SpaceGruntsVI/debug.flag");
            debug = flag.exists();
            if (debug) {
                log = new PrintWriter(new FileWriter("SpaceGruntsVI/vi.log", true), true);
            }
        } catch (Throwable t) {
            debug = false;
        }
        try {
            Properties p = new Properties();
            File f = new File(System.getProperty("user.home"), ".prefs/drake_spacegrunts_vi.properties");
            if (f.exists()) {
                java.io.FileInputStream in = new java.io.FileInputStream(f);
                p.load(in);
                in.close();
                viMode = !"en".equals(p.getProperty("lang", "vi"));
            }
        } catch (Throwable t) {
            // keep default
        }
        int n = 0;
        try {
            InputStream in = ViText.class.getResourceAsStream("/strings_vi.tsv");
            if (in != null) {
                BufferedReader r = new BufferedReader(new InputStreamReader(in, StandardCharsets.UTF_8));
                String line;
                while ((line = r.readLine()) != null) {
                    if (line.isEmpty() || line.charAt(0) == '#') {
                        continue;
                    }
                    if (line.charAt(0) == '\uFEFF') {
                        line = line.substring(1);
                    }
                    int tab = line.indexOf('\t');
                    if (tab < 0) {
                        continue;
                    }
                    String en = unesc(line.substring(0, tab));
                    String vi = Normalizer.normalize(unesc(line.substring(tab + 1)), Normalizer.Form.NFC);
                    if (en.startsWith("=")) {
                        addRule(en.substring(1), vi);
                    } else {
                        MAP.put(en.toLowerCase(Locale.ENGLISH), vi);
                        n++;
                    }
                }
                r.close();
            }
        } catch (Throwable t) {
            dbg("load error " + t);
        }
        dbg("ViText loaded " + n + " strings, " + RULES.size() + " rules, mode=" + (viMode ? "vi" : "en")
            + ", GUI from " + codeSource(GUI.class) + ", ViText from " + codeSource(ViText.class));
    }

    private static String codeSource(Class<?> c) {
        try {
            return String.valueOf(c.getProtectionDomain().getCodeSource().getLocation());
        } catch (Throwable t) {
            return "?";
        }
    }

    private static void addRule(String pattern, String template) {
        // pattern uses {0} {1} as wildcards; everything else literal
        StringBuilder sb = new StringBuilder();
        int i = 0;
        while (i < pattern.length()) {
            char c = pattern.charAt(i);
            if (c == '{' && i + 2 < pattern.length() && pattern.charAt(i + 2) == '}') {
                sb.append("(.*?)");
                i += 3;
            } else if (c == '{' && i + 3 < pattern.length() && pattern.charAt(i + 1) == '#' && pattern.charAt(i + 3) == '}') {
                sb.append("(\\d+)");   // {#N}: digits only
                i += 4;
            } else {
                sb.append(Pattern.quote(String.valueOf(c)));
                i++;
            }
        }
        RULES.add(new Object[] {Pattern.compile("^" + sb + "$", Pattern.DOTALL), template});
    }

    private static String unesc(String s) {
        if (s.indexOf('\\') < 0) {
            return s;
        }
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if (c == '\\' && i + 1 < s.length()) {
                char d = s.charAt(++i);
                sb.append(d == 't' ? '\t' : d == 'n' ? '\n' : d == 'r' ? '\r' : d);
            } else {
                sb.append(c);
            }
        }
        return sb.toString();
    }

    public static void dbg(String s) {
        if (debug && log != null) {
            log.println(System.currentTimeMillis() + " " + s);
        }
    }

    /** Called from GUI.renderText every frame; F11 toggles Vietnamese/English (once per frame). */
    public static void pollToggle() {
        try {
            if (!loaded) {
                init();
            }
            if (com.badlogic.gdx.Gdx.input != null && com.badlogic.gdx.Gdx.input.isKeyJustPressed(com.badlogic.gdx.Input.Keys.F11)) {
                long fid = com.badlogic.gdx.Gdx.graphics.getFrameId();
                if (fid != toggleFrame) {
                    toggleFrame = fid;
                    viMode = !viMode;
                    dbg("F11 -> " + (viMode ? "vi" : "en"));
                    save();
                }
            }
        } catch (Throwable t) {
            // never break the game for a language toggle
        }
    }

    private static void save() {
        try {
            File f = new File(System.getProperty("user.home"), ".prefs/drake_spacegrunts_vi.properties");
            f.getParentFile().mkdirs();
            Properties p = new Properties();
            p.setProperty("lang", viMode ? "vi" : "en");
            java.io.FileOutputStream out = new java.io.FileOutputStream(f);
            p.store(out, "Space Grunts Vietnamese pack language (F11)");
            out.close();
        } catch (Throwable t) {
            // ignore
        }
    }

    /** Translate a string for display. Returns the same instance when nothing applies. */
    public static String tr(String en) {
        if (en == null || en.length() == 0 || !viMode) {
            return en;
        }
        if (!loaded) {
            init();
        }
        String c = CACHE.get(en);
        if (c != null) {
            return c;
        }
        String r = translate(en);
        if (r == null) {
            r = en;
            if (debug && containsLetters(en) && MISSED.add(en)) {
                dbg("MISS [" + en.replace("\n", "\\n") + "]");
            }
        }
        if (CACHE.size() > 5000) {
            CACHE.clear();
        }
        CACHE.put(en, r);
        return r;
    }

    private static boolean containsLetters(String s) {
        int n = 0;
        for (int i = 0; i < s.length(); i++) {
            if (Character.isLetter(s.charAt(i))) {
                n++;
            }
        }
        return n >= 2;
    }

    private static String mapGet(String en) {
        return MAP.get(en.toLowerCase(Locale.ENGLISH));
    }

    private static String translate(String en) {
        String v = mapGet(en);
        if (v != null) {
            return v;
        }
        // rules with wildcards (built strings)
        for (Object[] rule : RULES) {
            Matcher m = ((Pattern) rule[0]).matcher(en);
            if (m.matches()) {
                String t = (String) rule[1];
                for (int g = 1; g <= m.groupCount(); g++) {
                    String part = m.group(g);
                    String tp = mapGet(part);
                    t = t.replace("{" + (g - 1) + "}", tp != null ? tp : part);
                }
                return t;
            }
        }
        // strip leading / trailing control codes and spaces and try the core
        Matcher lm = LEAD.matcher(en);
        String lead = lm.find() ? lm.group(1) : "";
        String rest = en.substring(lead.length());
        Matcher tm = TRAIL.matcher(rest);
        String trail = tm.find() ? tm.group(1) : "";
        String core = rest.substring(0, rest.length() - trail.length());
        if (core.length() > 0 && (lead.length() > 0 || trail.length() > 0)) {
            String cv = mapGet(core);
            if (cv != null) {
                return lead + cv + trail;
            }
            for (Object[] rule : RULES) {
                Matcher m = ((Pattern) rule[0]).matcher(core);
                if (m.matches()) {
                    String t = (String) rule[1];
                    for (int g = 1; g <= m.groupCount(); g++) {
                        String part = m.group(g);
                        String tp = mapGet(part);
                        t = t.replace("{" + (g - 1) + "}", tp != null ? tp : part);
                    }
                    return lead + t + trail;
                }
            }
        }
        return null;
    }

    /** index of the capital in VI_CHARS or -1 */
    public static int viIndex(char c) {
        return VI_CHARS.indexOf(c);
    }

    /** the plain A-Z letter under a Vietnamese capital (used when a style has no accent glyphs) */
    public static char baseLetter(char c) {
        if (c == '\u0110') {
            return 'D';
        }
        String d = Normalizer.normalize(String.valueOf(c), Normalizer.Form.NFD);
        char b = d.charAt(0);
        return (b >= 'A' && b <= 'Z') ? b : c;
    }
}
