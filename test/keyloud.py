"""how loud the eight sounds of the keys are to an ear: python3 test/keyloud.py build/keyloud.raw
K-weighted (ITU-R BS.1770: the ear's own filter), the loudest 125 ms (a tap is that short) and the loudest 400 ms"""
import sys, numpy as np
from scipy.signal import lfilter
FS=44100; CTL=689; BLK=64
def k(x):
    # BS.1770 filters for 44.1 kHz (pyloudnorm's formulas)
    import math
    def shelf(G,Q,fc):
        A=10**(G/40); w=2*math.pi*fc/FS; a=math.sin(w)/(2*Q); c=math.cos(w); s=2*math.sqrt(A)*a
        b=[A*((A+1)+(A-1)*c+s),-2*A*((A-1)+(A+1)*c),A*((A+1)+(A-1)*c-s)]; d=[(A+1)-(A-1)*c+s,2*((A-1)-(A+1)*c),(A+1)-(A-1)*c-s]; return b,d
    def hp(Q,fc):
        w=2*math.pi*fc/FS; a=math.sin(w)/(2*Q); c=math.cos(w); return [(1+c)/2,-(1+c),(1+c)/2],[1+a,-2*c,1-a]
    for b,d in (shelf(4.0,1/math.sqrt(2),1500.0),hp(0.5,38.0)): x=lfilter(np.array(b)/d[0],np.array(d)/d[0],x,axis=0)
    return x
NAMES=["BRASS","GLASS","SOFT HUM","ELECTRIC PIANO","CHOIR","BAMBOO","PLUCKED STRING","REED"]
HOLD=[60,120,250,600,2000]; N=CTL*5*BLK
raw=np.fromfile(sys.argv[1],"<i2").reshape(8,3,2,5,N,2)/32768.
def loud(x,ms):
    y=(k(x)**2).sum(1); w=int(FS*ms/1000); c=np.concatenate([[0],np.cumsum(y)]); m=(c[w:]-c[:-w])/w; return -0.691+10*np.log10(m.max()+1e-12)
R=np.zeros((8,5,2)); T=np.zeros((8,3,2,5))
for i in range(8):
    for h in range(5):
        a=np.array([[ [loud(raw[i,o,n,h],125),loud(raw[i,o,n,h],400)] for n in range(2)] for o in range(3)]); T[i,:,:,h]=a[:,:,0]; R[i,h]=a.mean((0,1))
for q,name in ((0,"the loudest 125 ms"),(1,"the loudest 400 ms")):
    print(f"\n{name}, LUFS, mean of six notes (G2 .. G5); in brackets: beside the middle of the eight")
    print(f"{'':15s}"+"".join(f"{'held %d ms'%h:>17s}" for h in HOLD)); med=np.median(R[:,:,q],0)
    for i in range(8): print(f"{NAMES[i]:15s}"+"".join(f"{R[i,h,q]:8.1f} ({R[i,h,q]-med[h]:+5.1f})" for h in range(5)))
    print("softest to loudest "+"".join(f"{np.ptp(R[:,h,q]):13.1f} dB" for h in range(5)))
print("\nby pitch, held 2000 ms, loudest 125 ms: G2 G3 | G3 G4 | G4 G5")
for i in range(8): print(f"{NAMES[i]:15s}"+" ".join(f"{T[i,o,n,4]:6.1f}" for o in range(3) for n in range(2)))
print("\na tap of 120 ms beside the same note held 2 s"); 
for i in range(8): print(f"{NAMES[i]:15s}{(T[i,:,:,1]-T[i,:,:,4]).mean():6.1f} dB")
