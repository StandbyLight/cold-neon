import numpy as np
from PIL import Image
d=np.load("assets/figure_src.npz",allow_pickle=True); print({k:(d[k].shape,str(d[k].dtype)) for k in d.files})
g=lambda *k: next(d[x] for x in k if x in d.files)
px,py,pz=[np.asarray(g(k),float) for k in ("px","py","pz")] if "px" in d.files else np.asarray(g("positions","pos"),float).T[:3]
reg=np.asarray(g("regions"));bone=np.asarray(g("primary_bones"))
m=py<-0.12
for r in np.unique(reg): 
    k=(reg==r)&m; print("region",r,k.sum(), [tuple(np.round((a[k].min(),a[k].max()),3)) for a in (px,py,pz)] if k.any() else "")
ims=[]
for a in (0,45,90,180):
    t=np.radians(a); X=px*np.cos(t)+pz*np.sin(t)
    im=np.zeros((240,240,3))
    col={}
    for r in np.unique(reg):
        k=(reg==r)&m; c=np.array([[1,.7,.4],[.4,.5,1],[.3,1,.3],[1,.3,.3],[1,0,1],[1,.8,.5],[0,1,1],[1,1,0],[.5,.5,.5],[.3,.3,1],[1,1,1],[.6,.2,.8],[.2,.7,.5]][int(r)%13])
        u=(120+X[k]*400).astype(int);v=(240+(py[k]+0.13)*400).astype(int);o=(u>=0)&(u<240)&(v>=0)&(v<240)
        np.add.at(im,(v[o],u[o]),c*.5)
    ims.append(np.clip(im,0,1))
Image.fromarray((np.hstack(ims)*255).astype("uint8")).resize((1920,480),0).save("build/look.png")
