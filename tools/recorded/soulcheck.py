import sys; sys.path.insert(0,'/tmp/td')
from breath import *; from collections import Counter
y,log=play(P,seed=6,wheel=W); so=play.soul
# phrase ends in the dry sound
from pit import yin
e=[]; at=.35; r=0
A=np.abs(y); env=np.convolve(y*y,np.ones(960)/960,'same')[::480]; lv=10*np.log10(env+1e-12)
on=lv>lv.max()-42; ed=np.where(on[:-1]&~on[1:])[0]; st=np.where(~on[:-1]&on[1:])[0]; print('phrase starts s',np.round(st/100,1),'ends',np.round(ed/100,1)); ends=[k for _,k in so.log if k.startswith('off')]; print(ends)
for q in ed:
    a=max(0,int((q/100-.42)*SR)); t,p,c,l=yin(y[a:a+int(.45*SR)],lo=110,hi=700,hop=1440,win=1200); print(' '.join(f'{v:.1f}/{int(w-l.max())}' if k<.35 else '~' for v,w,k in zip(p,l,c)))
# many notes, only the gestures
tc=np.arange(0,3.,.004)
for w in (0,.5,1):
    s=Soul(np.random.default_rng(1)); mx=[];off=[];n=[];bare=0
    for i in range(1500):
        k=[59,60.5,62,64,66,67][i%6]; b=len(s.log); K,F=s.hold(tc,0,2.,k,w); c=len(s.log)-b; n.append(c); mx.append(np.abs(K).max()); e,kd=s.end(tc,2.,k,w); off.append(kd)
        s.begin(tc,0,k,w,i%3>0)
    c=Counter(off); print('wheel',w,'breakouts in a 2 s tone',np.percentile(n,[10,50,90]),'none in',round(100*np.mean(np.array(n)==0)),'% largest semitones median',np.median(mx).round(2),'95%',np.percentile(mx,95).round(2),{str(k):round(v/15) for k,v in c.items()},'% same end twice running',round(100*np.mean([a==b for a,b in zip(off,off[1:])])))
