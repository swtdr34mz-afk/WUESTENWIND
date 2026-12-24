from pit import *
from scipy.signal import butter,sosfiltfilt,find_peaks
from scipy.ndimage import gaussian_filter1d as gau, median_filter
def ana(f,tmax=60):
    x=load(f)[:48000*tmax]; t,p,c,l=yin(x,lo=100,hi=560,hop=240,win=1200); ok=c<.2; p=np.where(ok,p,np.nan); p[ok]=median_filter(p[ok],7)
    bnd=[(250,560),(560,1100),(1100,2200),(2200,4500),(4500,9000)]; E=[]
    for lo,hi in bnd:
        y=sosfiltfilt(butter(4,(lo,hi),'band',fs=48000,output='sos'),x); e=np.convolve(y*y,np.ones(1200)/1200,'same'); E.append(10*np.log10(e[(t*48000).astype(int).clip(0,len(x)-1)]+1e-13))
    # notes: runs near a constant 60 ms-smoothed pitch
    P=np.interp(t,t[ok],p[ok]); sm=gau(P,8); i=0; notes=[]
    st=0
    for i in range(1,len(t)):
        if abs(sm[i]-np.median(sm[st:i]))>.62 or i==len(t)-1:
            if t[i]-t[st]>.12: notes.append((st,i)); 
            st=i
    return t,P,l,np.array(E),notes,x
if __name__=='__main__':
    for f in sys.argv[1:]:
        t,P,l,E,N,x=ana(f); print(f)
        for a,b in N:
            d=t[b-1]-t[a]; q=P[a:b]; o=''
            if d>.7:
                s=slice(a+20,b-10); v=P[s]-gau(P[s],30); lv=l[s]-gau(l[s],30); F=np.abs(np.fft.rfft(v*np.hanning(len(v)),2048)); fr=np.fft.rfftfreq(2048,.005); w=(fr>3)&(fr<9); h=len(v)//2
                cc=max(np.corrcoef(v[10+k:-10],lv[10:-10-k])[0,1] if k else np.corrcoef(v[10:-10],lv[10:-10])[0,1] for k in range(0,1)); o=f' vib {fr[w][np.argmax(F[w])]:.1f}Hz {141*v[:h].std():.0f}>{141*v[h:].std():.0f}c  lev-trem {1.41*lv.std():.1f}dB corr {cc:+.1f}'
            n=b-a; c3=[(E[1:,a+int(n*u):a+max(int(n*u)+1,int(n*w))].mean(1)-E[0,a+int(n*u):a+max(int(n*u)+1,int(n*w))].mean()).round(0).astype(int).tolist() for u,w in ((.1,.35),(.4,.65),(.7,.95))] if d>.5 else ''
            dip=l[max(0,a-12):a+12].min()-np.median(l[max(0,a-30):a+30])
            print(f' {t[a]:5.2f} {d:4.2f}s {np.median(q):5.2f} lev {l[a+n//5]:.0f} {l[a+n//2]:.0f} {l[a+n*4//5]:.0f} dip {dip:.1f}{o}  col {c3}')
