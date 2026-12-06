"""Validate all 315 translated Duck Paradox strings and export vi.tsv."""
import json, os, re, unicodedata

EN_PATH = r"E:\002.Github\043.ReverseEngine\artifacts\duckparadox\vi\en_all.json"
VI_PATH = r"E:\002.Github\043.ReverseEngine\artifacts\duckparadox\vi\vi_all.json"
TSV_PATH = r"E:\002.Github\043.ReverseEngine\artifacts\duckparadox\vi\vi.tsv"

en_list = json.load(open(EN_PATH, encoding="utf-8"))
vi_map = json.load(open(VI_PATH, encoding="utf-8"))

ph_re = re.compile(r"\{[^}]+\}")
tag_re = re.compile(r"</?[a-zA-Z0-9=#\"'%-]+>")
problems = 0

rows = []
for it in en_list:
    k = it["key"]
    src = it["en"]
    if k not in vi_map:
        print(f"MISSING KEY: {k}")
        problems += 1
        continue
    dst = unicodedata.normalize("NFC", vi_map[k])
    if src.strip() and not dst.strip():
        print(f"EMPTY VI FOR NON-EMPTY EN: {k}")
        problems += 1
    if k == "globalChars" and dst != src:
        print(f"globalChars CHANGED: {dst!r} != {src!r}")
        problems += 1
    if k == "STG_LanguageOptions" and dst != "TIẾNG VIỆT":
        print(f"STG_LanguageOptions mismatch: {dst!r}")
        problems += 1
    s_ph = sorted(ph_re.findall(src))
    d_ph = sorted(ph_re.findall(dst))
    if s_ph != d_ph:
        print(f"PLACEHOLDER MISMATCH {k}: {s_ph} vs {d_ph}")
        problems += 1
    s_tg = tag_re.findall(src)
    d_tg = tag_re.findall(dst)
    if len(s_tg) != len(d_tg):
        print(f"TAG COUNT MISMATCH {k}: {s_tg} vs {d_tg}")
        problems += 1
    esc = dst.replace("\\", "\\\\").replace("\r", "").replace("\n", "\\n").replace("\t", " ")
    rows.append(f"{k}\t{esc}\n")

extra = set(vi_map.keys()) - {it["key"] for it in en_list}
if extra:
    print("EXTRA KEYS:", extra)
    problems += len(extra)

with open(TSV_PATH, "w", encoding="utf-8", newline="\n") as f:
    f.writelines(rows)

print(f"Checked {len(en_list)} keys: {problems} problems -> wrote {TSV_PATH}")
assert problems == 0, f"{problems} translation problems!"
