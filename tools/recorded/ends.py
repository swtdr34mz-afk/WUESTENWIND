import sys; sys.path.insert(0,'/tmp/td')
from pit import *
from scipy.ndimage import median_filter, gaussian_filter1d as g1
for f in sys.argv[1:]:
    x=load(f)[:48000*58]; t,p,c,l=yin(x,lo=110,hi=700,hop=240,win=1200); ok=c<.3; P=np.interp(t,t[ok],median_filter(p[ok],5)); sm=g1(P,3); print('==',f)
    # held tones: how far and when the pitch breaks out
    i=0
    while i<len(t)-60:
        j=i
        while j<len(t)-1 and abs(sm[j+1]-np.median(sm[i:j+1][-200:]))<.75: j+=1
        if t[j]-t[i]>.75 and l[i:j].mean()>l.max()-26 and ok[i:j].mean()>.7:
            q=sm[i:j]; b=np.median(q); ev=[]; k=8
            while k<len(q)-3:
                if abs(q[k]-b)>.22:
                    a=k
                    while k<len(q)-1 and abs(q[k]-b)>.12: k+=1
                    s=q[a:k+1]-b; ev.append(f'{(a)/len(q):.2f}:{100*s[np.argmax(abs(s))]:+.0f}c/{(k-a)*5}ms')
                k+=1
            nx=sm[min(len(sm)-1,j+12)]-b; tail=q[-10:]-b
            print(f'{t[i]:6.2f} {t[j]-t[i]:.2f}s key {b:.2f} then {nx:+.1f} dl {l[min(len(l)-1,j+20)]-l[max(0,j-30)]:+.0f} | '+' '.join(ev[:9]))
        i=max(j+1,i+1)
