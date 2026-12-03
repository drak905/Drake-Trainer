"""Merge tr/chunk*_vi.json into the overlay CSV (lang_04_sv.csv slot).
Usage: python build_overlay.py <out.csv>"""
import csv, json, sys

ROOT = r'E:\002.Github\043.ReverseEngine\artifacts\wbdt\vi'
SV = r'E:\002.Github\043.ReverseEngine\game-backup\wbdt\lang_04_sv.csv.VANILLA'

vi = {}
for i in range(1, 5):
    vi.update(json.load(open(r'%s\tr\chunk%d_vi.json' % (ROOT, i), encoding='utf-8')))
# manual fixes applied after review (key -> text), if any
try:
    vi.update(json.load(open(ROOT + r'\tr\fixes_vi.json', encoding='utf-8')))
except FileNotFoundError:
    pass

head = {
    'language_name': 'Tiếng Việt',
    'language_name_lowercase': 'tiếng việt',
    'language_name_english': 'Vietnamese',
    'language_code': 'vi-VN',
    'language_font_main_regular': 'DragonVietSans-Regular.ttf',
    'language_font_main_medium': 'DragonVietSans-SemiBold.ttf',
}
order = [r[2] for r in csv.reader(open(SV, encoding='utf-8', newline=''))]
keys = [k for k in order if not k.startswith('language_')]
missing = [k for k in keys if k not in vi]
assert not missing, missing
with open(sys.argv[1], 'w', encoding='utf-8', newline='') as f:
    w = csv.writer(f, lineterminator='\r\n')
    for k, v in head.items():
        w.writerow(['', '', k, '', v])
    for k in keys:
        w.writerow(['', '', k, '', vi[k]])
print('wrote', sys.argv[1], len(head) + len(keys), 'rows')
