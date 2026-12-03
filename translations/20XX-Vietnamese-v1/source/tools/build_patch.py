"""Build the portable patch folder: python build_patch.py   (then zip separately)"""
import os, shutil, hashlib, sys

R = r'E:\002.Github\043.ReverseEngine'
W = R + r'\twentyxx-vi\work'
OUT = R + r'\portable-patch\20XX-Vietnamese-v1'
VAN = R + r'\game-backup\twentyxx-vi\real-vanilla-hashes.txt'
EXE_SHA = '9778689DC6BB5821DA9373761068A26A2F94DBF01FEFE0D616C3DBE0C57D99D2'
TOOLS = R + r'\twentyxx-vi\tools'


def sha(p):
    h = hashlib.sha256()
    with open(p, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''):
            h.update(b)
    return h.hexdigest().upper()


vanilla = {}
for line in open(VAN, encoding='utf-8'):
    line = line.rstrip('\r\n')
    if line:
        h, p = line.split('  ', 1)
        vanilla[p.lower()] = h

if os.path.exists(OUT):
    shutil.rmtree(OUT)
os.makedirs(OUT + r'\files\data')
os.makedirs(OUT + r'\files\fonts')
rows = []
for f in sorted(os.listdir(W + r'\final')):
    shutil.copy2(os.path.join(W, 'final', f), os.path.join(OUT, 'files', 'data', f))
    rows.append('data\\' + f)
for f in sorted(os.listdir(W + r'\fnt')):
    shutil.copy2(os.path.join(W, 'fnt', f), os.path.join(OUT, 'files', 'fonts', f))
    rows.append('fonts\\' + f)

man = ['EXE ' + EXE_SHA + ' 20XX.exe']
for rel in rows:
    v = vanilla[rel.lower()]
    man.append('FILE %s %s %s' % (sha(os.path.join(OUT, 'files', rel)), v, rel))
open(OUT + r'\patch_manifest.txt', 'w', encoding='ascii', newline='\r\n').write('\n'.join(man) + '\n')

# scripts
shutil.copy2(TOOLS + r'\patch\Common.ps1', OUT + r'\Common.ps1')
shutil.copy2(TOOLS + r'\patch\Install.ps1', OUT + r'\Install.ps1')
shutil.copy2(TOOLS + r'\patch\Uninstall.ps1', OUT + r'\Uninstall.ps1')
for name in ('Install', 'Uninstall'):
    open(OUT + '\\%s.bat' % name, 'w', encoding='ascii', newline='\r\n').write(
        '@echo off\npowershell -NoProfile -ExecutionPolicy Bypass -File "%%~dp0%s.ps1" %%*\npause\n' % name)
open(OUT + r'\README.txt', 'w', encoding='utf-8-sig', newline='\r\n').write(open(TOOLS + r'\patch\README.txt', encoding='utf-8').read())

# source
S = OUT + r'\source'
os.makedirs(S + r'\tools')
for f in sorted(os.listdir(TOOLS)):
    p = TOOLS + '\\' + f
    if os.path.isfile(p) and f.endswith(('.py', '.ps1')):
        shutil.copy2(p, os.path.join(S, 'tools', f))
shutil.copy2(W + r'\tr\translations.json', S + r'\translations.json')
shutil.copy2(W + r'\tr\STYLE.md', S + r'\STYLE.md')

# SHA256SUMS (everything except itself)
lines = []
for root, _, fs in os.walk(OUT):
    for f in fs:
        p = os.path.join(root, f)
        rel = os.path.relpath(p, OUT)
        if rel == 'SHA256SUMS.txt':
            continue
        lines.append('%s  %s' % (sha(p), rel))
lines.sort(key=lambda s: s.split('  ', 1)[1].lower())
open(OUT + r'\SHA256SUMS.txt', 'w', encoding='ascii', newline='\r\n').write('\n'.join(lines) + '\n')
print('files', len(rows), 'sums', len(lines))
