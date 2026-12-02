# Builds translation chunks from the English dictionary (deduped, outer [font=..] wrapper removed).
# Output: work/items.json (all unique bodies), work/keymap.json (key -> [font, body]), work/chunks/chunk_NNN.in.json
import json, re, os, collections, shutil
G = r'F:\EpicGames\AstralAscentuVPSi'
ROOT = os.path.dirname(os.path.abspath(__file__))
W = os.path.join(ROOT, 'work')
CH = os.path.join(W, 'chunks')
os.makedirs(CH, exist_ok=True)
data = json.load(open(G + r'\dictionary_localisation_english.json', encoding='utf-8'))['data']

TOKEN = re.compile(r'\\?\[[^\]]*\]|\{[^}]*\}')
OUTER = re.compile(r'\[font=([^\]]+)\](.*)\[/font\]', re.S)

def split(v):
    m = OUTER.fullmatch(v)
    if m and '[font=' not in m.group(2) and '[/font]' not in m.group(2):
        return m.group(1), m.group(2)
    return None, v

def has_letters(body):
    return bool(re.search(r'[A-Za-z\u00c0-\u024f]', TOKEN.sub('', body)))

keymap = {}
body_keys = collections.OrderedDict()
for k, v in data.items():
    f, b = split(v)
    keymap[k] = [f, b]
    body_keys.setdefault(b, []).append(k)

# keys that other strings reference as {variable}: these are terms/names -> translated first
refd = set()
for v in data.values():
    for t in re.findall(r'\{([^}]*)\}', v):
        if t in data:
            refd.add(t)

items = []
passthru = []
for b, ks in body_keys.items():
    if not has_letters(b):
        passthru.append(b)
        continue
    items.append({'en': b, 'ctx': ks[0] + (' (+%d more keys)' % (len(ks) - 1) if len(ks) > 1 else ''),
                  'term': any(k in refd for k in ks), 'words': len(TOKEN.sub('', b).split())})
for i, it in enumerate(items):
    it['id'] = i
json.dump(items, open(os.path.join(W, 'items.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)
json.dump(keymap, open(os.path.join(W, 'keymap.json'), 'w', encoding='utf-8'), ensure_ascii=False)
json.dump(passthru, open(os.path.join(W, 'passthru.json'), 'w', encoding='utf-8'), ensure_ascii=False)

for f in os.listdir(CH):
    os.remove(os.path.join(CH, f))
terms = [it for it in items if it['term']]
rest = [it for it in items if not it['term']]
chunks = [terms]
cur, w = [], 0
for it in rest:
    if cur and (w + it['words'] > 1000 or len(cur) >= 120):
        chunks.append(cur); cur, w = [], 0
    cur.append(it); w += it['words']
if cur: chunks.append(cur)
for n, c in enumerate(chunks):
    json.dump([{'id': it['id'], 'ctx': it['ctx'], 'en': it['en']} for it in c],
              open(os.path.join(CH, 'chunk_%03d.in.json' % n), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)
print('keys', len(data), 'unique bodies', len(body_keys), 'translatable', len(items), 'passthru', len(passthru))
print('terms', len(terms), 'term words', sum(i['words'] for i in terms))
print('chunks', len(chunks), 'total words', sum(i['words'] for i in items))
