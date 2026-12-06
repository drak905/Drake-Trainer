"""Parity checker: translations vs English.
usage: check_vi.py [--final] [files...]   (default: data/tr_*.tsv; --final = every key must be present)
tr files: id<TAB>text   (id = line number in work/en.tsv). Prints errors, exit code 1 if any error."""
import sys, re, glob, collections, os
V = r'E:\002.Github\043.ReverseEngine\artifacts\spelunky\vi'
def load_en():
    en = {}
    for l in open(rf'{V}\work\en.tsv', encoding='utf-8'):
        i, k, t = l.rstrip('\n').split('\t', 2)
        en[int(i)] = (k, t)
    return en
def font_chars(fontdir):
    sets = []
    for n in ('fontmain', 'fonthud', 'fontkid'):
        s = set()
        for l in open(rf'{fontdir}\{n}.fnt', 'rb').read().decode('latin-1').split('\n'):
            m = re.match(r'char id=(\d+)', l)
            if m: s.add(int(m.group(1)))
        sets.append(s)
    return set.intersection(*sets)
def marks(t): return collections.Counter(re.findall(r'@.', t))
def check(en, tr, drawable, errors, warns):
    for i, (txt) in tr.items():
        if i not in en: errors.append(f'{i}: unknown id'); continue
        k, e = en[i]
        if '\t' in txt or '\n' in txt or '\r' in txt: errors.append(f'{i} {k}: tab/newline in text')
        if marks(txt) != marks(e): errors.append(f'{i} {k}: @ marks differ: {dict(marks(e))} vs {dict(marks(txt))}')
        for c in '*#$&{}[]<>':
            if e.count(c) != txt.count(c): errors.append(f'{i} {k}: count of {c!r} {e.count(c)} -> {txt.count(c)}')
        if collections.Counter(re.findall(r'\d+', e)) != collections.Counter(re.findall(r'\d+', txt)): errors.append(f'{i} {k}: numbers differ')
        if (len(e) - len(e.lstrip())) != (len(txt) - len(txt.lstrip())) or (len(e) - len(e.rstrip())) != (len(txt) - len(txt.rstrip())):
            errors.append(f'{i} {k}: leading/trailing spaces differ: {e!r} -> {txt!r}')
        if not txt.strip() and e.strip(): errors.append(f'{i} {k}: empty')
        if len(txt) >= 1000: errors.append(f'{i} {k}: too long {len(txt)}')
        bad = sorted({c for c in txt if ord(c) not in drawable})
        if bad: errors.append(f'{i} {k}: not drawable {bad}')
        if len(e) <= 40 and len(txt) > max(18, int(len(e) * 1.45)): warns.append(f'{i} {k}: long {len(e)} -> {len(txt)}: {txt}')
        elif len(e) > 40 and len(txt) > int(len(e) * 1.35): warns.append(f'{i} {k}: long {len(e)} -> {len(txt)}')
def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    final = '--final' in sys.argv
    fontdir = rf'{V}\build\font'
    for a in sys.argv[1:]:
        if a.startswith('--fonts='): fontdir = a[8:]
    files = [a for a in args] or sorted(glob.glob(rf'{V}\data\tr_*.tsv'))
    en = load_en()
    tr = {}; errors = []; warns = []
    for f in files:
        for ln, l in enumerate(open(f, encoding='utf-8'), 1):
            l = l.rstrip('\n')
            if not l: continue
            p = l.split('\t', 1)
            if len(p) != 2 or not p[0].isdigit(): errors.append(f'{os.path.basename(f)}:{ln}: bad line'); continue
            i = int(p[0])
            if i in tr: errors.append(f'{i}: duplicate')
            tr[i] = p[1]
    keep = {i for i, (k, t) in en.items() if k.startswith('IDS_SHOPKEEPER_NAME')}
    drawable = font_chars(fontdir)
    check(en, tr, drawable, errors, warns)
    missing = [i for i in en if i not in tr and i not in keep]
    if final and missing: errors.append(f'missing {len(missing)} ids, first {missing[:10]}')
    print(f'translated {len(tr)} of {len(en) - len(keep)} (kept English {len(keep)}), words in tr: {sum(len(t.split()) for t in tr.values())}')
    for w in warns: print('WARN', w)
    for e in errors: print('ERROR', e)
    print(f'{len(errors)} errors, {len(warns)} warnings')
    sys.exit(1 if errors else 0)
main()
