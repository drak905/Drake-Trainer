"""Build the Disco Elysium macOS Universal (arm64 + x86_64) trainer proxy (GameAssembly.dylib).

    python3 build.py            -> out/GameAssembly.dylib

Needs:  Apple Command Line Tools (clang, clang++, lipo, codesign)
        Dear ImGui v1.91.9 + imgui_impl_metal in source/third_party/imgui
"""
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "src")
OUT = os.environ.get("DE_OUT", os.path.join(HERE, "out"))
IMGUI = os.environ.get("DE_IMGUI", os.path.join(HERE, "third_party", "imgui"))

ARCHES = ("arm64", "x86_64")
MIN_MACOS = "-mmacosx-version-min=12.0"
COMMON = ["-O2", "-Wall", "-Wextra", "-DNDEBUG", "-fno-strict-aliasing", "-fvisibility=hidden", MIN_MACOS]
CXX_FLAGS = [
    "-std=c++17", "-fno-exceptions", "-fno-rtti",
    "-DIMGUI_DISABLE_DEMO_WINDOWS", "-DIMGUI_DISABLE_DEBUG_TOOLS",
]
OBJCXX_FLAGS = ["-x", "objective-c++", "-fobjc-arc"] + CXX_FLAGS
FRAMEWORKS = [
    "-framework", "Metal",
    "-framework", "QuartzCore",
    "-framework", "AppKit",
    "-framework", "Foundation",
    "-framework", "CoreGraphics",
]


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    return r.returncode, (r.stdout or "") + (r.stderr or "")


def build_arch(arch, work):
    arch_dir = os.path.join(work, arch)
    os.makedirs(arch_dir, exist_ok=True)
    arch_flag = ["-arch", arch]
    incs = ["-I", SRC, "-I", IMGUI, "-I", os.path.join(IMGUI, "backends")]

    units = [
        (os.path.join(SRC, "de_trainer_mac.c"), "c", []),
        (os.path.join(SRC, "de_game_mac.c"), "c", []),
        (os.path.join(SRC, "de_il2cpp.c"), "c", []),
        (os.path.join(SRC, "de_hook_mac.c"), "c", []),
        (os.path.join(SRC, "de_overlay_mac.mm"), "mm", []),
        (os.path.join(IMGUI, "imgui.cpp"), "cpp", []),
        (os.path.join(IMGUI, "imgui_draw.cpp"), "cpp", []),
        (os.path.join(IMGUI, "imgui_tables.cpp"), "cpp", []),
        (os.path.join(IMGUI, "imgui_widgets.cpp"), "cpp", []),
        (os.path.join(IMGUI, "backends", "imgui_impl_metal.mm"), "mm", []),
    ]
    if arch == "x86_64":
        units.append((os.path.join(SRC, "hde", "hde64.c"), "c", ["-Wno-unused-parameter"]))

    objs, jobs = [], []
    for i, (path, kind, extra) in enumerate(units):
        obj = os.path.join(arch_dir, "%02d_%s.o" % (i, os.path.splitext(os.path.basename(path))[0]))
        objs.append(obj)
        if kind == "c":
            cmd = ["clang"] + arch_flag + ["-c"] + COMMON + extra + incs + ["-o", obj, path]
        elif kind == "cpp":
            cmd = ["clang++"] + arch_flag + ["-c"] + COMMON + CXX_FLAGS + extra + incs + ["-o", obj, path]
        else:
            cmd = ["clang++"] + arch_flag + ["-c"] + COMMON + OBJCXX_FLAGS + extra + incs + ["-o", obj, path]
        jobs.append((path, cmd))

    failed = False
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as ex:
        for (path, _cmd), (rc, out) in zip(jobs, ex.map(lambda j: run(j[1]), jobs)):
            name = os.path.basename(path)
            if out.strip() and name.startswith("de_"):
                sys.stdout.write("== [%s] %s\n%s\n" % (arch, name, out))
            if rc != 0:
                failed = True
                sys.stdout.write("COMPILE FAILED [%s]: %s\n%s\n" % (arch, path, out))
    if failed:
        return None

    stub_c = os.path.join(arch_dir, "_reexport_stub.c")
    stub_dylib = os.path.join(arch_dir, "GameAssembly.dylib.orig")
    with open(stub_c, "w") as f:
        f.write("void _de_reexport_stub_anchor(void) {}\n")
    rc, out = run([
        "clang", "-arch", arch, MIN_MACOS, "-dynamiclib",
        "-install_name", "@loader_path/GameAssembly.dylib.orig",
        "-compatibility_version", "0.0.0",
        "-current_version", "0.0.0",
        "-o", stub_dylib, stub_c,
    ])
    if rc != 0:
        sys.stdout.write("STUB BUILD FAILED [%s]:\n%s\n" % (arch, out))
        return None

    out_slice = os.path.join(arch_dir, "GameAssembly.dylib")
    link = [
        "clang++", "-arch", arch, MIN_MACOS, "-fobjc-arc", "-dynamiclib",
        "-install_name", "@loader_path/GameAssembly.dylib",
        "-compatibility_version", "0.0.0",
        "-current_version", "0.0.0",
        "-Wl,-reexport_library," + stub_dylib,
        "-o", out_slice,
    ] + objs + FRAMEWORKS
    rc, out = run(link)
    if out.strip():
        sys.stdout.write(out)
    if rc != 0:
        sys.stdout.write("LINK FAILED [%s] (%d)\n" % (arch, rc))
        return None
    return out_slice


def main():
    os.makedirs(OUT, exist_ok=True)
    work = os.path.join(OUT, "_build")
    if os.path.isdir(work):
        shutil.rmtree(work)
    os.makedirs(work, exist_ok=True)

    slices = []
    for arch in ARCHES:
        s = build_arch(arch, work)
        if not s:
            print("BUILD FAILED")
            return 1
        slices.append(s)

    universal = os.path.join(OUT, "GameAssembly.dylib")
    rc, out = run(["lipo", "-create"] + slices + ["-output", universal])
    if out.strip():
        sys.stdout.write(out)
    if rc != 0:
        print("LIPO FAILED (%d)" % rc)
        return rc

    rc, out = run(["codesign", "--force", "--sign", "-", universal])
    if out.strip():
        sys.stdout.write(out)
    if rc != 0:
        print("CODESIGN FAILED (%d)" % rc)
        return rc

    print("built", universal, os.path.getsize(universal), "bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
