"""Render the HUD icons of toad pass 2: petal icon and challenge medal (+ empty versions).
Run: blender -b --python tools/render_icons.py   (then the outline pass runs in tools/outline_icons.py)
Writes raw renders to tools/out/icons/."""
import math
import os

import bpy
from mathutils import Vector

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "tools/out/icons")


def hexcol(h):
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]  # sRGB hex -> linear, so the render shows the hex
    return tuple(x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c) + (1.0,)


def mat(name, h, rough=0.4, metal=0.3):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    b.inputs["Base Color"].default_value = hexcol(h)
    b.inputs["Roughness"].default_value = rough
    b.inputs["Metallic"].default_value = metal
    return m


def setup():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_EEVEE"
    sc.render.film_transparent = True
    sc.render.resolution_x = sc.render.resolution_y = 512
    sc.view_settings.view_transform = "Standard"
    w = bpy.data.worlds.new("w")
    sc.world = w
    w.use_nodes = True
    bg = next(n for n in w.node_tree.nodes if n.type == "BACKGROUND")
    bg.inputs[0].default_value = (1.0, 0.97, 0.9, 1)
    bg.inputs[1].default_value = 0.45
    for rot, e in (((50, 0, -30), 2.2), ((-60, 0, 150), 0.6)):
        light = bpy.data.lights.new("l", "SUN")
        light.energy = e
        lo = bpy.data.objects.new("l", light)
        sc.collection.objects.link(lo)
        lo.rotation_euler = [math.radians(a) for a in rot]
    cam = bpy.data.cameras.new("c")
    cam.type = "ORTHO"
    co = bpy.data.objects.new("c", cam)
    sc.collection.objects.link(co)
    sc.camera = co
    return sc, co


def frame(sc, co, objs, direction, margin=1.32):
    pts = [o.matrix_world @ Vector(c) for o in objs if o.type == "MESH" for c in o.bound_box]
    center = sum(pts, Vector()) / len(pts)
    size = max((p - center).length for p in pts)
    d = Vector(direction).normalized()
    co.location = center + d * 10
    co.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    co.data.ortho_scale = size * 2 * margin * 0.82


def render(sc, name):
    sc.render.filepath = os.path.join(OUT, name + ".png")
    bpy.ops.render.render(write_still=True)


os.makedirs(OUT, exist_ok=True)

# petal: the game model, tilted toward the viewer
sc, co = setup()
bpy.ops.import_scene.gltf(filepath=os.path.join(ROOT, "assets/collectibles/golden_petal.glb"))
objs = list(sc.objects)
for m in bpy.data.materials:  # glTF colors are display values in the game: convert for Blender's linear render
    b = next((n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None) if m.node_tree else None
    if b:
        c = b.inputs["Base Color"].default_value
        b.inputs["Base Color"].default_value = hexcol("%02X%02X%02X" % tuple(round(c[i] * 255) for i in range(3)))
for o in objs:
    if o.type == "MESH":
        o.rotation_euler = (math.radians(-15), math.radians(-20), math.radians(-25))
bpy.context.view_layer.update()
frame(sc, co, objs, (0.0, -1.0, 0.25))
render(sc, "petal_raw")

# medal: gold disc, raised rim, a two-tone leaf in relief
sc, co = setup()
gold, rim, leaf, vein = mat("Gold", "F2C14E"), mat("GoldEdge", "FFE08A"), mat("Leaf", "5DBB46", 0.5, 0.0), \
    mat("LeafLight", "8FD86A", 0.5, 0.0)
bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=0.5, depth=0.1, rotation=(math.pi / 2, 0, 0))
disc = bpy.context.object
disc.data.materials.append(gold)
bpy.ops.mesh.primitive_torus_add(major_radius=0.46, minor_radius=0.045, major_segments=48, minor_segments=10,
                                 location=(0, -0.05, 0), rotation=(math.pi / 2, 0, 0))
torus = bpy.context.object
torus.data.materials.append(rim)
for o in (disc, torus):
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.shade_smooth()
# leaf: two flattened half-ellipses around a midrib, tilted 35 degrees
bpy.ops.mesh.primitive_uv_sphere_add(segments=24, ring_count=12, radius=1, location=(0, -0.06, 0))
lf = bpy.context.object
lf.scale = (0.17, 0.05, 0.3)
lf.rotation_euler = (0, math.radians(35), 0)
lf.data.materials.append(leaf)
bpy.ops.object.shade_smooth()
bpy.ops.mesh.primitive_cube_add(location=(0, -0.11, 0))
rib = bpy.context.object
rib.scale = (0.014, 0.01, 0.27)
rib.rotation_euler = (0, math.radians(35), 0)
rib.data.materials.append(vein)
bpy.ops.mesh.primitive_cylinder_add(vertices=8, radius=0.02, depth=0.14, location=(-0.2, -0.07, -0.29),
                                    rotation=(0, math.radians(35), 0))
stem = bpy.context.object
stem.data.materials.append(vein)
for o in (lf, rib, stem):
    o.location.x += 0.03
    o.location.z += 0.03
objs = [disc, torus, lf, rib, stem]
for o in objs:
    o.rotation_euler.z += math.radians(-12)
bpy.context.view_layer.update()
frame(sc, co, objs, (0.12, -1.0, 0.12), 1.2)
render(sc, "medal_raw")
