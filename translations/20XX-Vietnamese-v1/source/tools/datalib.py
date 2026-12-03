import os, re
D = r'E:\EpicGames\TwentyXX\data'
FILES = ['c', 'e', 'i', 'l', 'm', 'od', 'opt', 'ph', 'sk', 'sku', 'sns', 'tip']
# column index of Italian (0-based) and number of columns per file, from the headers
# c: full,itemfullname,itemshortdesc,itemlongdesc + 9 languages x3 ; it = 3 + 5*3 .. 
IT_COLS = {
    'c': [16, 17, 18],
    'l': [6], 'm': [6], 'od': [6], 'opt': [6], 'ph': [6], 'sk': [6], 'sns': [6],
    'sku': [11, 12],
    'tip': [5],
}
EN_COLS = {
    'c': [1, 2, 3], 'l': [1], 'm': [1], 'od': [1], 'opt': [1], 'ph': [1], 'sk': [1], 'sns': [1],
    'sku': [1, 2], 'tip': [0],
}
NCOLS = {'c': 31, 'l': 11, 'm': 11, 'od': 11, 'opt': 11, 'ph': 11, 'sk': 11, 'sns': 11, 'sku': 21, 'tip': 10}


def read(name, base=D):
    b = open(os.path.join(base, name + '.bin'), 'rb').read()
    return b


def parse(b):
    t = b.decode('utf-8')
    eol = '\r\n' if '\r\n' in t else '\n'
    trailing = t.endswith(eol)
    lines = t.split(eol)
    if trailing:
        lines = lines[:-1]
    rows = [ln.split('|') for ln in lines]
    return rows, eol, trailing


def unparse(rows, eol, trailing):
    t = eol.join('|'.join(r) for r in rows) + (eol if trailing else '')
    return t.encode('utf-8')


if __name__ == '__main__':
    for n in FILES:
        b = read(n)
        rows, eol, tr = parse(b)
        ok = unparse(rows, eol, tr) == b
        from collections import Counter
        cc = Counter(len(r) for r in rows)
        bare_lf = b.count(b'\n') - b.count(b'\r\n')
        bare_cr = b.count(b'\r') - b.count(b'\r\n')
        print(n, 'rows', len(rows), 'eol', repr(eol), 'trail', tr, 'roundtrip', ok, 'colcounts', dict(cc), 'bareLF', bare_lf, 'bareCR', bare_cr, 'BOM', b[:3] == b'\xef\xbb\xbf')
