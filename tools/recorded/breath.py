"""WUESTENWIND: recorded ney tones moved by a player. One breath = one pitch curve and one strength curve; every new recording enters in step with the sounding wave."""
import numpy as np, glob, os, ctypes as C, subprocess
from scipy.ndimage import median_filter, uniform_filter1d, gaussian_filter1d
from scipy.signal import firwin, fftconvolve
from pit import load, yin
SR=48000
def gau(x,s):
    if s<40: return gaussian_filter1d(x,s)
    w=max(3,int(s*2)|1); y=x
    for _ in range(3): y=uniform_filter1d(y,w)
    return y
R=os.environ.get('NEY_REF','/home/claude/ref/ney0/')
def smo(u): u=np.clip(u,0,1); return u*u*(3-2*u)
def cub(x,p):
    i=np.clip(p.astype(int),1,len(x)-3); f=p-i; f=f[:,None] if x.ndim>1 else f; a,b,c,d=x[i-1],x[i],x[i+1],x[i+2]; return b+.5*f*(c-a+f*(2*a-5*b+4*c-d+f*(3*(b-c)+d-a)))
OCT=np.array([200,350,600,1000,1700,2800,4500,7500.])
def colour(x):
    S=np.abs(np.fft.rfft(x*np.hanning(len(x))))**2; f=np.fft.rfftfreq(len(x),1/SR); return np.array([10*np.log10(S[(f>o/1.33)&(f<=o*1.33)].sum()/S.sum()+1e-9) for o in OCT])
def prep(f):
    k=int(os.path.basename(f)[:2]); x=load(f)
    if k>70: x=np.interp(np.arange(0,len(x)-1,.5),np.arange(len(x)),x); k-=12        # half speed = a tube of twice the length: a deep ney
    t,m,c,l=yin(x); n=len(x)
    ok=(c<.32)&(np.abs(m-k)<.9); l_=l
    good=np.where(ok&(l>l.max()-14))[0]; a,b=t[good[0]],t[good[-1]]
    m2=np.interp(t,t[ok],m[ok]); m2=gau(median_filter(m2,5),2); s=np.arange(n)/SR; M=np.interp(s,t,m2); a=max(a,.02); b=min(b,n/SR-.03)
    lev=gau((x**2),.012*SR)**.5; slow=gau(lev,.11*SR); x=x/np.maximum(slow,slow.max()*.05)**.65       # the slow swell belongs to the player, the quick life stays
    i0,i1=int(a*SR),int(b*SR); x=x[i0:i1]; M=M[i0:i1]
    rate=2**((M-k)/12); pos=np.cumsum(rate)/1.0; pos-=pos[0]; N=int(pos[-1]); inv=np.interp(np.arange(N),pos,np.arange(len(pos)))  # flat pitch, exactly k
    y=cub(x,inv); dev=np.interp(inv,np.arange(len(M)),M)-k; dev-=gau(dev,.5*SR)                      # his own trembling, kept beside it
    per=SR/(440*2**((k-69)/12)); nn=np.arange(len(y)); H=0*y; W=0       # tone and air apart: what repeats from wave to wave is the reed, the rest is air
    for j in range(-5,6): w=np.cos(np.pi*j/12)**2; H+=w*cub(y,np.clip(nn+j*per,1,len(y)-4)); W+=w
    H/=W; g=H.std(); air=y-H; e=gau(np.convolve(air*air,np.ones(240)/240,'same'),60)**.5; base=median_filter(e[::240],41); base=np.interp(np.arange(len(e)),np.arange(len(base))*240,base); y=H+air*np.minimum(1,(1.12*base/np.maximum(e,1e-9)))**1.5;  col=colour(y/g); return dict(k=k,x=np.stack([H/g,(y-H)/g],1),dev=dev,name=os.path.basename(f)[:2],col=col)
DARK=0; ROUGH=float(os.environ.get('ROUGH','.036')); AIRDB=float(os.environ.get('AIRDB','0'))
S=[prep(f) for f in sorted(glob.glob(R+'*.wav'))]
S=[s for s in S if len(s['x'])>.7*SR and s['name'] not in ('70S2',)]
fit=np.array([np.polyfit([s['k'] for s in S],[s['col'][j] for s in S],1) for j in range(len(OCT))])
def even(s):   # the recordings lean toward one common colour, so the line stays one instrument
    want=fit[:,0]*s['k']+fit[:,1]; e=np.clip((want-s['col'])*.5,-6,5); n=2049; f=np.linspace(0,SR/2,1025); g=np.interp(np.log2(np.maximum(f,20)),np.log2(OCT),e); H=10**(g/20); h=np.fft.irfft(H,2048); h=np.roll(h,1024)*np.hanning(2048); s['x']=np.stack([fftconvolve(s['x'][:,q],h,'same') for q in (0,1)],1); s['x']/=s['x'][:,0].std()
for s in S: even(s)
AOC=np.array([90,180,350,700,1400,2800,5600,9000.])
def abands(x): S_=np.abs(np.fft.rfft(x*np.hanning(len(x))))**2; f=np.fft.rfftfreq(len(x),1/SR); return np.array([10*np.log10(S_[(f>o/1.4)&(f<=o*1.4)].mean()+1e-12) for o in AOC])-10*np.log10(len(x))
goal=np.median([abands(s['x'][:,1]) for s in S],0)+np.array([-3,-1,0,0,0,-1.5,-4,-6])   # one and the same warm air for all of them
for s in S:
    e=np.clip(goal-abands(s['x'][:,1]),-14,10); f=np.linspace(0,SR/2,1025); H=10**(np.interp(np.log2(np.maximum(f,20)),np.log2(AOC),e)/20); h_=np.roll(np.fft.irfft(H,2048),1024)*np.hanning(2048); s['x'][:,1]=fftconvolve(s['x'][:,1],h_,'same')
FR=np.array([45,90,180,350,700,1400,2800,5600,11200,20000.]); TOP=np.array([-90,-80,-70,-56,-42,-37,-42,-56,-74,-99.])+float(os.environ.get('TOP','0')); WET=10**(float(os.environ.get('WET','-2'))/20)
def rub(n,tone,r,push):
    """a breath, not a hiss: warm and damp from the mouth, in lumps that roll by, brighter only while it is pushed; it rubs on the raw cane in the rhythm of the wave. push = dB over time (100 Hz grid already at audio rate)"""
    def shaped(db,m=1024):
        f=np.linspace(0,SR/2,m//2+1); per=db-10*np.log10(FR*.707/(SR/2)); H=10**(np.interp(np.log2(np.maximum(f,20)),np.log2(FR),per)/20); return np.roll(np.fft.irfft(H,m),m//2)*np.hanning(m)
    def slow(hz,m=1.): k=int(n/SR*hz)+4; return np.interp(np.arange(n)/SR*hz,np.arange(k),gaussian_filter1d(r.normal(size=k),.6))*1.55*m
    noise=lambda: r.normal(size=n)
    # the mouth: three wide hollows (an octave each, so no pitch), the breath wanders from one to the other
    w=[np.exp(.75*slow(1.7)+.45*slow(4.5)) for _ in range(3)]; W=np.sqrt(w[0]**2+w[1]**2+w[2]**2); mouth=0
    for g,(lo,hi),lev in zip(w,((230,560),(430,1000),(780,1700)),(-31.,-30.5,-33.5)):
        z=fftconvolve(noise(),firwin(141,[lo,hi],pass_zero=False,fs=SR),'same'); mouth=mouth+z/z.std()*g/W*1.6*10**(lev/20)
    damp=np.exp(np.clip(.26*slow(11)+.22*slow(19)+.12*slow(34),-.9,.75))                                # moisture: irregular soft lumps, never a rattle
    top=fftconvolve(noise(),shaped(TOP),'same'); bright=10**(np.clip(push,-14,2)*.35/20)
    low=fftconvolve(tone,firwin(401,900,fs=SR),'same'); low/=np.maximum(np.sqrt(gau(low*low,.02*SR))*1.414,1e-6); gate=1+.45*np.clip(low,-1,1)
    pores=fftconvolve(noise(),firwin(401,[180,1500],pass_zero=False,fs=SR),'same'); pores/=pores.std(); body=fftconvolve(tone,firwin(401,[250,2200],pass_zero=False,fs=SR),'same')
    return (mouth*damp*WET+top*bright*(.75+.25*damp))*gate+ROUGH*pores*body
SCALE=[54,55,57,59,60.5,62,64,66,67,69,71,72.5]
def near(k,up):
    c=[q for q in SCALE if (q>k+.4 if up else q<k-.4)]; return (min(c) if up else max(c))-k if c else (1.5 if up else -1.5)
class Soul:
    """what a ney player does without being asked. Knows only what the plugin knows live: key down, key up, the wheel (0 to 1). Never twice the same, never far from the tone."""
    def __init__(s,r): s.r=r; s.last=None; s.lastend=None; s.calm=0; s.log=[]
    def u(s,a,b): return s.r.uniform(a,b)
    def pick(s,names,p,last):
        p=np.array(p,float); p[[i for i,n in enumerate(names) if n==last and n!='plain']]*=.25; return s.r.choice(names,p=p/p.sum())
    def begin(s,tc,x,k,w,bound):
        r=s.r; q=np.clip(tc-x,0,99); on=tc>=x; kind=s.pick(['below','above','flick','plain'],[.42,.12,.05+.20*w,.50-.25*w] if not bound else [.22+.1*w,.10,.05+.22*w,.62-.3*w],s.last)
        if kind=='below': d=-s.u(.35,.85)*(1+.7*w)*(.6 if bound else 1); T=s.u(.030,.095)*(1+.4*w); e=d*np.exp(-(q/T)**1.4)
        elif kind=='above': d=s.u(.25,.55)*(1+.5*w); e=d*np.exp(-(q/s.u(.03,.06))**1.4)
        elif kind=='flick': T=s.u(.045,.075); e=near(k,True)*(1-smo((q-T)/.018))
        else: e=-s.u(.05,.18)*np.exp(-q/.05)
        if bound and kind!='flick': e=e*smo(q/.016)
        s.last=kind; s.log.append((x,'on '+kind)); return np.where(on,e,0)
    def hold(s,tc,x,d,k,w):
        """the tone tries to break out: short bumps, a finger that brushes a hole, a slow sag"""
        K=np.zeros(len(tc)); F=np.zeros(len(tc)); at=x+s.u(.30,.95)*(1-.35*w)+(s.u(1.2,2.4) if s.r.random()<.32*(1-w)**2 else 0); last=None      # some tones simply stand still for a while
        while at<x+d:                                                     # drawn one after the other while the key is down, cut when it goes up
            W=w(at) if callable(w) else w; kind=s.pick(['up','down','brush','sag'],[.42,.24,.07+.30*W,.20],last); last=kind
            if kind in('up','down'): T=s.u(.050,.150); A=s.u(.20,.48)*(1+1.25*W)*(1 if kind=='up' else -1); z=np.clip((tc-at)/T,0,1); K+=A*np.sin(np.pi*z**s.u(.7,1.35))**2; T_=T
            elif kind=='brush': T_=s.u(.040,.070); up=s.r.random()<.75; h_=near(k,up); g=smo((tc-at)/.016)*(1-smo((tc-at-T_)/.018)); K+=h_*g; F-=2.5*(np.exp(-((tc-at-.008)/.014)**2)+np.exp(-((tc-at-T_-.009)/.014)**2))
            else: T_=s.u(.22,.48); K-=s.u(.18,.36)*(1+.6*W)*np.sin(np.pi*np.clip((tc-at)/T_,0,1))**2
            s.log.append((at,kind)); at+=T_+s.u(.30,1.9)*(1-.62*W)+(s.u(.05,.16) if s.r.random()<.22+.2*W else .18)
        gate=1-smo((tc-x-d)/.03); return K*gate,F*gate
    def end(s,tc,x,k,w):
        """the key goes up: the breath falls, the tone tips over into the next one below or above. Or it just stops."""
        q=np.clip(tc-x,0,99); kind=s.pick(['fall','rise','flip','plain'],[.34+.12*w,.17+.06*w,.09+.10*w,.40-.32*w],s.lastend); s.lastend=kind; s.log.append((x,'off '+kind)); T=s.u(.10,.20)
        if kind=='fall': e=near(k,False)*s.u(.40,.95)*(1+.40*w)*smo((q-s.u(.0,.035))/T)
        elif kind=='rise': e=near(k,True)*s.u(.40,.95)*(1+.20*w)*smo((q-s.u(.01,.05))/(T*.8))
        elif kind=='flip': e=near(k,True)*s.u(.6,1)*np.sin(np.pi*np.clip(q/s.u(.09,.13),0,1))**2-s.u(.5,1.2)*smo((q-.11)/.16)
        else: e=-s.u(.08,.25)*smo(q/.2)
        return e,kind
def play(P,seed=1,wheel=(0,)*99,vib=1.,tail=4.):
    """P: phrases = lists of (seconds, key, strength, how, graces); pauses are (seconds,). how: s = slides in with the lips, t = tongue, u = from below, v = wide vibrato"""
    r=np.random.default_rng(seed); T=sum(sum(n[0] for n in p) if isinstance(p,list) else p[0] for p in P)*1.12+tail+1; out=np.zeros(int(T*SR)); at=.35; used=[]; log=[]; soul=Soul(np.random.default_rng(seed+77)); ip=-1
    for p in P:
        if not isinstance(p,list): at+=p[0]*(1+r.uniform(-.06,.1)); continue
        ip+=1; w_=wheel[ip]; d=[n[0]*(1+r.uniform(-.045,.06)) for n in p]; L=sum(d); rel=.42; n=int((L+rel)*SR); t=np.arange(n)/SR; h=8; tc=t[::h]
        K=np.full(len(tc),float(p[0][1])); dB=np.zeros(len(tc)); F=np.zeros(len(tc)); st=np.cumsum([0]+d[:-1]); cur=p[0][1]; strike=[]
        # pitch: finger by finger, never a staircase of equal steps
        for i,q in enumerate(p):
            a=st[i]; how=q[3] if len(q)>3 else ''; gr=q[4] if len(q)>4 else (); seq=list(gr)+[q[1]]; x=a+r.normal()*.006*(i>0)
            for j,k in enumerate(seq):
                if i==0 and j==0: K[:]=k; cur=k; x+=r.uniform(.07,.10) if len(seq)>1 else 0; continue
                leap=k-cur
                if leap==0: continue
                w=(r.uniform(.026,.040)+.0012*abs(leap)) if 's' not in how or j<len(seq)-1 else r.uniform(.055,.075)      # a finger, not a glide: 20 to 26 ms from tone to tone
                if abs(leap)>=4.5 and 's' not in how:         # a leap lifts one finger after the other
                    mid=cur+np.sign(leap)*max(1,round(abs(leap)*r.uniform(.4,.65))); g=r.uniform(.014,.024); K+=(mid-cur)*smo((tc-x+g+.012)/.024); K+=(k-mid)*smo((tc-x+.012)/(.020+w*.3))
                else: K+=leap*smo((tc-x+w*.5)/w)
                land=r.normal()*.09-.03*np.sign(leap); u=np.clip(tc-x-w*.4,0,9); K+=land*np.exp(-u/.045)*(tc>x)*smo(u/.02)
                dip=r.choice([r.uniform(.8,2.4),r.uniform(2.,4.5)])+.12*min(8,abs(leap)); wd=r.uniform(.014,.022)
                if 't' in how and j==0: dip=r.uniform(10,15); wd=.022
                hole=np.exp(-((tc-x)/wd)**2); dB-=dip*hole; F-=(2.0+1.1*dip)*hole; cur=k; strike.append((x,k)); 
                if j<len(seq)-1: x+=r.uniform(.065,.105)
            if 't' in how and len(gr)==0 and i and q[1]==p[i-1][1]: dB-=r.uniform(10,15)*np.exp(-((tc-a)/.024)**2)
        # strength: a long arch over the phrase, a smaller one over every long tone
        arch=np.zeros(len(tc)); O=np.zeros(len(tc)); V=np.zeros(len(tc))
        for i,q in enumerate(p):
            u=tc-st[i]; inside=(u>=0)&((u<d[i])|(i==len(p)-1)); up=r.uniform(.9,1.6); arch+=np.where(inside,q[2]-.05+.14*smo(u/up)-.10*smo((u-up)/3.5),0); O+=np.where(inside,smo((u-.35)/up)*(1-.5*smo((u-up-.4)/3)),0)*(1.1 if q[2]>.8 else .7)
        arch[0]=arch[1]; arch=gau(arch,.022*SR/h); O=gau(O,.03*SR/h)
        w1=np.interp(tc,np.arange(0,L+1,.17),r.normal(size=len(np.arange(0,L+1,.17)))); w2=np.interp(tc,np.arange(0,L+1,.055),r.normal(size=len(np.arange(0,L+1,.055)))); w1=gau(w1,.05*SR/h); w2=gau(w2,.015*SR/h)
        V=np.zeros(len(tc)); O=np.zeros(len(tc))
        for i,q in enumerate(p):
            if d[i]>.8:
                u=(tc-st[i])/d[i]; pk=r.uniform(.50,.72); inside=(u>0)&(u<1); O+=np.where(inside,np.where(u<pk,smo((u-.12)/(pk-.12)),1-smo((u-pk)/(1.05-pk))),0)*(1.25 if q[2]>.8 else .75)
        O=gau(O,.03*SR/h)
        for i,q in enumerate(p):
            if d[i]>.8:
                wide='v' in (q[3] if len(q)>3 else ''); on=r.uniform(.28,.42)*min(d[i],2.4); V+=smo((tc-st[i]-on*1.25)/(.40*d[i]))*(1-smo((tc-st[i]-d[i]+.14)/.14))*(1.5 if wide else .8)
        f=4.6+.9*w_+.8*w1; ph=2*np.pi*np.cumsum(f)*h/SR; vb=V*vib*(np.sin(ph)+.18*np.sin(2*ph+.7))*(1+.25*w1)
        K+=(.11+.20*w_)*vb+.050*w1+.030*w2
        for i,q in enumerate(p):
            K+=soul.begin(tc,st[i],q[1],w_,i>0)*(1 if i==len(p)-1 else 1-smo((tc-st[i+1])/.02)); hk,hf=soul.hold(tc,st[i],d[i],q[1],w_); K+=hk; F+=hf
        ek,ekind=soul.end(tc,L,p[-1][1],w_); K+=ek
        dB+=-17*(1-np.clip(arch,0,1.05))+.55*vb+.85*w1+.55*w2
        on=np.interp(tc,np.array([0,.02,.04,.06,.08,.10,.13,.17,.24])*2.4,[-50,-26,-15,-10,-7.5,-5.5,-3.5,-1.8,0]); q_=np.clip(tc-L,0,9); en=-(10 if ekind!='plain' else 20)*smo(q_/.17)-44*np.clip((q_-.10)/(rel-.10),0,1)**1.3; dB+=on+en
        # recordings: one for every tone that is held; quick ones stay in the breath that is already sounding
        heads=[(0,p[0][1],d[0])]+[(st[i],q[1],d[i]) for i,q in enumerate(p) if i and d[i]>.16]; mix=np.zeros((n,2)); Kf=np.interp(t,tc,K); dev=np.zeros(n)
        for i,(a,k,dd) in enumerate(heads):
            b=heads[i+1][0] if i+1<len(heads) else L+rel; need=(b-a)*SR; lp=r.uniform(.022,.034) if i else 0; i0=int(max(0,a-lp)*SR); i1=min(n,int((b+.05)*SR)) if i+1<len(heads) else n
            rank=sorted(S,key=lambda s:abs(s['k']-k)*3+(s['name'] in used[-2:])*2.4+max(0,need/SR+.2-len(s['x'])/SR)*.9+r.uniform(0,.5)); top=None
            def fit_(x,per,st0,ref,cu):
                best=(-9,st0,1); m=len(x)
                for c in np.arange(0,per,per/64):
                    z=cub(x[:,0],np.clip(st0+c+cu,1,m-4)); e=(z*z).sum()+1e-9; v=(z*ref).sum()/np.sqrt(e*(ref*ref).sum()+1e-9)
                    if v>best[0]: best=(v,st0+c,np.sqrt((ref*ref).sum()/e))
                return best
            for s in rank[:4 if i else 1]:
                x=s['x']; m=len(x); rt=2**((Kf[i0:i1]-s['k'])/12); per=SR/(440*2**((s['k']-69)/12)); room=max(0,m-need*rt.mean()*1.02-per*3-900); start=300+r.uniform(0,.6)*room; cum=np.cumsum(rt)-rt[0]; v=1
                if i: q=min(int(2*lp*SR),i1-i0); v,start,g=fit_(x,per,start,mix[i0:i0+q,0],cum[:q])
                if top is None or v>top[0]+.03: top=(v,s,x,m,rt,per,start,cum)
                if v>.92: break
            v,s,x,m,rt,per,start,cum=top; used.append(s['name'])
            if i: log.append(v)
            z=np.zeros((i1-i0,2)); de=np.zeros(i1-i0); done=0; base=start; pos=start+cum; g0=np.ones(i1-i0)
            if i: g0*=smo(np.arange(i1-i0)/(2*lp*SR)); q=min(i1-i0,int(2*lp*SR)); mix[i0:i0+q]*=1-smo(np.arange(q)/(2*lp*SR))[:,None]; mix[i0+q:]=0
            while True:       # longer than the recording: over into another place of it, in step
                over=np.where(pos>m-1400)[0]
                if len(over)==0 or over[0]>=len(pos)-10: z[done:]+=cub(x,np.clip(pos[done:],1,m-4)); de[done:]=s['dev'][np.clip(pos[done:],0,m-1).astype(int)]; break
                fl=int(.09*SR); j=max(done+10,over[0]-fl); q=min(fl,len(pos)-j); old=cub(x,np.clip(pos[j:j+q],1,m-4)); v,s2,_=fit_(x,per,m*r.uniform(.2,.45),old[:,0],pos[j:j+q]-pos[j]); log.append(v); z[done:j]+=cub(x,np.clip(pos[done:j],1,m-4)); u=smo(np.arange(q)/fl)[:,None]; np2=s2+(pos-pos[j]); z[j:j+q]+=old*(1-u)+cub(x,np.clip(np2[j:j+q],1,m-4))*u; de[done:j+q]=s['dev'][np.clip(pos[done:j+q],0,m-1).astype(int)]; pos=np2; done=j+q
            mix[i0:i1]+=z*g0[:,None]; dev[i0:i1]=dev[i0:i1]*(1-g0)+de*g0
        # his own trembling comes back as a small bend of the finished breath
        shift=np.cumsum(2**(gau(dev,.004*SR)*.6/12)-1); shift-=np.linspace(0,shift[-1],n); mix=cub(mix,np.clip(np.arange(n)+shift,1,n-4))
        # the reed opens with the breath: overtones grow faster than the tone itself
        D=np.interp(t,tc,dB); Ot=np.interp(t,tc,O+.10*w1); Fm=np.interp(t,tc,F); a=np.clip(D+4,-30,3); tone=mix[:,0];  last=0*tone; y=0*tone
        for fc,go,sl,st_ in ((480,0,0,0),(850,1.5,.20,3),(1300,2,.30,1),(2600,3,.50,-11),(3900,2,.75,-21),(30000,2,.85,-34)):
            cur_=fftconvolve(tone,firwin(301,fc,fs=SR),'same') if fc<20000 else tone; y+=(cur_-last)*10**((D+sl*a+go*Ot+st_+(0 if go==0 else Fm))/20); last=cur_
        # the air has a life of its own: it is there before the tone, stays after it and never stands still
        w3=np.interp(tc,np.arange(0,L+2,.42),r.normal(size=len(np.arange(0,L+2,.42)))); w3=gau(w3,.10*SR/h); w4=np.interp(tc,np.arange(0,L+2,.15),r.normal(size=len(np.arange(0,L+2,.15)))); w4=gau(w4,.045*SR/h)
        push=np.full(len(tc),-10.5)                                    # what is left of the air while the tone simply stands
        for i,q in enumerate(p):
            u=np.clip(tc-st[i],0,99); first=i==0; big=r.uniform(3.5,6.5) if first else r.choice([r.uniform(0,1.5),r.uniform(1.5,3.5)],p=[.6,.4]); push+=np.where(tc>=st[i],big*smo(u/r.uniform(.16,.28))*np.exp(-np.clip(u-r.uniform(.05,.20),0,99)/r.uniform(.28,.75)),0)
            x=st[i]+r.uniform(1.1,1.9)
            while x<st[i]+d[i]-.25: G=r.uniform(1.5,4.2); W_=r.uniform(.32,.70); push+=G*np.exp(-((tc-x)/W_)**2); x+=r.uniform(.8,1.9)      # he leans into it again
        push+=2.2*w3+1.0*w4; push=np.clip(push,-17,-3); out_=np.clip(tc-L,0,9); push+=np.where(tc>L,r.uniform(0,2)*smo(out_/.08)*np.exp(-out_/.16),0)
        air=rub(n,tone,r,np.interp(t,tc,push)); early=np.maximum(dB,-32-50*(1-smo(tc/.22))-44*np.clip((tc-L-.03)/rel,0,1)); A=.25*early+.75*dB+push+1.0*O+.45*F+AIRDB
        y+=air*10**(np.interp(t,tc,A)/20)
        y[-480:]*=np.linspace(1,0,480); y[:480]*=np.linspace(0,1,480); p0=int(at*SR); out[p0:p0+n]+=y; at+=L
    play.soul=soul; return out[:int((at+tail)*SR)],np.array(log)
def finish(y,name,mix=.20,size=.50,stage=.14,db=-3):
    from scipy.signal import butter,sosfilt
    y=sosfilt(butter(2,90,'high',fs=SR,output='sos'),y); y=y/np.abs(y).max()*.4; l=y.astype(np.float32).copy(); r=l.copy(); q=C.CDLL('/tmp/td/room.so').room; F=C.POINTER(C.c_float); q(l.ctypes.data_as(F),r.ctypes.data_as(F),len(l),C.c_float(mix),C.c_float(size),C.c_float(stage)); o=np.stack([l,r],1); o*=10**(db/20)/np.abs(o).max()
    from scipy.io import wavfile; wavfile.write(name+'.wav',SR,(o*32767).astype('i2')); subprocess.run(['ffmpeg','-y','-v','quiet','-i',name+'.wav','-b:a','256k',name+'.mp3']); return o
B=60.5      # the quarter tone of Bayati on B
# plain keys, as on a keyboard: (seconds, key, velocity). No ornament is written down here.
single=[[(2.6,62,.78)],(.55,),[(2.8,64,.86)],(.55,),[(2.6,59,.70)],(1.1,)]
tune=[[(2.2,64,.80),(.45,66,.86),(.45,64,.78),(.55,62,.72),(2.3,B,.68)],(.55,),[(.5,62,.70),(.5,64,.78),(2.4,67,.94),(.45,66,.84),(.5,64,.76),(1.6,62,.70)],(.55,),[(.5,64,.74),(.5,62,.70),(.6,B,.66),(3.0,59,.62)],(1.1,)]
P=single+tune+tune; W=[0,0,0]+[0]*3+[.6,.8,1.]
if __name__=='__main__':
    y,log=play(P,seed=int(os.environ.get('SEED','6')),wheel=W); print('in step',np.round(np.sort(log)[:8],2),len(log)); o=finish(y,'/tmp/td/w1'); print(len(o)/SR,'s rms',20*np.log10(o.std()))
    from collections import Counter
    t0=.35; print(Counter(k for _,k in play.soul.log))
