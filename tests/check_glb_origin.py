import glob
import json
import struct
import sys

WALL_ATTACHED = ("ladder", "grass_fringe", "ivy_wall", "vine_hanging", "icicles")


def root_translations(path):
    with open(path, "rb") as f:
        data = f.read()
    length = struct.unpack_from("<I", data, 12)[0]
    gltf = json.loads(data[20:20 + length])
    nodes = gltf.get("nodes", [])
    children = {c for n in nodes for c in n.get("children", [])}
    scene = gltf["scenes"][gltf.get("scene", 0)]
    roots = [i for i in scene["nodes"] if i not in children]
    return [nodes[i].get("translation", [0, 0, 0]) for i in roots]


bad = []
for path in sorted(glob.glob("assets/**/*.glb", recursive=True)):
    if any(w in path for w in WALL_ATTACHED):
        continue
    for t in root_translations(path):
        if abs(t[0]) > 1e-4 or abs(t[2]) > 1e-4:
            bad.append("%s: root translation %s" % (path, t))
for line in bad:
    print(line)
sys.exit(1 if bad else 0)
