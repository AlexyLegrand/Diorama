"""Render Sprout HUD portrait sheets (hurt, wave, worried) from assets/sprout/sprout.blend.
Run: blender -b assets/sprout/sprout.blend --python tools/render_portraits.py -- EXPR [EXPR...]
EXPR: idle (framing check), hurt, wave, worried. Frames go to tools/out/portraits/EXPR_NN.png (512 px, raw);
tools/portrait_sheet.py then cuts, outlines and strips them. sprout.blend is never saved: the face extras
(squeezed eyes, eyebrows, mouth) exist only in this render session, so sprout.glb is unchanged."""
import math
import os
import sys

import bpy
from mathutils import Euler, Quaternion, Vector

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "tools/out/portraits")
EXPRS = sys.argv[sys.argv.index("--") + 1:]
FRAMES = {"idle": 1, "hurt": 10, "wave": 18, "worried": 24}

# framing, tuned against sprout_portrait_idle_sheet.png
CAM_TARGET = Vector((0.0, 0.0, 0.7))
CAM_DIR = Vector((0.3, -1.0, 0.2))
CAM_SCALE = 1.0

sc = bpy.context.scene
rig = bpy.data.objects["SproutRig"]
body = bpy.data.objects["Sprout"]


def setup_render():
    sc.render.engine = "BLENDER_EEVEE"
    sc.render.film_transparent = True
    sc.render.resolution_x = sc.render.resolution_y = 512
    sc.render.resolution_percentage = 100
    sc.view_settings.view_transform = "Standard"
    sc.eevee.taa_render_samples = 32
    w = bpy.data.worlds.new("portrait")
    sc.world = w
    w.use_nodes = True
    bg = next(n for n in w.node_tree.nodes if n.type == "BACKGROUND")
    bg.inputs[0].default_value = (1.0, 0.95, 0.85, 1)
    bg.inputs[1].default_value = 0.9
    for rot, e in (((55, 0, 30), 2.0), ((70, 0, 200), 1.2)):
        light = bpy.data.lights.new("l", "SUN")
        light.energy = e
        lo = bpy.data.objects.new("l", light)
        sc.collection.objects.link(lo)
        lo.rotation_euler = [math.radians(a) for a in rot]
    cam = bpy.data.cameras.new("portrait")
    cam.type = "ORTHO"
    cam.ortho_scale = CAM_SCALE
    co = bpy.data.objects.new("portrait", cam)
    sc.collection.objects.link(co)
    d = CAM_DIR.normalized()
    co.location = CAM_TARGET + d * 6
    co.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    sc.camera = co


def dark_mat():
    m = bpy.data.materials["Eye"]
    return m


def face_part(name, verts_fn, mat, bone="head"):
    """Mesh made of thin capsules, parented to a bone (follows the head)."""
    bpy.ops.object.select_all(action="DESELECT")
    objs = []
    for (a, b, r) in verts_fn():
        a, b = Vector(a), Vector(b)
        mid = (a + b) / 2
        length = (b - a).length
        bpy.ops.mesh.primitive_cylinder_add(vertices=10, radius=r, depth=length, location=mid)
        o = bpy.context.object
        o.rotation_euler = (b - a).to_track_quat("Z", "Y").to_euler()
        objs.append(o)
        for end in (a, b):
            bpy.ops.mesh.primitive_uv_sphere_add(segments=10, ring_count=6, radius=r, location=end)
            objs.append(bpy.context.object)
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.join()
    o = bpy.context.object
    o.name = name
    o.data.materials.clear()
    o.data.materials.append(mat)
    bpy.ops.object.shade_smooth()
    # bone parent keeping the world transform
    mw = o.matrix_world.copy()
    o.parent = rig
    o.parent_type = "BONE"
    o.parent_bone = bone
    bpy.context.view_layer.update()
    o.matrix_world = mw
    return o


def surface_y(x, z):
    """Front surface of the head along -Y at (x, z), by ray cast on the evaluated body."""
    deps = bpy.context.evaluated_depsgraph_get()
    hit, loc, *_ = sc.ray_cast(deps, Vector((x, -2.0, z)), Vector((0, 1, 0)))
    return loc.y if hit else -0.2


def reset_pose():
    rig.animation_data.action = None
    for pb in rig.pose.bones:
        pb.location = (0, 0, 0)
        pb.rotation_quaternion = (1, 0, 0, 0)
        pb.scale = (1, 1, 1)


def use_idle(frame):
    rig.animation_data.action = bpy.data.actions["Idle"]
    sc.frame_set(frame)


def rot(axis, deg):
    return Quaternion(axis, math.radians(deg))


def render(name, i):
    sc.render.filepath = os.path.join(OUT, "%s_%02d.png" % (name, i))
    bpy.ops.render.render(write_still=True)


def ease(t):
    return t * t * (3 - 2 * t)


os.makedirs(OUT, exist_ok=True)
setup_render()
if rig.animation_data is None:
    rig.animation_data_create()
bpy.context.view_layer.update()

eye_mat = dark_mat()
cheek = bpy.data.materials["Cheek"]

for expr in EXPRS:
    for o in [o for o in bpy.data.objects if o.name.startswith("Face")]:
        bpy.data.objects.remove(o, do_unlink=True)
    reset_pose()
    sc.frame_set(1)
    bpy.context.view_layer.update()
    n = FRAMES[expr]
    if expr == "idle":
        use_idle(1)
        render(expr, 0)
        continue
    y_eye = surface_y(0.085, 0.72) - 0.006
    y_brow = surface_y(0.085, 0.81) - 0.006
    y_mouth = surface_y(0.0, 0.625) - 0.006
    pb = rig.pose.bones
    if expr == "hurt":
        # ">  <": squeezed eyes, each chevron points to the nose
        def chevrons():
            out = []
            for s in (-1, 1):
                cx = s * 0.085
                tip = (cx - s * 0.03, y_eye, 0.72)
                out += [((cx + s * 0.02, y_eye, 0.75), tip, 0.011), (tip, (cx + s * 0.02, y_eye, 0.69), 0.011)]
            return out
        face_part("FaceSqueeze", chevrons, eye_mat)
        for i in range(n):
            t = i / (n - 1)
            reset_pose()
            # knocked back fast (frames 0-2), wobble, recover
            back = math.sin(min(1.0, t / 0.22) * math.pi / 2) * (1 - ease(max(0.0, (t - 0.25) / 0.75)))
            wob = math.sin(t * math.pi * 3.0) * (1 - t) * 6
            for side in ("eye.L", "eye.R"):
                pb[side].scale = (0.001, 0.001, 0.001)
            pb["head"].rotation_quaternion = rot((1, 0, 0), 22 * back) @ rot((0, 0, 1), wob)
            pb["spine"].rotation_quaternion = rot((1, 0, 0), 8 * back)
            pb["leaf_stem"].rotation_quaternion = rot((1, 0, 0), -30 * back + wob * 2)
            pb["arm.L"].rotation_quaternion = rot((0, 0, 1), -35 * back)
            pb["arm.R"].rotation_quaternion = rot((0, 0, 1), 35 * back)
            pb["root"].scale = (1 + 0.06 * back, 1 + 0.06 * back, 1 - 0.08 * back)
            render(expr, i)
    elif expr == "wave":
        def smile():
            pts = [(math.sin(a) * 0.04, y_mouth, 0.635 - math.cos(a) * 0.022) for a in
                   (-1.2, -0.6, 0.0, 0.6, 1.2)]
            return [(pts[k], pts[k + 1], 0.008) for k in range(len(pts) - 1)]
        face_part("FaceSmile", smile, eye_mat)
        for i in range(n):
            t = i / (n - 1)
            reset_pose()
            use_idle(1)
            rig.animation_data.action = None
            up = ease(min(1.0, t / 0.2)) * (1 - ease(max(0.0, (t - 0.82) / 0.18)))
            swing = math.sin((t - 0.2) / 0.62 * math.pi * 3) * 30 if 0.2 <= t <= 0.82 else 0.0
            pb["arm.L"].rotation_quaternion = rot((0, 0, 1), -(130 * up + swing * up)) @ rot((1, 0, 0), -45 * up)
            pb["arm.L"].scale = [1 + 0.3 * up] * 3  # the stub arm reads better a bit bigger next to the face
            pb["head"].rotation_quaternion = rot((0, 0, 1), -7 * up) @ rot((0, 1, 0), 6 * up)
            pb["spine"].rotation_quaternion = rot((0, 0, 1), -4 * up)
            pb["leaf_stem"].rotation_quaternion = rot((0, 0, 1), swing * 0.4)
            render(expr, i)
    elif expr == "worried":
        def brows():
            out = []
            for s in (-1, 1):
                cx = s * 0.085
                out.append(((cx - s * 0.035, y_brow, 0.825), (cx + s * 0.03, y_brow, 0.8), 0.009))
            return out
        face_part("FaceBrows", brows, eye_mat)
        for i in range(n):
            t = i / n  # loop
            reset_pose()
            # glance left, back, glance right, back
            look = math.sin(t * math.pi * 2)
            look = math.copysign(min(1.0, abs(look) * 1.6), look)
            bob = math.sin(t * math.pi * 4) * 0.004
            pb["head"].rotation_quaternion = rot((0, 1, 0), 14 * look) @ rot((0, 0, 1), -3 * look)
            pb["root"].location = (0, bob, 0)
            for side in ("eye.L", "eye.R"):
                pb[side].location = (0, 0, 0)
                pb[side].scale = (1, 1 - 0.05 * abs(look), 1)
            pb["leaf_stem"].rotation_quaternion = rot((1, 0, 0), 25) @ rot((0, 0, 1), 8 * look)
            pb["leaf"].rotation_quaternion = rot((1, 0, 0), 25)
            render(expr, i)
