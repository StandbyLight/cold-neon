# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
import sys, os, re, numpy as np
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../"); os.chdir(R); sys.path.insert(0,"art"); src=open("art/far.py").read()
# only what makes the points; not what writes them
i=re.search(r"\n(if __name__|open\(|def (pack|out|write|quant))",src); print("cut at", i and src[i.start():i.start()+80].replace("\n"," "))
g={"__file__":R+"art/far.py","__name__":"x"}; code=src[:i.start()] if i else src; exec(compile(code,"far","exec"),g)
d=np.load("assets/figure_src.npz",allow_pickle=False); g["head"](d["positions"].astype(float),d["surface_normals"].astype(float),d["brightness"].astype(float),d["regions"])
P,J=g["pts"],g["JOINT"]; H,CH,SK,TL,SL,TR,SR,UL,FL,UR,FR=range(11); W=np.array(g["WAIST"],float)
def rx(a): c,s=np.cos(a),np.sin(a); return np.array([[1,0,0],[0,c,-s],[0,s,c]])
def rz(a): c,s=np.cos(a),np.sin(a); return np.array([[c,-s,0],[s,c,0],[0,0,1]])
def ry(a): c,s=np.cos(a),np.sin(a); return np.array([[c,0,s],[0,1,0],[-s,0,c]])
pose={H:ry(.35)@rx(.16),CH:ry(.12)@rz(.03),SK:rz(0),UL:rz(-.16)@rx(.05),FL:rx(-.35),UR:rz(.14)@rx(-.05),FR:rx(-.25),TL:rx(-.03),SL:rx(.02),TR:rx(.05),SR:rx(.04)}
par={H:CH,CH:None,SK:None,UL:CH,FL:UL,UR:CH,FR:UR,TL:None,SL:TL,TR:None,SR:TR}
def fr(k):
    if par[k] is None: b,M=W,np.eye(3)
    else: b,M=fr(par[k])
    o=np.array(J[k],float) if k in J else np.zeros(3); return b+M@o,M@pose[k]
out=[]
for k in range(11):
    if not P[k]: print("empty",k); continue
    a=np.array(P[k],float); b,M=fr(k); q=(M@a[:,:3].T).T+b; n=np.stack([a[:,3],np.zeros(len(a)),a[:,4]],1); n=(M@n.T).T; out.append(np.column_stack([q,n,a[:,5],a[:,6],np.full(len(a),k)])); print(k,len(a),q.min(0).round(2),q.max(0).round(2))
np.save(R+"art/box/figure.npy",np.concatenate(out).astype(np.float32)); print(np.unique(np.concatenate(out)[:,7],return_counts=True))
