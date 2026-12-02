# Builds the translation work set from the English language JSON files (bundle_json\*_eng.json).
# Every unique English text gets a stable integer id. Writes work/strings.json and work/chunks/chunk_NN.in.json.
# Usage: python extract.py [chunk_char_limit]
import json, re, os, sys, collections
ROOT = os.path.dirname(os.path.abspath(__file__))
D = os.path.join(ROOT, 'bundle_json')
W = os.path.join(ROOT, 'work')
os.makedirs(os.path.join(W, 'chunks'), exist_ok=True)

def load(n):
    return json.loads(open(os.path.join(D, n), 'rb').read().decode('utf-8-sig'), strict=False)

# file -> (list key, id field, text fields)
SPEC = [
    ('uitexts_eng.json', 'uiTexts', 'uiTextID', ['displayText']),
    ('skillsinfo_eng.json', 'skillInfos', 'skillID', ['displayName', 'description', 'empowered']),
    ('itemsinfo_eng.json', 'itemInfos', 'itemID', ['displayName', 'description']),
    ('outfitsinfo_eng.json', 'uiTexts', 'uiTextID', ['displayText']),
    ('speakers_eng.json', 'speakers', 'speakerID', ['displayName']),
]
occ = collections.OrderedDict()   # en -> [ctx...]
def add(en, ctx):
    if not isinstance(en, str) or not en.strip():
        return
    occ.setdefault(en, []).append(ctx)

for fn, lk, idk, fields in SPEC:
    for e in load(fn)[lk]:
        for f in fields:
            if f in e:
                add(e[f], '%s %s.%s' % (fn.split('_')[0], e[idk], f))
for e in load('dialog_eng.json')['entries']:
    for i, m in enumerate(e['messages']):
        for f in ('message', 'confirmText', 'cancelText'):
            if f in m:
                add(m[f], 'dialog %s[%d].%s (speaker %s)' % (e['ID'], i, f, m.get('leftSpeakerID', '-')))

def needs_tr(s):
    t = re.sub(r'<[^>]*>|\{[^}]*\}', '', s)
    return re.search(r'[A-Za-z]', t) is not None

items = []
for i, (en, ctxs) in enumerate(occ.items()):
    ctx = ctxs[0] + (' (+%d more)' % (len(ctxs) - 1) if len(ctxs) > 1 else '')
    items.append({'id': i, 'ctx': ctx, 'en': en})
todo = [x for x in items if needs_tr(x['en'])]
# phase A = short labels (UI texts, names of spells/relics/outfits/speakers); phase B = descriptions and dialog.
# Phase A is translated first so phase B can reuse the exact same names.
def phase(x):
    c = x['ctx']
    return 'A' if re.match(r'(uitexts|outfitsinfo|speakers) ', c) or c.endswith('.displayName') or '.displayName ' in c else 'B'
for x in items:
    x['phase'] = phase(x)
print('unique', len(items), 'to translate', len(todo), 'skipped (no letters)', len(items) - len(todo),
      'total occurrences', sum(len(v) for v in occ.values()), 'chars', sum(len(x['en']) for x in todo))
json.dump(items, open(os.path.join(W, 'strings.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)

LIMIT = int(sys.argv[1]) if len(sys.argv) > 1 else 11000
for f in os.listdir(os.path.join(W, 'chunks')):
    if f.endswith('.in.json'):
        os.remove(os.path.join(W, 'chunks', f))
k = 0
for ph in 'AB':
    chunks, cur, cl = [], [], 0
    for x in todo:
        if x['phase'] != ph:
            continue
        n = len(x['en']) + len(x['ctx']) + 30
        if cur and cl + n > LIMIT:
            chunks.append(cur); cur, cl = [], 0
        cur.append(x); cl += n
    if cur:
        chunks.append(cur)
    for c in chunks:
        p = os.path.join(W, 'chunks', 'chunk_%02d.in.json' % k)
        json.dump(c, open(p, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
        print(os.path.basename(p), 'phase', ph, len(c), 'strings', sum(len(x['en']) for x in c), 'chars')
        k += 1

# token census
tok = collections.Counter()
for x in items:
    for t in re.findall(r'<[^>]*>|\{[^}]*\}|\[[^\]]*\]', x['en']):
        tok[t] += 1
print('tokens', tok.most_common(40))
