"""Small static helpers for Game64.exe (pefile + capstone)."""
import re
import struct
import pefile
import capstone

PATH = r'E:\EpicGames\Guacamelee2\Game64.exe'


class Exe:
    def __init__(self, path=PATH):
        self.d = open(path, 'rb').read()
        self.pe = pefile.PE(data=self.d)
        self.IB = self.pe.OPTIONAL_HEADER.ImageBase
        self.secs = [(s.Name.rstrip(b'\0').decode(), s.VirtualAddress, s.Misc_VirtualSize, s.PointerToRawData,
                      s.SizeOfRawData) for s in self.pe.sections]
        self.cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        self.cs.detail = False
        t = [s for s in self.secs if s[0] == '.text'][0]
        self.text_va = self.IB + t[1]
        self.text = self.d[t[3]:t[3] + t[4]]

    def va2off(self, va):
        r = va - self.IB
        for n, sva, vs, ro, rs in self.secs:
            if sva <= r < sva + max(vs, rs):
                return r - sva + ro
        return None

    def cstr(self, va, wide=False, maxlen=200):
        o = self.va2off(va)
        if o is None:
            return None
        if wide:
            e = o
            while e - o < maxlen * 2 and self.d[e:e + 2] != b'\0\0':
                e += 2
            return self.d[o:e].decode('utf-16-le', 'replace')
        e = o
        while e - o < maxlen and self.d[e] != 0:
            e += 1
        return self.d[o:e].decode('latin1')

    def refs_to(self, lo, hi=None):
        """rip-relative references in .text to VA in [lo, hi). Returns list of (insn_va, target)."""
        hi = hi or lo + 1
        import numpy as np
        tb, tva = self.text, self.text_va
        a = np.frombuffer(tb, dtype=np.uint8)
        n = len(tb) - 8
        disp = np.zeros(n, dtype=np.int64)
        for k in range(4):
            disp += a[k:k + n].astype(np.int64) << (8 * k)
        disp = np.where(disp >= 2 ** 31, disp - 2 ** 32, disp)
        modrm = np.zeros(n, dtype=np.uint8)
        modrm[1:] = a[:n - 1]
        ok = (modrm & 0xC7) == 0x05
        out = []
        for extra in (0, 1, 4):
            t = tva + np.arange(n) + 4 + extra + disp
            idx = np.nonzero(ok & (t >= lo) & (t < hi))[0]
            for i in idx:
                out.append((tva + int(i) - 1, int(t[i])))
        return sorted(set(out))

    def dis(self, va, n=0x100, count=None, show=True):
        o = self.va2off(va)
        res = []
        for ins in self.cs.disasm(self.d[o:o + n], va):
            res.append(ins)
            if count and len(res) >= count:
                break
        if show:
            for ins in res:
                note = ''
                if 'rip' in ins.op_str:
                    m = re.search(r'rip ([+-]) (0x[0-9a-f]+)', ins.op_str)
                    if m:
                        t = ins.address + ins.size + (int(m.group(2), 16) * (1 if m.group(1) == '+' else -1))
                        s = self.cstr(t)
                        w = self.cstr(t, True)
                        note = '  ; %x' % t
                        if s and len(s) > 2 and s.isprintable():
                            note += ' "%s"' % s
                        elif w and len(w) > 2 and w.isprintable():
                            note += ' L"%s"' % w
                print('%x: %-8s %s%s' % (ins.address, ins.mnemonic, ins.op_str, note))
        return res

    def func_start(self, va, back=0x2000):
        """Heuristic: walk back to previous 'int3/ret' padding then prologue."""
        o = self.va2off(va)
        i = o
        lim = o - back
        while i > lim:
            if self.d[i - 1] in (0xCC, 0xC3) and self.d[i] not in (0xCC,):
                return self.IB + (i - o) + (va - self.IB) if False else va - (o - i)
            i -= 1
        return None
