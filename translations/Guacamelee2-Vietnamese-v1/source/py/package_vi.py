"""Build the portable pack  portable-patch\\Guacamelee2-Vietnamese-v1  from the VANILLA game files.

usage: python package_vi.py [--vanilla-dir E:\\EpicGames\\Guacamelee2]
Steps: build misc.dat + Game64.exe, make xdelta deltas both ways, prove round trips by hash, assemble folder + zip.
"""
import hashlib
import os
import shutil
import subprocess
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build_vi
import patch_exe64

ROOT = r'E:\002.Github\043.ReverseEngine'
VAN = r'E:\EpicGames\Guacamelee2'
if '--vanilla-dir' in sys.argv:
    VAN = sys.argv[sys.argv.index('--vanilla-dir') + 1]
BUILD = r'F:\scratch\guac2-vi-work\build'
PACK = os.path.join(ROOT, 'portable-patch', 'Guacamelee2-Vietnamese-v1')
XD = os.path.join(ROOT, 'portable-patch', 'Guacamelee-STCE-Vietnamese-v1', 'tools', 'xdelta3.exe')
XD_NOTICE = os.path.join(ROOT, 'portable-patch', 'Guacamelee-STCE-Vietnamese-v1', 'tools', 'XDELTA3-NOTICE.txt')


def sha(p):
    return hashlib.sha256(open(p, 'rb').read()).hexdigest().upper()


def xd(*a):
    r = subprocess.run([XD, '-f', '-s'] + list(a), capture_output=True, text=True)
    if r.returncode != 0:
        raise SystemExit('xdelta failed: %s %s' % (a, r.stderr))


def main():
    os.makedirs(BUILD, exist_ok=True)
    van = {'misc.dat': os.path.join(VAN, 'misc.dat'), 'Game64.exe': os.path.join(VAN, 'Game64.exe')}
    hv = {k: sha(v) for k, v in van.items()}
    assert hv['Game64.exe'] == patch_exe64.VANILLA_SHA256, 'not the vanilla exe'
    # 1. build
    vi = {'misc.dat': os.path.join(BUILD, 'misc.dat'), 'Game64.exe': os.path.join(BUILD, 'Game64.exe')}
    st = build_vi.build(van['misc.dat'], vi['misc.dat'])
    st.pop('chars_used', None)
    print('misc build', st)
    open(vi['Game64.exe'], 'wb').write(patch_exe64.build(open(van['Game64.exe'], 'rb').read()))
    hp = {k: sha(v) for k, v in vi.items()}
    # 2. deltas and round trips
    os.makedirs(os.path.join(BUILD, 'payload'), exist_ok=True)
    for name in vi:
        fw = os.path.join(BUILD, 'payload', name + '.xdelta')
        rv = os.path.join(BUILD, 'payload', name + '.revert.xdelta')
        subprocess.run([XD, '-e', '-9', '-f', '-s', van[name], vi[name], fw], check=True)
        subprocess.run([XD, '-e', '-9', '-f', '-s', vi[name], van[name], rv], check=True)
        t1 = os.path.join(BUILD, name + '.rt_fw')
        t2 = os.path.join(BUILD, name + '.rt_rv')
        subprocess.run([XD, '-d', '-f', '-s', van[name], fw, t1], check=True)
        subprocess.run([XD, '-d', '-f', '-s', vi[name], rv, t2], check=True)
        assert sha(t1) == hp[name], name + ' forward delta round trip'
        assert sha(t2) == hv[name], name + ' reverse delta round trip'
        os.remove(t1)
        os.remove(t2)
        print(name, 'vanilla', hv[name][:12], 'patched', hp[name][:12], 'delta', os.path.getsize(fw), 'revert', os.path.getsize(rv))
    # 3. assemble
    if os.path.exists(PACK):
        shutil.rmtree(PACK)
    os.makedirs(os.path.join(PACK, 'payload'))
    os.makedirs(os.path.join(PACK, 'tools'))
    for n in os.listdir(os.path.join(BUILD, 'payload')):
        shutil.copy(os.path.join(BUILD, 'payload', n), os.path.join(PACK, 'payload', n))
    shutil.copy(XD, os.path.join(PACK, 'tools', 'xdelta3.exe'))
    shutil.copy(XD_NOTICE, os.path.join(PACK, 'tools', 'XDELTA3-NOTICE.txt'))
    sub = {'@@EXE_VANILLA@@': hv['Game64.exe'], '@@EXE_PATCHED@@': hp['Game64.exe'],
           '@@MISC_VANILLA@@': hv['misc.dat'], '@@MISC_PATCHED@@': hp['misc.dat']}
    for n in ('install.ps1', 'uninstall.ps1', 'Install.bat', 'Uninstall.bat', 'README.md'):
        t = open(os.path.join(HERE, 'pack_tpl', n), encoding='utf-8').read()
        for k, v in sub.items():
            t = t.replace(k, v)
        open(os.path.join(PACK, n), 'w', encoding='utf-8', newline='\r\n').write(t)
    src = os.path.join(PACK, 'source')
    os.makedirs(os.path.join(src, 'py'))
    for n in ('arc.py', 'gfont.py', 'fontgen.py', 'langio.py', 'graft.py', 'build_vi.py', 'patch_exe64.py', 'vi_validate.py',
              'package_vi.py', 'x64lib.py'):
        shutil.copy(os.path.join(HERE, n), os.path.join(src, 'py', n))
    shutil.copytree(os.path.join(HERE, 'data'), os.path.join(src, 'py', 'data'),
                    ignore=shutil.ignore_patterns('chars_used.txt', '__pycache__'))
    shutil.copytree(os.path.join(HERE, 'pack_tpl'), os.path.join(src, 'py', 'pack_tpl'))
    shutil.copy(os.path.join(HERE, 'README_SOURCE.md'), os.path.join(src, 'README_SOURCE.md'))
    # 4. sums + zip
    lines = []
    for dp, dn, fn in os.walk(PACK):
        for f in sorted(fn):
            if f == 'SHA256SUMS.txt':
                continue
            p = os.path.join(dp, f)
            lines.append('%s  %s' % (sha(p), os.path.relpath(p, PACK).replace('\\', '/')))
    open(os.path.join(PACK, 'SHA256SUMS.txt'), 'w').write('\n'.join(sorted(lines, key=lambda l: l.split('  ')[1])) + '\n')
    zp = PACK + '.zip'
    if os.path.exists(zp):
        os.remove(zp)
    with zipfile.ZipFile(zp, 'w', zipfile.ZIP_DEFLATED) as z:
        for dp, dn, fn in os.walk(PACK):
            for f in fn:
                p = os.path.join(dp, f)
                z.write(p, os.path.join('Guacamelee2-Vietnamese-v1', os.path.relpath(p, PACK)))
    print('pack', PACK, 'zip', zp, os.path.getsize(zp))
    open(os.path.join(BUILD, 'hashes.txt'), 'w').write(
        'exe vanilla %s\nexe patched %s\nmisc vanilla %s\nmisc patched %s\nzip %s\n' % (
            hv['Game64.exe'], hp['Game64.exe'], hv['misc.dat'], hp['misc.dat'], sha(zp)))


if __name__ == '__main__':
    main()
