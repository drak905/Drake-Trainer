"""Apply the VI payload to a scratch copy (python reference of what Install.ps1 does).
usage: apply_scratch.py <gamedir> <fontdir> <pct> [--exe]"""
import sys, os, shutil, hashlib
gd, fontdir, pct = sys.argv[1:4]
use_exe = '--exe' in sys.argv
T = os.path.join(gd, 'Data', 'Textures'); L = os.path.join(gd, 'Data', 'Localization')
VW = 70406882
def keep(p):
    if not os.path.exists(p + '.VANILLA'): shutil.copy2(p, p + '.VANILLA')
for f in ['fontmain.fnt', 'fonthud.fnt', 'fontkid.fnt', 'alltex.wad.wix']:
    keep(os.path.join(T, f))
keep(os.path.join(L, 'italian.pct'))
wad = os.path.join(T, 'alltex.wad')
size = os.path.getsize(wad)
assert size in (VW,), size
wix = open(os.path.join(T, 'alltex.wad.wix.VANILLA'), 'rb').read().decode('latin-1')
with open(wad, 'ab') as w:
    for n in ['fontmain', 'fonthud', 'fontkid']:
        data = open(os.path.join(fontdir, n + '_0.dds'), 'rb').read()
        off = w.tell()
        old = {'fontmain': '17542037 131200', 'fonthud': '17673237 131200', 'fontkid': '17804437 65664'}[n]
        line_old = f'{n}_0.dds {old}'
        assert line_old in wix
        wix = wix.replace(line_old, f'{n}_0.dds {off} {len(data)}')
        w.write(data)
        shutil.copy2(os.path.join(fontdir, n + '.fnt'), os.path.join(T, n + '.fnt'))
open(os.path.join(T, 'alltex.wad.wix'), 'wb').write(wix.encode('latin-1'))
shutil.copy2(pct, os.path.join(L, 'italian.pct'))
if use_exe:
    sys.path.insert(0, os.path.dirname(__file__))
    import patch_exe
    ex = os.path.join(gd, 'Spelunky.exe')
    if not os.path.exists(ex + '.VANILLA'): shutil.copy2(ex, ex + '.VANILLA')
    out, va = patch_exe.build(open(ex + '.VANILLA', 'rb').read())
    open(ex, 'wb').write(out)
print('applied; wad', os.path.getsize(wad))
