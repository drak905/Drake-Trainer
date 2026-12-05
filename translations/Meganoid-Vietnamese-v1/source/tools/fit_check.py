#!/usr/bin/env python3
"""Offline layout check: replays GUI.renderText word wrapping (font 0 / 2) on the Vietnamese strings
and reports strings that need more lines than the call site allows.
Call-site limits come from the CFR source (width 200; 3 lines in intro/animation dialogs; 10 lines in
database pages; short description 24 px = 2 lines at the VI pitch 9)."""
import re, sys, os, unicodedata
sys.stdout.reconfigure(encoding='utf8')
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from merge_tsv import unesc

ADV = {'!': 4, "'": 4, '(': 4, ')': 4, '+': 4, ',': 3, '-': 4, '.': 4, '/': 4, ':': 4, ';': 4, '<': 5, '>': 5, '?': 6, '_': 4, ' ': 3}


def calc_width(text, font):
    t = text.upper()
    fw = 6 if font == 2 else 5
    if font > 1:
        sp = t.count(' ')
        w = (len(t) - sp) * fw + sp * 3
    else:
        w = len(t) * fw
    w += 2 * sum(1 for c in t if c in 'MW')
    if text.find('~') > 0:
        w += 4
    return w


def lines_needed(text, width, font, maxlines=99):
    t = text.upper()
    fw = 6 if font == 2 else 5
    tx = 0
    lines = 1
    i = 0
    n = len(t)
    while i < n:
        w = i
        while w < n - 1 and t[w] != ' ':
            w += 1
        if tx + calc_width(text[i:w], font) > width:
            tx = 0
            lines += 1
        c = t[i]
        if c == '|':
            tx = 0
            lines += 1
        elif c == ' ':
            tx += 3
        elif c in ADV:
            tx += ADV[c]
        elif c in '~}&^':
            i += 1
            tx += 10 if c == '~' else 0
        else:
            tx += fw + (2 if (font != 2 and c in 'MW') else 0)
        i += 1
    return lines


def main():
    pairs = {}
    for line in open(os.path.join(HERE, '..', 'data', 'strings_vi.tsv'), encoding='utf8'):
        if line.startswith('#') or '\t' not in line:
            continue
        en, vi = line.rstrip('\n').split('\t', 1)
        pairs[unesc(en)] = unesc(vi)
    bad = 0
    for en, vi in pairs.items():
        if en.startswith('='):
            continue
        limit = None
        # heuristics by length / shape: long descriptions (database) and dialogs
        if len(en) > 60:
            limit = (200, 10, 0)
        if limit is None:
            continue
        # dialogs (3 lines) are the strings in the animation block
        w, ml, f = limit
        need = lines_needed(vi, w, f)
        need_en = lines_needed(en, w, f)
        if need > ml:
            bad += 1
            print('TOO LONG (%d lines > %d): %s' % (need, ml, vi[:70]))
        elif need > 3 and len(en) < 100 and need_en <= 3:
            print('DIALOG? %d lines (en %d): %s' % (need, need_en, vi[:70]))
    # dialogs: any string with <=3 English lines must stay <=3
    for en, vi in pairs.items():
        if en.startswith('=') or len(en) > 100 or len(en) < 25:
            continue
        a, b = lines_needed(en, 200, 0), lines_needed(vi, 200, 0)
        if a <= 3 < b:
            print('3-LINE LIMIT: en %d -> vi %d lines: %s' % (a, b, vi[:70]))
            bad += 1
    print('checked', len(pairs), 'bad', bad)


if __name__ == '__main__':
    main()
