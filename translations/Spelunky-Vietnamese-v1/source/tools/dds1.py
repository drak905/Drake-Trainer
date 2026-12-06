import struct, sys
import texture2ddecoder as t2d
from PIL import Image
import numpy as np
for n in ['fontmain', 'fonthud', 'fontkid']:
    d = open(rf'E:\scratch\spelunky-wad\{n}_0.dds', 'rb').read()
    h = struct.unpack('<31I', d[4:128])
    print(n, d[:4], 'hdr', h[0], 'flags', hex(h[1]), 'h', h[2], 'w', h[3], 'mips', h[6], 'pf', h[17:25], d[84:88])
    w, ht = h[3], h[2]
    fourcc = d[84:88]
    body = d[128:]
    print(len(body), w*ht, 'dxt1' if fourcc == b'DXT1' else 'dxt')
    dec = t2d.decode_bc3(body[:w*ht], w, ht) if fourcc == b'DXT5' else t2d.decode_bc1(body[:w*ht//2], w, ht)
    im = Image.frombytes('RGBA', (w, ht), dec, 'raw', 'BGRA')
    a = np.array(im)
    print('alpha range', a[..., 3].min(), a[..., 3].max(), 'rgb range', a[..., :3].min(), a[..., :3].max())
    im.save(rf'E:\scratch\spelunky-wad\{n}_rgba.png')
    Image.fromarray(a[..., 3]).save(rf'E:\scratch\spelunky-wad\{n}_alpha.png')
