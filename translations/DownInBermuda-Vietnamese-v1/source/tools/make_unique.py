"""Build data/en_unique.tsv (idx, ids, escaped English) from the offline text dump. Escapes: \\ , \n (LF), \t (TAB), \r (CR)."""
import json, os
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
d = json.load(open(r"E:\002.Github\043.ReverseEngine\artifacts\bermuda\_textdb_en.json", encoding="utf-8"))
def esc(s):
    return s.replace("\\", "\\\\").replace("\n", "\\n").replace("\t", "\\t").replace("\r", "\\r")
u = {}
for k, v in d.items():
    u.setdefault(v, []).append(k)
with open(os.path.join(HERE, "data", "en_unique.tsv"), "w", encoding="utf-8", newline="\n") as f:
    for i, (v, ks) in enumerate(u.items()):
        f.write("%d\t%s\t%s\n" % (i, ",".join(ks), esc(v)))
print(len(d), len(u))
