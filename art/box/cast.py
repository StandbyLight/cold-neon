# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""The people on the street, made once and kept as moving meshes: a person from the Microsoft Rocketbox library (MIT), a recorded movement from the same place,
and a long coat that Blender simulates as cloth, so that its hem swings and settles by itself.   blender -b -P cast.py -- FOLDER_OF_ROCKETBOX OUT [NAME..]"""
import bpy, math, os, sys
import numpy as np
from mathutils import Matrix, Vector, Quaternion
A_ = sys.argv[sys.argv.index("--") + 1:]; R, OUT, ONLY = A_[0] + "/", A_[1] + "/", A_[2:]; FPS = 30
CAST = dict(
    keeper=("Gardener_Male_01", "m_work_table", dict(start=70, n=230)),
    cook=("Male_Adult_20", "m_work_table", dict(start=90, n=210)),
    diner=("Male_Adult_03", "m_sit_table_idle_neutral_02", dict(collar=1)),
    walk1=("Male_Adult_04", "m_walk_neutral_01", dict(coat=.72, collar=1, umb="m_umbrella_idle_01")),
    walk2=("Female_Adult_07", "f_walk_neutral_01", dict(coat=.62, collar=1, umb="f_umbrella_idle_01")),
    walk3=("Male_Adult_03", "m_walk_slow_01", dict(coat=.70, hood=1)),
    wait=("Male_Adult_20", "m_idle_waiting_01", dict(coat=.72, hood=1, start=180)),
    phone=("Female_Adult_07", "m_cell_phone_textmessage", dict(coat=.66, hood=1, start=75)))
def clear(): bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.scene.render.fps = FPS
def sample(move, a=None, n=None):      # per bone: how it is turned in the world, and where the pelvis is
    S = bpy.context.scene; old = set(S.objects); bpy.ops.import_scene.fbx(filepath=R + f"moves/{move}.max.fbx"); new = [o for o in S.objects if o not in old]; arm = [o for o in new if o.type == "ARMATURE"][0]; f0, f1 = (int(v) for v in arm.animation_data.action.frame_range); f0 += a or 0; f1 = min(f1, f0 + n) if n else f1
    rot, loc = {b.name: [] for b in arm.pose.bones}, []
    for f in range(f0, f1 + 1):
        S.frame_set(f); W = arm.matrix_world
        for b in arm.pose.bones: rot[b.name].append((W @ b.matrix).to_quaternion())
        loc.append((W @ arm.pose.bones["Bip01 Pelvis"].matrix).translation.copy())
    for o in new: bpy.data.objects.remove(o)
    return rot, loc
def make(name, who, move, o):
    clear(); S = bpy.context.scene; walk = "walk" in move; rot, loc = sample(move, o.get("start", 0), None if walk else o.get("n", 330)); N = len(loc)
    if o.get("umb"):      # the arm that holds the umbrella comes from another recording, and stays nearly still while the rest walks
        r2, _ = sample(o["umb"], 0, 2); q0 = rot["Bip01 Spine2"]; side = "R" if True else "L"
        UP = [b for b in rot if b.startswith("Bip01 L ") and any(k in b for k in ("Clavicle", "UpperArm", "Forearm", "Hand", "Finger"))]
        for b in UP:
            if b in r2: rel = r2["Bip01 Spine2"][0].inverted() @ r2[b][0]; rot[b] = [(q @ rel) for q in q0]
    bpy.ops.import_scene.fbx(filepath=R + f"people/{who}.fbx"); arm = [q for q in S.objects if q.type == "ARMATURE"][0]; body = [q for q in S.objects if q.type == "MESH"][0]
    for q in [q for q in S.objects if q.type not in ("ARMATURE", "MESH")]: bpy.data.objects.remove(q)
    bpy.context.view_layer.update(); W = arm.matrix_world.copy(); Wi = W.inverted(); Wr = W.to_quaternion().inverted(); B = arm.data.bones; order = [b for b in B]; rl = {b.name: (b.parent.matrix_local.inverted() @ b.matrix_local) if b.parent else b.matrix_local.copy() for b in order}
    head = lambda n: W @ B[n].head_local
    lt, rt = ("Bip01 L Thigh", "Bip01 R Thigh"); rx = head(rt) - head(lt); rx.z = 0; rx.normalize(); fw = Vector((0, 0, 1)).cross(rx)      # the way it looks in its own file
    def pose(rots, where):
        P = {}
        for b in order:
            n = b.name; q = Wr @ rots[n] if n in rots else None
            if b.parent and b.parent.name in P: t = P[b.parent.name] @ rl[n].translation; q = q if q is not None else P[b.parent.name].to_quaternion() @ rl[n].to_quaternion()
            else: t = Wi @ where; q = q if q is not None else b.matrix_local.to_quaternion()
            P[n] = Matrix.Translation(t) @ q.to_matrix().to_4x4(); arm.pose.bones[n].matrix_basis = rl[n].inverted() @ ((P[b.parent.name].inverted() @ P[n]) if b.parent and b.parent.name in P else P[n])
    # the way it goes: along the walk, or out from the hips
    go = loc[-1] - loc[0]; go.z = 0; V_ = go.length / ((N - 1) / FPS) if walk else 0
    at0 = {k: v[0] for k, v in rot.items()}; pose(at0, loc[0]); bpy.context.view_layer.update(); h_ = lambda n: W @ arm.pose.bones[n].head
    if walk: fwd = go.normalized()
    else: q = h_(rt) - h_(lt); q.z = 0; q.normalize(); fwd = Vector((0, 0, 1)).cross(q)
    for b in arm.pose.bones: b.matrix_basis = Matrix()
    bpy.context.view_layer.update(); dg = bpy.context.evaluated_depsgraph_get()
    me = body.data; co = np.array([tuple(body.matrix_world @ v.co) for v in me.vertices]); gi = {g.index: g.name for g in body.vertex_groups}; main = [max(v.groups, key=lambda g: g.weight).group if v.groups else -1 for v in me.vertices]; main = np.array([gi.get(g, "") for g in main])
    X_, Y_ = np.array(rx), np.array(fw); hipz = (head(lt).z + head(rt).z) / 2; cx = np.array(((head(lt) + head(rt)) / 2)); rel = lambda p: np.stack([(p - cx) @ X_, (p - cx) @ Y_, p[:, 2]], 1); L = rel(co); low = np.array([any(k in n for k in ("Pelvis", "Spine", "Thigh", "Calf", "Foot", "Toe")) for n in main]); parts = []
    if o.get("coat"):
        nc, nr = 44, 20; top = hipz + .13; ang = -math.pi / 2 + np.linspace(.02, 2 * math.pi - .02, nc) + math.pi      # the gap is in front
        def hull(z, d=.035):
            q = L[low & (abs(L[:, 2] - z) < d)][:, :2]; q = q if len(q) > 6 else L[low & (abs(L[:, 2] - z) < .09)][:, :2]; u = np.stack([np.cos(ang), np.sin(ang)], 1); return (q @ u.T).max(0)
        rad, v = np.maximum(hull(top), .10) + .012, []
        for i in range(nr):
            h = i / (nr - 1); z = top - h * (o["coat"] + .13); rad = np.maximum(rad, hull(max(z, .15), .05) + (.016 if i < 4 else .030)) + .0035; rr = rad * (1 + .018 * h * np.cos(7 * ang + 1)); p = np.stack([np.cos(ang) * rr, np.sin(ang) * rr], 1); v += [cx + X_ * a + Y_ * b + np.array((0, 0, z - cx[2])) for a, b in p]
        F = [(i * nc + j, i * nc + j + 1, (i + 1) * nc + j + 1, (i + 1) * nc + j) for i in range(nr - 1) for j in range(nc - 1)]; m = bpy.data.meshes.new("coat"); m.from_pydata([tuple(p) for p in v], [], F); coat = bpy.data.objects.new("coat", m); S.collection.objects.link(coat)
        g = coat.vertex_groups.new(name="Bip01 Pelvis"); g.add(range(nc * nr), 1, "REPLACE"); pin = coat.vertex_groups.new(name="pin"); [pin.add(range(i * nc, i * nc + nc), w, "REPLACE") for i, w in enumerate((1, 1, 1, 1, .9, .6, .3, .1))]; am = coat.modifiers.new("a", "ARMATURE"); am.object = arm
        c = coat.modifiers.new("c", "CLOTH"); s = c.settings; s.quality = 12; s.mass = .42; s.tension_stiffness = s.compression_stiffness = 22; s.shear_stiffness = 9; s.bending_stiffness = 1.6; s.tension_damping = s.compression_damping = s.shear_damping = 9; s.bending_damping = .9; s.air_damping = 1.6; s.vertex_group_mass = "pin"; s.pin_stiffness = 1.5; c.collision_settings.collision_quality = 6; c.collision_settings.distance_min = .008; c.collision_settings.use_self_collision = False; c.point_cache.frame_start = 1; c.point_cache.frame_end = 2000
        # what it lies on: legs and hips, a little thicker than they are
        leg = body.copy(); leg.data = body.data.copy(); S.collection.objects.link(leg); import bmesh; bm = bmesh.new(); bm.from_mesh(leg.data); bm.verts.ensure_lookup_table(); bmesh.ops.delete(bm, geom=[bm.verts[i] for i in np.nonzero(~low)[0]], context="VERTS"); bm.to_mesh(leg.data); bm.free(); cm = leg.modifiers.new("col", "COLLISION"); leg.collision.thickness_outer = .010; leg.collision.cloth_friction = 1; sm = leg.modifiers.new("s", "SMOOTH"); sm.iterations = 6; leg.modifiers.move(len(leg.modifiers) - 1, len(leg.modifiers) - 2); leg.hide_render = True
        if "sit" in move:
            bpy.ops.mesh.primitive_cylinder_add(radius=.17, depth=.04, location=(0, 0, -5)); seat = bpy.context.object; seat.modifiers.new("col", "COLLISION")
        parts.append(("coat", coat, 3))
    hb, nb, sb = "Bip01 Head", "Bip01 Neck", "Bip01 Spine2"; hv = L[np.array([n.startswith(hb) or any(k in n for k in ("Eye", "Mouth", "Jaw", "Cheek", "Nose", "lip", "brow", "Mass", "Can")) for n in main])]; hc = (hv.max(0) + hv.min(0)) / 2; hs = (hv.max(0) - hv.min(0)) / 2; nz = head(nb).z; nc_ = rel(np.array([tuple(head(nb))]))[0]
    def shell(rows, half, n=26, name="hood"):      # rows: (centre right, forward, up, half width, half depth, how much it follows the head)
        v, w = [], []
        for i, (a, b, z, p, q, k) in enumerate(rows):
            for j in range(n): t = math.pi * 1.5 + math.pi + (-1 + 2 * j / (n - 1)) * half(i) + math.pi; cr = 1 + .02 * math.sin(j * 1.7 + i * 1.1); v.append(cx + X_ * (a + math.cos(t) * p * cr) + Y_ * (b + math.sin(t) * q * cr) + np.array((0, 0, z - cx[2]))); w.append(k)
        m = bpy.data.meshes.new(name); m.from_pydata([tuple(p) for p in v], [], [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(len(rows) - 1) for j in range(n - 1)]); ob = bpy.data.objects.new(name, m); S.collection.objects.link(ob); g1, g2 = ob.vertex_groups.new(name=hb), ob.vertex_groups.new(name=sb)
        for i, k in enumerate(w): k > 0 and g1.add([i], k, "REPLACE"); k < 1 and g2.add([i], 1 - k, "REPLACE")
        ob.modifiers.new("a", "ARMATURE").object = arm; parts.append((name, ob, 3))
    if o.get("hood"):
        x0, y0, z0 = hc; w, d, h = hs; w = min(w, .095); d = min(d, .125); h = min(h, .15); zt = hv[:, 2].max()
        shell([(x0, y0 - .03, zt + .030, .008, .01, 1), (x0, y0 - .02, zt + .024, w * .55, d * .62, 1), (x0, y0 - .01, zt + .002, w * .98, d * 1.0, 1), (x0, y0 - .005, zt - .045, w * 1.20, d * 1.18, 1), (x0, y0 - .005, zt - .10, w * 1.27, d * 1.22, 1), (x0, y0 - .012, zt - .16, w * 1.25, d * 1.18, .95), (x0, y0 - .02, zt - .21, w * 1.18, d * 1.08, .75), (nc_[0], nc_[1] - .005, nz + .035, .105, .105, .4), (nc_[0], nc_[1] - .01, nz - .01, .145, .125, .1), (nc_[0], nc_[1] - .012, nz - .05, .185, .135, 0)], lambda i: math.radians(128 if i < 6 else 140 if i < 8 else 165))
    if o.get("collar"): shell([(nc_[0], nc_[1] + .005, nz + .105, .098, .112, .35), (nc_[0], nc_[1], nz + .06, .088, .098, .2), (nc_[0], nc_[1], nz + .01, .086, .092, .05), (nc_[0], nc_[1] - .005, nz - .03, .125, .11, 0), (nc_[0], nc_[1] - .008, nz - .055, .165, .125, 0)], lambda i: math.radians((132, 142, 152, 162, 168)[i]), name="collar")
    lead = 60; cyc = 6 if walk else 1; T = (N - 1) * cyc if walk else N; fr = []; drift = lambda i: go * ((i % (N - 1)) / (N - 1)) if walk else Vector((0, 0, 0)); rest = {b.name: (W @ b.matrix_local).to_quaternion() for b in order}; rest0 = W @ B["Bip01 Pelvis"].matrix_local.translation
    if walk: wd = bpy.data.objects.new("wind", None); S.collection.objects.link(wd); wd.field_settings if wd.field else None; bpy.context.view_layer.objects.active = wd; wd.select_set(True); bpy.ops.object.forcefield_toggle(); wd.field.type = "WIND"; wd.field.strength = 55 * V_; wd.field.flow = .3; wd.field.noise = .6; wd.rotation_euler = (-fwd).to_track_quat("Z", "Y").to_euler()
    g0 = loc[0]; yaw = math.atan2(fwd.y, fwd.x) - math.pi / 2; cs, sn = math.cos(-yaw), math.sin(-yaw); hands, org = [], Vector((g0.x, g0.y, 0)) if not walk else Vector((sum(p.x - drift(i).x for i, p in enumerate(loc[:-1])) / (N - 1), sum(p.y - drift(i).y for i, p in enumerate(loc[:-1])) / (N - 1), 0)); objs = [(body, None)] + [(p[1], p[2]) for p in parts]
    for f in range(1, lead + T + 1):
        i = max(0, f - lead - 1); j = i % (N - 1) if walk else min(i, N - 1); u = min(1, f / (lead - 6)); u = u * u * (3 - 2 * u)
        rr = {k: (rest[k].slerp(v[j], u) if u < 1 and k in rest else v[j]) for k, v in rot.items()}; wh = loc[j] - drift(j); pose(rr, rest0.lerp(wh, u) if u < 1 else wh)
        if "sit" in move and o.get("coat") and f > 1: seat.location = (org.x, org.y, wh.z - .13) if u > .55 else (0, 0, -5)
        S.frame_set(f)
        if i >= (T - (N - 1) * 2 if walk else 0) and f > lead and (walk or i % 2 == 0):
            dg = bpy.context.evaluated_depsgraph_get(); v = []
            for ob, _ in objs: e = ob.evaluated_get(dg); m = e.to_mesh(); q = np.empty(len(m.vertices) * 3, np.float32); m.vertices.foreach_get("co", q); q = q.reshape(-1, 3); M = np.array(e.matrix_world); v.append(q @ M[:3, :3].T + M[:3, 3]); e.to_mesh_clear()
            v = np.concatenate(v) - np.array(org); fr.append(np.stack([v[:, 0] * cs - v[:, 1] * sn, v[:, 0] * sn + v[:, 1] * cs, v[:, 2]], 1)); p = (W @ arm.pose.bones["Bip01 R Hand"].tail) - org; p2 = (W @ arm.pose.bones["Bip01 R Hand"].head) - org; p = p.lerp(p2, .5); p3 = (W @ arm.pose.bones["Bip01 L Hand"].tail) - org; hands.append([(p.x * cs - p.y * sn, p.x * sn + p.y * cs, p.z), (p3.x * cs - p3.y * sn, p3.x * sn + p3.y * cs, p3.z)])
    fr = np.array(fr, np.float32); hands = np.array(hands, np.float32)
    if walk:      # two rounds: the second one, its start mixed with what comes after the first, so that it closes
        n = N - 1; a, b = fr[:n], fr[n:2 * n]; k = np.clip(np.arange(n) / 8, 0, 1)[:, None, None]; a, b = fr[n:2 * n], np.concatenate([fr[2 * n:], fr[n:2 * n]])[:n]; end = b[-1] + 0; fr = a; gap = fr[0] - (fr[-1] + (fr[-1] - fr[-2])); fr = fr + (np.clip((np.arange(n) - n + 9) / 8, 0, 1) ** 2)[:, None, None] * gap[None] * .9; hands = hands[n:2 * n]
    polys, mi, uv, sm = [], [], [], 0; off = 0
    for ob, mt in objs:
        m = ob.data; ul = m.uv_layers.active
        for p in m.polygons: polys.append([v + off for v in p.vertices]); mi.append(p.material_index if mt is None else mt); uv += [tuple(ul.data[l].uv) for l in p.loop_indices] if ul and mt is None else [(0, 0)] * p.loop_total
        off += len(m.vertices)
    z0 = fr[:, : len(me.vertices), 2].min() if "sit" not in move else 0; print("CAST", name, who, "frames", len(fr), "speed %.2f" % V_, "low %.3f" % z0, "top %.2f" % fr[0, :len(me.vertices), 2].max(), "pelvis %.2f" % loc[0].z, "hands", hands[0].round(2).tolist(), flush=True); fr[:, :, 2] -= z0
    np.savez_compressed(OUT + name + ".npz", v=fr.astype(np.float16) if False else fr, n=np.array([len(p) for p in polys]), i=np.concatenate([np.array(p) for p in polys]), m=np.array(mi), uv=np.array(uv, np.float32), hand=hands - [[(0, 0, z0)] * 2], speed=V_, fps=FPS if walk else FPS / 2, loop=walk, mats=np.array([m.name for m in me.materials]), umb=bool(o.get("umb")), pelvis=loc[0].z - z0)
for k, (who, move, o) in CAST.items():
    if not ONLY or k in ONLY: make(k, who, move, o)
