import sys; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from pit import *
ED=[60,125,250,500,1000,2000,4000,8000,16000]
def split(x):
    """overtone levels and air level per octave in held places, dB against the ground tone"""
    t,p,c,l=yin(x,lo=140,hi=560,hop=4800,win=1440); T=[];A=[]
    for i in range(1,len(t)-2):
        if c[i]<.2 and abs(p[i]-p[i+1])<.15 and l[i]>l.max()-14:
            s=x[int(t[i]*48000):][:9600]
            if len(s)<9600: continue
            S=np.abs(np.fft.rfft(s*np.blackman(9600)))**2; f0=440*2**((p[i]-69)/12)/5; h=[S[int(f0*k)-5:int(f0*k)+6].sum() for k in range(1,13)]; T.append([10*np.log10(v/h[0]+1e-12) for v in h]); a=[]
            for lo,hi in zip(ED,ED[1:]):
                b=np.arange(lo//5,hi//5); d=np.abs((b/f0+.5)%1-.5)*f0; m=S[b[d>14]] if (d>14).sum()>4 else S[b]; a.append(10*np.log10(np.median(m)/.69*len(b)/h[0]+1e-12))
            A.append(a)
    return np.median(T,0).round(0).astype(int),np.median(A,0).round(0).astype(int)
if __name__=='__main__':
    for f in sys.argv[1:]: a,b=split(load(f)[:48000*55]); print(f[-10:],'overtones',a.tolist(),' air per octave',b.tolist())
