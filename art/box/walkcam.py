# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
# rain, and the three ways the camera goes: in, out, and two looks into the street in between
rn = np.random.default_rng(2); N_ = 5200; pos = np.stack([rn.uniform(-3.25, 3.25, N_), rn.uniform(0, 1, N_) ** 1.3 * 26 - 2, rn.uniform(0, 8, N_)], 1); ln = rn.uniform(.08, .20, N_); ND = 150; drx = rn.choice([WX - .97, -WX + 1.07], ND); dry = np.where(drx > 0, rn.uniform(7.1, 10.1, ND), rn.uniform(5.1, 9.3, ND)); drp = rn.uniform(0, 1, ND)
me = bpy.data.meshes.new("rain"); NS = 420; spl = rn.uniform(0, 1, (NS, 4)); NN = N_ + ND + NS; me.from_pydata(np.zeros((NN * 4, 3)).tolist(), [], (np.arange(NN)[:, None] * 4 + np.arange(4)).tolist()); rm = mat("rain", "000000", emit=.34, ec="a8d0e0"); nt = rm.node_tree; tr = nt.nodes.new("ShaderNodeBsdfTransparent"); mx = nt.nodes.new("ShaderNodeMixShader"); mx.inputs[0].default_value = .34; ou = [q for q in nt.nodes if q.bl_idname == "ShaderNodeOutputMaterial"][0]; nt.links.new(tr.outputs[0], mx.inputs[1]); nt.links.new(nt.nodes["Principled BSDF"].outputs[0], mx.inputs[2]); nt.links.new(mx.outputs[0], ou.inputs[0]); rm.surface_render_method = "BLENDED"; at__ = nt.nodes.new("ShaderNodeAttribute"); at__.attribute_name = "lit"; nt.links.new(at__.outputs["Fac"], nt.nodes["Principled BSDF"].inputs["Emission Strength"]); nt.links.new(at__.outputs["Fac"], mx.inputs[0]); LT = me.attributes.new("lit", "FLOAT", "POINT"); me.materials.append(rm); RA = bpy.data.objects.new("rain", me); C.objects.link(RA); RA.visible_shadow = False
def rain(t, cam):
    z = (pos[:, 2] - t * 7.5) % 8; x = pos[:, 0]; y = (pos[:, 1] + 2 - cam[1]) % 26 - 3 + cam[1]; u = (drp + t * .9) % 1; z = np.concatenate([z, 2.78 - 4.9 * (u * .75) ** 2]); x, y = np.concatenate([x, drx]), np.concatenate([y, dry]); l = np.concatenate([ln * 1.5, .02 + .05 * u]); c_ = np.floor(spl[:, 2] + t * 7); w_ = (spl[:, 2] + t * 7) % 1; hx = (np.sin(c_ * 12.99 + spl[:, 0] * 78.2) * 43758.5) % 1; hy = (np.sin(c_ * 39.3 + spl[:, 1] * 11.1) * 24634.6) % 1; x = np.concatenate([x, hx * 6 - 3]); y = np.concatenate([y, cam[1] + .6 + hy ** 1.5 * 20]); z = np.concatenate([z, .005 + 0 * hx]); l = np.concatenate([l, .012 + .05 * np.sin(w_ * math.pi)]); b_ = np.full(len(x), .045)
    for lx, ly, lz, p_, tn in RLIT: dz = lz - z; rr = np.hypot(x - lx, y - ly); b_ = b_ + np.where((dz > 0) & (rr < tn * dz), p_ / (dz * dz + rr * rr + 1.5), 0)
    b_ = b_ + .55 * np.exp(-((x + 2.6) ** 2 + (y - 7.2) ** 2 * .35) / .8) * (z < 2.6) + .45 * np.exp(-((x - 2.4) ** 2 / 1.6 + (y - 8.6) ** 2 / .9)) * (z < 2.4); LT.data.foreach_set("value", np.repeat(np.minimum(b_, 1.3) * .62, 4).astype(np.float32)); di = np.stack([x - cam[0], y - cam[1]], 1); dist = np.linalg.norm(di, axis=1) + 1e-6; wd = np.where(dist < .7, 0, .00042 * np.minimum(dist, 9) + .0004); e = np.stack([-di[:, 1], di[:, 0]], 1) / dist[:, None] * wd[:, None]
    v = np.stack([np.stack([x - e[:, 0], y - e[:, 1], z], 1), np.stack([x + e[:, 0], y + e[:, 1], z], 1), np.stack([x + e[:, 0], y + e[:, 1], z + l], 1), np.stack([x - e[:, 0], y - e[:, 1], z + l], 1)], 1); me.vertices.foreach_set("co", v.reshape(-1).astype(np.float32)); me.update()
cd_ = bpy.data.cameras.new("c"); cd_.clip_start = .006; cd_.clip_end = 3000; co = bpy.data.objects.new("c", cd_); C.objects.link(co); S.camera = co; cd_.dof.use_dof = True
def smooth(a, b, t): u = max(0, min(1, (t - a) / (b - a))); return u * u * (3 - 2 * u)
def spline(W, t, k):
    n = len(W); i = max(0, min(n - 2, next((q for q in range(n - 1) if t < W[q + 1][0]), n - 2))); g = lambda q: W[max(0, min(n - 1, q))]; v = lambda q: Vector(g(q)[k]) if not isinstance(g(q)[k], (int, float)) else Vector((g(q)[k], 0, 0)); a, b, c, d_ = v(i - 1), v(i), v(i + 1), v(i + 2); ta, tb, tc, td = g(i - 1)[0], g(i)[0], g(i + 1)[0], g(i + 2)[0]; h = tc - tb; u = max(0, min(1, (t - tb) / h)); m0 = (c - a) / max(.01, tc - ta) * h; m1 = (d_ - b) / max(.01, td - tb) * h; return b * (2 * u ** 3 - 3 * u * u + 1) + m0 * (u ** 3 - 2 * u * u + u) + c * (3 * u * u - 2 * u ** 3) + m1 * (u ** 3 - u * u)
def look(p, q, up=Vector((0, 0, 1)), roll=0):
    zz = (p - q).normalized(); xx = up.cross(zz).normalized(); co.location = p; co.rotation_euler = (Matrix((xx, zz.cross(xx), zz)).transposed() @ Matrix.Rotation(roll, 3, "Z")).to_euler()
HOUT = [1]
def world_at(t, cam, lights=1.0):
    for q, k in TIME: q.outputs[0].default_value = t * k
    for q in PEOPLE: q.at(t)
    u_ = max(0, min(1, (t - 1.1) / 1.5)); RAT.location = (2.45 + .12 * math.sin(u_ * 9), 4.6 + 1.9 * u_, 0); RAT.rotation_euler = (0, 0, math.pi * .97 + .25 * math.cos(u_ * 9))
    gl = HV[0][1].outputs[0].default_value * (1 + .10 * math.sin(t * .9) + .06 * math.sin(t * 2.3)) if HV else 1
    for q, e in HERS: q.data.energy = e * (.4 + .6 * gl)
    for q in HPV: q.default_value = (.4 + .6 * gl) * HOUT[0]
    px_ = SX(8.2 + 2.4 * math.sin(t * .21 + .6)); [setattr(q, "location", (px_, 8.0, q.location.z)) for q in PICK]; PICKL.rotation_euler = (.10 * math.sin(t * .8), .16 * math.sin(t * .55), 0)
    rain(t, cam); fl = .55 if random.Random(int(t * 25)).random() < .03 else 1
    for i, (q, e) in enumerate(LIGHTS): q.data.energy = e * (lights if isinstance(lights, (int, float)) else lights[i]) * (fl if i == 1 else 1)
TE = [q.data.energy for q in TUBES]; S3 = P(319, 543); END = P(319, 560, 2.55); UPV = (M_.to_3x3() @ Vector((0, 1, 0))).normalized()
GO = [(0, (-.80, 2.0, 1.62)), (1.5, (-.74, 3.45, 1.62)), (3.0, (-.55, 4.95, 1.62)), (4.3, (-.16, 6.20, 1.62)), (5.5, (.50, 7.22, 1.62)), (6.5, (1.36, 7.93, 1.62)), (7.5, (2.45, 8.36, 1.62)), (8.5, (3.72, 8.54, 1.61)), (9.5, (5.00, 8.58, 1.58)), (10.4, (5.92, 8.58, 1.53)), (11.2, (6.38, FY + .01, 1.48)), (12.2, tuple(P(324, 760, 10.0))), (13.2, tuple(END))]
LOOK = [(0, tuple(S3)), (11.3, tuple(S3)), (12.2, tuple(P(319, 545))), (13.2, tuple(P(319, 541)))]
LENS = [(0, 26), (4.6, 26), (7.4, 29), (9.4, 38), (11.2, 40), (12.2, 41), (13.2, 46)]; STOP = [(0, .55), (4.4, .7), (6.4, .9), (8, .9), (10.5, 1.7), (11.4, 3.4), (12.3, 10), (13.2, 22)]
def glide(u, a=.25):      # starts and stops softly, and turns at one speed in between
    u = max(0, min(1, u)); v = 1 / (1 - a); return v * u * u / (2 * a) if u < a else (1 - v * (1 - u) ** 2 / (2 * a) if u > 1 - a else v * (u - a / 2))
def aim_(p, t):
    d = S3 - p; s = glide((t - 1.5) / 5.9); y1 = math.atan2(d.y, d.x); a = math.radians(86.3) * (1 - s) + y1 * s; r_ = math.hypot(d.x, d.y); n = 8.5 * (1 - s) + r_ * s; return p + Vector((math.cos(a) * n, math.sin(a) * n, (-.27 * (1 - s) + d.z * s)))
SB = [q for q in bpy.data.materials["screen"].node_tree.nodes if q.bl_idname == "ShaderNodeBsdfPrincipled"][0].inputs["Emission Strength"]; SB0 = SB.default_value
SGL = lamp(*P(319, 470, 4.5), 1, "4f9cff", .10); SGL.data.specular_factor = .25; PUD = aim(spot(WX + .15, 8.75, 1.35, 60, "4f9cff", 62, s=.25, blend=1.0), (.9, 8.3, 0)); PUD.data.volume_factor = .05
for m in bpy.data.materials:      # the boards beside it, darker than the FM-1
    if "circuit_board" in m.name.lower() and m.node_tree:
        for b in [q for q in m.node_tree.nodes if q.bl_idname == "ShaderNodeBsdfPrincipled"]:
            c = b.inputs["Base Color"]; h = m.node_tree.nodes.new("ShaderNodeHueSaturation"); h.inputs["Value"].default_value = .30; h.inputs["Saturation"].default_value = .75
            if c.is_linked: m.node_tree.links.new(c.links[0].from_socket, h.inputs["Color"])
            else: h.inputs["Color"].default_value = c.default_value
            m.node_tree.links.new(h.outputs[0], c)
ON_ = [k / FPS for k in range(1, len(ROWS)) if int(ROWS[k][2]) & ~int(ROWS[k - 1][2])]
def beat(t): return max([math.exp(-(t - o) * 3.2) for o in ON_ if 0 <= t - o < 1.5] or [0])      # 1 when a key goes down, then it falls
for q in PEOPLE:
    w = q.a["mode"]
    if w == "diner": q.bend = lambda t: (15 * smooth(.8, 2.1, t) - 9 * smooth(3.0, 4.2, t), 0)
    if w == "keeper": q.bend = lambda t: (5 * smooth(7.6, 8.6, t), 28 * smooth(8.3, 9.8, t))
def view(t):
    p = spline(GO, t, 1); q = aim_(p, t) if t < 7.4 else spline(LOOK, t, 1); v = (spline(GO, t + .05, 1) - spline(GO, t - .05, 1)).length / .1; g = min(1, v / 1.1) * (1 - smooth(8.8, 10.8, t)); ph = math.pi * sum((spline(GO, (i + 1) * t / 24, 1) - spline(GO, i * t / 24, 1)).length for i in range(24)) / .72; far_ = (q - p).length; rt = (q - p).cross(Vector((0, 0, 1))).normalized()
    p = p + Vector((0, 0, .006 * g * abs(math.sin(ph)))) + rt * .005 * g * math.sin(ph) + Vector((.002 * math.sin(t * .7), .002 * math.sin(t * .9 + 2), .002 * math.sin(t * 1.1 + 1))) * min(1, far_); q = q + Vector((0, 0, .0006 * far_ * g * math.sin(2 * ph + .6)))
    a_ = smooth(10.8, 12.4, t); look(p, q, Vector((0, 0, 1)).lerp(UPV, a_), math.radians(.05 * g * math.sin(ph))); cd_.lens = spline(LENS, t, 2 - 1).x; cd_.dof.aperture_fstop = spline(STOP, t, 1).x; f0 = 11.0 - 2.5 * smooth(1.2, 3.6, t); fo = smooth(5.2, 7.4, t); cd_.dof.focus_distance = f0 * (1 - fo) + far_ * fo; world_at(t, p); RA.hide_render = t > 9.4; near_ = 1 - smooth(10.2, 12.0, t); SB.default_value = SB0 * (1 + 1.5 * near_); SGL.data.energy = (1.6 + 2.4 * beat(t)) * near_
# the end: a step back, out of the door, and it goes on playing. The lamps go off one after another; its screen stays
BACK = [(0, (5.75, FY + .02, 1.50), 0, 38), (1.5, (5.36, FY + .025, 1.54), 0, 36), (3.0, (5.14, FY + .03, 1.56), 0, 36), (11.5, (5.02, FY + .03, 1.57), 0, 38)]
OFF = [5.0, 5.15, 5.9, 99, 99, 4.6, 4.8, 4.7, 5.35, 5.5]      # when each of LIGHTS goes off: tube, second tube, what falls on the street, the bench
def leave(t):
    p, l = spline(BACK, t, 1), spline(BACK, t, 3); w_ = smooth(.3, 2.8, t) * (S3 - p).length * 36 / l.x; q = S3 + Vector((0, .068 * w_, .045 * w_)); look(p, q); SB.default_value = SB0 * (1 + 1.2 * smooth(.5, 3, t)); SGL.data.energy = 1.0 + 1.5 * beat(t + END0 / FPS); cd_.lens = l.x; cd_.dof.focus_distance = max(.3, (S3 - p).length); cd_.dof.aperture_fstop = 1.0; KEEPER.o.hide_render = True; BACKL.data.energy *= 1 + 2.2 * smooth(4.6, 6.2, t); world_at(t + 20, p, [1 - smooth(o, o + .06, t) * .985 for o in OFF]); RA.hide_render = t < 1.2; tv = [1 - smooth(o, o + .08, t) for o in (5.7, 5.9, 5.4, 5.45, 5.8, 5.6)]
    o_ = 1 - .97 * smooth(6.0, 7.4, t); HOUT[0] = .35 + .65 * o_
    for q, e in ALLB:
        if q not in NEAR_: q.data.energy = e * o_
    for m, k in GLOW_: m.node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].default_value = k * o_
    PV.default_value = 1 - .96 * smooth(6.5, 7.6, t); OVER.data.energy *= 1 + .9 * smooth(5.8, 7.2, t); BENCH.data.energy *= PV.default_value
    for i, q in enumerate(TUBES): q.data.energy = TE[i] * tv[i % 6]
    for i, q in enumerate(TON): q.outputs[0].default_value = TB[i] * tv[i % 6]
    for i, (m, k) in enumerate(SHOPGL):
        o = {"glbf": OFF[2], "gld8": OFF[0] if k > 5 else OFF[1]}.get(m[:4], 5.3 + .07 * i)
        m = bpy.data.materials.get(m)
        if m: m.node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].default_value = k * (1 - smooth(o, o + .06, t) * .98)
# in between: over the FM-1's shoulder into the street; and its light in the water before the door
def street1(t, t0): u = t - t0; p = Vector((FX + .27, FY - .13 + .03 * u, FZ + .195)); q = Vector((WX, DY + .02, 1.21)); look(p, q); cd_.lens = 30; cd_.dof.focus_distance = (S3 - p).length + .02 + 3.6 * smooth(.5, 1.7, u); cd_.dof.aperture_fstop = 2.2; world_at(t, p); RA.hide_render = False
def street2(t, t0): u = t - t0; PUD.data.energy = 900 * (.25 + beat(t)); p = Vector((.35 + .05 * u, 7.75, .16)); q = Vector((WX + .8, 8.75, .55)); look(p, q); cd_.lens = 26; cd_.dof.focus_distance = 2.6; cd_.dof.aperture_fstop = 2.0; world_at(t, p); RA.hide_render = False
at_ = lambda z: int(round((.5 + 2 * 3.184 + z * 3.184) * 25)); END0 = at_(29.35); MID = [(at_(23.5), at_(24), street2)]
ALLV = [(q, q.data.volume_factor) for q, _ in ALLB]; WDENS = VS.inputs['Density'].default_value
def clear(a, over=None):
    for q, v in ALLV: q.data.volume_factor = v * a
    VS.inputs['Density'].default_value = WDENS * a
    if over is not None: OVER.data.volume_factor = over
def shot(k):
    clear(1 - smooth(9.0, 10.9, k / FPS) if k < 400 else 1, .05 if 1760 <= k < 1810 else None)
    HOUT[0] = 1; PV.default_value = 1; PUD.data.energy = 0; SGL.data.energy = 0; SB.default_value = SB0
    for q, e in ALLB: q.data.energy = e
    for m, v in GLOW_: m.node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].default_value = v
    for q, v in zip(TON, TB): q.outputs[0].default_value = v
    pose(k); t = k / FPS; nk = bin(int(ROWS[max(0, min(len(ROWS) - 1, k))][2])).count("1"); BACKL.data.energy = 4.0 * (1 + .12 * nk); BACKR.data.energy = .5 + .8 * min(nk, 4)
    for a, b, f in MID:
        if a <= k < b: return f(t, a / FPS)
    view(t) if k < 400 else leave((k - END0) / FPS)
if __name__ == "__main__":
    def go(k, f): shot(k); S.render.filepath = f; t = time.time(); bpy.ops.render.render(write_still=True); print("PIC", f.split("/")[-1], "%.1f s" % (time.time() - t), flush=True)
    if "frames" in OPT:
        D = OPT["dir"]; os.makedirs(D, exist_ok=True); [go(k, f"{D}/{k:04d}.jpg") for w in OPT["frames"].split(",") for k in range(*(int(q) for q in w.split(":"))) if not os.path.exists(f"{D}/{k:04d}.jpg")]
    os.makedirs(OUT + "cine", exist_ok=True)
    if "figs" in OPT:      # the one with the umbrella, close up and lit, eight moments of two steps, from the side and from the front
        l_ = lamp(0, 0, 4, 400, "ffffff", 2)
        for i in range(8):
            t = 3 + i * 1.333 / 8 * 1.0; w = PEOPLE[3] if PEOPLE[3].a["mode"] == "walk" else PEOPLE[4]; c_ = Vector((w.a["x"], w.a["y"] - w.a["v"] * t, 1.0))
            for n, o_ in (("s", Vector((-2.6, 0, .1))), ("f", Vector((.5, -3.0, .1)))): look(c_ + o_, c_); l_.location = c_ + o_ + Vector((0, -.5, 2)); cd_.lens = 30; cd_.dof.use_dof = False; world_at(t, c_ + o_); RA.hide_render = True; f = OUT + f"cine/fig-{n}{i}.jpg"; S.render.filepath = f; bpy.ops.render.render(write_still=True)
        sys.exit()
    if "hit" in OPT:      # what is that? hit=second:x:y (0 to 1, from the top left)
        for w in OPT["hit"].split(","):
            t, x, y = map(float, w.split(":")); shot(int(round(t * FPS))); bpy.context.view_layer.update(); dg = bpy.context.evaluated_depsgraph_get(); fr = [co.matrix_world @ q for q in cd_.view_frame(scene=S)]; tr, br, bl, tl = fr; q = tl.lerp(tr, x).lerp(bl.lerp(br, x), y); o = co.matrix_world.translation; ok, loc, nn, ix, ob, _ = S.ray_cast(dg, o, (q - o).normalized()); print("PIC HIT", w, ob.name if ok else None, [round(v, 2) for v in loc], ob.data.materials[ob.data.polygons[ix].material_index].name if ok and ob.type == "MESH" else "", flush=True)
    if "at" in OPT: [go(int(round(float(x) * FPS)), OUT + f"cine/pov-{x}.jpg") for x in OPT["at"].split(",")]
