import os, re
W = r'E:\002.Github\043.ReverseEngine\artifacts\spelunky\vi\work'
rows = [l.rstrip('\n').split('\t', 2) for l in open(rf'{W}\en.tsv', encoding='utf-8')]
LATE = ('IDS_JOURNAL_', 'IDS_INTRO', 'IDS_GAMEOVERDESC', 'IDS_SHOPWELCOME', 'IDS_ERROR', 'IDS_WARNING', 'IDS_SHORTCUT', 'IDS_ENDING',
        'IDS_TRIALNAG', 'IDS_SIGN')
def late(k): return k.startswith(LATE) and not k.startswith(('IDS_JOURNAL_PLACES', 'IDS_JOURNAL_MONSTERS', 'IDS_JOURNAL_ITEMS'))
keep = [r for r in rows if r[1].startswith('IDS_SHOPKEEPER_NAME')]
todo = [r for r in rows if r not in keep]
s1 = [r for r in todo if not late(r[1])]
s2 = [r for r in todo if late(r[1])]
def split(lst, target):
    out = []; cur = []; w = 0
    for r in lst:
        n = len(r[2].split()) + 3
        if cur and w + n > target:
            out.append(cur); cur = []; w = 0
        cur.append(r); w += n
    if cur: out.append(cur)
    return out
chunks = split(s1, 520) + split(s2, 700)
for i, c in enumerate(chunks, 1):
    with open(rf'{W}\c{i:02d}.tsv', 'w', encoding='utf-8', newline='\n') as f:
        for r in c: f.write('\t'.join(r) + '\n')
    print(f'c{i:02d}', len(c), sum(len(r[2].split()) for r in c), c[0][1], '..', c[-1][1], 'stage', 1 if i <= len(split(s1, 520)) else 2)
print('kept English:', len(keep))
