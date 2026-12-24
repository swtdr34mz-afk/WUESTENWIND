"""what goes on inside a held tone: how every overtone moves, at which speed, together or alone; pitch; how a tone speaks. Usage: inner.py FILE.."""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from pit import *
BD=((.8,3),(3,8),(8,20),(20,45))
def tracks(s,f0,n=10,bw=48):
    t=np.arange(len(s))/48000; so=butter(3,bw,fs=48000,output='sos'); z=[]
    b=s*np.exp(-2j*np.pi*f0*t); b=sosfiltfilt(so,b.real)+1j*sosfiltfilt(so,b.imag); ph=np.unwrap(np.angle(b)); fr=np.gradient(ph)*48000/2/np.pi
    for k in range(1,n+1): c=s*np.exp(-1j*(2*np.pi*f0*k*t+k*ph)); c=sosfiltfilt(so,c.real)+1j*sosfiltfilt(so,c.imag); z.append(np.abs(c)[::240])
    return 20*np.log10(np.array(z)+1e-7),1200*np.log2(np.clip(1+fr[::240]/f0,.5,2))
def bands(x): return [sosfiltfilt(butter(2,b,'band',fs=200,output='sos'),x).std() for b in BD]
def held(x,least=.8):
    t,p,c,l=yin(x,lo=150,hi=900,hop=960,win=1440); ok=(c<.2)&(l>l.max()-22); i=0; o=[]
    while i<len(t):
        j=i
        while j<len(t) and ok[j] and abs(p[j]-np.median(p[i:j+1]))<.55: j+=1
        if (j-i)*.02>least: o.append((t[i]+.12,t[j-1]-.08,np.median(p[i:j])))
        i=max(j,i+1)
    return o
def look(f):
    x=load(f)[:48000*100]; H=[];P=[];C=[];N=0
    for a,b,p in held(x):
        s=x[int(a*48000):int(b*48000)]; f0=440*2**((p-69)/12)
        if len(s)<24000: continue
        z,c=tracks(s,f0); z=z[:,8:-8]; c=c[8:-8]; H.append([bands(q) for q in z]); P.append(bands(c)); d=[sosfiltfilt(butter(2,(1,12),'band',fs=200,output='sos'),q) for q in z]; C.append([np.corrcoef(d[0],q)[0,1] for q in d]+[np.corrcoef(d[2],d[3])[0,1]]); N+=1
    H=np.median(H,0); print('==',os.path.basename(f),'held tones',N)
    for i,b in enumerate(BD): print(f'  {b[0]:>4}-{b[1]:<3} Hz: overtones 1-10 move dB',H[:,i].round(1).tolist(),' pitch cents',np.median(P,0)[i].round(1))
    print('  with the ground tone (corr 1-10), 3 with 4:',np.median(C,0).round(2).tolist())
def speaks(f):
    """how a tone after silence speaks: when each overtone stands (-6 dB of its later level), seconds after the first sound"""
    x=load(f)[:48000*100]; e=np.sqrt(np.convolve(x*x,np.ones(960)/960,'same'))[::48]; e=20*np.log10(e+1e-7); top=np.percentile(e,95); o=[]
    for a,b,p in held(x,.45):
        i=int((a-.12)*1000)
        if i<200 or e[i-180:i-100].mean()>top-24: continue
        f0=440*2**((p-69)/12); s=x[(i-150)*48:(i+450)*48]; z,c=tracks(s,f0,6,90); r=np.median(z[:,70:110],1); z0=z[:,:70]; o.append([next((k for k in range(70) if (z0[q,k:k+3]>r[q]-6).all()),70)*5 for q in range(6)]+[c[next((k for k in range(70) if z0[0,k]>r[0]-10),20)]])
    o=np.array(o); 
    if len(o): o[:,:6]-=o[:,:6].min(1)[:,None]; print('  speaks, ms after the first overtone (1-6), median',np.median(o[:,:6],0).tolist(),'spread',o[:,:6].std(0).round().tolist(),'pitch then, cents',np.median(o[:,6]).round(),'n',len(o))
if __name__=='__main__':
    for f in sys.argv[1:]: look(f); speaks(f)
