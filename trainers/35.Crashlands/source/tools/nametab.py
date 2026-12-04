"""Find where the YYC exe keeps the gml_Script_* name -> function table."""
import re, struct, sys, pefile
P = r"E:\EpicGames\Crashlands\Crashlands.exe"
pe = pefile.PE(P, fast_load=True)
data = open(P, "rb").read()
base = pe.OPTIONAL_HEADER.ImageBase
def off2va(o):
    for s in pe.sections:
        if s.PointerToRawData <= o < s.PointerToRawData + s.SizeOfRawData:
            return base + s.VirtualAddress + o - s.PointerToRawData
def va2off(v):
    for s in pe.sections:
        a = base + s.VirtualAddress
        if a <= v < a + s.Misc_VirtualSize:
            return s.PointerToRawData + v - a
for s in pe.sections:
    print(s.Name, hex(base + s.VirtualAddress), hex(s.Misc_VirtualSize), hex(s.Characteristics))
names = sys.argv[1:] or ["gml_Script_db_god_mode"]
for n in names:
    nb = n.encode() + b"\0"
    for m in re.finditer(re.escape(nb), data):
        va = off2va(m.start())
        pre = data[m.start() - 1:m.start()]
        print(n, "str at off", hex(m.start()), "va", hex(va) if va else None, "prev byte", pre)
        if not va: continue
        # pointers to this string
        pat = struct.pack("<Q", va)
        for pm in re.finditer(re.escape(pat), data):
            pva = off2va(pm.start())
            ctx = struct.unpack("<6Q", data[pm.start() - 16:pm.start() + 32])
            print("   ptr at off", hex(pm.start()), "va", hex(pva) if pva else None, [hex(x) for x in ctx])
