"""Build the Crashlands trainer proxy DLL (winmm.dll, x64) with zig cc/c++ + MinHook + Dear ImGui.

    python build.py            -> out/winmm.dll          (the trainer)
    python build.py --probe    -> out-probe/winmm.dll    (dev probe: logs gml_Script_* calls, never shipped)
    python build.py --skipepic -> out-dbg/winmm.dll      (trainer + scratch-only launcher skip, never shipped)

Needs:  pip install ziglang==0.13.0.post1
        MinHook (BSD-2-Clause), Dear ImGui v1.91.9 (MIT): tools/minhook/minhook-master, tools/imgui
        or source/third_party/{minhook,imgui} in the portable package.  Override with CL_MINHOOK / CL_IMGUI.
"""
import os, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.environ.get("CL_ROOT", os.path.dirname(HERE))
SRC = os.path.join(HERE, "src")
PROBE = "--probe" in sys.argv
DBG = "--skipepic" in sys.argv
OUT = os.path.join(HERE, "out-probe" if PROBE else ("out-dbg" if DBG else "out"))
_tp = os.path.join(HERE, "third_party")
MH_ROOT = os.environ.get("CL_MINHOOK") or (os.path.join(_tp, "minhook") if os.path.isdir(os.path.join(_tp, "minhook")) else os.path.join(ROOT, "tools", "minhook", "minhook-master"))
IMGUI = os.environ.get("CL_IMGUI") or (os.path.join(_tp, "imgui") if os.path.isdir(os.path.join(_tp, "imgui")) else os.path.join(ROOT, "tools", "imgui"))
MH_SRC = os.path.join(MH_ROOT, "src")
ZIG = [sys.executable, "-m", "ziglang"]
TARGET = ["-target", "x86_64-windows-gnu"]
COMMON = ["-O2", "-Wall", "-DNDEBUG", "-fno-strict-aliasing"] + (["-DCL_SKIP_EPIC"] if DBG else [])
CXX = ["-std=c++17", "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics", "-DIMGUI_DISABLE_DEMO_WINDOWS", "-DIMGUI_DISABLE_DEBUG_TOOLS",
       "-DIMGUI_IMPL_WIN32_DISABLE_GAMEPAD", "-DIMGUI_DISABLE_WIN32_DEFAULT_IME_FUNCTIONS"]

def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    return r.returncode, (r.stdout or "") + (r.stderr or "")

def is_cpp(path):
    import re
    return bool(re.search(r"^\s*namespace\s+MH\b", open(path, encoding="utf-8", errors="replace").read(), re.M))

def main():
    os.makedirs(OUT, exist_ok=True)
    work = os.path.join(OUT, "_build")
    if os.path.isdir(work):
        def _f(func, path, _e): os.chmod(path, 0o700); func(path)
        shutil.rmtree(work, onexc=_f) if sys.version_info >= (3, 12) else shutil.rmtree(work, onerror=_f)
    os.makedirs(os.path.join(work, "mh", "src")); os.makedirs(os.path.join(work, "mh", "include"))
    mh_units = []
    for name in ("buffer", "hook", "trampoline"):
        s = os.path.join(MH_SRC, name + ".c"); cpp = is_cpp(s)
        d = os.path.join(work, "mh", "src", name + (".cpp" if cpp else ".c")); shutil.copy(s, d); mh_units.append((d, cpp))
    for name in ("buffer.h", "trampoline.h"):
        p = os.path.join(MH_SRC, name)
        if os.path.exists(p): shutil.copy(p, os.path.join(work, "mh", "src", name))
    shutil.copy(os.path.join(MH_ROOT, "include", "MinHook.h"), os.path.join(work, "mh", "include", "MinHook.h"))
    shutil.copytree(os.path.join(MH_SRC, "hde"), os.path.join(work, "mh", "src", "hde"))
    mh_units.append((os.path.join(work, "mh", "src", "hde", "hde64.c"), False))
    incs = ["-I", os.path.join(work, "mh", "include"), "-I", os.path.join(work, "mh", "src"), "-I", SRC, "-I", IMGUI, "-I", os.path.join(IMGUI, "backends")]
    if PROBE:
        units = [(os.path.join(SRC, "cl_probe.c"), False)] + mh_units
        libs = ["-lkernel32"]
    else:
        units = [(os.path.join(SRC, "cl_main.c"), False), (os.path.join(SRC, "cl_overlay.cpp"), True)]
        for n in ("imgui.cpp", "imgui_draw.cpp", "imgui_tables.cpp", "imgui_widgets.cpp"): units.append((os.path.join(IMGUI, n), True))
        for n in ("imgui_impl_win32.cpp", "imgui_impl_dx11.cpp"): units.append((os.path.join(IMGUI, "backends", n), True))
        units += mh_units
        libs = ["-luser32", "-lkernel32", "-lgdi32", "-limm32", "-lole32", "-ldwmapi"]
    jobs = []; objs = []
    for i, (path, cpp) in enumerate(units):
        obj = os.path.join(work, "%02d_%s.o" % (i, os.path.splitext(os.path.basename(path))[0])); objs.append(obj)
        jobs.append((path, ZIG + (["c++"] if cpp else ["cc"]) + TARGET + ["-c"] + COMMON + (CXX if cpp else []) + incs + ["-o", obj, path]))
    failed = False
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as ex:
        for (path, cmd), (rc, out) in zip(jobs, ex.map(lambda j: run(j[1]), jobs)):
            if out.strip() and os.path.basename(path).startswith("cl_"): sys.stdout.write("== %s\n%s\n" % (os.path.basename(path), out))
            if rc != 0: failed = True; sys.stdout.write("COMPILE FAILED: %s\n%s\n" % (path, out))
    if failed: print("BUILD FAILED"); return 1
    shutil.copy(os.path.join(SRC, "winmm.def"), os.path.join(work, "winmm.def"))
    dll = os.path.join(OUT, "winmm.dll")
    rc, out = run(ZIG + ["cc"] + TARGET + ["-shared", "-O2", "-s", "-o", dll] + objs + [os.path.join(work, "winmm.def")] + libs)
    sys.stdout.write(out)
    if rc != 0: print("LINK FAILED", rc); return rc
    print("built", dll, os.path.getsize(dll), "bytes")
    return 0

if __name__ == "__main__": sys.exit(main())
