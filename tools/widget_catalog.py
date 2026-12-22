"""Pack square snapshots of the shared firmware renderer as seekable PNGs."""
import hashlib
from pathlib import Path
import struct
import subprocess
import shutil

root = Path(__file__).resolve().parents[1]
build = root / "build/day"
app = root / "mobile/Android/app/src/main"
ios = root / "mobile/iOS/LeafWidget"
android = app / "assets"
catalog = ios / "Garden.dat"
preview = app / "res/drawable-nodpi/leaf_preview.png"
count = 4 * 6 * 7 * 11  # season, solar phase, weather, activity
magic = b"LEAF" + struct.pack("<I", count)
signature = b"\x89PNG\r\n\x1a\n"
sources = [root / f for f in ("Leaf/Scene.cpp", "Leaf/Scene.h", "Leaf/ActivityArt.h",
                             "tools/activities.cpp", "tools/widget_catalog.py")]

def generate():
    for directory in (ios, android, build, preview.parent):
        directory.mkdir(parents=True, exist_ok=True)
    digest = hashlib.sha256(b"".join(src.read_bytes() for src in sources)).digest()
    rebuild = True
    if catalog.is_file() and preview.is_file():
        with catalog.open("rb") as f:
            rebuild = f.read(40) != magic + digest
    if rebuild:
        binary = build / "catalog"
        subprocess.run(["clang++", "-std=c++17", "-O2", "Leaf/Scene.cpp",
                        "tools/activities.cpp", "-o", binary], cwd=root, check=True)
        with subprocess.Popen([binary, "catalog"], stdout=subprocess.PIPE) as renderer:
            encoded = subprocess.check_output([
                "ffmpeg", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb565le",
                "-s", "240x240", "-i", "-", "-pix_fmt", "rgb24", "-compression_level", "9",
                "-c:v", "png", "-f", "image2pipe", "-"
            ], stdin=renderer.stdout)
            if renderer.wait():
                raise RuntimeError("Leaf renderer failed")
        offsets = []
        pos = 0
        # 40-byte version header, followed by N+1 absolute offsets and N PNGs.
        base = 40 + 4*(count+1)
        for i in range(count):
            begin = pos
            if encoded[pos:pos+8] != signature:
                raise ValueError(f"Bad PNG at {i}")
            offsets.append(base+begin)
            pos += 8
            while True:
                size, name = struct.unpack_from(">I4s", encoded, pos)
                pos += size+12
                if name == b"IEND":
                    break
            if i == ((1*6+3)*7+0)*11:
                preview.write_bytes(encoded[begin:pos])
        assert pos == len(encoded)
        offsets.append(base+pos)
        tmp = catalog.with_suffix(".tmp")
        tmp.write_bytes(magic + digest + struct.pack(f"<{len(offsets)}I", *offsets) + encoded)
        tmp.replace(catalog)
    copy = android / catalog.name
    if not copy.exists() or copy.read_bytes() != catalog.read_bytes():
        shutil.copyfile(catalog, copy)
    fallback = ios / "GardenPreview.png"
    if not fallback.exists() or fallback.read_bytes() != preview.read_bytes():
        shutil.copyfile(preview, fallback)
    print(f"{count:,} widget frames, {catalog.stat().st_size/1048576:.2f} MiB per platform")

if __name__ == "__main__":
    generate()
