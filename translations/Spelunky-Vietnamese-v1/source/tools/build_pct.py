"""Build the Vietnamese italian.pct (UTF-8, no BOM) from data/tr_*.tsv. Line endings are taken from the game's italian.pct."""
import sys, glob, os, unicodedata
from pct import *
V = r'E:\002.Github\043.ReverseEngine\artifacts\spelunky\vi'
out = sys.argv[1] if len(sys.argv) > 1 else rf'{V}\build\italian.pct'
en, _, _ = parse(open(rf'{LOC}\strings.pct', 'rb').read(), 'latin-1')
it, _, _ = parse(open(rf'{V}\build\italian.pct.VANILLA' if os.path.exists(rf'{V}\build\italian.pct.VANILLA') else rf'{LOC}\italian.pct', 'rb').read(), 'latin-1')
tr = {}
for f in sorted(glob.glob(rf'{V}\data\tr_*.tsv')):
    for l in open(f, encoding='utf-8'):
        l = l.rstrip('\n')
        if l:
            i, t = l.split('\t', 1); tr[int(i)] = unicodedata.normalize('NFC', t)
recs = []
for i, (e, t) in enumerate(zip(en, it)):
    assert e['key'] == t['key'], (i, e['key'], t['key'])
    text = tr.get(i, e['text'])
    recs.append(dict(key=e['key'], keol=t['keol'], text=text, teol=t['teol']))
data = write(recs, '', 'utf-8')
open(out, 'wb').write(data)
print(len(recs), 'records,', len(tr), 'translated, bytes', len(data))
