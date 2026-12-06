#!/usr/bin/env python3
"""Extract hard-coded string literals from the CFR source of SG2 -> work/lit_candidates.tsv (id, file:line, text with \\n escaped)."""
import re, glob, os
HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, '..', '..', '_scratch', 'src')
WORK = os.path.join(HERE, '..', 'work')
SKIP = ('Steam.java', 'Console.java', 'NewsletterPopper.java', 'leveleditor.java', 'creaturecreator.java', 'edUI.java',
        'ScriptConsole.java', 'ServerRead.java', 'DesktopPreferences.java', 'PlayerProfile.java', 'PlayerSavegame.java',
        'Audio.java', 'Main.java', 'Render.java', 'uicredits.java', 'ControllerMapping.java', 'MFIControllerMapping.java',
        'SDLgamepad.java', 'SwitchGamepad.java', 'iircade.java', 'GSGamePad.java', 'GSGamePadAndroid.java', 'Gamepad.java',
        'Social.java', 'OrangePreferences.java', 'opServerData.java', 'RayCamera.java')
BAD = re.compile(r'\.(png|ogg|mp3|ttf|prefs|json|txt|tsv|ser|properties)$|^https?:|^com\.|^\[ERROR|opdebug|^[a-z0-9_]+$|^[A-Za-z0-9_]+\.[A-Za-z0-9_]+$|^/')
rows = []
seen = set()
for f in sorted(glob.glob(os.path.join(SRC, '**', '*.java'), recursive=True)):
    n = os.path.basename(f)
    if n in SKIP:
        continue
    for ln, line in enumerate(open(f, encoding='utf-8', errors='ignore').read().split('\n'), 1):
        s = line.strip()
        if s.startswith('//') or s.startswith('*') or s.startswith('/*'):
            continue
        if 'Globals.debug' in s or 'System.out' in s or 'Gdx.app.log' in s or 'Gdx.files' in s or 'getBoolean' in s \
           or 'getInteger' in s or 'getString' in s or 'putString' in s or 'putInteger' in s or 'putBoolean' in s \
           or 'getFloat' in s or 'putFloat' in s or 'getLong' in s or 'putLong' in s or 'equals("' in s or 'Preferences' in s:
            continue
        for m in re.finditer(r'"((?:[^"\\]|\\.)*)"', line):
            t = m.group(1)
            if len(re.findall(r'[A-Za-z]', t)) < 2 or BAD.search(t):
                continue
            key = (n, t)
            if key in seen:
                continue
            seen.add(key)
            rows.append((n, ln, t))
os.makedirs(WORK, exist_ok=True)
with open(os.path.join(WORK, 'lit_candidates.tsv'), 'w', encoding='utf-8', newline='\n') as o:
    for i, (n, ln, t) in enumerate(rows, 1):
        o.write('L%04d\t%s:%d\t%s\n' % (i, n, ln, t))
print(len(rows), 'literals,', len(set(t for _, _, t in rows)), 'distinct,', sum(len(t.split()) for _, _, t in rows), 'words')
from collections import Counter
for n, c in Counter(n for n, _, _ in rows).most_common(30):
    print(n, c)
