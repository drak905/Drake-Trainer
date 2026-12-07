"""Build the portable Snake Core patch using JDK 21 and an unmodified GOG JAR."""
import hashlib
import json
import pathlib
import struct
import subprocess
import sys
import tempfile
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent
SHA256 = "2c12f9aa1cbf875afb4266086c651b625d99ae1a99155820e3107839ca99bb3c"
EXPORTS = [
    "--add-exports", "java.base/jdk.internal.org.objectweb.asm=ALL-UNNAMED",
    "--add-exports", "java.base/jdk.internal.org.objectweb.asm.tree=ALL-UNNAMED",
]

def digest(data):
    return hashlib.sha256(data).hexdigest()

def delta(original, patched):
    """Encode a class as little-endian copy and literal records."""
    blocks = {}
    for start in range(0, len(original) - 15, 4):
        blocks.setdefault(original[start:start + 16], []).append(start)
    position = literal = 0
    result = bytearray()
    while position <= len(patched) - 16:
        candidates = blocks.get(patched[position:position + 16], [])
        if not candidates:
            position += 1
            continue
        offset = candidates[0]
        length = 16
        while (offset + length < len(original) and position + length < len(patched)
               and original[offset + length] == patched[position + length]):
            length += 1
        if literal < position:
            result.extend(struct.pack("<ii", -1, position - literal))
            result.extend(patched[literal:position])
        result.extend(struct.pack("<ii", offset, length))
        position += length
        literal = position
    if literal < len(patched):
        result.extend(struct.pack("<ii", -1, len(patched) - literal))
        result.extend(patched[literal:])
    return result

def run(*args):
    subprocess.run([str(arg) for arg in args], check=True)

def build(jar, output):
    if digest(jar.read_bytes()) != SHA256:
        raise SystemExit("Unsupported Snake Core.jar SHA-256")
    src = ROOT / "src"
    with tempfile.TemporaryDirectory() as tmp:
        work = pathlib.Path(tmp)
        transformed = work / "transformed"
        run("javac", "--release", "17", "-encoding", "UTF-8", "-cp", jar,
            "-d", work, src / "Trainer.java")
        run("javac", *EXPORTS, "-d", work, src / "Patch.java")
        run("java", *EXPORTS, "-cp", f"{work};{jar}", "Patch", jar, transformed)
        payload = work / "payload.zip"
        with zipfile.ZipFile(jar) as base, zipfile.ZipFile(payload, "w", zipfile.ZIP_DEFLATED) as bundle:
            manifest = []
            for class_path in sorted(transformed.rglob("*.class")):
                name = class_path.relative_to(transformed).as_posix()
                original = base.read(name)
                patched = class_path.read_bytes()
                bundle.writestr("delta/" + name, delta(original, patched))
                manifest.append({"name": name, "source": digest(original), "result": digest(patched)})
            bundle.writestr("manifest.json", json.dumps(manifest))
            bundle.write(work / "drake/snakecore/Trainer.class", "files/drake/snakecore/Trainer.class")
            bundle.write(src / "ma_vi.properties", "files/locals/ma_vi.properties")
            for name in ("NotoSans.ttf", "NotoSans-OFL.txt", "ui_vi.properties"):
                bundle.write(src / name, "files/drake/snakecore/" + name)
        output.parent.mkdir(parents=True, exist_ok=True)
        with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as package:
            package.write(payload, "payload.zip")
            package.write(ROOT / "README.md", "README.md")
            package.write(src / "NotoSans-OFL.txt", "NotoSans-OFL.txt")
            for path in sorted((ROOT / "package").iterdir()):
                if path.is_file():
                    package.write(path, path.name)
    print(f"{digest(output.read_bytes())}  {output.name}")

if __name__ == "__main__":
    build(pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2]).resolve())
