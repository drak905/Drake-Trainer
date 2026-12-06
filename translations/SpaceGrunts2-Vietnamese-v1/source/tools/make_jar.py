#!/usr/bin/env python3
"""Build SpaceGrunts2VI.jar: patched GUI (+inner), Local, ViText, locals/sg2vi.properties, strings_vi.tsv, 4 TTF fonts.
usage: make_jar.py <out.jar>   (inputs from vi/build and vi/data; no trainer classes ever)"""
import sys, os, zipfile
HERE = os.path.dirname(os.path.abspath(__file__))
VI = os.path.join(HERE, '..')
out = sys.argv[1]
cls = os.path.join(VI, 'build', 'classes')
files = []
for root, _, names in os.walk(cls):
    for n in sorted(names):
        p = os.path.join(root, n)
        files.append((os.path.relpath(p, cls).replace(os.sep, '/'), p))
files.sort()
files += [
    ('locals/sg2vi.properties', os.path.join(VI, 'data', 'sg2vi.properties')),
    ('strings_vi.tsv', os.path.join(VI, 'data', 'strings_vi.tsv')),
]
for f in ('cyrillic.ttf', 'GravityRegular5.ttf', 'GravityBold8.ttf', 'piXelize.ttf'):
    files.append((f, os.path.join(VI, 'build', 'fonts', f)))
with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
    z.writestr(zipfile.ZipInfo('META-INF/MANIFEST.MF', (2026, 12, 6, 0, 0, 0)), 'Manifest-Version: 1.0\r\nCreated-By: Space Grunts 2 Vietnamese pack\r\n\r\n')
    for name, path in files:
        zi = zipfile.ZipInfo(name, (2026, 12, 6, 0, 0, 0))
        zi.compress_type = zipfile.ZIP_DEFLATED
        z.writestr(zi, open(path, 'rb').read())
print('wrote', out, os.path.getsize(out), len(files), 'entries')
