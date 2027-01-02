# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
# The trailer's camera: SHOT WIDTH SAMPLES dir=FRAMES [only=0.5] : every picture of a shot, EEVEE. What the FM-1 does comes from state.json and the screen's pictures in dir
import os, sys, math, json, time
src = open(__file__.replace("cine.py", "scenes.py"), encoding="utf-8").read().replace("__file__", repr(__file__))
src = src.replace("add_(rr(x, y, W(43), W(43), .09, T, T + .13, capm if on else rub, .035))", "bb = rr(x, y, W(43), W(43), .09, T, T + .13, capm if on else rub, .035); bb.name = 'btn' + n; add_(bb)")
src = src.replace("add_(rr(U(x), V(639), W(50), W(30), .08, T, T + .13, capm if n in red_btn else rub, .035))", "bb = rr(U(x), V(639), W(50), W(30), .08, T, T + .13, capm if n in red_btn else rub, .035); bb.name = 'btn' + n; add_(bb)")
src = src.replace('bpy.ops.mesh.primitive_cube_add(', 'CUBE(')
import re
src = re.sub(r'(CUBE\(size=1, location=(?:[^;]|;(?! ))*?\)); (o|a) = bpy.context.object', r'\1; \2 = _last[0]', src)

import bmesh
_last = [None]
def CUBE(size=1, location=(0, 0, 0)):      # bpy.ops gets slow with thousands of things
    me = bpy.data.meshes.new("c"); h = size / 2; me.from_pydata([(x, y, z) for x in (-h, h) for y in (-h, h) for z in (-h, h)], [], [(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)]); o = bpy.data.objects.new("c", me); o.location = location; bpy.context.scene.collection.objects.link(o); _last[0] = o
exec(src)
S.render.engine = "BLENDER_EEVEE"; E_ = S.eevee; E_.taa_render_samples = samples; E_.use_raytracing = True; E_.ray_tracing_options.resolution_scale = "2"
S.view_settings.view_transform = "Standard"; S.render.image_settings.file_format = "JPEG"; S.render.image_settings.quality = 95
shape(16/9); WH = [(0,"16202c"),(.40,"2a5868"),(.58,"3a7c8c"),(.75,"1c3c54"),(1,"070c18")]
world([(0,"05080c"),(.45,"0b1822"),(.60,"12283a"),(.8,"070d18"),(1,"020308")], AIR, .16); city(mid=4.6, gap0=5.4, first=15, haze="16303e", hz2="241c34", glow_=.5, near=12, far=75); wet(-2.4, .05)
sign(11.6, 13.5, 11.8, 1.35, 6, k=5); sign(-2.6, 14, 7.6, .95, 5, "ff3f7a", 4); sign(13.8, 24, 15, 1.4, 4, "39c8e0", 3); sign(-9.5, 13.5, 8.4, .8, 5, "ffab4a", 3)
H_ = holo((6.0, 16, 4.6), 10.0, .30, dot=.0030, k=3.6)
d = fm1(pic="scr.png", sc=1.5); d.rotation_euler = (math.radians(14), 0, math.radians(6)); d.location = (-1.0, 0, -1.9); d.scale = (.84,) * 3
# a ledge under it
bpy.ops.mesh.primitive_cube_add(size=1, location=(0, -1.2, -2.2)); g = bpy.context.object; g.scale = (60, 9, .5); add(g, mat("ledge", "0a0d11", rough=.12, coat=.9), False)
bpy.app.handlers; light((-8,-7,10),230,2.4,"dfeeff"); light((9,1,5),900,2.8,"ff4a34"); light((-10,4,5),700,2.8,"39c8e0"); light((0,7,8),420,2.2,"9fe4f4"); [setattr(q, "visible_glossy", False) for q in bpy.data.objects if q.type == "LIGHT" and q.location.y > 6.5 and q.location.z > 7.5]
TIME = []
def nodes(m):
    t = m.node_tree; N = t.nodes.new; L = t.links.new
    def M(op, a, b=None, c=None):
        q = N("ShaderNodeMath"); q.operation = op
        for i, v in enumerate((a, b, c)):
            if v is None: continue
            if isinstance(v, (int, float)): q.inputs[i].default_value = v
            else: L(v, q.inputs[i])
        return q.outputs[0]
    def noise(vec, s, d=3, dim="3D", dist=0, w=None):
        q = N("ShaderNodeTexNoise"); q.noise_dimensions = "4D" if w is not None else "3D"; q.inputs["Scale"].default_value = s; q.inputs["Detail"].default_value = d; q.inputs["Distortion"].default_value = dist; L(vec, q.inputs["Vector"])
        if w is not None: L(w, q.inputs["W"])
        return q.outputs[0]
    def step(v, a, b): q = N("ShaderNodeMapRange"); q.interpolation_type = "SMOOTHSTEP"; L(v, q.inputs[0]); q.inputs[1].default_value = a; q.inputs[2].default_value = b; return q.outputs[0]
    def mixc(f, a, b):
        q = N("ShaderNodeMix"); q.data_type = "RGBA"; (L(f, q.inputs[0]) if not isinstance(f, (int, float)) else setattr(q.inputs[0], "default_value", f)); [(L(v, q.inputs[i]) if not isinstance(v, (str, tuple)) else setattr(q.inputs[i], "default_value", srgb(v) if isinstance(v, str) else v)) for i, v in ((6, a), (7, b))]; return q.outputs[2]
    def clock(k=1.): q = N("ShaderNodeValue"); TIME.append((q, k)); return q.outputs[0]
    g = N("ShaderNodeNewGeometry"); sp = N("ShaderNodeSeparateXYZ"); L(g.outputs["Position"], sp.inputs[0]); return t, N, L, M, noise, step, mixc, clock, g.outputs["Position"], sp.outputs, t.nodes["Principled BSDF"], g
def glow_sheet(x, y, z, w, h, c, k, c2=None):      # light in the mist: soft at every edge, slowly changing
    me = bpy.data.meshes.new("gs"); me.from_pydata([(-w / 2, 0, -h / 2), (w / 2, 0, -h / 2), (w / 2, 0, h / 2), (-w / 2, 0, h / 2)], [], [(0, 1, 2, 3)]); me.uv_layers.new().data.foreach_set("uv", [0, 0, 1, 0, 1, 1, 0, 1]); m = mat("gs%s%g" % (c, y), "000000"); t, N, L, M, noise, step, mixc, clock, P_, sp, b, g = nodes(m); u = N("ShaderNodeUVMap"); su = N("ShaderNodeSeparateXYZ"); L(u.outputs[0], su.inputs[0]); d = M("SQRT", M("ADD", M("POWER", M("SUBTRACT", su.outputs[0], .5), 2), M("POWER", M("SUBTRACT", su.outputs[1], .5), 2))); f = M("POWER", M("MAXIMUM", M("SUBTRACT", 1, M("MULTIPLY", d, 2)), 0), 1.8); no = noise(P_, .09, 4, w=clock(.10)); em = N("ShaderNodeEmission"); em.inputs[0].default_value = srgb(c); fl_ = N("ShaderNodeValue"); fl_.outputs[0].default_value = 1; GS.append(fl_.outputs[0]); k = M("MULTIPLY", fl_.outputs[0], k); L(M("MULTIPLY", M("MULTIPLY", f, M("ADD", .35, M("MULTIPLY", step(no, .35, .68), .9))), k), em.inputs[1]); tr = N("ShaderNodeBsdfTransparent"); ad = N("ShaderNodeAddShader"); L(em.outputs[0], ad.inputs[0]); L(tr.outputs[0], ad.inputs[1]); L(ad.outputs[0], [q for q in t.nodes if q.bl_idname == "ShaderNodeOutputMaterial"][0].inputs[0]); m.surface_render_method = "BLENDED"; me.materials.append(m); o = bpy.data.objects.new("gs", me); C.objects.link(o); o.location = (x, y, z); o.visible_shadow = False; return o
GS = []; glow_sheet(5.6, 17, 5.5, 7.5, 21, "3560ff", 2.4); glow_sheet(7.6, 16.8, 6.5, 3.2, 15, "ff4f8c", 1.5); H_.hide_render = True
bpy.context.view_layer.update(); M_ = d.matrix_world.copy()
P = lambda x, y, z=1.1: M_ @ Vector(((x - 420) / 81.2, (653 - y) / 81.2, z))      # a place on the FM-1, as on the photo from above
scr = P(319, 543, 1.5); sl = bpy.data.lights.new("scr", "AREA"); sl.energy = 30; sl.size = 1.6; sl.color = srgb("49b8d8")[:3]; so = bpy.data.objects.new("scr", sl); so.location = P(319, 543, 1.25); so.rotation_euler = (M_.to_3x3() @ Vector((0, 0, 1))).to_track_quat("-Z", "Y").to_euler(); so.visible_camera = False; sl.specular_factor = 0; C.objects.link(so)
[setattr(q, "specular_factor", 0) for q in bpy.data.lights if abs(q.size - 1.6) < .01]
for q in bpy.data.lights:
    if abs(q.size - 2.8) < .01: q.shape = "DISK"; q.specular_factor = .45 if q.color[0] > q.color[2] else 0
cd_ = bpy.data.cameras.new("c"); co = bpy.data.objects.new("c", cd_); C.objects.link(co); S.camera = co; cd_.dof.use_dof = True
#        name: (from place, to place), (looks at from, to), lens from, to, f-stop, what is sharp
SHOT = {
    "street": (((3.0, -9, -1.6), (4.4, 2.5, 1.2)), ((5.4, 16, 3.0), (6.0, 16, 7.0)), (30, 34), 8, None),
    "glass": ((P(230, 900, 4.2), P(390, 830, 3.4)), (P(319, 560), P(325, 530)), (50, 62), .5, (319, 543)),
    "keys": ((P(-60, 1010, 2.3), P(620, 1010, 2.1)), (P(260, 760), P(640, 740)), (42, 42), .6, None),
    "over": ((P(190, 1230, 6.4), P(330, 1180, 7.4)), (P(420, 640), P(440, 640)), (40, 40), 2.4, (420, 660)),
    "title": ((P(-150, 640, 1.9), P(-60, 655, 2.0)), (P(330, 470, 1.4), P(360, 475, 1.45)), (50, 54), .38, (166, 530)),
    "macro": ((P(330, 985, 1.75), P(560, 985, 1.7)), (P(470, 760, 1.15), P(700, 760, 1.15)), (52, 52), .42, None),
    "slide": ((P(900, 900, 1.9), P(640, 890, 1.9)), (P(640, 760), P(380, 760)), (48, 48), .55, None),
    "reveal": ((P(600, 640, 1.62), P(628, 628, 1.66)), (Vector((3.6, 16, 2.4)), Vector((3.9, 16, 2.9))), (38, 41), .42, (655, 488)),
    "stay": ((P(322, 800, 4.7), P(320, 770, 4.35)), (P(319, 560), P(319, 556)), (49, 50), 3.5, (319, 543)),
    "hero": ((P(800, 1290, 1.8), P(850, 1140, 2.3)), (P(300, 560, 1.2), P(300, 560, 1.2)), (36, 38), 1.0, (400, 640)),
    "deep": ((P(319, 820, 3.5), P(319, 690, 2.75)), (P(319, 552), P(319, 546)), (48, 52), 2.4, (319, 543)),
    "page": ((P(212, 775, 5.3), P(226, 735, 4.9)), (P(268, 556), P(271, 550)), (46, 49), 2.8, (319, 543)),
    "knobs": ((P(300, 800, 1.9), P(420, 780, 1.8)), (P(600, 500, 1.1), P(640, 510, 1.1)), (46, 50), .7, (600, 530)),
    "side": ((P(930, 1060, 1.9), P(800, 1040, 2.3)), (P(600, 720), P(540, 720)), (38, 40), .8, (640, 790)),
    "env": ((P(330, 900, 3.7), P(380, 850, 3.2)), (P(415, 552), P(440, 548)), (38, 42), 2.2, (400, 560)),
    "out": ((P(560, 1010, 3.4), P(620, 1120, 4.6)), (P(400, 620, 1.0), P(410, 640, 1.0)), (40, 38), 1.2, (360, 620)),
    "home": ((P(560, 860, 2.0), P(470, 800, 2.3)), (P(470, 600), P(430, 590)), (46, 50), .9, (470, 620)),
    "arc": ((P(1080, 1060, 4.0), P(820, 1290, 5.2)), (P(400, 620, 1.0), P(400, 620, 1.0)), (36, 34), 1.6, (400, 640)),
    "top": ((P(400, 800, 9.5), P(440, 760, 12.0)), (P(420, 640), P(420, 640)), (38, 38), 4, (420, 640)),
    "end": ((P(420, 1150, 7.4), P(420, 1000, 13.0)), (P(420, 640), P(420, 650)), (38, 34), 4, (420, 640)),
    "rise": ((P(420, 1180, 2.2), P(420, 1500, 7.0)), (P(420, 560, 2.0), P(520, 200, 3.2)), (30, 28), 2.8, (420, 620)),
}
def ease(x): return x * x * (3 - 2 * x)
SPEC = {}
def cam(n, e):
    for q in bpy.data.lights:
        if q.name != "scr": q.specular_factor = 0 if n in ("page", "glass") else SPEC.setdefault(q.name, q.specular_factor)
    (a, b), (u, v), (l, m), f, sharp = SHOT[n]; e = .65 * e + .35 * ease(e); p = Vector(a).lerp(Vector(b), e); q = Vector(u).lerp(Vector(v), e)
    co.location = p; co.rotation_euler = (q - p).to_track_quat("-Z", "Y").to_euler(); cd_.lens = l + (m - l) * e; cd_.dof.aperture_fstop = f; cd_.dof.focus_distance = ((P(*sharp) if sharp else q) - p).length
exec(open(__file__.replace("cine.py", "pose.py"), encoding="utf-8").read())
_pose = pose
def pose(k):      # the light breathes, and flares when she does
    _pose(k); t = k / FPS
    for q, w in TIME: q.outputs[0].default_value = t * w
    for q in GS: q.default_value = FLARE[0] * (1 + .12 * math.sin(t * .9) + .07 * math.sin(t * 2.3))
CUT = [(2.0, "title"), (3.95, "keys"), (5.0, "over"), (6.0, "side"), (7.0, "macro"), (7.8, "deep"), (8.4, "knobs"), (9.2, "env"), (10.75, "out"), (12.1, "glass"), (12.55, "page"), (15.0, "keys"), (15.5, "slide"), (16.0, "macro"), (16.5, "home"), (17.84, None), (17.97, "reveal"), (18.5, "deep"), (19.0, "macro"), (19.5, "slide"), (20.0, "over"), (20.5, "knobs"), (21.0, "arc"), (22.0, "macro"), (22.5, "deep"), (23.0, "keys"), (23.5, None), (24.0, "top"), (26.0, "out"), (27.5, "over"), (27.97, "stay"), (29.35, None)]
if "frames" in OPT:
    a, b, st_ = (int(q) for q in OPT["frames"].split(":")); D = OPT["dir"]; os.makedirs(D, exist_ok=True); t0 = time.time(); n_ = 0
    for k in range(a, b, st_):
        f = f"{D}/{k:04d}.jpg"; z = (k / FPS - LEAD) / BAR; i = max([q for q in range(len(CUT)) if CUT[q][0] <= z], default=None)
        if os.path.exists(f) or i is None or CUT[i][1] is None: continue
        z_ = z - 17.97; FLARE[0] = 1 + 3.2 * max(0, 1 - abs(z_ - .05) / .05 if z_ < .05 else math.exp(-(z_ - .05) * 5)) if 0 <= z_ < .53 else 1; pose(k); cam(CUT[i][1], (z - CUT[i][0]) / (CUT[i + 1][0] - CUT[i][0])); S.render.filepath = f; bpy.ops.render.render(write_still=True); n_ += 1
    print("PIC", n_, "%.2f s each" % ((time.time() - t0) / max(1, n_)), flush=True); sys.exit()
os.makedirs(OUT + "cine", exist_ok=True)
if "stills" in OPT:          # NAME:BAR:E,...
    for q in OPT["stills"].split(","): n, b, e = q.split(":"); FLARE[0] = 2.2 if n == "reveal" else 1; pose(at(float(b))); cam(n, float(e)); S.render.filepath = OUT + f"cine/{n}-b{b}.jpg"; t = time.time(); bpy.ops.render.render(write_still=True); print("PIC", n, b, "%.1f s" % (time.time() - t), flush=True)
