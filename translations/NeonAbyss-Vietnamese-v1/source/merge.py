import json, glob, re, sys, os
sys.path.insert(0, os.path.dirname(__file__))
from validate_chunk import check
V = r'E:\002.Github\043.ReverseEngine\artifacts\neonabyss\vi'
T = json.load(open(V + r'\i2_terms.json', encoding='utf-8'))
units = json.load(open(V + r'\chunks\_all_units.json', encoding='utf-8'))
byid = {u['id']: u for u in units}
vi_by_en = {}
files = sorted(glob.glob(V + r'\chunks\out\*.json'))
for f in files:
    for k, v in json.load(open(f, encoding='utf-8')).items():
        vi_by_en[byid[int(k)]['en']] = v
print('chunk files', len(files), 'translated units', len(vi_by_en), 'of', len(units))
extra = {'UI/continuegame': 'TIẾP TỤC'}
def esc(s): return s.replace('\\', '\\\\').replace('\n', '\\n').replace('\t', '\\t').replace('\r', '\\r')
lines = ['# Neon Abyss Vietnamese: term<TAB>text (\\n \\t \\\\ escaped). Terms missing here fall back to English.']
n = 0; errs = 0; words_vi = 0
for t in T:
    en = t['langs'][3]
    vi = extra.get(t['term']) or vi_by_en.get(en)
    if vi is None: continue
    for e in check(en, vi):
        errs += 1; print('PARITY', t['term'], e)
    lines.append(t['term'] + '\t' + esc(vi)); n += 1
    words_vi += len(vi.split())
out = V + r'\vi.txt'
open(out, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines) + '\n')
print('terms written', n, 'parity errors', errs, 'vi words', words_vi, '->', out)
# untranslated terms with english letters
miss = [t['term'] for t in T if t['type'] in (0, 7) and re.search(r'[A-Za-z]', t['langs'][3]) and t['term'] not in extra and t['langs'][3] not in vi_by_en and t['term'].split('/')[0] not in ('DualShock4', 'Joystick', 'SwitchPro')]
print('english terms left untranslated:', len(miss), miss[:20])
