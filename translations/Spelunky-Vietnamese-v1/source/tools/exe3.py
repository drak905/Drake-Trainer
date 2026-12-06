import struct, sys
from capstone import *
d = open(r'E:\GOGGalaxy\Spelunky\Spelunky.exe', 'rb').read()
base = 0x400000
def off(va): return va - base - 0x1000 + 0x400
tgt = 0x50c6e8
refs = []
t = d[0x400:0x400 + 0xfe77a]
i = 0
pat = struct.pack('<I', tgt)
while True:
    i = t.find(pat, i)
    if i < 0: break
    refs.append(base + 0x1000 + i - 1); i += 1
print([hex(r) for r in refs])
md = Cs(CS_ARCH_X86, CS_MODE_32)
for r in refs[:1]:
    start = r - 0x300
    for ins in md.disasm(d[off(start):off(start) + 0x900], start):
        print(hex(ins.address), ins.mnemonic, ins.op_str)

