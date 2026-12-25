"""still, long tones: in tune at every key, size and rate? and how even is the loudness"""
from live import *
def cents(x,k,sr):
    T=sr/(440*2**((k-69)/12)); n=8*int(T)*4; y=x[-n-int(12*T)-9:]; best=(-1,0); K=8
    for l in np.arange(K*T*.985,K*T*1.015,.25):
        i=int(l); f=l-i; a=y[:n]; b=y[i:i+n]*(1-f)+y[i+1:i+n+1]*f; c=(a*b).sum()/np.sqrt((a*a).sum()*(b*b).sum()+1e-20)
        if c>best[0]: best=(c,l)
    return 1200*np.log2(K*T/best[1])
if __name__=='__main__':
    for sr in (44100,48000,96000):
        for inst,(a,b) in enumerate(((52,92),(45,82),(36,74))):
            w=[];lv=[]
            for k in range(a,b,1 if sr==48000 else 5): x=render([(.05,'on',k,.8)],1.3,sr=sr,room=0,raw=1,inst=inst,life=0,vib=0,air=0,wood=0)[:,0]; w.append(cents(x,k,sr)); lv.append(20*np.log10(x[-sr//2:].std()+1e-9))
            print(sr,inst,'worst cents',np.abs(w).max().round(1),'median',np.median(np.abs(w)).round(1),'level',np.round([min(lv),np.median(lv),max(lv)],1))
