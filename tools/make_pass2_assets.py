"""Build the toad pass 2 models (docs/specs/place-not-grid, enemy-burr, pressure-plates, petals-challenges, sky-clouds).
Run: blender -b --python tools/make_pass2_assets.py -- SET
Sets: materials, materials_w2, props, props_w2, switch, petal, burr, cloud_sea.
Each set saves its .blend and exports one .glb per object (object moved to the origin for the export).
Colors are written as-is in the material (the game uses the glTF factor as the display color)."""
import math
import os
import random
import sys

import bmesh
import bpy
from mathutils import Vector

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SET = sys.argv[sys.argv.index("--") + 1]


def hexcol(h):
    return tuple(int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)) + (1.0,)


def mat(name, h, rough=0.8, metal=0.0):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.use_nodes = True
    b = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    b.inputs["Base Color"].default_value = hexcol(h)
    b.inputs["Roughness"].default_value = rough
    b.inputs["Metallic"].default_value = metal
    m.diffuse_color = hexcol(h)
    return m


parts = []


def add(o, m, bevel=0.0, segments=1):
    o.data.materials.clear()
    o.data.materials.append(m)
    if bevel:
        mod = o.modifiers.new("bevel", "BEVEL")
        mod.width = bevel
        mod.segments = segments
        mod.limit_method = "ANGLE"
    parts.append(o)
    return o


def box(x0, x1, y0, y1, z0, z1, m, bevel=0.0):
    bpy.ops.mesh.primitive_cube_add(location=((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
    o = bpy.context.object
    o.scale = ((x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2)
    bpy.ops.object.transform_apply(scale=True)
    return add(o, m, bevel)


def cyl(loc, r, depth, m, verts=8, rot=(0, 0, 0), r2=None, bevel=0.0):
    if r2 is None:
        bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=r, depth=depth, location=loc, rotation=rot)
    else:
        bpy.ops.mesh.primitive_cone_add(vertices=verts, radius1=r, radius2=r2, depth=depth, location=loc, rotation=rot)
    return add(bpy.context.object, m, bevel)


def sphere(loc, r, m, scale=(1, 1, 1), seg=12, rings=8, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=seg, ring_count=rings, radius=r, location=loc, rotation=rot)
    o = bpy.context.object
    o.scale = scale
    bpy.ops.object.transform_apply(scale=True, rotation=True)
    return add(o, m)


def prism(points, y0, y1, m):
    """Extrude a polygon given in XZ along Y (y0..y1)."""
    bm = bmesh.new()
    front = [bm.verts.new((x, y0, z)) for x, z in points]
    back = [bm.verts.new((x, y1, z)) for x, z in points]
    n = len(points)
    bm.faces.new(front[::-1])
    bm.faces.new(back)
    for i in range(n):
        j = (i + 1) % n
        bm.faces.new((front[i], front[j], back[j], back[i]))
    me = bpy.data.meshes.new("prism")
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new("prism", me)
    bpy.context.collection.objects.link(o)
    bpy.context.view_layer.objects.active = o
    return add(o, m)


def finish(name, smooth=False, angle=35.0):
    """Apply modifiers, join the parts into one object named NAME at the origin."""
    bpy.ops.object.select_all(action="DESELECT")
    for p in parts:
        bpy.context.view_layer.objects.active = p
        for md in list(p.modifiers):
            bpy.ops.object.modifier_apply(modifier=md.name)
        p.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    o = bpy.context.object
    o.name = o.data.name = name
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    if smooth:
        bpy.ops.object.shade_smooth()
        o.data.use_auto_smooth = True
        o.data.auto_smooth_angle = math.radians(angle)
    else:
        bpy.ops.object.shade_flat()
    parts.clear()
    return o


def recolor_faces(o, test, m):
    """Give material M to faces whose world center/normal pass TEST(center, normal)."""
    if m.name not in [x.name for x in o.data.materials]:
        o.data.materials.append(m)
    idx = [x.name for x in o.data.materials].index(m.name)
    for p in o.data.polygons:
        if test(p.center, p.normal):
            p.material_index = idx


# ---------------------------------------------------------------- blocks
def slab_top(layout, mats, z0=0.98, gap=0.022, inset=0.485):
    """Thin top plate inside the side courses (never on the sides, so stacked blocks tile),
    joints inside only. layout: (x0, x1, y0, y1, mat_index), outer edges at +-0.5 are pulled in to INSET."""
    for x0, x1, y0, y1, mi in layout:
        g = gap / 2
        box(x0 + g if x0 > -0.5 else -inset, x1 - g if x1 < 0.5 else inset,
            y0 + g if y0 > -0.5 else -inset, y1 - g if y1 < 0.5 else inset, z0, 1.0, mats[mi])


def side_courses(rows, splits, m_stone, inset=0.485, gap=0.02, bevel=0.012):
    """Stones on the 4 sides, from INSET to 0.5. rows: z boundaries from 0 to 1. splits: per row, cut positions.
    Each course has its joint below it (block base included) and reaches its top boundary, so the pattern
    repeats with period 1 and a stack of blocks reads as one wall: keep len(rows) - 1 a multiple of len(splits)."""
    for side in range(4):
        for r in range(len(rows) - 1):
            cuts = [-0.5] + [c if side % 2 == 0 else -c for c in splits[(r + side) % len(splits)]] + [0.5]
            cuts.sort()
            for a, b in zip(cuts, cuts[1:]):
                a2 = a + (gap / 2 if a > -0.5 else 0)
                b2 = b - (gap / 2 if b < 0.5 else 0)
                z0 = rows[r] + gap
                z1 = rows[r + 1]
                s = 1 if side < 2 else -1
                if side % 2 == 0:
                    box(a2, b2, s * inset, s * 0.5, z0, z1, m_stone, bevel) if s > 0 else \
                        box(a2, b2, -0.5, -inset, z0, z1, m_stone, bevel)
                else:
                    box(inset, 0.5, a2, b2, z0, z1, m_stone, bevel) if s > 0 else \
                        box(-0.5, -inset, a2, b2, z0, z1, m_stone, bevel)


STONE_TOP = [(-0.5, -0.08, 0.14, 0.5, 0), (-0.08, 0.5, 0.14, 0.5, 1), (-0.5, 0.24, -0.2, 0.14, 0),
             (0.24, 0.5, -0.2, 0.14, 0), (-0.5, -0.28, -0.5, -0.2, 1), (-0.28, 0.16, -0.5, -0.2, 0),
             (0.16, 0.5, -0.5, -0.2, 0)]


def block_stone(name, stone, joint, top_mats, moss=None):
    box(-0.485, 0.485, -0.485, 0.485, 0.0, 0.98, joint)
    slab_top(STONE_TOP, top_mats)
    side_courses([0.0, 1 / 3, 2 / 3, 1.0], [[-0.1], [-0.3, 0.2], [0.15]], stone, bevel=0.0)
    o = finish(name)
    if moss:  # moss drips on the upper course, a few faces only
        rnd = random.Random(3)
        sel = {p.index for p in o.data.polygons if 0.7 < p.center.z < 0.97 and abs(p.normal.z) < 0.2 and rnd.random() < 0.18}
        recolor_faces(o, lambda c, n: False, moss)
        mi = [x.name for x in o.data.materials].index(moss.name)
        for i in sel:
            o.data.polygons[i].material_index = mi
    return o


def block_wood(name, log, log_end, core, top_mats=None, snow=None):
    # 4 log rows of 0.25 (even count keeps the cabin alternation going across stacked blocks)
    r, c = 0.125, 0.375
    box(-c, c, -c, c, 0.0, 0.98, core)
    for i in range(4):
        z = r + i * 0.25
        for s in (-1, 1):
            # cabin corners: each row has a full-length pair (round ends at the corners) and a short pair between
            full, short = 1.0, 2 * c
            if i % 2 == 0:
                cyl((0, s * c, z), r, full, log, 10, rot=(0, math.pi / 2, 0))
                cyl((s * c, 0, z), r, short, log, 10, rot=(math.pi / 2, 0, 0))
            else:
                cyl((s * c, 0, z), r, full, log, 10, rot=(math.pi / 2, 0, 0))
                cyl((0, s * c, z), r, short, log, 10, rot=(0, math.pi / 2, 0))
    # thin full-width top plate; its side edges get the core color below so they read as a joint, not a band
    if snow:
        box(-0.5, 0.5, -0.5, 0.5, 0.98, 1.0, snow)
    else:
        n = 5
        w = 1.0 / n
        for i in range(n):
            y0 = -0.5 + i * w + (0.008 if i > 0 else 0)
            y1 = -0.5 + (i + 1) * w - (0.008 if i < n - 1 else 0)
            box(-0.5, 0.5, y0, y1, 0.98, 1.0, top_mats[i % 2])
    o = finish(name)
    # round ends of the logs
    recolor_faces(o, lambda c, n: abs(n.x) > 0.99 and abs(c.x) > 0.49 and abs(c.y) > 0.2
                  or abs(n.y) > 0.99 and abs(c.y) > 0.49 and abs(c.x) > 0.2, log_end)
    recolor_faces(o, lambda c, n: c.z > 0.975 and abs(n.z) < 0.5, core)
    return o


def block_brick(name, brick, mortar, top_brick=None):
    box(-0.485, 0.485, -0.485, 0.485, 0.0, 0.98, mortar)
    rows = [0.0, 0.25, 0.5, 0.75, 1.0]
    side_courses(rows, [[-0.17, 0.17], [-0.34, 0.0, 0.34]], brick, gap=0.03, bevel=0.0)
    tb = top_brick or brick
    layout = [(-0.5, 0.0, 0.25, 0.5, 0), (0.0, 0.5, 0.25, 0.5, 0), (-0.5, -0.25, 0.0, 0.25, 0),
              (-0.25, 0.25, 0.0, 0.25, 0), (0.25, 0.5, 0.0, 0.25, 0), (-0.5, 0.0, -0.25, 0.0, 0),
              (0.0, 0.5, -0.25, 0.0, 0), (-0.5, -0.25, -0.5, -0.25, 0), (-0.25, 0.25, -0.5, -0.25, 0),
              (0.25, 0.5, -0.5, -0.25, 0)]
    slab_top(layout, [tb], gap=0.03)
    return finish(name)


# ---------------------------------------------------------------- props
def fence(name, wood, dark, snow=None):
    for x in (-0.375, -0.125, 0.125, 0.375):
        prism([(x - 0.05, 0.0), (x + 0.05, 0.0), (x + 0.05, 0.32), (x, 0.38), (x - 0.05, 0.32)], -0.04, 0.012, wood)
        if snow:
            prism([(x - 0.055, 0.315), (x, 0.375), (x + 0.055, 0.315), (x + 0.04, 0.345), (x, 0.395),
                   (x - 0.04, 0.345)][::1][:3] + [(x, 0.395)], -0.045, 0.017, snow)
    for z in (0.09, 0.25):
        box(-0.5, 0.5, 0.012, 0.04, z - 0.035, z + 0.035, dark, 0.006)
        if snow:
            box(-0.5, 0.5, 0.008, 0.044, z + 0.035, z + 0.06, snow, 0.008)
    return finish(name, smooth=bool(snow), angle=50)


LEAF_ARROW = [(-0.17, 0.0), (0.02, -0.035), (0.03, -0.075), (0.17, 0.0), (0.03, 0.075), (0.02, 0.035)]


def sign(name, post, board, edge, leaf, snow=None):
    cyl((0, 0, 0.4), 0.04, 0.8, post, 6)
    box(-0.27, 0.27, -0.075, -0.035, 0.45, 0.75, edge, 0.012)
    box(-0.245, 0.245, -0.08, -0.03, 0.47, 0.73, board, 0.006)
    # painted leaf arrow pointing right (no text)
    prism([(x, 0.6 + z) for x, z in LEAF_ARROW], -0.084, -0.079, leaf)
    box(-0.12, -0.02, -0.083, -0.079, 0.593, 0.607, leaf)
    if snow:
        box(-0.285, 0.285, -0.085, -0.025, 0.75, 0.79, snow, 0.018)
        sphere((0, 0, 0.81), 0.055, snow, (1, 1, 0.6), 10, 6)
    else:
        cyl((0, 0, 0.81), 0.045, 0.02, edge, 6)
    return finish(name, smooth=bool(snow), angle=40)


def pillar(name, stone, dark, moss):
    box(-0.3, 0.3, -0.3, 0.3, 0.0, 0.1, dark, 0.02)
    for i, (z0, z1) in enumerate(((0.1, 0.32), (0.335, 0.555), (0.57, 0.78))):
        cyl((0, 0, (z0 + z1) / 2), 0.22, z1 - z0, stone, 8, bevel=0.015)
    cyl((0, 0, 0.32), 0.2, 0.06, dark, 8)
    cyl((0, 0, 0.56), 0.2, 0.04, dark, 8)
    box(-0.3, 0.3, -0.3, 0.3, 0.78, 0.9, stone, 0.02)
    # moss: soft lumps on the capital edge, down one side and at the foot
    for loc, sc in (((-0.2, -0.05, 0.885), (0.14, 0.2, 0.04)), ((-0.05, 0.18, 0.885), (0.18, 0.12, 0.035)),
                    ((-0.29, -0.1, 0.84), (0.03, 0.16, 0.08)), ((-0.2, -0.08, 0.6), (0.05, 0.09, 0.14)),
                    ((0.2, 0.2, 0.1), (0.13, 0.11, 0.04)), ((-0.27, 0.15, 0.06), (0.06, 0.12, 0.06))):
        sphere(loc, 1.0, moss, sc, 8, 5)
    return finish(name)


def snowman(name, snow, coal, scarf, carrot, twig):
    sphere((0, 0, 0.2), 0.21, snow, (1, 1, 0.95), 16, 10)
    sphere((0, 0, 0.47), 0.155, snow, (1, 1, 0.95), 16, 10)
    sphere((0, 0, 0.69), 0.12, snow, (1, 1, 1), 16, 10)
    for x in (-0.042, 0.042):
        sphere((x, -0.108, 0.715), 0.017, coal, (1, 1, 1), 8, 5)
    for z in (0.43, 0.5):
        sphere((0, -0.152, z), 0.017, coal, (1, 1, 1), 8, 5)
    cyl((0, -0.155, 0.685), 0.022, 0.09, carrot, 8, rot=(math.pi / 2, 0, 0), r2=0.0)
    bpy.ops.mesh.primitive_torus_add(major_radius=0.11, minor_radius=0.03, major_segments=16, minor_segments=6,
                                     location=(0, 0, 0.585))
    add(bpy.context.object, scarf)
    box(0.04, 0.1, -0.14, -0.1, 0.44, 0.58, scarf, 0.012)
    box(0.045, 0.105, -0.142, -0.098, 0.44, 0.455, coal, 0.004)  # dark tip... reads as a scarf fringe line
    for s in (-1, 1):
        cyl((s * 0.21, 0, 0.53), 0.012, 0.18, twig, 5, rot=(0, s * math.radians(60), 0))
    cyl((0, 0, 0.825), 0.0, 0.001, snow, 3)  # keeps the 0.85 bound honest when scaled (no-op tiny tri)
    return finish(name, smooth=True, angle=60)


# ---------------------------------------------------------------- switches
def plate(name, stone, rim, teal):
    cyl((0, 0, 0.04), 0.4, 0.08, rim, 24, bevel=0.015)
    cyl((0, 0, 0.0805), 0.32, 0.002, teal, 24)
    cyl((0, 0, 0.0815), 0.26, 0.002, stone, 24)
    return finish(name, smooth=True, angle=40)


def toggle_block(name, stone, teal, teal_dark):
    box(-0.465, 0.465, -0.465, 0.465, 0.0, 0.965, teal)
    t = 0.1
    for sx in (-1, 1):
        for sy in (-1, 1):
            x0, x1 = (0.5 - t, 0.5) if sx > 0 else (-0.5, -0.5 + t)
            y0, y1 = (0.5 - t, 0.5) if sy > 0 else (-0.5, -0.5 + t)
            box(x0, x1, y0, y1, 0.0, 0.965, stone, 0.012)
    for z0, z1 in ((0.0, 0.1), (0.865, 0.965)):
        box(-0.4, 0.4, -0.5, 0.5, z0, z1, stone, 0.012)
        box(-0.5, 0.5, -0.4, 0.4, z0, z1, stone, 0.012)
    box(-0.5, 0.5, -0.5, 0.5, 0.965, 1.0, stone)
    s = 0.2
    bm_pts = [(0, -s), (s, 0), (0, s), (-s, 0)]
    bm = bmesh.new()
    vs = [bm.verts.new((x, y, 1.0015)) for x, y in bm_pts]
    bm.faces.new(vs)
    me = bpy.data.meshes.new("diamond")
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new("diamond", me)
    bpy.context.collection.objects.link(o)
    add(o, teal)
    # inner diamond facet in the darker teal for depth
    s2 = 0.1
    bm = bmesh.new()
    vs = [bm.verts.new((x * s2 / s, y * s2 / s, 1.002)) for x, y in bm_pts]
    bm.faces.new(vs)
    me = bpy.data.meshes.new("diamond2")
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new("diamond2", me)
    bpy.context.collection.objects.link(o)
    add(o, teal_dark)
    return finish(name)


# ---------------------------------------------------------------- petal
def golden_petal(name, gold, edge):
    rows, cols = 9, 7
    h, wmax = 0.28, 0.1
    bm = bmesh.new()
    grid = []
    for i in range(rows):
        u = i / (rows - 1)
        w = wmax * math.sin(math.pi * u ** 0.75) * (1 - 0.15 * u)
        row = []
        for j in range(cols):
            v = j / (cols - 1) * 2 - 1
            x = v * w
            y = -0.035 * (1 - v * v) - 0.03 * math.sin(math.pi * u)  # cupped toward the front, bent forward
            row.append(bm.verts.new((x, y, u * h)))
        grid.append(row)
    for i in range(rows - 1):
        for j in range(cols - 1):
            f = bm.faces.new((grid[i][j], grid[i][j + 1], grid[i + 1][j + 1], grid[i + 1][j]))
            f.material_index = 1 if j in (0, cols - 2) else 0
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(o)
    me.materials.append(gold)
    me.materials.append(edge)
    mod = o.modifiers.new("thick", "SOLIDIFY")
    mod.thickness = 0.018
    mod.offset = 0
    mod.material_offset_rim = 1
    parts.append(o)
    return finish(name, smooth=True, angle=70)


# ---------------------------------------------------------------- Burr
def burr(name, body, tip, feet, white, black, brow):
    r = 0.275
    cz = 0.06 + r
    sphere((0, 0, cz), r, body, (1, 1, 0.94), 16, 10)
    golden = math.pi * (3 - math.sqrt(5))
    dirs = []
    for i in range(200):
        z = 1 - 2 * (i + 0.5) / 200
        rad = math.sqrt(1 - z * z)
        d = Vector((math.cos(golden * i) * rad, math.sin(golden * i) * rad, z))
        if d.z < -0.3 or (d.y < -0.4 and -0.35 < d.z < 0.7):
            continue  # keep the face and the feet free
        dirs.append(d)
    for k in range(24):
        d = dirs[int(k * len(dirs) / 24)]
        base = Vector((0, 0, cz)) + d * (r * 0.92)
        length = 0.13
        rot = d.to_track_quat("Z", "Y").to_euler()
        cyl(base + d * (length / 2), 0.065, length, body, 5, rot=rot, r2=0.022)
        sphere(base + d * (length + 0.004), 0.026, tip, (1, 1, 1), 6, 4)
    for s in (-1, 1):
        sphere((s * 0.12, -0.04, 0.045), 0.075, feet, (0.9, 1.25, 0.6), 10, 6)
        sphere((s * 0.085, -0.225, 0.4), 0.062, white, (1, 0.7, 1.2), 10, 8)
        sphere((s * 0.08, -0.268, 0.385), 0.03, black, (1, 0.6, 1.2), 8, 6)
        sphere((s * 0.07, -0.284, 0.405), 0.009, white, (1, 1, 1), 6, 4)
        # grumpy eyebrows: inner ends lower
        bpy.ops.mesh.primitive_cube_add(location=(s * 0.09, -0.262, 0.49), rotation=(0, -s * math.radians(22), 0))
        o = bpy.context.object
        o.scale = (0.065, 0.025, 0.022)
        bpy.ops.object.transform_apply(scale=True, rotation=True)
        add(o, brow, 0.012, 2)
    # small grumpy frown: two short strokes in a flat "^"
    for sx in (-1, 1):
        bpy.ops.mesh.primitive_cube_add(location=(sx * 0.018, -0.272, 0.305), rotation=(0, sx * math.radians(25), 0))
        o = bpy.context.object
        o.scale = (0.022, 0.01, 0.007)
        bpy.ops.object.transform_apply(scale=True, rotation=True)
        add(o, brow, 0.004, 1)
    return finish(name, smooth=True, angle=85)


# ---------------------------------------------------------------- cloud sea
def cloud_sea(name, white):
    rnd = random.Random(7)
    size, n = 140.0, 84
    puffs = []
    for _ in range(170):
        puffs.append((rnd.uniform(-75, 75), rnd.uniform(-75, 75), rnd.uniform(4.0, 8.0), rnd.uniform(1.0, 2.4)))
    bm = bmesh.new()
    verts = []
    for i in range(n + 1):
        row = []
        for j in range(n + 1):
            x = -size / 2 + size * i / n
            y = -size / 2 + size * j / n
            # soft union (smooth max) of round dome puffs over a low base, so each puff still reads
            k = 2.5
            acc = math.exp(k * 0.3 * math.sin(x * 0.11) * math.cos(y * 0.13))
            for px, py, pr, ph in puffs:
                d2 = ((x - px) ** 2 + (y - py) ** 2) / (pr * pr)
                if d2 < 1.0:
                    acc += math.exp(k * ph * math.sqrt(1 - d2)) - 1.0
            hgt = math.log(acc) / k
            hgt = min(hgt, 2.5)
            edge = max(abs(x), abs(y)) / (size / 2)
            fall = max(0.0, (edge - 0.62) / 0.38)
            hgt = hgt * (1 - fall) - 7.0 * fall * fall
            row.append(bm.verts.new((x, y, hgt)))
        verts.append(row)
    for i in range(n):
        for j in range(n):
            bm.faces.new((verts[i][j], verts[i + 1][j], verts[i + 1][j + 1], verts[i][j + 1]))
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = True
    o = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(o)
    me.materials.append(white)
    return o


# ---------------------------------------------------------------- driver
def export(o, path):
    keep = o.location.copy()
    o.location = (0, 0, 0)
    bpy.ops.object.select_all(action="DESELECT")
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    os.makedirs(os.path.dirname(path), exist_ok=True)
    bpy.ops.export_scene.gltf(filepath=path, export_format="GLB", use_selection=True, export_animations=False,
                              export_cameras=False, export_lights=False)
    o.location = keep
    print("EXPORTED", path, "verts", len(o.data.vertices))


def fresh():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def build(items, blend):
    """items: (builder, glb path). Objects are laid out along X in the saved .blend."""
    for k, (fn, path) in enumerate(items):
        o = fn()
        export(o, os.path.join(ROOT, path))
        o.location.x = k * 1.6
    os.makedirs(os.path.dirname(os.path.join(ROOT, blend)), exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(ROOT, blend))


W2 = "assets/worlds/world_2/"
if SET == "materials":
    fresh()
    stone, joint, moss = mat("Stone", "9A968E"), mat("StoneJoint", "77736C"), mat("Moss", "5E8C3A")
    stone2 = mat("StoneLight", "A8A49B")
    build([
        (lambda: block_stone("BlockStone", stone, joint, [stone, stone2], moss), "assets/blocks/block_stone.glb"),
        (lambda: block_wood("BlockWood", mat("WoodDark", "8A5A30"), mat("LogEnd", "D9B07A"), mat("WoodCore", "6E4524"),
                            [mat("Wood", "B07A45"), mat("WoodDark", "8A5A30")]), "assets/blocks/block_wood.glb"),
        (lambda: block_brick("BlockBrick", mat("Brick", "C0603A"), mat("Mortar", "E8D9B8"), mat("BrickTop", "B5573A")),
         "assets/blocks/block_brick.glb"),
    ], "assets/blocks/materials.blend")
elif SET == "materials_w2":
    fresh()
    rock, joint, snow = mat("Rock", "7F93A8"), mat("RockJoint", "62748A"), mat("Snow", "EEF4FA")
    build([
        (lambda: block_stone("BlockStone", rock, joint, [snow, snow]), W2 + "block_stone.glb"),
        (lambda: block_wood("BlockWood", mat("Log", "6B4A33"), mat("LogEnd", "A07A58"), mat("LogCore", "4E3424"),
                            snow=snow), W2 + "block_wood.glb"),
        (lambda: block_brick("BlockBrick", mat("SnowBrick", "DCEAF5"), mat("IceJoint", "A9C3DA")),
         W2 + "block_brick.glb"),
    ], W2 + "materials.blend")
elif SET == "props":
    fresh()
    wood, dark = mat("Wood", "B07A45"), mat("WoodDark", "8A5A30")
    build([
        (lambda: fence("Fence", wood, dark), "assets/props/fence.glb"),
        (lambda: sign("Sign", dark, wood, mat("WoodEdge", "6E4524"), mat("LeafPaint", "4DB838")),
         "assets/props/sign.glb"),
        (lambda: pillar("Pillar", mat("Stone", "9A968E"), mat("StoneJoint", "77736C"), mat("Moss", "5E8C3A")),
         "assets/props/pillar.glb"),
    ], "assets/props/props.blend")
elif SET == "props_w2":
    fresh()
    wood, dark, snow = mat("Log", "6B4A33"), mat("LogDark", "4E3424"), mat("Snow", "F4F8FF")
    build([
        (lambda: fence("Fence", wood, dark, snow), W2 + "fence.glb"),
        (lambda: sign("Sign", dark, wood, mat("LogEdge", "3E2A1C"), mat("LeafPaint", "4FA3C7"), snow),
         W2 + "sign.glb"),
        (lambda: snowman("Pillar", mat("SnowBody", "F4F8FF", 0.9), mat("Coal", "2A2A30", 0.5),
                         mat("Scarf", "C84B4B"), mat("Carrot", "F08A2C"), mat("Twig", "5A3A22")),
         W2 + "pillar.glb"),
    ], W2 + "props.blend")
elif SET == "switch":
    fresh()
    stone, teal = mat("SwitchStone", "B8B2A6"), mat("Teal", "2FB3A8", 0.5)
    build([
        (lambda: plate("Plate", stone, mat("PlateRim", "9A968E"), teal), "assets/switch/plate.glb"),
        (lambda: toggle_block("ToggleBlock", stone, teal, mat("TealDark", "1F8A82", 0.5)),
         "assets/switch/toggle_block.glb"),
    ], "assets/switch/switch.blend")
elif SET == "petal":
    fresh()
    build([(lambda: golden_petal("GoldenPetal", mat("Gold", "F2C14E", 0.35, 0.3), mat("GoldEdge", "FFE08A", 0.35, 0.3)),
            "assets/collectibles/golden_petal.glb")], "assets/collectibles/golden_petal.blend")
elif SET == "burr":
    fresh()
    build([(lambda: burr("Burr", mat("BurrBody", "8A6A3A"), mat("BurrTip", "E8D9A8"), mat("BurrFeet", "4A3020"),
                         mat("EyeWhite", "FFFFFF", 0.3), mat("EyePupil", "141414", 0.2), mat("Brow", "2A1A10")),
            "assets/enemy/burr.glb")], "assets/enemy/burr.blend")
elif SET == "cloud_sea":
    bpy.ops.wm.open_mainfile(filepath=os.path.join(ROOT, "assets/sky/sky.blend"))
    old = bpy.data.objects.get("CloudSea")
    if old:
        bpy.data.objects.remove(old, do_unlink=True)
    o = cloud_sea("CloudSea", mat("CloudSea", "FAFBFF", 0.9))
    export(o, os.path.join(ROOT, "assets/sky/cloud_sea.glb"))
    o.location = (0, 0, -8)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(ROOT, "assets/sky/sky.blend"))
