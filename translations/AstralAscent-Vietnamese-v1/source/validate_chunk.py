# python validate_chunk.py NNN [NNN ...]   (reads work/chunks/chunk_NNN.in.json + chunk_NNN.out.json)
# Checks: every id exactly once, markup tokens ([..], \[..], {..}) identical multiset, newline count, edge whitespace,
# no CJK/Cyrillic, no mojibake, NFC, no outer [font=..] wrapper added, no empty. Also WARNs (not errors) for unchanged text and long text.
import json, re, sys, os, collections, unicodedata
ROOT = os.path.dirname(os.path.abspath(__file__))
CH = os.path.join(ROOT, 'work', 'chunks')
TOKEN = re.compile(r'\\\[|\[/?[A-Za-z][A-Za-z0-9_]*(?:=[^\]]*)?\]|\{[^}]*\}')
MOJI = re.compile(r'\ufffd|Ã[\u0080-\u00bf]|á»|áº|Ä[\u0080-\u00bf]|â€')

def tokens(s):
    return collections.Counter(TOKEN.findall(s))

def check(nn, warn=None):
    src = json.load(open(os.path.join(CH, 'chunk_%s.in.json' % nn), encoding='utf-8'))
    try:
        out = json.load(open(os.path.join(CH, 'chunk_%s.out.json' % nn), encoding='utf-8'))
    except Exception as e:
        return ['cannot read out file: %s' % e], len(src)
    errs, got = [], {}
    if not isinstance(out, list):
        return ['out file is not a JSON list'], len(src)
    for o in out:
        if not isinstance(o, dict) or 'id' not in o or 'vi' not in o:
            errs.append('bad entry %r' % (o,)); continue
        if o['id'] in got:
            errs.append('duplicate id %s' % o['id'])
        got[o['id']] = o['vi']
    for x in src:
        i, en = x['id'], x['en']
        if i not in got:
            errs.append('missing id %d: %r' % (i, en[:50])); continue
        vi = got[i]
        if not isinstance(vi, str) or not vi.strip():
            errs.append('empty vi id %d' % i); continue
        te, tv = tokens(en), tokens(vi)
        if te != tv:
            errs.append('markup mismatch id %d: missing=%s extra=%s' % (i, dict(te - tv), dict(tv - te)))
        if en.count('\n') != vi.count('\n'):
            errs.append('newline count differs id %d (en %d, vi %d)' % (i, en.count('\n'), vi.count('\n')))
        if en[:1].isspace() != vi[:1].isspace() or en[-1:].isspace() != vi[-1:].isspace():
            errs.append('edge whitespace differs id %d' % i)
        if en.count('\\') != vi.count('\\'):
            errs.append('backslash count differs id %d' % i)
        if re.search(r'[\u3040-\u30ff\u4e00-\u9fff\uac00-\ud7af\u0400-\u04ff]', vi) and not re.search(r'[\u3040-\u30ff\u4e00-\u9fff\uac00-\ud7af\u0400-\u04ff]', en):
            errs.append('CJK/Cyrillic characters in id %d' % i)
        if MOJI.search(vi):
            errs.append('mojibake in id %d' % i)
        if en.count('[') != vi.count('[') or en.count(']') != vi.count(']'):
            errs.append('bracket count differs id %d' % i)
        if unicodedata.normalize('NFC', vi) != vi:
            errs.append('not NFC id %d' % i)
        if vi.startswith('[font=') and not en.startswith('[font='):
            errs.append('outer font wrapper added in id %d' % i)
        if warn is not None:
            plain = TOKEN.sub('', en)
            if vi == en and len(re.findall(r'[A-Za-z]{3,}', plain)) >= 3:
                warn.append('unchanged id %d: %r' % (i, en[:60]))
            if len(plain) > 25 and len(TOKEN.sub('', vi)) > 2.0 * len(plain):
                warn.append('much longer id %d (%d -> %d chars)' % (i, len(plain), len(TOKEN.sub('', vi))))
    extra = set(got) - set(x['id'] for x in src)
    if extra:
        errs.append('unknown ids: %s' % sorted(extra)[:10])
    return errs, len(src)

if __name__ == '__main__':
    bad = 0
    for nn in sys.argv[1:]:
        nn = '%03d' % int(nn)
        warns = []
        errs, n = check(nn, warns)
        print('chunk', nn, 'strings', n, 'errors', len(errs), 'warnings', len(warns))
        for e in errs[:40]:
            print('  - ERROR', e)
        for w in warns[:10]:
            print('  - warn', w)
        bad += len(errs)
    sys.exit(1 if bad else 0)
