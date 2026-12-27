# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
# COLD NEON's box pictures. blender -b --factory-startup -P scenes.py -- NAME WIDTH SAMPLES [key=value ..]
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); exec(open(os.path.dirname(os.path.abspath(__file__)) + "/kit.py").read())
import random
def shape(aspect): S.render.resolution_x = size; S.render.resolution_y = int(round(size / aspect))
def clear(): S.render.film_transparent = True; S.render.image_settings.color_mode = "RGBA"
def rr(x, y, w, h, r, z0, z1, m, bev=.02, par=None):              # a plate with round corners, seen from above
    cu = bpy.data.curves.new("rr", "CURVE"); cu.dimensions = "2D"; cu.fill_mode = "BOTH"; sp = cu.splines.new("POLY"); r = min(r, w / 2, h / 2); r = max(.001, r - bev); w -= 2 * bev; h -= 2 * bev; P = []; n = 14
    for cx, cy, a in ((w/2-r, h/2-r, 0), (-w/2+r, h/2-r, 90), (-w/2+r, -h/2+r, 180), (w/2-r, -h/2+r, 270)): P += [(cx + r * math.cos(math.radians(a + 90*i/n)), cy + r * math.sin(math.radians(a + 90*i/n))) for i in range(n+1)]
    sp.points.add(len(P) - 1); sp.use_cyclic_u = True
    for q, p in zip(sp.points, P): q.co = (*p, 0, 1)
    cu.extrude = max(.001, (z1 - z0) / 2 - bev); cu.bevel_depth = bev; cu.bevel_resolution = 4; o = bpy.data.objects.new("rr", cu); o.location = (x, y, (z0 + z1) / 2); C.objects.link(o); cu.materials.append(m); o.parent = par; return o
FONTS = {}
def words(t, h, loc, m, w=600, rot=(0,0,0), ext=0, bev=0, sp=1, par=None, al="CENTER"):
    cu = bpy.data.curves.new("t", "FONT"); cu.body = t; f = FONTS.setdefault(w, None) or bpy.data.fonts.load(OUT + f"it{w}.ttf"); FONTS[w] = f; cu.font = f; cu.size = h * 1.38; cu.align_x = al; cu.align_y = "CENTER"; cu.space_character = sp; cu.extrude = ext; cu.bevel_depth = bev; cu.bevel_resolution = 5; o = bpy.data.objects.new("t", cu); o.location = loc; o.rotation_euler = rot; C.objects.link(o); cu.materials.append(m); o.parent = par; return o
def screen_mat(file, k=1.35):
    m = mat("screen", "000000", rough=.05); t = m.node_tree; im = t.nodes.new("ShaderNodeTexImage"); im.image = bpy.data.images.load(file); im.interpolation = "Closest"; im.extension = "EXTEND"; b = t.nodes["Principled BSDF"]; t.links.new(im.outputs[0], b.inputs["Emission Color"]); b.inputs["Emission Strength"].default_value = k; b.inputs["Coat Weight"].default_value = .0; return m, im
def fm1(pic="scr.png", down=(), red_btn=(), turn={}, sc=1.35, slits=1.1):
    """the FM-1, 10 wide, lying on z = 0, its top away from us. Positions measured on a photo taken from straight above"""
    top = bpy.data.objects.new("fm1", None); C.objects.link(top); U = lambda px: (px - 420) / 81.2; V = lambda py: (653 - py) / 81.2; W = lambda d: d / 81.2; T = 1.05
    shell = mat("shell", "2c3036", metal=.7, rough=.34, coat=.4); dark = mat("dark", "0b0c0e", rough=.5, coat=.15); rub = mat("rubber", "1a1c20", rough=.42, coat=.2); black = mat("piano", "030304", rough=.06, coat=1); lab = mat("label", "c9ced6", emit=.32); lit = mat("lit", "ffffff", emit=.9); slit = mat("slit", "ffffff", emit=slits); hot = mat("hot", "ff2a18", emit=5.5, ec="ff2412"); capm = mat("capr", "c81a10", rough=.35, emit=1.1, ec="ff2412"); knob = mat("knob", "0c0d0f", metal=.3, rough=.3, coat=.6)
    o = []; add_ = o.append
    add_(rr(0, 0, 10, 5.94, .56, 0, T, shell, .10)); add_(rr(U(318.5), V(543), W(193), W(192), .27, T - .1, T + .07, black, .05))
    m, im = screen_mat(OUT + pic, sc); bpy.ops.mesh.primitive_plane_add(size=W(150), location=(U(319), V(543), T + .078)); p = bpy.context.object; p.data.materials.append(m); add_(p); top["screen"] = p.name
    add_(rr(U(609.5), V(602.5), W(327), W(115), .2, T - .1, T + .03, dark, .03)); add_(rr(U(122), V(638.5), W(130), W(41), .13, T - .1, T + .03, dark, .03)); add_(rr(U(420), V(776.5), W(758), W(177), .32, T - .1, T + .03, dark, .03))
    for i, n in enumerate("FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC".split()):
        x, y = U(482 + 51 * (i % 6)), V(577 if i < 6 else 628); on = n in red_btn; add_(rr(x, y, W(43), W(43), .09, T, T + .13, capm if on else rub, .035))
        if n == "PLAY": add_(words("PLAY", .085, (x, y + .085, T + .134), lit)); add_(words("STOP", .085, (x, y - .085, T + .134), lit)); add_(rr(x, y, .3, .012, .005, T + .13, T + .136, lit, .002))
        else: add_(words(n, .10, (x, y, T + .134), lit))
    for x, n in ((91, "OCT-"), (156, "OCT+")): add_(rr(U(x), V(639), W(50), W(30), .08, T, T + .13, capm if n in red_btn else rub, .035)); add_(words(n, .095, (U(x), V(639), T + .134), lit))
    for x, y, n in ((80, 488, "MASTER"), (166, 488, "SELECT"), (80, 573, "PRESETS"), (166, 573, "ALGORITHM"), (472, 488, "KNOB1"), (563, 488, "KNOB2"), (655, 488, "KNOB3"), (747, 488, "KNOB4")):
        X_, Y_ = U(x), V(y); add_(words(n, .105, (X_, V(y - 38), T + .004), lab, 300, sp=1.12)); add_(rr(X_, Y_, .56, .56, .28, T - .05, T + .03, dark, .01))
        cu = bpy.data.curves.new("kn", "CURVE"); cu.dimensions = "2D"; cu.fill_mode = "BOTH"; sp = cu.splines.new("POLY"); q = 192; sp.points.add(q - 1); sp.use_cyclic_u = True
        for i in range(q): a = 2 * math.pi * i / q; r = .218 + .012 * math.cos(a * 24); sp.points[i].co = (r * math.cos(a), r * math.sin(a), 0, 1)
        cu.extrude = .19; cu.bevel_depth = .03; cu.bevel_resolution = 4; cu.materials.append(knob); k = bpy.data.objects.new("kn_" + n, cu); C.objects.link(k); k.location = (X_, Y_, T + .26); add_(k)
        d = rr(0, .13, .035, .16, .015, .215, .226, lit if n not in turn else hot, .003); d.parent = k; k.rotation_euler = (0, 0, math.radians(turn.get(n, 140 if n[0] == "K" else 20)))
    k = 0
    for i in range(16): pass
    order = [(0,74,0),(1,97,1),(2,120,0),(3,143,1),(4,166,0),(5,190,1),(6,212,0),(7,258,0),(8,282,1),(9,304,0),(10,327,1),(11,350,0)]
    low = [0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26]; upx = {1:97,3:143,5:190,8:282,10:327,13:419,15:466,17:511,20:603,22:649,25:741}
    for q in range(27):
        lo = q in low; x = 74 + 46.07 * low.index(q) if lo else upx[q]; y = 816 if lo else 737; dn = q in down; z = -.05 if dn else 0
        b = rr(U(x), V(y), W(40), W(75), .25, T - .05, T + .15 + z, rub, .05); b.name = f"key{q}"; add_(b); long_ = lo or q == 25; s_ = rr(U(x), V(y if long_ else y - 7), W(5), W(42 if long_ else 22), .02, T + .145 + z, T + .156 + z, hot if dn else slit, .003); s_.name = f"slit{q}"; add_(s_)
    for c in o: c.parent = top
    return top
# ---- the city
def city(seed=5, mid=0, gap0=3.2, first=14, haze="123848", hz2="3a2850", glow_=1.0, near=9, far=95, lanes=(-1, 1)):
    r = random.Random(seed); ms = []
    def bm(n, base, dens, cols, k, cell=(.21, .33)):
        m = mat(n, base, rough=.55); t = m.node_tree; N = t.nodes.new; L = t.links.new; b = t.nodes["Principled BSDF"]
        def M(op, a, b_=None, c=None):
            q = N("ShaderNodeMath"); q.operation = op
            for i, v in enumerate((a, b_, c)):
                if v is None: continue
                if isinstance(v, (int, float)): q.inputs[i].default_value = v
                else: L(v, q.inputs[i])
            return q.outputs[0]
        g = N("ShaderNodeNewGeometry"); p, nn = N("ShaderNodeSeparateXYZ"), N("ShaderNodeSeparateXYZ"); L(g.outputs["Position"], p.inputs[0]); L(g.outputs["True Normal"], nn.inputs[0])
        h = M("ADD", M("MULTIPLY", p.outputs[0], M("ABSOLUTE", nn.outputs[1])), M("MULTIPLY", p.outputs[1], M("ABSOLUTE", nn.outputs[0]))); u, v = M("DIVIDE", h, cell[0]), M("DIVIDE", p.outputs[2], cell[1]); oi = N("ShaderNodeObjectInfo")
        cm = N("ShaderNodeCombineXYZ"); L(M("FLOOR", u), cm.inputs[0]); L(M("FLOOR", v), cm.inputs[1]); L(M("MULTIPLY", oi.outputs["Random"], 91.7), cm.inputs[2]); wn = N("ShaderNodeTexWhiteNoise"); wn.noise_dimensions = "3D"; L(cm.outputs[0], wn.inputs[0]); sc_ = N("ShaderNodeSeparateColor"); L(wn.outputs["Color"], sc_.inputs[0])
        fu, fv = M("FRACT", u), M("FRACT", v); pane = M("MULTIPLY", M("MULTIPLY", M("GREATER_THAN", fu, .22), M("LESS_THAN", fu, .78)), M("MULTIPLY", M("GREATER_THAN", fv, .28), M("LESS_THAN", fv, .72)))
        on = M("MULTIPLY", M("MULTIPLY", pane, M("GREATER_THAN", sc_.outputs[0], 1 - dens)), M("LESS_THAN", M("ABSOLUTE", nn.outputs[2]), .5)); cr = ramp(t, cols, "CONSTANT"); L(sc_.outputs[1], cr.inputs[0]); L(cr.outputs[0], b.inputs["Emission Color"]); L(M("MULTIPLY", on, M("ADD", M("MULTIPLY", sc_.outputs[2], k), k * .25)), b.inputs["Emission Strength"])
        # haze: the further away, the more of the air's own color; more of it low down
        cd = N("ShaderNodeCameraData"); f = M("MINIMUM", M("MAXIMUM", M("DIVIDE", M("SUBTRACT", cd.outputs["View Distance"], near), far - near), 0), .93); em = N("ShaderNodeEmission"); hr = ramp(t, [(0, hz2), (.35, haze), (1, "0a1a2c")]); L(M("DIVIDE", p.outputs[2], 34), hr.inputs[0]); L(hr.outputs[0], em.inputs[0]); em.inputs[1].default_value = .75 * glow_
        mx = N("ShaderNodeMixShader"); out = [q for q in t.nodes if q.bl_idname == "ShaderNodeOutputMaterial"][0]; L(M("POWER", f, .75), mx.inputs[0]); L(b.outputs[0], mx.inputs[1]); L(em.outputs[0], mx.inputs[2]); L(mx.outputs[0], out.inputs[0]); ms.append(m); return m
    warm = bm("b1", "0c1016", .20, [(0,"ffb765"),(.45,"ffd9a0"),(.7,"4fc4d8"),(.9,"ff5a48")], 2.0); cool = bm("b2", "0a1018", .26, [(0,"5fd0e4"),(.5,"9fe0ea"),(.75,"ffc27a"),(.93,"ff4a5c")], 1.7, (.26, .38)); drk = bm("b3", "080a0f", .09, [(0,"ffb765"),(.6,"5fd0e4")], 1.6, (.32, .45))
    def tower(x, y, w, d, h, m):
        bpy.ops.mesh.primitive_cube_add(size=1, location=(x, y, h/2)); o = bpy.context.object; o.scale = (w, d, h); add(o, m, False)
        for _ in range(r.randint(1, 3)):
            q = r.uniform(.25, .6); bpy.ops.mesh.primitive_cube_add(size=1, location=(x + r.uniform(-.2, .2) * w, y, h + .4)); a = bpy.context.object; a.scale = (w * q, d * q, r.uniform(.6, 3)); add(a, drk, False)
        if r.random() < .5: bpy.ops.mesh.primitive_cylinder_add(radius=.05, depth=r.uniform(3, 7), location=(x + .2 * w, y, h + 2.5)); add(bpy.context.object, drk, False)
        for _ in range(3): zz = r.uniform(.15, .95) * h; bpy.ops.mesh.primitive_cube_add(size=1, location=(x, y, zz)); a = bpy.context.object; a.scale = (w * 1.03, d * 1.03, .22); add(a, drk, False)
    for i in range(170):
        y = first + (i / 170) ** 1.4 * 95; side = r.choice(lanes); gap = gap0 + .05 * y; x = mid + side * (gap + r.uniform(0, 1) ** 1.3 * (12 + y * .75)); tower(x, y + r.uniform(-2, 2), r.uniform(2.2, 5.2), r.uniform(2.2, 5), r.uniform(7, 19) + (y * .16 if r.random() < .5 else 0), r.choice((warm, cool, cool, drk)))
    for x in range(-60, 61, 5): tower(x + r.uniform(-1, 1), 112 + r.uniform(-4, 4), 5, 5, r.uniform(16, 44), cool)
    return ms
 
def holo(loc, scale, turn=0, dot=.0042, k=5.0, cut=-99):                  # the hologram: the firmware's own points, each a small light
    import numpy as np
    a = np.load(HERE + "figure.npy"); r = np.random.default_rng(3); h_ = np.isin(a[:, 7], (3, 4)); a = np.concatenate([a[~h_], a[h_][r.random(h_.sum()) < .8]])
    th, yy = r.uniform(0, 6.283, 420), r.uniform(-.43, -.33, 420); a = np.concatenate([a, np.stack([.036 * np.sin(th), yy, -.004 + .038 * np.cos(th), np.sin(th), 0 * th, np.cos(th), r.uniform(.25, .6, 420), 0 * th + 2, 0 * th + 1], 1)])      # (her neck)
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1, radius=1); t = bpy.context.object; tv = np.array([v.co[:] for v in t.data.vertices]); tf = np.array([p.vertices[:] for p in t.data.polygons]); bpy.data.objects.remove(t)
    thin = a[~np.isin(a[:, 7], (3, 4))]; a = np.concatenate([a] + [np.column_stack([q[:, :3] + r.normal(0, .0045, (len(q), 3)), q[:, 3:6], q[:, 6] * .55, q[:, 7:]]) for q in (thin, thin, a)]); p = np.stack([a[:, 0], -a[:, 2], -a[:, 1]], 1); c, s = math.cos(turn), math.sin(turn); p = p @ np.array([[c, s, 0], [-s, c, 0], [0, 0, 1]]); nx = a[:, 3] * c + a[:, 5] * s
    keep = p[:, 2] > cut; a, p, nx = a[keep], p[keep], nx[keep]; b, g = a[:, 6], a[:, 7]; hair = np.isin(g, (3, 4)); rim = nx > .72
    kind = np.where(rim & (b > .3), 1, np.where(hair, np.where(b > .7, 3, 2), np.where(b > .72, 3, 0))).astype(int)
    v = (p[:, None, :] + tv[None] * (dot * (.55 + .8 * b))[:, None, None]).reshape(-1, 3); f = (tf[None] + (np.arange(len(p)) * len(tv))[:, None, None]).reshape(-1, 3); me = bpy.data.meshes.new("holo"); me.from_pydata(v.tolist(), [], f.tolist()); o = bpy.data.objects.new("holo", me); C.objects.link(o)
    for n, col, q in (("h0", "2f6cff", .8), ("h1", "ff5c9c", .9), ("h2", "7a6cff", .7), ("h3", "a8e4ff", 1.2)): me.materials.append(mat(n, "000000", emit=k * q, ec=col))
    me.polygons.foreach_set("material_index", np.repeat(kind, len(tf)).astype(np.int32)); o.scale = (scale,) * 3; o.location = loc; return o
def sign(x, y, z, w, n, col="ff3a26", k=6):                  # a tall sign out of blocks that aren't any real letters
    m = mat("sg" + col, "100404", emit=k, ec=col); r = random.Random(int(abs(x) * 10) + n)
    for i in range(n):
        c = z - i * w * 1.18
        for a, b_, p, q in r.sample([(0, .40, 1, .16), (0, -.40, 1, .16), (0, 0, 1, .16), (-.40, 0, .16, 1), (.40, 0, .16, 1), (0, 0, .16, 1), (.2, -.2, .5, .16)], 5): bpy.ops.mesh.primitive_cube_add(size=1, location=(x + a * w * .8, y, c + b_ * w * .8)); o = bpy.context.object; o.scale = (p * w * .8, .06, q * w * .8); add(o, m, False)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x, y + .12, z - (n - 1) * w * .59)); o = bpy.context.object; o.scale = (w * 1.05, .1, n * w * 1.18 + .1); add(o, mat("sgb", "0a0506", rough=.4), False)
def wet(z=0, rough=.06, col="050709"):
    bpy.ops.mesh.primitive_plane_add(size=400, location=(0, 0, z)); o = bpy.context.object; m = mat("wet", col, rough=rough, coat=.8); t = m.node_tree; b = t.nodes["Principled BSDF"]; no = t.nodes.new("ShaderNodeTexNoise"); no.inputs["Scale"].default_value = .55; no.inputs["Detail"].default_value = 6; tc = t.nodes.new("ShaderNodeNewGeometry"); t.links.new(tc.outputs["Position"], no.inputs["Vector"]); r = ramp(t, [(.38, "060606"), (.62, "9a9a9a")]); t.links.new(no.outputs[0], r.inputs[0]); t.links.new(r.outputs[0], b.inputs["Roughness"])
    n2 = t.nodes.new("ShaderNodeTexNoise"); n2.inputs["Scale"].default_value = 9; t.links.new(tc.outputs["Position"], n2.inputs["Vector"]); bp = t.nodes.new("ShaderNodeBump"); bp.inputs["Strength"].default_value = .06; t.links.new(n2.outputs[0], bp.inputs["Height"]); t.links.new(bp.outputs[0], b.inputs["Normal"]); return add(o, m, False)
AIR = [(0,"04060a"),(.30,"1a1830"),(.46,"6a2838"),(.50,"d86a58"),(.515,"2a4a5c"),(.62,"1c4c60"),(1,"03060c")]

def italic(o, k=.18):                                             # the letters lean: a slope, not a tilt
    for q in o.data.splines if o.type == "CURVE" else []: pass
    for v in o.data.vertices: v.co.x += v.co.y * k
def solid(t, h, loc, face, edge, side, ext=.3, bev=.05, w=900, slope=.18, sp=1.0, al="LEFT", trail=0):      # words as a solid: own metal on the face, the bevel and the sides
    o = words(t, h, (0,0,0), face, w, ext=ext, bev=bev, sp=sp, al=al); [q.select_set(False) for q in bpy.context.selected_objects]; bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.convert(target="MESH"); o = bpy.context.object; me = o.data; me.materials.clear(); [me.materials.append(m) for m in (face, edge, side)]
    for p in me.polygons: z = p.normal.z; p.material_index = 0 if z > .995 else 1 if z > .08 else 2
    if slope: italic(o, slope)
    o.rotation_euler = (X, 0, 0); o.location = loc; return o
