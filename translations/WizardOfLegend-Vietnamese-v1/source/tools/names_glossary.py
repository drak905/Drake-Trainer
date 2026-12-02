# Builds work/names_glossary.json (English name -> Vietnamese name) from the finished phase A chunks.
import json, os, glob
ROOT = os.path.dirname(os.path.abspath(__file__))
W = os.path.join(ROOT, 'work')
S = {x['id']: x for x in json.load(open(os.path.join(W, 'strings.json'), encoding='utf-8'))}
g = {}
for p in sorted(glob.glob(os.path.join(W, 'chunks', 'chunk_*.out.json'))):
    for r in json.load(open(p, encoding='utf-8')):
        x = S[r['id']]
        if x['phase'] == 'A' and '.displayName' in x['ctx'] and not x['ctx'].startswith('speakers'):
            g[x['en']] = r['vi']
json.dump(g, open(os.path.join(W, 'names_glossary.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)
print('names', len(g))
