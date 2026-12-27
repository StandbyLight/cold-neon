# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
# what the box pictures are built with: materials, lights and solids (from art-logo/logo.py)
# Standby Light: logos in the manner of an early-90s graphics workstation. blender -b --factory-startup -P logo.py -- NAME SIZE SAMPLES
import bpy, math, sys
from mathutils import Vector
import os
A_ = sys.argv[sys.argv.index("--")+1:]; name, size, samples = A_[0], int(A_[1]), int(A_[2]); OPT = dict(a.split("=") for a in A_[3:]); HERE = os.path.dirname(os.path.abspath(__file__)) + "/"; OUT = os.environ.get("BOXOUT", HERE)
bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene; C = S.collection
S.render.engine = "CYCLES"; S.cycles.samples = samples; S.cycles.use_denoising = True; S.cycles.max_bounces = 10
S.render.resolution_x = S.render.resolution_y = size; S.view_settings.view_transform = "Standard"
try:
    p = bpy.context.preferences.addons["cycles"].preferences; p.compute_device_type = "METAL"; p.get_devices(); [setattr(d, "use", True) for d in p.devices]; S.cycles.device = "GPU"
except Exception as e: print("cpu", e)
def srgb(h): return tuple((lambda c: c/12.92 if c <= .04045 else ((c+.055)/1.055)**2.4)(int(h[i:i+2],16)/255) for i in (0,2,4)) + (1,)
def mat(n, color="808080", metal=0, rough=.3, glass=0, coat=0, emit=0, ec=None):
    m = bpy.data.materials.new(n); m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]; i = b.inputs
    i["Base Color"].default_value = srgb(color); i["Metallic"].default_value = metal; i["Roughness"].default_value = rough
    i["Transmission Weight"].default_value = glass; i["Coat Weight"].default_value = coat; i["Coat Roughness"].default_value = .02
    if emit: i["Emission Color"].default_value = srgb(ec or color); i["Emission Strength"].default_value = emit
    return m
def ramp(nt, stops, interp="LINEAR"):
    r = nt.nodes.new("ShaderNodeValToRGB"); e = r.color_ramp; e.interpolation = interp
    while len(e.elements) > 1: e.elements.remove(e.elements[-1])
    e.elements[0].position, e.elements[0].color = stops[0][0], srgb(stops[0][1])
    for p, c in stops[1:]: e.elements.new(p).color = srgb(c)
    return r
def world(bg, env, power=1.0):       # bg: bottom to top, what the camera sees. env: what chrome sees, by height
    w = bpy.data.worlds.new("w"); S.world = w; w.use_nodes = True; t = w.node_tree; t.nodes.clear(); N, L = t.nodes.new, t.links.new
    out = N("ShaderNodeOutputWorld"); mix = N("ShaderNodeMixShader"); lp = N("ShaderNodeLightPath"); a, b = N("ShaderNodeBackground"), N("ShaderNodeBackground"); a.inputs[1].default_value = power
    tc = N("ShaderNodeTexCoord"); s1, s2 = N("ShaderNodeSeparateXYZ"), N("ShaderNodeSeparateXYZ"); r1, r2 = ramp(t, env), ramp(t, bg)
    m = N("ShaderNodeMapRange"); m.inputs[1].default_value = -1; m.inputs[2].default_value = 1
    L(tc.outputs["Generated"], s1.inputs[0]); L(s1.outputs[2], m.inputs[0]); L(m.outputs[0], r1.inputs[0]); L(r1.outputs[0], a.inputs[0])
    L(tc.outputs["Window"], s2.inputs[0]); L(s2.outputs[1], r2.inputs[0]); L(r2.outputs[0], b.inputs[0])
    L(lp.outputs["Is Camera Ray"], mix.inputs[0]); L(a.outputs[0], mix.inputs[1]); L(b.outputs[0], mix.inputs[2]); L(mix.outputs[0], out.inputs[0])
CHROME = [(0,"0a0c1c"),(.22,"2b2f66"),(.40,"8a74b8"),(.485,"e0a8b0"),(.498,"1a1530"),(.503,"fff3dc"),(.56,"9fd8e6"),(.72,"2b78a8"),(1,"081a3c")]
def add(o, m=None, smooth=True):
    if m: o.data.materials.clear(); o.data.materials.append(m)
    if smooth and o.type == "MESH": o.data.polygons.foreach_set("use_smooth", [True]*len(o.data.polygons))
    return o
def sphere(loc, r, m, scale=(1,1,1)): bpy.ops.mesh.primitive_uv_sphere_add(segments=128, ring_count=64, radius=r, location=loc, scale=scale); return add(bpy.context.object, m)
def torus(loc, R, r, m, rot=(0,0,0)): bpy.ops.mesh.primitive_torus_add(major_radius=R, minor_radius=r, major_segments=256, minor_segments=64, location=loc, rotation=rot); return add(bpy.context.object, m)
def cyl(loc, r, h, m, rot=(0,0,0), bev=.05):
    bpy.ops.mesh.primitive_cylinder_add(vertices=192, radius=r, depth=h, location=loc, rotation=rot); o = bpy.context.object
    b = o.modifiers.new("b", "BEVEL"); b.width = bev; b.segments = 8; b.limit_method = "ANGLE"; o.modifiers.new("n", "WEIGHTED_NORMAL"); return add(o, m)
def box(loc, dim, m, rot=(0,0,0), bev=.08):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc, rotation=rot); o = bpy.context.object; o.scale = dim; bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    b = o.modifiers.new("b", "BEVEL"); b.width = bev; b.segments = 8; o.modifiers.new("n", "WEIGHTED_NORMAL"); return add(o, m)
def arc(R, r, a0, a1, m, loc=(0,0,0)):        # a chrome tube along a circle in the x-z plane, round ends
    cu = bpy.data.curves.new("arc", "CURVE"); cu.dimensions = "3D"; cu.bevel_depth = r; cu.bevel_resolution = 24; sp = cu.splines.new("POLY"); n = 200; sp.points.add(n)
    for i in range(n+1): a = math.radians(a0+(a1-a0)*i/n); sp.points[i].co = (R*math.cos(a), 0, R*math.sin(a), 1)
    o = bpy.data.objects.new("arc", cu); o.location = loc; C.objects.link(o); cu.materials.append(m)
    for a in (a0, a1): a = math.radians(a); sphere((loc[0]+R*math.cos(a), loc[1], loc[2]+R*math.sin(a)), r, m)
    return o
def light(loc, power, sz=.3, color="ffffff", at=(0,0,0)):
    l = bpy.data.lights.new("l", "AREA"); l.energy = power; l.size = sz; l.color = srgb(color)[:3]; o = bpy.data.objects.new("l", l); o.location = loc; o.rotation_euler = (Vector(at)-Vector(loc)).to_track_quat("-Z","Y").to_euler(); o.visible_glossy = GLOSS; l.shape = "RECTANGLE"; l.size_y = sz * TALL; C.objects.link(o)
GLOSS = True; TALL = 1
def camera(loc, at, lens=60):
    c = bpy.data.cameras.new("c"); c.lens = lens; o = bpy.data.objects.new("c", c); o.location = loc; o.rotation_euler = (Vector(at)-Vector(loc)).to_track_quat("-Z","Y").to_euler(); C.objects.link(o); S.camera = o
def floor(z, c1, c2, sq=1.0, rough=.06):
    bpy.ops.mesh.primitive_plane_add(size=400, location=(0,0,z)); o = bpy.context.object; m = mat("floor", rough=rough); t = m.node_tree; ch = t.nodes.new("ShaderNodeTexChecker"); ch.inputs[1].default_value = srgb(c1); ch.inputs[2].default_value = srgb(c2); ch.inputs[3].default_value = 1/sq
    g = t.nodes.new("ShaderNodeNewGeometry"); b = t.nodes["Principled BSDF"]; sh = t.nodes.new("ShaderNodeVectorMath"); sh.inputs[1].default_value = (0,0,.25); t.links.new(g.outputs["Position"], sh.inputs[0]); t.links.new(sh.outputs[0], ch.inputs[0]); t.links.new(ch.outputs[0], b.inputs["Base Color"]); b.inputs["Coat Weight"].default_value = .6; return add(o, m, False)
def granite(n, base, a, b, scale=26):
    m = mat(n, rough=.22, coat=.5); t = m.node_tree; tc = t.nodes.new("ShaderNodeTexCoord"); no = t.nodes.new("ShaderNodeTexNoise"); no.inputs["Scale"].default_value = scale; no.inputs["Detail"].default_value = 8; r = ramp(t, [(0,a),(.44,base),(.56,base),(.66,b)]); t.links.new(tc.outputs["Object"], no.inputs["Vector"]); t.links.new(no.outputs[0], r.inputs[0]); t.links.new(r.outputs[0], t.nodes["Principled BSDF"].inputs["Base Color"]); return m
chrome = mat("chrome", "f2f4f8", metal=1, rough=.03); X = math.pi/2
led = mat("led", "e01212", rough=.08, coat=1, emit=1.6, ec="ff1208")
def glow(m, mid="ff3a1c", body="e60c10", edge="4a000c", k=1.05):
    t = m.node_tree; lw = t.nodes.new("ShaderNodeLayerWeight"); lw.inputs[0].default_value = .5; r = ramp(t, [(0,mid),(.30,body),(.62,"b00612"),(1,edge)]); t.links.new(lw.outputs[1], r.inputs[0]); b = t.nodes["Principled BSDF"]; t.links.new(r.outputs[0], b.inputs["Emission Color"]); b.inputs["Base Color"].default_value = srgb("300004"); b.inputs["Emission Strength"].default_value = k; return m
glow(led); red = mat("red glass", "ff2a1c", rough=.02, glass=.75, coat=1, emit=.35, ec="ff1408")

def tube(pts, r, m, close=False):     # a chrome tube through points in the x-z plane, thin where r says so
    cu = bpy.data.curves.new("tube","CURVE"); cu.dimensions="3D"; cu.bevel_depth=1; cu.bevel_resolution=32; sp=cu.splines.new("POLY"); sp.points.add(len(pts)-1)
    for i,(x,z) in enumerate(pts): sp.points[i].co=(x,0,z,1); sp.points[i].radius=r(i/(len(pts)-1)) if callable(r) else r
    o=bpy.data.objects.new("tube",cu); C.objects.link(o); cu.materials.append(m)
    if not callable(r):
        for x,z in (pts[0],pts[-1]): sphere((x,0,z),r,m)
    return o
def ring(cx, cz, R, a0, a1, n=120, sx=1.0): return [(cx+sx*R*math.cos(math.radians(a0+(a1-a0)*i/n)), cz+R*math.sin(math.radians(a0+(a1-a0)*i/n))) for i in range(n+1)]
def ess(x, z, h, sx=1.0):             # an S from two arcs, h high
    R=h/4; return ring(x,z+R,R,28,270,sx=sx)+ring(x,z-R,R,90,-152,sx=sx)[1:]
def ell(x, z, h, w, k=.22):           # an L with a rounded corner
    t=z+h/2; b=z-h/2; return [(x,t-(t-b-k)*i/40) for i in range(41)]+ring(x+k,b+k,k,180,270,30)[1:]+[(x+k+(w-k)*i/20,b) for i in range(1,21)]
NIGHT=[(0,"08102c"),(.6,"2a2a78"),(1,"7a4a9c")]
gold=mat("gold","ffc24a",metal=1,rough=.08); SKY=[(0,"0a1a5c"),(.30,"2f7ad8"),(.47,"d8f2ff"),(.50,"ffffff"),(.515,"3a1650"),(.62,"8a2a6a"),(.80,"f08a4a"),(1,"ffe6a0")]
def rod(a, b, r, m): cu=bpy.data.curves.new("r","CURVE"); cu.dimensions="3D"; cu.bevel_depth=r; sp=cu.splines.new("POLY"); sp.points.add(1); sp.points[0].co=(*a,1); sp.points[1].co=(*b,1); o=bpy.data.objects.new("r",cu); C.objects.link(o); cu.materials.append(m)
steel=mat("steel","dfeaf4",metal=1,rough=.03); pale=mat("pale","ffffff",metal=1,rough=.05)
def rig(): light((-5,-6,6),900,1); light((5,-5,1),260,2,"ffb8d0")
def painted(n, stops, axis=1, lo=0, hi=1, metal=.0, rough=.25, emit=0, coat=.6):         # color by the letter's own height (1) or depth (2)
    m=mat(n,metal=metal,rough=rough,coat=coat); t=m.node_tree; tc=t.nodes.new("ShaderNodeTexCoord"); x=t.nodes.new("ShaderNodeSeparateXYZ"); mr=t.nodes.new("ShaderNodeMapRange"); mr.inputs[1].default_value=lo; mr.inputs[2].default_value=hi; r=ramp(t,stops); b=t.nodes["Principled BSDF"]
    t.links.new(tc.outputs["Object"],x.inputs[0]); t.links.new(x.outputs[axis],mr.inputs[0]); t.links.new(mr.outputs[0],r.inputs[0]); t.links.new(r.outputs[0],b.inputs["Base Color"])
    if emit: t.links.new(r.outputs[0],b.inputs["Emission Color"]); b.inputs["Emission Strength"].default_value=emit
    return m
