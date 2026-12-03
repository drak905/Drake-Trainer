"""Parse the 5 txt files + ui CSV into units, dedup by text, write chunks for translation.
Outputs: work/units.json (structure), work/chunks/cNN.json (input), work/glossary.md is hand-written."""
import os, re, json, sys
ROOT = r'E:\002.Github\043.ReverseEngine\etg-vi'
EN = os.path.join(ROOT, 'en')
W = os.path.join(ROOT, 'work')
os.makedirs(os.path.join(W, 'chunks'), exist_ok=True)
FILES = [
 ('core', 'strings__english.txt'),
 ('items', 'strings__english_items__items.txt'),
 ('enemies', 'strings__english_items__enemies.txt'),
 ('synergies', 'strings__english_items__synergies.txt'),
 ('intro', 'strings__english_items__intro.txt'),
]

def parse_txt(name, fn):
    raw = open(os.path.join(EN, fn), 'rb').read().decode('utf-8')
    lines = raw.split('\r\n')
    units = []   # (line_index, key, prefix, text)
    key = None
    for i, l in enumerate(lines):
        if l.startswith('//') or l == '': continue
        if l.startswith('#'): key = l; continue
        a = l.split('|')
        if len(a) == 1: pre, txt = '', a[0]
        else: pre, txt = a[0] + '|', a[1]
        units.append((i, key, pre, txt))
    return lines, units

def parse_csv(text):
    """same rules as dfLanguageManager.parseLine; returns list of rows"""
    text = text.replace('\r\n', '\n').strip()
    rows = []; i = 0; n = len(text)
    while i < n:
        vals = []; sb = []; q = False
        while i < n:
            c = text[i]
            if c == '"':
                if not q: q = True
                elif i + 1 < n and text[i + 1] == '"': i += 1; sb.append('"')
                else: q = False
                i += 1; continue
            if c == ',':
                if q: sb.append(c); i += 1; continue
                vals.append(''.join(sb)); sb = []; i += 1; continue
            if c == '\n':
                if q: sb.append(c); i += 1; continue
                i += 1; break
            sb.append(c); i += 1
        if sb: vals.append(''.join(sb))
        rows.append(vals)
    return rows

structure = {}
order = []   # (file, idx, key, text)
for name, fn in FILES:
    lines, units = parse_txt(name, fn)
    structure[name] = {'nlines': len(lines), 'units': units}
    for (i, k, pre, t) in units: order.append((name, i, k, t))
ui = parse_csv(open(os.path.join(EN, 'strings__english_items__ui.txt'), 'rb').read().decode('utf-8'))
hdr = ui[0]
uirows = [r for r in ui[1:] if r]
structure['ui'] = {'header': hdr, 'rows': uirows}
for ri, r in enumerate(uirows):
    order.append(('ui', ri, r[0], r[1] if len(r) > 1 else ''))

# dedup by text (skip empty / whitespace-only / pure non-letter)
uniq = {}      # text -> id
ulist = []     # [{id, keys[], en}]
def translatable(t):
    return re.search(r'[A-Za-z]', re.sub(r'%[A-Z0-9_]+|\{[a-z]*\}|\[[^\]]*\]', '', t)) is not None
skipped = 0
for (f, i, k, t) in order:
    if not translatable(t): skipped += 1; continue
    if t not in uniq:
        uniq[t] = len(ulist)
        ulist.append({'id': len(ulist), 'keys': [k], 'en': t})
    else:
        ks = ulist[uniq[t]]['keys']
        if len(ks) < 2 and k not in ks: ks.append(k)
json.dump({'structure': structure, 'uniq': ulist}, open(os.path.join(W, 'units.json'), 'w', encoding='utf-8'), ensure_ascii=False)
tot_words = sum(len(u['en'].split()) for u in ulist)
print('units total', len(order), 'skipped(no letters)', skipped, 'unique texts', len(ulist), 'unique words', tot_words)

# chunk by word budget, in order
BUD = 900
chunks = []; cur = []; w = 0
for u in ulist:
    wc = len(u['en'].split()) + 3
    if cur and (w + wc > BUD or len(cur) >= 160):
        chunks.append(cur); cur = []; w = 0
    cur.append(u); w += wc
if cur: chunks.append(cur)
for ci, ch in enumerate(chunks):
    out = [{'id': u['id'], 'key': u['keys'][0], 'en': u['en']} for u in ch]
    json.dump(out, open(os.path.join(W, 'chunks', 'c%02d.json' % ci), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)
print('chunks', len(chunks))
