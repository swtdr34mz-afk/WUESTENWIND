import numpy as np, sys, glob, os
from scipy.io import wavfile
from scipy.signal import butter, sosfiltfilt, hilbert
def load(f):
    r,x=wavfile.read(f); x=x.astype(float); x=x/ (32768 if np.abs(x).max()>2 else 1); return x if x.ndim==1 else x.mean(1)
def yin(x,lo=140,hi=620,hop=240,win=1440):
    """returns t, midi, conf, level dB"""
    out=[]; T1=int(48000/hi); T2=int(48000/lo)
    for p in range(0,len(x)-win-T2,hop):
        s=x[p:p+win+T2]; a=s[:win]
        c=np.correlate(s,a,'valid')[:T2+1]; e=np.cumsum(np.r_[0,s*s]); en=e[win:win+T2+1]-e[:T2+1]
        d=en[0]+en-2*c; cm=d.copy(); cm[0]=1; cm[1:]=d[1:]*np.arange(1,T2+1)/np.maximum(np.cumsum(d[1:]),1e-12)
        k=T1+np.argmin(cm[T1:T2]); 
        for j in range(T1,T2-1):
            if cm[j]<.12 and cm[j]<cm[j+1]: k=j;break
        if 0<k<T2: q=cm[k-1]-2*cm[k]+cm[k+1]; kk=k+(.5*(cm[k-1]-cm[k+1])/q if q>1e-12 else 0)
        else: kk=k
        out.append(((p+win/2+k/2)/48000,69+12*np.log2(48000/kk/440),cm[k],10*np.log10((a*a).mean()+1e-12)))
    return np.array(out).T
if __name__=='__main__':
    R='/home/claude/ref/dud/'
    for f in sorted(glob.glob(R+'*S*.wav')):
        x=load(f); t,m,c,l=yin(x); g=c<.2; md=np.median(m[g]); 
        S=np.abs(np.fft.rfft(x*np.hanning(len(x))))**2; fr=np.fft.rfftfreq(len(x),1/48000)
        b=[10*np.log10(S[(fr>a)&(fr<b_)].sum()/S.sum()) for a,b_ in ((0,120),(5000,8000),(8000,12000),(12000,20000))]
        idx=[int(np.searchsorted(t,s)) for s in (.03,.06,.1,.15,.25,.5)]; idx=[min(i,len(l)-1) for i in idx]
        print(os.path.basename(f),f'{len(x)/48000:.1f}s med {md:.2f}  pitch', ' '.join(f'{100*(m[i]-md):+.0f}' for i in idx),' lev',' '.join(f'{l[i]-l.max():.0f}' for i in idx),f' max {l.max():.0f} end {l[-1]-l.max():.0f} std {100*m[g].std():.0f}c  low/5-8/8-12/12+',' '.join(f'{v:.0f}' for v in b))
    for f in sorted(glob.glob(R+'*P*.wav')):
        x=load(f); t,m,c,l=yin(x)
        print(os.path.basename(f), ' '.join(f'{v:.1f}' if c[i]<.25 else '-' for i,v in list(enumerate(m))[::16]))
