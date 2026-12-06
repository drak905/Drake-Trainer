#!/usr/bin/env python3
"""Offline wrap check for the 5 px card text (itemInfo, width 70 px, font GravityRegular5 -> Tiny5 at 1 px per design pixel).
Counts wrapped lines of the Vietnamese text and of the English original and flags cards that need more than MAXLINES lines.
usage: fit_check.py"""
import os, re
from fontTools.ttLib import TTFont
HERE = os.path.dirname(os.path.abspath(__file__))
VI = os.path.join(HERE, '..')
WIDTH = 70
MAXLINES = 7   # card text area: about 43 px high, line step 7 -> 6; 7 lines overflows by a few px


def widths(path, scale):
    f = TTFont(path)
    cm = f.getBestCmap()
    hm = f['hmtx']
    return lambda ch: (hm[cm[ord(ch)]][0] * scale if ord(ch) in cm else 0)


vi_w = widths(os.path.join(VI, 'build', 'fonts', 'GravityRegular5.ttf'), 5.0 / 640)
en_w = widths(os.path.join(VI, '..', '_scratch', 'jar', 'GravityRegular5.ttf'), 5.0 / 1024)
TAG = re.compile(r'\[[A-Za-z]*\]')


def lines(text, w):
    n = 0
    for para in text.replace('\\n', '\n').split('\n'):
        para = TAG.sub('', para)
        cur = 0.0
        n += 1
        for word in para.split(' '):
            ww = sum(w(c) for c in word)
            sp = w(' ')
            if cur > 0 and cur + sp + ww > WIDTH:
                n += 1
                cur = ww
            else:
                cur = cur + (sp if cur > 0 else 0) + ww
    return n


def load(p):
    d = {}
    for line in open(p, encoding='utf-8').read().split('\n'):
        if '\t' in line:
            k, v = line.split('\t', 1)
            d[k] = v
    return d


en = load(os.path.join(VI, 'work', 'bundle_en.tsv'))
vi = {}
for f in sorted(os.listdir(os.path.join(VI, 'data', 'bundle_vi'))):
    vi.update(load(os.path.join(VI, 'data', 'bundle_vi', f)))
bad = 0
worst = []
for k, v in vi.items():
    if not k.startswith('itemInfo'):
        continue
    a, b = lines(en[k], en_w), lines(v, vi_w)
    worst.append((b, a, k))
    if b > MAXLINES:
        bad += 1
        print('LONG', k, 'en', a, 'vi', b, v)
worst.sort(reverse=True)
print('itemInfo count', len(worst), 'over', MAXLINES, '=', bad, 'worst', worst[:6])
