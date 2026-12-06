#!/usr/bin/env python3
"""Merge candidates.tsv (id -> English) with data/tr_*.tsv (id -> Vietnamese) into data/strings_vi.tsv
and run the parity / charset checks.  Lines in tr_*.tsv whose first column is not an id are literal
"English<TAB>Vietnamese" pairs ("=pattern" lines are wildcard rules).  Exit 1 on any error."""
import glob, os, re, sys, unicodedata
sys.stdout.reconfigure(encoding='utf8')
HERE = os.path.dirname(os.path.abspath(__file__))
VI = os.path.join(HERE, '..')
sys.path.insert(0, HERE)
CODE = re.compile(r'~.|\^.|&.|\}.|\|')
VI_CHARS = None


def esc(s):
    return s.replace('\\', '\\\\').replace('\t', '\\t').replace('\n', '\\n').replace('\r', '\\r')


def unesc(s):
    out, i = [], 0
    while i < len(s):
        c = s[i]
        if c == '\\' and i + 1 < len(s):
            d = s[i + 1]
            out.append({'t': '\t', 'n': '\n', 'r': '\r'}.get(d, d))
            i += 2
        else:
            out.append(c)
            i += 1
    return ''.join(out)


def load_vi_chars():
    src = open(os.path.join(VI, 'src', 'com', 'orangepixel', 'utils', 'ViText.java'), encoding='utf8').read()
    m = re.search(r'VI_CHARS =(.*?);', src, re.S)
    parts = re.findall(r'"([^"]*)"', m.group(1))
    s = ''.join(parts)
    s = re.sub(r'\\u([0-9A-Fa-f]{4})', lambda mm: chr(int(mm.group(1), 16)), s)
    return s


def main():
    global VI_CHARS
    VI_CHARS = load_vi_chars()
    import build_font as bf
    assert VI_CHARS == bf.CHARS, 'ViText.VI_CHARS does not match the font sheet order'
    cand = {}
    for line in open(os.path.join(VI, 'work', 'candidates.tsv'), encoding='utf-8-sig'):
        line = line.rstrip('\n')
        if not line:
            continue
        i, cls, en = line.split('\t', 2)
        cand[i] = unesc(en)
    pairs, errors, warns = {}, [], []
    for f in sorted(glob.glob(os.path.join(VI, 'data', 'tr_*.tsv'))):
        for n, line in enumerate(open(f, encoding='utf-8-sig'), 1):
            line = line.rstrip('\n').rstrip('\r')
            if not line or line.startswith('#'):
                continue
            a, b = line.split('\t', 1)
            if re.fullmatch(r's\d{4}', a):
                if a not in cand:
                    errors.append('%s:%d unknown id %s' % (os.path.basename(f), n, a)); continue
                en = cand[a]
            else:
                en = a
            vi = unicodedata.normalize('NFC', b)
            if en in pairs and pairs[en] != vi:
                warns.append('%s:%d duplicate key %r (kept first)' % (os.path.basename(f), n, en[:40])); continue
            pairs[en] = vi
    allowed_extra = set(" !\"#$%&'()*+,-./:;<=>?@[]^_`{|}~\u00a0\t\n")
    for en, vi in pairs.items():
        if en.startswith('='):
            continue
        ce, cv = sorted(CODE.findall(en)), sorted(CODE.findall(vi))
        if ce != cv:
            errors.append('code mismatch %r -> %r  (%s vs %s)' % (en[:50], vi[:50], ce, cv))
        for ch in vi.upper():
            if ch.isalnum() and ch.isascii():
                continue
            if ch in VI_CHARS or ch in allowed_extra:
                continue
            errors.append('unsupported char %r (U+%04X) in %r' % (ch, ord(ch), vi[:50]))
            break
        if len(vi) > 2.2 * max(8, len(en)):
            warns.append('very long: %r -> %d vs %d' % (en[:30], len(vi), len(en)))
    out = os.path.join(VI, 'data', 'strings_vi.tsv')
    with open(out, 'w', encoding='utf8', newline='\n') as fo:
        fo.write('# Space Grunts Vietnamese pack: English<TAB>Vietnamese (UTF-8, NFC). \\t \\n \\\\ escaped. "=pattern" = wildcard rule.\n')
        for en, vi in pairs.items():
            fo.write('%s\t%s\n' % (esc(en), esc(vi)))
    words = sum(len(en.split()) for en in pairs if not en.startswith('='))
    print('pairs', len(pairs), 'english words covered', words, 'errors', len(errors), 'warnings', len(warns))
    for w in warns[:40]:
        print('WARN', w)
    for e in errors[:80]:
        print('ERROR', e)
    sys.exit(1 if errors else 0)


if __name__ == '__main__':
    main()
