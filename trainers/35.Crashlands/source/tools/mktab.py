"""Build name->function table from the exe's script table (triples: func, ptr, name)."""
import json, struct, pefile, re
P = r"E:\EpicGames\Crashlands\Crashlands.exe"
pe = pefile.PE(P, fast_load=True)
data = open(P, "rb").read()
base = pe.OPTIONAL_HEADER.ImageBase
secs = [(base + s.VirtualAddress, s.Misc_VirtualSize, s.PointerToRawData, s.Name.rstrip(b"\0").decode()) for s in pe.sections]
def va2off(v):
    for a, n, r, _ in secs:
        if a <= v < a + n: return r + v - a
def cstr(v):
    o = va2off(v)
    if o is None: return None
    e = data.index(b"\0", o)
    t = data[o:e]
    if 1 < len(t) < 200 and all(32 <= c < 127 for c in t): return t.decode()
text_lo, text_hi = base + 0x1000, base + 0x1000 + 0x1d5eab8
d = next(s for s in secs if s[3] == ".data")
o0 = d[2]; o1 = min(o0 + d[1], len(data))
tab = {}
for o in range(o0, o1 - 24, 8):
    nm, f, p = struct.unpack("<QQQ", data[o:o + 24])
    if text_lo <= f < text_hi and base <= nm < base + 0x2900000:
        s = cstr(nm)
        if s and (s.startswith("gml_Script_") or s.startswith("gml_GlobalScript_") or s.startswith("gml_Object_")):
            tab[s] = f
print(len(tab))
json.dump({k: hex(v) for k, v in tab.items()}, open(r"E:\002.Github\043.ReverseEngine\artifacts\crashlands\nametab.json", "w"), indent=0)
for k in ["gml_Script_db_god_mode", "gml_GlobalScript_db_god_mode", "gml_Script_db_revealmap", "gml_Script_gain_item", "gml_Script_heal", "gml_Script_damage_target", "gml_Script_remove_item_from_inventory", "gml_Script_db_unlock_all_recipes", "gml_Script_db_teleport", "gml_Script_get_developer_function_enabled", "gml_Script_clear_all_cooldowns"]:
    print(k, hex(tab[k]) if k in tab else None)
