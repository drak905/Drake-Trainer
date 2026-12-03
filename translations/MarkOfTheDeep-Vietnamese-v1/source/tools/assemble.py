"""Build the Vietnamese locres (replacing en) from tr\\out\\*.json. Hashes untouched; only localized strings change."""
import sys, json, glob, os, re, unicodedata
sys.path.insert(0, r"E:\002.Github\043.ReverseEngine\tools\motd")
import locres3
sys.path.insert(0, r"E:\002.Github\043.ReverseEngine\tools\motd")
import check_chunk
W = r"E:\002.Github\043.ReverseEngine\artifacts\motd\vi"
items = json.load(open(W + r"\tr\all_en.json", encoding="utf-8"))
vi = {}
for f in sorted(glob.glob(W + r"\tr\out\c*.json")):
    src = json.load(open(W + r"\tr\in\%s" % os.path.basename(f), encoding="utf-8"))
    out = json.load(open(f, encoding="utf-8"))
    for it in src:
        vi[it["en"]] = unicodedata.normalize("NFC", out[str(it["id"])])
missing = [it for it in items if it["en"] not in vi]
print("items", len(items), "translated", len(vi), "missing", len(missing))
assert not missing
ver, data = locres3.read(W + r"\ex_loc\MarkOfTheDeep\Content\Localization\MarkOfTheDeep\en\MarkOfTheDeep.locres")
new, bad, same = [], 0, 0
for nh, ns, es in data:
    ne = []
    for kh, k, sh, t in es:
        v = vi.get(t, t)  # empty source stays empty
        for p in check_chunk.problems(t, v) if t.strip() else []:
            print("PARITY", ns, k, p); bad += 1
        same += (v == t)
        ne.append((kh, k, sh, v))
    new.append((nh, ns, ne))
dst = W + r"\pak\MarkOfTheDeep\Content\Localization\MarkOfTheDeep\en\MarkOfTheDeep.locres"
os.makedirs(os.path.dirname(dst), exist_ok=True)
print("write", locres3.write(dst, ver, new), "parity problems", bad, "entries identical to English", same)
# round trip
v2, d2 = locres3.read(dst)
assert [(a, b, [(x[0], x[1], x[2]) for x in c]) for a, b, c in d2] == [(a, b, [(x[0], x[1], x[2]) for x in c]) for a, b, c in data]
chars = set("".join(t for _, _, es in d2 for _, _, _, t in es))
open(W + r"\tr\used_chars.txt", "w", encoding="utf-8").write("".join(sorted(chars)))
print("distinct chars used", len(chars), "non-ascii:", "".join(sorted(c for c in chars if ord(c) > 127)))
