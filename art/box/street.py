# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
# the back street and the shop. Rules: every lamp can be seen, every cable ends somewhere, dirt sits where water, hands and feet go, signs are businesses
import numpy as np
r = random.Random(11); WX = 3.3; WARM, TEAL, PINK, RED, WHITE_, TUBE = "ffb46a", "4fd0e0", "ff4f8a", "ff3a26", "ffe8c8", "d4ecd8"; SY0, SY1, SD, SH = 7.0, 10.2, 4.3, 2.65; DY = 8.6
TIME = []      # values that run with the clock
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
def air(t, N, L, M, sp, out_from, near=14, far=190, top=.62):      # the air between us and it
    cd = N("ShaderNodeCameraData"); f = M("MINIMUM", M("MAXIMUM", M("DIVIDE", M("SUBTRACT", cd.outputs["View Distance"], near), far - near), 0), 1); em = N("ShaderNodeEmission"); em.inputs[0].default_value = srgb("0c1622"); em.inputs[1].default_value = .10; mx = N("ShaderNodeMixShader"); L(M("MULTIPLY", M("POWER", f, .7), top), mx.inputs[0]); L(out_from, mx.inputs[1]); L(em.outputs[0], mx.inputs[2]); L(mx.outputs[0], [q for q in t.nodes if q.bl_idname == "ShaderNodeOutputMaterial"][0].inputs[0])
def dirty(name, base, dirt="0a0907", rough=.6, streak=.6, splash=.8, bump=.25, grain=30, metal=0, rust=0, tile=0, coat=0):
    """a worn surface: stains that run down, a dark band at the foot of the wall, spots, and a skin that isn't smooth"""
    m = bpy.data.materials.get(name)
    if m: return m
    m = mat(name, base, rough=rough, metal=metal, coat=coat); t, N, L, M, noise, step, mixc, clock, P_, sp, b, g = nodes(m)
    mp = N("ShaderNodeMapping"); mp.inputs["Scale"].default_value = (3.2, 3.2, .28); L(P_, mp.inputs[0]); st = step(noise(mp.outputs[0], 1.6, 5), .46, .70); blot = step(noise(P_, 1.3, 6, dist=.6), .42, .72); foot = M("MULTIPLY", M("SUBTRACT", 1, step(M("ADD", sp[2], M("MULTIPLY", noise(P_, 5, 2), .25)), .15, .75)), splash); d = M("MINIMUM", M("ADD", M("ADD", M("MULTIPLY", st, streak), M("MULTIPLY", blot, .45)), foot), .93)
    c = mixc(d, base, dirt)
    if rust: c = mixc(M("MULTIPLY", step(noise(mp.outputs[0], 3.1, 6), .52, .64), rust), c, "4a1e0c")
    h = noise(P_, grain, 3)
    if tile:
        br = N("ShaderNodeTexBrick"); br.inputs["Scale"].default_value = tile; br.inputs["Mortar Size"].default_value = .012; cm = N("ShaderNodeCombineXYZ"); L(M("ADD", sp[1], sp[0]), cm.inputs[0]); L(sp[2], cm.inputs[1]); L(cm.outputs[0], br.inputs[0]); h = M("SUBTRACT", M("MULTIPLY", h, .3), br.outputs[1]); c = mixc(M("MULTIPLY", br.outputs[1], .75), c, "060504")
    L(c, b.inputs["Base Color"]); L(M("ADD", M("MULTIPLY", blot, -.22), rough + .12), b.inputs["Roughness"]); bp = N("ShaderNodeBump"); bp.inputs["Strength"].default_value = bump; bp.inputs["Distance"].default_value = .01; L(h, bp.inputs["Height"]); L(bp.outputs[0], b.inputs["Normal"]); air(t, N, L, M, sp, b.outputs[0]); return m
HPV = []; WATER = 1.8
def asphalt():
    m = mat("asphalt", "15171a", rough=.5); t, N, L, M, noise, step, mixc, clock, P_, sp, b, g = nodes(m); ax = M("ABSOLUTE", sp[0])
    low = M("ADD", noise(P_, .42, 4), M("MULTIPLY", step(ax, 1.3, 2.9), .10)); hole = M("SUBTRACT", 1, M("DIVIDE", M("SQRT", M("ADD", M("POWER", M("MULTIPLY", M("SUBTRACT", sp[0], 1.75), .75), 2), M("POWER", M("SUBTRACT", sp[1], 8.45), 2))), 1.25)); low = M("ADD", low, M("MULTIPLY", M("MAXIMUM", hole, 0), .30)); pud = step(low, .50, .57)                     # water stands in the low places and along the walls
    crack = N("ShaderNodeTexVoronoi"); crack.feature = "DISTANCE_TO_EDGE"; crack.inputs["Scale"].default_value = .9; wob = N("ShaderNodeVectorMath"); wob.operation = "ADD"; cn = N("ShaderNodeTexNoise"); cn.inputs["Scale"].default_value = 3; L(P_, cn.inputs["Vector"]); L(P_, wob.inputs[0]); sc = N("ShaderNodeVectorMath"); sc.operation = "SCALE"; sc.inputs["Scale"].default_value = .35; L(cn.outputs["Color"], sc.inputs[0]); L(sc.outputs[0], wob.inputs[1]); L(wob.outputs[0], crack.inputs["Vector"]); cr = M("MULTIPLY", M("SUBTRACT", 1, step(crack.outputs["Distance"], .006, .022)), step(noise(P_, .8, 2), .45, .6))
    pat = M("MULTIPLY", M("MULTIPLY", step(sp[0], -1.32, -1.30), M("SUBTRACT", 1, step(sp[0], -.52, -.50))), M("MULTIPLY", step(sp[1], 3.0, 3.02), M("SUBTRACT", 1, step(sp[1], 14.0, 14.02))))      # where they dug it up once
    line = M("MULTIPLY", M("LESS_THAN", M("ABSOLUTE", M("SUBTRACT", sp[0], 1.95)), .055), step(noise(P_, 9, 5), .46, .56))
    grit = noise(P_, 120, 2); med = noise(P_, 2.2, 5); c = mixc(med, "08090b", "131518"); c = mixc(M("MULTIPLY", pat, .12), c, "0a0b0c"); c = mixc(M("MULTIPLY", line, .6), c, "8a8878"); c = mixc(M("MULTIPLY", step(noise(P_, 26, 2), .66, .70), .5), c, "2e2a24"); c = mixc(cr, c, "020202"); c = mixc(M("MULTIPLY", pud, .75), c, "040506"); L(c, b.inputs["Base Color"])
    L(M("ADD", M("MULTIPLY", M("SUBTRACT", 1, pud), M("ADD", M("MULTIPLY", med, .26), M("SUBTRACT", .12, M("MULTIPLY", pat, .02)))), .03), b.inputs["Roughness"])
    sq = N("ShaderNodeVectorMath"); sq.operation = "MULTIPLY"; sq.inputs[1].default_value = (1.5, .13, 1); L(P_, sq.inputs[0]); trk = M("MULTIPLY", M("MULTIPLY", step(noise(sq.outputs[0], 1.0, 4), .50, .62), step(noise(P_, 14, 3), .40, .60)), .30); wet = M("MAXIMUM", pud, trk)      # and it runs in the tracks of wheels
    L(M("ADD", M("MULTIPLY", wet, .46), .02), b.inputs["Specular IOR Level"])
    inc = N("ShaderNodeSeparateXYZ"); L(g.outputs["Incoming"], inc.inputs[0]); ry = M("MAXIMUM", M("MULTIPLY", inc.outputs[1], -1), .05); far = M("DIVIDE", M("SUBTRACT", 68, sp[1]), ry); rip = M("SUBTRACT", noise(P_, 5.5, 3, w=clock(1.1)), .5); rip2 = M("SUBTRACT", noise(P_, 31, 2, w=clock(1.7)), .5); amp = M("ADD", .10, M("MULTIPLY", M("SUBTRACT", 1, pud), .30))
    zz = M("MULTIPLY", M("ADD", inc.outputs[2], M("MULTIPLY", M("ADD", rip, rip2), amp)), far); xx = M("ADD", sp[0], M("MULTIPLY", M("ADD", M("MULTIPLY", inc.outputs[0], -1), M("MULTIPLY", rip, .07)), far))
    def lobe(x0, z0, w, h, p): return M("POWER", M("MAXIMUM", M("SUBTRACT", 1, M("SQRT", M("ADD", M("POWER", M("DIVIDE", M("SUBTRACT", xx, x0), w), 2), M("POWER", M("DIVIDE", M("SUBTRACT", zz, z0), h), 2)))), 0), p)
    gap = M("SUBTRACT", 1, step(M("ABSOLUTE", xx), 3.2, 6.5)); blue = M("MULTIPLY", lobe(-1.2, 14, 9, 24, .9), 1.0); rose = M("MULTIPLY", lobe(4.2, 17, 5, 20, .9), 1.25); HP = N("ShaderNodeValue"); HP.outputs[0].default_value = 1; HPV.append(HP.outputs[0]); tot = M("ADD", blue, rose)
    L(mixc(M("DIVIDE", rose, M("MAXIMUM", tot, .001)), "3f66ff", "ff4f8c"), b.inputs["Emission Color"]); L(M("MULTIPLY", M("MULTIPLY", M("MULTIPLY", tot, gap), M("MULTIPLY", wet, M("SUBTRACT", 1, M("MULTIPLY", cr, .6)))), M("MULTIPLY", HP.outputs[0], WATER)), b.inputs["Emission Strength"])
    # rings of the drops in the puddles
    vo = N("ShaderNodeTexVoronoi"); vo.inputs["Scale"].default_value = 7; vo.voronoi_dimensions = "2D"; L(P_, vo.inputs["Vector"]); rs = N("ShaderNodeSeparateColor"); L(vo.outputs["Color"], rs.inputs[0]); ph = M("FRACT", M("ADD", clock(1.7), M("MULTIPLY", rs.outputs[0], 7.3))); rg = M("MULTIPLY", M("SINE", M("MULTIPLY", M("SUBTRACT", vo.outputs["Distance"], M("MULTIPLY", ph, .45)), 60)), M("MULTIPLY", M("SUBTRACT", 1, step(M("ABSOLUTE", M("SUBTRACT", vo.outputs["Distance"], M("MULTIPLY", ph, .45))), .02, .09)), M("SUBTRACT", 1, ph)))
    hh = M("ADD", M("MULTIPLY", M("SUBTRACT", 1, pud), M("SUBTRACT", M("ADD", M("MULTIPLY", grit, .9), M("MULTIPLY", med, .8)), M("MULTIPLY", cr, 1.2))), M("MULTIPLY", M("MULTIPLY", pud, rg), .10)); bp = N("ShaderNodeBump"); bp.inputs["Strength"].default_value = .55; bp.inputs["Distance"].default_value = .006; L(hh, bp.inputs["Height"]); L(bp.outputs[0], b.inputs["Normal"]); air(t, N, L, M, sp, b.outputs[0]); return m
FONTS["jp"] = bpy.data.fonts.load(bpy.utils.resource_path("LOCAL") + "/datafiles/fonts/Noto Sans CJK Regular.woff2"); words_ = words
def words(t, h, loc, m, w=600, *a, **k):
    jp = any(ord(c) > 0x2fff for c in t); o = words_(t, h, loc, m, "jp" if jp else w, *a, **k)
    if jp: o.data.size *= 2.35; o.data.offset = h * .022      # (this font is drawn small for its size)
    return o
def rune(x, y, z, h, m, seed):      # one sign of a script nobody can read: a spine, and strokes that hang on it
    q = random.Random(seed); w = h * .62; t = h * .115; sx = q.choice((-.5, .5, 0)) * w; bx(x + sx, y, z, t, .012, h, m)
    for v in q.sample((-.5, -.17, .17, .5), q.choice((2, 3))): f = q.choice((1, 1, .5)); bx(x + (w / 2 * (1 - f)) * q.choice((-1, 1)), y, z + v * (h - t), w * f + t, .012, t, m)
    if q.random() < .6: bx(x - sx if sx else x + w / 2, y, z + q.choice((-.25, .25)) * h, t, .012, h * .5, m)
    if q.random() < .45: bx(x + q.choice((-.2, .2)) * w, y, z + .02 * h, t * 1.3, .012, t * 1.3, m, 0, 0, .785)
def glow_m(c, k): return bpy.data.materials.get(f"gl{c}{k}") or mat(f"gl{c}{k}", "000000", emit=k, ec=c)
def flat(n, c, rough=.55, metal=0, coat=0): return bpy.data.materials.get(n) or mat(n, c, rough=rough, metal=metal, coat=coat)
# things are collected by material and become one mesh each: thousands of boxes cost no more than a few
BAT = {}
QF = ((0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)); QV = np.array([(x, y, z) for x in (-.5, .5) for y in (-.5, .5) for z in (-.5, .5)])
def geo(m, v, f):
    e = BAT.setdefault(m.name, [[], [], 0]); e[0].append(v); e[1] += [tuple(q + e[2] for q in p) for p in f]; e[2] += len(v)
def rot(v, rz=0, rx=0, ry=0):
    for a, (i, j) in ((rx, (1, 2)), (ry, (2, 0)), (rz, (0, 1))):
        if a: c, s = math.cos(a), math.sin(a); w = v.copy(); w[:, i] = v[:, i] * c - v[:, j] * s; w[:, j] = v[:, i] * s + v[:, j] * c; v = w
    return v
def bx(x, y, z, w, d, h, m, rz=0, rx=0, ry=0): geo(m, rot(QV * (w, d, h), rz, rx, ry) + (x, y, z), QF)
def cyl(a, b, ra, m, rb=None, n=10):
    a, b = np.array(a, float), np.array(b, float); rb = ra if rb is None else rb; u = (b - a) / (np.linalg.norm(b - a) + 1e-9); k = np.array((0, 0, 1.)) if abs(u[2]) < .9 else np.array((1., 0, 0)); e = np.cross(u, k); e /= np.linalg.norm(e); g = np.cross(u, e); q = np.arange(n) * 2 * math.pi / n; ring = np.outer(np.cos(q), e) + np.outer(np.sin(q), g); geo(m, np.concatenate([a + ring * ra, b + ring * rb]), [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)] + [tuple(range(n))[::-1], tuple(range(n, 2 * n))])
def flush():
    for n, (v, f, _) in BAT.items(): me = bpy.data.meshes.new(n); me.from_pydata(np.concatenate(v).tolist(), [], f); me.materials.append(bpy.data.materials[n]); me.update(); C.objects.link(bpy.data.objects.new("b_" + n, me))
    BAT.clear()
def cable(pts, rad, m, sag=0, n=18):
    cu = bpy.data.curves.new("wire", "CURVE"); cu.dimensions = "3D"; cu.bevel_depth = rad; cu.bevel_resolution = 1; s_ = cu.splines.new("POLY"); P_ = []
    for i in range(len(pts) - 1):
        a, b = Vector(pts[i]), Vector(pts[i + 1])
        for k in range(n + (i == len(pts) - 2)): u = k / n; p = a.lerp(b, u); p.z -= sag * (1 - (2 * u - 1) ** 2); P_.append(p)
    s_.points.add(len(P_) - 1); [setattr(q, "co", (*p, 1)) for q, p in zip(s_.points, P_)]; cu.materials.append(m); o = bpy.data.objects.new("wire", cu); C.objects.link(o); return o
def lamp(x, y, z, e, c, s=.8, rot_=None, spec=0):
    l = bpy.data.lights.new("l", "AREA"); l.use_shadow = e >= 50; l.volume_factor = 1 if e >= 50 else 0; l.energy = e; l.size = s; l.color = srgb(c)[:3]; o = bpy.data.objects.new("l", l); o.location = (x, y, z); C.objects.link(o); o.visible_camera = False; l.specular_factor = spec
    if rot_: o.rotation_euler = rot_
    return o
def spot(x, y, z, e, c, deg=90, rot_=None, s=.06, blend=.75, shadow=True): l = bpy.data.lights.new("s", "SPOT"); l.energy = e; l.color = srgb(c)[:3]; l.spot_size = math.radians(deg); l.spot_blend = blend; l.shadow_soft_size = s; l.specular_factor = .35; l.use_shadow = shadow; o = bpy.data.objects.new("s", l); o.location = (x, y, z); C.objects.link(o); o.rotation_euler = rot_ or (0, 0, 0); return o
def point(x, y, z, e, c, s=.05): l = bpy.data.lights.new("p", "POINT"); l.use_shadow = False; l.volume_factor = 0; l.energy = e; l.shadow_soft_size = s; l.color = srgb(c)[:3]; l.specular_factor = .3; o = bpy.data.objects.new("p", l); o.location = (x, y, z); C.objects.link(o); return o
# scanned things (CC0, see docs/CREDITS)
LIB = {}; MODELS = os.environ.get("BOXMODELS", os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../models")) + "/"
def model(n):
    if n in LIB: return LIB[n]
    old = set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=MODELS + n + ".glb"); new = [o for o in bpy.data.objects if o not in old]; bpy.context.view_layer.update(); ms = [o for o in new if o.type == "MESH"]; v, f, mi, uv, mats = [], [], [], [], []
    for o in ms:
        me = o.data; b = len(v); v += [tuple(o.matrix_world @ q.co) for q in me.vertices]; k = len(mats); mats += list(me.materials); ul = me.uv_layers.active
        for p in me.polygons: f.append([b + q for q in p.vertices]); mi.append(k + p.material_index); uv += [tuple(ul.data[q].uv) if ul else (0, 0) for q in p.loop_indices]
    v = np.array(v); lo, hi = v.min(0), v.max(0); v -= ((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, lo[2]); me = bpy.data.meshes.new(n); me.from_pydata(v.tolist(), [], f); [me.materials.append(q) for q in mats]; me.polygons.foreach_set("material_index", mi); u = me.uv_layers.new(); u.data.foreach_set("uv", np.array(uv).reshape(-1)); me.polygons.foreach_set("use_smooth", [True] * len(f)); me.update()
    for o in new: bpy.data.objects.remove(o)
    for q in mats:      # everything here is used and a little damp
        for e in (q.node_tree.nodes if q and q.node_tree else ()):
            if e.bl_idname == "ShaderNodeBsdfPrincipled": e.inputs["Coat Weight"].default_value = .12
    LIB[n] = me; return me
PROPS = os.environ.get("BOXPROPS", os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../../props")) + "/"; RAW = {}
def set_(n, part=None):      # one piece out of a set from Poly Haven, or the whole thing
    key = n + "/" + (part or "")
    if key in LIB: return LIB[key]
    if n not in RAW:
        old = set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=PROPS + f"{n}/{n}.gltf"); bpy.context.view_layer.update(); RAW[n] = []
        for o in [o for o in bpy.data.objects if o not in old]:
            if o.type == "MESH": me = o.data.copy(); me.transform(o.matrix_world); RAW[n].append((o.name.split(".")[0], me))
            bpy.data.objects.remove(o)
    L_ = [me for k, me in RAW[n] if part is None or k == part]; v = np.concatenate([np.array([tuple(q.co) for q in me.vertices]) for me in L_]); lo, hi = v.min(0), v.max(0); out = []
    for me in L_: q = me.copy(); q.transform(Matrix.Translation((-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2]))); out.append(q)
    LIB[key] = out; return out
def get(n, x, y, z=0, face=0, s=1, rx=0, ry=0, part=None): return [(lambda o: (C.objects.link(o), setattr(o, "location", (x, y, z)), setattr(o, "rotation_euler", (rx, ry, math.radians(face))), setattr(o, "scale", (s,) * 3), o)[-1])(bpy.data.objects.new(n, me)) for me in set_(n, part)]
def put(n, x, y, z=0, face=0, s=1, rx=0, ry=0): o = bpy.data.objects.new(n, model(n)); C.objects.link(o); o.location = (x, y, z); o.rotation_euler = (rx, ry, math.radians(face)); o.scale = (s,) * 3; return o
# ---- surfaces
conc = dirty("conc", "666864", "0e0f0e", .62, .8); conc2 = dirty("conc2", "505a58", "0c0e0e", .6, .9); plas = dirty("plas", "74664e", "140f0a", .7, .9); tiles = dirty("tiles", "72847e", "101614", .22, .7, tile=7, coat=.4); brick = dirty("brick", "5e4238", "0f0908", .7, .7, tile=3.5, bump=.5); WALLS = [conc, conc2, plas, tiles, brick]
iron = dirty("iron", "26292b", "070707", .45, .5, metal=.7, rust=.5); galv = dirty("galv", "6a7072", "14110e", .4, .7, metal=.8, rust=.35); shut = dirty("shut", "74807c", "12100c", .42, .9, metal=.55, rust=.55); shut2 = dirty("shut2", "54647a", "100e0c", .42, .9, metal=.5, rust=.6); pvc = dirty("pvc", "7a7a70", "1a1510", .5, .8); rub_ = flat("rubb", "0a0b0c", .5, 0, .3); dark = flat("rd", "0c0d10"); paper = [dirty("pap%d" % i, c, "2a241a", .8, .5, 0, .1) for i, c in enumerate(("a8a08c", "8c7c54", "6e3a30", "566a70", "b4b0a4"))]; card = dirty("card", "7a5c3c", "1e140c", .85, .5, .5, .2); wood = dirty("wd", "4e3420", "120a06", .5, .4, .3, .3); steel = flat("rst", "8a9092", .32, .9); awn = [dirty("awn%d" % i, c, "0c0a09", .7, .9, 0, .2) for i, c in enumerate(("5a2420", "24423e", "3c3c40"))]
bpy.ops.mesh.primitive_plane_add(size=400, location=(0, 0, 0)); add(bpy.context.object, asphalt(), False)
def txt(s, h, x, y, z, m, side, w=600, sp=1.0):      # words on a wall: side -1 is the left wall (read from the street), +1 the right one
    return words(s, h, (x, y, z), m, w, (math.pi / 2, 0, math.pi / 2 if side < 0 else -math.pi / 2), sp=sp)
# ---- the fronts
def pipe(s, y, z0, z1, m=None, rad=.045): x = s * (WX - .07); m = m or pvc; cyl((x, y, z0), (x, y, z1), rad, m, n=9); [cyl((x, y, z), (x, y, z + .07), rad * 1.25, galv, n=9) for z in np.arange(z0 + .5, z1, 1.3)]
def aircon(s, y, z): get("exterior_aircon_unit", s * (WX - .20), y, z - .62, -90 * s, .95, part="exterior_aircon_unit" + r.choice(("", "_rusted", "_rusted"))); z_ = max(2.95, z - 1.85); z - .35 > z_ + .1 and bx(s * (WX - .012), y + .3, (z - .35 + z_) / 2, .012, .16, z - .35 - z_, dirty("run", "3a2214", "140a05", .8, 1., 0))
def meters(s, y, z, n=3): x = s * (WX - .09); [(bx(x, y + i * .34, z + (i % 2) * .05, .16, .26, .36, pvc), cyl((x - s * .08, y + i * .34, z + .05 + (i % 2) * .05), (x - s * .10, y + i * .34, z + .05 + (i % 2) * .05), .085, flat("mgl", "3c4648", .12), n=14), cyl((x, y + i * .34, z + .18), (x, y + i * .34, z + 1.1), .014, rub_, n=6)) for i in range(n)]; bx(x, y + (n - 1) * .17, z + 1.1, .1, n * .34 + .1, .1, galv)
def rolled(s, y, w, z0=0, m=None):      # a shutter; z0 above 0: half open
    x = s * (WX + .05); m = m or r.choice((shut, shut2, shut)); H = 2.55
    for i in range(int((H - z0) / .085)): z = z0 + .0425 + i * .085; bx(x - s * .012 * (i % 2), y, z, .05, w - .12, .078, m)
    bx(x - s * .03, y, z0 + .03, .07, w - .1, .06, iron); bx(s * (WX - .10), y, H + .17, .34, w, .34, m); [bx(s * (WX - .01), y + q * (w / 2 - .03), H / 2, .1, .07, H, iron) for q in (-1, 1)]
def poster(s, y, z, w, h, k=None, t=None, off=.0): x = s * (WX - .035 - off); m = k if k is not None else r.choice(paper); bx(x, y, z, .004, w, h, m, rx=r.uniform(-.05, .05)); bx(x - s * .004, y, z + h * .12, .002, w * .78, h * .4, r.choice((paper[2], paper[3], dark))) if r.random() < .7 else None; txt(t, w * .15, x - s * .008, y, z - h * .28, dark, s, 600) if t else None
def awning(s, y, w, m, z=2.72, out=1.05):
    n = int(w / .16); [bx(s * (WX - out / 2), y - w / 2 + (i + .5) * w / n, z + (.012 if i % 2 else 0), out * 1.02, w / n * .98, .025, m, ry=s * .16) for i in range(n)]; bx(s * (WX - out), y, z - .15, .02, w, .16, m); [cyl((s * WX, y + q * w * .46, z - .25), (s * (WX - out), y + q * w * .46, z - .1), .012, iron, n=6) for q in (-1, 1)]
def upper(s, y, w, H, m):      # everything above the shop: wall, windows that people live behind, boxes, laundry
    bx(s * (WX + 1.6), y, (H + 2.9) / 2, 3.2, w - .03, H - 2.9, m); bx(s * (WX - .04), y, 2.95, .2, w, .14, conc2); bx(s * (WX - .03), y, 5.9, .16, w, .12, conc2); n = max(1, int(w / 1.5))
    for z in (4.35, 7.2, 10):
        if z > H - 1: break
        for i in range(n):
            yy = y - w / 2 + (i + .5) * w / n; x = s * (WX - .01); lit_ = r.random() < .42; lit_ = lit_ and (i * 7 + int(z * 3) + int(abs(y) * 5)) % 4 == 0; bx(x, yy, z, .06, 1.02, 1.16, iron); bx(x - s * .03, yy, z, .03, .9, 1.04, glow_m(r.choice((WARM, WARM, "ffd9a0", TUBE)), r.choice((.25, .5, .8))) if lit_ else flat("wgl", "0a0e12", .08, 0, 1)); bx(x - s * .05, yy, z, .02, .05, 1.1, iron)
            if lit_ and r.random() < .6: bx(x - s * .047, yy + r.choice((-.24, .24)), z, .004, .44, 1.04, flat("curt", r.choice(("5a3a28", "6a5a44")), .9))
            if r.random() < .5: [bx(x - s * .30, yy - .5 + q * .1, z - .35, .012, .012, .75, iron) for q in range(11)]; [bx(x - s * .30, yy, z - .35 + q, .02, 1.05, .02, iron) for q in (-.37, .37)]; [bx(x - s * .15, yy + q * .52, z - .35, .3, .012, .75 * .03, iron) for q in (-1, 1)]
            if r.random() < .55: aircon(s, yy + .1, z - .95)
    if r.random() < .6: y0 = y - w * .3; cyl((s * (WX - .1), y0, 5.1), (s * (WX - 1.25), y0, 5.25), .012, galv, n=6); [bx(s * (WX - .25 - q * .26), y0, 4.88 - r.uniform(0, .12), .2, .015, r.uniform(.45, .75), flat("cl%d" % (q % 3), ("6a7478", "7a4a44", "a09c90")[q % 3], .95), ry=r.uniform(-.04, .04)) for q in range(4)]
def vert(x, y, word, h, col, k=3.2, s=1, two=True):      # a tall sign of a business, hung from the wall on arms; some letters are weak
    n = len(word); H = n * h * 1.22 + .2; z0 = 6.4; bx(x, y, z0 - H / 2, h * 1.35, .22, H, iron); [cyl((x, y, z0 - q * H), (s * WX, y, z0 - q * H + .1), .02, iron, n=6) for q in (.12, .88)]
    for i, ch in enumerate(word): kk = k * (1 if r.random() > .16 else .07); rune(x, y - .116, z0 - .1 - (i + .5) * h * 1.22, h * .80, glow_m(col, round(kk, 2)), ord(ch) * 7 + i) if word[0] == "@" else setattr(words(ch, h * .82, (x, y - .116, z0 - .1 - (i + .5) * h * 1.22), glow_m(col, round(kk, 2)), {"HOTEL": 900, "LAUNDRY": 300, "BAR": 900, "ROOMS": 300}.get(word, 600), (math.pi / 2, 0, 0)), "scale", ({"HOTEL": 1.12, "LAUNDRY": .78, "BAR": .8, "MEMORY": 1.0, "PAWN": 1.25}.get(word, .9), 1, 1))
    [bx(x + q * h * .65, y - .118, z0 - H / 2, .02, .012, H - .08, glow_m(col, k * .6)) for q in (-1, 1)]; lamp(x, y - .5, z0 - H / 2, 60, col, .5, (math.radians(65), 0, 0))
def closed(s, y, w, m, lamp_=False):
    for q in (-1, 1): bx(s * (WX + .2), y + q * (w / 2 - .12), 1.45, .5, .24, 2.9, m)
    rolled(s, y, w - .48); [poster(s, y - w * .3 + q * .42, r.uniform(1.15, 1.7), r.uniform(.24, .36), r.uniform(.34, .5), t=r.choice((None, "ROOM", "LOST CAT", None))) for q in range(r.randint(1, 4))]
    if lamp_: put("caged-wall-lamp", s * (WX - .12), y + w * .4, 2.2, 90 * s * -1, 1); bx(s * (WX - .12), y + w * .4, 2.42, .06, .14, .26, glow_m(WARM, 5)); point(s * (WX - .35), y + w * .4, 2.35, 16, WARM)
def doors(s, y, w, m, art=0):      # a row of narrow shutters, one of them painted over at night
    n = int(w // 1.35); [get("rollershutter_door", s * (WX - .02), y + (i - (n - 1) / 2) * 1.32, 0, -90 * s, 1.06, part="rollershutter_door" + ("_graffiti" if i == art else "")) for i in range(n)]; [bx(s * (WX + .12), y + (i - n / 2) * 1.32, 1.45, .4, .20, 2.9, m) for i in range(n + 1)]; bx(s * (WX + .15), y, 2.75, .4, w, .4, m); [bx(s * (WX + .15), y + q * (w / 2 - (w - n * 1.32) / 4), 1.45, .44, (w - n * 1.32) / 2, 2.9, m) for q in (-1, 1)]; [poster(s, y + (i - n / 2) * 1.32, r.uniform(1.3, 1.7), .17, .25, off=.06) for i in range(1, n)]
# ---- rooms one can look into
KIT = [dirty("g%d" % i, c, "14100b", .55, .25, .1, .2, 40) for i, c in enumerate(("5c2e22", "6e5630", "2e464c", "7c786c", "38404e", "4a2c36", "434a36", "8a7f68", "26282b", "5c6062"))]
def shelf(x, y, z0, z1, L_, d, rows, along="x", fill=.9, kinds="bbbcs", lab=True):      # boards on posts, full of different things, leaning, with gaps
    for sx in (-.5, .5): (bx(x + sx * L_, y, (z0 + z1) / 2 + .1, .035, d, z1 - z0 + .3, iron) if along == "x" else bx(x, y + sx * L_, (z0 + z1) / 2 + .1, d, .035, z1 - z0 + .3, iron))
    gap = (z1 - z0) / max(1, rows - 1)
    for j in range(rows):
        z = z0 + gap * j; bx(x, y, z, L_ if along == "x" else d, d if along == "x" else L_, .025, wood if j % 2 else galv); u = -L_ / 2 + .06
        while u < L_ / 2 - .08:
            k = r.choice(kinds); w = {"b": r.uniform(.07, .24), "c": r.uniform(.07, .11), "s": r.uniform(.03, .05)}[k]; h = min(gap - .05, {"b": r.uniform(.08, .26), "c": r.uniform(.10, .24), "s": r.uniform(.2, .3)}[k]); uu = u + w / 2
            if r.random() < fill:
                m = r.choice(KIT); a, b = (x + uu, y + r.uniform(-.03, .03)) if along == "x" else (x + r.uniform(-.03, .03), y + uu); dd = d * r.uniform(.55, .85)
                if k == "c": cyl((a, b, z + .013), (a, b, z + .013 + h), w * .48, m, n=12); cyl((a, b, z + .013 + h), (a, b, z + .03 + h), w * .3, r.choice(KIT), n=10)
                elif along == "x": bx(a, b, z + .013 + h / 2, w * .95, dd, h, m, rz=r.uniform(-.12, .12) if k == "b" else 0, ry=r.choice((0, 0, .12)) if k == "s" else 0); (bx(a, b - dd / 2 * (1 if lab else -1) - .002, z + h * .55, w * .6, .004, h * .3, paper[4]) if k == "b" and r.random() < .5 else None)
                else: bx(a, b, z + .013 + h / 2, dd, w * .95, h, m, rz=r.uniform(-.1, .1))
            u += w + r.choice((.005, .01, .02, .09))
def shell_(s, y, w, D, wal, flo, cei, H=SH):
    xc = s * (WX + D / 2); bx(xc, y, .03, D, w, .06, flo); bx(xc, y, H + .05, D, w, .1, cei); bx(s * (WX + D + .05), y, H / 2, .1, w, H, wal); [bx(xc, y + q * (w / 2 - .04), H / 2, D, .08, H, wal) for q in (-1, 1)]; bx(s * (WX + .05), y, H + .12, .2, w, .28, iron)
NOOD = []
def noodles(s, y, w):
    D = 3.0; NOOD[:] = [s, y, w]; shell_(s, y, w, D, dirty("nw", "6e4c2e", "120a05", .6, .9), dirty("nf", "241a14", "060403", .3, .5), dirty("nc", "1c1612", "060403", .8, .9)); X_ = lambda d: s * (WX + d); q = random.Random(41); old = dirty("oldwood", "3c2416", "0a0503", .32, .7, coat=.5); pap = [mat("menu%d" % i, c, rough=.9, emit=.10, ec="e0a060") for i, c in enumerate(("b8a888", "a89068", "b09a90"))]; red_ = mat("noren", "6a160e", rough=.95, emit=.10, ec="b02a14"); ink = flat("ink", "0c0806", .8)
    bx(X_(.33), y, .52, .06, w - .5, 1.04, old); [bx(X_(.295), y - w / 2 + .3 + k * .17, .52, .012, .010, 1.0, dark) for k in range(int((w - .5) / .17))]; bx(X_(.28), y, 1.045, .52, w - .4, .05, old); bx(X_(.60), y, 1.22, .22, w - .5, .035, old); bx(X_(.60), y, 1.13, .03, w - .5, .16, old); bx(X_(.98), y, .55, .55, w - .6, 1.1, steel)
    # on the counter: bowls, chopsticks in jars, bottles, a box of napkins
    for k in range(6):
        yy = y - w * .40 + k * w * .158; c = KIT[(7, 0, 8, 7, 3, 0)[k]]
        if k != 2: cyl((X_(.22), yy, 1.07), (X_(.22), yy, 1.145), .045, c, .088, 22); cyl((X_(.22), yy, 1.138), (X_(.22), yy, 1.140), .078, flat("soup", "5a2e0c", .12, 0, .8), n=20); [cyl((X_(.12), yy - .05 + e * .014, 1.152), (X_(.33), yy + .03 + e * .014, 1.158), .003, old, n=5) for e in (0, 1)] if k % 2 else None
        cyl((X_(.44), yy + .17, 1.07), (X_(.44), yy + .17, 1.18), .034, KIT[q.randrange(8)], n=14); [cyl((X_(.44), yy + .17, 1.10), (X_(.44 + q.uniform(-.03, .03)), yy + .17 + q.uniform(-.03, .03), 1.31), .003, old, n=5) for _ in range(9)]
        for e in range(3): h = q.uniform(.11, .19); yy2 = yy + .26 + e * .058; cyl((X_(.46), yy2, 1.07), (X_(.46), yy2, 1.07 + h), .023, r.choice((KIT[0], KIT[2], KIT[6])), n=12); cyl((X_(.46), yy2, 1.07 + h), (X_(.46), yy2, 1.07 + h + .05), .020, KIT[q.randrange(8)], .008, 12)
    for k in range(9): cyl((X_(.60), y - w * .38 + k * .11, 1.24), (X_(.60), y - w * .38 + k * .11, 1.24 + .032 * (2 + k % 4)), .070, KIT[7], .085, 18)      # bowls in stacks
    # the kitchen: two big pots, a hood, a duct that goes up and out, things on hooks
    for yy, k in ((y - .75, 1.0), (y + .45, 1.12)): cyl((X_(1.0), yy, 1.10), (X_(1.0), yy, 1.10 + .46 * k), .25 * k, steel, n=28); cyl((X_(1.0), yy, 1.10 + .46 * k), (X_(1.0), yy, 1.12 + .46 * k), .265 * k, galv, n=28); [cyl((X_(1.0) + .17 * math.cos(e), yy + .17 * math.sin(e), 1.095), (X_(1.0) + .17 * math.cos(e), yy + .17 * math.sin(e), 1.125), .012, glow_m("4a7cff", 2.0), .003, 6) for e in np.arange(0, 6.28, .35)]
    put("enamel-cooking-pot", X_(.95), y - 1.45, 1.10, 20, 1.3); bx(X_(1.15), y, 2.34, .9, w * .72, .30, iron); cyl((X_(1.15), y + .9, 2.4), (X_(1.15), y + .9, 3.0), .16, galv, n=16); pipe(s, y + w / 2 - .25, 2.7, 6.2, galv, .11)
    bx(X_(.74), y, 2.16, .025, w * .8, .025, iron); [(cyl((X_(.74), y - 1.3 + k * .19, 2.15), (X_(.74), y - 1.3 + k * .19, 1.95 - .05 * (k % 3)), .006, steel, n=6), cyl((X_(.74), y - 1.3 + k * .19, 1.95 - .05 * (k % 3)), (X_(.76), y - 1.3 + k * .19, 1.90 - .05 * (k % 3)), .05 if k % 2 else .03, steel, .03, 14)) for k in range(14) if k not in (6, 7)]
    shelf(X_(D - .2), y, 1.25, 2.2, w * .85, .22, 4, "y", kinds="ccbc"); shelf(X_(D - .2), y, .3, .9, w * .85, .3, 3, "y", kinds="bbc")
    # paper strips with what there is, from the beam over the counter; some hang crooked
    for k, t in enumerate(("醤油", "味噌", "塩", "餃子", "酒", "叉焼", "大盛", "替玉", "麦酒", "辛口", "水")):
        yy = y - w * .41 + k * w * .083; a = q.uniform(-.07, .07); z = 2.10 - q.uniform(0, .04); bx(X_(.50), yy, z, .003, .105, .34, pap[k % 3], rx=a); [words(ch, .085, (X_(.50) - s * .006, yy, z + .08 - e * .115), ink, 600, (math.pi / 2, 0, math.pi / 2 if s < 0 else -math.pi / 2)) for e, ch in enumerate(t)]
    # short curtains at the front edge, and lanterns at both ends
    n = 7; pw = (w - .5) / n
    for k, ch in enumerate("  らーめん "[:n + 1][1:]):
        yy = y - w / 2 + .25 + (k + .5) * pw
        if k == 5: continue
        bx(X_(-.16), yy, 2.17, .008, pw * .94, .42, red_, ry=.05 * (k % 3 - 1)); ch != " " and words(ch, .24, (X_(-.16) - s * .012, yy, 2.17), flat("white_", "b0a890", .9), 600, (math.pi / 2, 0, math.pi / 2 if s < 0 else -math.pi / 2))
    cyl((X_(-.16), y - w / 2 + .2, 2.39), (X_(-.16), y + w / 2 - .2, 2.39), .014, old, n=8)
    for yy, on in ((y - w / 2 + .05, 1), (y + w / 2 - .15, 1), (y + w / 2 + .32, 0)):
        x = X_(-.62); m = glow_m("ff3418", 1.15) if on else flat("lant", "4a1410", .9); zs = [(-.25, .09), (-.20, .135), (-.10, .165), (0, .172), (.10, .165), (.20, .135), (.25, .09)]; [cyl((x, yy, 2.03 + a[0]), (x, yy, 2.03 + b[0]), a[1], m, b[1], 26) for a, b in zip(zs, zs[1:])]; [cyl((x, yy, 2.03 + e * .07 - .003), (x, yy, 2.03 + e * .07 + .003), .172 - .004 * e * e, dark, n=26) for e in range(-3, 4)]; [cyl((x, yy, 2.03 + e * .27 - .02), (x, yy, 2.03 + e * .27 + .02), .085, ink, n=20) for e in (-1, 1)]; cyl((x, yy, 2.3), (x, yy, 2.62), .005, rub_, n=5)
        words("麺", .20, (x, yy - .182, 2.03), ink, 600, (math.pi / 2, 0, 0))
        on and lamp(x, yy, 1.75, 9, "ff3a1c", .2)
    awning(s, y, w, awn[0]); [get("metal_stool_02", X_(-.28), y - w * .33 + k * w * .22, 0, k * 37, 1.68) for k in range(4)]
    txt("ラーメン", .30, s * (WX - 1.07), y, 2.58, glow_m("ffcf90", 1.7), s, 600, 1.15); [cable([(X_(.2), y - w / 2 + .2 + k * .9, 2.56), (X_(.24), y - w / 2 + .7 + k * .9, 2.50), (X_(.2), y - w / 2 + 1.1 + k * .9, 2.57)], .006, rub_, .05, 8) for k in range(4)]
def laundry(s, y, w):
    D = 3.6; shell_(s, y, w, D, dirty("lw", "6a8084", "1a2626", .35, .5, tile=6), dirty("lf", "5a6466", "141818", .25, .5, tile=2.5), flat("lc", "707a7a")); X_ = lambda d: s * (WX + d)
    for a in range(2):
        for q in range(int((w - .4) / .68)):
            yy = y - w / 2 + .54 + q * .68; bx(X_(D - .36), yy, .55 + a * 1.0, .66, .64, .96, flat("wash", "a4b0b0", .3, 0, .4)); cyl((X_(D - .70), yy, .5 + a), (X_(D - .74), yy, .5 + a), .2, steel, n=20); cyl((X_(D - .735), yy, .5 + a), (X_(D - .745), yy, .5 + a), .165, glow_m("8fd8e0", .5) if r.random() < .4 else dark, n=20); bx(X_(D - .70), yy + .1, .9 + a, .01, .3, .06, glow_m(TUBE, .6))
    bx(X_(1.5), y, .46, .4, w * .5, .05, wood); [bx(X_(1.5), y + q * w * .2, .22, .05, .05, .44, iron) for q in (-1, 1)]; [put("blue-plastic-drum", X_(.6), y + w * .32, .06, 0, .7)]; bx(X_(1.5), y - .3, .62, .34, .46, .28, KIT[7], rz=.3); [bx(X_(1.2), y + q, 2.58, .1, 1.2, .05, glow_m("d8fff4", 5)) for q in (-.8, .8)]; lamp(X_(1.5), y, 2.5, 16, "a8e8e0", .6)
    for q in range(4): bx(X_(0), y - w / 2 + .05 + q * (w - .1) / 3, 1.3, .06, .06, 2.6, steel)
    txt("LAUNDRY", .24, s * (WX - .06), y, 2.72, glow_m("a8ece4", 2.2), s, 600, 1.1)
def records(s, y, w):
    D = 3.6; shell_(s, y, w, D, dirty("mw", "4a2a34", "10060a", .6, .5), dirty("mf", "3a2418", "0c0604", .4, .4), dark); X_ = lambda d: s * (WX + d)
    for q in (-1, 1):
        for j in range(3): bx(X_(.8 + j * .95), y + q * w * .24, .45, .85, w * .3, .8, wood); [bx(X_(.45 + j * .95 + e * .075), y + q * w * .24 + r.uniform(-.02, .02), .98, .012, w * .27, .28, r.choice(KIT), ry=s * .18) for e in range(9)]
    [bx(X_(D - .03), y - w * .36 + q * .4, 1.35 + a * .38, .02, .32, .32, r.choice(KIT)) for q in range(int(w * .76 / .4)) for a in range(3)]; lamp(X_(1.6), y, 2.5, 12, "9fd8ff", .5); [cyl((X_(.9 + q), y, 2.6), (X_(.9 + q), y, 2.3), .06, iron, .14, 12) for q in range(2)]; [cyl((X_(.9 + q), y, 2.31), (X_(.9 + q), y, 2.28), .05, glow_m("ffc890", 12), n=10) for q in range(2)]; txt("MEMORY BOUGHT & SOLD", .15, s * (WX - .06), y, 2.72, glow_m("7fe0ff", 2.4), s, 600, 1.1)
    for q in range(3): bx(X_(0), y - w / 2 + .05 + q * (w - .1) / 2, 1.3, .07, .07, 2.6, wood)
def chemist(s, y, w):
    D = 3.0; shell_(s, y, w, D, dirty("cw", "8a968c", "20281f", .5, .5), dirty("cf", "6a7068", "161a14", .25, .5, tile=3), flat("cc", "808a80")); X_ = lambda d: s * (WX + d); shelf(X_(D - .2), y, .3, 2.3, w * .9, .26, 7, "y", .95, "bbcc"); bx(X_(1.1), y + .2, .5, .5, w * .6, .95, flat("cct", "a8b4aa", .25)); [shelf(X_(.9), y + q * (w / 2 - .25), .4, 1.9, 1.4, .3, 5, "x") for q in (-1, 1)]; [bx(X_(1.2), y + q, 2.58, .1, 1.2, .05, glow_m("eafff2", 5)) for q in (-.7, .7)]; lamp(X_(1.4), y, 2.5, 14, "b8ffd8", .5)
    for a in (0, 1): bx(s * (WX - .5), y - w / 2 + .3, 3.25, .62 if a else .2, .08, .2 if a else .62, glow_m("38e08a", 2.2))
    for q in range(4): bx(X_(0), y - w / 2 + .05 + q * (w - .1) / 3, 1.3, .06, .06, 2.6, steel)
# ---- the lane, house by house: (side, from, to, what)
ROWS_ = [(-1, -9, -4, "closed"), (-1, -4, 1.4, "laundry"), (-1, 1.4, 5.0, "closed"), (-1, 5.0, 9.4, "noodles"), (-1, 9.4, 10.7, "gap"), (-1, 10.7, 14.6, "closed"), (-1, 14.6, 19, "laundry"), (-1, 19, 23, "closed"), (-1, 23, 27, "records"), (-1, 27, 32, "closed"), (1, -9, -3, "chemist"), (1, -3, 2.6, "closed"), (1, 2.6, 7.0, "closed"), (1, 7.0, 10.2, "shop"), (1, 10.2, 14.4, "closed"), (1, 14.4, 18.4, "records"), (1, 18.4, 22.5, "closed"), (1, 22.5, 27, "chemist"), (1, 27, 32, "closed")]
for s, a, b, k in ROWS_:
    y, w = (a + b) / 2, b - a; m = r.choice(WALLS); H = r.uniform(7.5, 12.5)
    if k == "gap": bx(s * (WX + 2.5), y, 4, .3, w, 8, brick); [pipe(s * 1.0, y - .5 + q * .22, 0, 8, galv, .05) for q in range(3)]; bx(s * (WX + 1.0), y, .55, 1.0, .8, 1.1, iron); continue
    upper(s, y, w, H, m)
    if (s, a) in ((1, 2.6), (-1, 10.7), (1, 10.2)): doors(s, y, w, m, {2.6: 2, 10.7: 0, 10.2: 1}[a])
    elif k == "closed": closed(s, y, w, m, (s, a) in ((1, 18.4),))
    elif k != "shop": globals()[k](s, y, w)
for s in (-1, 1):
    y = 32
    while y < 64: w = r.uniform(3.6, 5.5); upper(s, y + w / 2, w, r.uniform(8, 15), r.choice(WALLS)); bx(s * (WX + .6), y + w / 2, 1.45, 1.2, w, 2.9, r.choice(WALLS)); (bx(s * (WX - .02), y + w / 2, 1.4, .05, w * .7, 1.9, glow_m(r.choice((WARM, TUBE, WARM)), .7)) if r.random() < .5 else rolled(s, y + w / 2, w * .8)); y += w
bx(0, -14, 5, 12, .5, 10, conc2); [bx(-2.5 + q * 1.6, -13.7, 3 + (q % 2) * 2, .9, .1, 1, glow_m(WARM, .5)) for q in range(4)]
for x, y, t, h, c, s in ((-2.55, 13.2, "HOTEL", .62, RED, -1), (2.6, 17.6, "メモリ", .62, "7fe0ff", 1), (-2.6, 21.5, "@tkuvo", .56, TEAL, -1), (2.55, 25, "空室", .8, WARM, 1), (-2.5, 31, "BAR", .8, RED, -1), (2.5, 38, "質屋", 1.1, TEAL, 1)): vert(x, y, t, h, c, 3.0, s)
# ---- her light: it comes from the far end, over the roofs, blue with some rose in it, and everything between throws its shadow towards us
HERS = []; RLIT = []
def aim(o, q): o.rotation_euler = (Vector(q) - o.location).to_track_quat("-Z", "Y").to_euler(); return o
for p_, q_, e, c, deg in (((-2.2, 66, 15), (.3, 9, 0), 52000, "3f66ff", 15), ((4.5, 60, 19), (-1.0, 14, 0), 15000, "ff4f8c", 11)): o = aim(spot(*p_, e, c, deg, s=.35, blend=1.0), q_); o.data.specular_factor = 1; o.data.volume_factor = .35; HERS.append((o, e))
def glow_sheet(x, y, z, w, h, c, k, c2=None):      # light in the mist: soft at every edge, slowly changing
    me = bpy.data.meshes.new("gs"); me.from_pydata([(-w / 2, 0, -h / 2), (w / 2, 0, -h / 2), (w / 2, 0, h / 2), (-w / 2, 0, h / 2)], [], [(0, 1, 2, 3)]); me.uv_layers.new().data.foreach_set("uv", [0, 0, 1, 0, 1, 1, 0, 1]); m = mat("gs%s%g" % (c, y), "000000"); t, N, L, M, noise, step, mixc, clock, P_, sp, b, g = nodes(m); u = N("ShaderNodeUVMap"); su = N("ShaderNodeSeparateXYZ"); L(u.outputs[0], su.inputs[0]); d = M("SQRT", M("ADD", M("POWER", M("SUBTRACT", M("ADD", su.outputs[0], M("MULTIPLY", M("SUBTRACT", noise(P_, .13, 3, w=clock(.05)), .5), .55)), .5), 2), M("POWER", M("SUBTRACT", su.outputs[1], .5), 2))); f = M("POWER", M("MAXIMUM", M("SUBTRACT", 1, M("MULTIPLY", d, 2)), 0), 1.8); no = noise(P_, .09, 4, w=clock(.10)); em = N("ShaderNodeEmission"); em.inputs[0].default_value = srgb(c); L(M("MULTIPLY", M("MULTIPLY", f, M("ADD", .35, M("MULTIPLY", step(no, .35, .68), .9))), k), em.inputs[1]); tr = N("ShaderNodeBsdfTransparent"); ad = N("ShaderNodeAddShader"); L(em.outputs[0], ad.inputs[0]); L(tr.outputs[0], ad.inputs[1]); L(ad.outputs[0], [q for q in t.nodes if q.bl_idname == "ShaderNodeOutputMaterial"][0].inputs[0]); m.surface_render_method = "BLENDED"; me.materials.append(m); o = bpy.data.objects.new("gs", me); C.objects.link(o); o.location = (x, y, z); o.visible_shadow = False; return o
glow_sheet(-.8, 68, 15, 26, 44, "3560ff", 2.6); glow_sheet(3.2, 67, 20, 11, 30, "ff4f8c", 1.1)
def smoke(x, y, z, w, d, h, k, c="dfe6ee", up=.35, sc=1.1):      # steam from a grating or a kitchen: thick where it comes out, gone at the top
    me = bpy.data.meshes.new("smoke"); me.from_pydata((QV * (w, d, h) + (0, 0, h / 2)).tolist(), [], QF); m = bpy.data.materials.new("smoke"); m.use_nodes = True; t, N, L, M, noise, step, mixc, clock, P_, sp, b, g = nodes(m); ou = [q for q in t.nodes if q.bl_idname == "ShaderNodeOutputMaterial"][0]; t.nodes.remove(b); tc = N("ShaderNodeTexCoord"); so = N("ShaderNodeSeparateXYZ"); L(tc.outputs["Object"], so.inputs[0]); q = M("DIVIDE", so.outputs[2], h); cm = N("ShaderNodeCombineXYZ"); L(M("ADD", so.outputs[0], M("MULTIPLY", q, -.5)), cm.inputs[0]); L(so.outputs[1], cm.inputs[1]); L(M("SUBTRACT", so.outputs[2], clock(up)), cm.inputs[2]); no = noise(cm.outputs[0], sc, 4, dist=.7, w=clock(.12)); wid = M("ADD", .35, M("MULTIPLY", q, .65)); rr = M("SQRT", M("ADD", M("POWER", M("DIVIDE", so.outputs[0], M("MULTIPLY", wid, w / 2)), 2), M("POWER", M("DIVIDE", so.outputs[1], M("MULTIPLY", wid, d / 2)), 2))); edge = M("SUBTRACT", 1, step(rr, .35, 1.0)); fade = M("MULTIPLY", M("SUBTRACT", 1, step(q, .25, 1.0)), step(q, -.02, .06)); vs = N("ShaderNodeVolumeScatter"); vs.inputs["Color"].default_value = srgb(c); vs.inputs["Anisotropy"].default_value = .3; L(M("MULTIPLY", M("MULTIPLY", step(no, .44, .66), M("MULTIPLY", edge, fade)), k), vs.inputs["Density"]); L(vs.outputs[0], ou.inputs["Volume"]); me.materials.append(m); o = bpy.data.objects.new("smoke", me); C.objects.link(o); o.location = (x, y, z); return o
smoke(-2.3, 8.9, 2.2, 1.7, 2.6, 3.4, 1.2); smoke(.35, 5.1, 0, 1.3, 1.3, 2.4, .7); smoke(-.9, 12.6, 0, 2.0, 2.0, 3.4, .9); smoke(2.5, 15.5, 0, 1.6, 1.8, 3.4, 1.2); smoke(-1.6, 21.5, 0, 3.0, 2.5, 4.5, .7)
# the stall's light: two lamps hang low over the counter, one strong one stands behind the steam, and that is all
sd, ny, nw = NOOD; XN = lambda d: sd * (WX + d)
for yy, e in ((ny - nw * .30, 75), (ny + .78, 110)): cyl((XN(.26), yy, 2.6), (XN(.26), yy, 1.90), .004, rub_, n=5); cyl((XN(.26), yy, 1.90), (XN(.26), yy, 1.74), .03, iron, .13, 24); cyl((XN(.26), yy, 1.762), (XN(.26), yy, 1.735), .04, glow_m("ffd090", 14), n=12); o = spot(XN(.26), yy, 1.72, e, "ffae5c", 84, s=.03, blend=.5); o.data.volume_factor = .45
o = aim(spot(XN(2.0), ny - .1, 2.05, 420, "ff9040", 78, s=.06, blend=.7), (XN(0), ny + .3, 1.35)); o.data.volume_factor = .6; o.data.specular_factor = .6
o = aim(spot(XN(1.25), ny + nw / 2 - 1.15, 2.30, 720, "ff9a4c", 86, s=.05, blend=.9), (XN(.35), ny + nw / 2, 1.45)); o.data.volume_factor = .5      # the end wall: whoever sits at the counter stands out against it
smoke(XN(1.0), ny - .1, 1.55, 1.2, 2.3, 1.05, 5.5, c="ffe8d0", up=.30, sc=1.6); smoke(XN(.22), 8.16, 1.14, .42, .42, .70, 11.0, c="ffe8d0", up=.22, sc=4.5); smoke(XN(.5), ny + nw / 2 - .45, 1.1, 1.0, .7, 1.3, 1.0, c="ffe8d0", up=.25, sc=1.8)
# ---- what hangs: bundles between real points, along the walls and across
for s in (-1, 1):
    pts = [(s * (WX - .13), y, 3.25 + .12 * math.sin(y * 1.7)) for y in np.arange(-6, 32, 2.6)]
    for q in range(5): cable([(p[0] - s * .03 * (q % 2), p[1], p[2] + q * .035) for p in pts], .011 + .006 * (q % 3), rub_, .10 + .05 * r.random(), 8)
    [bx(p[0], p[1], p[2] + .08, .06, .05, .26, galv) for p in pts]
for y, za, zb, dy, n in ((3.4, 4.6, 5.2, 1.4, 3), (6.2, 5.6, 4.5, -.8, 5), (9.0, 4.3, 5.0, 2.0, 3), (12.4, 6.0, 5.2, -1.5, 6), (16, 5.0, 5.8, 1.2, 4), (20, 6.2, 5.4, .8, 5), (25, 5.6, 6.4, -1, 5), (30, 6, 6, 1, 4)):
    for q in range(n): cable([(-WX + .05, y + q * .05, za + q * .04), (WX - .05, y + dy + q * .03, zb + q * .05)], r.choice((.009, .013, .018)), rub_, r.uniform(.35, .8))
    bx(-WX + .08, y + .1, za + .1, .16, .22, .3, galv); bx(WX - .08, y + dy + .1, zb + .1, .16, .22, .3, galv)
cable([(-WX + .2, 8.2, 5.4), (-.9, 8.0, 3.4)], .008, rub_, .1); cable([(1.5, 6.9, 5.1), (1.55, 6.95, 3.3), (1.75, 6.9, 3.15)], .009, rub_, .0, 8)      # two that came loose
for y, z, on in ((5.3, 4.0, 0), (13.4, 4.2, 1), (22.3, 4.3, 1)):      # the near one has been broken for years
    cyl((-.05, y, z + .55), (-.05, y, z), .006, rub_, n=5); cyl((-.05, y, z + .05), (-.05, y, z - .1), .05, iron, .19, 16); cyl((-.05, y, z - .085), (-.05, y, z - .12), .07, glow_m("fff0d4", 16) if on else dark, n=12)
    if on: l_ = spot(-.05, y, z - .14, 1500, "ffdcae", 64, s=.03, blend=.25); l_.data.volume_factor = .42; RLIT.append((-.05, y, z - .1, 9.0, math.tan(math.radians(32))))
# ---- the ground: what people drop and leave
for s in (-1, 1): bx(s * 2.86, 11, .004, .24, 46, .012, iron); [bx(s * 2.86, -11 + q * .09, .012, .2, .03, .012, dark) for q in range(480)]
put("water-manhole-cover", .35, 5.1, -.058, 30); put("water-manhole-cover", -.6, 12.6, -.058, 0)
for x, y, f, s in ((2.72, 4.1, 10, 1), (2.45, 4.55, 80, .85), (2.85, 4.75, 200, 1.1), (2.6, 11.2, 40, 1), (-2.8, 10.0, 0, 1.05), (-2.5, 10.35, 120, .9), (-2.75, 12.0, 77, 1), (2.7, 15.0, 9, 1), (-2.7, 3.0, 50, .9)): put("trash-bag", x, y, 0, f, s)
put("metal-garbage-can", -2.75, 9.75, 0, 70); put("metal-garbage-can", 2.75, 19.5, 0, -60); put("green-utility-box", 2.98, 5.75, 0, -90); get("utility_box_02", -2.98, 14.2, 0, 90); put("blue-plastic-drum", -2.85, 4.2, 0, 0); put("blue-plastic-drum", 2.8, 12.6, 0, 0, .95)
for x, y, z, f in ((2.72, 6.55, 0, -80), (2.74, 6.52, .264, -95), (2.35, 6.62, 0, -40), (-2.7, 5.2, 0, 85), (-2.72, 5.25, .264, 70), (2.7, 12.05, 0, 12)): put("red-plastic-crate", x, y, z, f)
for x, y, z, f in ((2.78, 3.5, 0, 15), (2.7, 3.45, .34, 40), (-2.8, 11.4, 0, 100), (2.75, 13.3, 0, 60), (-2.75, 13.4, 0, 20)): put("worn-cardboard-box", x, y, z, f)
PAPW = [dirty("papw%d" % i, c, "0a0907", .25, .6, 0, .1, coat=.4) for i, c in enumerate(("4a463c", "3c3526", "32201c", "262e32"))]
q = random.Random(77)
def drop(n, x, y, z=0, f=None, s=1, sq=1, rx=0): o = put(n, x, y, z, q.uniform(0, 360) if f is None else f, s, rx); o.scale = (s, s, s * sq); return o
for x0, y0, n in ((2.55, 4.3, 6), (2.50, 5.9, 3), (2.55, 11.5, 5), (2.6, 14.2, 5), (-2.5, 10.9, 6), (-2.5, 13.2, 4), (-2.6, 3.3, 5), (2.6, 18.2, 4), (-2.6, 17.0, 5)):
    for _ in range(n): drop("trash-bag", x0 + q.uniform(-.35, .3), y0 + q.uniform(-.7, .7), 0, None, q.uniform(.55, 1.05), q.uniform(.6, 1))
    for _ in range(2): drop("worn-cardboard-box", x0 + q.uniform(-.5, .25), y0 + q.uniform(-.9, .9), 0, None, q.uniform(.6, 1), q.uniform(.35, .9))
    drop(q.choice(("retro-crt-tv", "red-plastic-crate", "enamel-cooking-pot", "bleach-bottle")), x0 - .35, y0 + q.uniform(-.8, .8))
for _ in range(95):      # bags and wrappers, balled up and trodden flat
    a = q.random() < .7; x = q.choice((-1, 1)) * q.uniform(1.7, 2.85) if a else q.uniform(-1.7, 1.7); y = q.uniform(2.6, 24); x > .3 and 7.4 < y < 9.9 or drop("trash-bag", x, y, 0, None, q.uniform(.08, .26), q.uniform(.25, .6))
for _ in range(46): drop("rusted-tin-can", q.choice((-1, 1)) * q.uniform(1.4, 2.8), q.uniform(3, 20), .03, None, q.uniform(.7, 1), 1, 1.57)
CUP = [dirty("cup%d" % i, c, "0a0907", .5, .4, 0, .05) for i, c in enumerate(("6a6458", "5a2018", "1e3a40"))]
for _ in range(34): x = q.choice((-1, 1)) * q.uniform(1.3, 2.8); y = q.uniform(3, 20); a = q.uniform(0, 6.28); cyl((x, y, .036), (x + .10 * math.cos(a), y + .10 * math.sin(a), .042), .030, q.choice(CUP), .041, 12)
for _ in range(12): x = q.choice((-1, 1)) * q.uniform(1.9, 2.7); y = q.uniform(3.2, 18); cable([(x + q.uniform(-.4, .4), y + q.uniform(-.5, .5), .012) for _ in range(5)], .008, rub_, 0, 6)
for _ in range(120):      # leaflets, flattened boxes, cans, butts, caps: most of it where the wind and the brooms leave it, along the walls
    near_ = r.random() < .72; x = r.choice((-1, 1)) * r.uniform(2.1, 2.9) if near_ else r.uniform(-2, 2); y = r.uniform(1, 20); k = r.random(); a = r.uniform(0, 6.28)
    if k < .30 and not (x > .2 and 7.2 < y < 10.2): bx(x, y, .002, r.uniform(.08, .21), r.uniform(.1, .29), .001, r.choice(PAPW), a)
    elif k < .38 and near_: bx(x, y, .008, r.uniform(.2, .34), r.uniform(.2, .3), .004, PAPW[1], a)
    elif k < .48: cyl((x, y, .033), (x + .11 * math.cos(a), y + .11 * math.sin(a), .033), .033, r.choice((steel, KIT[0], KIT[2])), n=12)
    elif k < .80: bx(x, y, .006, .05, .008, .008, paper[4], a)
    else: cyl((x, y, 0), (x, y, .008), .014, r.choice((steel, KIT[1])), n=8)
put("rusted-tin-can", 2.55, 5.25, 0, 30); put("rusted-tin-can", -2.5, 10.9, .0, 200)
for s, y, w, m in ((1, 4.8, 3.4, awn[2]), (-1, 16.8, 4, awn[1]), (1, 16.4, 3.6, awn[0]), (-1, 25, 3.6, awn[2])): awning(s, y, w, m)
for s, y, z0, z1 in ((1, 6.93, 0, 9), (1, 10.28, 0, 9), (1, 2.5, 0, 8), (-1, 1.5, 0, 8), (-1, 4.93, 0, 9), (-1, 14.5, 0, 9), (1, 14.5, 0, 9), (-1, 19.1, 0, 9)): pipe(s, y, z0, z1)
meters(1, 10.55, 1.35, 3); meters(-1, 11.0, 1.4, 4); meters(1, 2.9, 1.5, 3)
get("korean_public_payphone_01", WX - .18, 6.78, .98, -90, 1); get("power_box_01", -WX + .10, 5.05, 1.35, 90, 1); RAT = get("street_rat", 2.45, 4.9, 0, 0, 1.5)[0]; get("modular_airduct_circular_01", WX - .24, 9.1, 3.30, 0, .9, part="modular_airduct_circular_triple"); get("modular_airduct_circular_01", WX - .24, 8.2, 3.28, 0, .9, part="modular_airduct_circular_fan")
for z in (3.5, 7.3): get("modular_fire_escape", WX - .70, 12.3, z, -90, .88, part="modular_fire_escape_platform_middle"); get("modular_fire_escape", WX - .70, 12.3, z + .62, -90, .88, part="modular_fire_escape_railing_middle")
get("modular_fire_escape", WX - .70, 12.1, 4.15, -90, .88, part="modular_fire_escape_stairs")
# ---- people: dark shapes with something to do, never near and never sharp
CASTD = os.environ.get("BOXCAST", os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../cast")) + "/"; SKIN = os.environ.get("BOXSKIN", "/nowhere") + "/"; UMB = []
def wear(name, dim=.34, grey=.55):      # the clothes, much darker and less colored than they were photographed
    m = bpy.data.materials.get("w_" + name)
    if m: return m
    hair = "opacity" in name; m = mat("w_" + name, "101216", rough=.5); t = m.node_tree; N, L = t.nodes.new, t.links.new; b = t.nodes["Principled BSDF"]; im = N("ShaderNodeTexImage"); im.image = bpy.data.images.load(SKIN + name + ("_color.png" if hair else "_color.jpg")); h = N("ShaderNodeHueSaturation"); h.inputs["Saturation"].default_value = 1 - grey; h.inputs["Value"].default_value = .22 if "head" in name else dim * .32; L(im.outputs[0], h.inputs["Color"]); L(h.outputs[0], b.inputs["Base Color"])
    if hair: L(im.outputs[1], b.inputs["Alpha"])
    else: nm = N("ShaderNodeTexImage"); f = SKIN + name + "_normal.jpg"; os.path.exists(f) and (setattr(nm, "image", bpy.data.images.load(f)), setattr(nm.image.colorspace_settings, "name", "Non-Color"), (lambda q: (L(nm.outputs[0], q.inputs["Color"]), L(q.outputs[0], b.inputs["Normal"])))(N("ShaderNodeNormalMap")))
    return m
def brolly():      # eight ribs, cloth that sags between them
    if UMB: return UMB[0]
    n, k = 32, 7; v, f = [], []
    for i in range(k):
        q = i / (k - 1)
        for j in range(n): a = j * 2 * math.pi / n; rib = abs(math.cos(4 * a)); R_ = .56 * q * (1 - .055 * (1 - rib) * q); v.append((R_ * math.cos(a), R_ * math.sin(a), .22 * (1 - q ** 1.9) - .018 * (1 - rib) * math.sin(math.pi * q)))
    f = [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(k - 1) for j in range(n)]; me = bpy.data.meshes.new("brolly"); me.from_pydata(v, [], f); me.materials.append(flat("umbr", "0c0d12", .38, 0, .5)); me.polygons.foreach_set("use_smooth", [True] * len(f)); UMB.append(me); return me
def lean_(v, a, b):      # the upper body bends forward by a and turns by b (degrees), more and more towards the head
    z0 = v[:, 2].max() - .80; q = abs(v[:, 2] - z0) < .07; x0, y0 = v[q, 0].mean(), v[q, 1].mean(); w = np.clip((v[:, 2] - z0 - .05) / .60, 0, 1); w = w * w * (3 - 2 * w); a, b = np.radians(a) * w, np.radians(b) * w
    x, y, z = v[:, 0] - x0, v[:, 1] - y0, v[:, 2] - z0; y, z = y * np.cos(a) + z * np.sin(a), z * np.cos(a) - y * np.sin(a); return np.stack([x0 + x * np.cos(b) - y * np.sin(b), y0 + x * np.sin(b) + y * np.cos(b), z0 + z], 1)
class Person:
    """somebody from the cast (cast.py): a recorded movement with a simulated coat, put somewhere and set for every picture"""
    def __init__(s_, who, x, y, face=0, h=None, ph=0, z=0, cloth="0c0e12", phone=False, dim=.34):
        d = np.load(CASTD + who + ".npz"); s_.v = d["v"]; s_.hand = d["hand"]; s_.v0, s_.loop, s_.fps = float(d["speed"]), bool(d["loop"]), float(d["fps"]); top = s_.v[0, :, 2].max(); k = s_.k = (h / top if h else 1); s_.a = dict(x=x, y=y, face=math.radians(face), v=s_.v0 * k, ph=ph, z=z, mode="walk" if s_.loop else who)
        me = bpy.data.meshes.new(who); me.from_pydata(s_.v[0].tolist(), [], [tuple(q) for q in np.split(d["i"], np.cumsum(d["n"])[:-1])]); [me.materials.append(wear(str(q), dim)) for q in d["mats"]]
        while len(me.materials) < 3: me.materials.append(flat("none", "0c0e12"))
        me.materials.append(flat("coat" + cloth, cloth, .42, 0, .25)); me.polygons.foreach_set("material_index", d["m"]); me.polygons.foreach_set("use_smooth", [True] * len(me.polygons)); me.uv_layers.new().data.foreach_set("uv", d["uv"].reshape(-1)); s_.o = bpy.data.objects.new(who, me); C.objects.link(s_.o); s_.o.rotation_euler = (0, 0, s_.a["face"]); s_.o.scale = (k,) * 3; s_.u = s_.p = s_.bend = None
        if bool(d["umb"]): s_.u = bpy.data.objects.new("brolly", brolly()); C.objects.link(s_.u); sm = bpy.data.meshes.new("stick"); n = 8; sm.from_pydata([(.008 * math.cos(a), .008 * math.sin(a), z) for z in (-1.0, .30) for a in np.arange(n) * 2 * math.pi / n], [], [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]); sm.materials.append(flat("umbr", "0c0d12", .38, 0, .5)); q = bpy.data.objects.new("stick", sm); C.objects.link(q); q.parent = s_.u
        if phone: pm = bpy.data.meshes.new("phone"); pm.from_pydata((QV * (.072, .008, .145)).tolist(), [], QF); pm.materials.append(glow_m("9fd4ff", 2.4)); s_.p = bpy.data.objects.new("phone", pm); C.objects.link(s_.p); s_.pl = point(x, y, 1.3, 1.6, "9fd4ff", .04)
        s_.at(0)
    def at(s_, t):
        A = s_.a; n = len(s_.v); f = t * s_.fps + A["ph"] * n
        if s_.loop: i = int(f) % n; j = (i + 1) % n
        else: g = f % (2 * n - 2); f = g if g < n else 2 * n - 2 - g; i = min(n - 1, int(f)); j = min(n - 1, i + 1)      # there and back again
        u = f - math.floor(f); V_ = s_.v[i] * (1 - u) + s_.v[j] * u; V_ = V_ if s_.bend is None else lean_(V_, *s_.bend(t)); s_.o.data.vertices.foreach_set("co", V_.astype(np.float32).reshape(-1)); s_.o.data.update(); c, s2 = math.cos(A["face"]), math.sin(A["face"]); d_ = A["v"] * t if s_.loop else 0; x, y = A["x"] - s2 * d_, A["y"] + c * d_; s_.o.location = (x, y, A["z"]); h_ = (s_.hand[i] * (1 - u) + s_.hand[j] * u) * s_.k; W_ = lambda p: (x + p[0] * c - p[1] * s2, y + p[0] * s2 + p[1] * c, A["z"] + p[2])
        if s_.u: q = W_(h_[1]); s_.u.location = (q[0] + .05 * c, q[1] + .05 * s2, s_.k * .98 + 1.02 + (q[2] - 1.1) * .6); s_.u.rotation_euler = (-.07 + .012 * math.sin(t * 2.1), .05 + .015 * math.sin(t * 1.6 + 1), A["face"])
        if s_.p: q = W_(h_[0]); s_.p.location = (q[0] - .03 * s2, q[1] + .03 * c, q[2] + .05); s_.p.rotation_euler = (-.7, 0, A["face"]); s_.pl.location = (q[0] - .02 * s2, q[1] + .02 * c, q[2] + .12)
        return s_
exec(open(__file__.replace("walk.py", "shop.py"), encoding="utf-8").read())
