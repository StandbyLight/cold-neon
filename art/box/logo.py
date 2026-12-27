# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
import os
# Standby Light: logos in the manner of an early-90s graphics workstation. blender -b --factory-startup -P logo.py -- NAME SIZE SAMPLES
import bpy, math, sys
from mathutils import Vector
name, size, samples = sys.argv[sys.argv.index("--")+1:]; size = int(size); samples = int(samples)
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
    l = bpy.data.lights.new("l", "AREA"); l.energy = power; l.size = sz; l.color = srgb(color)[:3]; o = bpy.data.objects.new("l", l); o.location = loc; o.rotation_euler = (Vector(at)-Vector(loc)).to_track_quat("-Z","Y").to_euler(); C.objects.link(o)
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
glow(led)
if os.environ.get("OFF"): _b=led.node_tree.nodes["Principled BSDF"]; [led.node_tree.links.remove(l) for l in list(led.node_tree.links) if l.to_socket.name in ("Emission Color","Base Color")]; _b.inputs["Emission Strength"].default_value=0; _b.inputs["Base Color"].default_value=(.045,.004,.006,1)
red = mat("red glass", "ff2a1c", rough=.02, glass=.75, coat=1, emit=.35, ec="ff1408")

if name == "power":                 # the standby sign: a broken chrome ring, its bar is the red light
    world([(0,"140b33"),(.45,"3a2a78"),(1,"1c7f8c")], CHROME); arc(1.5, .27, 124, 416, chrome); 
    for z in (0,): pass
    cu = bpy.data.curves.new("bar","CURVE"); cu.dimensions="3D"; cu.bevel_depth=.27; cu.bevel_resolution=24; sp=cu.splines.new("POLY"); sp.points.add(1); sp.points[0].co=(0,0,.35,1); sp.points[1].co=(0,0,1.62,1); o=bpy.data.objects.new("bar",cu); C.objects.link(o); cu.materials.append(led); sphere((0,0,.35),.27,led); sphere((0,0,1.62),.27,led)
    camera((2.2,-9.4,1.9), (0,0,.07), 74); light((-5,-5,6), 700, 1.2); light((5,-3,-3), 160, 2, "7ad0ff")
elif name == "sphere":              # the red ball in a chrome ring over a checkered floor
    world([(0,"2a1c5c"),(.50,"6a4a9c"),(.56,"f0a88c"),(.75,"3f7fb4"),(1,"123a78")], CHROME); floor(-1.62, "e8e4f0", "1c1a4a", 1.0)
    sphere((0,0,.1), 1.05, led); torus((0,0,.1), 1.62, .13, chrome, (math.radians(68),math.radians(-20),0)); camera((0,-9,1.5), (0,0,.02), 66); light((-5,-6,8), 1300, .5); light((6,-2,3), 200, 2, "9fd8ff")
elif name == "lamp":                # the light itself, big, set in speckled stone
    world([(0,"0e2a3a"),(1,"2f8f94")], CHROME); g = granite("g","2e7d86","123c48","8fd0cc",14); box((0,.62,0),(9,1,9),g,bev=.01)
    torus((0,.02,0), 1.42, .30, chrome, (X,0,0)); cyl((0,.1,0), 1.4, .3, mat("well","0c0608",rough=.3), (X,0,0)); sphere((0,-.02,0), 1.16, led, (1,.8,1)); camera((0,-10,0), (0,0,0), 84); light((-4.5,-6,6), 900, .7); light((5,-5,-3), 120, 2, "c79fff")
elif name == "moon":                # a chrome crescent, the sleep sign, holding the red light
    world([(0,"08102c"),(.6,"2a2a78"),(1,"7a4a9c")], CHROME)
    cu = bpy.data.curves.new("moon","CURVE"); cu.dimensions="3D"; cu.bevel_depth=1; cu.bevel_resolution=32; sp=cu.splines.new("POLY"); n=300; sp.points.add(n)
    for i in range(n+1):         # a round, thick crescent: a bent tube, thin at both ends
        u=i/n; a=math.radians(62+262*u); sp.points[i].co=(1.22*math.cos(a),0,1.22*math.sin(a),1); sp.points[i].radius=max(.004,.50*math.sin(math.pi*u)**.72)
    o=bpy.data.objects.new("moon",cu); C.objects.link(o); cu.materials.append(chrome)
    sphere((.52,-.1,.28), .50, led); camera((-1.7,-9.6,1.2), (-.16,0,.02), 74); light((-5,-6,6), 800, 1); light((5,-4,-2), 160, 2, "7ad0ff")
elif name == "monitor":             # a computer screen that is off, only its light is on
    world([(0,"2b2350"),(.5,"6d5a9c"),(1,"2a8a94")], CHROME, .9); floor(-1.45,"3a3474","2a2558",.8,.15); g = granite("g","6f6a94","3c385c","a9a4c8",30)
    box((0,.55,.18),(3.1,1.7,2.55),g,bev=.22); box((0,-.35,.36),(2.66,.2,1.84),mat("lip","14121e",rough=.35),bev=.09); sphere((0,2.6,.38),3.12,mat("glass","0a1420",rough=.03,coat=1),(1,1,1)) if False else box((0,-.42,.40),(2.24,.16,1.44),mat("glass","0b1a26",rough=.04,coat=1),bev=.075); box((0,.5,-1.25),(1.7,1.3,.44),g,bev=.1)
    sphere((1.10,-.33,-.80),.20,led); S.world.node_tree.nodes; camera((-2.6,-9.4,2.1),(0,.2,.0),74); light((-5,-6,7),1000,1); light((5,-5,2),150,2,"9fd8ff")
elif name == "letters":             # S and L in chrome, the red light as the full stop
    world([(0,"0c0a2a"),(.5,"4a2f86"),(1,"d07a86")], CHROME); 
    cu = bpy.data.curves.new("t","FONT"); cu.body="SL"; cu.font=bpy.data.fonts.load("/System/Library/Fonts/Supplemental/Arial Black.ttf"); cu.size=3.0; cu.extrude=.26; cu.bevel_depth=.07; cu.bevel_resolution=8; cu.align_x="CENTER"; cu.space_character=.93; o=bpy.data.objects.new("t",cu); o.rotation_euler=(X-math.radians(17),0,0); o.location=(-.30,-.2,-1.12); C.objects.link(o); cu.materials.append(chrome)
    sphere((1.78,-.25,-.78),.36,led); camera((-2.2,-9.6,1.0),(.04,0,-.05),72); light((-5,-6,6),800,1); light((5,-4,-2),200,2,"ffb08a")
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
def crescent(R, w, a0=62, sweep=262, at=(0,0)): tube([(at[0]+x,at[1]+z) for x,z in ring(0,0,R,a0,a0+sweep,300)], lambda u: max(.004,w*math.sin(math.pi*u)**.72), chrome)
def font(txt, size, loc, tilt=17, m=None):
    cu=bpy.data.curves.new("t","FONT"); cu.body=txt; cu.font=bpy.data.fonts.load("/System/Library/Fonts/Supplemental/Arial Black.ttf"); cu.size=size; cu.extrude=.2; cu.bevel_depth=.07; cu.bevel_resolution=8; cu.align_x="CENTER"; cu.space_character=.93; o=bpy.data.objects.new("t",cu); o.rotation_euler=(X-math.radians(tilt),0,0); o.location=loc; C.objects.link(o); cu.materials.append(m or chrome)
if name == "tubes":                   # S and L bent from round chrome like the moon, the light as the full stop
    world(NIGHT, CHROME); r=.27; tube(ess(-.98,.06,2.2,1.12),r,chrome); tube(ell(.20,.06,2.2,1.0,.42),r,chrome); sphere((1.40,-.1,.02),.40,led); camera((-1.7,-9.6,1.2),(-.03,0,.04),78); light((-5,-6,6),800,1); light((5,-4,-2),160,2,"7ad0ff")
elif name == "moonletters":           # the moon around the letters
    world(NIGHT, CHROME); crescent(1.52,.36,66,248,(-.10,0)); font("SL",1.95,(.08,-.3,-.72)); sphere((1.36,-.3,-.50),.24,led); camera((-1.7,-9.6,1.2),(.0,0,0),72); light((-5,-6,6),800,1); light((5,-4,-2),160,2,"7ad0ff")
elif name == "moonel":                # the crescent is bent into an S, thin at the ends; the L beside it
    world(NIGHT, CHROME); tube(ess(-.92,.04,2.3,1.12), lambda u: max(.004,.36*math.sin(math.pi*u)**.62), chrome); tube(ell(.36,.04,2.3,1.12,.62), lambda u: max(.004,.33*math.sin(math.pi*u)**.55), chrome); sphere((1.24,-.1,.12),.42,led); camera((-1.7,-9.6,1.2),(.06,0,.04),76); light((-5,-6,6),800,1); light((5,-4,-2),160,2,"7ad0ff")
elif name == "nightletters":          # the same block letters, bigger, in the moon's night
    world(NIGHT, CHROME); font("SL",3.25,(-.26,-.2,-1.2)); sphere((1.80,-.35,-.86),.36,led); camera((-1.9,-9.6,1.0),(.17,0,-.12),69); light((-5,-6,6),800,1); light((5,-4,-2),200,2,"ffb08a")
def block(size, loc, tilt, face, edge, side, extrude=.26, bev=.07, turn=0):      # SL as a solid: its own metal on the face, the bevel and the sides
    cu=bpy.data.curves.new("b","FONT"); cu.body="SL"; cu.font=bpy.data.fonts.load("/System/Library/Fonts/Supplemental/Arial Black.ttf"); cu.size=size; cu.extrude=extrude; cu.bevel_depth=bev; cu.bevel_resolution=4; cu.resolution_u=32; cu.align_x="CENTER"; cu.space_character=.93
    o=bpy.data.objects.new("b",cu); C.objects.link(o); bpy.context.view_layer.objects.active=o; o.select_set(True); bpy.ops.object.convert(target="MESH"); o=bpy.context.object; me=o.data; me.materials.clear(); [me.materials.append(m) for m in (face,edge,side)]
    for p in me.polygons: z=p.normal.z; p.material_index = 0 if z>.995 else 1 if z>.08 else 2
    o.rotation_euler=(X-math.radians(tilt),0,math.radians(turn)); o.location=loc; return o
def painted(n, stops, axis=1, lo=0, hi=1, metal=.0, rough=.25, emit=0, coat=.6):         # color by the letter's own height (1) or depth (2)
    m=mat(n,metal=metal,rough=rough,coat=coat); t=m.node_tree; tc=t.nodes.new("ShaderNodeTexCoord"); x=t.nodes.new("ShaderNodeSeparateXYZ"); mr=t.nodes.new("ShaderNodeMapRange"); mr.inputs[1].default_value=lo; mr.inputs[2].default_value=hi; r=ramp(t,stops); b=t.nodes["Principled BSDF"]
    t.links.new(tc.outputs["Object"],x.inputs[0]); t.links.new(x.outputs[axis],mr.inputs[0]); t.links.new(mr.outputs[0],r.inputs[0]); t.links.new(r.outputs[0],b.inputs["Base Color"])
    if emit: t.links.new(r.outputs[0],b.inputs["Emission Color"]); b.inputs["Emission Strength"].default_value=emit
    return m
gold=mat("gold","ffc24a",metal=1,rough=.08); SKY=[(0,"0a1a5c"),(.30,"2f7ad8"),(.47,"d8f2ff"),(.50,"ffffff"),(.515,"3a1650"),(.62,"8a2a6a"),(.80,"f08a4a"),(1,"ffe6a0")]
WARM=[(0,"100618"),(.3,"5a2a20"),(.47,"d8904a"),(.497,"2a1008"),(.503,"fffbe8"),(.6,"ffd890"),(.75,"4a78c8"),(1,"0a1a4c")]
def rod(a, b, r, m): cu=bpy.data.curves.new("r","CURVE"); cu.dimensions="3D"; cu.bevel_depth=r; sp=cu.splines.new("POLY"); sp.points.add(1); sp.points[0].co=(*a,1); sp.points[1].co=(*b,1); o=bpy.data.objects.new("r",cu); C.objects.link(o); cu.materials.append(m)
steel=mat("steel","dfeaf4",metal=1,rough=.03); pale=mat("pale","ffffff",metal=1,rough=.05)
VIOLET=[(0,"05060f"),(.45,"1a1450"),(.8,"5a3a96"),(1,"a0608c")]
def rig(): light((-5,-6,6),900,1); light((5,-5,1),260,2,"ffb8d0")
if name in ("front","fmask"):         # the chrome letters alone, see-through behind: video.py puts the light around them
    world(NIGHT, CHROME); S.render.film_transparent=True; S.render.image_settings.color_mode="RGBA"; block(3.15,(-.14,0,-1.15),17,steel,pale,chrome,.24,.09)
    if name=="front": sphere((1.36,-.75,.16),.38,led)
    camera((-1.5,-9.6,.9),(.02,0,-.08),66); rig()
elif name == "flying":                # chrome with gold edges over a polished floor that runs to the horizon
    world([(0,"1a1450"),(.46,"6a4aa8"),(.50,"ffb48c"),(.56,"8a4a96"),(.78,"2a2478"),(1,"080a30")], [(0,"0a0c1c"),(.30,"3a2f7a"),(.47,"c070a0"),(.498,"1a1530"),(.503,"ffd8b0"),(.515,"d070a0"),(.56,"6a3a9c"),(.72,"2b5aa8"),(1,"0a1a5c")]); floor(-1.45,"8a6ad0","120c40",1.0,.03)
    block(3.25,(-.22,0,-1.02),12,painted("sky",[(0,"9fd0f0"),(.40,"ffffff"),(.47,"f0d8f0"),(.50,"3a2470"),(.72,"4a6ad0"),(1,"8fdcf4")],1,-.05,2.4,metal=.85,emit=.18,rough=.04),gold,mat("side","c07a30",metal=1,rough=.12),.32,.10); sphere((1.36,-.5,.14),.39,led); camera((-2.3,-9.2,.35),(.04,0,-.10),66); rig()
elif name == "slit":                  # the letters come out of the distance and leave their light behind
    world(NIGHT, CHROME); tr=painted("trail",[(0,"15164a"),(.40,"2c1a78"),(.72,"8a1c80"),(.90,"e84a50"),(.98,"ffb860"),(1,"fff0c8")],2,-7,7,emit=.95,rough=1,coat=0); block(3.7,(-.30,7.0,-1.42),0,painted("sf",[(0,"8fd0e8"),(.45,"3a86c0"),(1,"123a86")],1,0,2.7,metal=.55,emit=.42,rough=.05),pale,tr,7.0,.07)
    sphere((1.44,-.6,-.12),.42,led); camera((1.5,-10,2.5),(.10,0,.10),64); rig()
elif name in ("mix1","mix2","mix3"):  # 12 with the mirror faces, gold edges and sunset of 13
    DUSK=[(0,"0a0c1c"),(.30,"3a2f7a"),(.47,"c070a0"),(.498,"1a1530"),(.503,"ffd8b0"),(.515,"d070a0"),(.56,"6a3a9c"),(.72,"2b5aa8"),(1,"0a1a5c")]
    world(NIGHT if name=="mix1" else [(0,"1a1450"),(.30,"3a2470"),(.50,"b0588c"),(.545,"ffb48c"),(.57,"d86a90"),(.68,"6a3a96"),(.84,"2a2478"),(1,"0a0c38")] if name=="mix2" else [(0,"1a1450"),(.5,"6a4aa8"),(.60,"ffb48c"),(.655,"a04c94"),(.80,"2a2478"),(1,"080a30")], DUSK)
    face=painted("mf",[(0,"6a7ee0"),(.22,"a8b4f8"),(.42,"fff0ff"),(.485,"ffd8c0"),(.50,"1c1450"),(.60,"2438a0"),(.82,"3f7fe0"),(1,"a0e0ff")],1,0,2.7,metal=.8,emit=.34,rough=.03,coat=1)
    t=face.node_tree; mr=[n for n in t.nodes if n.bl_idname=="ShaderNodeMapRange"][0]; r=ramp(t,[(0,"ececec"),(.485,"ececec"),(.50,"303030"),(1,"303030")]); t.links.new(mr.outputs[0],r.inputs[0]); t.links.new(r.outputs[0],t.nodes["Principled BSDF"].inputs["Metallic"]); face.node_tree.nodes["Principled BSDF"].inputs["Coat Weight"].default_value=.25      # the sky half of a letter doesn't mirror the floor
    tr=painted("mt",[(0,"1a1650"),(.36,"35207e"),(.66,"93227e"),(.86,"e84a58"),(.96,"ffae58"),(1,"ffe9b4")],2,-7,7,emit=.80,rough=.45,coat=.16)
    fl=floor(-1.62,"a88af0" if name!="mix3" else "8a6ad0","1a1254" if name!="mix3" else "120c40",1.0,.03); fl.visible_camera=name=="mix3"; fl.visible_diffuse=False      # 1 and 2: the floor is only seen in the letters
    block(3.7,(-.30,7.0,-1.42),0,face,gold,tr,7.0,.085); sphere((1.44,-.6,-.12),.42,led); camera((1.5,-10,2.5 if name!="mix3" else 1.9),(.10,0,.10 if name!="mix3" else -.02),68 if name!="mix3" else 66); rig()
elif name in ("testa","testb"):      # A: 15 and B: 17, made calmer: the trail and the floor fade out, bigger squares, brighter faces
    B_=name=="testb"; DUSK=[(0,"0a0c1c"),(.30,"3a2f7a"),(.47,"c070a0"),(.498,"1a1530"),(.503,"ffd8b0"),(.515,"d070a0"),(.56,"6a3a9c"),(.72,"2b5aa8"),(1,"0a1a5c")]
    world([(0,"0a0a30"),(.45,"1e1a5c"),(.70,"4a2a80"),(.80,"a8508c"),(.835,"e88a80"),(.87,"8a4490"),(.95,"3a2878"),(1,"1c1a58")] if B_ else NIGHT, DUSK)
    face=painted("mf",[(0,"7488f0"),(.22,"b8c4ff"),(.42,"ffffff"),(.485,"ffe4d0"),(.50,"1c1450"),(.60,"2438a0"),(.82,"3f86ea"),(1,"b0ecff")],1,0,2.7,emit=.42,rough=.03,coat=.25)
    t=face.node_tree; mr=[n for n in t.nodes if n.bl_idname=="ShaderNodeMapRange"][0]; r=ramp(t,[(0,"e2e2e2"),(.485,"e2e2e2"),(.50,"303030"),(1,"303030")]); t.links.new(mr.outputs[0],r.inputs[0]); t.links.new(r.outputs[0],t.nodes["Principled BSDF"].inputs["Metallic"])
    def fade(m, val, stops):           # see-through where the ramp is black
        t=m.node_tree; r=ramp(t,stops); r.color_ramp.interpolation="EASE"; t.links.new(val(t),r.inputs[0]); mx=t.nodes.new("ShaderNodeMixShader"); tp=t.nodes.new("ShaderNodeBsdfTransparent"); out=[n for n in t.nodes if n.bl_idname=="ShaderNodeOutputMaterial"][0]; t.links.new(r.outputs[0],mx.inputs[0]); t.links.new(tp.outputs[0],mx.inputs[1]); t.links.new(t.nodes["Principled BSDF"].outputs[0],mx.inputs[2]); t.links.new(mx.outputs[0],out.inputs[0])
    tr=painted("mt",[(0,"35207e"),(.45,"6a2284"),(.72,"b0287e"),(.87,"f05058"),(.96,"ffb45c"),(1,"fff0c0")],2,-7,7,emit=.85,rough=.6,coat=.0); fade(tr, lambda t: [n for n in t.nodes if n.bl_idname=="ShaderNodeMapRange"][0].outputs[0], [(.04,"000000"),(.62,"ffffff")])
    fl=floor(-1.62,"5c48b4" if B_ else "a88af0","1c1658" if B_ else "1a1254",1.7,.10 if B_ else .03); fl.visible_camera=B_; fl.visible_diffuse=False
    if B_:
        def far(t): g=t.nodes.new("ShaderNodeNewGeometry"); l=t.nodes.new("ShaderNodeVectorMath"); l.operation="LENGTH"; k=t.nodes.new("ShaderNodeMath"); k.operation="DIVIDE"; k.inputs[1].default_value=20; t.links.new(g.outputs["Position"],l.inputs[0]); t.links.new(l.outputs["Value"],k.inputs[0]); return k.outputs[0]
        fade(fl.data.materials[0], far, [(.10,"d0d0d0"),(.75,"000000")])
    block(3.7,(-.30,7.0,-1.42),0,face,gold,tr,7.0,.085); sphere((1.55,-.6,.02),.39,led); S.cycles.transparent_max_bounces=24; camera((1.5,-10,1.9 if B_ else 2.5),(.13,0,.0 if B_ else .06),70); S.camera.data.shift_x=-.019; S.camera.data.shift_y=-.079 if B_ else -.062; rig()      # letters and ball in the middle of the circle
elif name == "globe":                 # the evening news: a polished globe with light lines, the letters before it
    world(VIOLET, CHROME); w=mat("wire","6ac8ff",emit=1.3); R=1.98
    for i in range(9): o=torus((0,2.1,0),R,.012,w,(X,0,0)); o.rotation_euler=(X,0,math.radians(20*i))
    for k in range(-4,5): a=math.radians(k*18); torus((0,2.1,R*math.sin(a)),R*math.cos(a),.012,w)
    sphere((0,2.1,0),R*.985,mat("sea","2a3a90",metal=1,rough=.04)); block(2.95,(-.10,-.4,-1.04),14,steel,gold,mat("side","c07a30",metal=1,rough=.12),.24,.09); sphere((1.24,-.95,.06),.36,led); camera((-1.4,-9.6,.8),(.0,0,0),70); rig()
if os.environ.get("PARTS"):             # not the picture, but what is what in it, for the animation at the start (assets/logo/parts.png, art/gen.py)
    # every solid in a plain light that says what it is: R face and edge (left to right), G trail (front to back), B the red light
    for l in [o for o in bpy.data.objects if o.type == "LIGHT"]: bpy.data.objects.remove(l)
    w = S.world.node_tree; w.nodes.clear(); S.view_settings.view_transform = "Raw"; S.cycles.use_denoising = False; S.cycles.max_bounces = 1; S.cycles.samples = 16; S.render.dither_intensity = 0
    def flat(n, ch, ax=None, lo=0, hi=1, v=1):
        m = bpy.data.materials.new(n); m.use_nodes = True; t = m.node_tree; t.nodes.clear(); e = t.nodes.new("ShaderNodeEmission"); o = t.nodes.new("ShaderNodeOutputMaterial"); t.links.new(e.outputs[0], o.inputs[0]); c = t.nodes.new("ShaderNodeCombineColor"); t.links.new(c.outputs[0], e.inputs[0])
        if ax is None: c.inputs[ch].default_value = v
        else: tc = t.nodes.new("ShaderNodeTexCoord"); x = t.nodes.new("ShaderNodeSeparateXYZ"); r = t.nodes.new("ShaderNodeMapRange"); r.inputs[1].default_value = lo; r.inputs[2].default_value = hi; r.inputs[3].default_value = .2; r.inputs[4].default_value = 1; t.links.new(tc.outputs["Object"], x.inputs[0]); t.links.new(x.outputs[ax], r.inputs[0]); t.links.new(r.outputs[0], c.inputs[ch])
        return m
    F = flat("F", 0, 0, -2.3, 2.3); T = flat("T", 1, 2, 7, -7); B = flat("B", 2)
    for o in [o for o in bpy.data.objects if o.type == "MESH"]:
        ms = o.data.materials
        if len(ms) == 3: ms[0] = F; ms[1] = F; ms[2] = T
        elif max(o.dimensions) > 50: o.hide_render = True
        else: ms.clear(); ms.append(B)
S.render.filepath = f"{sys.path[0] or '.'}/{name}.png" if False else f"//{name}.png"; import os; S.render.filepath = os.path.join(os.getcwd(), name + (os.environ.get("OFF") or "") + "-fm.png"); S.render.image_settings.file_format = "PNG"; bpy.ops.render.render(write_still=True)
