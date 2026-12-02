# Builds the six Vietnamese language files (UITexts_vi.json, SkillsInfo_vi.json, ItemsInfo_vi.json, OutfitsInfo_vi.json,
# Dialog_vi.json, Speakers_vi.json) from the English files + the translated chunks.
# Usage: python build_lang.py <out dir>   (out dir = plugin lang folder)
# Also writes work/vi_map.json (English -> Vietnamese). Fails if any translatable English text has no translation.
import json, os, re, sys, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from validate_chunk import check_pair
ROOT = os.path.dirname(os.path.abspath(__file__))
W = os.path.join(ROOT, 'work')
D = os.path.join(ROOT, 'bundle_json')
out = sys.argv[1]
os.makedirs(out, exist_ok=True)

S = {x['id']: x for x in json.load(open(os.path.join(W, 'strings.json'), encoding='utf-8'))}
vi = {}
for p in sorted(glob.glob(os.path.join(W, 'chunks', 'chunk_*.out.json'))):
    for r in json.load(open(p, encoding='utf-8')):
        vi[S[r['id']]['en']] = r['vi']
for x in S.values():          # strings without letters stay as they are
    if x['en'] not in vi and not re.search(r'[A-Za-z]', re.sub(r'<[^>]*>|\{[^}]*\}', '', x['en'])):
        vi[x['en']] = x['en']
missing = [x['en'] for x in S.values() if x['en'] not in vi]
if missing:
    print('MISSING translations:', len(missing), missing[:5]); sys.exit(1)
errs = []
for x in S.values():
    errs += check_pair(x['id'], x['en'], vi[x['en']])
if errs:
    print('PARITY ERRORS', len(errs)); print('\n'.join(errs[:30])); sys.exit(1)
json.dump(vi, open(os.path.join(W, 'vi_map.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)

def load(n):
    return json.loads(open(os.path.join(D, n), 'rb').read().decode('utf-8-sig'), strict=False)

def tr(s):
    return vi[s] if isinstance(s, str) and s in vi else s

def conv(fn, lk, fields, outname):
    j = load(fn)
    n = 0
    for e in j[lk]:
        for f in fields:
            if f in e:
                e[f] = tr(e[f]); n += 1
    json.dump(j, open(os.path.join(out, outname), 'w', encoding='utf-8', newline='\n'), ensure_ascii=False, indent=1)
    print(outname, n, 'fields')

conv('uitexts_eng.json', 'uiTexts', ['displayText'], 'UITexts_vi.json')
conv('skillsinfo_eng.json', 'skillInfos', ['displayName', 'description', 'empowered'], 'SkillsInfo_vi.json')
conv('itemsinfo_eng.json', 'itemInfos', ['displayName', 'description'], 'ItemsInfo_vi.json')
conv('outfitsinfo_eng.json', 'uiTexts', ['displayText'], 'OutfitsInfo_vi.json')
conv('speakers_eng.json', 'speakers', ['displayName'], 'Speakers_vi.json')
j = load('dialog_eng.json')
n = 0
for e in j['entries']:
    for m in e['messages']:
        for f in ('message', 'confirmText', 'cancelText'):
            if f in m:
                m[f] = tr(m[f]); n += 1
json.dump(j, open(os.path.join(out, 'Dialog_vi.json'), 'w', encoding='utf-8', newline='\n'), ensure_ascii=False, indent=1)
print('Dialog_vi.json', n, 'fields')
print('unique translated', len(vi))
