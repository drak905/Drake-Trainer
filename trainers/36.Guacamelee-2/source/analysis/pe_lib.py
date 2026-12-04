"""Small helpers for static analysis of Game64.exe (x64, no ASLR)."""
import struct, sys, re
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_64

EXE = r"F:\scratch\guac2-trainer\Game64.exe"


class Img:
    def __init__(self, path=EXE):
        self.pe = pefile.PE(path)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.data = open(path, "rb").read()
        self.secs = []
        for s in self.pe.sections:
            name = s.Name.rstrip(b"\0").decode()
            self.secs.append((name, self.base + s.VirtualAddress, s.Misc_VirtualSize, s.PointerToRawData, s.SizeOfRawData, s.Characteristics))
        self.md = Cs(CS_ARCH_X86, CS_MODE_64)
        self.md.detail = True

    def va2off(self, va):
        for n, v, vs, po, ps, ch in self.secs:
            if v <= va < v + max(vs, ps):
                o = va - v
                return po + o if o < ps else None
        return None

    def read(self, va, n):
        o = self.va2off(va)
        if o is None:
            return b""
        return self.data[o:o + n]

    def sec(self, name):
        for s in self.secs:
            if s[0] == name:
                return s

    def cstr(self, va, maxn=200):
        b = self.read(va, maxn)
        i = b.find(b"\0")
        return b[: i if i >= 0 else maxn]

    def disasm(self, va, n=0x100):
        return list(self.md.disasm(self.read(va, n), va))

    def find_all(self, needle):
        out = []
        start = 0
        while True:
            i = self.data.find(needle, start)
            if i < 0:
                break
            out.append(i)
            start = i + 1
        return out

    def off2va(self, off):
        for n, v, vs, po, ps, ch in self.secs:
            if po <= off < po + ps:
                return v + off - po


def lea_refs(img, target_va):
    """All RIP-relative references (lea/mov/cmp...) to target_va in executable sections (fast byte scan)."""
    res = []
    for n, v, vs, po, ps, ch in img.secs:
        if not (ch & 0x20000000):
            continue
        d = img.data[po:po + ps]
        # scan for disp32 whose RIP-rel target equals target_va; instruction end unknown, try lengths 4..8 after disp
        for i in range(0, len(d) - 4):
            disp = struct.unpack_from("<i", d, i)[0]
            ip = v + i
            # instruction end = ip+4 (+ imm size 0,1,2,4)
            for imm in (0, 1, 4):
                if ip + 4 + imm + disp == target_va:
                    res.append((ip, imm))
    return res


_pdata = None


def func_bounds(img, va):
    """(start, end) of the function containing va from .pdata RUNTIME_FUNCTION table (chained entries resolved to primary)."""
    global _pdata
    import bisect
    if _pdata is None:
        d = img.pe.get_data(img.pe.OPTIONAL_HEADER.DATA_DIRECTORY[3].VirtualAddress, img.pe.OPTIONAL_HEADER.DATA_DIRECTORY[3].Size)
        ents = []
        for i in range(0, len(d) // 12):
            b, e, u = struct.unpack_from("<III", d, i * 12)
            ents.append((b, e, u))
        ents.sort()
        _pdata = (ents, [x[0] for x in ents])
    ents, starts = _pdata
    rva = va - img.base
    i = bisect.bisect_right(starts, rva) - 1
    if i < 0:
        return None
    b, e, u = ents[i]
    if rva >= e:
        return None
    return img.base + b, img.base + e


def primary_func(img, va):
    """follow chained unwind info to the primary RUNTIME_FUNCTION; returns (start,end)."""
    import bisect
    fb = func_bounds(img, va)
    if fb is None:
        return None
    ents, starts = _pdata
    cur = fb[0] - img.base
    for _ in range(20):
        i = bisect.bisect_right(starts, cur) - 1
        b, e, u = ents[i]
        ui = img.pe.get_data(u & ~1, 4)
        flags = ui[0] >> 3
        cnt = ui[2]
        if flags & 4:
            ch = img.pe.get_data((u & ~1) + 4 + ((cnt + 1) & ~1) * 2, 12)
            cb, ce, cu = struct.unpack("<III", ch)
            cur = cb
        else:
            return img.base + b, img.base + e
    return None
