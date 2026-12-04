"""Parse the TextDatabase MonoBehaviour in resources.assets: category -> entries(id, note, langTable[(lang,text)], disabled).
Writes data/textdb_full.json (all languages) and prints stats. Read-only on the game."""
import json, os, struct, sys
import UnityPy
G = sys.argv[1] if len(sys.argv) > 1 else r"E:\EpicGames\DownInBermuda\DowninBermuda_Data"
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
env = UnityPy.load(os.path.join(G, "resources.assets"))
target = None
for o in env.objects:
    if o.type.name == "MonoBehaviour":
        try:
            d = o.read(check_read=False)
            sc = d.m_Script.read()
            if sc.m_ClassName == "TextDatabase":
                target = o; break
        except Exception as e:
            pass
print("found", target.path_id if target else None, target.byte_size if target else 0)
raw = bytes(target.get_raw_data())

class R:
    def __init__(s, b, p=0): s.b = b; s.p = p
    def i32(s): v = struct.unpack_from("<i", s.b, s.p)[0]; s.p += 4; return v
    def u8(s): v = s.b[s.p]; s.p += 1; return v
    def align(s): s.p = (s.p + 3) & ~3
    def string(s):
        n = s.i32()
        if not (0 <= n < 100000): raise ValueError("bad string len %d at %d" % (n, s.p))
        v = s.b[s.p:s.p + n].decode("utf-8"); s.p += n; s.align(); return v

r = R(raw)
r.p += 12            # m_GameObject
r.u8(); r.align()    # m_Enabled
r.p += 12            # m_Script
name = r.string()
print("name", repr(name), "pos", r.p)
ncat = r.i32()
print("categories", ncat)
cats = []
for _ in range(ncat):
    cat = r.i32()
    ne = r.i32()
    entries = []
    for _ in range(ne):
        id_ = r.string(); note = r.string()
        nl = r.i32(); lt = []
        for _ in range(nl):
            lang = r.i32(); text = r.string(); lt.append((lang, text))
        dis = r.u8(); r.align()
        entries.append({"id": id_, "note": note, "langs": lt, "disabled": dis})
    cats.append({"category": cat, "entries": entries})
print("end pos", r.p, "of", len(raw))
tot = sum(len(c["entries"]) for c in cats)
print("entries", tot, [(c["category"], len(c["entries"])) for c in cats])
langs = {}
for c in cats:
    for e in c["entries"]:
        for l, _ in e["langs"]: langs[l] = langs.get(l, 0) + 1
print("lang counts", langs)
json.dump(cats, open(os.path.join(HERE, "data", "textdb_full.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=0)
