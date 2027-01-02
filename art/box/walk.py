# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
# The trailer's opening, in metres: a back street in the rain. Somebody hears an FM-1 playing, goes into a shop for used electronics and finds it on a shelf. x WIDTH SAMPLES at=0.5,8 (or frames=a:b:step dir=D)
import os, sys, math, random, time, json
src = open(__file__.replace("walk.py", "scenes.py"), encoding="utf-8").read().replace("__file__", repr(__file__))
def sub(a, b):
    global src; assert a in src, a[:50]; src = src.replace(a, b)
K = 9      # the city was made with a floor of a house .33 high: here it is 3 m
sub('g = N("ShaderNodeNewGeometry"); p, nn = N("ShaderNodeSeparateXYZ"), N("ShaderNodeSeparateXYZ"); L(g.outputs["Position"], p.inputs[0])', 'g = N("ShaderNodeNewGeometry"); p, nn = N("ShaderNodeSeparateXYZ"), N("ShaderNodeSeparateXYZ"); vs = N("ShaderNodeVectorMath"); vs.operation = "SCALE"; vs.inputs["Scale"].default_value = 1 / K; L(g.outputs["Position"], vs.inputs[0]); L(vs.outputs[0], p.inputs[0])')
sub('cd.outputs["View Distance"], near), far - near)', 'cd.outputs["View Distance"], near * K), (far - near) * K)')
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
from mathutils import Matrix
S.render.engine = "BLENDER_EEVEE"; E_ = S.eevee; E_.taa_render_samples = samples; E_.use_raytracing = True; E_.ray_tracing_options.resolution_scale = "2"
S.view_settings.view_transform = "Standard"; S.render.image_settings.file_format = "JPEG"; S.render.image_settings.quality = 95; shape(16/9)
world([(0,"04060a"),(.45,"0a1420"),(.60,"0c1828"),(.8,"060a14"),(1,"020308")], [(0, "000000"), (.5, "05080c"), (1, "020308")], .03)
W_ = S.world.node_tree; VS = W_.nodes.new("ShaderNodeVolumeScatter"); VS.inputs["Density"].default_value = .020; VS.inputs["Anisotropy"].default_value = .45; VS.inputs["Color"].default_value = srgb("c8d4e0"); W_.links.new(VS.outputs[0], [q for q in W_.nodes if q.bl_idname == "ShaderNodeOutputWorld"][0].inputs["Volume"])
for k_, v_ in (("volumetric_start", .1), ("volumetric_end", 70), ("volumetric_tile_size", os.environ.get("VT", "2")), ("volumetric_samples", int(os.environ.get("VS", 128))), ("use_volumetric_shadows", True), ("volumetric_shadow_samples", int(os.environ.get("VSH", 48))), ("shadow_pool_size", "1024")):
    try: setattr(E_, k_, v_)
    except Exception as e: print("PIC no", k_, e)
def box(x, y, z, w, d, h, m, r=0):
    CUBE(size=1, location=(x, y, z)); o = _last[0]; o.scale = (w, d, h); o.rotation_euler = (0, 0, r); add(o, m, False); return o
before = set(bpy.data.objects); city(mid=.6, gap0=2.2, first=8.5, haze="14283c", hz2="1c1830", glow_=.35, near=6, far=70); bpy.context.view_layer.update()
for o in set(bpy.data.objects) - before: o.matrix_world = Matrix.Scale(K, 4) @ o.matrix_world
holo((4.2, 118, 23), 40, .22, dot=.0046, k=.75)
exec(open(__file__.replace("walk.py", "street.py"), encoding="utf-8").read())
exec(open(__file__.replace("walk.py", "pose.py"), encoding="utf-8").read())
HO.hide_render = True      # one sees what it does to the street, not the thing itself
exec(open(__file__.replace("walk.py", "walkcam.py"), encoding="utf-8").read())
