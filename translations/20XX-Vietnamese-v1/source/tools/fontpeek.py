import zlib, struct, sys, glob, os
G = r'E:\EpicGames\TwentyXX\fonts'
fs = sorted(glob.glob(G + r'\*default*.font'))
print(len(fs))
for f in fs[:5]: print(os.path.basename(f), os.path.getsize(f))
f = os.path.join(G, 'Prototype_20XX_11_115_100_0_default.font')
raw = open(f, 'rb').read()
print(raw[:4].hex(), len(raw))
d = zlib.decompress(raw[1:])
print(len(d))
print(d[:160].hex(' '))
print(d[:160])
