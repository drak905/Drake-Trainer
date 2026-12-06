"""Extract all 315 entries from Duck Paradox's LanguageDictionary MonoBehaviour."""
import json, os, struct, UnityPy

SHARED0 = r"E:\GOGGalaxy\Duck Paradox\Duck Paradox_Data\sharedassets0.assets"
OUT = r"E:\002.Github\043.ReverseEngine\artifacts\duckparadox\vi\en_all.json"
LANGS = ["ENG", "SPA", "LAT", "FRE", "GER", "RUS", "BRZ", "KOR", "JAP", "CHS"]

def read_str(buf, pos):
    n = struct.unpack_from("<i", buf, pos)[0]; pos += 4
    s = buf[pos:pos+n].decode("utf-8", errors="replace"); pos += n
    pos = (pos + 3) & ~3
    return s, pos

env = UnityPy.load(SHARED0)
for obj in env.objects:
    if obj.type.name != "MonoBehaviour":
        continue
    try:
        d = obj.read(check_read=False)
        sc = d.m_Script.read() if d.m_Script.path_id else None
    except Exception:
        continue
    if sc and sc.m_ClassName == "LanguageDictionary":
        raw = obj.get_raw_data()
        pos = 28
        nm, pos = read_str(raw, pos)
        cnt = struct.unpack_from("<i", raw, pos)[0]; pos += 4
        out = []
        for idx in range(cnt):
            k, pos = read_str(raw, pos)
            tcnt = struct.unpack_from("<i", raw, pos)[0]; pos += 4
            ts = []
            for _ in range(tcnt):
                t, pos = read_str(raw, pos)
                ts.append(t)
            out.append({
                "id": idx,
                "key": k,
                "en": ts[0] if ts else "",
                "langs": dict(zip(LANGS, ts))
            })
        assert pos == len(raw), f"Trailing bytes: {pos} != {len(raw)}"
        os.makedirs(os.path.dirname(OUT), exist_ok=True)
        with open(OUT, "w", encoding="utf-8", newline="\n") as f:
            json.dump(out, f, ensure_ascii=False, indent=2)
        print(f"Extracted {len(out)} keys to {OUT}")
        break
