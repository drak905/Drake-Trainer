"""Patch Spelunky.exe (GOG gog-9): read the Italian slot (Language==2) as UTF-8.
Usage: patch_exe.py <in.exe> <out.exe>
The exe is ASLR-relocated, so the patch must not contain absolute addresses and must not overwrite a relocated field.
Hook: VA 0x460540 'lea eax,[esp+0x14] ; push eax' (5 bytes, no relocation inside) becomes 'jmp stub'.
At that point the CRT call _wfopen(name, mode, ...) has pushed the mode pointer (original push 0x5023dc, relocated by the loader, left untouched).
Stub (in the 0xCC padding between two functions, position independent):
    cmp dword ptr [ebp+0xC],2      ; Language == 2 ?
    jne skip
    call $+5 ; pop ecx ; lea ecx,[ecx+disp] ; mov [esp],ecx      ; replace the mode pointer by "r, ccs=UTF-8" (ANSI string: the game calls the narrow fopen_s) (next to the stub)
  skip: lea eax,[esp+0x14] ; push eax ; jmp 0x460545               ; the two original instructions, then back
Other languages keep the old mode. PE checksum recomputed."""
import sys, struct, hashlib, re, pefile

VANILLA = 'f2c2d4303826341e85c85232bb654413c774e79e22204597b048e92401cfbe29'
ORIG = bytes.fromhex('8d44241450')
HOOK_VA = 0x460540
RET_VA = 0x460545
TEXT_RAW = 0x400
TEXT_RVA = 0x1000
BASE = 0x400000
import os
MODE = os.environ.get('SP_MODE', 'r, ccs=UTF-8')

def build(d):
    d = bytearray(d)
    assert hashlib.sha256(d).hexdigest() == VANILLA, 'not the vanilla GOG exe'
    hook_off = HOOK_VA - BASE - TEXT_RVA + TEXT_RAW
    assert bytes(d[hook_off:hook_off + 5]) == ORIG
    text = bytes(d[TEXT_RAW:TEXT_RAW + 0xfe77a])
    m = next(re.finditer(rb'\xcc{70,}', text))
    cave_off = TEXT_RAW + m.start()
    S = BASE + TEXT_RVA + m.start()
    s = bytearray()
    s += b'\x83\x7d\x0c\x02'            # cmp dword ptr [ebp+0xC],2
    s += b'\x75\x0c'                    # jne skip (+12)
    s += b'\xe8\x00\x00\x00\x00'        # call $+5
    s += b'\x59'                        # pop ecx  (ecx = S+11)
    s += b'\x8d\x49\x11'                # lea ecx,[ecx+17]  -> S+28
    s += b'\x89\x0c\x24'                # mov [esp],ecx
    assert len(s) == 18
    s += ORIG[:4] + ORIG[4:]            # skip: lea eax,[esp+0x14] ; push eax
    s += b'\xe9' + struct.pack('<i', RET_VA - (S + len(s) + 5))
    assert len(s) == 28, len(s)
    s += MODE.encode('ascii') + b'\x00'
    assert len(s) <= m.end() - m.start() - 2
    assert set(d[cave_off:cave_off + len(s)]) == {0xcc}
    d[cave_off:cave_off + len(s)] = s
    d[hook_off:hook_off + 5] = b'\xe9' + struct.pack('<i', S - (HOOK_VA + 5))
    # no relocation entry may sit inside the bytes we wrote
    pe = pefile.PE(data=bytes(d))
    lo_h, hi_h = HOOK_VA - BASE, HOOK_VA - BASE + 5
    lo_c, hi_c = S - BASE, S - BASE + len(s)
    for blk in pe.DIRECTORY_ENTRY_BASERELOC:
        for e in blk.entries:
            if e.type and ((lo_h - 3) <= e.rva < hi_h or (lo_c - 3) <= e.rva < hi_c):
                raise SystemExit(f'relocation entry at rva {e.rva:#x} touches the patch')
    pe.OPTIONAL_HEADER.CheckSum = pe.generate_checksum()
    return pe.write(), S

if __name__ == '__main__':
    d = open(sys.argv[1], 'rb').read()
    out, va = build(d)
    open(sys.argv[2], 'wb').write(out)
    print('cave va', hex(va), 'sha256', hashlib.sha256(out).hexdigest(), 'diff bytes',
          sum(1 for a, b in zip(d, out) if a != b))



