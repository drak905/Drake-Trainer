"""Join textdb_full.json (400 entries) with the English->Vietnamese table. Writes data/en_all.tsv (cat,id,english) and
data/strings_vi.tsv (cat<TAB>id<TAB>vi, escaped), and lists English strings that still have no translation."""
import json, os, sys
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
D = os.path.join(HERE, "data")
def esc(s): return s.replace("\\", "\\\\").replace("\n", "\\n").replace("\t", "\\t").replace("\r", "\\r")
def unesc(s):
    o = []; i = 0
    while i < len(s):
        c = s[i]
        if c == "\\" and i + 1 < len(s):
            d = s[i + 1]; m = {"n": "\n", "t": "\t", "r": "\r", "\\": "\\"}.get(d)
            if m is not None: o.append(m); i += 2; continue
        o.append(c); i += 1
    return "".join(o)
cats = json.load(open(os.path.join(D, "textdb_full.json"), encoding="utf-8"))
by_en = {}
for ln in open(os.path.join(D, "vi_by_en.tsv"), encoding="utf-8").read().split("\n"):
    if ln:
        e, v = ln.split("\t", 1); by_en[unesc(e)] = unesc(v)
# extra hand translations for strings missing from the first pass
extra = os.path.join(D, "vi_extra.tsv")
if os.path.exists(extra):
    for ln in open(extra, encoding="utf-8").read().split("\n"):
        if ln.strip():
            e, v = ln.split("\t", 1); by_en[unesc(e)] = unesc(v)
miss = {}
rows = []
for c in cats:
    for e in c["entries"]:
        en = dict(e["langs"]).get(10, "")
        vi = by_en.get(en)
        if vi is None:
            miss.setdefault(en, []).append((c["category"], e["id"]))
        rows.append((c["category"], e["id"], en, vi))
with open(os.path.join(D, "en_all.tsv"), "w", encoding="utf-8", newline="\n") as f:
    for cat, id_, en, vi in rows: f.write("%d\t%s\t%s\n" % (cat, id_, esc(en)))
print("entries", len(rows), "missing english strings", len(miss))
for en, ids in miss.items(): print(repr(en), ids[:3])
if not miss:
    with open(os.path.join(D, "strings_vi.tsv"), "w", encoding="utf-8", newline="\n") as f:
        for cat, id_, en, vi in rows: f.write("%d\t%s\t%s\n" % (cat, id_, esc(vi)))
    print("strings_vi.tsv written", len(rows))
