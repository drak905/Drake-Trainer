import json
import os
import struct
import xml.etree.ElementTree as ET
import UnityPy

GAME_DATA = r"E:\GOGGalaxy\Symphonia\Symphonia_Data"
OUT_DIR = os.path.dirname(os.path.abspath(__file__))
ART_DIR = r"E:\002.Github\043.ReverseEngine\artifacts\symphonia"
os.makedirs(OUT_DIR, exist_ok=True)
os.makedirs(ART_DIR, exist_ok=True)


def read_unity_str(buf, off):
    n = struct.unpack_from("<i", buf, off)[0]
    off += 4
    s = buf[off:off + n].decode("utf-8", errors="replace")
    off += (n + 3) & ~3
    return s, off


def main():
    env = UnityPy.load(GAME_DATA)

    script_names = {}
    for obj in env.objects:
        if obj.type.name == "MonoScript":
            d = obj.read()
            script_names[obj.path_id] = d.m_ClassName

    loc_xml = ""
    places = []
    noble_data = {}
    exported_tex = []

    for obj in env.objects:
        t = obj.type.name
        if t == "TextAsset":
            d = obj.read()
            if d.m_Name == "LocalizationData":
                loc_xml = d.m_Script
        elif t == "Texture2D":
            d = obj.read()
            if d.m_Name in ("UI_ControlsENG_XBox", "UI_ControlsFR_XBox"):
                out_png = os.path.join(ART_DIR, f"{d.m_Name}.png")
                d.image.save(out_png)
                exported_tex.append((d.m_Name, d.m_Width, d.m_Height, out_png))
        elif t == "MonoBehaviour":
            raw = obj.get_raw_data()
            if len(raw) < 32:
                continue
            _, _, _, _, sc_pid = struct.unpack_from("<iqB3xiq", raw, 0)
            sn = script_names.get(sc_pid, "")
            if sn == "PlaceIndicationData":
                name, off = read_unity_str(raw, 28)
                fr, off = read_unity_str(raw, off)
                en, off = read_unity_str(raw, off)
                places.append({"asset": name, "French": fr, "English": en})
            elif sn == "CollectibleCounterScreen":
                # CollectibleCounterScreen fields after MonoBehaviour header (28 bytes):
                # m_Name (str), Menu.m_firstSelectedGameObject (12B), SelectableScreen fields, then:
                # List<string> m_englishNobleTitle, List<string> m_frenchNobleTitle, List<int> m_rankLimit
                # Extract directly by parsing serialized string lists after m_listBackgroundSelection
                # Wait: read_typetree fallback or structured offset scan
                try:
                    tree = obj.read_typetree()
                    noble_data = {
                        "m_englishNobleTitle": tree.get("m_englishNobleTitle", []),
                        "m_frenchNobleTitle": tree.get("m_frenchNobleTitle", []),
                        "m_rankLimit": tree.get("m_rankLimit", []),
                        "m_maxCollectible": tree.get("m_maxCollectible", 200),
                    }
                except Exception:
                    pass

    root = ET.fromstring(loc_xml)
    entries = {}
    for child in root:
        if child.tag == "version":
            continue
        if not child.tag.startswith("id"):
            continue
        tid = child.tag[2:]
        en = (child.findtext("English") or "").strip("\r\n")
        fr = (child.findtext("French") or "").strip("\r\n")
        sp = (child.findtext("Spanish") or "").strip("\r\n")
        entries[tid] = {"English": en, "French": fr, "Spanish": sp}

    payload = {
        "localization_count": len(entries),
        "entries": entries,
        "places": places,
        "collectible_ranks": noble_data,
    }
    out_json = os.path.join(OUT_DIR, "en_all.json")
    with open(out_json, "w", encoding="utf-8") as f:
        json.dump(payload, f, ensure_ascii=False, indent=2)

    print(f"Extracted {len(entries)} LocalizationData entries -> {out_json}")
    print(f"Places ({len(places)}):", places)
    print("Collectible ranks:", noble_data)
    for nm, w, h, p in exported_tex:
        print(f"Exported texture {nm} ({w}x{h}) -> {p}")


if __name__ == "__main__":
    main()
