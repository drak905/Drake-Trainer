import json, re, sys

I2S = re.compile(r'\[i\ds_\w+\]')
BRACE = re.compile(r'\{[^{}]*(?:\[[^\]]*\][^{}]*)*\}')
ANGLE = re.compile(r'<[^<>]*>')
SQUARE = re.compile(r'\[[^\[\]]*\]')


def pieces(s):
    """Return (fixed markup list, bracket-label count, newline count, lead, trail, digit multiset)."""
    fixed = []
    rest = s
    for rx in (BRACE, ANGLE, I2S):
        fixed += rx.findall(rest)
        rest = rx.sub('\x00', rest)
    labels = SQUARE.findall(rest)
    rest2 = SQUARE.sub('\x00', rest)
    digits = sorted(re.findall(r'\d+', rest2))
    lead = re.match(r'\s*', s).group(0)
    trail = re.search(r'\s*$', s).group(0)
    return sorted(fixed), len(labels), s.count('\n'), lead, trail, digits


def check(en, vi):
    errs = []
    a = pieces(en); b = pieces(vi)
    if a[0] != b[0]: errs.append('markup differs: EN %s VI %s' % (a[0], b[0]))
    if a[1] != b[1]: errs.append('bracket labels EN %d VI %d' % (a[1], b[1]))
    if a[2] != b[2]: errs.append('newlines EN %d VI %d' % (a[2], b[2]))
    if a[3] != b[3] or a[4] != b[4]: errs.append('leading/trailing space differs: EN %r/%r VI %r/%r' % (a[3], a[4], b[3], b[4]))
    if a[5] != b[5]: errs.append('numbers differ: EN %s VI %s' % (a[5], b[5]))
    if re.search(r'[A-Za-z]', en) and en.strip() == vi.strip() and len(en.split()) > 3:
        errs.append('identical to English (not translated)')
    if '\\u' in vi: errs.append('literal \\u escape in text')
    return errs


if __name__ == '__main__':
    src = json.load(open(sys.argv[1], encoding='utf-8'))
    out = json.load(open(sys.argv[2], encoding='utf-8'))
    bad = 0
    ids = set(str(x['id']) for x in src)
    for k in out:
        if k not in ids: print('extra id', k); bad += 1
    for x in src:
        k = str(x['id'])
        if k not in out or not isinstance(out[k], str) or (out[k] == '' and x['en'] != ''):
            print('missing/empty id', k, repr(x['en'][:60])); bad += 1; continue
        for e in check(x['en'], out[k]):
            print('id', k, x['term'], '-', e); bad += 1
    print('OK' if bad == 0 else 'FAILED %d problems' % bad)
    sys.exit(1 if bad else 0)
