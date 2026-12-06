"""Parse / write Spelunky .pct (key line, text line, repeated). Keeps exact line endings."""
import re, sys

LOC = r'E:\GOGGalaxy\Spelunky\Data\Localization'

def parse(raw, enc):
    txt = raw.decode(enc)
    parts = re.split(r'(\r?\n)', txt)  # text, eol, text, eol ...
    toks = []
    for i in range(0, len(parts) - 1, 2):
        toks.append((parts[i], parts[i + 1]))
    tail = ''; toks.append((parts[-1], ''))
    recs = []
    for i in range(0, len(toks) - 1, 2):
        recs.append(dict(key=toks[i][0], keol=toks[i][1], text=toks[i + 1][0], teol=toks[i + 1][1]))
    return recs, tail, len(toks)

def write(recs, tail='', enc='utf-8'):
    return ''.join(r['key'] + r['keol'] + r['text'] + r['teol'] for r in recs).__add__(tail).encode(enc)

if __name__ == '__main__':
    for n, enc in [('strings', 'latin-1'), ('french', 'latin-1'), ('italian', 'latin-1'), ('german', 'latin-1'), ('spanish', 'latin-1')]:
        raw = open(rf'{LOC}\{n}.pct', 'rb').read()
        recs, tail, nt = parse(raw, enc)
        ok = write(recs, tail, enc) == raw
        keys = [r['key'] for r in recs]
        print(n, len(recs), 'tokens', nt, 'tail', repr(tail), 'roundtrip', ok,
              'bare-LF text eol', sum(1 for r in recs if r['teol'] == '\n'), 'key eol', {r['keol'] for r in recs})

