import sys, numpy as np
from scipy.signal import butter, sosfilt
FS=44100; sos=butter(4,7000,"hp",fs=FS,output="sos")
for f in sys.argv[1:]:
    m=np.fromfile(f,"<i2").reshape(-1,2).mean(1)/32768; h=np.abs(sosfilt(sos,m)); b=h[:len(h)//441*441].reshape(-1,441).max(1)
    med=np.array([np.median(b[max(0,i-20):i+21]) for i in range(len(b))]); r=b/(med+2e-4); k=np.argsort(r)[::-1]; out=[]
    for i in k:
        if all(abs(i-j)>30 for j,_ in out): out.append((i,r[i]))
        if len(out)==6: break
    print(f, "sharpest moments above 7 kHz: ", ", ".join(f"{i/100:.2f}s x{q:.0f} ({b[i]:.4f})" for i,q in out))
