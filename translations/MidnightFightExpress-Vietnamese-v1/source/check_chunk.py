"""Check a translated chunk against its English chunk.
Usage: python check_chunk.py NN [NN ...]     (reads chunks/in_NN.tsv and chunks/out_NN.tsv)
       python check_chunk.py --all           (every out_*.tsv present)
Errors (must be 0): missing key, extra key, markup/placeholder mismatch, newline count mismatch, empty text,
bad escape, tab inside text, not NFC.  Warnings: text identical to English (length > 25)."""
import collections, glob, os, re, sys, unicodedata
HERE = os.path.dirname(os.path.abspath(__file__))
CH = os.path.join(HERE, "chunks")
TOK = re.compile(r"<[^>]*>|\{[^}]*\}|\[[A-Za-z ]+\]")


def read_tsv(path):
    rows, bad = collections.OrderedDict(), []
    with open(path, encoding="utf-8-sig", newline="") as f:
        for n, line in enumerate(f.read().split("\n"), 1):
            line = line.rstrip("\r")
            if not line:
                continue
            if "\t" not in line:
                bad.append("line %d: no tab" % n); continue
            k, v = line.split("\t", 1)
            if "\t" in v:
                bad.append("line %d (%s): extra tab in text" % (n, k))
            if k in rows:
                bad.append("line %d: duplicate key %s" % (n, k))
            rows[k] = v
    return rows, bad


def toks(s):
    return collections.Counter(TOK.findall(s))


def check(nn):
    errs, warns = [], []
    en, _ = read_tsv(os.path.join(CH, "in_%s.tsv" % nn))
    p = os.path.join(CH, "out_%s.tsv" % nn)
    if not os.path.exists(p):
        return ["out_%s.tsv does not exist" % nn], []
    vi, bad = read_tsv(p)
    errs += bad
    for k in en:
        if k not in vi: errs.append("missing key %s" % k)
    for k in vi:
        if k not in en: errs.append("extra key %s" % k)
    for k, v in vi.items():
        if k not in en: continue
        e = en[k]
        if v.strip() == "": errs.append("empty text %s" % k); continue
        if toks(e) != toks(v):
            errs.append("markup mismatch %s: EN %s / VI %s" % (k, sorted(toks(e).elements()), sorted(toks(v).elements())))
        if e.count("\\n") != v.count("\\n"):
            errs.append("newline count %s: EN %d VI %d" % (k, e.count("\\n"), v.count("\\n")))
        if "\\" in re.sub(r"\\[n\\]", "", v): errs.append("bad escape in %s" % k)
        if unicodedata.normalize("NFC", v) != v: errs.append("not NFC %s" % k)
        if v == e and len(e) > 25: warns.append("same as English %s" % k)
        if (e != e.strip()) != (v != v.strip()): warns.append("edge whitespace differs %s" % k)
    return errs, warns


def main():
    a = sys.argv[1:]
    if a == ["--all"]:
        a = sorted(re.findall(r"out_(\d+)\.tsv", " ".join(os.listdir(CH))))
    tot = 0
    for nn in a:
        nn = "%02d" % int(nn)
        e, w = check(nn)
        print("chunk %s: %d errors, %d warnings" % (nn, len(e), len(w)))
        for x in e[:60]: print("  ERROR", x)
        for x in w[:20]: print("  warn ", x)
        tot += len(e)
    print("TOTAL ERRORS", tot)
    return 1 if tot else 0


if __name__ == "__main__":
    sys.exit(main())
