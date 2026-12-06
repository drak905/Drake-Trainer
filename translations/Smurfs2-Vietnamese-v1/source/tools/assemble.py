"""Assemble SM2 Vietnamese Game.locres (en slot) + staged BeVietnamPro font into override pak."""
import sys, json, glob, os, shutil, subprocess, unicodedata

sys.path.insert(0, r"E:\002.Github\043.ReverseEngine\tools\motd")
import locres3
sys.path.insert(0, r"E:\002.Github\043.ReverseEngine\tools\sm2\vi")
import check_chunk

W = r"E:\002.Github\043.ReverseEngine\artifacts\sm2\vi"
SRC_LOC = r"C:\Users\thinh\.gemini\antigravity-cli\brain\5e15eb36-b5b1-4fb3-af99-00fa3e149f85\scratch\ex_loc\SM2\Content\Localization\Game\en\Game.locres"
FONT_SRC = r"E:\002.Github\043.ReverseEngine\artifacts\berserkboy\vi\fonts\bevietnampro\BeVietnamPro-Bold.ttf"
REPAK = r"E:\002.Github\043.ReverseEngine\tools\afterimage\dl\repak\repak.exe"

items = json.load(open(os.path.join(W, "tr", "all_en.json"), encoding="utf-8"))
vi = {}
for f in sorted(glob.glob(os.path.join(W, "tr", "out", "c*.json"))):
    src = json.load(open(os.path.join(W, "tr", "in", os.path.basename(f)), encoding="utf-8"))
    out = json.load(open(f, encoding="utf-8"))
    for it in src:
        vi[it["en"]] = unicodedata.normalize("NFC", out[str(it["id"])])

missing = [it for it in items if it["en"] not in vi]
print("Total unique:", len(items), "Translated:", len(vi), "Missing:", len(missing))
assert not missing, f"Missing {len(missing)} translations"

ver, data = locres3.read(SRC_LOC)
new_data, bad, same = [], 0, 0
for nh, ns, es in data:
    ne = []
    for kh, k, sh, t in es:
        if ns == "Langs" and k == "EN":
            v = "Tiếng Việt"
        else:
            v = vi.get(t, t)
        if t.strip():
            probs = check_chunk.problems(t, v)
            for p in probs:
                print("PARITY ERROR:", ns, k, p)
                bad += 1
        same += (v == t)
        ne.append((kh, k, sh, v))
    new_data.append((nh, ns, ne))
assert bad == 0, f"{bad} parity errors found!"

pak_root = os.path.join(W, "pak")
if os.path.exists(pak_root):
    shutil.rmtree(pak_root)

loc_dst = os.path.join(pak_root, r"SM2\Content\Localization\Game\en\Game.locres")
os.makedirs(os.path.dirname(loc_dst), exist_ok=True)
tot, uniq_cnt = locres3.write(loc_dst, ver, new_data)
print("Wrote Game.locres:", tot, "entries,", uniq_cnt, "unique strings, identical-to-EN:", same)

# Round-trip check
v2, d2 = locres3.read(loc_dst)
assert [(a, b, [(x[0], x[1], x[2]) for x in c]) for a, b, c in d2] == [(a, b, [(x[0], x[1], x[2]) for x in c]) for a, b, c in data]
print("Locres hash preservation round-trip OK!")

# Copy raw TTF as both UI fonts used by SM2 (UE 4.27 .ufont = raw TTF, offset 0)
for rel in (
    r"SM2\Content\SM2\Art\UI\Fonts\SMURFS-CHEWY.ufont",
    r"SM2\Content\SM2\Placeholders\UI\Font\FredokaOne-Regular.ufont",
):
    dst = os.path.join(pak_root, rel)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copy2(FONT_SRC, dst)

pak_out = os.path.join(W, "pakchunk99-WindowsNoEditor_P.pak")
if os.path.exists(pak_out):
    os.remove(pak_out)

subprocess.check_call([REPAK, "pack", "--version", "V11", "--compression", "Zlib", "-m", "../../../", pak_root, pak_out])
print("Built override pak:", pak_out, os.path.getsize(pak_out), "bytes")
