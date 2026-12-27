#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""Once in every song the band closes down over a chord and opens on the next. How far down, how far up, and does a key open it at once?   python3 test/shuts.py"""
import subprocess, re, os, tempfile
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import numpy as np
from multiprocessing import Pool
N=["LAST TRAM","WET NEON","NOBODY HOME","MORNING","NIGHT MARKET","LOST SIGNAL","TOP FLOOR","AFTER CURFEW"]
subprocess.run("gcc -O2 -w -fwrapv -o build/shuts test/shuts.c -lm".split(),check=True); T=tempfile.TemporaryDirectory(); D=T.name
def aw(f): f2=f*f; r=12194**2*f2*f2/((f2+20.6**2)*np.sqrt((f2+107.7**2)*(f2+737.9**2))*(f2+12194**2)); return r*r
def run(a):
    m,s,h=a; p=f"{D}/{m}_{s}_{h}.raw"; t=subprocess.run(["build/shuts",str(m),str(s),p]+["key"]*h,capture_output=True,text=True).stdout; r=re.search(r"opens at ([\d.]+)",t)
    if not r: return m,h,0,0,0
    o=float(r[1]); x=np.fromfile(p,np.int16).reshape(-1,2).mean(1)/32768; os.remove(p); f=np.fft.rfftfreq(44100,1/44100); A=aw(np.maximum(f,1))
    def lv(a,b): X=[np.abs(np.fft.rfft(x[int(i*44100):int(i*44100)+44100]*np.hanning(44100)))**2*A for i in np.arange(a,b,.5)]; return 10*np.log10(np.mean(X,0).sum())
    return m,h,o-16,lv(2,15)-lv(o-3,o-.5),lv(o+5,o+15)-lv(o-3,o-.5)
R=Pool(11).map(run,[(m,s,h) for m in range(8) for s in (1,2,3,4) for h in (0,1)]); bad=0
for m in range(8):
    q=np.mean([r[2:] for r in R if r[:2]==(m,0)],0); k=max(r[2] for r in R if r[:2]==(m,1)); ok=q[1]>5 and q[2]>7 and k<5.2 and min(r[2] for r in R if r[0]==m)>0; bad+=not ok
    print(f"{N[m]:13s} closes in {q[0]:4.1f} s, down {q[1]:4.1f} dB, then up {q[2]:4.1f} dB; a key pressed after 5 s opens it at {k:.1f} s{'' if ok else '  WRONG'}")
print(f"shuts: {bad} wrong")
