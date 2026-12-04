"""Assemble portable-patch/DownInBermuda-Trainer-v1 (+ .zip + SHA256SUMS.txt) from the build output.

    python tools/build_pack.py          (run build.py first)
"""
import hashlib
import os
import shutil
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
TR = os.path.dirname(HERE)                                   # artifacts/bermuda/trainer
ROOT = os.environ.get("BM_ROOT", r"E:\002.Github\043.ReverseEngine")
PACK = os.path.join(ROOT, "portable-patch", "DownInBermuda-Trainer-v1")
ZIP = PACK + ".zip"
MH = os.path.join(ROOT, "tools", "minhook", "minhook-master")
IMGUI = os.path.join(ROOT, "tools", "imgui")


def rmtree(p):
    if os.path.isdir(p):
        def force(f, path, _e):
            os.chmod(path, 0o700)
            f(path)
        shutil.rmtree(p, onexc=force) if sys.version_info >= (3, 12) else shutil.rmtree(p, onerror=force)


def sha(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest().upper()


def main():
    dll = os.path.join(TR, "out", "version.dll")
    if not os.path.exists(dll):
        print("build first: python build.py")
        return 1
    rmtree(PACK)
    os.makedirs(os.path.join(PACK, "payload"))
    shutil.copy(dll, os.path.join(PACK, "payload", "version.dll"))
    for n in ("Install.bat", "Uninstall.bat", "install.ps1", "uninstall.ps1"):
        shutil.copy(os.path.join(TR, "pack", n), os.path.join(PACK, n))
    readme = os.path.join(TR, "pack", "README.md")
    if os.path.exists(readme):
        shutil.copy(readme, os.path.join(PACK, "README.md"))

    # source (what is needed to rebuild)
    src = os.path.join(PACK, "source")
    shutil.copytree(os.path.join(TR, "src"), os.path.join(src, "src"),
                    ignore=shutil.ignore_patterns("*.todo"))
    shutil.copy(os.path.join(TR, "build.py"), os.path.join(src, "build.py"))
    os.makedirs(os.path.join(src, "tools"))
    for n in ("splice_overlay.py", "menu_block.cpp.txt", "build_pack.py"):
        shutil.copy(os.path.join(HERE, n), os.path.join(src, "tools", n))
    tp = os.path.join(src, "third_party")
    shutil.copytree(os.path.join(MH, "src"), os.path.join(tp, "minhook", "src"))
    shutil.copytree(os.path.join(MH, "include"), os.path.join(tp, "minhook", "include"))
    for lic in os.listdir(MH):
        if lic.upper().startswith("LICENSE"):
            shutil.copy(os.path.join(MH, lic), os.path.join(tp, "minhook", lic))
    os.makedirs(os.path.join(tp, "imgui", "backends"))
    for n in os.listdir(IMGUI):
        if n.startswith(("imgui", "imconfig", "imstb")) and n.endswith((".h", ".cpp")):
            shutil.copy(os.path.join(IMGUI, n), os.path.join(tp, "imgui", n))
        if n.upper().startswith("LICENSE"):
            shutil.copy(os.path.join(IMGUI, n), os.path.join(tp, "imgui", n))
    for n in ("imgui_impl_win32.cpp", "imgui_impl_win32.h", "imgui_impl_dx11.cpp", "imgui_impl_dx11.h"):
        shutil.copy(os.path.join(IMGUI, "backends", n), os.path.join(tp, "imgui", "backends", n))

    # hashes of every file except SHA256SUMS itself
    lines = []
    for dp, _d, fs in os.walk(PACK):
        for f in sorted(fs):
            p = os.path.join(dp, f)
            rel = os.path.relpath(p, PACK).replace("/", "\\")
            if rel == "SHA256SUMS.txt":
                continue
            lines.append("%s  %s" % (sha(p), rel))
    lines.sort(key=lambda s: s.split("  ", 1)[1].lower())
    open(os.path.join(PACK, "SHA256SUMS.txt"), "w", newline="\r\n").write("\n".join(lines) + "\n")

    if os.path.exists(ZIP):
        os.remove(ZIP)
    with zipfile.ZipFile(ZIP, "w", zipfile.ZIP_DEFLATED) as z:
        for dp, _d, fs in os.walk(PACK):
            for f in fs:
                p = os.path.join(dp, f)
                z.write(p, os.path.join("DownInBermuda-Trainer-v1", os.path.relpath(p, PACK)))
    print("pack:", PACK, "files:", len(lines) + 1)
    print("zip :", ZIP, os.path.getsize(ZIP), "bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
