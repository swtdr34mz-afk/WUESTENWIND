"""the ney's colour, measured on real recorded tones (played through the approved colour of round 5), as a table for the player of PUSTEKUCHEN:
per key, soft and loud: 48 overtones in dB, and their phases. Writes dsp/measured.inc. Run it in a checkout of commit 28d3219 (engine 3, the recorded tones); /tmp/neytab.npy then goes into dsp/measured.inc"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))+'/..')
from live import *
KEYS=[57,60,62,64,67,69,72,74,76,79,81,84,86,88]; NH=48; out=[]
def harm(x,f0):
    n=int(round(48000/f0*40)); w=np.blackman(n); hs=[]; 
    for s in range(0,len(x)-n,n//2):
        t=np.arange(n)/48000; seg=x[s:s+n]*w; # find the exact pitch near f0
        S=np.fft.rfft(seg,1<<17); f=np.arange(len(S))*48000/(1<<17); m=(f>f0*.94)&(f<f0*1.06); a=np.abs(S); f1=f[m][np.argmax(a[m])]
        hs.append([a[(f>f1*k-20)&(f<f1*k+20)].max() if f1*k<21000 else 1e-9 for k in range(1,NH+1)])
    return np.median(np.array(hs),0)
for k in KEYS:
    row=[]
    for v in (.35,1.):
        ev=[]; 
        for i in range(5): ev+=[(i*3.5+.1,'on',k,v),(i*3.5+3.1,'off',k,0)]
        x=render(ev,17.6,room=0,raw=1,air=0,wood=0,life=0,vib=0)[:,0]; h=np.median([harm(x[int((i*3.5+1)*48000):int((i*3.5+3)*48000)],440*2**((k-69)/12)) for i in range(5)],0); l=20*np.log10(h+1e-12); l-=10*np.log10((10**(l/10)).sum()); row.append(np.maximum(l,-95))
    out.append((k,row)); print(k,[int(round(v)) for v in row[0][:10]],[int(round(v)) for v in row[1][:10]],flush=True)
np.save('/tmp/neytab.npy',np.array([r for _,r in out]))
