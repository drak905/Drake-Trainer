"""Parity check for SM2 translation chunks: python check_chunk.py c00 c01 ..."""
import sys, json, re, collections, unicodedata
from fontTools.ttLib import TTFont

W = r"E:\002.Github\043.ReverseEngine\artifacts\sm2\vi\tr"
FONT_PATH = r"E:\002.Github\043.ReverseEngine\artifacts\berserkboy\vi\fonts\bevietnampro\BeVietnamPro-Bold.ttf"
TOK = re.compile(r"<[^>]*>|\{[^}]*\}|\[[^\]]*\]|%\w|\r|\n")
CJK = re.compile(r"[\u3040-\u30ff\u3400-\u9fff\uac00-\ud7af\u0400-\u04ff]")

CMAP = set(TTFont(FONT_PATH).getBestCmap().keys())


def problems(en, vi):
    p = []
    if not isinstance(vi, str):
        return [f"non-string {type(vi)}"]
    vi_n = unicodedata.normalize("NFC", vi)
    if collections.Counter(TOK.findall(en)) != collections.Counter(TOK.findall(vi_n)):
        p.append(f"markup/placeholder/newline mismatch: en={TOK.findall(en)!r} vi={TOK.findall(vi_n)!r}")
    if not vi_n.strip():
        p.append("empty")
    if CJK.search(vi_n):
        p.append("non-Latin script")
    if en[:1].isspace() != vi_n[:1].isspace() or en[-1:].isspace() != vi_n[-1:].isspace():
        p.append("edge whitespace differs")
    if len(en) <= 22 and len(vi_n) > max(3 * len(en), len(en) + 22):
        p.append(f"short UI text grew too much ({len(en)} -> {len(vi_n)})")
    if "\ufffd" in vi_n or ("?" in vi_n and "?" not in en and re.search(r"\?\?", vi_n)):
        p.append("suspicious chars")
    missing_glyphs = [c for c in vi_n if ord(c) >= 32 and ord(c) not in CMAP]
    if missing_glyphs:
        p.append(f"glyphs missing in BeVietnamPro-Bold: {missing_glyphs!r}")
    return p


def check(name):
    src = json.load(open(f"{W}\\in\\{name}.json", encoding="utf-8"))
    out = json.load(open(f"{W}\\out\\{name}.json", encoding="utf-8"))
    bad = 0
    for it in src:
        v = out.get(str(it["id"]))
        if v is None:
            print("MISSING id", it["id"])
            bad += 1
            continue
        for m in problems(it["en"], v):
            print(f"id {it['id']} [{it['ns']}/{it['key']}]: {m}")
            bad += 1
    extra = set(out) - {str(i["id"]) for i in src}
    if extra:
        print("EXTRA ids", sorted(extra))
        bad += 1
    print(f"{name}: {len(src)} items, {bad} problems")
    return bad


if __name__ == "__main__":
    import glob, os
    targets = sys.argv[1:]
    if not targets:
        targets = [os.path.splitext(os.path.basename(f))[0] for f in sorted(glob.glob(f"{W}\\in\\c*.json"))]
    sys.exit(1 if sum(check(n) for n in targets) else 0)
