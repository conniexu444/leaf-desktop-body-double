import struct
import sys
from pathlib import Path

icons = Path("build/leaf/Leaf.iconset")
def chunk(tag, data):
    return tag.encode() + struct.pack(">I", 8 + len(data)) + data
items = []
for size, tags in zip([16,32,128,256,512], [('icp4','ic11'),('icp5','ic12'),('ic07','ic13'),('ic08','ic14'),('ic09','ic10')]):
    for tag, scale in zip(tags, ["","@2x"]):
        path = icons / f"icon_{size}x{size}{scale}.png"
        items.append(chunk(tag,path.read_bytes()))
Path(sys.argv[1]).write_bytes(chunk("icns",b"".join(items)))
