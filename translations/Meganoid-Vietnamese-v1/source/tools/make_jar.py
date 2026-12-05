#!/usr/bin/env python3
"""Build MeganoidVI.jar: patched GUI (+inner), ViText, extended uipcfont.png, strings_vi.tsv.
usage: make_jar.py <tsv> <out.jar>"""
import sys, os, zipfile
HERE = os.path.dirname(os.path.abspath(__file__))
VI = os.path.join(HERE, '..')
tsv = sys.argv[1]
out = sys.argv[2]
files = [
    ('com/orangepixel/utils/GUI.class', os.path.join(VI, 'build', 'classes', 'com', 'orangepixel', 'utils', 'GUI.class')),
    ('com/orangepixel/utils/GUI$1.class', os.path.join(VI, 'build', 'classes', 'com', 'orangepixel', 'utils', 'GUI$1.class')),
    ('com/orangepixel/utils/ViText.class', os.path.join(VI, 'build', 'classes', 'com', 'orangepixel', 'utils', 'ViText.class')),
    ('uipcfont.png', os.path.join(VI, 'build', 'uipcfont.png')),
    ('strings_vi.tsv', tsv),
]
with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
    z.writestr(zipfile.ZipInfo('META-INF/MANIFEST.MF', (2026, 12, 6, 0, 0, 0)), 'Manifest-Version: 1.0\r\nCreated-By: Meganoid Vietnamese pack\r\n\r\n')
    for name, path in files:
        zi = zipfile.ZipInfo(name, (2026, 12, 6, 0, 0, 0))
        zi.compress_type = zipfile.ZIP_DEFLATED
        z.writestr(zi, open(path, 'rb').read())
print('wrote', out, os.path.getsize(out))
