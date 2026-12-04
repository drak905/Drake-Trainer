"""Gate 1 offline: every signature in g2_trainer.c must match exactly once in the given Game64.exe.  usage: chk_sigs.py EXE [EXE...]"""
import re, sys, hashlib

SRC = r"E:\002.Github\043.ReverseEngine\tools\guac2\trainer\src\g2_trainer.c"
sigs = dict(re.findall(r'static const char (SIG_\w+)\[\]\s*=\s*"([^"]+)";', open(SRC, encoding="utf-8").read()))


def sections(data):
    import struct
    e = struct.unpack_from("<I", data, 0x3C)[0]
    nsec = struct.unpack_from("<H", data, e + 6)[0]
    opt = struct.unpack_from("<H", data, e + 20)[0]
    base = struct.unpack_from("<Q", data, e + 24 + 24)[0]
    off = e + 24 + opt
    out = []
    for i in range(nsec):
        name = data[off:off + 8].rstrip(b"\0").decode()
        vs, va, rs, ro, _, _, _, _, ch = struct.unpack_from("<IIIIIIHHI", data, off + 8)
        out.append((name, base + va, vs, ro, rs, ch))
        off += 40
    return base, out


for path in sys.argv[1:]:
    data = open(path, "rb").read()
    print(path, hashlib.sha256(data).hexdigest().upper())
    base, secs = sections(data)
    for nm, s in sigs.items():
        pat = b"".join(re.escape(bytes([int(t, 16)])) if t != "??" else b"." for t in s.split())
        rx = re.compile(pat, re.S)
        hits = []
        for name, va, vs, ro, rs, ch in secs:
            if ch & 0x20000000:
                for m in rx.finditer(data[ro:ro + rs]):
                    hits.append(va + m.start())
        print("  %-12s %d %s" % (nm, len(hits), [hex(h) for h in hits[:2]]))
