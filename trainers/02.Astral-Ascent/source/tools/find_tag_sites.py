"""Find code that passes the global std::string constant of an aura tag (e.g. 'extraJump') to a getter.
usage: python find_tag_sites.py extraJump damageBoost
tag literal (.rdata) -> static initializer (mov edx,len; lea rcx,[rip+G]; ...) -> every `lea r8,[rip+G]` -> next call rel32."""
import pefile, struct, re, sys
import os
P = os.environ.get("AA_EXE", r"E:\002.Github\043.ReverseEngine\game-backup\aa\Astral Ascent.exe.VANILLA")
data = open(P, "rb").read(); pe = pefile.PE(data=data, fast_load=True); IB = 0x140000000
secs = [(s.Name.rstrip(b"\0").decode(), s.VirtualAddress, s.Misc_VirtualSize, s.PointerToRawData, s.SizeOfRawData) for s in pe.sections]
text = [s for s in secs if s[0] == ".text"][0]
t0, t1 = text[3], text[3] + text[4]
mv = memoryview(data)

def off2rva(o):
    for n, va, vs, po, ps in secs:
        if po <= o < po + ps: return va + o - po

def tva(i): return IB + text[1] + (i - t0)

import numpy as np
_n = t1 - t0
_d = np.ndarray(shape=(_n - 3,), dtype="<i4", buffer=data, offset=t0, strides=(1,))
_pos = np.arange(_n - 3, dtype=np.int64) + 4 + (IB + text[1])
_tgt = _pos + _d.astype(np.int64)

def scan(targets):
    res = {}
    for t in targets:
        res[t] = [int(i) + t0 for i in np.nonzero(_tgt == t)[0]]
    return res
for tag in sys.argv[1:]:
    b = tag.encode(); L = len(b)
    lits = [IB + off2rva(m.start()) for m in re.finditer(re.escape(b) + b"\0", data)]
    print("==", tag, "len", L, "literals", [hex(x) for x in lits])
    lit_refs = []
    for lit in lits:
        # the literal is copied by 8/16-byte loads at its start (+0, +8 ...) -> look for refs to lit..lit+16
        r = scan([lit + k for k in range(0, 24, 8)])
        for k, v in r.items(): lit_refs += v
    Gs = set()
    for i in lit_refs:
        win = data[i - 0x50:i]
        for m in re.finditer(rb"\xBA" + bytes([L]) + rb"\x00\x00\x00\x48\x8D\x0D(....)", win):
            dpos = i - 0x50 + m.start(1)
            G = tva(dpos) + 4 + struct.unpack("<i", m.group(1))[0]
            Gs.add(G)
    print("  string objects:", [hex(g) for g in Gs])
    for G in Gs:
        for i in scan([G])[G]:
            pre = data[i - 3:i]
            if pre == b"\x4C\x8D\x05":          # lea r8,[rip+G]
                nxt = data[i + 4:i + 4 + 40]
                m = re.search(rb"\xE8(....)", nxt)
                call = None
                if m:
                    cpos = i + 4 + m.start()
                    call = (tva(cpos), tva(cpos) + 5 + struct.unpack("<i", m.group(1))[0])
                print("  lea r8 @", hex(tva(i) - 3), "-> call @", hex(call[0]) if call else None, "target", hex(call[1]) if call else None)
            else:
                print("  other ref @", hex(tva(i) - 3), pre.hex())
