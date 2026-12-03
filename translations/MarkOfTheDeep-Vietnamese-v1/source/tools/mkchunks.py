"""Split the en locres into translation chunks (unique texts, namespace order)."""
import sys, json, os
sys.path.insert(0, r"E:\002.Github\043.ReverseEngine\tools\motd")
import locres3
W = r"E:\002.Github\043.ReverseEngine\artifacts\motd\vi"
ver, data = locres3.read(W + r"\ex_loc\MarkOfTheDeep\Content\Localization\MarkOfTheDeep\en\MarkOfTheDeep.locres")
seen = {}
items = []
for _, ns, es in data:
    for _, k, _, t in es:
        if not t.strip() or t in seen:
            continue
        seen[t] = len(items)
        items.append({"id": len(items), "ns": ns, "key": k, "en": t})
json.dump(items, open(W + r"\tr\all_en.json", "w", encoding="utf-8"), ensure_ascii=False, indent=0)
LIM = 8500
chunks, cur, n = [], [], 0
for it in items:
    L = len(it["en"]) + 60
    if cur and (n + L > LIM or cur[-1]["ns"] != it["ns"] and n > LIM * 0.6):
        chunks.append(cur); cur, n = [], 0
    cur.append(it); n += L
if cur: chunks.append(cur)
os.makedirs(W + r"\tr\in", exist_ok=True); os.makedirs(W + r"\tr\out", exist_ok=True)
for i, c in enumerate(chunks):
    json.dump(c, open(W + r"\tr\in\c%02d.json" % i, "w", encoding="utf-8"), ensure_ascii=False, indent=0)
    print("c%02d" % i, len(c), sum(len(x["en"]) for x in c), c[0]["ns"], "..", c[-1]["ns"])
print(len(items), "unique texts in", len(chunks), "chunks")
