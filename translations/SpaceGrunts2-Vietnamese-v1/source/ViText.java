package com.orangepixel.utils;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileWriter;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;
import java.text.Normalizer;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.Properties;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * Space Grunts 2 Vietnamese pack: translation table for the hard-coded text (English -> Vietnamese, English if missing)
 * and the F11 Vietnamese / English switch. The 444 bundle texts come from locals/sg2vi.properties through the shadowed Local.
 * Table lines (strings_vi.tsv): "English TAB Vietnamese" exact; "=pattern" rule with {0} {1} wildcards; "*fragment" substring.
 */
public final class ViText {
    /** Every character the fonts must be able to draw (added to the FreeType glyph set in GUI.loadFont). */
    public static final String EXTRA_CHARS = buildExtra();

    public static volatile boolean viMode = true;

    private static final HashMap<String, String> EXACT = new HashMap<String, String>();
    private static final HashMap<String, String> EXACT_CI = new HashMap<String, String>();
    private static final HashMap<String, String> CACHE = new HashMap<String, String>();
    private static final List<Object[]> RULES = new ArrayList<Object[]>();   // {Pattern, String template}
    private static final List<String[]> FRAGS = new ArrayList<String[]>();   // {english, vietnamese}
    private static final HashSet<String> MISSED = new HashSet<String>();
    private static boolean loaded = false;
    private static boolean debug = false;
    private static PrintWriter log;
    private static long toggleFrame = -1;
    private static final Pattern LEAD = Pattern.compile("^((?:[\\s<>:;|]|~.)*)");
    private static final Pattern TRAIL = Pattern.compile("((?:[\\s<>:;|]|~.)*)$");

    private ViText() {
    }

    private static String buildExtra() {
        StringBuilder sb = new StringBuilder();
        for (int c = 0x20; c < 0x250; c++) {
            sb.append((char) c);
        }
        for (int c = 0x1E00; c <= 0x1EFF; c++) {
            sb.append((char) c);
        }
        sb.append("\u2013\u2014\u2018\u2019\u201C\u201D\u2022\u2026\u00A0");
        return sb.toString();
    }

    private static File prefsFile() {
        return new File(System.getProperty("user.home"), ".prefs/drake_spacegrunts2_vi.properties");
    }

    public static synchronized void init() {
        if (loaded) {
            return;
        }
        loaded = true;
        try {
            File flag = new File("SpaceGrunts2VI/debug.flag");
            debug = flag.exists();
            if (debug) {
                log = new PrintWriter(new java.io.OutputStreamWriter(new java.io.FileOutputStream("SpaceGrunts2VI/vi.log", true), StandardCharsets.UTF_8), true);
            }
        } catch (Throwable t) {
            debug = false;
        }
        try {
            File f = prefsFile();
            if (f.exists()) {
                Properties p = new Properties();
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
                    } else if (en.startsWith("*")) {
                        FRAGS.add(new String[] {en.substring(1), vi});
                    } else {
                        EXACT.put(en, vi);
                        String lc = en.toLowerCase(Locale.ENGLISH);
                        if (!EXACT_CI.containsKey(lc)) {
                            EXACT_CI.put(lc, vi);
                        }
                        n++;
                    }
                }
                r.close();
            }
            Collections.sort(FRAGS, new Comparator<String[]>() {
                public int compare(String[] a, String[] b) {
                    return b[0].length() - a[0].length();
                }
            });
        } catch (Throwable t) {
            dbg("load error " + t);
        }
        dbg("ViText loaded " + n + " strings, " + RULES.size() + " rules, " + FRAGS.size() + " fragments, mode=" + (viMode ? "vi" : "en")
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
        StringBuilder sb = new StringBuilder();
        int i = 0;
        while (i < pattern.length()) {
            char c = pattern.charAt(i);
            if (c == '{' && i + 2 < pattern.length() && pattern.charAt(i + 2) == '}') {
                sb.append("(.*?)");
                i += 3;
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

    public static boolean isVi() {
        if (!loaded) {
            init();
        }
        return viMode;
    }

    /** Called every frame from GUI.renderText; F11 switches Vietnamese/English (once per frame). */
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
                    CACHE.clear();
                    dbg("F11 -> " + (viMode ? "vi" : "en"));
                    save();
                    com.orangepixel.spacegrunts2.Globals.fetchLocalization();
                }
            }
        } catch (Throwable t) {
            dbg("toggle error " + t);
        }
    }

    private static void save() {
        try {
            File f = prefsFile();
            f.getParentFile().mkdirs();
            Properties p = new Properties();
            p.setProperty("lang", viMode ? "vi" : "en");
            java.io.FileOutputStream out = new java.io.FileOutputStream(f);
            p.store(out, "Space Grunts 2 Vietnamese pack language (F11)");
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
        if (CACHE.size() > 4000) {
            CACHE.clear();
        }
        CACHE.put(en, r);
        return r;
    }

    private static boolean containsLetters(String s) {
        int n = 0;
        for (int i = 0; i < s.length(); i++) {
            char ch = s.charAt(i);
            if (ch > 127) {
                return false;   // already Vietnamese
            }
            if (Character.isLetter(ch)) {
                n++;
            }
        }
        return n >= 3;
    }

    private static String exact(String en) {
        String v = EXACT.get(en);
        return v != null ? v : EXACT_CI.get(en.toLowerCase(Locale.ENGLISH));
    }

    private static String applyRules(String en) {
        for (Object[] rule : RULES) {
            Matcher m = ((Pattern) rule[0]).matcher(en);
            if (m.matches()) {
                String t = (String) rule[1];
                for (int g = 1; g <= m.groupCount(); g++) {
                    String part = m.group(g);
                    String tp = exact(part);
                    t = t.replace("{" + (g - 1) + "}", tp != null ? tp : part);
                }
                return t;
            }
        }
        return null;
    }

    private static String translate(String en) {
        String v = exact(en);
        if (v != null) {
            return v;
        }
        v = applyRules(en);
        if (v != null) {
            return v;
        }
        Matcher lm = LEAD.matcher(en);
        String lead = lm.find() ? lm.group(1) : "";
        String rest = en.substring(lead.length());
        Matcher tm = TRAIL.matcher(rest);
        String trail = tm.find() ? tm.group(1) : "";
        String core = rest.substring(0, rest.length() - trail.length());
        if (core.length() > 0 && (lead.length() > 0 || trail.length() > 0)) {
            String cv = exact(core);
            if (cv == null) {
                cv = applyRules(core);
            }
            if (cv != null) {
                return lead + cv + trail;
            }
        }
        // fragments: built strings such as "Attack:[YELLOW]5[]\nDefense:..." or "Playtime:2 hours 5 minutes"
        String out = en;
        boolean changed = false;
        for (String[] f : FRAGS) {
            if (out.indexOf(f[0]) >= 0) {
                String o2 = replaceBounded(out, f[0], f[1]);
                if (!o2.equals(out)) {
                    out = o2;
                    changed = true;
                }
            }
        }
        return changed ? out : null;
    }

    /** Replace all occurrences of a fragment; a fragment that starts or ends with a letter must sit on a word edge. */
    private static String replaceBounded(String s, String from, String to) {
        boolean lb = Character.isLetter(from.charAt(0));
        boolean rb = Character.isLetter(from.charAt(from.length() - 1));
        StringBuilder sb = new StringBuilder();
        int pos = 0;
        int idx;
        while ((idx = s.indexOf(from, pos)) >= 0) {
            int end = idx + from.length();
            boolean ok = !(lb && idx > 0 && Character.isLetter(s.charAt(idx - 1)))
                      && !(rb && end < s.length() && Character.isLetter(s.charAt(end)));
            sb.append(s, pos, idx);
            sb.append(ok ? to : from);
            pos = end;
        }
        sb.append(s, pos, s.length());
        return sb.toString();
    }
}
