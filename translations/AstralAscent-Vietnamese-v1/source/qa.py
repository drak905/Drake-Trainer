import json, re, os, collections
R = os.path.dirname(os.path.abspath(__file__))
G = r'F:\EpicGames\AstralAscentuVPSi'
en = json.load(open(os.path.join(R, 'english_original.json'), encoding='utf-8'))['data']
vi = json.load(open(os.path.join(R, 'out', 'dictionary_localisation_english.json'), encoding='utf-8'))['data']
T = re.compile(r'\\\[|\[/?[A-Za-z][A-Za-z0-9_]*(?:=[^\]]*)?\]|\{[^}]*\}')
STOP = set('the of and you your to is are with for on in it that this will when from by an as at be have has not can his her their they we our'.split())
rep = []
# 1. identical to English with several words
ident = [(k, T.sub('', en[k])) for k in en if en[k] == vi[k] and len(re.findall(r'[A-Za-z]{3,}', T.sub('', en[k]))) >= 2]
rep.append('IDENTICAL multi-word: %d' % len(ident))
for k, v in ident[:60]:
    rep.append('  %s | %s' % (k, v[:90]))
# 2. English stop words left in Vietnamese
left = []
for k, v in vi.items():
    words = re.findall(r"[A-Za-z']+", T.sub(' ', v))
    n = sum(1 for w in words if w.lower() in STOP)
    if n >= 3 and en[k] != v:
        left.append((n, k, T.sub('', v)[:120]))
left.sort(reverse=True)
rep.append('LEFTOVER English stopwords (>=3): %d' % len(left))
for n, k, v in left[:40]:
    rep.append('  %d %s | %s' % (n, k, v))
# 3. glyph coverage
chars = collections.Counter(ch for v in vi.values() for ch in T.sub('', v))
try:
    from fontTools.ttLib import TTFont
    fd = os.path.join(G, 'fonts')
    for f in sorted(os.listdir(fd)):
        if not f.lower().endswith(('.ttf', '.otf')): continue
        cm = TTFont(os.path.join(fd, f), fontNumber=0).getBestCmap()
        miss = {c: n for c, n in chars.items() if ord(c) not in cm and c not in '\n\r\t'}
        rep.append('FONT %s: missing %d distinct chars (%d uses): %s' % (f, len(miss), sum(miss.values()), ''.join(sorted(miss))[:80]))
except Exception as e:
    rep.append('fontTools failed: %r' % e)
# 4. length ratio by prefix
by = collections.defaultdict(list)
for k in en:
    a = len(T.sub('', en[k])); b = len(T.sub('', vi[k]))
    if a >= 4:
        by[k.split('_')[0]].append((b / a, k, a, b))
rep.append('LENGTH ratio by prefix (mean, max):')
for p, l in sorted(by.items(), key=lambda x: -len(x[1]))[:25]:
    m = sum(x[0] for x in l) / len(l)
    rep.append('  %-14s n=%4d mean=%.2f max=%.2f' % (p, len(l), m, max(x[0] for x in l)))
open(os.path.join(R, 'work', 'qa.txt'), 'w', encoding='utf-8').write('\n'.join(rep))
print('\n'.join(rep[:3]))
