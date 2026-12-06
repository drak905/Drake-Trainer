"""Split SM2 Game.locres (en) unique non-empty strings into balanced translation chunks."""
import sys, json, os
sys.path.insert(0, r"E:\002.Github\043.ReverseEngine\tools\motd")
import locres3

SRC = r"C:\Users\thinh\.gemini\antigravity-cli\brain\5e15eb36-b5b1-4fb3-af99-00fa3e149f85\scratch\ex_loc\SM2\Content\Localization\Game\en\Game.locres"
OUT_BASE = r"E:\002.Github\043.ReverseEngine\artifacts\sm2\vi\tr"
os.makedirs(os.path.join(OUT_BASE, "in"), exist_ok=True)
os.makedirs(os.path.join(OUT_BASE, "out"), exist_ok=True)

ver, data = locres3.read(SRC)
seen = {}
items = []
for _, ns, es in data:
    for _, k, _, t in es:
        if not t.strip() or t in seen:
            continue
        seen[t] = len(items)
        items.append({"id": len(items), "ns": ns, "key": k, "en": t})

json.dump(items, open(os.path.join(OUT_BASE, "all_en.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=0)

LIM = 18000
chunks, cur, n = [], [], 0
for it in items:
    L = len(it["en"]) + 55
    if cur and (n + L > LIM or (cur[-1]["ns"] != it["ns"] and n > LIM * 0.65)):
        chunks.append(cur)
        cur, n = [], 0
    cur.append(it)
    n += L
if cur:
    chunks.append(cur)

for i, c in enumerate(chunks):
    json.dump(c, open(os.path.join(OUT_BASE, "in", f"c{i:02d}.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=2)
    print(f"c{i:02d}: count={len(c):3d} chars={sum(len(x['en']) for x in c):6d} ({c[0]['ns']} .. {c[-1]['ns']})")

print(f"Total unique non-empty strings: {len(items)} across {len(chunks)} chunks")
