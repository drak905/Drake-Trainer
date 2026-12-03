"""Merge chunk_NN_vi.json into work\\tr\\translations.json {english: vietnamese}; report cells equal to English."""
import os, json, glob
TR = r'E:\002.Github\043.ReverseEngine\twentyxx-vi\work\tr'
out = {}
same = []
for p in sorted(glob.glob(os.path.join(TR, 'chunk_*_en.json'))):
    en = json.load(open(p, encoding='utf-8'))
    vi = json.load(open(p.replace('_en', '_vi'), encoding='utf-8'))
    for u in en:
        out[u['en']] = vi[u['id']]
        if vi[u['id']] == u['en'] and any(c.isalpha() for c in u['en']):
            same.append((u['id'], u['ctx'], u['en'][:50]))
json.dump(out, open(os.path.join(TR, 'translations.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)
print('units', len(out), 'unchanged-with-letters', len(same))
for s in same:
    print(s)
