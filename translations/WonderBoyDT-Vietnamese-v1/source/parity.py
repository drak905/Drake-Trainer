"""Parity checker for the Vietnamese overlay.
Usage:
  python parity.py chunk  <en.json> <vi.json>     check one translated chunk
  python parity.py csv    <overlay.csv>           check the final overlay against main.csv + vanilla lang_04_sv.csv key list
Checks per key: same key set, same markup tags [..], same %(..)/%d placeholders, same <..> tokens,
same number of newlines, same leading/trailing whitespace, non-empty, every character exists in DragonVietSans-Regular.ttf.
Exit code 1 on any problem."""
import csv, json, re, sys, collections

ROOT = r'E:\002.Github\043.ReverseEngine'
FONT = ROOT + r'\artifacts\wbdt\vi\fonts\DragonVietSans-Regular.ttf'
MAIN = ROOT + r'\artifacts\wbdt\run-B\bin_pc\strings\main.csv'
SV = ROOT + r'\game-backup\wbdt\lang_04_sv.csv.VANILLA'
TOK = re.compile(r'\[/?[A-Za-z0-9]+(?:=[^\]]*)?\]|%\([A-Za-z_0-9]*\)|%[sd]|<[^>\n]*@[^>\n]*>')


def load_csv(p):
    return list(csv.reader(open(p, encoding='utf-8', newline='')))


def toks(s):
    return collections.Counter(TOK.findall(s))


def check(en, vi, label=''):
    errs = []
    cmap = None
    try:
        from fontTools.ttLib import TTFont
        cmap = TTFont(FONT).getBestCmap()
    except Exception as e:  # font missing: skip glyph check
        errs.append('font check skipped: %s' % e)
    for k in en:
        if k not in vi:
            errs.append('%s MISSING key %s' % (label, k)); continue
        e, v = en[k], vi[k]
        if not v.strip():
            errs.append('%s EMPTY %s' % (label, k)); continue
        if toks(e) != toks(v):
            errs.append('%s TAGS %s: en=%s vi=%s' % (label, k, sorted(toks(e).elements()), sorted(toks(v).elements())))
        if e.count('\n') != v.count('\n'):
            errs.append('%s NEWLINES %s: en=%d vi=%d' % (label, k, e.count('\n'), v.count('\n')))
        if '\r' in v or '\\n' in v:
            errs.append('%s BADCHAR %s: CR or literal backslash-n' % (label, k))
        if (e[:1].isspace()) != (v[:1].isspace()) or (e[-1:].isspace()) != (v[-1:].isspace()):
            errs.append('%s EDGE-SPACE %s' % (label, k))
        if cmap:
            bad = sorted({c for c in v if c not in '\n' and ord(c) not in cmap})
            if bad:
                errs.append('%s GLYPH %s: not in font %s' % (label, k, bad))
    for k in vi:
        if k not in en:
            errs.append('%s EXTRA key %s' % (label, k))
    return errs


def main():
    mode = sys.argv[1]
    if mode == 'chunk':
        en = json.load(open(sys.argv[2], encoding='utf-8'))
        vi = json.load(open(sys.argv[3], encoding='utf-8'))
        errs = check(en, vi)
        n = len(en)
    else:
        main_en = {}
        for r in load_csv(MAIN):
            main_en.setdefault(r[2], r[4])
        want = [r[2] for r in load_csv(SV)]
        want_text = [k for k in want if not k.startswith('language_')]
        rows = load_csv(sys.argv[2])
        vi = {}
        errs = []
        for r in rows:
            if len(r) != 5 or r[0] or r[1] or r[3]:
                errs.append('ROWSHAPE %s' % r[:3])
            if r[2] in vi:
                errs.append('DUP %s' % r[2])
            vi[r[2]] = r[4]
        en = {k: main_en[k] for k in want_text}
        errs += check(en, {k: v for k, v in vi.items() if not k.startswith('language_')})
        for k in ('language_name', 'language_name_lowercase', 'language_name_english', 'language_code',
                  'language_font_main_regular', 'language_font_main_medium'):
            if k not in vi:
                errs.append('MISSING %s' % k)
        n = len(en)
        order = [r[2] for r in rows]
        print('overlay rows', len(rows), 'text keys expected', n)
    for e in errs:
        print(e)
    print('PARITY', 'FAIL' if errs else 'OK', '(%d keys checked, %d problems)' % (n, len(errs)))
    sys.exit(1 if errs else 0)


main()
