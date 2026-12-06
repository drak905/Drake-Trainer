"""Build portable-patch\Spelunky-Vietnamese-v1 payload from artifacts\spelunky\vi\build (fonts, italian.pct) + exe patch.
Does not touch install.ps1 / uninstall.ps1 / README (kept in the pack folder)."""
import os, sys, json, hashlib, shutil, zipfile
sys.path.insert(0, os.path.dirname(__file__))
import patch_exe
V = r'E:\002.Github\043.ReverseEngine\artifacts\spelunky\vi'
PACK = r'E:\002.Github\043.ReverseEngine\portable-patch\Spelunky-Vietnamese-v1'
G = r'E:\GOGGalaxy\Spelunky'
HOWTO = sys.argv[1] if len(sys.argv) > 1 else 'and pick the language row that is not English, French, German or Spanish.'
def sha(b): return hashlib.sha256(b).hexdigest().upper()
def shaf(p):
    h = hashlib.sha256()
    with open(p, 'rb') as f:
        for c in iter(lambda: f.read(1 << 22), b''): h.update(c)
    return h.hexdigest().upper()
T = rf'{G}\Data\Textures'
# vanilla originals: the game folder may already have our files, so prefer .VANILLA beside them, else the file itself
def van(p):
    return p + '.VANILLA' if os.path.exists(p + '.VANILLA') else p
ex_van = open(van(rf'{G}\Spelunky.exe'), 'rb').read()
assert sha(ex_van).lower() == patch_exe.VANILLA
ex_new, cave = patch_exe.build(ex_van)
runs = []
i = 0
while i < len(ex_van):
    if ex_van[i] != ex_new[i]:
        j = i
        while j < len(ex_van) and ex_van[j] != ex_new[j]: j += 1
        runs.append(dict(off=i, old=ex_van[i:j].hex(), new=ex_new[i:j].hex())); i = j
    else: i += 1
wix_van = open(van(rf'{T}\alltex.wad.wix'), 'rb').read().decode('latin-1')
wad_van = van(rf'{T}\alltex.wad')
VW = os.path.getsize(wad_van)
os.makedirs(rf'{PACK}\payload', exist_ok=True)
off = VW; h = hashlib.sha256()
with open(wad_van, 'rb') as f:
    for c in iter(lambda: f.read(1 << 22), b''): h.update(c)
vwad = h.hexdigest().upper()
wix = wix_van
for n, old in (('fontmain', '17542037 131200'), ('fonthud', '17673237 131200'), ('fontkid', '17804437 65664')):
    d = open(rf'{V}\build\font\{n}_0.dds', 'rb').read()
    line = f'{n}_0.dds {old}'; assert line in wix
    wix = wix.replace(line, f'{n}_0.dds {off} {len(d)}')
    h.update(d); off += len(d)
    shutil.copy2(rf'{V}\build\font\{n}_0.dds', rf'{PACK}\payload\{n}_0.dds')
    shutil.copy2(rf'{V}\build\font\{n}.fnt', rf'{PACK}\payload\{n}.fnt')
# Vietnamese flag button (hudelements.png, replaces the Italian flag)
d = open(rf'{V}\build\hudelements.png', 'rb').read()
line = 'hudelements.png 0 363598'; assert line in wix
wix = wix.replace(line, f'hudelements.png {off} {len(d)}')
h.update(d); off += len(d)
shutil.copy2(rf'{V}\build\hudelements.png', rf'{PACK}\payload\hudelements.png')
open(rf'{PACK}\payload\alltex.wad.wix', 'wb').write(wix.encode('latin-1'))
shutil.copy2(rf'{V}\build\italian.pct', rf'{PACK}\payload\italian.pct')
P = dict(
    vanilla=dict(exe=sha(ex_van), wix=sha(wix_van.encode('latin-1')), italian=shaf(van(rf'{G}\Data\Localization\italian.pct')), wad=vwad,
                 **{n: shaf(van(rf'{T}\{n}.fnt')) for n in ('fontmain', 'fonthud', 'fontkid')}),
    patched=dict(exe=sha(ex_new), wix=sha(wix.encode('latin-1')), italian=shaf(rf'{PACK}\payload\italian.pct'), wad=h.hexdigest().upper(),
                 **{n: shaf(rf'{PACK}\payload\{n}.fnt') for n in ('fontmain', 'fonthud', 'fontkid')}),
    append=['fontmain_0.dds', 'fonthud_0.dds', 'fontkid_0.dds', 'hudelements.png'], wadVanillaLength=VW, wadFullLength=off, exe=runs, howto=HOWTO)
json.dump(P, open(rf'{PACK}\payload\patch.json', 'w', encoding='utf-8'), indent=1)
open(rf'{V}\..\vi-exe-hash.txt', 'w').write(P['patched']['exe'].lower() + '\n')
print('patched exe', P['patched']['exe'], 'runs', [(r['off'], len(r['old']) // 2) for r in runs], 'wad', VW, '->', off)
# SHA256SUMS + zip
rows = []
for root, _, files in os.walk(PACK):
    for f in files:
        p = os.path.join(root, f); rel = os.path.relpath(p, PACK).replace('\\', '/')
        if rel in ('SHA256SUMS.txt',) or rel.endswith('.zip'): continue
        rows.append((rel, shaf(p)))
rows.sort()
open(rf'{PACK}\SHA256SUMS.txt', 'w', newline='\n').write(''.join(f'{h}  {r}\n' for r, h in rows))
zp = PACK + '.zip'
if os.path.exists(zp): os.remove(zp)
with zipfile.ZipFile(zp, 'w', zipfile.ZIP_DEFLATED) as z:
    for root, _, files in os.walk(PACK):
        for f in files:
            p = os.path.join(root, f); z.write(p, os.path.join(os.path.basename(PACK), os.path.relpath(p, PACK)))
print('zip', zp, os.path.getsize(zp), shaf(zp))

