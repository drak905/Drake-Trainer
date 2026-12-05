"""Merge work\\out\\cNN.json into vi.tsv (term TAB escaped text) and print the parity / length report.
Usage: python merge.py [out_dir_for_vi.tsv]"""
import json, os, sys, glob, re
sys.path.insert(0, os.path.dirname(__file__))
import check_chunk as cc
ROOT = r'E:\002.Github\043.ReverseEngine\moonlighter-vi'
W = os.path.join(ROOT, 'work')
units = json.load(open(os.path.join(W, 'units.json'), encoding='utf-8'))
tr = {}
for f in sorted(glob.glob(os.path.join(W, 'out', 'c*.json'))):
    for k, v in json.load(open(f, encoding='utf-8')).items(): tr[int(k)] = v
EXTRA = {'LANGUAGE': 'Tiếng Việt'}   # DON'T TRANSLATE row: the name of the language itself

def esc(s): return s.replace('\\', '\\\\').replace('\t', '\\t').replace('\r', '\\r').replace('\n', '\\n')
n_terms = 0; missing = 0; diffs = 0; over = []
lines = ['# Moonlighter Vietnamese: term<TAB>text. Backslash escapes: \\\\ = backslash, \\n newline, \\t tab. Missing term = English.']
for u in units:
    if u['id'] not in tr: missing += 1; continue
    vi = tr[u['id']]; raw = vi
    # the checker forbids real newlines in translations; put back the leading/trailing ones the English has, and the inner one of 3 mobile texts
    if u['en'].startswith('\n') and not vi.startswith('\n'): vi = '\n' + vi
    if u['en'].endswith('\n') and not vi.endswith('\n'): vi = vi + '\n'
    if '\n' in u['en'].strip('\n') and '\n' not in vi: vi = vi.replace('... ', '...\n ', 1)
    pr, _ = cc.problems(u['en'], raw)
    if pr: diffs += 1; print('PROBLEM', u['id'], pr, u['en'][:60])
    o = cc.over_max(u['en'], vi, u['max'], u['per_page'])
    if o: over.append((u['terms'][0], o, u['max'], len(u['terms'])))
    for t in u['terms']:
        lines.append(t + '\t' + esc(vi)); n_terms += 1
for t, v in EXTRA.items(): lines.append(t + '\t' + esc(v))
outdir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(W, 'merged')
os.makedirs(outdir, exist_ok=True)
open(os.path.join(outdir, 'vi.tsv'), 'w', encoding='utf-8', newline='\n').write('\n'.join(lines) + '\n')
print('units', len(units), 'translated', len(tr), 'missing', missing, 'terms written', n_terms, 'parity problems', diffs, 'over MAX', len(over))
json.dump(over, open(os.path.join(W, 'over_max.json'), 'w', encoding='utf-8'), ensure_ascii=False)
