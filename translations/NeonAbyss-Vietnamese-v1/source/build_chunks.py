import json, re, os, collections
V = r'E:\002.Github\043.ReverseEngine\artifacts\neonabyss\vi'
T = json.load(open(V + r'\i2_terms.json', encoding='utf-8'))
SKIP_CATS = {'DualShock4', 'Joystick', 'SwitchPro'}   # device button names stay as they are
units = collections.OrderedDict()   # en text -> list of terms
for t in T:
    if t['type'] not in (0, 7): continue
    cat = t['term'].split('/')[0]
    if cat in SKIP_CATS: continue
    en = t['langs'][3]
    if not re.search(r'[A-Za-z]', en): continue
    units.setdefault(en, []).append(t['term'])
print('distinct english texts', len(units), 'terms', sum(len(v) for v in units.values()))
os.makedirs(V + r'\chunks', exist_ok=True)
items = []
for i, (en, terms) in enumerate(units.items()):
    items.append({'id': i, 'en': en, 'terms': terms[:3]})
short = [x for x in items if len(x['en'].split()) <= 6 and '\n' not in x['en'] and len(x['en']) <= 60]
long_ = [x for x in items if x not in short]
print('short', len(short), 'long', len(long_), 'long words', sum(len(x['en'].split()) for x in long_))
def write(prefix, L, size_words):
    n = 0; cur = []; w = 0
    def flush():
        nonlocal n, cur, w
        if cur:
            json.dump(cur, open(V + r'\chunks\%s_%02d.json' % (prefix, n), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)
            n += 1; cur = []; w = 0
    for x in L:
        cur.append({'id': x['id'], 'term': x['terms'][0], 'en': x['en']}); w += max(1, len(x['en'].split()))
        if w >= size_words: flush()
    flush()
    return n
na = write('A', short, 450)
nb = write('B', long_, 1100)
print('chunks A', na, 'B', nb)
json.dump(items, open(V + r'\chunks\_all_units.json', 'w', encoding='utf-8'), ensure_ascii=False)
