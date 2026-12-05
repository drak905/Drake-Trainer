"""Moonlighter I2 terms -> deduplicated English units -> chunks for translation.
Reads artifacts\\moonlighter\\_scratch\\i2_terms.json (dump of all 3,422 I2 terms; column 2 = English).
Writes work\\units.json (id, en, terms[], max) and work\\chunks\\cNN.json."""
import json, os, re
ROOT = r'E:\002.Github\043.ReverseEngine\moonlighter-vi'
W = os.path.join(ROOT, 'work')
os.makedirs(os.path.join(W, 'chunks'), exist_ok=True)
os.makedirs(os.path.join(W, 'out'), exist_ok=True)
j = json.load(open(r'E:\002.Github\043.ReverseEngine\artifacts\moonlighter\_scratch\i2_terms.json', encoding='utf-8'))
ORDER = ['GUI', 'TUTORIAL', 'ITEMS', 'RECIPES', 'BESTIARY', 'QUESTS', 'CITIZENS', 'TOWN', 'PETE_NOTES',
         'ZENON_STORIES', 'SKELETONS', 'GAME_ENDING', 'WANDERER_DLC', 'DLC', 'MOBILE']
SKIP_TERMS = ('GAME_ENDING/CREDITS', 'MOBILE/CREDITS')

def cat_of(t):
    c = t.split('/')[0] if '/' in t else '(root)'
    return c

def parse_max(s):
    m = re.match(r'\s*(\d+)', s or '')
    if not m: return 0, False
    return int(m.group(1)), ('(n)' in (s or ''))

def translatable(x):
    t = x['t']; en = x['l'][2]; info = x['l'][1]
    if not en.strip(): return False
    if t in SKIP_TERMS: return False
    if x['type'] != 0: return False
    if "DON'T TRANSLATE" in info.upper(): return False
    stripped = re.sub(r'\{\[[^\]]*\]\}|\[[a-z]\]|</?[a-z]+(=\d+)?>|\(n\)|\\n', '', en)
    if not re.search(r'[A-Za-z]', stripped): return False
    return True

by_cat = {}
for x in j['terms']:
    if translatable(x):
        by_cat.setdefault(cat_of(x['t']), []).append(x)
cats = ORDER + sorted(c for c in by_cat if c not in ORDER)
uniq = {}; ulist = []
for c in cats:
    for x in by_cat.get(c, []):
        en = x['l'][2]
        mx, per = parse_max(x['l'][0])
        if en not in uniq:
            uniq[en] = len(ulist)
            ulist.append({'id': len(ulist), 'cat': c, 'en': en, 'terms': [x['t']], 'max': mx, 'per_page': per})
        else:
            u = ulist[uniq[en]]
            u['terms'].append(x['t'])
            if mx and (not u['max'] or mx < u['max']): u['max'] = mx; u['per_page'] = per
json.dump(ulist, open(os.path.join(W, 'units.json'), 'w', encoding='utf-8'), ensure_ascii=False)
print('terms', sum(len(v) for v in by_cat.values()), 'unique texts', len(ulist), 'words', sum(len(u['en'].split()) for u in ulist))

BUD = 750; MAXN = 70
chunks = []; cur = []; w = 0
for u in ulist:
    wc = len(u['en'].split()) + 3
    if cur and (w + wc > BUD or len(cur) >= MAXN or u['cat'] != cur[0]['cat']):
        chunks.append(cur); cur = []; w = 0
    cur.append(u); w += wc
if cur: chunks.append(cur)
for ci, ch in enumerate(chunks):
    out = [{'id': u['id'], 'key': u['terms'][0], 'en': u['en'], 'max': u['max']} for u in ch]
    json.dump(out, open(os.path.join(W, 'chunks', 'c%02d.json' % ci), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)
print('chunks', len(chunks))
cc = {}
for ci, ch in enumerate(chunks): cc.setdefault(ch[0]['cat'], []).append(ci)
for c, l in cc.items(): print(c, l[0], '-', l[-1])
