import UnityPy, os, hashlib, json, sys
src = r'E:\002.Github\043.ReverseEngine\etg-vi\game\EtG_Data\StreamingAssets\Assets\brave_resources_001'
out = r'E:\002.Github\043.ReverseEngine\etg-vi\en'
env = UnityPy.load(src)
cont = {o.path_id: p for p, o in env.container.items()}
want = ['strings/english.txt','strings/english_items/items.txt','strings/english_items/enemies.txt',
        'strings/english_items/synergies.txt','strings/english_items/intro.txt','strings/english_items/ui.txt',
        'strings/rubelish.txt','strings/rubelish_items/ui.txt']
res = {}
for o in env.objects:
    if o.type.name != 'TextAsset': continue
    p = cont.get(o.path_id, '?')
    p2 = p.replace('assets/resourcesbundle/', '')
    if p2.startswith('strings/') and ('english' in p2 or 'rubel' in p2):
        d = o.read()
        raw = d.m_Script
        b = raw.encode('utf-8', 'surrogateescape') if isinstance(raw, str) else bytes(raw)
        # UnityPy may decode with surrogateescape; also keep raw
        fn = os.path.join(out, p2.replace('/', '__'))
        open(fn, 'wb').write(b)
        res[p2] = (len(b), hashlib.sha256(b).hexdigest(), b[:3].hex(), b.count(b'\r\n'), b.count(b'\n'))
for k, v in sorted(res.items()): print(k, v)
