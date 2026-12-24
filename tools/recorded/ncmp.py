import sys; sys.path.insert(0,'/tmp/td')
from pit import *; import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
def gap(x):   # tone against what lies between the overtones, in held places
    t,p,c,l=yin(x,lo=140,hi=560,hop=4800,win=1440); o=[]
    for i in range(1,len(t)-2):
        if c[i]<.1 and abs(p[i]-p[i+1])<.12 and l[i]>l.max()-18:
            q=int(t[i]*48000); s=x[q:q+9600]
            if len(s)<9600: continue
            S=np.abs(np.fft.rfft(s*np.blackman(9600)))**2; f0=440*2**((p[i]-69)/12)/5; r=[]
            for lo,hi in ((3,5),(6,9),(10,14)): r.append(np.mean([10*np.log10(S[int(f0*h)-4:int(f0*h)+5].max()/(np.median(S[int(f0*(h+.5))-6:int(f0*(h+.5))+7])+1e-15)) for h in range(lo,hi+1)]))
            o.append(r)
    return np.median(o,0).round(1)
for f in ('w1','n1','n2'): print(f,'tone over air, overtones 3-5 / 6-9 / 10-14 (dB)',gap(load(f'/tmp/td/{f}.wav')[:48000*50]))
fig,ax=plt.subplots(2,1,figsize=(18,10))
for a,z in ((ax[0],'w1'),(ax[1],'n1')): a.specgram(load(f'/tmp/td/{z}.wav')+1e-9,NFFT=4096,Fs=48000,noverlap=3072,cmap='magma',vmin=-150,vmax=-45); a.set_ylim(50,8000); a.set_title(z)
plt.tight_layout(); plt.savefig('/tmp/td/ours.png',dpi=65)
x=load('/tmp/td/w1.wav'); h=np.abs(np.diff(x,3)); e=np.convolve(h,np.ones(2400)/2400,'same'); k=np.where(h>14*e+1e-4)[0]; print('clicks',np.unique((k/4800).astype(int)/10))
