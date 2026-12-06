#!/usr/bin/env python3
"""Offline layout check: replays the patched GUI.renderText word wrap (exact widths, advance 4 / 6)
on the Vietnamese strings and compares with the call-site limits (width, max lines) taken from the
CFR source.  Reports strings that need more lines than allowed, and lines that are wider than the screen."""
import re, sys, os
sys.stdout.reconfigure(encoding='utf8')
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from merge_tsv import unesc

SCREEN = 427  # Render.width at 1280x720 (3x)


def adv(c, font):
    if c == ' ':
        return 3
    if c.isalnum():
        return 6 if font == 2 else 4
    return 5 if c == '?' else 3


def word_w(t, i, font):
    w, k = 0, i
    while k < len(t) and t[k] not in ' |':
        if t[k] == '~':
            w += 10; k += 2; continue
        w += adv(t[k], font); k += 1
    return w


def lines_needed(text, width, font, vi=True):
    t = text.upper()
    tx = 0; lines = 1; i = 0; maxx = 0
    while i < len(t):
        c = t[i]
        if vi:
            wrap = tx > 0 and tx + word_w(t, i, font) > width
        else:
            k = i
            while k < len(t) - 1 and t[k] != ' ':
                k += 1
            wrap = tx + (k - i) * 5 > width
        if wrap:
            tx = 0; lines += 1
        if c == '|':
            tx = 0; lines += 1
        elif c == '~':
            tx += 10; i += 1
        else:
            tx += adv(c, font) + (1 if (c in 'MW' and font != 2 and not vi) else 0)
        maxx = max(maxx, tx)
        i += 1
    return lines, maxx


GROUPS = [  # (first id, last id, width, max lines, font, name)
    (1, 7, 154, 4, 0, 'tutorial keyboard'), (8, 11, 154, 4, 0, 'tutorial gamepad'),
    (12, 14, 154, 4, 0, 'tutorial mouse'), (15, 18, 154, 4, 0, 'tutorial touch'),
    (19, 47, 158, 6, 0, 'story card'), (48, 62, 154, 8, 0, 'story card full'),
    (112, 146, 158, 3, 0, 'monster card'), (255, 260, 158, 3, 0, 'weapon info'),
    (277, 282, 120, 8, 0, 'character description'), (434, 434, 200, 4, 0, 'reset text'),
    (435, 435, 142, 4, 0, 'reset sure'), (438, 438, 158, 6, 0, 'trade'), (441, 441, 158, 6, 0, 'trade full'),
]
ONE_LINE = [(147, 230, 'item/weapon name+desc'), (231, 251, 'event'), (283, 310, 'animation'), (338, 433, 'ui caption')]
ONE_LINE_MAX = {  # id -> max pixels (button boxes etc.)
}
BUTTONS = {  # caption -> max width px (29 px buttons, tx+3..8 offset)
    's0338': 26, 's0358': 26, 's0372': 26, 's0378': 21, 's0379': 21, 's0387': 26, 's0401': 21, 's0402': 26,
    's0415': 26, 's0430': 24, 's0437': 26, 's0492': 24, 's0493': 24,
}


def main():
    cand = {}
    for l in open(os.path.join(HERE, '..', 'work', 'candidates.tsv'), encoding='utf-8-sig'):
        i, c, en = l.rstrip('\n').split('\t', 2)
        cand[i] = unesc(en)
    vi = {}
    import glob
    for f in sorted(glob.glob(os.path.join(HERE, '..', 'data', 'tr_*.tsv'))):
        for l in open(f, encoding='utf-8-sig'):
            l = l.rstrip('\n')
            if not l or l.startswith('#') or '\t' not in l:
                continue
            a, b = l.split('\t', 1)
            if re.fullmatch(r's\d{4}', a):
                vi[a] = b
    bad = 0
    for a, b, w, ml, font, name in GROUPS:
        for n in range(a, b + 1):
            k = 's%04d' % n
            if k not in vi:
                continue
            ln, _ = lines_needed(vi[k], w, font)
            le, _ = lines_needed(cand[k], w, font, vi=False)
            if ln > ml:
                bad += 1
                print('TOO LONG %s %s: %d lines > %d (en %d): %s' % (k, name, ln, ml, le, vi[k][:60]))
            elif ln > le:
                print('  note  %s %s: %d lines (en %d, limit %d)' % (k, name, ln, le, ml))
    for a, b, name in ONE_LINE:
        for n in range(a, b + 1):
            k = 's%04d' % n
            if k not in vi:
                continue
            ln, mx = lines_needed(vi[k], 99999, 0)
            if mx > 300:
                bad += 1
                print('WIDE %s %s: %d px: %s' % (k, name, mx, vi[k]))
    for k, lim in BUTTONS.items():
        if k in vi:
            _, mx = lines_needed(vi[k], 99999, 0)
            if mx > lim:
                bad += 1
                print('BUTTON %s: %d px > %d: %s' % (k, mx, lim, vi[k]))
    print('checked', len(vi), 'bad', bad)
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
