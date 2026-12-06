#!/usr/bin/env python3
"""Bundle helper for sg2.properties.
  split   : write work/bundle_en.tsv (key<TAB>raw value, values keep their \\n escapes) and work/chunks/bNN.tsv (key<TAB>en)
  merge   : read data/bundle_vi/*.tsv (key<TAB>vi) -> data/sg2vi.properties (keys in original order, English for empty/missing)
  check   : parity check of data/bundle_vi vs English: [TAG] sequence, \\n count, empty values stay empty
"""
import os, re, sys, glob, unicodedata
HERE = os.path.dirname(os.path.abspath(__file__))
VI = os.path.join(HERE, '..')
SRC = os.path.join(VI, '..', '_scratch', 'jar', 'locals', 'sg2.properties')
WORK = os.path.join(VI, 'work')
DATA = os.path.join(VI, 'data')

def read_props():
    items = []  # (key, raw) ; None key = verbatim line (blank / comment)
    for line in open(SRC, encoding='utf-8').read().split('\n'):
        line = line.rstrip('\r')
        if not line.strip() or line.lstrip().startswith('#') or '=' not in line:
            items.append((None, line))
            continue
        k, v = line.split('=', 1)
        items.append((k.strip(), v))
    return items

TAG = re.compile(r'\[[A-Za-z]*\]')

def split():
    items = read_props()
    os.makedirs(os.path.join(WORK, 'chunks'), exist_ok=True)
    with open(os.path.join(WORK, 'bundle_en.tsv'), 'w', encoding='utf-8', newline='\n') as f:
        for k, v in items:
            if k:
                f.write(k + '\t' + v + '\n')
    todo = [(k, v) for k, v in items if k and v.strip()]
    n = 0
    for i in range(0, len(todo), 60):
        n += 1
        with open(os.path.join(WORK, 'chunks', 'b%02d.tsv' % n), 'w', encoding='utf-8', newline='\n') as f:
            for k, v in todo[i:i + 60]:
                f.write(k + '\t' + v + '\n')
    print('keys', len([1 for k, v in items if k]), 'to translate', len(todo), 'chunks', n)

def load_vi():
    vi = {}
    for p in sorted(glob.glob(os.path.join(DATA, 'bundle_vi', '*.tsv'))):
        for ln, line in enumerate(open(p, encoding='utf-8').read().split('\n'), 1):
            if not line.strip():
                continue
            k, _, v = line.partition('\t')
            vi[k] = unicodedata.normalize('NFC', v)
    return vi

def check(vi=None):
    items = read_props()
    vi = vi or load_vi()
    err = 0
    miss = 0
    for k, v in items:
        if not k or not v.strip():
            continue
        t = vi.get(k)
        if t is None:
            miss += 1
            continue
        if TAG.findall(v) != TAG.findall(t):
            print('TAG', k, TAG.findall(v), TAG.findall(t)); err += 1
        if v.count('\\n') != t.count('\\n'):
            print('NL', k, v.count('\\n'), t.count('\\n')); err += 1
        if t.strip() == '':
            print('EMPTY', k); err += 1
    print('missing', miss, 'errors', err)
    return err, miss

def merge():
    items = read_props()
    vi = load_vi()
    out = []
    for k, v in items:
        if k is None:
            out.append(v)
        else:
            t = vi.get(k) if v.strip() else v
            out.append(k + '=' + (t if t is not None else v))
    os.makedirs(DATA, exist_ok=True)
    with open(os.path.join(DATA, 'sg2vi.properties'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out))
    print('wrote sg2vi.properties', len(out), 'lines')

if __name__ == '__main__':
    {'split': split, 'merge': merge, 'check': check}[sys.argv[1]]()
