"""Assemble macos/payload/UnityPlayer.dylib + SHA256SUMS.txt + packages/DownInBermuda-Vietnamese-macOS-v1.zip.

    python3 tools/build_pack.py          (run build.py first)
"""
import hashlib
import os
import shutil
import stat
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
SRC_DIR = os.path.dirname(HERE)                              # macos/source
MAC_DIR = os.path.dirname(SRC_DIR)                           # translations/DownInBermuda-Vietnamese-v1/macos
VI_DIR = os.path.dirname(MAC_DIR)                            # translations/DownInBermuda-Vietnamese-v1
REPO_DIR = os.path.dirname(os.path.dirname(VI_DIR))          # Drake-Trainer
ZIP = os.path.join(REPO_DIR, "packages", "DownInBermuda-Vietnamese-macOS-v1.zip")
ROOT_NAME = "DownInBermuda-Vietnamese-macOS-v1"


def sha(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest().upper()


def should_skip(rel):
    parts = rel.split("/")
    if ".DS_Store" in parts or "__pycache__" in parts:
        return True
    if len(parts) >= 2 and parts[0] == "source" and parts[1] == "out":
        return True
    if rel == "SHA256SUMS.txt":
        return True
    return False


def main():
    dylib = os.path.join(SRC_DIR, "out", "UnityPlayer.dylib")
    if not os.path.exists(dylib):
        print("build first: python3 build.py")
        return 1

    payload_dir = os.path.join(MAC_DIR, "payload")
    os.makedirs(payload_dir, exist_ok=True)
    shutil.copy2(dylib, os.path.join(payload_dir, "UnityPlayer.dylib"))

    files = []
    for dp, _ds, fs in os.walk(MAC_DIR):
        for f in sorted(fs):
            p = os.path.join(dp, f)
            rel = os.path.relpath(p, MAC_DIR).replace(os.sep, "/")
            if should_skip(rel):
                continue
            files.append((p, rel))

    files.sort(key=lambda t: t[1].lower())
    sums_path = os.path.join(MAC_DIR, "SHA256SUMS.txt")
    with open(sums_path, "w", newline="\n") as out:
        for p, rel in files:
            out.write("%s  %s\n" % (sha(p), rel))

    os.makedirs(os.path.dirname(ZIP), exist_ok=True)
    if os.path.exists(ZIP):
        os.remove(ZIP)

    with zipfile.ZipFile(ZIP, "w", zipfile.ZIP_DEFLATED) as z:
        for p, rel in files + [(sums_path, "SHA256SUMS.txt")]:
            arcname = "%s/%s" % (ROOT_NAME, rel)
            st = os.stat(p)
            zi = zipfile.ZipInfo.from_file(p, arcname)
            mode = stat.S_IMODE(st.st_mode)
            if rel.endswith((".sh", ".command", ".dylib", ".py")):
                mode |= 0o755
            zi.external_attr = (stat.S_IFREG | mode) << 16
            with open(p, "rb") as src_f:
                z.writestr(zi, src_f.read())

    print("pack:", MAC_DIR, "files:", len(files) + 1)
    print("zip :", ZIP, os.path.getsize(ZIP), "bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
