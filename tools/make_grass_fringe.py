import math
import random
import sys

import bpy

args = sys.argv[sys.argv.index("--") + 1:]
blend_path, glb_path = args[0], args[1]

BLADES = 16
EDGE_HALF = 0.5
TOP = 1.0
COLORS = {
    "Leaf": (0.3, 0.72, 0.22, 1.0),
    "LeafLight": (0.5, 0.82, 0.3, 1.0),
    "LeafDark": (0.17, 0.5, 0.17, 1.0),
}

random.seed(7)
bpy.ops.wm.read_factory_settings(use_empty=True)

materials = []
for name, color in COLORS.items():
    material = bpy.data.materials.new(name)
    material.use_nodes = True
    material.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = color
    material.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = 0.8
    materials.append(material)

vertices = []
faces = []
face_materials = []
for i in range(BLADES):
    x = -EDGE_HALF + (i + random.uniform(0.15, 0.85)) * (2 * EDGE_HALF / BLADES)
    height = random.uniform(0.1, 0.2)
    width = random.uniform(0.035, 0.055)
    lean = math.radians(random.uniform(35.0, 70.0))
    twist = random.uniform(-0.25, 0.25)
    base_z = EDGE_HALF - random.uniform(0.0, 0.04)
    tip = (x + twist * height, TOP + math.cos(lean) * height, base_z + math.sin(lean) * height)
    start = len(vertices)
    vertices += [(x - width / 2, TOP - 0.01, base_z), (x + width / 2, TOP - 0.01, base_z),
                 (x, TOP - 0.01, base_z - width * 0.8), tip]
    faces += [(start, start + 1, start + 3), (start + 1, start + 2, start + 3), (start + 2, start, start + 3)]
    face_materials += [random.randrange(len(materials))] * 3

mesh = bpy.data.meshes.new("GrassFringe")
mesh.from_pydata([(v[0], -v[2], v[1]) for v in vertices], [], faces)
for material in materials:
    mesh.materials.append(material)
for polygon, index in zip(mesh.polygons, face_materials):
    polygon.material_index = index
    polygon.use_smooth = False
mesh.update()
obj = bpy.data.objects.new("GrassFringe", mesh)
bpy.context.scene.collection.objects.link(obj)

bpy.ops.wm.save_as_mainfile(filepath=blend_path)
bpy.ops.object.select_all(action="DESELECT")
obj.select_set(True)
bpy.ops.export_scene.gltf(filepath=glb_path, export_format="GLB", use_selection=True,
                          export_animations=False, export_cameras=False, export_lights=False)
