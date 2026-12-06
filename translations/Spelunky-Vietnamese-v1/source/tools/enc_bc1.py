"""BC1 (DXT1) encoder for gray font sheets that keeps the 1-bit alpha the game's own sheets use:
background pixels (value < THR) are transparent (index 3 of a c0<=c1 block), everything else is opaque gray."""
import numpy as np

THR = 16

def to565(g):
    g6 = int(round(g * 63 / 255)); r5 = g6 >> 1
    return (r5 << 11) | (g6 << 5) | r5

def from565(c):
    r5 = (c >> 11) & 31; g6 = (c >> 5) & 63; b5 = c & 31
    return ((r5 << 3) | (r5 >> 2), (g6 << 2) | (g6 >> 4), (b5 << 3) | (b5 >> 2))

def luma565(c):
    r, g, b = from565(c)
    return 0.3 * r + 0.59 * g + 0.11 * b

def encode_block(px):
    """px: 16 gray values (row-major 4x4). Returns 8 bytes."""
    px = np.asarray(px)
    tr = px < THR
    op = ~tr
    if not op.any():
        return bytes([0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF])        # c0=c1=0, every index 3 = transparent
    lo, hi = int(px[op].min()), int(px[op].max())
    if tr.any():
        c0, c1 = to565(lo), to565(hi)
        if c0 > c1: c0, c1 = c1, c0
        pal = [luma565(c0), luma565(c1), (luma565(c0) + luma565(c1)) / 2]
    else:
        c0, c1 = to565(hi), to565(lo)
        if c0 == c1:
            c1 = c0 - 1 if c0 > 0 else c0
            if c1 == c0: c0 = c1 + 1
        if c0 < c1: c0, c1 = c1, c0
        l0, l1 = luma565(c0), luma565(c1)
        pal = [l0, l1, (2 * l0 + l1) / 3, (l0 + 2 * l1) / 3]
    pal = np.array(pal)
    idx = 0
    for k in range(16):
        if tr[k]: i = 3
        else: i = int(np.argmin(np.abs(pal - px[k])))
        idx |= i << (2 * k)
    return bytes([c0 & 255, c0 >> 8, c1 & 255, c1 >> 8]) + idx.to_bytes(4, 'little')

def encode(gray):
    """gray: (H, W) uint8, H and W multiples of 4. Returns block bytes in row-major block order."""
    H, W = gray.shape
    out = bytearray()
    for by in range(0, H, 4):
        for bx in range(0, W, 4):
            out += encode_block(gray[by:by + 4, bx:bx + 4].reshape(16))
    return bytes(out)

def decode(data, W, H):
    """Returns (gray, alpha) honouring the 1-bit alpha."""
    gray = np.zeros((H, W), np.uint8); alpha = np.zeros((H, W), np.uint8)
    n = 0
    for by in range(0, H, 4):
        for bx in range(0, W, 4):
            b = data[n:n + 8]; n += 8
            c0 = b[0] | (b[1] << 8); c1 = b[2] | (b[3] << 8)
            idx = int.from_bytes(b[4:8], 'little')
            l0, l1 = from565(c0)[1], from565(c1)[1]
            if c0 > c1: pal = [l0, l1, (2 * l0 + l1) // 3, (l0 + 2 * l1) // 3]
            else: pal = [l0, l1, (l0 + l1) // 2, None]
            for k in range(16):
                i = (idx >> (2 * k)) & 3
                y, x = by + k // 4, bx + k % 4
                if pal[i] is None: alpha[y, x] = 0
                else: gray[y, x] = pal[i]; alpha[y, x] = 255
    return gray, alpha
