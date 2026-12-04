"""Build the Vietnamese-enabled Game64.exe from the vanilla Game64.exe (Guacamelee! 2, Epic build 2023-07-07).

Vietnamese uses the unused language id 7 (ChineseTraditional).  Edits:
  1. Options > Language list builder (0x1404CC8C0): a 10th entry (text key ChineseTraditionalLang -> "Tiếng Việt"),
     list-index -> language-id table moved to the new section (10 entries), loop bound 9 -> 10.
  2. Language-select click handler (0x1404CAE9F): uses the new table.
  3. Font script choice (3 functions): language id 7 no longer maps to the missing "chinesetrad" script but to Latin
     (the Latin .fnt fonts of misc.dat carry the added Vietnamese glyphs).
New section ".viet" (RVA 0x789000): wide key string, id table, code cave.

usage: python patch_exe64.py <vanilla Game64.exe> <out Game64.exe>
"""
import hashlib
import struct
import sys

VANILLA_SHA256 = '06E0E9646B3B5F67A855EFBAE9CD1A6DA708176E4FD5EF634E7AB711258B1976'
IB = 0x140000000


def rel32(after, dst):
    return struct.pack('<i', dst - after)


def build(data):
    data = bytearray(data)
    pe = struct.unpack_from('<I', data, 0x3C)[0]
    assert data[pe:pe + 4] == b'PE\0\0'
    nsec = struct.unpack_from('<H', data, pe + 6)[0]
    opt_size = struct.unpack_from('<H', data, pe + 20)[0]
    opt = pe + 24
    sec_tab = opt + opt_size
    assert nsec == 8
    secs = []
    for i in range(nsec):
        o = sec_tab + 40 * i
        name = bytes(data[o:o + 8]).rstrip(b'\0')
        vsize, va, rsize, roff = struct.unpack_from('<IIII', data, o + 8)
        secs.append((name, va, vsize, roff, rsize))

    def va2off(va):
        rva = va - IB
        for _, sva, vs, roff, rs in secs:
            if sva <= rva < sva + max(vs, rs):
                return rva - sva + roff
        raise ValueError(hex(va))

    last = secs[-1]
    assert last[0] == b'.rsrc'
    new_rva = (last[1] + last[2] + 0xFFF) & ~0xFFF
    assert new_rva == 0x789000, hex(new_rva)
    new_va = IB + new_rva
    file_end = len(data)
    assert file_end == last[3] + last[4], 'unexpected overlay data'
    assert sec_tab + 40 * (nsec + 1) <= min(s[3] for s in secs), 'no room for a section header'

    KEY = new_va + 0x00          # L"ChineseTraditionalLang"
    TABLE = new_va + 0x40        # 10 x dword: list index -> language id
    CODE = new_va + 0x80

    blob = bytearray(0x200)
    k = 'ChineseTraditionalLang'.encode('utf-16-le') + b'\0\0'
    blob[0:len(k)] = k
    for i, v in enumerate([0, 1, 2, 3, 4, 5, 9, 8, 10, 7]):
        struct.pack_into('<I', blob, 0x40 + 4 * i, v)

    FN_GETTEXT, FN_ADDITEM, BACK = 0x140522220, 0x140098B30, 0x1404CCA41
    c = bytearray()

    def here():
        return CODE + len(c)

    c += b'\x48\x8D\x0D' + rel32(here() + 7, KEY)                    # lea rcx,[KEY]
    c += b'\xE8' + rel32(here() + 5, FN_GETTEXT)                      # call GetText
    c += b'\x48\x8B\x8E\x40\x01\x00\x00'                              # mov rcx,[rsi+0x140]
    c += b'\x48\x89\xC2'                                              # mov rdx,rax
    c += b'\xE8' + rel32(here() + 5, FN_ADDITEM)                      # call AddListItem
    c += b'\x8B\x8E\xB0\x03\x00\x00'                                  # mov ecx,[rsi+0x3b0]   (original)
    c += b'\x48\x8D\x05' + rel32(here() + 7, TABLE)                   # lea rax,[TABLE]       (was old table)
    c += b'\xE9' + rel32(here() + 5, BACK)                            # jmp back to cmp [rax],ecx
    blob[0x80:0x80 + len(c)] = c

    def patch(va, old, new):
        o = va2off(va)
        assert bytes(data[o:o + len(old)]) == old, 'vanilla bytes differ at %x: %s' % (va, bytes(data[o:o + len(old)]).hex())
        assert len(old) == len(new)
        data[o:o + len(new)] = new

    # 1. list builder: replace "mov ecx,[rsi+0x3b0]; lea rax,[old table]" by a jump into the cave
    old = b'\x8B\x8E\xB0\x03\x00\x00' + b'\x48\x8D\x05' + struct.pack('<i', 0x14064BCF0 - 0x1404CCA41)
    patch(0x1404CCA34, old, b'\xE9' + rel32(0x1404CCA34 + 5, CODE) + b'\x90' * 8)
    patch(0x1404CCA4B, b'\x83\xFB\x09', b'\x83\xFB\x0A')              # cmp ebx,9 -> 10
    # 2. click handler: lea r14,[old table] -> new table
    patch(0x1404CAE9F, b'\x4C\x8D\x35' + struct.pack('<i', 0x14064BCF0 - 0x1404CAEA6),
          b'\x4C\x8D\x35' + rel32(0x1404CAEA6, TABLE))
    # 3. font script selection: language 7 -> never matches, so Latin (script 0)
    patch(0x1400873AB, b'\x83\xF8\x07', b'\x83\xF8\x7F')
    patch(0x1400887FF, b'\x83\xF8\x07', b'\x83\xF8\x7F')
    patch(0x1400901F7, b'\x83\xFB\x07', b'\x83\xFB\x7F')
    patch(0x140090223, b'\x83\xF8\x07', b'\x83\xF8\x7F')

    o = sec_tab + 40 * nsec
    hdr = b'.viet\0\0\0' + struct.pack('<IIIIIIHHI', 0x200, new_rva, 0x200, file_end, 0, 0, 0, 0, 0x60000020)
    data[o:o + 40] = hdr
    struct.pack_into('<H', data, pe + 6, nsec + 1)
    struct.pack_into('<I', data, opt + 56, new_rva + 0x1000)      # SizeOfImage
    data += blob
    return bytes(data)


def main():
    src, dst = sys.argv[1:3]
    d = open(src, 'rb').read()
    h = hashlib.sha256(d).hexdigest().upper()
    if h != VANILLA_SHA256:
        print('ERROR: input is not the known vanilla build (sha256 %s)' % h)
        sys.exit(2)
    out = build(d)
    open(dst, 'wb').write(out)
    print('wrote', dst, len(out), hashlib.sha256(out).hexdigest().upper())


if __name__ == '__main__':
    main()
