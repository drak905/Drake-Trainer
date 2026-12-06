import re, struct, sys
d = open(r'E:\GOGGalaxy\Spelunky\Spelunky.exe', 'rb').read()
t = d[0x400:0x400 + 0xfe77a]
for imm in (0x2005, 0x8014):
    pat = re.compile(rb'\x69[\xc0-\xff]' + struct.pack('<I', imm), re.S)
    print(hex(imm), [hex(0x401000 + m.start()) for m in pat.finditer(t)])
