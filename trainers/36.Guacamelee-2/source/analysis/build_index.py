"""Linear sweep of .text; index RIP-relative targets and call targets. Output: idx.pkl"""
import pickle, collections, sys, time
from pe_lib import Img
from capstone.x86 import X86_OP_MEM

img = Img()
t = time.time()
rip = collections.defaultdict(list)   # target va -> [insn va]
calls = collections.defaultdict(list)  # target va -> [call site va]
name, va, vs, po, ps, ch = img.sec(".text")
code = img.data[po:po + ps]
off = 0
n = 0
md = img.md
while off < len(code):
    got = 0
    for ins in md.disasm(code[off:off + 0x40000], va + off):
        got += 1
        n += 1
        off = ins.address + ins.size - va
        if ins.mnemonic in ("call", "jmp") and ins.op_str.startswith("0x"):
            try:
                calls[int(ins.op_str, 16)].append(ins.address)
            except ValueError:
                pass
        for op in ins.operands:
            if op.type == X86_OP_MEM and op.mem.base == 41:  # X86_REG_RIP
                rip[ins.address + ins.size + op.mem.disp].append(ins.address)
    if not got:
        off += 1
print("insns", n, "time", time.time() - t)
pickle.dump((dict(rip), dict(calls)), open("idx.pkl", "wb"))
