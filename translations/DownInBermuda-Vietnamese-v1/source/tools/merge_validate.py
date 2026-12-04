"""Merge vi_part*.tsv, validate against en_unique.tsv, write data/vi_by_id.tsv (id -> vi) and data/vi_by_en.tsv (english -> vi)."""
import glob, os, re, sys, unicodedata
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
D = os.path.join(HERE, "data")
en = {}
for ln in open(os.path.join(D, "en_unique.tsv"), encoding="utf-8").read().split("\n"):
    if not ln: continue
    i, ids, t = ln.split("\t", 2)
    en[int(i)] = (ids.split(","), t)
vi = {}
for p in sorted(glob.glob(os.path.join(D, "vi_part*.tsv"))):
    for ln in open(p, encoding="utf-8").read().split("\n"):
        if not ln.strip(): continue
        i, t = ln.split("\t", 1)
        i = int(i)
        if i in vi: print("DUP idx", i)
        vi[i] = t
miss = [i for i in en if i not in vi]
extra = [i for i in vi if i not in en]
print("english", len(en), "vi", len(vi), "missing", miss, "extra", extra)
bad = 0
esc = re.compile(r"\\[nrt\\]")
for i, (ids, e) in en.items():
    v = vi.get(i)
    if v is None: continue
    if sorted(esc.findall(e)) != sorted(esc.findall(v)):
        print("ESC MISMATCH", i, ids, repr(e[:50]), repr(v[:50])); bad += 1
    if unicodedata.normalize("NFC", v) != v:
        print("NOT NFC", i); bad += 1
    if "\t" in v or not v.strip():
        print("EMPTY/TAB", i); bad += 1
    # longest ratio
ratio = [(len(vi[i]) / max(1, len(en[i][1])), i) for i in vi if i in en and len(en[i][1]) > 20]
ratio.sort(reverse=True)
print("longest growth:", [(round(r, 2), i) for r, i in ratio[:8]])
print("bad", bad)
if miss or extra or bad:
    sys.exit(1)
with open(os.path.join(D, "vi_by_id.tsv"), "w", encoding="utf-8", newline="\n") as f1, open(os.path.join(D, "vi_by_en.tsv"), "w", encoding="utf-8", newline="\n") as f2:
    for i, (ids, e) in en.items():
        for k in ids:
            f1.write("%s\t%s\n" % (k, vi[i]))
        f2.write("%s\t%s\n" % (e, vi[i]))
print("written")
