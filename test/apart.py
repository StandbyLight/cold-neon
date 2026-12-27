#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""Do the eight songs differ, and are they still from one city? Four takes of each: the tone as the ear weighs it, how many notes begin, how much it swells and empties, where its middle is. One take of a song is about 0.8 from another take of the same song.
Two songs are at least 1.4 apart. And at most 4.5: Top Floor and After Curfew, which always belonged together, are 4.3.   python3 test/apart.py"""
import subprocess, tempfile, os
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); os.makedirs("build", exist_ok=True)
import numpy as np
N=["LAST TRAM","WET NEON","NOBODY HOME","MORNING","NIGHT MARKET","LOST SIGNAL","TOP FLOOR","AFTER CURFEW"]; SEEDS=range(1,5)
def aw(f): f2=f*f; r=12194**2*f2*f2/((f2+20.6**2)*np.sqrt((f2+107.7**2)*(f2+737.9**2))*(f2+12194**2)); return r*r
def feat(p):
    x=np.fromfile(p,np.int16).reshape(-1,2).astype(float)/32768; m=x.mean(1); W=4096; H=1024
    n=(len(m)-W)//H; w=np.hanning(W); S=np.empty((n,W//2+1))
    for i in range(0,n,256): k=np.arange(i,min(n,i+256)); S[k]=np.abs(np.fft.rfft(np.stack([m[j*H:j*H+W] for j in k])*w,axis=1))**2
    f=np.fft.rfftfreq(W,1/44100); A=aw(np.maximum(f,1)); S=S*A; e=[S[:,(f>=60*2**(k/2))&(f<60*2**((k+1)/2))].sum(1) for k in range(14)]; B=np.stack(e,1)+1e-9
    sp=10*np.log10(B.mean(0)); L=10*np.log10(B.sum(1)); sp-=10*np.log10(B.sum(1).mean()); sp=np.maximum(sp,-32)
    lf=np.log(B[:, 3:]+1e-4*B.mean()); fl=np.maximum(0,lf[2:]-lf[:-2]).mean(1); th=np.median(fl)+.22; on=((fl[1:-1]>th)&(fl[1:-1]>=fl[:-2])&(fl[1:-1]>fl[2:])).sum()/(n*H/44100)*10
    c=(S*f).sum(1)/S.sum(1); return np.r_[sp, on, np.percentile(L,90)-np.percentile(L,10), np.log2(np.median(c)), 10*np.log10((x**2).mean()), 10*np.log10(B.sum(1).mean())]
from multiprocessing import Pool
subprocess.run("gcc -O2 -w -fwrapv -o build/apart test/apart.c -lm".split(), check=True)
T=tempfile.TemporaryDirectory(); D=T.name
def take(a): p=f"{D}/{a[0]}_{a[1]}.raw"; subprocess.run(["build/apart",str(a[0]),str(a[1]),p,"100"],check=True); v=feat(p); os.remove(p); return v
F=np.array(Pool(12).map(take,[(m,s) for m in range(8) for s in SEEDS])).reshape(8,len(SEEDS),-1)
X=F.mean(1); 
for m in range(8): print(f"{N[m]:13s} {X[m,-2]:6.1f} dB  heard {X[m,-1]:5.1f}  notes {X[m,14]:4.1f}/10 s  swell {X[m,15]:4.1f} dB  centre {2**X[m,16]:5.0f} Hz")
def d(a,b): return np.sqrt((((a[:14]-b[:14])**2).mean()/9 + ((a[14]-b[14])/4)**2 + ((a[15]-b[15])/4)**2 + ((a[16]-b[16])/.4)**2))
self_=np.mean([d(F[m,i],F[m,j]) for m in range(8) for i in range(len(SEEDS)) for j in range(i)]); print("one song against itself, another take: %.2f"%self_)
for m in range(8): print(f"{N[m]:13s}"+"".join(f"{d(X[m],X[b]):5.1f}" for b in range(m)))
print("nearest:", " ".join(f"{N[m]} {min(d(X[m],X[b]) for b in range(8) if b!=m):.1f}" for m in range(8)))
P=[d(X[m],X[b]) for m in range(8) for b in range(m)]; print(f"nearest two {min(P):.2f}, furthest two {max(P):.2f}"); print(f"apart: {sum(p<1.4 or p>4.5 for p in P)} wrong")
