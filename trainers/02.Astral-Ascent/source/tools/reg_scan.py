"""Find the global-registration function in an Astral Ascent.exe (via the string 'debug_enableMenu'),
extract name->object offset pairs (same method as tools/aa/extract_globals.py) and the game object RVA
(`lea rcx,[rip+THIS]` before the call to the registration function's only caller).
usage: python reg_scan.py <exe> <out.json>"""
import pefile, capstone, struct, sys, re, json
import numpy as np

P = sys.argv[1]; OUT = sys.argv[2]
data = open(P, "rb").read(); pe = pefile.PE(data=data, fast_load=True); IB = 0x140000000
secs = [(s.Name.rstrip(b"\0").decode(), s.VirtualAddress, s.Misc_VirtualSize, s.PointerToRawData, s.SizeOfRawData) for s in pe.sections]
text = [s for s in secs if s[0] == ".text"][0]
pdata = [s for s in secs if s[0] == ".pdata"][0]
t0, t1 = text[3], text[3] + text[4]

def off2rva(o):
    for n, va, vs, po, ps in secs:
        if po <= o < po + ps: return va + o - po
def rva2off(rva):
    for n, va, vs, po, ps in secs:
        if va <= rva < va + max(vs, ps): return rva - va + po
def tva(i): return IB + text[1] + (i - t0)

# .pdata function table
cnt = pdata[4] // 12
ents = struct.unpack_from("<%dI" % (cnt * 3), data, pdata[3])
funcs = [(ents[i*3], ents[i*3+1]) for i in range(cnt)]
starts = np.array([f[0] for f in funcs], dtype=np.int64)
def func_of(rva):
    i = int(np.searchsorted(starts, rva, side="right")) - 1
    if i >= 0 and funcs[i][0] <= rva < funcs[i][1]: return funcs[i]

# rip-relative disp32 scan over .text
_n = t1 - t0
_d = np.ndarray(shape=(_n - 3,), dtype="<i4", buffer=data, offset=t0, strides=(1,))
_pos = np.arange(_n - 3, dtype=np.int64) + 4 + (IB + text[1])
_tgt = _pos + _d.astype(np.int64)
def refs(va):
    return [int(i) + t0 for i in np.nonzero(_tgt == va)[0]]

name = b"debug_enableMenu"
lits = [IB + off2rva(m.start()) for m in re.finditer(re.escape(name) + b"\0", data)]
print("literals", [hex(x) for x in lits])
cands = set()
for lit in lits:
    for i in refs(lit):
        va = tva(i) - 3
        f = func_of(va - IB)
        if f: cands.add(f)
print("functions referencing it:", [(hex(a + IB), b - a) for a, b in cands])
best = max(cands, key=lambda f: f[1] - f[0])
START = best[0] + IB; SIZE = best[1] - best[0]
print("registration fn", hex(START), "size", SIZE)

md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64); md.detail = True
o = rva2off(START - IB)
cur_len = None; cur_name = None; res = []
for ins in md.disasm(data[o:o + SIZE + 64], START):
    if ins.mnemonic == "mov" and ins.op_str.startswith("r8d, 0x"):
        cur_len = int(ins.op_str.split(",")[1], 16)
    elif ins.mnemonic == "lea" and ins.op_str.startswith("rdx, [rip"):
        op = ins.operands[1]
        va = ins.address + ins.size + op.mem.disp
        try:
            so = rva2off(va - IB); s = data[so:so + (cur_len or 0)]
            cur_name = s.decode("ascii", "replace")
        except Exception:
            cur_name = None
    elif ins.mnemonic == "lea" and ins.operands[1].type == 3 and ins.operands[1].mem.base == capstone.x86.X86_REG_RBX and ins.operands[0].reg not in (capstone.x86.X86_REG_RCX, capstone.x86.X86_REG_RDX, capstone.x86.X86_REG_RDI, capstone.x86.X86_REG_R8):
        off = ins.operands[1].mem.disp
        if cur_name: res.append((cur_name, off)); cur_name = None
d = dict(res)
print(len(d), "names")

# callers of the registration function (E8 rel32)
callers = [int(i) for i in np.nonzero(_tgt == START)[0]]
# _tgt is built from any disp32 at any offset; keep only those preceded by E8
callers = [i + t0 for i in callers if data[i + t0 - 1] == 0xE8]
print("callers:", [hex(tva(c) - 1) for c in callers])
this_cands = []
for c in callers:
    ca = tva(c) - 1
    # disassemble the 64 bytes before the call and collect rip-relative lea into rcx/rdx/rbx
    start = c - 1 - 64
    for ins in md.disasm(data[start:c - 1], tva(start)):
        if ins.mnemonic == "lea" and ins.operands[1].type == 3 and ins.operands[1].mem.base == capstone.x86.X86_REG_RIP:
            this_cands.append((hex(ins.address), ins.op_str, hex(ins.address + ins.size + ins.operands[1].mem.disp - IB)))
print("lea candidates before caller:", this_cands)
json.dump({"start": hex(START), "size": SIZE, "names": d, "this_cands": this_cands}, open(OUT, "w"), indent=1)
