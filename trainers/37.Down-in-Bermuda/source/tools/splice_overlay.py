"""Build src/bm_overlay.cpp from src/bm_overlay.cpp.todo (Ghost Song overlay, renamed) + tools/menu_block.cpp.txt."""
import os, re
here = os.path.dirname(os.path.abspath(__file__))
src = os.path.join(here, "..", "src")
t = open(os.path.join(src, "bm_overlay.cpp.todo"), encoding="utf-8").read()
blk = open(os.path.join(here, "menu_block.cpp.txt"), encoding="utf-8").read()

a = t.index("/* ------------------------------------------------------------------ menu widgets */")
b = t.index("static void draw_toast")
t = t[:a] + blk + t[b:]

# drop the Ghost Song "add amount" setting
t = t.replace("static int   g_amount = 10000;\n", "")
t = re.sub(r'    g_amount\s+= GetPrivateProfileIntA\("ui", "add_amount", 10000, g_ini\);\n', "", t)
t = t.replace("    if (g_amount < 1) g_amount = 1;\n    bm_set_add_amount(g_amount);\n", "")
t = t.replace('    snprintf(b, sizeof b, "%d", g_amount);\n    WritePrivateProfileStringA("ui", "add_amount", b, g_ini);\n', "")

# marker drawing + snapshot type
t = t.replace("    if (g_menu_open) draw_menu(snap, sc_ui);\n    else draw_hud(snap, sc_ui);\n",
              "    draw_markers(snap, sc_ui);\n    if (g_menu_open) draw_menu(snap, sc_ui);\n    else draw_hud(snap, sc_ui);\n")

# language toggle (F11)
t = t.replace('extern "C" long bm_overlay_frames(void)',
              'extern "C" void bm_overlay_toggle_language(void) {\n'
              '    if (!g_font_vi_ok) return;\n'
              '    g_lang = g_lang ? 0 : 1;\n'
              '    ini_save();\n'
              '    bm_overlay_toast("Language: English", "Ngôn ngữ: Tiếng Việt");\n'
              '}\n'
              'extern "C" long bm_overlay_frames(void)')
open(os.path.join(src, "bm_overlay.cpp"), "w", encoding="utf-8", newline="\n").write(t)
print("bm_overlay.cpp written", len(t))
