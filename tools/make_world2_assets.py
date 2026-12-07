"""Build World 2 (Banquise) assets by recoloring the Prairie models.
Run: blender -b SOURCE.blend --python tools/make_world2_assets.py -- KIND OUT.blend
Kinds: ice block_snow stairs crate pine fringe tuft island. Snow caps = faces whose normal points up."""
import sys
import bpy

kind, out = sys.argv[sys.argv.index("--") + 1:][:2]

def lin(h):
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c) + (1.0,)

def mat(name, hexcol, rough=0.6):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.use_nodes = True
    b = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    b.inputs["Base Color"].default_value = lin(hexcol)
    b.inputs["Roughness"].default_value = rough
    return m

def recolor(name, hexcol):
    if name in bpy.data.materials:
        mat(name, hexcol)

def snow_cap(obj, threshold=0.55):
    snow = mat("Snow", "F4F8FF", 0.8)
    obj.data.materials.append(snow)
    idx = len(obj.data.materials) - 1
    for p in obj.data.polygons:
        if (obj.matrix_world.to_3x3() @ p.normal).normalized().z > threshold:
            p.material_index = idx

KEEP = {"ice": "Block", "block_snow": "Block", "stairs": "Stairs", "crate": "Crate", "pine": "TreePine",
        "fringe": "GrassFringe", "tuft": "GrassTuft", "island": "FloatingIsland"}[kind]
keep = {o for o in bpy.data.objects if o.name == KEEP or (o.parent and o.parent.name == KEEP)}
target = bpy.data.objects[KEEP]
if target.parent:
    keep |= {target.parent}
for o in list(bpy.data.objects):
    if o not in keep:
        bpy.data.objects.remove(o)
for a in list(bpy.data.actions):  # drop other models' actions so nothing gets mixed at export
    if not any(o.animation_data and o.animation_data.action == a for o in keep) and \
       not any(a.name.startswith(o.name) for o in keep):
        bpy.data.actions.remove(a)

if kind == "ice":
    target.name = "Ice"
    recolor("Grass", "BFE8FF"); recolor("Dirt", "8CCBEA"); recolor("DirtDark", "A6DAF2")
elif kind in ("block_snow", "stairs"):
    recolor("Grass", "F4F8FF"); recolor("Dirt", "8E9BB0"); recolor("DirtDark", "76839A")
elif kind == "crate":
    snow_cap(target, 0.9)
elif kind == "pine":
    recolor("PineGreen", "2E6B5E"); recolor("Bark", "6B5444")
    snow_cap(target, 0.6)
elif kind in ("fringe", "tuft"):
    recolor("Leaf", "EAF2FC"); recolor("LeafLight", "F7FAFF"); recolor("LeafDark", "C9D8EC")
elif kind == "island":
    recolor("Grass", "F4F8FF"); recolor("Leaf", "2E6B5E"); recolor("LeafDark", "24574D")
    recolor("Rock", "8E9BB0"); recolor("RockDark", "76839A"); recolor("Water", "BFE8FF")
    snow_cap(target, 0.7)
bpy.ops.wm.save_as_mainfile(filepath=out)
