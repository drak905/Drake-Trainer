r"""Parity check: python check_chunk.py cNN  (reads tr\in\cNN.json and tr\out\cNN.json)"""
import sys, json, re, collections
W = r"E:\002.Github\043.ReverseEngine\artifacts\motd\vi\tr"
TOK = re.compile(r"<[^>]*>|\{[^}]*\}|\[[^\]]*\]|%\w|\r|\n")
CJK = re.compile(r"[\u3040-\u30ff\u3400-\u9fff\uac00-\ud7af\u0400-\u04ff]")
def problems(en, vi):
    p = []
    if collections.Counter(TOK.findall(en)) != collections.Counter(TOK.findall(vi)):
        p.append("markup/placeholder/newline mismatch: en=%r vi=%r" % (TOK.findall(en), TOK.findall(vi)))
    if not vi.strip(): p.append("empty")
    if CJK.search(vi): p.append("non-Latin script")
    if en[:1].isspace() != vi[:1].isspace() or en[-1:].isspace() != vi[-1:].isspace(): p.append("edge whitespace differs")
    if len(en) <= 25 and len(vi) > max(2 * len(en), len(en) + 14): p.append("short UI text grew too much (%d -> %d)" % (len(en), len(vi)))
    if "\ufffd" in vi or "?" in vi and "?" not in en and re.search(r"\?\?", vi): p.append("suspicious chars")
    return p
def check(name):
    src = json.load(open(W + r"\in\%s.json" % name, encoding="utf-8"))
    out = json.load(open(W + r"\out\%s.json" % name, encoding="utf-8"))
    bad = 0
    for it in src:
        v = out.get(str(it["id"]))
        if v is None:
            print("MISSING id", it["id"]); bad += 1; continue
        for m in problems(it["en"], v):
            print("id %d [%s/%s]: %s" % (it["id"], it["ns"], it["key"], m)); bad += 1
    extra = set(out) - {str(i["id"]) for i in src}
    if extra: print("EXTRA ids", sorted(extra)); bad += 1
    print("%s: %d items, %d problems" % (name, len(src), bad))
    return bad
if __name__ == "__main__":
    sys.exit(1 if sum(check(n) for n in sys.argv[1:]) else 0)

