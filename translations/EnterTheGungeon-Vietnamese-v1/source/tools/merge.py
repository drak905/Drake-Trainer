"""Merge translated chunks into the 6 Vietnamese data files and run the parity check.
usage: python merge.py [outdir]    (default etg-vi\\vidata)"""
import os, re, json, glob, sys, unicodedata
sys.path.insert(0, os.path.dirname(__file__))
from check_chunk import problems, TOK
ROOT = r'E:\002.Github\043.ReverseEngine\etg-vi'
W = os.path.join(ROOT, 'work')
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'vidata')
os.makedirs(OUT, exist_ok=True)
data = json.load(open(os.path.join(W, 'units.json'), encoding='utf-8'))
st = data['structure']; uniq = data['uniq']
tr = {}
for f in glob.glob(os.path.join(W, 'out', 'c*.json')):
    for k, v in json.load(open(f, encoding='utf-8')).items(): tr[int(k)] = v
text2id = {u['en']: u['id'] for u in uniq}
missing = 0
def vi_of(en):
    global missing
    uid = text2id.get(en)
    if uid is None: return en            # not translatable (no letters)
    v = tr.get(uid)
    if v is None: missing += 1; return en
    return v

FILEMAP = {'core': 'core.txt', 'items': 'items.txt', 'enemies': 'enemies.txt', 'synergies': 'synergies.txt', 'intro': 'intro.txt'}
ENFILES = {'core': 'strings__english.txt', 'items': 'strings__english_items__items.txt', 'enemies': 'strings__english_items__enemies.txt',
           'synergies': 'strings__english_items__synergies.txt', 'intro': 'strings__english_items__intro.txt'}
report = []
for name, fn in FILEMAP.items():
    en_lines = open(os.path.join(ROOT, 'en', ENFILES[name]), 'rb').read().decode('utf-8').split('\r\n')
    out_lines = list(en_lines)
    for (i, key, pre, txt) in st[name]['units']:
        out_lines[i] = pre + vi_of(txt)
    body = '\r\n'.join(out_lines)
    open(os.path.join(OUT, fn), 'wb').write(body.encode('utf-8'))
    # parity
    bad = 0
    assert len(out_lines) == len(en_lines)
    for i, (a, b) in enumerate(zip(en_lines, out_lines)):
        ta = 'c' if a.startswith('//') else 'k' if a.startswith('#') else 'b' if a == '' else 't'
        tb = 'c' if b.startswith('//') else 'k' if b.startswith('#') else 'b' if b == '' else 't'
        if ta != tb or (ta in 'ckb' and a != b): print(name, 'line', i, 'structure differs'); bad += 1; continue
        if ta == 't':
            pa = a.split('|'); pb = b.split('|')
            if len(pa) != len(pb): print(name, 'line', i, '| count differs', a[:60], b[:60]); bad += 1; continue
            if len(pa) == 2 and pa[0] != pb[0]: print(name, 'line', i, 'weight differs'); bad += 1; continue
            ea = pa[-1]; eb = pb[-1]
            for pr in problems(ea, eb):
                if ea == eb and not re.search('[A-Za-z]', ea): continue
                print(name, 'line', i, pr); bad += 1
    keys_en = [l for l in en_lines if l.startswith('#')]; keys_vi = [l for l in out_lines if l.startswith('#')]
    assert keys_en == keys_vi
    report.append((name, len(en_lines), len(keys_en), sum(1 for l in out_lines if l and not l.startswith('#') and not l.startswith('//')), bad))

# ui csv
hdr = st['ui']['header']; rows = st['ui']['rows']
lines = ['KEY,VI']
badu = 0; n_ui = 0
for r in rows:
    en = r[1] if len(r) > 1 else ''
    vi = vi_of(en)
    for pr in problems(en, vi):
        if en == vi and not re.search('[A-Za-z]', en): continue
        print('ui', r[0], pr); badu += 1
    lines.append('%s,"%s"' % (r[0], vi.replace('"', '""')))
    n_ui += 1
open(os.path.join(OUT, 'ui.csv'), 'wb').write(('\r\n'.join(lines)).encode('utf-8'))
report.append(('ui', len(lines), len(rows), n_ui, badu))
print('missing translations (fell back to English):', missing)
print('file, lines, keys, text entries, markup/structure differences')
for r in report: print(r)
tot_bad = sum(r[4] for r in report)
print('TOTAL differences:', tot_bad)
