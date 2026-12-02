# Reads the language JSON files out of the game's StreamingAssets\core bundle (read-only, nothing is repacked).
# Uses the bundle's container paths (the same ones the game loads), so duplicate names in the bundle do not matter.
# Usage: python extract_bundle.py <core bundle path> <out dir>
import sys, os, UnityPy
src, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
env = UnityPy.load(src)
n = 0
for path, obj in env.container.items():
    if obj.type.name == 'TextAsset' and (path.startswith('assets/data/ui/') or path.startswith('assets/data/dialog/')):
        d = obj.read()
        data = d.m_Script
        if isinstance(data, str):
            data = data.encode('utf-8', 'surrogateescape')
        name = os.path.basename(path)
        open(os.path.join(out, name), 'wb').write(bytes(data))
        n += 1
print('files', n)
