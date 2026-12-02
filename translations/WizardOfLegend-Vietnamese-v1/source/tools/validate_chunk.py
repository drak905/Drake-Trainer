# Validates a translated chunk: python validate_chunk.py NN [NN ...]
# (reads work/chunks/chunk_NN.in.json + chunk_NN.out.json). Pattern from the Bo / Voidwrought validator.
# Checks: every id present exactly once; markup tokens (<...>, {..}, [..]) identical to the English; the same numbers;
# newline count and leading/trailing spaces preserved; non-empty; no CJK/Cyrillic leftovers or mojibake;
# Vietnamese diacritics present when the English has 4 or more words; NFC form.
import json, re, sys, os, collections, unicodedata

ROOT = os.path.dirname(os.path.abspath(__file__))
CH = os.path.join(ROOT, 'work', 'chunks')
TOKEN = re.compile(r'<[^>]*>|\{[^}]*\}|\[|\]')
NUM = re.compile(r'\d+(?:[.,]\d+)?')
VI_MARK = re.compile(r'[àáảãạăằắẳẵặâầấẩẫậèéẻẽẹêềếểễệìíỉĩịòóỏõọôồốổỗộơờớởỡợùúủũụưừứửữựỳýỷỹỵđ]', re.I)


def tokens(s):
    return collections.Counter(TOKEN.findall(s))


def check_pair(i, en, vi):
    errs = []
    if not isinstance(vi, str) or not vi.strip():
        return ['empty vi id %d' % i]
    te, tv = tokens(en), tokens(vi)
    if te != tv:
        errs.append('markup mismatch id %d: missing=%s extra=%s' % (i, dict(te - tv), dict(tv - te)))
    if sorted(NUM.findall(re.sub(r'<[^>]*>', '', en))) != sorted(NUM.findall(re.sub(r'<[^>]*>', '', vi))):
        errs.append('numbers differ id %d: en=%s vi=%s' % (i, NUM.findall(en), NUM.findall(vi)))
    if en.count('\n') != vi.count('\n'):
        errs.append('newline count differs id %d (en %d, vi %d)' % (i, en.count('\n'), vi.count('\n')))
    if (en[:1].isspace(), en[-1:].isspace()) != (vi[:1].isspace(), vi[-1:].isspace()):
        errs.append('leading/trailing space differs id %d: en=%r vi=%r' % (i, en, vi))
    CJK = r'[\u3040-\u30ff\u4e00-\u9fff\uac00-\ud7af\u0400-\u04ff]'
    if re.search(CJK, vi) and not re.search(CJK, en):
        errs.append('CJK/Cyrillic characters in id %d' % i)
    if '\ufffd' in vi or 'Ã' in vi or 'á»' in vi:
        errs.append('mojibake in id %d' % i)
    if unicodedata.normalize('NFC', vi) != vi:
        errs.append('not NFC id %d' % i)
    plain = re.sub(r'<[^>]*>|\{[^}]*\}', '', en)
    if len(re.findall(r'[A-Za-z]+', plain)) >= 4 and not VI_MARK.search(vi):
        errs.append('no Vietnamese diacritics id %d: %r' % (i, vi[:50]))
    return errs


def check(nn):
    src = json.load(open(os.path.join(CH, 'chunk_%s.in.json' % nn), encoding='utf-8'))
    out = json.load(open(os.path.join(CH, 'chunk_%s.out.json' % nn), encoding='utf-8'))
    errs = []
    got = {}
    for o in out:
        if o['id'] in got:
            errs.append('duplicate id %d' % o['id'])
        got[o['id']] = o['vi']
    for x in src:
        if x['id'] not in got:
            errs.append('missing id %d: %r' % (x['id'], x['en'][:50]))
            continue
        errs += check_pair(x['id'], x['en'], got[x['id']])
    extra = set(got) - set(x['id'] for x in src)
    if extra:
        errs.append('unknown ids: %s' % sorted(extra)[:10])
    return errs, len(src)


if __name__ == '__main__':
    bad = 0
    for nn in sys.argv[1:]:
        errs, n = check(nn)
        print('chunk', nn, 'strings', n, 'errors', len(errs))
        for e in errs[:40]:
            print('  -', e)
        bad += len(errs)
    sys.exit(1 if bad else 0)
