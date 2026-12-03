"""Parity checker: translation vs English.
usage: parity.py translations.json   (dict english -> vietnamese)
       parity.py --data DIR          (compare Italian column of built data files with English columns)"""
import sys, os, re, json
sys.path.insert(0, os.path.dirname(__file__))
from collections import Counter

SYMS = '>~*%+&@^_[]{}<=\\/'


def sig(t):
    s = Counter()
    s['##'] = t.count('##')
    s['#'] = t.count('#') - 2 * t.count('##')   # rough: single '#' (## counted as pair)
    s['#total'] = t.count('#')
    for ch in SYMS:
        s[ch] = t.count(ch)
    s['$n'] = len(re.findall(r'\$\d', t))
    s['$'] = t.count('$')
    s['digits'] = tuple(sorted(re.findall(r'\d+', t)))
    s['lead'] = len(t) - len(t.lstrip(' '))
    s['trail'] = len(t) - len(t.rstrip(' '))
    s['dq'] = t.count('"') % 2
    s['|'] = t.count('|')
    s['crlf'] = t.count('\r') + t.count('\n')
    return s


def compare(en, vi):
    a, b = sig(en), sig(vi)
    probs = []
    for k in set(a) | set(b):
        if k in ('dq',):
            continue
        if a[k] != b[k]:
            probs.append((k, a[k], b[k]))
    if b['|'] or b['crlf']:
        probs.append(('forbidden', b['|'], b['crlf']))
    return probs


def check_translations(m, allowed=None):
    n = bad = 0
    out = []
    for en, vi in m.items():
        n += 1
        pr = compare(en, vi)
        if allowed is not None:
            odd = sorted({c for c in vi if ord(c) not in allowed})
            if odd:
                pr.append(('glyph-missing', ''.join(odd), ''))
        if pr:
            bad += 1
            out.append((en, vi, pr))
    return n, bad, out


if __name__ == '__main__':
    if sys.argv[1] == '--data':
        from datalib import *
        d = sys.argv[2]
        total = bad = 0
        for n in FILES:
            if n in ('e', 'i'): continue
            ven, _, _ = parse(read(n))
            vvi, _, _ = parse(open(os.path.join(d, n + '.bin'), 'rb').read())
            assert len(ven) == len(vvi), (n, 'row count')
            hdr = 0 if n == 'tip' else 1
            for r1, r2 in zip(ven[hdr:], vvi[hdr:]):
                assert len(r1) == len(r2), (n, r1[0], 'col count')
                if len(r1) != NCOLS[n]:
                    continue  # odd row stays as in vanilla
                for ce, ci in zip(EN_COLS[n], IT_COLS[n]):
                    en = r1[ce]
                    vi = r2[ci]
                    if n == 'c' and ce == 3 and en == '~':
                        en = r1[2]
                    total += 1
                    pr = compare(en, vi)
                    if pr:
                        bad += 1
                        print('DIFF', n, r1[0], pr, repr(en[:60]), repr(vi[:60]))
            # all other columns must be unchanged
            v0, _, _ = parse(read(n))
            for r1, r2 in zip(v0, vvi):
                for i, (x, y) in enumerate(zip(r1, r2)):
                    if (n == 'opt' and r1[0] == 'id'):
                        if i != 6 and x != y:
                            print('CHANGED OTHER COLUMN', n, r1[0], i); bad += 1
                        continue
                    if i not in IT_COLS[n] and x != y:
                        print('CHANGED OTHER COLUMN', n, r1[0], i)
                        bad += 1
        print('cells checked', total, 'differences', bad)
        sys.exit(1 if bad else 0)
    m = json.load(open(sys.argv[1], encoding='utf-8'))
    n, bad, out = check_translations(m)
    for en, vi, pr in out[:40]:
        print(pr, repr(en[:70]), '=>', repr(vi[:70]))
    print('units', n, 'with differences', bad)
