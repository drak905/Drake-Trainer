"""Build the Vietnamese misc.dat for Guacamelee! 2 (Epic).

Vietnamese replaces the (empty, not enabled) ChineseTraditional language slot, id 7.  The header column name stays
"ChineseTraditional" because the engine matches column names against its own language-name table.

usage: python build_vi.py <vanilla misc.dat> <out misc.dat> [--no-fonts]
"""
import glob
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import arc
import fontgen
import gfont
import graft
import langio

DATA = os.environ.get('G2_VI_DATA', os.path.join(HERE, 'data'))
CHUNKS = os.path.join(DATA, 'chunks')
COL = 'ChineseTraditional'
VI_NAME = 'Tiếng Việt'


def load_translations():
    tr = dict(json.load(open(os.path.join(DATA, 'reuse.json'), encoding='utf-8')))
    idx = json.load(open(os.path.join(CHUNKS, '_index.json'), encoding='utf-8'))
    for f in sorted(glob.glob(os.path.join(CHUNKS, 'chunk_*.out.json'))):
        for d in json.load(open(f, encoding='utf-8')):
            tr[idx[str(d['id'])]] = d['vi']
    ov = os.path.join(DATA, 'overrides.json')      # G2-specific fixes, applied last
    if os.path.exists(ov):
        tr.update(json.load(open(ov, encoding='utf-8')))
    return tr


def decode_lang(raw):
    if raw[:2] == b'\xff\xfe':
        return langio.decode(raw)[0]
    return raw.decode('cp1252')          # langCostumes.txt ships as ANSI


def convert_lang(raw, tr, stats, used):
    t = decode_lang(raw)
    rows = langio.parse(t)
    hdr = [x[2] for x in rows[0]]
    ei = hdr.index('English')
    if COL in hdr:
        col = hdr.index(COL)
    else:
        col = len(hdr)           # langDemo / langMSE3: no Chinese columns, append
    values = {}
    for ri, r in enumerate(rows):
        if ri == 0 or len(r) == 0:
            continue
        en = r[ei][2] if len(r) > ei else ''
        key = r[0][2]
        if key == 'ChineseTraditionalLang':
            values[ri] = VI_NAME
            continue
        if not en.strip():
            if len(r) > col and r[col][2]:
                values[ri] = ''          # old Chinese text must not survive
            continue
        raw_en = t[r[ei][0]:r[ei][1]]
        alt = raw_en[1:-1].replace('""', '"') if (len(raw_en) > 1 and raw_en[0] == '"' and raw_en[-1] == '"') else raw_en
        if en in tr:
            values[ri] = tr[en]
            stats['translated'] += 1
        elif alt in tr:
            values[ri] = tr[alt]
            stats['translated'] += 1
        else:
            values[ri] = en          # IDs, names: keep the English text
            stats['copied'] += 1
        used.update(values[ri])
    if col == len(hdr):
        values[0] = COL
    out = langio.set_column(t, rows, col, values, header_name=COL if col == len(hdr) else None)
    # the language-list label must read "Tiếng Việt" whatever language is active: set every language column of that row
    rows2 = langio.parse(out)
    for ri, r in enumerate(rows2):
        if ri and r and r[0][2] == 'ChineseTraditionalLang':
            for k in range(ei, len(r)):
                if r[k][2] != VI_NAME:
                    out = langio.set_column(out, langio.parse(out), k, {ri: VI_NAME})
    return out


def build(src, dst, fonts=True):
    a = arc.Arc(src)
    tr = load_translations()
    stats = dict(translated=0, copied=0, fonts=0, glyphs=0)
    used = set(VI_NAME)
    entries = []
    latin_ext = {}
    if fonts:       # extended latin fonts first: other scripts borrow the glyphs of the language-list label from them
        for i, name in enumerate(a.fullnames):
            n = name.strip('\0')
            if re.match(r'fonts\\.*\.latin\.fnt$', n.lower()):
                latin_ext[n.lower()] = fontgen.extend_font(a.data(i))[0]
    for i, name in enumerate(a.fullnames):
        raw = a.raw(i)
        low = name.strip('\0').lower()
        if re.match(r'misc\\lang(?!list).*\.txt$', low):
            text = convert_lang(a.data(i), tr, stats, used)
            raw = arc.write_stream(langio.encode(text, True))
        elif low == 'misc\\platformregioninfo.ini':
            s = a.data(i).decode('latin1')
            old = 'EnableLanguages English French Italian German Spanish Portuguese Russian Korean ChineseSimplified'
            assert old in s
            s = s.replace(old, old + ' ChineseTraditional')
            raw = arc.write_stream(s.encode('latin1'))
        elif fonts and re.match(r'fonts\\.*\.latin\.fnt$', low):
            newdata = latin_ext[low]
            stats['fonts'] += 1
            stats['glyphs'] += 106
            raw = arc.write_stream(newdata)
        elif fonts and re.match(r'fonts\\.*\.(cyrillic|chinese|korean)\.fnt$', low):
            sib = re.sub(r'\.(cyrillic|chinese|korean)\.fnt$', '.latin.fnt', low)
            newdata, n = graft.graft(a.data(i), latin_ext[sib], VI_NAME)
            stats['grafted'] = stats.get('grafted', 0) + n
            raw = arc.write_stream(newdata)
        entries.append((name.strip('\0'), raw))
    arc.build_archive(dst, entries, a.unk)
    stats['chars_used'] = ''.join(sorted(used))
    return stats


if __name__ == '__main__':
    src, dst = sys.argv[1:3]
    st = build(src, dst, fonts='--no-fonts' not in sys.argv)
    chars = st.pop('chars_used')
    print(st)
    open(os.path.join(HERE, 'data', 'chars_used.txt'), 'w', encoding='utf-8').write(chars)
