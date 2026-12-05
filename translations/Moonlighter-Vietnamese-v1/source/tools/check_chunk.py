import json, re, sys, os, unicodedata
ROOT = r'E:\002.Github\043.ReverseEngine\moonlighter-vi\work'
# every markup token that must stay identical (multiset): (n) page break, [i]/[d] highlight toggles, <i> </i> <size=N> </size>, {[PARAM]}, other [..], literal \n
TOK = re.compile(r'\{\[[^\]]*\]\}|\(n\)|\[[^\]]*\]|</?[A-Za-z]+(?:=[^>]*)?>|\\n')

def toks(s):
    return sorted(TOK.findall(s))

def seglens(s, per_page):
    parts = s.split('(n)') if per_page else [s]
    return [len(re.sub(r'\{\[[^\]]*\]\}|\[[^\]]*\]|</?[A-Za-z]+(?:=[^>]*)?>', '', p)) for p in parts]

def problems(en, vi):
    p = []
    if not isinstance(vi, str): return ['not a string'], []
    if toks(en) != toks(vi): p.append('tokens differ: en=%s vi=%s' % (toks(en), toks(vi)))
    if '\n' in vi or '\r' in vi or '\t' in vi: p.append('real newline/tab in text (use the two characters backslash-n only where English has them)')
    if len(en) - len(en.lstrip(' ')) != len(vi) - len(vi.lstrip(' ')): p.append('leading spaces differ')
    if len(en) - len(en.rstrip(' ')) != len(vi) - len(vi.rstrip(' ')): p.append('trailing spaces differ')
    if vi != unicodedata.normalize('NFC', vi): p.append('not NFC')
    if en.strip() and not vi.strip(): p.append('empty')
    # the order of {[PARAM]} tokens may change, but their text must not
    return p, []

def over_max(en, vi, mx, per_page):
    """warning (not an error): any page/segment longer than the MAX (Length) hint x 1.0"""
    if not mx: return None
    l = max(seglens(vi, per_page))
    return l if l > mx else None

def load_chunk(nn):
    return json.load(open(os.path.join(ROOT, 'chunks', 'c%s.json' % nn), encoding='utf-8'))

def check(nn, quiet=False):
    inp = load_chunk(nn)
    outp = os.path.join(ROOT, 'out', 'c%s.json' % nn)
    if not os.path.exists(outp): print('MISSING', outp); return False
    out = json.load(open(outp, encoding='utf-8'))
    units = {u['id']: u for u in json.load(open(os.path.join(ROOT, 'units.json'), encoding='utf-8'))}
    bad = 0; warn = 0
    for u in inp:
        k = str(u['id'])
        if k not in out: print('id', k, 'missing'); bad += 1; continue
        pr, _ = problems(u['en'], out[k])
        for x in pr:
            print('id', k, x, '| EN:', u['en'][:80]); bad += 1
        un = units[u['id']]
        o = over_max(u['en'], out[k], un['max'], un['per_page'])
        if o:
            warn += 1
            print('WARN id', k, 'length', o, '> MAX', un['max'], '| EN:', u['en'][:60])
    extra = set(out) - set(str(u['id']) for u in inp)
    if extra: print('extra ids', sorted(extra)[:10]); bad += 1
    if not quiet: print(('OK' if not bad else 'FAIL %d problems' % bad) + (' (%d length warnings)' % warn if warn else ''))
    return bad == 0

if __name__ == '__main__':
    check(sys.argv[1])
