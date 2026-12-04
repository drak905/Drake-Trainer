"""Validate translated chunks: python vi_validate.py NN [NN...]   (or 'all')"""
import json
import os
import re
import sys
import unicodedata

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'data', 'chunks')
TOK = re.compile(r'\{[^}]*\}|%[-0-9.]*[a-zA-Z]|\\[a-zA-Z]|\[[^\]]*\]|<[^>]*>')
MAXLINE = 70


def tokens(s):
    return sorted(TOK.findall(s))


def vis(s):
    return len(re.sub(r'\{[^}]*\}', '', s))


def check(en, vi):
    errs = []
    if tokens(en) != tokens(vi):
        errs.append('tokens differ: %s vs %s' % (tokens(en), tokens(vi)))
    a, b = en.count('\\p'), vi.count('\\p')
    if a != b:
        errs.append('\\p count %d -> %d' % (a, b))
    if abs(en.count('\\n') - vi.count('\\n')) > 3 and '\\n' in en:
        errs.append('\\n count %d -> %d' % (en.count('\\n'), vi.count('\\n')))
    if '\t' in vi or '\r' in vi or '\n' in vi:
        errs.append('real tab/newline inside string')
    if en.endswith('\\p') != vi.endswith('\\p'):
        errs.append('trailing \\p mismatch')
    if en[:1] == ' ' and vi[:1] != ' ':
        errs.append('leading space lost')
    if unicodedata.normalize('NFC', vi) != vi:
        errs.append('not NFC')
    if '\u0301' in vi or '\u0300' in vi or '\u0323' in vi:
        errs.append('combining marks present')
    # lines per page / line width (only when the English itself is wrapped)
    if '\\n' in en or '\\p' in en:
        epages = [len(p.split('\\n')) for p in en.split('\\p')]
        for pg in vi.split('\\p'):
            ls = pg.split('\\n')
            if len(ls) > max(epages) + 1:
                errs.append('page has %d lines (English max %d)' % (len(ls), max(epages)))
            for l in ls:
                if vis(l) > MAXLINE:
                    errs.append('line too long (%d): %s' % (vis(l), l[:40]))
                    break
    return errs


def run(n):
    fi = os.path.join(OUT, 'chunk_%s.in.json' % n)
    fo = os.path.join(OUT, 'chunk_%s.out.json' % n)
    src = json.load(open(fi, encoding='utf-8'))
    if not os.path.exists(fo):
        print(n, 'MISSING OUT')
        return 1
    out = {d['id']: d['vi'] for d in json.load(open(fo, encoding='utf-8'))}
    bad = 0
    for d in src:
        vi = out.get(d['id'])
        if vi is None:
            print(n, d['id'], 'missing id')
            bad += 1
            continue
        errs = check(d['en'], vi)
        if errs:
            bad += 1
            print(n, d['id'], errs, '\n   EN:', d['en'][:140], '\n   VI:', vi[:140])
    extra = set(out) - {d['id'] for d in src}
    if extra:
        print(n, 'extra ids', sorted(extra)[:5])
        bad += 1
    print('chunk', n, 'items', len(src), 'errors', bad)
    return bad


if __name__ == '__main__':
    args = sys.argv[1:]
    if args == ['all'] or not args:
        args = sorted(re.findall(r'chunk_(\d+)\.in', ' '.join(os.listdir(OUT))))
    tot = sum(run(a) for a in args)
    sys.exit(1 if tot else 0)
