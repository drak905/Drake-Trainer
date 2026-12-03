#!/usr/bin/env python3
"""locres3.py - read/write UE5 .locres (version 3, Optimized_CityHash64_UTF16).

Strategy: never recompute hashes. Namespace/key/source hashes are kept verbatim from the original
file; only the localized string array is rewritten. Entry order is kept, so a file with unchanged
strings round-trips byte for byte.

Layout: magic(16) u8 ver, i64 arrayOffset, u32 totalEntries, u32 nsCount,
  nsCount x { u32 nsHash, FString ns, u32 keyCount, keyCount x { u32 keyHash, FString key, u32 srcHash, i32 strIdx } },
  [arrayOffset] i32 count, count x { FString text, i32 refCount }
"""
import struct

MAGIC = bytes.fromhex("0E147475674A03FC4A15909DC3377F1B")


def fstr(s):
    if all(ord(c) < 0x80 for c in s):
        raw = s.encode("ascii") + b"\0"
        return struct.pack("<i", len(raw)) + raw
    raw = s.encode("utf-16-le") + b"\0\0"
    return struct.pack("<i", -(len(raw) // 2)) + raw


def _rstr(d, p):
    n = struct.unpack_from("<i", d, p)[0]
    p += 4
    if n >= 0:
        return d[p:p + n - 1].decode("latin-1"), p + n
    n = -n
    return d[p:p + 2 * n - 2].decode("utf-16-le"), p + 2 * n


def read(path):
    """-> (ver, [ (nsHash, ns, [ (keyHash, key, srcHash, text) ]) ])"""
    d = open(path, "rb").read()
    assert d[:16] == MAGIC, "bad magic"
    ver = d[16]
    arr_off = struct.unpack_from("<q", d, 17)[0]
    p = arr_off
    cnt = struct.unpack_from("<i", d, p)[0]
    p += 4
    strs = []
    for _ in range(cnt):
        s, p = _rstr(d, p)
        p += 4
        strs.append(s)
    assert p == len(d), "trailing bytes %d" % (len(d) - p)
    off = 25
    total, nsc = struct.unpack_from("<II", d, off)
    off += 8
    out = []
    n = 0
    for _ in range(nsc):
        nh = struct.unpack_from("<I", d, off)[0]
        off += 4
        ns, off = _rstr(d, off)
        kc = struct.unpack_from("<I", d, off)[0]
        off += 4
        ents = []
        for _ in range(kc):
            kh = struct.unpack_from("<I", d, off)[0]
            off += 4
            k, off = _rstr(d, off)
            sh, idx = struct.unpack_from("<Ii", d, off)
            off += 8
            ents.append((kh, k, sh, strs[idx]))
            n += 1
        out.append((nh, ns, ents))
    assert off == arr_off, (off, arr_off)
    assert n == total, (n, total)
    return ver, out


def write(path, ver, data):
    strings, index, refs = [], {}, []
    body = bytearray()
    total = sum(len(e) for _, _, e in data)
    body += struct.pack("<II", total, len(data))
    for nh, ns, ents in data:
        body += struct.pack("<I", nh) + fstr(ns) + struct.pack("<I", len(ents))
        for kh, k, sh, text in ents:
            if text not in index:
                index[text] = len(strings)
                strings.append(text)
                refs.append(0)
            i = index[text]
            refs[i] += 1
            body += struct.pack("<I", kh) + fstr(k) + struct.pack("<Ii", sh, i)
    arr_off = 25 + len(body)
    arr = bytearray(struct.pack("<i", len(strings)))
    for s, r in zip(strings, refs):
        arr += fstr(s) + struct.pack("<i", r)
    open(path, "wb").write(MAGIC + bytes([ver]) + struct.pack("<q", arr_off) + bytes(body) + bytes(arr))
    return total, len(strings)
