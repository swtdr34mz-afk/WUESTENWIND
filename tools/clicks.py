"""is there a click anywhere? wild playing and every kind of change, dry"""
from live import *
def cl(x,sr=48000):
    h=np.abs(np.diff(x,3)); e=np.convolve(h,np.ones(2400)/2400,'same'); k=np.where(h>14*e+2e-5)[0]; k=k[np.r_[True,np.diff(k)>400]] if len(k) else k; return [(round(i/sr,3),round(float(h[i]/e[i]),1),round(float(h[i]),5)) for i in k]
if __name__=='__main__':
    ev,t=events(single+tune+tune,[0]*6+[.5,.75,1])
    for nm,k in (('tune',{}),('tune, no air',dict(air=0,wood=0)),('tune, no air, still',dict(air=0,wood=0,life=0))): print(nm,cl(render(ev,t+1.5,scale=BAYATI,room=0,raw=1,**k)[:,0]))
    r=np.random.default_rng(2)
    for inst in range(3):
        ev=[]; t=.2
        for i in range(140): k=int(r.integers(48,86))-12*(inst==2); d=r.choice([.06,.12,.25,.7]); ev+=[(t,'on',k,r.uniform(.2,1)),(t+d*r.uniform(.6,1.6),'off',k,0)]; t+=d
        ev+=[(q,'wheel',r.random(),0) for q in np.arange(0,t,.5)]; x=render(ev,t+1,room=0,raw=1,inst=inst,air=0,wood=0); c=cl(x[:,0]); print('wild',inst,'peak',np.abs(x).max().round(2),len(c),c[:8])
