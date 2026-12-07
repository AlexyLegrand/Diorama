import bpy, sys
which, out = sys.argv[sys.argv.index("--")+1:]
bpy.ops.wm.read_factory_settings(use_empty=True)
def mat(name, hexc, rough=0.8, metal=0.0):
    m = bpy.data.materials.new(name); m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    c = tuple(int(hexc[i:i+2],16)/255 for i in (0,2,4))
    b.inputs["Base Color"].default_value = (*[x**2.2 for x in c],1)
    b.inputs["Roughness"].default_value = rough; b.inputs["Metallic"].default_value = metal
    return m
parts=[]
def box(loc, size, m, bevel=0.02):
    bpy.ops.mesh.primitive_cube_add(location=loc); o=bpy.context.object
    o.scale=[s/2 for s in size]; bpy.ops.object.transform_apply(scale=True)
    if bevel:
        mod=o.modifiers.new("b","BEVEL"); mod.width=bevel; mod.segments=1
    o.data.materials.append(m); parts.append(o); return o
def cyl(loc, r, d, m, verts=8, rot=(0,0,0)):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=r, depth=d, location=loc, rotation=rot)
    o=bpy.context.object; o.data.materials.append(m); parts.append(o); return o
def cone(loc, r, d, m, verts=6):
    bpy.ops.mesh.primitive_cone_add(vertices=verts, radius1=r, radius2=0, depth=d, location=loc, rotation=(3.14159,0,0))
    o=bpy.context.object; o.data.materials.append(m); parts.append(o); return o
if which=="platform":
    wood=mat("Wood","B07A45"); dark=mat("WoodDark","8A5A30"); metal=mat("Metal","8C9399",0.45,0.6)
    for i in range(4):  # planks, small gaps
        box((-0.36+i*0.24,0,0.9),(0.22,0.9,0.16),wood if i%2==0 else dark)
    for s in (-1,1):  # metal frame
        box((0,s*0.47,0.9),(1.0,0.06,0.2),metal,0.01)
        box((s*0.47,0,0.9),(0.06,1.0,0.2),metal,0.01)
    box((0,0,0.78),(0.9,0.08,0.06),metal,0.01); box((0,0,0.78),(0.08,0.9,0.06),metal,0.01)
    cyl((0,0,0.68),0.16,0.16,metal,10); cyl((0,0,0.58),0.07,0.12,metal,8)
    for x in (-0.36,0.36):
        for y in (-0.36,0.36): cyl((x,y,0.985),0.03,0.01,metal,6)  # rivets
elif which=="icicles":
    ice=mat("Icicle","BFEFFF",0.15)
    for x,y,l in ((-0.22,0.1,0.5),(0.12,-0.18,0.38),(0.25,0.22,0.28)):
        cone((x,y,-l/2),0.07,l,ice)
elif which=="pedestal":
    st=mat("Stone","A39C92",0.9); top=mat("StoneTop","C2BBB0",0.85)
    cyl((0,0,0.07),0.4,0.14,st,10); cyl((0,0,0.17),0.36,0.06,top,10)
for p in parts: p.select_set(True)
bpy.context.view_layer.objects.active=parts[0]
for p in parts:
    for m in p.modifiers: bpy.context.view_layer.objects.active=p; bpy.ops.object.modifier_apply(modifier=m.name)
bpy.ops.object.select_all(action='SELECT'); bpy.context.view_layer.objects.active=parts[0]
bpy.ops.object.join(); o=bpy.context.object; o.name=which.capitalize()
bpy.ops.object.shade_flat()
bpy.ops.wm.save_as_mainfile(filepath=out)
