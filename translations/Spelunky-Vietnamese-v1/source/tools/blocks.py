import struct, sys
import numpy as np
for path in sys.argv[1:]:
    d = open(path, 'rb').read()
    h, w = struct.unpack('<II', d[12:20])
    body = d[128:]
    n = len(body) // 8
    blk = np.frombuffer(body[:n * 8], dtype=np.uint8).reshape(n, 8)
    c0 = blk[:, 0].astype(int) | (blk[:, 1].astype(int) << 8)
    c1 = blk[:, 2].astype(int) | (blk[:, 3].astype(int) << 8)
    idx = blk[:, 4:8].copy().view('<u4').reshape(n)
    three = c0 <= c1
    uses3 = np.zeros(n, bool)
    for k in range(16):
        uses3 |= ((idx >> (2 * k)) & 3) == 3
    trans = three & uses3
    print(path.split('\\')[-1], w, h, 'blocks', n, 'c0<=c1:', int(three.sum()), 'with transparent index:', int(trans.sum()),
          'solid-black:', int(((c0 == 0) & (c1 == 0)).sum()))
    # transparent blocks within the first 416 rows vs new region
    rows = np.arange(n) // (w // 4) * 4
    print('   transparent blocks above row 416:', int(trans[rows < 416].sum()), 'below:', int(trans[rows >= 416].sum()))
