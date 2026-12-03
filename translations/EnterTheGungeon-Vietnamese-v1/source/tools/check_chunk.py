import json, re, sys, os, unicodedata
ROOT = r'E:\002.Github\043.ReverseEngine\etg-vi\work'
TOK = re.compile(r'%[A-Za-z0-9_]+|\{[a-z]*\}|\[[^\]]*\]|\\n|[$&<>]')

def toks(s):
    return sorted(TOK.findall(s))

def problems(en, vi):
    p = []
    if not isinstance(vi, str): return ['not a string']
    if toks(en) != toks(vi): p.append('tokens differ: en=%s vi=%s' % (toks(en), toks(vi)))
    if '|' in vi: p.append('contains |')
    if '\n' in vi or '\r' in vi: p.append('newline in text')
    if len(en) - len(en.lstrip(' ')) != len(vi) - len(vi.lstrip(' ')): p.append('leading spaces differ')
    if len(en) - len(en.rstrip(' ')) != len(vi) - len(vi.rstrip(' ')): p.append('trailing spaces differ')
    if vi != unicodedata.normalize('NFC', vi): p.append('not NFC')
    # a %TOKEN directly followed by a letter that the game would read as part of the token
    for m in re.finditer(r'%[A-Za-z0-9_]+', vi):
        pass
    for m in re.finditer(r'(%[A-Z0-9_]+)', vi):
        tail = vi[m.end():m.end() + 1]
        en_ok = any(e.group(1) == m.group(1) for e in re.finditer(r'(%[A-Z0-9_]+)', en))
        if tail and tail[0].isalnum() and tail[0] < '\u05c0' and not re.search(re.escape(m.group(1)) + re.escape(tail), en):
            p.append('letter right after token ' + m.group(1))
    if en.strip() and not vi.strip(): p.append('empty')
    return p

def check(nn, quiet=False):
    inp = json.load(open(os.path.join(ROOT, 'chunks', 'c%s.json' % nn), encoding='utf-8'))
    outp = os.path.join(ROOT, 'out', 'c%s.json' % nn)
    if not os.path.exists(outp): print('MISSING', outp); return False
    out = json.load(open(outp, encoding='utf-8'))
    bad = 0
    for u in inp:
        k = str(u['id'])
        if k not in out: print('id', k, 'missing'); bad += 1; continue
        for pr in problems(u['en'], out[k]):
            print('id', k, pr, '| EN:', u['en'][:80]); bad += 1
    extra = set(out) - set(str(u['id']) for u in inp)
    if extra: print('extra ids', sorted(extra)[:10]); bad += 1
    if not quiet: print('OK' if not bad else 'FAIL %d problems' % bad)
    return bad == 0

if __name__ == '__main__':
    check(sys.argv[1])
