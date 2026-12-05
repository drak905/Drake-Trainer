"""Split English.txt into translation chunks (TSV: key <TAB> text, \\n and \\\\ escaped).
Order follows plan-review section 9 step 5; Dialogue last. Languages.* and empty values are not translated."""
import json, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "..", "_scratch", "text", "English.txt")
OUT = os.path.join(HERE, "chunks")
ORDER = ["Menu", "Settings", "GameplayUI", "Tutorial", "Hints", "Tips", "Perks", "Skills", "Levels", "Level", "Hideout",
         "Clothes", "Skins", "BodyItems", "Achievement", "CharacterName", "Music", "Enemy", "DialogueNPC",
         "InterrogationLevel", "Dialogue"]
TARGET = 1800  # words per chunk


def esc(s):
    return s.replace("\\", "\\\\").replace("\n", "\\n")


def unesc(s):
    out, i = [], 0
    while i < len(s):
        c = s[i]
        if c == "\\" and i + 1 < len(s):
            n = s[i + 1]
            if n == "n": out.append("\n"); i += 2; continue
            if n == "\\": out.append("\\"); i += 2; continue
        out.append(c); i += 1
    return "".join(out)


def load_en():
    return json.load(open(SRC, encoding="utf-8-sig"))


def main():
    d = load_en()
    os.makedirs(OUT, exist_ok=True)
    groups = {p: [] for p in ORDER}
    for k, v in d.items():
        p = k.split(".")[0]
        if p == "Languages" or v == "":
            continue
        groups[p].append(k)
    chunks, cur, cw = [], [], 0
    for p in ORDER:
        for k in groups[p]:
            w = len(d[k].split())
            if cur and cw + w > TARGET and cur[-1].split(".")[0] != p:
                chunks.append(cur); cur, cw = [], 0
            elif cur and cw + w > TARGET * 1.25:
                chunks.append(cur); cur, cw = [], 0
            cur.append(k); cw += w
    if cur: chunks.append(cur)
    idx = []
    for i, ks in enumerate(chunks, 1):
        name = "in_%02d.tsv" % i
        with open(os.path.join(OUT, name), "w", encoding="utf-8", newline="\n") as f:
            for k in ks:
                f.write(k + "\t" + esc(d[k]) + "\n")
        words = sum(len(d[k].split()) for k in ks)
        idx.append("%s keys=%d words=%d first=%s last=%s" % (name, len(ks), words, ks[0], ks[-1]))
    open(os.path.join(OUT, "INDEX.txt"), "w", encoding="utf-8").write("\n".join(idx) + "\n")
    print("\n".join(idx))
    print("total keys", sum(len(c) for c in chunks))


if __name__ == "__main__":
    main()
