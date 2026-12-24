import sys; sys.path.insert(0,'/tmp/td')
from pit import *
from scipy.signal import butter,sosfiltfilt,hilbert
from scipy.ndimage import gaussian_filter1d as gau, median_filter
def env(x,lo,hi,w=240):
    y=sosfiltfilt(butter(3,(lo,hi),'band',fs=48000,output='sos'),x); return 10*np.log10(np.convolve(y*y,np.ones(w)/w,'same')+1e-13)[::48]
def trans(f,show=8):
    x=load(f)[:48000*58]; y=sosfiltfilt(butter(3,(170,470),'band',fs=48000,output='sos'),x); a=hilbert(y); f_=np.diff(np.unwrap(np.angle(a)))*48000/2/np.pi; m=69+12*np.log2(np.clip(f_,120,700)/440); m=gau(median_filter(m[::48],9),2); n=len(m)
    L=env(x,170,470); M=env(x,500,2000); H=env(x,2500,7000); out=[]; i=80
    while i<n-90:
        b=np.median(m[i-60:i-25]); c=np.median(m[i+25:i+60]); d=c-b
        if abs(d)>.75 and abs(d)<8 and m[i-60:i-25].std()<.33 and m[i+25:i+60].std()<.4 and abs(m[i]-(b+c)/2)<abs(d)*.25 and L[i-60:i+60].min()>L.max()-24:
            s=(m[i-60:i+60]-b)/d; k=60; j0=k
            while j0>0 and s[j0]>.12: j0-=1
            j1=k
            while j1<119 and s[j1]<.88: j1+=1
            ref=lambda e:(np.median(e[i-60:i-30])+np.median(e[i+35:i+60]))/2
            over=max(0,(s[j1:min(119,j1+25)].max()-1))*abs(d)*100
            out.append((i/1000,b,d,j1-j0,*[e[i-25:i+25].min()-ref(e) for e in (L,M,H)],H[i-25:i+25].max()-ref(H),over)); i+=60
        else: i+=1
    o=np.array(out); 
    if len(o)==0: print(f,'none'); return o
    print(f"{f[-10:]:>10} n={len(o)} glide ms 10-90 [q25 med q75] {np.percentile(o[:,3],[25,50,75]).round()} dip ground {np.median(o[:,4]):.1f} ({np.percentile(o[:,4],15):.0f}) mid {np.median(o[:,5]):.1f} air dip {np.median(o[:,6]):.1f} air peak {np.median(o[:,7]):+.1f} (85%: {np.percentile(o[:,7],85):+.0f}) overshoot c {np.median(o[:,8]):.0f}")
    return o
if __name__=='__main__':
    for f in sys.argv[1:]:
        o=trans(f)
        if len(sys.argv)<4: print('\n'.join(' '.join(f'{v:.1f}' for v in r) for r in o))
