import struct, sys
from capstone import *
d = open(r'E:\GOGGalaxy\Spelunky\Spelunky.exe', 'rb').read()
base = 0x400000
def off(va): return va - base - 0x1000 + 0x400
t = d[0x400:0x400 + 0xfe77a]
md = Cs(CS_ARCH_X86, CS_MODE_32)
def refs(va):
    out = []; i = 0; pat = struct.pack('<I', va)
    while True:
        i = t.find(pat, i)
        if i < 0: break
        out.append(base + 0x1000 + i); i += 1
    return out
def dis(a, n, stop_ret=False):
    for i in md.disasm(d[off(a):off(a) + n], a):
        print(hex(i.address), i.mnemonic, i.op_str)
if sys.argv[1] == 'refs':
    for v in sys.argv[2:]: print(v, [hex(x) for x in refs(int(v, 16))])
else:
    dis(int(sys.argv[1], 16), int(sys.argv[2], 16))
