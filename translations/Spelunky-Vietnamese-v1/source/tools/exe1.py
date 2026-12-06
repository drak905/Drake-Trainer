import pefile, struct, sys
from capstone import *
p = r'E:\GOGGalaxy\Spelunky\Spelunky.exe'
d = open(p,'rb').read()
pe = pefile.PE(data=d)
base = pe.OPTIONAL_HEADER.ImageBase
for s in pe.sections:
    print(s.Name, hex(s.VirtualAddress), hex(s.Misc_VirtualSize), hex(s.PointerToRawData), hex(s.SizeOfRawData))
def va2off(va):
    rva = va-base
    for s in pe.sections:
        if s.VirtualAddress <= rva < s.VirtualAddress + max(s.Misc_VirtualSize, s.SizeOfRawData):
            return rva - s.VirtualAddress + s.PointerToRawData
    return None
o = va2off(0x46053b)
print('code off', hex(o), d[o-16:o+16].hex())
md = Cs(CS_ARCH_X86, CS_MODE_32)
for i in md.disasm(d[va2off(0x460490):va2off(0x460490)+0x120], 0x460490):
    print(hex(i.address), i.mnemonic, i.op_str)
o2 = va2off(0x5023dc)
print('mode str', d[o2:o2+16])
# all references to 0x5023dc
pat = struct.pack('<I', 0x5023dc)
i = 0
while True:
    i = d.find(pat, i)
    if i < 0: break
    print('ref at file off', hex(i), d[i-2:i+6].hex())
    i += 1
# slack at end of .rdata
for s in pe.sections:
    if s.Name.startswith(b'.rdata'):
        end = s.PointerToRawData + s.SizeOfRawData
        vend = s.PointerToRawData + s.Misc_VirtualSize
        print('rdata raw end', hex(end), 'virt end', hex(vend), d[vend-8:end].hex()[:80], 'nonzero tail:', any(d[vend:end]))
