# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
# what the FM-1 does, picture by picture: keys, buttons, knobs, and its own screen
SEQ = os.path.join(os.path.dirname(OUT.rstrip("/")), "f/"); BAR = 4 * 60 / 75.4; BAR = 3.184; LEAD = .5 + 2 * BAR; FPS = 25; B_ = bpy.data.objects
ROWS = [q.split() for q in open(SEQ + "../tr11.txt", encoding="utf-8")]; EV = json.load(open(SEQ + "../ev.json", encoding="utf-8")); ROLE = ["SELECT", "ALGORITHM", "PRESETS", "KNOB1", "KNOB2", "KNOB3", "KNOB4"]; BN = "FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+".split()
HOT, SLIT, CAP, RUB, LIT = (bpy.data.materials[q] for q in ("hot", "slit", "capr", "rubber", "lit")); SCR = [q for q in bpy.data.materials["screen"].node_tree.nodes if q.bl_idname == "ShaderNodeTexImage"][0]; home_z = {}
def part(n, dz, m=None):
    o = B_.get(n)
    if o is None: return
    z = home_z.setdefault(n, o.location.z); o.location.z = z + dz
    if m is not None and o.data.materials[0] != m: o.data.materials[0] = m
def pose(k):
    k = max(0, min(len(ROWS) - 1, k)); t = k / FPS; alive(t); hb, hk = int(ROWS[k][1]), int(ROWS[k][2])
    for q in range(27): on = hk >> q & 1; part(f"key{q}", -.05 * on); part(f"slit{q}", -.05 * on, HOT if on else SLIT)
    for i, n in enumerate(BN): part("btn" + n, -.03 * (hb >> i & 1), CAP if hb >> i & 1 else RUB)
    for i, n in enumerate(ROLE):
        o = B_["kn_" + n]; c = 0; busy = False
        for a, w, x, y in EV:
            if a > t: break
            if w == "E" and x == i: c += y; busy = t - a < .25
        o.rotation_euler.z = math.radians((140 if n[0] == "K" else 20) - 8 * c); o.children[0].data.materials[0] = HOT if busy else LIT
    im = SCR.image; im.filepath = SEQ + f"{max(0, k - 30) if k < 340 else k:04d}.png"; im.source = "FILE"; im.reload()
def at(bar): return int(round((LEAD + bar * BAR) * FPS))

# the hologram lives: it sways a little, a brighter band runs up it, and now and then it drops out for a moment
HO = B_["holo"]; HO_R, HO_L = HO.rotation_euler.copy(), HO.location.copy(); HV = []
for m_ in HO.data.materials:
    t_ = m_.node_tree; b_ = t_.nodes["Principled BSDF"]; k_ = b_.inputs["Emission Strength"].default_value; g_n = t_.nodes.new("ShaderNodeTexCoord"); s_n = t_.nodes.new("ShaderNodeSeparateXYZ"); t_.links.new(g_n.outputs["Object"], s_n.inputs[0]); v_ = t_.nodes.new("ShaderNodeValue"); a_ = t_.nodes.new("ShaderNodeValue")
    def M_n(op, x, y):
        q = t_.nodes.new("ShaderNodeMath"); q.operation = op
        for i, w in enumerate((x, y)):
            if isinstance(w, (int, float)): q.inputs[i].default_value = w
            else: t_.links.new(w, q.inputs[i])
        return q.outputs[0]
    fr = M_n("FRACT", M_n("SUBTRACT", M_n("MULTIPLY", s_n.outputs[2], 1.1), v_.outputs[0]), 0); band = M_n("POWER", fr, 9); fine = M_n("MULTIPLY", M_n("SINE", M_n("ADD", M_n("MULTIPLY", s_n.outputs[2], 210), M_n("MULTIPLY", v_.outputs[0], 40)), 0), .22)
    t_.links.new(M_n("MULTIPLY", M_n("MULTIPLY", M_n("ADD", M_n("ADD", M_n("MULTIPLY", band, 1.6), .78), fine), a_.outputs[0]), k_), b_.inputs["Emission Strength"]); HV.append((v_, a_))
FLARE = [1.0]
def alive(t):
    import random as rr_; HO.rotation_euler.z = HO_R.z + .075 * math.sin(t * .62) + .03 * math.sin(t * 1.37); HO.rotation_euler.y = HO_R.y + .012 * math.sin(t * .47 + 1); HO.location.z = HO_L.z + .006 * HO.scale.z * math.sin(t * .9); g = rr_.Random(int(t * 12.5)).random(); g = .35 if g < .035 else 1.0 + .10 * (g - .5)
    for v, a in HV: v.outputs[0].default_value = t * .42; a.outputs[0].default_value = g * FLARE[0]
