"""Build the Midnight Fight Express Vietnamese plugin (winmm.dll proxy) with zig cc + MinHook.
Usage: python build.py [source.c ...]   (default: src/mvi.c)"""
import os, re, shutil, subprocess, sys

ROOT = r"E:\002.Github\043.ReverseEngine"
HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "src")
OUT = os.path.join(HERE, "out")
MH_SRC = os.path.join(ROOT, "tools", "minhook", "minhook-master", "src")


def main():
    subprocess.check_call([sys.executable, os.path.join(HERE, "gen_proxy.py")])
    os.makedirs(OUT, exist_ok=True)
    work = os.path.join(OUT, "_build")
    os.makedirs(os.path.join(work, "src"), exist_ok=True)
    os.makedirs(os.path.join(work, "include"), exist_ok=True)
    mh = []
    for name in ("buffer", "hook", "trampoline"):
        d = os.path.join(work, "src", name + ".c")
        shutil.copy(os.path.join(MH_SRC, name + ".c"), d)
        mh.append(d)
    for name in ("buffer.h", "trampoline.h"):
        shutil.copy(os.path.join(MH_SRC, name), os.path.join(work, "src", name))
    shutil.copy(os.path.join(MH_SRC, "..", "include", "MinHook.h"), os.path.join(work, "include", "MinHook.h"))
    shutil.copytree(os.path.join(MH_SRC, "hde"), os.path.join(work, "src", "hde"), dirs_exist_ok=True)
    for f in os.listdir(SRC):
        shutil.copy(os.path.join(SRC, f), os.path.join(work, f))

    dll = os.path.join(OUT, "winmm.dll")
    mains = [os.path.join(work, "mvi.c"), os.path.join(work, "mvi_il2cpp.c")]
    cmd = ["python", "-m", "ziglang", "cc", "-target", "x86_64-windows-gnu", "-shared", "-O2", "-Wall", "-Wextra",
           "-Wno-unused-parameter", "-I", os.path.join(work, "include"), "-I", os.path.join(work, "src"), "-I", work,
           "-o", dll] + mains + mh + [os.path.join(work, "src", "hde", "hde64.c"), os.path.join(work, "winmm.def"),
           "-luser32", "-lkernel32"]
    r = subprocess.run(cmd, capture_output=True, text=True)
    sys.stdout.write(r.stdout); sys.stderr.write(r.stderr)
    if r.returncode != 0:
        print("BUILD FAILED (%d)" % r.returncode)
        return r.returncode
    print("built", dll, os.path.getsize(dll), "bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())

