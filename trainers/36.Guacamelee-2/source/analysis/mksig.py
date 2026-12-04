"""Make a masked byte signature for a function (rip-relative disps and rel32 call/jmp targets wildcarded)
and report how many times it matches in the executable section.   usage: mksig.py VA [nbytes]"""
import sys
from pe_lib import Img
from capstone.x86 import X86_OP_MEM

img = Img()


def make(va, nbytes=48):
    code = img.read(va, nbytes + 32)
    out = []
    total = 0
    for ins in img.md.disasm(code, va):
        raw = bytes(ins.bytes)
        mask = [1] * len(raw)
        enc = ins.disp_offset if hasattr(ins, "disp_offset") else 0
        if ins.mnemonic in ("call", "jmp") and raw[0] in (0xE8, 0xE9):
            for i in range(1, 5):
                mask[i] = 0
        elif ins.mnemonic.startswith("j") and len(raw) == 6 and raw[0] == 0x0F:
            for i in range(2, 6):
                mask[i] = 0
        else:
            for op in ins.operands:
                if op.type == X86_OP_MEM and op.mem.base == 41:
                    do = ins.disp_offset
                    for i in range(do, do + 4):
                        mask[i] = 0
        out += [(b, m) for b, m in zip(raw, mask)]
        total += len(raw)
        if total >= nbytes:
            break
    return out


def text(sig):
    return " ".join("%02X" % b if m else "??" for b, m in sig)


def count(sig):
    import re
    pat = b"".join((re.escape(bytes([b])) if m else b".") for b, m in sig)
    rx = re.compile(pat, re.S)
    n = 0
    hits = []
    for name, v, vs, po, ps, ch in img.secs:
        if ch & 0x20000000:
            for m in rx.finditer(img.data[po:po + ps]):
                n += 1
                hits.append(v + m.start())
    return n, hits


if __name__ == "__main__":
    va = int(sys.argv[1], 16)
    nb = int(sys.argv[2]) if len(sys.argv) > 2 else 40
    for n in range(nb, nb + 40, 4):
        s = make(va, n)
        c, hits = count(s)
        if c == 1:
            print("%#x unique at %d bytes:" % (va, len(s)))
            print(text(s))
            break
    else:
        print("no unique signature up to", nb + 40)
        print(text(s), c, [hex(h) for h in hits[:5]])
