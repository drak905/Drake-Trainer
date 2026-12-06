import re, struct, sys, pickle, os
from capstone import *
d = open(r'E:\GOGGalaxy\Spelunky\Spelunky.exe', 'rb').read()
t = d[0x400:0x400 + 0xfe77a]
md = Cs(CS_ARCH_X86, CS_MODE_32)
P = r'E:\002.Github\043.ReverseEngine\artifacts\spelunky\vi\work\ins.pkl'
if os.path.exists(P):
    ins = pickle.load(open(P, 'rb'))
else:
    ins = [(i.address, i.mnemonic, i.op_str, i.size) for i in md.disasm(t, 0x401000)]
    pickle.dump(ins, open(P, 'wb'))
pats = [int(x, 16) for x in sys.argv[1:]]
for a, m, o, s in ins:
    for p in pats:
        if ('+ %#x]' % p) in o:
            print(hex(a), m, o)
