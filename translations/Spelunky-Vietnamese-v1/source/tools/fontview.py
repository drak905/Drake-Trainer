import sys, numpy as np
from PIL import Image
from fontlib import *
S = 4
out = []
for n in ['fontmain', 'fonthud', 'fontkid']:
    lines, chars = load_fnt(n)
    sh = load_sheet(n)
    row = []
    for ch in 'aâáàãiìíoudAÂÁÃIÐ':
        c = on_canvas(sh, chars[ord(ch)])[20:100, 30:100]
        row.append(c)
    out.append(np.hstack(row))
im = np.vstack(out)
Image.fromarray(im).resize((im.shape[1] * 1, im.shape[0] * 1), Image.NEAREST).save(r'E:\scratch\spelunky-wad\view1.png')
print(im.shape)
