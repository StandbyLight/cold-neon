# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
import os, sys, math
exec(open(__file__.replace("main.py","scenes.py")).read().replace("__file__", repr(__file__)))
def block(size, loc, tilt, face, edge, side, extrude=.26, bev=.07, turn=0):      # SL as a solid: its own metal on the face, the bevel and the sides
    cu=bpy.data.curves.new("b","FONT"); cu.body="SL"; cu.font=bpy.data.fonts.load("/System/Library/Fonts/Supplemental/Arial Black.ttf"); cu.size=size; cu.extrude=extrude; cu.bevel_depth=bev; cu.bevel_resolution=4; cu.resolution_u=32; cu.align_x="CENTER"; cu.space_character=.93
    o=bpy.data.objects.new("b",cu); C.objects.link(o); bpy.context.view_layer.objects.active=o; o.select_set(True); bpy.ops.object.convert(target="MESH"); o=bpy.context.object; me=o.data; me.materials.clear(); [me.materials.append(m) for m in (face,edge,side)]
    for p in me.polygons: z=p.normal.z; p.material_index = 0 if z>.995 else 1 if z>.08 else 2
    o.rotation_euler=(X-math.radians(tilt),0,math.radians(turn)); o.location=loc; return o
ICE_ = [(0,"1b516c"),(.30,"2874aa"),(.485,"58b8e8"),(.50,"0a2432"),(.66,"15486a"),(.86,"2470a4"),(1,"2f8fd0")]      # the hologram, as it is on the screen: dark, middle, bright
if name in ("hero", "end"):                  # the FM-1 above the street, the hologram between the houses
    shape(16/9); world([(0,"16202c"),(.40,"2a5868"),(.58,"3a7c8c"),(.75,"1c3c54"),(1,"070c18")], AIR, .55); city(mid=4.6, gap0=5.4, first=15, haze="2f7888", hz2="63405e", glow_=.95, near=12, far=75); wet(-2.4, .05)
    sign(11.6, 13.5, 11.8, 1.35, 6, k=5); sign(-2.6, 14, 7.6, .95, 5, "ff3f7a", 4); sign(13.8, 24, 15, 1.4, 4, "39c8e0", 3); sign(-9.5, 13.5, 8.4, .8, 5, "ffab4a", 3)
    holo((6.0, 16, 4.6), 10.0, .30, dot=.0030, k=3.6)
    d = fm1(red_btn=("HOME",), down=(12, 16, 19), turn={"KNOB1": 40, "KNOB2": -30}, sc=1.5); d.rotation_euler = (math.radians(40), math.radians(6), math.radians(10)); d.location = (-2.5, 0, 1.5); d.scale = (.84,) * 3
    camera((-1.4, -18.5, 4.2), (1.2, 0, 3.6), 36); S.camera.data.dof.use_dof = True; S.camera.data.dof.focus_distance = 18; S.camera.data.dof.aperture_fstop = 1.4
    light((-10, -7, 10), 1300, 2, "cfe8ff", (-2,0,1)); TALL = 5; light((-1, 8, 9), 2600, 1.6, "9fe4f4", (-2,0,1)); light((9, 1, 6), 1700, 1.2, "ff4a34", (-1,0,1)); light((-12, 3, 4), 1200, 1.2, "39c8e0", (-3,0,1))
    if name == "end":                # the maker's letters, standing on the wet ground in the same light
        TALL = 1; fc = painted("sf",[(0,"2980c8"),(.28,"6cc4ec"),(.485,"d8f6ff"),(.50,"101c3c"),(.66,"1b4c8c"),(.86,"2980c8"),(1,"82dcf4")],1,0,2.1,metal=.5,emit=.45,rough=.06,coat=1); ed = mat("se","d8c8b0",metal=1,rough=.06); tr = painted("st",[(0,"070c14"),(.40,"2a1440"),(.72,"8a2460"),(.92,"e65a5a"),(1,"f8a070")],2,-2.2,2.2,emit=.75,rough=.5,coat=0)
        block(2.9,(9.6,5.0,-2.36),0,fc,ed,tr,2.2,.06,turn=4); sphere((10.98,2.55,-1.18),.31,led); light((10.8,.6,1.5),90,.6,"ffe4d8",(9.8,2.8,-1.4))
elif name == "top":                 # straight from above, nothing behind it
    shape(10.4/6.34); clear(); world([(0,"000000"),(1,"000000")], [(0,"101418"),(.6,"2a3440"),(.75,"c8d4e0"),(1,"40505c")], .8); fm1(pic=OPT.get("pic","scr.png"), sc=1.0); S.world; camera((0, 0, 30), (0, 0, 0), 60); S.camera.data.type = "ORTHO"; S.camera.data.ortho_scale = 10.4; S.camera.rotation_euler = (0,0,0); light((-6, 5, 9), 700, 3, "e0ecff"); light((7, -4, 8), 260, 3, "ffd0c0")
elif name in ("title", "title1"):   # COLD in the hologram's blues, NEON lit like the sign, both in the dark teal of the city: the colors are the ones of the firmware's own picture
    one = name == "title1"; shape(4.9 if one else 2.05); clear(); world([(0,"000000"),(1,"000000")], [(0,"02060a"),(.30,"0c2630"),(.47,"1f5a6c"),(.498,"040a0e"),(.503,"7fc4d8"),(.56,"2f7f96"),(.72,"123640"),(1,"061820")], 1)
    ice = painted("ice",ICE_,1,-.62,.62,metal=.4,emit=.46,rough=.12,coat=1)
    hot = painted("hotf",[(0,"d8402f"),(.30,"ec5a45"),(.485,"f88a74"),(.50,"7a1c14"),(.66,"b8321f"),(.86,"dc4634"),(1,"f06a54")],1,-.62,.62,metal=.1,emit=.95,rough=.12,coat=1)
    edge = mat("edge","5cc0e4",metal=.7,rough=.12,emit=.55,ec="58c4ec"); warm = mat("warm","f6a090",metal=.4,rough=.12,emit=.95,ec="ff9a86"); sd = mat("sd","0e2c38",metal=1,rough=.2); sr = mat("sr","3a0f0c",metal=.6,rough=.2,emit=.18,ec="d23a2c")
    solid("COLD", 1.2, (-2.6,0,.585) if not one else (-4.45,0,0), ice, edge, sd, .34, .035); solid("NEON", 1.2, (-2.15,0,-.625) if not one else (.30,0,0), hot, warm, sr, .34, .035)
    camera((-1.0,-14,-1.2) if not one else (-1,-20,-1.6), (-.02,0,-.02) if not one else (.10,0,0), 92 if not one else 76); light((-5,-7,6),260,1.5,"bfe8f4"); light((5,-6,-3),160,2,"f6998b")
elif name == "sl":                   # the maker's letters by themselves, see-through around them
    shape(1.28); clear(); world([(0,"000000"),(1,"000000")], [(0,"04090d"),(.30,"12303c"),(.47,"2f7f96"),(.498,"08121a"),(.503,"d4f2fa"),(.56,"6fbcd8"),(.72,"1d4a5a"),(1,"0b2530")], 1)
    fc = painted("sf",[(0,"2980c8"),(.28,"6cc4ec"),(.485,"d8f6ff"),(.50,"101c3c"),(.66,"1b4c8c"),(.86,"2980c8"),(1,"82dcf4")],1,0,2.68,metal=.5,emit=.40,rough=.06,coat=1); ed = mat("se","d8c8b0",metal=1,rough=.06); tr = painted("st",[(0,"070c14"),(.40,"2a1440"),(.72,"8a2460"),(.92,"e65a5a"),(1,"f8a070")],2,-3.4,3.4,emit=.8,rough=.5,coat=0)
    block(3.7,(-.30,3.4,-1.42),0,fc,ed,tr,3.4,.085); sphere((1.55,-.6,.02),.39,led); camera((1.5,-10,1.9),(-.02,0,.18),62); light((-5,-6,6),700,1); light((5,-5,1),160,2,"f6998b")
elif name.startswith("n_"):          # a number in chrome, for the lists and the steps
    shape(1.0 if len(name) < 4 else 1.35); clear(); world([(0,"000000"),(1,"000000")], [(0,"05080e"),(.30,"16384c"),(.47,"5fb8cc"),(.498,"0a1420"),(.503,"ffffff"),(.56,"9fe0f0"),(.72,"2a6f96"),(1,"08203c")], 1)
    ice = painted("ice",ICE_,1,-.62,.62,metal=.4,emit=.46,rough=.12,coat=1)
    solid(name[2:], 1.2, (-.03,0,0), ice, mat("edge","5cc0e4",metal=.7,rough=.12,emit=.55,ec="58c4ec"), mat("sr","8a2620",metal=.6,rough=.16,emit=.6,ec="e2523f"), .5, .055, al="CENTER", slope=.12); camera((-1.6,-9,-1.3),(0,0,0),150); light((-5,-7,6),700,1.5); light((5,-6,-3),300,2,"ff9a80")
elif name in ("cut", "cutr"):        # the FM-1 by itself, at an angle, nothing behind it
    shape(1.5); clear(); TALL = 5; world([(0,"000000"),(1,"000000")], AIR, .5); d = fm1(pic=OPT.get("pic","scr.png"), red_btn=("HOME",), down=(12, 16, 19), turn={"KNOB1": 40, "KNOB2": -30}, sc=1.35); s_ = -1 if name == "cut" else 1
    d.rotation_euler = (math.radians(46), math.radians(-5*s_), math.radians(-12*s_)); camera((0,-20,2.5),(0,0,.1),62); light((-8,-7,9),1700,1.5,"dfeeff"); light((0,7,7),2600,1.6,"9fe4f4"); light((9,1,4),1500,1.2,"ff4a34"); light((-11,2,3),1300,1.2,"39c8e0")
elif name == "figure":               # the hologram by herself
    shape(.5); clear(); world([(0,"000000"),(1,"000000")], NIGHT); holo((0,0,0),10,.30,dot=.0032,k=3.2); camera((0,-40,0),(0,0,-.3),103)
elif name in ("street", "wide", "tall"):   # the city with nobody in it, to lie behind words
    shape({"street": 11/8.5, "wide": 3.2, "tall": .8}[name]); world([(0,"16202c"),(.40,"2a5868"),(.58,"3a7c8c"),(.75,"1c3c54"),(1,"070c18")], AIR, .55); city(mid=1.5, gap0=5.0, first=13, haze="2f7888", hz2="63405e", glow_=.95, near=12, far=75); wet(-2.4, .05)
    sign(7.6, 12.5, 10.8, 1.25, 6, k=5); sign(-5.2, 14, 7.6, .95, 5, "ff3f7a", 4); sign(9.8, 24, 15, 1.4, 4, "39c8e0", 3); sign(-9.5, 13.5, 8.4, .8, 5, "ffab4a", 3)
    if name == "wide": holo((2.4, 17, 3.6), 9.0, .30, dot=.0030, k=3.4)
    camera((-.6, -18.5, 4.2), (.6, 0, 4.0), {"street": 26, "wide": 34, "tall": 34}[name])
elif name == "card":                 # the printed card on the ledge
    shape(16/9); TALL = 4; world([(0,"16202c"),(.40,"2a5868"),(.58,"3a7c8c"),(.75,"1c3c54"),(1,"070c18")], AIR, .55); city(mid=4.6, gap0=5.4, first=18, haze="2f7888", hz2="63405e", near=12, far=75); wet(0, .05)
    sign(7.6, 13.5, 9.8, 1.35, 6, k=5); sign(-7.6, 14, 6.6, .95, 5, "ff3f7a", 4)
    bpy.ops.wm.stl_import(filepath=OPT["stl"]); o = bpy.context.object; me = o.data; me.materials.clear(); [me.materials.append(q) for q in (mat("pla","141619",rough=.42,coat=.15), mat("wpla","eef1f4",rough=.45,emit=.12))]
    import numpy as np
    zc = np.zeros(len(me.polygons)*3); me.polygons.foreach_get("center", zc); me.polygons.foreach_set("material_index", (zc[2::3] > 2.01).astype(np.int32)); o.scale = (.05,) * 3; o.location = (-5.7, -2.2, .55); o.rotation_euler = (math.radians(34), 0, math.radians(5))
    camera((-1.0, -17, 5.4), (.35, 0, 1.75), 41); light((-8,-7,10),1500,1.6,"dfeeff"); light((9,1,5),1300,1.2,"ff4a34"); light((-10,4,5),1100,1.2,"39c8e0"); light((0,7,8),1500,1.6,"9fe4f4")
elif name.startswith("play"):        # for the film: the FM-1 with every key up, every key down, and its knobs at 24 angles; and where everything is in the picture
    import json
    from bpy_extras.object_utils import world_to_camera_view as wv
    flat_ = name == "playtop"; shape(1.5); clear(); TALL = 5; world([(0,"000000"),(1,"000000")], AIR, .5); BT = "FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+".split(); KN = "MASTER SELECT PRESETS ALGORITHM KNOB1 KNOB2 KNOB3 KNOB4".split()
    def scene_(down, btn, turn):
        [bpy.data.objects.remove(q) for q in list(bpy.data.objects)]
        d = fm1(pic="black.png", red_btn=btn, down=down, turn=turn, sc=1.35); d.rotation_euler = (math.radians(80), 0, 0); camera((0,-20,1.2),(0,0,.12),62)
        light((-8,-9,9),5200,1.5,"dfeeff"); light((6,-14,7),2600,1.5,"b8d4ee"); light((-3,-16,10),260,5,"9fc8e0"); light((0,7,7),2600,1.6,"9fe4f4"); light((9,1,4),1500,1.2,"ff4a34"); light((-11,2,3),1300,1.2,"39c8e0"); 
        for q in bpy.data.objects:
            if q.type == 'LIGHT' and q.data.energy in (5200, 2600) and q.location.y < 0: q.visible_glossy = False
        bpy.context.view_layer.update(); return d
    def shoot(n): S.render.filepath = OUT + "play/" + n + ".png"; bpy.ops.render.render(write_still=True)
    os.makedirs(OUT + "play", exist_ok=True); d = scene_((), (), {}); W_, H_ = S.render.resolution_x, S.render.resolution_y
    def at(p): q = wv(S, S.camera, d.matrix_world @ __import__("mathutils").Vector(p)); return [round(q.x * W_, 2), round((1 - q.y) * H_, 2)]
    U = lambda px: (px - 420) / 81.2; V = lambda py: (653 - py) / 81.2; T = 1.05; box = lambda x, y, w, h, z: [at((x + a * w / 2, y + b * h / 2, z)) for a, b in ((-1,1),(1,1),(1,-1),(-1,-1))]
    low = [0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26]; upx = {1:97,3:143,5:190,8:282,10:327,13:419,15:466,17:511,20:603,22:649,25:741}; J = {"size": [W_, H_], "screen": box(U(319), V(543), 150/81.2, 150/81.2, T + .078), "keys": [], "buttons": {}, "knobs": {}}
    for q in range(27): lo = q in low; J["keys"].append(box(U(74 + 46.07 * low.index(q) if lo else upx[q]), V(816 if lo else 737), 45/81.2, 81/81.2, T + .06))
    for i, n in enumerate(BT[:12]): J["buttons"][n] = box(U(482 + 51 * (i % 6)), V(577 if i < 6 else 628), 50/81.2, 50/81.2, T + .06)
    for x, n in ((91, "OCT-"), (156, "OCT+")): J["buttons"][n] = box(U(x), V(639), 58/81.2, 37/81.2, T + .06)
    for x, y, n in ((80, 488, "MASTER"), (166, 488, "SELECT"), (80, 573, "PRESETS"), (166, 573, "ALGORITHM"), (472, 488, "KNOB1"), (563, 488, "KNOB2"), (655, 488, "KNOB3"), (747, 488, "KNOB4")): J["knobs"][n] = at((U(x), V(y), T + .26))
    json.dump(J, open(OUT + "play/where.json", "w")); shoot("up")
    if OPT.get("PREVIEW"): sys.exit()
    scene_(range(27), BT, {}); shoot("down")
    ys = [q[1] for q in J["knobs"].values()]; S.render.use_border = True; S.render.use_crop_to_border = False; S.render.border_min_x = 0; S.render.border_max_x = 1; S.render.border_max_y = 1 - (min(ys) - 130) / H_; S.render.border_min_y = 1 - (max(ys) + 110) / H_
    for a in range(24): scene_((), (), {n: 140 - a * 280 / 23 for n in KN}); shoot(f"k{a:02d}")
    sys.exit()
S.render.filepath = OUT + name + ".png"; bpy.ops.render.render(write_still=True)
