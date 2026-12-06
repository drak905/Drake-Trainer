import re
d = open(r'E:\GOGGalaxy\Spelunky\Spelunky.exe','rb').read()
text = d[0x400:0x400+0xfe800]
print('tail', text[0xfe77a:].hex()[:60], 'all zero/cc tail:', set(text[0xfe77a:]))
runs = [(m.start(), m.end()-m.start()) for m in re.finditer(rb'\xcc{40,}', text)]
print(len(runs), runs[:10])
print('checksum', hex(int.from_bytes(d[0x80+0x58-0x80+0:0],'little')) if False else '')
import pefile
pe = pefile.PE(data=d)
print('checksum', hex(pe.OPTIONAL_HEADER.CheckSum), 'sizeofcode', hex(pe.OPTIONAL_HEADER.SizeOfCode))
