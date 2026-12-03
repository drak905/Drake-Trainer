import sys, re
sys.path.insert(0, r'E:\002.Github\043.ReverseEngine\twentyxx-vi\tools')
from datalib import *
from collections import Counter
rows, eol, tr = parse(read('c'))
tilde = same = diffc = 0
for r in rows[1:]:
    en_s, en_l = r[2], r[3]
    it_s, it_f = r[17], r[18]
    if en_l == '~':
        tilde += 1
        if it_f == it_s: same += 1
        else:
            diffc += 1
            if diffc < 5: print('DIFF', r[0], repr(it_s[:60]), repr(it_f[:60]))
print('c rows', len(rows) - 1, 'long~', tilde, 'it full==short', same, 'diff', diffc)
# empties in Italian cols and in English cols
for n in FILES:
    if n in ('e', 'i'): continue
    rows, eol, tr = parse(read(n))
    hdr = 1 if n not in ('tip',) else 0
    emp_en = emp_it = same_en = 0
    for r in rows[hdr:]:
        for ce, ci in zip(EN_COLS[n], IT_COLS[n]):
            if r[ce] == '': emp_en += 1
            if r[ci] == '': emp_it += 1
            if r[ci] == r[ce] and r[ce] != '': same_en += 1
    cells = sum(1 for r in rows[hdr:] for ce in EN_COLS[n] if r[ce] != '')
    uniq = len({r[ce] for r in rows[hdr:] for ce in EN_COLS[n] if r[ce] != ''})
    words = sum(len(re.findall(r'\w+', r[ce])) for r in rows[hdr:] for ce in EN_COLS[n])
    print(n, 'rows', len(rows) - hdr, 'EN cells nonempty', cells, 'unique', uniq, 'words', words, 'empty en', emp_en, 'empty it', emp_it, 'it==en', same_en)
# markup counts of english
mk = Counter()
for n in FILES:
    if n in ('e', 'i'): continue
    rows, eol, tr = parse(read(n))
    for r in rows:
        for ce in EN_COLS[n]:
            for ch in r[ce]:
                if not ch.isalnum() and ch not in ' .,\'"!?:;()-/': mk[ch] += 1
print(mk.most_common(40))
