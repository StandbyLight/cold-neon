# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
# The headings and objects of the pages: blender -b --factory-startup -P sgi.py -- NAME WIDTH SAMPLES (go.sh with S=sgi.py). To build/box/masters, then pictures.py
import os, sys, math
exec(open(__file__.replace("sgi.py","scenes.py")).read().replace("__file__", repr(__file__)))
CH = [(0,"05080e"),(.30,"16384c"),(.47,"5fb8cc"),(.498,"0a1420"),(.503,"ffffff"),(.56,"9fe0f0"),(.72,"2a6f96"),(1,"08203c")]
def face(): return painted("ice",[(0,"8fe4f8"),(.30,"d8faff"),(.485,"ffffff"),(.50,"0c2a48"),(.66,"1f6a9c"),(.88,"5cc4e8"),(1,"d0f8ff")],1,-.62,.62,metal=.75,emit=.30,rough=.04,coat=1)
stone = granite("stone","1a2a34","0a1218","3d5a68",16)
def studio(): clear(); world([(0,"000000"),(1,"000000")], CH, 1)
def lights(): light((-5,-7,6),900,1.5,"e4f2ff"); light((5,-6,-2),320,2,"ff9a80"); light((3,4,6),700,2,"9fe4f4")
H = dict(h_play="Play along", h_effects="Effects", h_city="The city", h_buttons="Buttons and knobs", h_usb="USB and MIDI", h_sleep="Sleep and battery", h_need="What you need", h_before="Before you install", h_guides="Guides")
if name in H:                       # a section heading as a solid in chrome
    t = H[name]; n = len(t); studio(); fc = painted("hf",[(0,"4fb0e2"),(.30,"8cd8f6"),(.47,"d4f4ff"),(.50,"1b516c"),(.62,"2874aa"),(.85,"4aa8de"),(1,"82dcf4")],1,-.62,.62,metal=.55,emit=.42,rough=.05,coat=1); o = solid(t, 1.0, (0,0,0), fc, chrome, mat("sd","0c3a54",metal=1,rough=.12), .22, .026, al="LEFT", sp=1.07)
    bpy.context.view_layer.update(); xs = [(o.matrix_world @ v.co).x for v in o.data.vertices]; w = max(xs) - min(xs); m = (max(xs) + min(xs)) / 2; W_ = w + .7; shape(W_ / 1.75)
    camera((m,-30,-3.2),(m,0,.02),50); S.camera.data.type = "ORTHO"; S.camera.data.ortho_scale = W_; light((m-6,-7,6),1500,2.5,"e4f2ff"); light((m+6,-6,-3),500,3,"ff9a80")
elif name == "o_keys":              # three real keys, one pressed and lit: play along
    shape(1); studio(); k = mat("key","20262c",rough=.22,coat=1); hot = mat("hot","ff2a18",emit=5,ec="ff2412"); wh = mat("wh","e8f6ff",emit=1.4,ec="9fe4ff")
    top = bpy.data.objects.new("t", None); C.objects.link(top); rr(0,0,4.4,3.6,.4,-.5,0,stone,.09,top)
    for i, x in enumerate((-1.3,0,1.3)): z = -.22 if i == 1 else 0; rr(x,-.05,1.1,2.8,.3,-.1,.62+z,k,.13,top); rr(x,-.05,.13,1.5,.05,.60+z,.645+z,hot if i == 1 else wh,.01,top)
    top.rotation_euler = (math.radians(52),0,math.radians(-22)); camera((0,-20,1.5),(0,0,.05),95); lights()
elif name == "o_fx":                # a sound going through a ring: chrome beads bent on the way out
    shape(1); studio(); torus((0,0,0),1.35,.24,chrome,(0,X,math.radians(24))); torus((0,0,0),1.35,.09,mat("rr","ff3a24",emit=2.4,ec="ff2a18",rough=.1),(0,X,math.radians(24))).scale = (1.0,.80,.80)
    ice = mat("i","8fdcf4",metal=.9,rough=.06); P = [(-2.7+5.4*i/300, (.38 if i<150 else .38+.62*min(1,(i-150)/50))*math.sin(i*(.105 if i<150 else .24)+(0 if i<150 else -20.25))) for i in range(301)]; tube(P,.12,ice)
    camera((0,-20,2.2),(0,0,0),108); lights()
elif name == "o_city":              # a small block of the city on a stone base, the train running through
    shape(1); studio(); import random; r = random.Random(8); top = bpy.data.objects.new("t",None); C.objects.link(top); rr(0,0,4.6,3.4,.3,-.4,0,stone,.09,top); gl = mat("gl","2c6a88",metal=.85,rough=.10,coat=1); dk = mat("dk","16222c",metal=.8,rough=.18); wi = [mat("w"+c,"100c08",emit=3,ec=c) for c in ("ffd9a0","8fe0f4","ff5a40")]
    for i,(x,y,w,h) in enumerate(((-1.6,.8,.8,2.2),(-.65,1.0,.8,3.1),(.45,.9,.95,2.5),(1.55,.8,.8,3.5),(-1.7,-1.0,.7,1.0),(1.6,-1.05,.8,1.2))):
        b = box((x,y,h/2),(w,.8,h),gl if i%2 else dk,bev=.05); b.parent = top
        for a in range(int(h/.27)-1):
            for q in range(3):
                if r.random() < .5: b = box((x+(q-1)*w*.28,y-.41,.3+a*.27),(w*.17,.03,.12),r.choice(wi),bev=.004); b.parent = top
    b = box((0,-.25,.72),(4.9,.30,.07),chrome,bev=.02); b.parent = top
    for x in (-1.9,-.6,.7,2.0): b = box((x,-.25,.35),(.1,.16,.72),chrome,bev=.02); b.parent = top
    for i in range(3): b = box((-1.0+i*1.06,-.25,.97),(1.0,.30,.40),chrome,bev=.09); b.parent = top; b = box((-1.0+i*1.06,-.41,1.02),(.8,.02,.14),wi[0],bev=.004); b.parent = top
    top.rotation_euler = (0,0,math.radians(26)); top.location = (0,0,-1.45); camera((0,-20,9),(0,0,.1),104); lights()
elif name == "o_screen":            # a knob with its value drawn around it
    shape(1); studio(); top = bpy.data.objects.new("t",None); C.objects.link(top); rr(0,0,4.0,4.0,.5,-.5,0,stone,.1,top); 
    cu = bpy.data.curves.new("k","CURVE"); cu.dimensions = "2D"; cu.fill_mode = "BOTH"; sp = cu.splines.new("POLY"); sp.points.add(383); sp.use_cyclic_u = True
    for i in range(384): a = 2*math.pi*i/384; q = 1.0+.045*math.cos(a*28); sp.points[i].co = (q*math.cos(a),q*math.sin(a),0,1)
    cu.extrude = .5; cu.bevel_depth = .09; cu.bevel_resolution = 5; cu.materials.append(chrome); k = bpy.data.objects.new("k",cu); C.objects.link(k); k.location = (0,0,.6); k.parent = top
    hot = mat("hot","ff2a18",emit=4,ec="ff2412"); off = mat("off","2a5668",metal=.8,rough=.2); a = math.radians(40); b = rr(.62*math.cos(a),.62*math.sin(a),.62,.13,.05,1.17,1.24,mat("wh","ffffff",emit=1.6),.012,top); b.rotation_euler = (0,0,a)
    for i in range(23): a = math.radians(225-270*i/22); b = rr(1.52*math.cos(a),1.52*math.sin(a),.26,.10,.03,-.02,.09,hot if i <= 15 else off,.015,top); b.rotation_euler = (0,0,a)
    top.rotation_euler = (math.radians(44),0,math.radians(-14)); top.location = (0,0,-.25); camera((0,-20,1.5),(0,0,.02),98); lights()
elif name == "o_plug":              # a MIDI plug, five pins
    shape(1); studio(); top = bpy.data.objects.new("t",None); C.objects.link(top); dk = mat("dk","1b242b",rough=.25,coat=1); gold2 = mat("g2","ffd070",metal=1,rough=.12)
    def P(o): o.parent = top; return o
    P(cyl((0,0,-1.5),.92,2.0,dk,bev=.12)); [P(torus((0,0,-2.2+i*.28),.93,.05,chrome)) for i in range(5)]; P(cyl((0,0,-.1),1.02,.9,chrome,bev=.06)); P(torus((0,0,.62),.86,.09,chrome)); P(cyl((0,0,.30),.84,.5,chrome,bev=.02)); P(cyl((0,0,.40),.74,.4,dk,bev=.02)); P(cyl((0,0,-3.1),.26,1.6,dk,bev=.02))
    for a in (0,45,90,135,180): a = math.radians(a); P(cyl((.46*math.cos(a),.46*math.sin(a),.82),.075,.6,gold2,bev=.03))
    top.rotation_euler = (math.radians(52),math.radians(-34),0); top.location = (-.45,0,.95); camera((0,-20,1.5),(0,0,0),112); lights()
elif name == "o_moon":              # the sleep timer: a crescent cut from chrome
    shape(1); studio(); cu = bpy.data.curves.new("m","CURVE"); cu.dimensions = "2D"; cu.fill_mode = "BOTH"; sp = cu.splines.new("POLY"); R, r2, d = 1.9, 1.55, .85; ax = (d*d+R*R-r2*r2)/(2*d); t1 = math.acos(ax/R); t2 = math.acos((ax-d)/r2); n = 160
    P = [(R*math.cos(t1+(2*math.pi-2*t1)*i/n),R*math.sin(t1+(2*math.pi-2*t1)*i/n)) for i in range(n+1)] + [(d+r2*math.cos(-t2-(2*math.pi-2*t2)*i/n),r2*math.sin(-t2-(2*math.pi-2*t2)*i/n)) for i in range(1,n)]
    sp.points.add(len(P)-1); sp.use_cyclic_u = True
    for q, p in zip(sp.points, P): q.co = (*p,0,1)
    cu.extrude = .22; cu.bevel_depth = .13; cu.bevel_resolution = 8; cu.materials.append(chrome); o = bpy.data.objects.new("m",cu); C.objects.link(o); o.rotation_euler = (math.radians(78),math.radians(18),math.radians(24)); o.location = (.1,0,0)
    camera((0,-20,1.0),(0,0,0),112); lights()
elif name == "stone":               # the page's material: seamless enough, plain, lit from above
    S.render.image_settings.color_mode = "RGB"; world([(0,"000000"),(1,"000000")], CH, .35); bpy.ops.mesh.primitive_plane_add(size=8); o = bpy.context.object; o.data.materials.append(granite("g","16242d","0c161d","2a414d",9)); camera((0,0,10),(0,0,0),50); S.camera.rotation_euler = (0,0,0); S.camera.data.type = "ORTHO"; S.camera.data.ortho_scale = 6; light((0,0,9),500,9,"dfeeff")
S.render.filepath = OUT + name + ".png"; bpy.ops.render.render(write_still=True)
