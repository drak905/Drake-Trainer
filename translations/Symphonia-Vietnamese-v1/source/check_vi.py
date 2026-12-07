"""Validate all 52 translated Symphonia LocalizationData strings and export vi.tsv."""
import json
import os
import unicodedata

HERE = os.path.dirname(os.path.abspath(__file__))
EN_PATH = os.path.join(HERE, "en_all.json")
VI_PATH = os.path.join(HERE, "vi_all.json")
TSV_PATH = os.path.join(HERE, "vi.tsv")

with open(EN_PATH, encoding="utf-8") as f:
    en_data = json.load(f)
entries = en_data["entries"]

with open(VI_PATH, encoding="utf-8") as f:
    vi_map = json.load(f)

problems = 0
rows = []

for tid, src in entries.items():
    en = src["English"]
    if tid not in vi_map:
        print(f"MISSING KEY: {tid}")
        problems += 1
        continue
    dst = unicodedata.normalize("NFC", vi_map[tid])
    if en.strip() and not dst.strip():
        print(f"EMPTY VI FOR NON-EMPTY EN: {tid} ({en!r})")
        problems += 1
    if "\t" in dst or "\r" in dst or "\n" in dst:
        print(f"UNESCAPED CONTROL CHAR IN {tid}: {dst!r}")
        problems += 1
    # Consistency glossary checks
    if tid == "589128" and "Mảnh Nhạc" not in dst:
        print(f"GLOSSARY MISMATCH 589128: {dst!r}")
        problems += 1
    if tid in ("76754", "65902") and dst != "Cài đặt":
        print(f"GLOSSARY MISMATCH Settings {tid}: {dst!r}")
        problems += 1
    if tid in ("67098", "76782") and dst != "Điều khiển":
        print(f"GLOSSARY MISMATCH Controls {tid}: {dst!r}")
        problems += 1
    if tid in ("69212", "71652") and dst != "Ghi công":
        print(f"GLOSSARY MISMATCH Credits {tid}: {dst!r}")
        problems += 1
    rows.append(f"{tid}\t{dst}\n")

extra = set(vi_map.keys()) - set(entries.keys())
if extra:
    print("EXTRA KEYS:", sorted(extra))
    problems += len(extra)

with open(TSV_PATH, "w", encoding="utf-8", newline="\n") as f:
    f.writelines(rows)

print(f"Checked {len(entries)} keys: {problems} problems -> wrote {TSV_PATH}")
assert problems == 0, f"{problems} translation problems!"
