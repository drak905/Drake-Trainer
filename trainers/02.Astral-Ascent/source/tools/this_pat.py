import pefile, sys, re, struct
P = sys.argv[1]
data = open(P, "rb").read(); pe = pefile.PE(data=data, fast_load=True); IB = 0x140000000
secs = [(s.Name.rstrip(b"\0").decode(), s.VirtualAddress, s.Misc_VirtualSize, s.PointerToRawData, s.SizeOfRawData) for s in pe.sections]
text = [s for s in secs if s[0] == ".text"][0]
t0 = text[3]
body = data[t0:t0 + text[4]]
for m in re.finditer(rb"\xB2\x01\x48\x8D\x0D(....)\x48\x89\x0F\xE8", body, re.S):
    pos = m.start()
    rva = text[1] + pos
    disp = struct.unpack("<i", m.group(1))[0]
    tgt = rva + 9 + disp
    print("pattern at %#x -> lea target RVA %#x" % (IB + rva, tgt))
