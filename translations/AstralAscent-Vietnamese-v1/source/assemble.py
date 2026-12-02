# Assemble dictionary_localisation_english.json (Vietnamese) from translated chunks + verify every key against the English original.
import json, re, os, sys, collections, glob, unicodedata
G = r'F:\EpicGames\AstralAscentuVPSi'
R = os.path.dirname(os.path.abspath(__file__))
W = os.path.join(R, 'work')
SRC = os.path.join(R, 'english_original.json')   # copy of the vanilla file (taken from game-backup)
OUT = os.path.join(R, 'out', 'dictionary_localisation_english.json')
os.makedirs(os.path.dirname(OUT), exist_ok=True)
TOKEN = re.compile(r'\\\[|\[/?[A-Za-z][A-Za-z0-9_]*(?:=[^\]]*)?\]|\{[^}]*\}')

raw = open(SRC, 'rb').read()
orig = json.loads(raw.decode('utf-8'))
data = orig['data']
items = json.load(open(os.path.join(W, 'items.json'), encoding='utf-8'))
keymap = json.load(open(os.path.join(W, 'keymap.json'), encoding='utf-8'))
by_en = {it['en']: it['id'] for it in items}
vi_by_id = {}
for p in sorted(glob.glob(os.path.join(W, 'chunks', 'chunk_*.out.json'))):
    for x in json.load(open(p, encoding='utf-8')):
        vi_by_id[x['id']] = x['vi']
missing = [it['id'] for it in items if it['id'] not in vi_by_id]
print('items', len(items), 'translated', len(vi_by_id), 'missing', len(missing))
if missing:
    sys.exit(1)

new = collections.OrderedDict()
bad = 0
unchanged = 0
for k, v in data.items():
    f, body = keymap[k]
    if body in by_en:
        vi = vi_by_id[by_en[body]]
    else:
        vi = body   # no letters: copy as is
    nv = ('[font=%s]%s[/font]' % (f, vi)) if f else vi
    # full-string checks against the original value
    if collections.Counter(TOKEN.findall(v)) != collections.Counter(TOKEN.findall(nv)) or v.count('\n') != nv.count('\n') \
            or v.count('\\') != nv.count('\\') or v.count('[') != nv.count('[') or v.count(']') != nv.count(']'):
        bad += 1
        print('PARITY FAIL', k, repr(v[:80]), repr(nv[:80]))
    if nv == v:
        unchanged += 1
    new[k] = nv
print('keys', len(new), 'parity failures', bad, 'identical to English', unchanged)
assert list(new.keys()) == list(data.keys())
text = json.dumps({'c2dictionary': orig['c2dictionary'], 'data': new}, indent=4, ensure_ascii=True).replace('\n', '\r\n')
open(OUT, 'wb').write(text.encode('ascii'))
chk = json.loads(open(OUT, 'rb').read().decode('utf-8'))
assert chk['data'] == new
print('written', OUT, os.path.getsize(OUT), 'bytes')
sys.exit(1 if bad else 0)
