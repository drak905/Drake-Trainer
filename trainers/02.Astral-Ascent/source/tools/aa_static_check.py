"""Static check: does the AA trainer's fixed-RVA layout still hold in a given Astral Ascent.exe?
Checks the 5 hooked call sites (E8 rel32 -> aura getter RVA) and PE section layout. Read-only."""
import struct, sys

GETTER = 0x439BA40
SITES = [0x337F6A1, 0x337FA7F, 0x1503825, 0x3327702, 0x3327717]
THIS_RVA = 0xA61AD08

def load(path):
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3C)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    optsz = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<Q', d, pe + 24 + 24)[0]
    secs = []
    off = pe + 24 + optsz
    for i in range(nsec):
        name = d[off:off+8].rstrip(b'\0').decode()
        vsz, va, rsz, rptr = struct.unpack_from('<IIII', d, off + 8)
        secs.append((name, va, vsz, rptr, rsz))
        off += 40
    return d, base, secs

def rva2off(secs, rva):
    for name, va, vsz, rptr, rsz in secs:
        if va <= rva < va + max(vsz, rsz):
            return name, rptr + (rva - va)
    return None, None

for path in sys.argv[1:]:
    d, base, secs = load(path)
    print('==', path, 'size', len(d), 'imagebase', hex(base))
    for s in secs:
        print('  sec %-8s va=%08x vsz=%08x raw=%08x rsz=%08x' % s)
    name, off = rva2off(secs, THIS_RVA)
    print('  THIS_RVA %x ->' % THIS_RVA, name)
    ok = 0
    for r in SITES:
        n, o = rva2off(secs, r)
        if o is None or o + 5 > len(d):
            print('  site %x: unmapped' % r); continue
        op = d[o]
        rel = struct.unpack_from('<i', d, o + 1)[0]
        tgt = r + 5 + rel
        good = (op == 0xE8 and tgt == GETTER)
        ok += good
        print('  site %x (%s): opcode %02x target %x %s' % (r, n, op, tgt, 'OK' if good else 'MISMATCH'))
    print('  call sites OK: %d/5' % ok)
