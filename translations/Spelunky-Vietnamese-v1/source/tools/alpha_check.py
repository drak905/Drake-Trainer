import sys, struct, numpy as np
sys.path.insert(0, r'E:\002.Github\043.ReverseEngine\artifacts\spelunky\vi\tools')
import enc_bc1
for n in ('fonthud', 'fontmain', 'fontkid'):
    d = open(rf'E:\scratch\spelunky-wad\{n}_0.dds', 'rb').read()
    h, w = struct.unpack('<II', d[12:20])
    g, a = enc_bc1.decode(d[128:], w, h)
    print(n, 'alpha0', int((a == 0).sum()), 'opaque', int((a == 255).sum()), 'opaque&black(<8)', int(((a == 255) & (g < 8)).sum()),
          'transparent&bright(>20)', int(((a == 0) & (g > 20)).sum()))
    # rows 420..: empty area
    print('   rows>=420 alpha0 fraction', float((a[420:] == 0).mean()))
    # round trip test of my encoder on the decoded original (only opaque>=THR)
    tgt = np.where(a == 255, g, 0).astype(np.uint8)
    enc = enc_bc1.encode(tgt)
    g2, a2 = enc_bc1.decode(enc, w, h)
    m = a2 == 255
    print('   re-encode: alpha mismatch px', int(((a2 == 255) != (tgt >= enc_bc1.THR)).sum()), 'mean abs err on opaque', float(np.abs(g2[m].astype(int) - tgt[m]).mean()))
