# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
# the shop: a junk electronics store. One person works at the bench at the back; the FM-1 lies on a stand on the shelf you walk towards
U0 = dirty("u0", "3a4044", "0a0c0d", .6, .7); UF = dirty("uf", "2c3034", "060708", .28, .4, 0, .2, coat=.35); UC = dirty("uc", "2c3032", "0a0a0a", .8, .8)
U0 = dirty("u0n", "15181b", "040505", .5, .7); UF = dirty("ufn", "0b0d0f", "030304", .14, .4, 0, .12, coat=.5); UC = dirty("ucn", "0c0e10", "040404", .8, .8); FD, HD, HY0, HY1, HH = 3.2, 15.0, 2.6, 14.6, 5.6      # a narrow front, and behind it a hall
bx(WX + HD / 2, DY, .03, HD, HY1 - HY0, .06, UF); bx(WX + FD / 2, DY, SH + .05, FD, SY1 - SY0, .1, UC); [bx(WX + FD / 2, DY + q * ((SY1 - SY0) / 2 - .04), SH / 2, FD, .08, SH, U0) for q in (-1, 1)]; bx(WX + .05, DY, SH + .12, .2, SY1 - SY0, .28, iron)
bx(WX + HD + .1, DY, HH / 2, .2, HY1 - HY0, HH, U0); [bx(WX + (FD + HD) / 2, y, HH / 2, HD - FD, .2, HH, U0) for y in (HY0, HY1)]; bx(WX + (FD + HD) / 2, DY, HH + .1, HD - FD, HY1 - HY0, .2, UC); bx(WX + FD, (HY0 + SY0) / 2, HH / 2, .1, SY0 - HY0, HH, U0); bx(WX + FD, (HY1 + SY1) / 2, HH / 2, .1, HY1 - SY1, HH, U0); bx(WX + FD, DY, (HH + SH) / 2 + .05, .1, SY1 - SY0, HH - SH, U0)
upper(1, DY, SY1 - SY0, 9.5, brick); SX = lambda d: WX + d
# things the shop sells, made here
def stereo(x, y, z, f=-90, on=0, w=.43, h=.13, d=.30, c=None, led="5ff0c0"):
    a = math.radians(f); R = lambda u, v, q: (x + u * math.cos(a) - v * math.sin(a), y + u * math.sin(a) + v * math.cos(a), z + q); m = c or r.choice((KIT[8], KIT[9], KIT[3], wood)); bx(*R(0, 0, h / 2), w, d, h, m, a); bx(*R(0, -d / 2 - .004, h / 2), w * .98, .008, h * .92, r.choice((steel, KIT[8], KIT[9])), a)
    for q in range(r.randint(3, 6)): u = -w * .05 + q * .055; s_ = r.uniform(.008, .016); u < w / 2 - .03 and cyl(R(u, -d / 2, h * .42), R(u, -d / 2 - .025, h * .42), s_, r.choice((steel, dark)), n=12)
    bx(*R(-w * .28, -d / 2 - .009, h * .58), w * .32, .004, h * .34, glow_m(led, on) if on else dark, a); on and bx(*R(w * .42, -d / 2 - .009, h * .75), .006, .004, .006, glow_m(RED, 12), a)
def speaker_(x, y, z, f=-90, h=.36):
    a = math.radians(f); R = lambda u, v, q: (x + u * math.cos(a) - v * math.sin(a), y + u * math.sin(a) + v * math.cos(a), z + q); bx(*R(0, 0, h / 2), h * .62, h * .55, h, r.choice((wood, KIT[8])), a)
    for q, ra in ((.34, .24), (.76, .10)): cyl(R(0, -h * .275, h * q), R(0, -h * .30, h * q), h * ra, rub_, h * ra * .92, 20); cyl(R(0, -h * .302, h * q), R(0, -h * .29, h * q), h * ra * .8, KIT[8], h * ra * .2, 20)
def synth_(x, y, z, L_=.8, f=-90, lean=0):      # a keyboard lying on a shelf, or standing on its edge
    a = math.radians(f)
    def R(u, v, q, w, d, h, m):
        p = rot(np.array([[u, v, q]], float), 0, lean)[0]; c, s = math.cos(a), math.sin(a); geo(m, rot(rot(QV * (w, d, h) + (u, v, q), 0, lean), a) + (x, y, z), QF)
    R(0, 0, .04, L_, .26, .08, KIT[8]); R(.05 * L_, -.055, .085, L_ * .84, .13, .012, flat("ivory", "b8b4a4", .3)); n = int(L_ * .84 / .023); [R(.05 * L_ - L_ * .42 + (i + .5) * .023, -.055, .0915, .002, .13, .002, dark) for i in range(n)]; [R(.05 * L_ - L_ * .42 + (i + 1) * .023, -.025, .097, .013, .075, .012, dark) for i in range(n - 1) if i % 7 not in (2, 6)]; [R(-L_ * .4 + i * .05, .07, .092, .018, .018, .02, steel) for i in range(int(L_ * .8 / .05))]
def coil(x, y, z, ra=.11, m=None, face=0):
    for q in range(3):
        o = bpy.data.objects.new("coil", COIL); C.objects.link(o); o.location = (x + r.uniform(-.01, .01), y + q * .012 * (1 if face == 0 else 0), z + r.uniform(-.012, .012)); o.scale = (ra * r.uniform(.9, 1.1),) * 3; o.rotation_euler = (math.pi / 2, r.uniform(-.1, .1), 0)
bpy.ops.mesh.primitive_torus_add(major_radius=1, minor_radius=.06, major_segments=28, minor_segments=6); COIL = bpy.context.object.data; COIL.materials.append(rub_); bpy.data.objects.remove(bpy.context.object)
def tag(x, y, z, t=None, w=.07, f=-90, m=None, h=None): a = math.radians(f); h = h or w * .62; bx(x, y, z, w, .002, h, m or paper[4], a, -.12); t and words(t, h * .42, (x + math.sin(a) * .0045, y - math.cos(a) * .0045, z), dark, 600, (math.pi / 2 - .12, 0, a))
def drawers(x, y, z, f, cols=6, rows=8, s=.075):
    a = math.radians(f); R = lambda u, v, q: (x + u * math.cos(a) - v * math.sin(a), y + u * math.sin(a) + v * math.cos(a), z + q); bx(*R(0, .08, rows * s * .31), cols * s + .03, .16, rows * s * .62 + .02, KIT[9], a); ds = [flat("dr%d" % i, c, .18, 0, .5) for i, c in enumerate(("5a6a6c", "6a6a5c", "7a5a3c"))]
    for i in range(cols):
        for j in range(rows): bx(*R((i - cols / 2 + .5) * s, -.006 - (.03 if r.random() < .06 else 0), (j + .5) * s * .62), s * .88, .02, s * .5, r.choice(ds), a); bx(*R((i - cols / 2 + .5) * s, -.02, (j + .5) * s * .62 - .006), s * .5, .004, s * .2, paper[r.choice((0, 4))], a)
TUBES, TON = [], []
def crt(n, x, y, z, f, on=None, s=1):      # a television; on: its color
    put(n, x, y, z, f, s); a = math.radians(f)
    if on: u, v, q, w, h = (0, -.168, .245, .30, .22) if n == "retro-crt-tv" else (-.075, -.222, .205, .33, .25); u, v, q, w, h = (k * s for k in (u, v, q, w, h)); o = bpy.data.objects.new("tube", bpy.data.meshes.new("tube")); o.data.from_pydata([(-w/2, 0, -h/2), (w/2, 0, -h/2), (w/2, 0, h/2), (-w/2, 0, h/2)], [], [(0, 1, 2, 3)]); o.data.uv_layers.new().data.foreach_set("uv", [0, 0, 1, 0, 1, 1, 0, 1]); o.data.materials.append(tube(on)); C.objects.link(o); o.location = (x + u * math.cos(a) - v * math.sin(a), y + u * math.sin(a) + v * math.cos(a), z + q); o.rotation_euler = (0, 0, a); TUBES.append(lamp(x + u * math.cos(a) - (v - .1) * math.sin(a), y + u * math.sin(a) + (v - .1) * math.cos(a), z + q, 5 * s, on, .25, (math.pi / 2, 0, a)))
def tube(c):      # a picture without a station: lines, snow, a bar that rolls
    m = bpy.data.materials.get("tube" + c)
    if m: return m
    m = mat("tube" + c, "000000", rough=.1, emit=1, ec=c); t, N, L, M, noise, step, mixc, clock, P_, sp, b, g = nodes(m); onv = N("ShaderNodeValue"); onv.outputs[0].default_value = 1.5; TON.append(onv); u = N("ShaderNodeUVMap"); su = N("ShaderNodeSeparateXYZ"); L(u.outputs[0], su.inputs[0]); cm = N("ShaderNodeCombineXYZ"); L(M("MULTIPLY", su.outputs[0], 90), cm.inputs[0]); L(M("FLOOR", M("MULTIPLY", su.outputs[1], 110)), cm.inputs[1]); L(M("FLOOR", clock(25)), cm.inputs[2]); wn = N("ShaderNodeTexWhiteNoise"); L(cm.outputs[0], wn.inputs[0]); roll = M("POWER", M("FRACT", M("SUBTRACT", su.outputs[1], clock(.23))), 6); ed = M("MULTIPLY", M("MULTIPLY", su.outputs[0], M("SUBTRACT", 1, su.outputs[0])), M("MULTIPLY", su.outputs[1], M("SUBTRACT", 1, su.outputs[1]))); ed = M("MINIMUM", M("MULTIPLY", ed, 40), 1)
    L(M("MULTIPLY", M("MULTIPLY", M("ADD", M("ADD", M("MULTIPLY", wn.outputs[0], .7), .35), M("MULTIPLY", roll, .9)), ed), onv.outputs[0]), b.inputs["Emission Strength"]); return m
def screen_(x, y, z, f, w=.52, h=.31, on=None, lean=-.10):      # a flat screen; most of them are dead
    a = math.radians(f); v = rot(rot(QV * (w, .022, h) + (0, 0, h / 2), 0, lean), a) + (x, y, z); geo(flat("slab", "0a0b0d", .25, 0, .5), v, QF); q = rot(rot(np.array([(-w * .48, -.0125, h * .05), (w * .48, -.0125, h * .05), (w * .48, -.0125, h * .96), (-w * .48, -.0125, h * .96)]), 0, lean), a) + (x, y, z)
    if on: o = bpy.data.objects.new("tube", bpy.data.meshes.new("tube")); o.data.from_pydata(q.tolist(), [], [(0, 1, 2, 3)]); o.data.uv_layers.new().data.foreach_set("uv", [0, 0, 1, 0, 1, 1, 0, 1]); o.data.materials.append(show(on) if isinstance(on, int) else tube(on)); C.objects.link(o); on = "9fdcf0" if isinstance(on, int) else on; TUBES.append(lamp(x + .16 * math.sin(a), y - .16 * math.cos(a), z + h / 2, 5, on, .3, (math.pi / 2, 0, a)))
    else: geo(flat("dead", "10151c", .07, 0, 1), q, [(0, 1, 2, 3)])
def show(n):
    m = bpy.data.materials.get("show%d" % n)
    if m: return m
    c = ("8fdcf0", "9fe8ff", "ffb070", "86a8ff", "ff7a9c", "b8f0d8", "8fdcf0")[n]; m = mat("show%d" % n, "000000", rough=.1, emit=1, ec=c); t, N, L, M, noise, step, mixc, clock, P_, sp, b, g = nodes(m); ov = N("ShaderNodeValue"); ov.outputs[0].default_value = .8; TON.append(ov); u = N("ShaderNodeUVMap"); su = N("ShaderNodeSeparateXYZ"); L(u.outputs[0], su.inputs[0]); x, y = su.outputs[0], su.outputs[1]
    if n == 6: f = M("GREATER_THAN", M("FRACT", M("ADD", M("MULTIPLY", y, 7), clock(.35))), .55)                                            # lines of a list going up
    elif n == 1: f = step(M("ABSOLUTE", M("SUBTRACT", y, M("ADD", .5, M("MULTIPLY", M("SINE", M("ADD", M("MULTIPLY", x, 17), clock(3.1))), .22)))), .09, .03)      # a wave
    elif n == 2: f = M("MULTIPLY", M("GREATER_THAN", M("SINE", M("MULTIPLY", x, 44)), 0), M("LESS_THAN", y, M("ADD", .5, M("MULTIPLY", M("SINE", M("ADD", M("FLOOR", M("MULTIPLY", x, 7)), clock(1.3))), .35))))      # bars
    elif n == 3: f = M("MULTIPLY", y, .9)
    elif n == 4: f = step(M("ABSOLUTE", M("SUBTRACT", M("SQRT", M("ADD", M("POWER", M("SUBTRACT", x, .5), 2), M("POWER", M("MULTIPLY", M("SUBTRACT", y, .5), .7), 2))), M("MULTIPLY", M("FRACT", clock(.28)), .5))), .05, .015)      # a ring that grows
    else: f = M("MULTIPLY", step(noise(P_, 130, 1, w=clock(40)), .42, .66), .75)      # no station: snow
    e = lambda v: M("SUBTRACT", 1, M("POWER", M("ABSOLUTE", M("SUBTRACT", M("MULTIPLY", v, 2), 1)), 6))      # darker toward the edges, like glass
    f = M("MULTIPLY", f, M("MAXIMUM", M("MULTIPLY", e(x), e(y)), 0))
    L(M("MULTIPLY", M("ADD", M("MULTIPLY", f, 1.35), .07), ov.outputs[0]), b.inputs["Emission Strength"]); return m
LED = [glow_m(c, k) for c, k in (("5ff0c0", 6.1), ("ff3a26", 6.1), ("ffb050", 6.1), ("58b0ff", 6.1))]; SLAB = [flat("sl%d" % i, c, .38, .5) for i, c in enumerate(("1c2024", "2c3236", "3c4244", "14171a"))]
def server(x, y, z, f, n=1, w=.44, d=.46):      # drawers out of a server room
    a = math.radians(f); R = lambda u, v, q: (x + u * math.cos(a) - v * math.sin(a), y + u * math.sin(a) + v * math.cos(a), z + q)
    for i in range(n):
        q = i * .094 + .045; da = a + r.uniform(-.05, .05); bx(*R(0, 0, q), w, d, .086, r.choice(SLAB), da); [bx(*R(-w * .40 + k * w * .115, -d / 2 - .004, q), w * .10, .008, .066, r.choice((SLAB[1], SLAB[2], dark)), a) for k in range(7)]; r.random() < .55 and [bx(*R(w * .36 + k * .016, -d / 2 - .006, q + .02), .007, .006, .007, r.choice(LED), a) for k in range(r.randint(1, 3))]
def boards(x, y, z, f, n=5, s=.62, gap=.045):      # circuit boards on edge, like records
    a = math.radians(f); [get("circuit_board", x + (i - n / 2) * gap * math.cos(a), y + (i - n / 2) * gap * math.sin(a), z + .2 * s, f + 90, s * r.uniform(.8, 1.05), math.pi / 2 + r.uniform(-.14, .14)) for i in range(n)]
for n_, k_ in (("industrial_pastic_container", (.55, .30)), ("plastic_crate_03", (.55, .45))):      # years of hands and dust on the plastic
    for me in set_(n_, n_ if n_[0] == "i" else None):
        for m in me.materials:
            t = m.node_tree; b = [q for q in t.nodes if q.bl_idname == "ShaderNodeBsdfPrincipled"][0]; l = b.inputs["Base Color"].links
            if l and not m.get("dull"): q = t.nodes.new("ShaderNodeHueSaturation"); q.inputs["Saturation"].default_value, q.inputs["Value"].default_value = k_; f = l[0].from_socket; t.links.new(f, q.inputs["Color"]); t.links.new(q.outputs[0], b.inputs["Base Color"]); m["dull"] = 1
BINM = [dirty("bin%d" % i, c, "0c0c0a", .5, .3, .1) for i, c in enumerate(("22262a", "3a4044", "2a3238", "4a4030"))]
def bin_(x, y, z, f, w=.36, d=.46, h=.20, what="b"):      # an open box full of something
    a = math.radians(f); R = lambda u, v, q: (x + u * math.cos(a) - v * math.sin(a), y + u * math.sin(a) + v * math.cos(a), z + q); m = r.choice(BINM); bx(*R(0, 0, .01), w, d, .02, m, a); [bx(*R(0, q * d / 2, h / 2), w, .012, h, m, a) for q in (-1, 1)]; [bx(*R(q * w / 2, 0, h / 2), .012, d, h, m, a) for q in (-1, 1)]; u0 = r.uniform(-.2, .2) * w; r.random() < .8 and (bx(*R(u0, -d / 2 - .008, h * .52), min(.13, w * .4), .003, .052, r.choice((paper[4], paper[0], paper[1])), a), words(r.choice(("RAM", "PSU", "CAPS", "DEAD?", "AS IS", "FANS", "MISC", "GPU", "CABLES", "OK", "TESTED", "1 EA", "LCD", "KEYS")), .026, R(u0, -d / 2 - .0105, h * .52), dark, 600, (math.pi / 2, 0, a)))
    if what == "b": boards(x, y, z + .02, f + r.choice((0, 90)), int(w / .06), .58, .055)
    elif what == "c": [coil(*R(r.uniform(-.25, .25) * w, r.uniform(-.25, .25) * d, h * .75 + .02 * k), .085 + .01 * k) for k in range(3)]
    else: [chip(*R(r.uniform(-.24, .24) * w, r.uniform(-.24, .24) * d, h * .80 + r.uniform(0, .07)), r.uniform(0, 360), r.uniform(.7, 1.0), r.uniform(-.35, .35)) for _ in range(26)]
PARTS = {}
def chip(x, y, z, f=0, s=1, rx=0, n=None):      # a small board or a chip
    n = n or r.choice(("Cube.002", "Cube.006", "Cube.008", "Cube.010", "Cube.011", "Cube.013", "Cube.016", "Cube.017", "pci-e card", "Cube.021", "microchip 1"))
    if n not in PARTS: old = set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=PROPS + f"parts/un/FBX/{n}.fbx"); bpy.context.view_layer.update(); q = [o for o in bpy.data.objects if o not in old]; me = [o for o in q if o.type == "MESH"][0]; m = me.data.copy(); m.transform(me.matrix_world); m.materials.clear(); m.materials.append(flat("pcb%d" % (len(PARTS) % 4), ("1c4a34", "183a52", "2a2c30", "4a3a1c")[len(PARTS) % 4], .35, .2, .3)); PARTS[n] = m; [bpy.data.objects.remove(o) for o in q]
    o = bpy.data.objects.new("chip", PARTS[n]); C.objects.link(o); o.location = (x, y, z); o.rotation_euler = (rx, 0, math.radians(f)); o.scale = (.045 * s,) * 3; return o
def rack(x, y, f, rows):      # a metal rack; rows from the floor up, each a list of what stands there
    get("worn_metal_rack", x, y, .06, f); a = math.radians(f); R = lambda u, v=0: (x + u * math.cos(a) - v * math.sin(a), y + u * math.sin(a) + v * math.cos(a))
    for z, row in zip((.065, .50, .99, 1.48, 1.97), rows):
        n = len(row)
        for i, k in enumerate(row):
            p = R((i - (n - 1) / 2) * .80 / n + r.uniform(-.015, .015), -.04 + r.uniform(-.03, .03)); ff = f + r.uniform(-7, 7)
            if k == "S": server(*p, z, ff, r.randint(2, 4))
            elif k == "B": boards(*p, z, ff, 6, .78, .05)
            elif k in "bcx": bin_(*p, z, ff, .78 / n, .46, .20, k)
            elif k == "P": get("industrial_pastic_container", *p, z, ff + 90, .74, part="industrial_pastic_container"); boards(*p, z + .09, ff, 5, .6)
            elif k == "R": get("plastic_crate_03", *p, z, ff, .86); [chip(p[0] + r.uniform(-.15, .15), p[1] + r.uniform(-.08, .08), z + .2 + .02 * q, r.uniform(0, 360), 1.2, r.uniform(-.5, .5)) for q in range(9)]
            elif k == "T": get("television_02", *p, z, ff, 1)
            elif k == "D": [screen_(p[0] + .035 * q * math.sin(a), p[1] - .035 * q * math.cos(a), z, ff, .40, .30, None, -.16) for q in range(4)]
            elif k == "O": screen_(*p, z, ff, .42, .27, r.choice(("8fd0ff", "9fe8d8", "b0b8ff")))
            elif k == "X": get("boombox", *p, z, ff, .62)
            elif k == "C": [coil(p[0], p[1] + .02 * q, z + .11, .10) for q in range(2)]
# -- front: what the window shows, and the way in
for y0, y1 in ((SY0 + .06, DY - .52), (DY + .52, SY1 - .06)):
    yc, w = (y0 + y1) / 2, y1 - y0; bx(WX + .05, yc, .28, .12, w, .56, conc2); bx(WX + .05, yc, .58, .16, w, .05, steel); [bx(WX + .05, q, 1.55, .06, .05, 1.95, steel) for q in (y0, y1)]; bx(WX + .05, yc, 2.28, .06, w, .05, steel); bx(SX(.33), yc, .59, .6, w, .03, dark)
    for q in range(4): bx(WX - .005, y0 + .04 + q * (w - .08) / 3, 1.43, .012, .010, 1.66, iron)      # bars
    [bx(WX - .005, yc, 1.0 + q * .55, .012, w, .010, iron) for q in range(3)]
[bx(WX + .05, DY + q * .5, 1.3, .1, .06, 2.6, steel) for q in (-1, 1)]; bx(WX - .15, DY, .02, .55, .9, .02, flat("mat", "101214", .95)); rolled(1, DY, 3.1, 2.50, shut); awning(1, DY, 3.1, flat("tarp", "20303c", .5, 0, .4), 2.95, .95)
screen_(SX(.40), 7.34, .61, -84, .50, .30, "7fc0ff"); screen_(SX(.34), 7.80, .61, -96, .44, .27, "a8e8e0"); screen_(SX(.42), 7.36, .93, -88, .46, .27, "8f9cff", -.05); [screen_(SX(.24 + q * .035), 7.86 + .01 * q, .61, -90, .34, .21, None, -.2) for q in range(2)]; put("military-radio-transceiver", SX(.36), 7.82, .90, -75, .55); bin_(SX(.22), 7.58, .61, -90, .22, .2, .09, "x")
get("portable_cassette_player", SX(.16), 9.40, .61, -80, 1.3, part="portable_cassette_player"); [screen_(SX(.40), 9.26 + i * .295, .62 + j * .222, -90, .272, .196, None if (i, j) in ((2, 1), (0, 4), (1, 6)) else (1, 6, 3, 5, 1, 4, 6, 2, 5, 3, 6, 1, 5, 2, 1, 3, 6, 5, 4, 1, 3)[i * 7 + j], 0) for i in range(3) for j in range(7)]; [bx(SX(.44), 9.11 + i * .295, 1.40, .03, .018, 1.6, iron) for i in range(4)]
TG = glow_m("7fe8ff", 1.61)
for y, z, t in ((7.62, .66, "60"), (9.78, .66, "30 EACH")): bx(SX(.065), y, z, .012, .05 + .034 * len(t), .085, dark); words(t, .05, (SX(.055), y, z), TG, 600, (math.pi / 2, 0, -math.pi / 2))
for y, z, w, h, t in ((7.24, 2.0, .34, .22, "WE BUY"),): bx(WX + .030, y, z, .004, w, h, paper[4], rx=r.uniform(-.06, .06)); txt(t, h * .26, WX + .025, y, z, dark, 1, 600)
SIGN = bx(WX - .02, DY, 2.78, .10, 2.7, .34, iron); words("USED ELECTRONICS & PARTS", .145, (WX - .075, DY, 2.79), glow_m("bfeaff", 3.21), 600, (math.pi / 2, 0, -math.pi / 2), sp=1.04)
a_ = math.radians(-42); [bx(2.42, 6.72, .44, .50, .05, .80, SLAB[3], a_, .12)]; bx(2.42, 6.74, .05, .34, .30, .05, iron, a_); [words(q, .085, (2.42 + math.sin(a_) * (.032 - .12 * (z_ - .44)), 6.72 - math.cos(a_) * (.032 - .12 * (z_ - .44)), z_), glow_m("ff8a3a", 2.61), 600, (math.radians(90) - .12 * 1, 0, a_)) for q, z_ in (("営業中", .62), ("4 AM", .44))]
put("wall-cctv-camera", WX - .25, 10.0, 2.35, -60, .8)
WL = [(lamp(SX(.02), 9.56, 1.35, 52, "9fe8ff", .8, (0, math.pi / 2, 0), spec=.5), 52), (lamp(SX(.02), 7.55, 1.0, 26, "a8b8ff", .7, (0, math.pi / 2, 0), spec=.5), 26)]; [setattr(q.data, "volume_factor", .035) for q, _ in WL]; TON[0].outputs[0].default_value = 1.5
bx(2.50, 10.42, 2.46, 1.34, .10, .30, iron); words("LUCKY", .165, (2.50, 10.365, 2.492), glow_m("dff4ff", 3.0), 900, (math.pi / 2, 0, 0), sp=1.15); words("電子部品", .075, (2.50, 10.365, 2.372), glow_m("ff8a5a", 3.0), 600, (math.pi / 2, 0, 0), sp=1.5); [bx(2.50, 10.366, 2.46 + q * .135, 1.28, .008, .012, glow_m("ff5a3a", 3.0)) for q in (-1, 1)]; [cyl((2.5 + q * .5, 10.42, 2.6), (2.5 + q * .5, 10.42, 2.95), .012, iron, n=6) for q in (-1, 1)]; lamp(2.45, 10.1, 2.3, 24, "dff4ff", .5, (math.radians(50), 0, 0))
# -- the front: one rack on each side, then lit cases; what is in them stands against the light
yr, yl = SY0 + .37, SY1 - .37
rack(SX(1.28), yr, 180, ("PR", "SO", "bx", "SD", "RC")); rack(SX(1.28), yl, 0, ("SP", "Db", "xbx", "SO", "PR"))
def case_(x, y, f, c, k, rows):      # a glass case: a pale sheet behind, things in front of it
    a = math.radians(f); R = lambda u, v=0, q=0: (x + u * math.cos(a) - v * math.sin(a), y + u * math.sin(a) + v * math.cos(a), q); bx(*R(0, .20, 1.18), .92, .02, 1.80, glow_m(c, k), a); [bx(*R(q * .47, 0, 1.18), .03, .46, 1.90, iron, a) for q in (-1, 1)]; [bx(*R(0, 0, z), .97, .46, .04, iron, a) for z in (.25, 2.13)]; bx(*R(0, 0, .14), .97, .46, .20, SLAB[3], a); bx(*R(0, -.235, .275), .92, .006, .008, glow_m(c, 6.1), a)
    for z, row in zip((.27, .82, 1.37), rows):
        z > .3 and bx(*R(0, 0, z - .01), .92, .40, .012, flat("glass", "10161a", .05, 0, 1), a); n = len(row)
        for i, w in enumerate(row):
            p = R((i - (n - 1) / 2) * .86 / n, -.02)[:2]
            if w == "S": server(*p, z, f, 2, .36, .30)
            elif w == "B": boards(*p, z, f + 90, 3, .8, .10)
            elif w == "T": get("television_02", *p, z, f, .9)
            elif w == "X": get("boombox", *p, z, f, .62)
            elif w == "M": get("industrial_microscope", *p, z, f + 40, .95)
            elif w == "C": get("portable_cassette_player", *p, z, f, 1.5, part="portable_cassette_player")
            elif w == "R": put("military-radio-transceiver", *p, z, f, .6)
            elif w == "L": put("retro-laptop", *p, z, f, .6)
            elif w == "V": put("wall-cctv-camera", *p, z + .25, f + 30, .9)
    o = lamp(*R(0, -.1, 1.25), 9, c, .7, (math.pi / 2, 0, a)); return o
case_(SX(2.34), yr - .05, 180, "6fe0e8", .55, ("XC", "MB", "TR")); case_(SX(2.34), yl + .05, 0, "ffae5a", .50, ("SR", "CMC", "LV"))
bx(SX(1.72), 9.14, .66, 1.10, .46, .03, galv); [bx(SX(1.72) + p * .50, 9.14 + q * .19, .33, .035, .035, .66, iron) for p in (-1, 1) for q in (-1, 1)]; bin_(SX(1.40), 9.14, .675, 90, .36, .42, .17, "b"); bin_(SX(1.80), 9.14, .675, 90, .34, .36, .15, "x"); server(SX(1.72), 9.14, .08, -90, 4); words("1", .07, (SX(1.17), 9.14, .90), TG, 600, (math.pi / 2, 0, -math.pi / 2))
# -- the hall: towers of parts on both sides of one long aisle; at its end a lit sheet of plastic, and somebody working in front of it
for y_, face, n0 in ((6.15, 1, 0), (11.15, -1, 1), (4.2, 1, 2), (13.0, -1, 3)):
    for i in range(7):
        x0 = SX(5.0 + i * 1.5); top = (4.6, 4.9, 4.3)[(i + n0) % 3]; yf = y_ + face * .56; [bx(x0 + p * .66, y_ + q * .5, top / 2, .05, .05, top, iron) for p in (-1, 1) for q in (-1, 1)]; z = .12
        while z < top - .3:
            bx(x0, y_, z, 1.36, 1.02, .03, iron); u = -.62
            while u < .5:
                w = r.choice((.2, .3, .42)); h = r.uniform(.12, .30); r.random() < .88 and bx(x0 + u + w / 2, y_ + face * r.uniform(.02, .10), z + .02 + h / 2, w * .94, .86, h, r.choice(SLAB + BINM)); r.random() < .09 and bx(x0 + u + w / 2, yf, z + .07, r.choice((.012, .012, .05)), .006, .010, r.choice(LED)); u += w
            z += .40
        (i, n0) in ((1, 0), (4, 1)) and bx(x0 - .70, yf + face * .02, 1.5, .010, .010, 1.9, glow_m(("58c8ff", "ff9a48")[n0], (.45, 1.5)[n0]))      # a strip that says which row it is
for q in (-1, 1): bx(SX(9.5), 8.62 + q * 1.52, .066, 11, .03, .010, glow_m("58c8ff", .22))      # lines in the floor for the carriers
for d, y, t, c in ((5.6, 7.02, "メモリ", "7fe0ff"), (7.6, 10.2, "SCREENS", "ffa050"), (10.2, 7.05, "義手", "ff5a86")): bx(SX(d), y, 3.05, .05, .44, 1.30, iron); [words(ch, .30 if ord(t[0]) > 999 else .17, (SX(d) - .03, y, 3.56 - k * 1.16 / len(t)), glow_m(c, 2.61), 600, (math.pi / 2, 0, -math.pi / 2)) for k, ch in enumerate(t)]; cyl((SX(d), y, 3.7), (SX(d), y, HH), .012, rub_, n=6); lamp(SX(d) - .3, y, 3.0, 14, c, .4, (math.pi / 2, 0, -math.pi / 2))
LIGHTS_ = []; PLASTIC = mat("plastic", "000000", rough=.4, emit=1, ec="9fe0dc"); t_p, N, L, M, noise, step, mixc, clock, P_, sp, b_p, g_p = nodes(PLASTIC); d_ = M("SQRT", M("ADD", M("POWER", M("SUBTRACT", sp[1], 9.4), 2), M("POWER", M("MULTIPLY", M("SUBTRACT", sp[2], 2.1), .8), 2))); pv_ = N("ShaderNodeValue"); pv_.outputs[0].default_value = 1; PV = pv_.outputs[0]; L(M("MULTIPLY", M("MULTIPLY", M("MULTIPLY", PV, M("POWER", M("MAXIMUM", M("SUBTRACT", 1, M("MULTIPLY", d_, .42)), .03), 1.9)), .85), M("ADD", .45, M("MULTIPLY", noise(P_, 2.4, 5), .9))), b_p.inputs["Emission Strength"])
SHEET = bx(SX(13.6), 8.75, 2.15, .03, 3.0, 4.2, PLASTIC); [bx(SX(13.56), 7.25 + q * .5, 2.15, .03, .03, 4.3, iron) for q in range(7)]; bx(SX(12.6), 8.9, .40, .6, 1.5, .74, SLAB[3]); BENCH = aim(spot(SX(13.3), 8.75, 2.9, 52, "a8e6e0", 80, s=.3), (SX(9), 8.6, 0)); BENCH.data.specular_factor = 0; BENCH.data.volume_factor = .25; KEEPER = Person("keeper", SX(12.25), 9.2, -90, 1.74, dim=.2)
# arms, hung up by their shoulders like coats; and hard light that grazes the towers from above, a dark stretch after each
def arm(x, y, z, k, a):      # upper arm, elbow, forearm, hand with three fingers
    p = np.array((x, y, z), float); cyl(p + (0, 0, .5), p, .012, rub_, n=6); d1 = np.array((math.sin(a) * .16, .10 * math.cos(a * 3), -1.)); d1 /= np.linalg.norm(d1); d2 = np.array((math.sin(a + 1) * .5, .45 * math.cos(a * 2), -1.)); d2 /= np.linalg.norm(d2); e = p + d1 * .52 * k; h = e + d2 * .46 * k; cyl(p - d1 * .10 * k, p + d1 * .08 * k, .10 * k, SLAB[2], n=14); cyl(p, e, .065 * k, SLAB[1], .048 * k, 12); cyl(e + np.array((0, -.07, 0)) * k, e + np.array((0, .07, 0)) * k, .065 * k, SLAB[3], n=14); cyl(e, h, .052 * k, SLAB[2], .034 * k, 12); cyl(h, h + d2 * .07 * k, .05 * k, SLAB[3], .045 * k, 12)
    for q in range(4): s_ = np.array((math.cos(q * 1.57 + a), math.sin(q * 1.57 + a), 0)) * .035 * k; f0 = h + d2 * .07 * k + s_; f1 = f0 + (d2 * .07 + s_ * .5) * k; cyl(f0, f1, .010 * k, SLAB[1], n=6); cyl(f1, f1 + (d2 * .06 - s_ * .7) * k, .008 * k, SLAB[1], .005 * k, 6)
    cable([tuple(p + (.03, 0, .1)), tuple((p + e) / 2 + (.10, .03, 0)), tuple(e + (.05, .04, 0)), tuple((e + h) / 2 + (.06, .02, 0))], .007, rub_, .03, 6)
bx(SX(10.9), 8.9, 4.02, .05, 3.2, .05, iron); bx(SX(8.4), 9.35, 4.02, .05, 1.5, .05, iron); [arm(SX(10.9), 7.5 + q * .52, 3.52 - .04 * (q % 2), 1.15, q * 1.9 + .4) for q in range(6)]; [arm(SX(8.4), 8.95 + q * .5, 3.55, 1.1, q * 2.3 + 2) for q in range(3)]
for x_, y_, z_, tx, ty, e, c in ((6.4, 8.1, 5.3, 6.9, 6.7, 620, "ffd9b0"), (8.8, 9.3, 5.3, 9.5, 10.6, 560, "bfe0ff"), (11.3, 8.1, 5.3, 11.4, 6.7, 420, "ffb98a")): o = aim(spot(SX(x_), y_, z_, e * 1.5, c, 40, s=.02, blend=.25), (SX(tx), ty, 1.2)); o.data.volume_factor = .22; cyl((SX(x_), y_, z_ + .02), (SX(x_), y_, z_ + .22), .09, iron, .05, 14); LIGHTS_.append((o, e * 1.5))
# a carrier on a rail under the roof looks along the floor for something
bx(SX(9.3), 8.0, 4.75, 11, .10, .14, iron); flush(); PICK = []
for w, d, h, z, m in ((.5, .34, .22, 4.56, SLAB[1]), (.12, .12, .8, 4.1, iron), (.34, .30, .16, 3.66, SLAB[2]), (.10, .10, .02, 3.57, glow_m("ff5a3a", 6.1))): me = bpy.data.meshes.new("pick"); me.from_pydata((QV * (w, d, h)).tolist(), [], QF); me.materials.append(m); o = bpy.data.objects.new("pick", me); C.objects.link(o); o.location = (0, 8.0, z); PICK.append(o)
PICKL = spot(0, 8.0, 3.54, 260, "ff6a44", 38, s=.03, blend=.2); PICK.append(PICKL); smoke(SX(8.5), 8.6, .06, 4.5, 3.0, 2.6, .10, up=.05, sc=.6)
# -- the shelf with the FM-1: open at the back, so that it stands against the dark
BX = SX(SD) - .24; [bx(BX, DY, z, .42, 1.84, .025, galv) for z in (.45, 1.10)]; [bx(BX + p * .19, DY + q * .92, .58, .035, .035, 1.1, iron) for q in (-1, 1) for p in (-1, 1)]
server(BX, 7.98, .465, -93, 4, .42, .36); get("television_02", BX, 9.1, .465, -90, .85); bin_(BX, 8.52, .465, -90, .44, .36, .18, "b")
[bx(BX - .205, DY + (q - 1) * .615, .57, .022, .605, 1.0, SLAB[1]) for q in range(3)]; bx(BX - .19, DY, .55, .012, 1.84, 1.08, dark); [bx(BX, DY + q * .925, .56, .42, .02, 1.08, SLAB[1]) for q in (-1, 1)]; bx(BX - .17, DY, .04, .05, 1.84, .08, dark); bx(BX - .219, DY, 1.100, .008, 1.84, .030, steel)
bx(BX - .214, DY, 1.078, .006, 1.80, .006, glow_m("ffb46a", .30)); lamp(BX - .235, DY, 1.07, 1.1, "ffb46a", .5, (0, math.radians(-14), 0), spec=.3)
FX, FY, FZ = BX - .07, DY - .03, 1.118
# -- what hangs, and the light: cables in bundles under the ceiling, loops of them on hooks
for q in range(14): y0 = r.uniform(7.3, 9.9); cable([(SX(.3), y0, 2.62), (SX(1.5), y0 + r.uniform(-.5, .5), 2.60), (SX(2.8), y0 + r.uniform(-.6, .6), 2.61), (SX(3.15), r.uniform(7.3, 9.9), 2.60)], r.choice((.006, .009, .013)), rub_, r.uniform(.06, .30), 9)
for q in range(9): d, y0 = r.uniform(.8, 3.6), r.choice((r.uniform(7.3, 7.9), r.uniform(9.2, 9.8))); cable([(SX(d), y0, 2.62), (SX(d + .02), y0 + .02, r.uniform(1.95, 2.3))], r.choice((.005, .008)), r.choice((rub_, rub_, flat("redw", "5a1410", .5), flat("bluw", "143a5a", .5))), 0, 4)
[coil(SX(.95 + q * .2), 7.82, 2.36 - .05 * (q % 2), .10 + .015 * (q % 3)) for q in range(7)]; bx(SX(1.6), 7.82, 2.48, 1.7, .025, .025, iron); cable([(BX + .17, 8.3, .5), (BX + .18, 8.32, 1.09), (BX + .1, 8.38, 1.125), (FX + .06, FY + .05, 1.15)], .004, rub_, .01, 8); get("modular_airduct_circular_01", SX(1.5), 7.5, 2.30, 90, .7, part="modular_airduct_circular_triple")
for d, y, l in ((1.35, 8.55, 1.15), (2.75, 8.1, .6)):
    bx(SX(d), y, 2.60, l, .11, .05, pvc); cyl((SX(d) - l * .47, y, 2.56), (SX(d) + l * .47, y, 2.56), .014, glow_m("d8ecff", 3.1) if l < 1 else dark, n=8)
TUBE1 = aim(spot(SX(.75), 8.30, 2.5, 150, "bfe4ff", 46, s=.03, blend=.35), (SX(1.35), 9.6, .95)); TUBE1.data.volume_factor = .10; cyl((SX(.75), 8.30, 2.52), (SX(.75), 8.30, 2.62), .05, iron, n=12)
TUBE2 = aim(spot(SX(2.3), 8.9, 2.5, 90, "ffc890", 46, s=.03, blend=.35), (SX(1.5), 7.5, .95)); TUBE2.data.volume_factor = .10; SPILL = aim(spot(SX(2.9), 8.75, 2.52, 3600, "b4dcff", 22, s=.02, blend=.12), (1.6, 8.55, .1)); SPILL.data.volume_factor = .012; SPILL.data.specular_factor = .6; cyl((SX(2.97), 8.75, 2.53), (SX(3.1), 8.75, 2.55), .07, iron, n=14); LIGHTS = [(q, q.data.energy) for q in (TUBE1, TUBE2, SPILL, BENCH)]      # the third stands at the back and throws the bars of the window out onto the road
flush()
d = fm1(pic="scr.png", sc=1.55, slits=.8); TILT = math.radians(46); d.scale = (.0245,) * 3; d.location = (FX, FY, FZ + .062); d.rotation_euler = (TILT, 0, -math.pi / 2); bpy.context.view_layer.update(); M_ = d.matrix_world.copy(); FM = d
P = lambda x, y, z=1.1: M_ @ Vector(((x - 420) / 81.2, (653 - y) / 81.2, z))
def wedge():      # a folded piece of steel it leans on, and its tag
    v = [M_ @ Vector(q) for q in ((-3.6, -3.05, -.03), (3.6, -3.05, -.03), (3.6, 2.4, -.03), (-3.6, 2.4, -.03), (-3.6, -3.05, .5), (3.6, -3.05, .5))]; a, b = v[3].copy(), v[2].copy(); a.z = b.z = FZ; me = bpy.data.meshes.new("w"); me.from_pydata([tuple(q) for q in v] + [tuple(a), tuple(b)], [], [(0, 1, 2, 3), (0, 1, 5, 4), (3, 2, 7, 6)]); me.materials.append(steel); C.objects.link(bpy.data.objects.new("w", me))
wedge(); tag(FX - .135, FY - .185, FZ + .036, "35", .060, -78, h=.045); tag(FX - .15, FY + .215, FZ + .030, None, .001, -98, h=.001); flush()
g_ = lamp(*P(319, 543, 4.0), 1.8, "6fd0ec", .05); g_.rotation_euler = (M_.to_3x3() @ Vector((0, 0, 1))).to_track_quat("-Z", "Y").to_euler()
lamp(*P(900, 300, 7), .55, "ff4a34", .06); lamp(*P(-120, 420, 7), .55, "39c8e0", .06); OVER = aim(spot(FX - .22, FY + .10, FZ + 1.15, 210, "fff0de", 27, s=.02, blend=.35), (FX, FY, FZ)); cyl((FX - .22, FY + .10, FZ + 1.17), (FX - .20, FY + .09, 2.64), .006, rub_, n=6); cyl((FX - .22, FY + .10, FZ + 1.17), (FX - .22, FY + .10, FZ + 1.25), .03, iron, .02, 14); OVER.data.volume_factor = 1.2; OVER.data.specular_factor = 0; LIGHTS.append((OVER, 210)); LIGHTS += LIGHTS_ + WL; TB = [q.outputs[0].default_value for q in TON]; BACKL = lamp(FX - .02, FY, FZ + .26, 4.0, "58c0e8", .22, (0, math.radians(-112), 0)); BACKR = lamp(FX + .02, FY, FZ + .10, 1.2, "ff6a50", .3, (0, math.radians(-95), 0))
# ---- what it stands between: years of parts, and nobody knows any more what most of them were for
q = random.Random(5)
def fit(n, dx, dy, size, f=-90, dz=0, rx=0, ry=0):      # so and so big, on the board
    me = model(n); c = np.array([v.co for v in me.vertices]); o = put(n, FX + dx, FY + dy, FZ - .004 + dz, f, size / float((c.max(0) - c.min(0)).max()), rx, ry); return o
fit("retro-laptop", .12, .44, .34, -72); fit("analog-multimeter", -.03, .255, .17, -76, .0, -.16); fit("vintage-video-camera", .08, .74, .36, -120); fit("vintage-spacecraft-instrument", .13, -.36, .25, -104); fit("military-radio-transceiver", .11, -.74, .36, -78); fit("8mm-film-projector", .17, -.56, .36, -60, .0); fit("retro-crt-tv", .17, .62, .34, -98, .14)
server(BX + .06, FY + .60, FZ, -92, 1, .42, .30); server(BX + .08, FY - .56, FZ, -95, 1, .42, .30); get("portable_cassette_player", FX - .05, FY - .47, FZ, -112, 1.0, part="portable_cassette_player"); boards(FX + .17, FY + .27, FZ, 4, 4, .42, .035); boards(FX + .18, FY - .20, FZ, -6, 3, .34, .035)
def hand(p, d, up, k=1.0):      # a forearm that lies there, its fingers a little open
    p, d, up = (np.array(v, float) for v in (p, d, up)); d /= np.linalg.norm(d); sd = np.cross(d, up); sd /= np.linalg.norm(sd); up = np.cross(sd, d); cyl(p - d * .05 * k, p, .046 * k, SLAB[3], .040 * k, 30); cyl(p, p + d * .22 * k, .040 * k, SLAB[2], .026 * k, 30); cyl(p + d * .07 * k, p + d * .085 * k, .041 * k, glow_m("58b0ff", 1.2), .040 * k, 30); w = p + d * .22 * k; cyl(w, w + d * .025 * k, .020 * k, steel, n=10); w = w + d * .025 * k; cyl(w, w + d * .075 * k, .032 * k, SLAB[2], .038 * k, 8)
    for i in range(4):
        b = w + d * .075 * k + sd * (i - 1.5) * .019 * k; c = .25 + .13 * i; e = d * math.cos(c) + up * math.sin(c); g_ = d * math.cos(c * 2.6) + up * math.sin(c * 2.6); cyl(b, b + e * .038 * k, .0078 * k, SLAB[1], n=7); cyl(b + e * .038 * k, b + e * .038 * k + g_ * .034 * k, .0068 * k, steel, .005 * k, 7)
    b = w + d * .02 * k - sd * .036 * k; e = d * .6 - sd * .7 + up * .3; cyl(b, b + e * .05 * k, .009 * k, SLAB[1], .006 * k, 7)
hand((FX - .02, FY - .66, FZ + .040), (-.34, .80, .05), (0, 0, 1), .95); hand((FX + .16, FY + .52, FZ + .22), (-.5, -.62, -.10), (0, 0, 1), .9)
def eye(x, y, z, f, rr, c):      # lenses, and one of them is still awake
    a = math.radians(f); v = np.array((math.cos(a), math.sin(a), .12)); p = np.array((x, y, z)); cyl(p, p + v * rr * 1.5, rr, SLAB[3], rr * .93, 18); cyl(p + v * rr * 1.5, p + v * rr * 1.52, rr * .72, flat("lens", "05080c", .04, 0, 1), n=18); cyl(p + v * rr * 1.52, p + v * rr * 1.54, rr * .20, glow_m(c, 2.0) if c else dark, n=12)
eye(FX - .08, FY + .40, FZ + .034, 196, .034, "ff3a26"); eye(FX - .03, FY + .47, FZ + .026, 172, .026, None); eye(FX - .09, FY - .32, FZ + .024, 168, .024, None); eye(FX + .02, FY + .37, FZ + .030, 205, .030, None)
for _ in range(70): a = q.uniform(0, 6.28); d_ = q.uniform(.20, .85); dy = d_ * math.cos(a); dx = q.uniform(-.12, .18); n_ = q.choice(("Cube.006", "Cube.010", "Cube.013", "Cube.016", "microchip 1")); abs(dy) > .21 and chip(FX + dx, FY + dy, FZ + q.uniform(.002, .012), q.uniform(0, 360), q.uniform(.22, .42), q.uniform(-.2, .2), n_)
for dy in (-.78, -.55, -.43, .33, .50, .58, .80): z_ = FZ + .01; cable([(FX + .05, FY + dy + q.uniform(-.06, .06), z_ + .03), (BX - .16, FY + dy, z_), (BX - .222, FY + dy + .01, z_ - .015), (BX - .235, FY + dy + q.uniform(-.05, .05), z_ - q.uniform(.10, .34))], q.choice((.0035, .005, .007)), q.choice((rub_, rub_, flat("redw", "5a1410", .5), flat("bluw", "143a5a", .5))), .01, 7)
for q_ in range(5): coil(FX + .02, FY + .86 - .012 * q_, FZ + .09 + .004 * q_, .085)
RIM1 = lamp(FX + .34, FY + .70, FZ + .55, 2.6, "58c0e8", .3, (0, math.radians(52), 0), spec=.8); RIM2 = lamp(FX + .34, FY - .70, FZ + .55, 2.2, "ff6a60", .3, (0, math.radians(52), 0), spec=.8); flush()
# ---- everybody else
PEOPLE = [KEEPER, Person("cook", -WX - 1.42, 7.5, -90, 1.70, dim=.25), Person("diner", -WX + .34, 8.16, 90, ph=.2, z=.30, dim=.5), Person("walk1", .55, 23.5, 180), Person("walk2", -1.5, 19.5, 4, ph=.4, cloth="120f14"), Person("wait", 2.85, 17.2, 100, ph=.1), Person("walk3", 1.3, 33, 176, cloth="0e1014"), Person("phone", -2.85, 12.9, -80, phone=True, cloth="10121a")]
flush(); SHOPGL = [(n, float(n[8:])) for n in ("gl7fe8ff1.61", "glbfeaff3.21", "gld8ecff9.1", "gld8ecff3.1", "glff8a3a2.61") + tuple("gl%s6.1" % c for c in ("5ff0c0", "ff3a26", "ffb050", "58b0ff"))]

ALLB = [(q, q.data.energy) for q in bpy.data.objects if q.type == "LIGHT"]; NEAR_ = {q for q in bpy.data.objects if q.type == "LIGHT" and (q.location - FM.location).length < .6} | {OVER} | {q for q, _ in LIGHTS} | {q for q, _ in HERS} | set(TUBES) | {PICKL}
GLOW_ = [(m, m.node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].default_value) for m in bpy.data.materials if m.name.startswith("gl") and m.node_tree and not m.node_tree.nodes["Principled BSDF"].inputs["Emission Strength"].is_linked]
