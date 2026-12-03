"""Make translation units: unique English cells with context, split into chunk files."""
import sys, os, json, re
sys.path.insert(0, os.path.dirname(__file__))
from datalib import *

OUT = r'E:\002.Github\043.ReverseEngine\twentyxx-vi\work\tr'
os.makedirs(OUT, exist_ok=True)
units = {}   # english -> {'id': n, 'ctx': [..]}
order = []
for n in FILES:
    if n in ('e', 'i'):
        continue
    rows, eol, tr = parse(read(n))
    hdr = 0 if n == 'tip' else 1
    for r in rows[hdr:]:
        if n == 'ph' and len(r) != 11:
            print('skip odd row', r[0], len(r))
            continue
        for k, ce in enumerate(EN_COLS[n]):
            en = r[ce]
            if n == 'c' and ce == 3 and en == '~':
                continue
            if en == '':
                continue
            ctx = '%s:%s%s' % (n, r[0][:30] if n != 'tip' else rows.index(r), '' if len(EN_COLS[n]) == 1 else ':%d' % ce)
            if en not in units:
                units[en] = {'ctx': [], 'words': len(re.findall(r'\w+', en))}
                order.append(en)
            units[en]['ctx'].append(ctx)
print('unique units', len(order), 'words', sum(units[e]['words'] for e in order))
# keep file order; chunk by ~900 words, never split a unit
chunks = []; cur = []; w = 0
for e in order:
    cur.append(e); w += units[e]['words']
    if w >= 900:
        chunks.append(cur); cur = []; w = 0
if cur:
    chunks.append(cur)
json.dump({'units': {e: units[e] for e in order}}, open(os.path.join(OUT, 'units.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)
for i, ch in enumerate(chunks, 1):
    obj = [{'id': '%02d-%03d' % (i, j + 1), 'ctx': units[e]['ctx'][0] + (' (+%d)' % (len(units[e]['ctx']) - 1) if len(units[e]['ctx']) > 1 else ''), 'en': e} for j, e in enumerate(ch)]
    json.dump(obj, open(os.path.join(OUT, 'chunk_%02d_en.json' % i), 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
print('chunks', len(chunks), [sum(units[e]['words'] for e in ch) for ch in chunks])
