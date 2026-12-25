"""the listening example, on the plugin's own core with INIT: single tones, a tune bound, the same with small gaps between the keys, then the mod wheel. Usage: demo.py OUT.wav"""
from live import *
def line(ph,t,over):
    ev=[]
    for p in ph:
        if not isinstance(p,list): t+=p[0]; continue
        for i,(d,k,v) in enumerate(p): ev+=[(t,'on',k,v),(t+d+(over if i<len(p)-1 else 0),'off',k,0)]; t+=d
    return ev,t
run=[[(.28,62,.7),(.28,64,.74),(.28,65.0,.78),(.28,67,.84),(.28,69,.88),(.28,67,.82),(.28,65,.78),(.28,64,.74),(1.6,62,.72)],(.6,)]
if __name__=='__main__':
    ev,t=line([[(2.4,62,.78)],(.5,),[(2.4,67,.86)],(.5,),[(2.2,59,.70)],(.9,)],.3,0); m=[t]
    for ph,over in ((tune+run,.015),(tune[:4]+run,-.05)): e,t=line(ph,t,over); ev+=e; m.append(t)
    ev.append((t-.3,'wheel',.8,0)); e,t=line(tune,t,.015); ev+=e
    x=render(ev,t+1,scale=BAYATI,room=.06,size=.28,slide=.28,life=.6,wood=.7,reed=.83,vol=.19); print('parts begin at',np.round(m,1),'end',round(t,1),'peak',np.abs(x).max()); wavfile.write(sys.argv[1],48000,(x/np.abs(x).max()*.75*32767).astype('i2'))
