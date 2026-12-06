"""Build 32-bit x86 version.dll proxy + MinHook + Dear ImGui trainer for FRAMED Collection."""
from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path


def run(cmd: list[str], cwd: Path | None = None) -> None:
    print(">>", " ".join(cmd))
    subprocess.run(cmd, cwd=str(cwd) if cwd else None, check=True)


def locate_third_party(repo_root: Path) -> tuple[Path, Path]:
    local_tp = repo_root / "third_party"
    if (local_tp / "minhook").is_dir() and (local_tp / "imgui").is_dir():
        return local_tp / "minhook", local_tp / "imgui"

    tools_mh = Path(r"E:\002.Github\043.ReverseEngine\tools\minhook\minhook-master")
    tools_im = Path(r"E:\002.Github\043.ReverseEngine\tools\imgui")
    if tools_mh.is_dir() and tools_im.is_dir():
        return tools_mh, tools_im

    raise FileNotFoundError("Could not find third_party/{minhook,imgui} or tools/{minhook,imgui}")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", default="", help="Output directory (defaults to <project>/out)")
    parser.add_argument("--clean", action="store_true", help="Clean intermediate objects before building")
    args = parser.parse_args()

    proj_dir = Path(__file__).resolve().parent
    src_dir = proj_dir / "src"
    out_dir = Path(args.out).resolve() if args.out else (proj_dir / "out")
    obj_dir = out_dir / "obj"

    if args.clean and obj_dir.exists():
        shutil.rmtree(obj_dir)
    obj_dir.mkdir(parents=True, exist_ok=True)
    out_dir.mkdir(parents=True, exist_ok=True)

    mh_dir, im_dir = locate_third_party(proj_dir)
    target = "x86-windows-gnu"

    c_sources = [
        mh_dir / "src" / "buffer.c",
        mh_dir / "src" / "hook.c",
        mh_dir / "src" / "trampoline.c",
        mh_dir / "src" / "hde" / "hde32.c",
    ]
    cpp_sources = [
        im_dir / "imgui.cpp",
        im_dir / "imgui_draw.cpp",
        im_dir / "imgui_tables.cpp",
        im_dir / "imgui_widgets.cpp",
        im_dir / "backends" / "imgui_impl_win32.cpp",
        im_dir / "backends" / "imgui_impl_opengl3.cpp",
        src_dir / "version_proxy.cpp",
        src_dir / "fr_game.cpp",
        src_dir / "fr_overlay.cpp",
    ]

    inc_flags = [
        f"-I{src_dir}",
        f"-I{mh_dir / 'include'}",
        f"-I{im_dir}",
        f"-I{im_dir / 'backends'}",
    ]
    common_defs = [
        "-O2",
        "-DNDEBUG",
        "-DWIN32_LEAN_AND_MEAN",
        "-DNOMINMAX",
        "-D_CRT_SECURE_NO_WARNINGS",
    ]

    objs: list[Path] = []
    for c_src in c_sources:
        obj = obj_dir / (c_src.stem + ".o")
        objs.append(obj)
        if not args.clean and obj.exists() and obj.stat().st_mtime >= c_src.stat().st_mtime:
            continue
        run([sys.executable, "-m", "ziglang", "cc", "-target", target, *common_defs, *inc_flags, "-c", str(c_src), "-o", str(obj)])

    for cpp_src in cpp_sources:
        obj = obj_dir / (cpp_src.stem + ".o")
        objs.append(obj)
        if not args.clean and obj.exists() and obj.stat().st_mtime >= cpp_src.stat().st_mtime and cpp_src.parent != src_dir:
            continue
        run([
            sys.executable, "-m", "ziglang", "c++", "-target", target,
            "-std=c++17", "-finput-charset=UTF-8", "-fexec-charset=UTF-8",
            *common_defs, *inc_flags, "-c", str(cpp_src), "-o", str(obj),
        ])

    out_dll = out_dir / "version.dll"
    def_file = src_dir / "version.def"
    run([
        sys.executable, "-m", "ziglang", "c++", "-target", target, "-shared",
        str(def_file),
        *[str(o) for o in objs],
        "-o", str(out_dll),
        "-s",
        "-luser32", "-lgdi32", "-lopengl32", "-ldwmapi",
        "-static-libgcc", "-static-libstdc++",
    ])
    print("Built:", out_dll, f"({out_dll.stat().st_size} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
