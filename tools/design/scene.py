"""The panel: a ney, dry and close, on a tray of blackened metal with a star pattern, sand blown over it, under a darkened sun; the knobs are domes of old silver with a ring of carnelian.
   python3 scene.py OUTDIR PERCENT SAMPLES WHAT [x y w h [suffix]]      WHAT: look = all of it; for the plugin: panel (no pointers), turnJ (the caps turned by J twenty-fourths of the angle after which each looks the same again: 360 / FOLD), pointer (alone, 37 places of its way)
   1 unit = 100 panel units, camera high above, tilted a little"""
import sys,os,re,random; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np, common as C, ornament as O, kit; from common import area,world,go,cube,link
import bpy; from mathutils import Vector,Euler
from scipy import ndimage as nd
out,pct,spp,what=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]; os.makedirs(out,exist_ok=True); mode=re.sub(r'\d','',what); LOOK=mode=='look'; J_=int(re.sub(r'\D','',what) or 0)
s=C.reset(8); s.view_settings.view_transform='Raw'; s.view_settings.look='None'; kit.s=s; kit.fine=fine=pct>70; from kit import *
import math
KX,KY=O.KX,O.KY; NAMES=('REED','WOOD','AIR','WARM','LIFE','SLIDE','VIB','RATE','ROOM','SIZE','VOLUME'); VAL=(.87,.85,.57,.26,.31,.22,.65,.50,.33,.51,.80); SW=(714,814,966,1060)
HOLES=(452,532,612,756,832,908); FY=226
SILVER=(.80,.79,.77); STONE=(.42,.016,.006); SUN=(1.,.30,.095)
# ---------------------------------------------------------------- the tray
def tray():
    m=M('tray'); strap,gr,disc=O.tray(3); x,y=np.meshgrid((np.arange(4500)+.5)/3,(np.arange(2880)+.5)/3)
    hs=O.sand(700,1100,*np.meshgrid(np.linspace(0,1500,1100),np.linspace(0,960,700))); hs=O.cv2.resize(hs,(4500,2880),interpolation=O.cv2.INTER_CUBIC); r=np.random.default_rng(4); dens=np.exp(np.clip(hs,-40,0)/2.3)*1.25+.008; dens=np.maximum(dens,gr*.42*np.clip(.5+.5*O.field((2880,4500),500,700,8,3),0,1)); g1=r.random((2880,4500),'f4'); g2=nd.zoom(r.random((1440,2250),'f4'),2,order=1)[:2880,:4500]; grains=((g1<dens*.55)|(g2<dens*.40)).astype('f4')
    keep=np.ones((2880,4500),'f4')
    for a,b in zip(KX,KY): keep=np.minimum(keep,1-.9*O.ss(66,50,np.abs(x-a))*O.ss(15,9,np.abs(y-b+86)))
    keep=np.minimum(keep,np.where(y<62,.12,1.)); grains*=(r.random((2880,4500))<keep)
    sc=np.zeros((2880,4500),'f4')
    for i in range(420): a,b=r.uniform(0,4500),r.uniform(0,2880); l=r.uniform(20,70)*(1+6*r.random()**7); q=r.normal(.1,.7); O.cv2.line(sc,(int(a*8),int(b*8)),(int((a+l*math.cos(q))*8),int((b+l*math.sin(q))*8)),float(r.uniform(.15,1)**2),1,O.cv2.LINE_AA,3)
    _,c1=m.image(np.stack([strap,gr,grains],-1)); _,c2=m.image(np.stack([sc,nd.gaussian_filter(strap,3)],-1)[...,[0,1,1]]); no=m.noise(2.6,det=8,ro=.68); n2=m.noise(9.,det=6,ro=.7)
    base=m.ramp(no,[(.30,(.022,.026,.034)),(.52,(.042,.045,.054)),(.72,(.080,.078,.082))]); base=m.mix(m.op('MULTIPLY',c1[0],m.rng(n2,.35,.65,.25,.95)),base,(.21,.185,.17)); base=m.mix(m.op('MULTIPLY',c2[0],.7),base,(.34,.31,.29)); base=m.mix(c1[1],base,(.006,.006,.007)); base=m.mix(c1[2],base,(.52,.445,.375))
    v=m.n('TexVoronoi'); v.inputs['Scale'].default_value=3.3; v.feature='SMOOTH_F1'; v.inputs['Smoothness'].default_value=.75; m.L(m.n('TexCoord').outputs['Object'],v.inputs['Vector']); ham=m.op('MULTIPLY',v.outputs['Distance'],1.)
    h=m.op('ADD',m.op('SUBTRACT',m.op('MULTIPLY',c1[0],.8),m.op('MULTIPLY',c1[1],1.2)),m.op('ADD',m.op('MULTIPLY',n2,.18),m.op('MULTIPLY',c1[2],.9))); n=m.bump(h,.6,.030,m.bump(ham,.30,.10))
    m.set(Base_Color=base,Metallic=m.mix(c1[2],(.92,)*3,(0,0,0)),Roughness=m.mix(c1[2],m.ramp(no,[(.3,(.30,)*3),(.7,(.50,)*3)]),(.9,)*3),Normal=n)
    px,py=np.meshgrid(np.linspace(-120,1620,175),np.linspace(-120,1080,121)); q=np.vectorize(lambda a,b:U(a,b))(px,py); grid(np.stack([q[0],q[1],np.zeros_like(px)],-1),m,'table',cu=px/1500,cv=1-py/960)
tray()
# ---------------------------------------------------------------- sand
SAND=M('sand')
def sandmat(m):
    w=m.n('TexWhiteNoise'); g=m.noise(300,det=1); g2=m.noise(120,det=2); big=m.noise(1.3,det=5); c=m.ramp(g,[(.25,(.30,.245,.205)),(.45,(.58,.495,.415)),(.62,(.70,.615,.525)),(.80,(.87,.81,.73))]); c=m.mix(m.rng(big,.35,.7,0,.35),c,(.44,.345,.275)); m.set(Base_Color=c,Roughness=.92,Specular_IOR_Level=.22,Normal=m.bump(m.op('ADD',g,m.op('MULTIPLY',g2,.6)),.55,.014)); return m
sandmat(SAND)
def dunes():
    nx,ny=(2300,1470) if fine else (1200,768); px,py=np.meshgrid(np.linspace(-20,1520,nx),np.linspace(-20,980,ny)); h=O.sand(ny,nx,px,py); h=nd.gaussian_filter(h,.7); a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); ct,st_=math.cos(TILT),math.sin(TILT); t=(0-ct*DIST)/(-ct+b*st_); X=a*t; Y=-st_*DIST+(st_+b*ct)*t; z=np.where(h>0,.0115*h*O.ss(-4,10,h),0)-.001; grid(np.stack([X,Y,z],-1),SAND,'sand',keep=h>.15)
dunes()
# ---------------------------------------------------------------- the sun, darkened
def sun():
    x,y=U(O.DX,O.DY); k=O.DR/100; m=M('disc'); m.set(Base_Color=(.0025,.0022,.0024),Roughness=.30,Specular_IOR_Level=.25,Coat_Weight=.25,Coat_Roughness=.04); r=np.linspace(.001,1,50); t=np.linspace(0,2*pi,220,endpoint=False); R,T=np.meshgrid(r,t,indexing='ij'); grid(np.stack([x+k*R*np.cos(T),y+k*R*np.sin(T)/math.cos(TILT)*.985,.20*np.sqrt(np.clip(1-R**2,0,1))+.02],-1),m,'disc',True)
    e=M('corona'); e.set(Base_Color=(0,0,0),Emission_Color=(1.,.42,.17),Emission_Strength=9.); rr=np.array([1.005,1.035,1.06]); R,T=np.meshgrid(rr,t,indexing='ij'); grid(np.stack([x+k*R*np.cos(T),y+k*R*np.sin(T)/math.cos(TILT)*.985,np.full_like(R,.045)],-1),e,'corona',True); return x,y
cx,cy=sun()
STN=M('carnelian'); STN.set(Base_Color=STN.ramp(STN.noise(9,det=4),[(.3,(.20,.006,.003)),(.7,(.52,.030,.009))]),Roughness=.10,Coat_Weight=1.,Coat_Roughness=.03,Subsurface_Weight=.0)
STILL=bpy.data.objects.new('still',None); s.collection.objects.link(STILL)
def silver(name,fixed=False):
    AG=M(name); cv_=AG.at('cav'); v=None
    if fixed: t=AG.n('TexCoord'); t.object=STILL; v=t.outputs['Object']
    AG.set(Base_Color=AG.mix(cv_,AG.ramp(AG.noise(6,det=7,ro=.7,vec=v),[(.3,(.60,.585,.565)),(.7,(.84,.83,.81))]),(.020,.018,.018)),Metallic=AG.rng(cv_,0,1,1.,.5),Roughness=AG.mix(cv_,AG.ramp(AG.noise(14,det=7,ro=.7,vec=v),[(.3,(.20,)*3),(.7,(.38,)*3)]),(.6,)*3),Normal=AG.bump(AG.noise(55,det=4,vec=v),.10,.006)); return AG
AG=silver('silver'); AGF=silver('silver of the caps',True)
def stone(x,y,z,r,h=.55):
    n=40; a=np.linspace(0,2*pi,n,endpoint=False); b=np.linspace(0,pi/2,10); return grid(np.array([np.stack([x+r*math.cos(q)*np.cos(a),y+r*math.cos(q)*np.sin(a),np.full(n,z+r*h*math.sin(q))],-1) for q in b]),STN,'stone',True)
def ring(R,r,x,y,z,rope=0,m=AG,n=None):
    n=n or max(40,int(R*260)); a=np.linspace(0,2*pi,n,endpoint=False); b=np.linspace(0,2*pi,11); A_,B=np.meshgrid(a,b); w=r*(1+(.22*np.sin(A_*rope+B*2) if rope else 0)); return grid(np.stack([x+(R+w*np.cos(B))*np.cos(A_),y+(R+w*np.cos(B))*np.sin(A_),z+w*np.sin(B)],-1),m,'ring',True,cav=(.8*np.clip(-np.sin(A_*rope+B*2),0,1) if rope else 0*A_))
for i in range(12):
    a=math.radians(30*i); x,y=U(O.DX+O.RR*math.sin(a),O.DY-O.RR*math.cos(a),.03); ring(.098,.020,x,y,.02,14); stone(x,y,.012,.082,.7)
for i in range(12):      # between them the quarter tones
    a=math.radians(30*i+15); x,y=U(O.DX+O.RR*math.sin(a),O.DY-O.RR*math.cos(a),.03); ring(.052,.011,x,y,.012,10); stone(x,y,.006,.043,.7)
for x_ in SW: x,y=U(x_,36); ring(.084,.015,x,y,.012,12); stone(x,y,.004,.070,.7)
# ---------------------------------------------------------------- the reed
def reedmat():
    m=M('reed'); v=m.n('CombineXYZ'); m.L(m.at('gx'),v.inputs[0]); m.L(m.at('gy'),v.inputs[1]); v=v.outputs[0]; f=m.noise(17,(.035,1,1),9,.74,.05,v); hair=m.noise(95,(.016,1,1),6,.78,0,v); blot=m.noise(1.25,(.5,1,1),7,.64,.5,v); spot=m.noise(5.5,(.40,1,1),6,.62,.7,v); wave=m.noise(.7,(.6,1,1),3,.5,0,v)
    c=m.ramp(m.op('ADD',m.op('MULTIPLY',f,.5),m.op('MULTIPLY',blot,.5)),[(.28,(.170,.090,.046)),(.42,(.42,.265,.150)),(.54,(.64,.470,.295)),(.72,(.82,.68,.485))]); c=m.mix(m.rng(hair,.42,.64,0,.65),c,(.45,.34,.25),'MULTIPLY'); c=m.mix(m.op('MULTIPLY',m.rng(spot,.57,.67),.72),c,(.085,.038,.020)); c=m.mix(m.op('MULTIPLY',m.rng(blot,.60,.72),.6),c,(.24,.13,.075)); c=m.mix(m.at('dark'),c,(.022,.011,.007)); c=m.mix(m.at('pale'),c,(.70,.60,.46)); c=m.mix(m.at('crack'),c,(.006,.004,.003))
    h=m.op('ADD',m.op('MULTIPLY',f,.6),m.op('MULTIPLY',hair,.5)); m.set(Base_Color=c,Roughness=m.rng(f,.3,.7,.42,.68),Normal=m.bump(h,.55,.030),Coat_Weight=m.rng(blot,.35,.65,.05,.35),Coat_Roughness=.28); return m
REED=reedmat(); PITCH=math.radians(9.); PIV=-7.9; R0=.80; ZB=.80; YR=U(0,FY+10,1.45)[1]; F=bpy.data.objects.new('ney',None); s.collection.objects.link(F); F.location=(PIV,YR,ZB); F.rotation_euler=(0,-PITCH,math.radians(.8)); cp,sp_=math.cos(PITCH),math.sin(PITCH)
def fx(px,h=R0):
    x=0.
    for _ in range(12): z=ZB+x*sp_+h*cp; x+=((U(px,FY,z)[0]-PIV)+h*sp_-x*cp)/cp
    return x
NODES=[fx(24),fx(408),fx(706)]; END=fx(1052)
def radius(x):
    r=R0*np.ones_like(x); d=np.zeros_like(x)
    for a,b in zip([NODES[0]-4]+NODES,NODES+[END+2]): r=r-R0*.040*np.where((x>a)&(x<b),np.sin(pi*np.clip((x-a)/(b-a),0,1)),0)
    for n in NODES: r=r+.058*np.exp(-((x-n+.045)/.075)**2)+.040*np.exp(-((x-n-.085)/.055)**2)-.060*np.exp(-((x-n-.018)/.018)**2); d=np.maximum(d,.95*np.exp(-((x-n-.018)/.018)**2)+.50*np.exp(-np.abs(x-n-.03)/.09))
    return r,np.clip(d,0,1)
HR=.255; hx=[fx(p) for p in HOLES]
def ney():
    nx,na=(2600,640) if fine else (1700,420); X=np.linspace(fx(-60),END,nx); A=np.linspace(0,2*pi,na,endpoint=False); XX,AA=np.meshgrid(X,A); R,D=radius(XX); R=R*(1+.010*np.cos(2*AA+.6)+.005*np.sin(3*AA+XX*.4)); R=R+.0045*np.sin(AA*31+2*np.sin(XX*.7))*np.sin(AA*13+XX*.2)      # ribs of the cane
    crack=np.zeros_like(R)
    for a0,xa,xb,w in ((1.02,fx(700),END,.030),(1.95,fx(120),fx(395),.018),(1.36,fx(410),fx(520),.012)):      # it dried out
        t=(XX-xa)/(xb-xa); c=a0+.05*np.sin(XX*2.3)+.03*np.sin(XX*7.1)+.012*np.sin(XX*19); wd=w*np.clip(np.sin(pi*np.clip(t,0,1)*(.5 if xb==END else 1.)),0,1)*(1+.3*np.sin(XX*11)); q=np.abs(((AA-c+pi)%(2*pi))-pi)*R0; crack=np.maximum(crack,np.where((t>0)&(t<1),np.clip(1.25-q/np.maximum(wd,1e-4),0,1),0)); R=R-.10*np.clip(1-q/np.maximum(wd,1e-4),0,1)*((t>0)&(t<1))+.010*np.exp(-(q/(wd+.03))**2)*((t>0)&(t<1))
    Y,Z=-R*np.sin(AA),R*np.cos(AA); lean=math.radians(5); d=np.min([np.hypot(XX-h,Y+R0*math.sin(lean)) for h in hx],0); d=np.where(Z>0,d,9); e=d-HR; Z=Z-.055*np.exp(-np.clip(e,0,9)/.045)*(d<2); D=np.maximum(D,np.exp(-np.clip(e,0,9)/.034)); D=np.maximum(D,.42*np.exp(-np.clip(e,0,9)/.15))      # burnt open with hot iron
    grid(np.stack([XX,Y,Z],-1).transpose(1,0,2),REED,'tube',True,keep=(d>=HR-.004).T,par=F,gx=(XX+20).T,gy=(AA*R0).T,dark=D.T,pale=0*D.T,crack=crack.T)
    Re=R[:,-1]; t=A; face=[]; at=[]
    for q,dx,dk,pl in ((1.,0.,.2,.2),(.97,.022,.1,.6),(.84,.030,.0,.9),(.76,.022,.2,.7),(.745,-.02,.9,.0)): face.append(np.stack([np.full_like(t,END+dx),-Re*q*np.sin(t),Re*q*np.cos(t)],-1)); at.append((dk,pl))
    fa=np.array(face); g_=np.arange(len(fa))[:,None]*.06+np.zeros_like(t); grid(fa,REED,'face',True,par=F,gx=(np.sin(t)*2+40)[None]+g_*0,gy=np.cos(t)[None]*2+g_*4,dark=np.array([a for a,_ in at])[:,None]+0*g_,pale=np.array([b for _,b in at])[:,None]+0*g_,crack=0*g_)
    bore=M('bore'); bore.set(Base_Color=(.030,.012,.006),Roughness=.7); rr=R0*.74; grid(np.array([np.stack([np.full_like(t,END+.0-u),-rr*np.sin(t),rr*np.cos(t)],-1) for u in (0,.3,1.,2.,3.)]),bore,'bore',True,par=F); grid(np.array([np.stack([np.full_like(t,END-3.),-rr*q*np.sin(t),rr*q*np.cos(t)],-1) for q in (1.,.01)]),bore,'bore',True,par=F)
    for h in hx:
        n=120; a=np.linspace(0,2*pi,n,endpoint=False); y0=-R0*math.sin(lean); rows=[]
        for q,dz in ((1.012,.010),(.985,-.02),(.965,-.06),(.955,-.26),(.95,-.34),(.62,-.35),(.02,-.36)): y=y0+HR*q*np.sin(a); z=np.sqrt(np.clip(R0**2-y**2,0,9))-.055+dz if q>.1 else np.full_like(y,R0-.41); z=np.where(dz<-.2,R0+dz-.03,z); rows.append(np.stack([h+HR*q*np.cos(a),y,z],-1))
        grid(np.array(rows),bore,'well',True,par=F)
ney()
def ferrule(x0,x1):      # silver around the end, engraved
    n,k=(1400,260) if fine else (800,150); a=np.arange(n)/n*2*pi; u=np.linspace(0,1,k); A_,V=np.meshgrid(a,u); xx=x0+(x1-x0)*V; q=18; L=x1-x0; p=O.Pen(1200,400,1.); c=p.c; c.set_line_width(17); c.set_line_join(0)
    for i in range(-2,8):
        for o in (0,1): c.move_to(i*200+(0 if o else 200),70); c.line_to(i*200+(400 if o else -200),330); c.stroke()
    c.set_line_width(12)
    for y_ in (52,348): c.move_to(0,y_); c.line_to(1200,y_); c.stroke()
    g=p.get(); g=nd.map_coordinates(g,[V*399,(A_*q/(2*pi)*200)%1200],order=1,mode='grid-wrap'); b=np.zeros_like(g)
    for c_,w in ((.055,.055),(.945,.055)): b=np.maximum(b,np.sqrt(np.clip(1-((V-c_)/w)**2,0,1))*(1+.10*np.sin(A_*90+V*60)))
    R=radius(xx)[0]*0+R0+.028+.034*b-.016*nd.gaussian_filter(g,1.); lo=(np.abs(V-.5)<.5)*nd.gaussian_filter(g,.8); cav=np.clip(lo*.95+.55*np.exp(-((V-.115)/.012)**2)+.55*np.exp(-((V-.885)/.012)**2),0,1); grid(np.stack([xx,-R*np.sin(A_),R*np.cos(A_)],-1),AG,'ferrule',True,par=F,cav=cav)
ferrule(END-.62,END+.035)
def binding(x0,x1,w=.030):      # wound thread, dark red, faded by the sun
    m=M('thread'); tw=m.op('FRACT',m.op('ADD',m.op('MULTIPLY',m.at('ga'),52.),m.at('gb'))); m.set(Base_Color=m.mix(m.op('ABSOLUTE',m.op('SUBTRACT',tw,.5)),(.25,.018,.014),(.055,.005,.005)),Roughness=.6,Sheen_Weight=.5,Normal=m.bump(m.op('SINE',m.op('MULTIPLY',tw,6.283)),.5,.012)); n=int((x1-x0)/(w*1.92)); r=np.random.default_rng(3)
    for i in range(n):
        xx=x0+(i+.5)*(x1-x0)/n; rr=float(radius(np.array([xx]))[0][0])+w*.75; a=np.linspace(0,2*pi,200,endpoint=False); b=np.linspace(0,2*pi,11,endpoint=False); AA,B=np.meshgrid(a,b); q=rr+w*np.cos(B); V=np.stack([xx+w*np.sin(B)+r.normal(0,.002)+.003*np.sin(AA*2+i),-q*np.sin(AA),q*np.cos(AA)],-1); V=np.concatenate([V,V[:1]]); grid(V,m,'thread',True,par=F,ga=np.concatenate([AA,AA[:1]])/(2*pi),gb=np.concatenate([B,B[:1]])/(2*pi))
binding(END-.98,END-.68)
# ---------------------------------------------------------------- the knobs
CR=.315
def capmesh(k):
    N,Mr=(1200,220) if fine else (640,120); R,T,g,rope=O.cap(k,N,Mr); sig=(1.0,1.2) if fine else (.6,.7); g=nd.gaussian_filter(g,sig,mode=('nearest','wrap')); h=.012*g+.020*rope; dome=.26+.085*(1-np.clip(R,0,1)**2.6); body=(R<.90); Z=dome+h; Z=np.where(R>.985,Z-.03*((R-.985)/.015)**2,Z); cav=np.clip(1-g*1.35,0,1)*body*(R>.36)*.93+np.clip(1-rope*1.6,0,1)*((R>.905)&(R<.99))*.8; cav=np.where(R<.34,.15,cav); V=np.stack([R*CR*np.cos(T),R*CR*np.sin(T),Z],-1); t=np.arange(N)/N*2*pi
    sk=[]
    for q,z in ((1.02,.250),(1.03,.225),(1.0,.21),(1.0,.04),(1.05,.0)): sk.append(np.stack([CR*q*np.cos(t),CR*q*np.sin(t),np.full(N,z)],-1))
    o=grid(np.concatenate([V,np.array(sk)]),AG,'cap',True,cav=np.concatenate([cav,np.array([[.2],[.5],[.6],[.6],[.8]])*np.ones(N)])); o.data.materials.clear(); o.data.materials.append(AGF.m); return o
NB=21; B0,B1=135.,-135.; KS=1.10; OLD=set(s.objects)
for k in range(11):
    r=np.random.default_rng(k+20); x,y=U(KX[k],KY[k],.10); base=[]; n=300; a=np.linspace(0,2*pi,n,endpoint=False)
    prof=((.30,.10),(.355,.10),(.362,.085),(.372,.062),(.500,.056),(.512,.085),(.530,.100),(.548,.085),(.556,.0)); grid(np.array([np.stack([x+q*np.cos(a),y+q*np.sin(a),np.full(n,z)],-1) for q,z in prof]),AG,'plate',True,cav=np.array([.2,.1,.5,.95,.95,.7,.05,.3,.8])[:,None]*np.ones(n)); ring(.530,.021,x,y,.095,60); ring(.366,.012,x,y,.092,48)
    for i in range(NB): b=math.radians(90+B0+(B1-B0)*i/(NB-1)); bx,by=x+.437*math.cos(b),y+.437*math.sin(b); ring(.034,.007,bx,by,.066,0,n=26); stone(bx,by,.060,.029,.8)
    for b in range(-3,4): b_=math.radians(-90+b*10.5); q=stone(x+.437*math.cos(b_),y+.437*math.sin(b_),.056,.022 if b else .034,.9); q.data.materials.clear(); q.data.materials.append(AG.m); attr(q.data,'cav',np.zeros(len(q.data.vertices)))
    o=capmesh(k); PARTS=[p_ for p_ in s.objects if p_.name.split('.')[0] in ('plate','ring','stone') and p_.parent is None and p_ not in OLD]; OLD.update(PARTS); [(setattr(p_,'scale',(KS,)*3),setattr(p_,'location',(x*(1-KS),y*(1-KS),0))) for p_ in PARTS]; o.scale=(KS,)*3; ang=math.radians(135-270*VAL[k]) if LOOK else -math.radians(360/O.FOLD[k]*J_/24); o.location=(x,y,0); o.rotation_euler=(0,0,ang); o.hide_render=mode=='pointer'
    for q in (stone(0,0,.335,.088,.62),ring(.092,.013,0,0,.342,16)): q.location=(x,y,0); q.scale=(KS,)*3; OLD.add(q)
    if not LOOK and (mode!='pointer' or k!=2): continue
    if mode=='pointer': POINT=o
    for me_,z,w,l in ((AG,.300,.044,.100),(STN,.318,.031,.084)): q=bead(w,l,.030,me_); o2=put(q,'pt',o,(0,.205,z)); o2.rotation_euler=(-.13,0,0); attr(q,'cav',np.full(len(q.vertices),.1))
# ---------------------------------------------------------------- the rose of the desert: blades of gypsum, full of sand
def rose(px,py,size,seed):
    m=M('rose'); no=m.noise(5,det=8,ro=.7); m.set(Base_Color=m.mix(m.at('sa'),m.ramp(no,[(.3,(.42,.300,.235)),(.55,(.64,.510,.425)),(.75,(.80,.71,.62))]),(.56,.48,.40)),Roughness=m.rng(no,.3,.7,.35,.75),Normal=m.bump(m.op('ADD',m.noise(60,det=5),m.op('MULTIPLY',m.noise(9,det=6),1.5)),.6,.020),Coat_Weight=.10,Coat_Roughness=.3); r=np.random.default_rng(seed); x,y=U(px,py,.25)
    for i in range(74):      # lenses that stand around one middle, each pointing outwards
        n=90; a=np.linspace(0,2*pi,n,endpoint=False); q=i/74; big=size*(.40 if i<30 else .30 if i<54 else .20)*r.uniform(.8,1.15); rim=1+.05*np.sin(a*2+r.uniform(0,6))+.04*np.sin(a*5+r.uniform(0,6))+.025*np.sin(a*11+r.uniform(0,6))+.012*r.normal(size=n); th=big*r.uniform(.17,.25); rows=[]
        for u,z in ((.02,1.),(.35,.97),(.6,.82),(.8,.54),(.92,.26),(.985,.06),(1.,0.),(.985,-.06),(.92,-.26),(.8,-.54),(.6,-.82),(.35,-.97),(.02,-1.)): rows.append(np.stack([big*u*rim*np.cos(a),big*u*rim*np.sin(a),z*th+.012*big*np.sin(a*3+u*9+i)],-1))
        o=grid(np.array(rows),m,'blade',True,sa=np.clip(np.array(rows)[...,2]*0+.0,0,1)); az=r.uniform(0,2*pi); el=math.asin(r.uniform(.02,1.)); d=Vector((math.cos(el)*math.cos(az),math.cos(el)*math.sin(az),math.sin(el)*.8)); k_=size*(.34 if i<30 else .42 if i<54 else .46)*r.uniform(.8,1.1); o.location=Vector((x,y,.12))+d*k_; ref=Vector((r.normal(),r.normal(),r.normal())); nrm=d.cross(ref).normalized(); o.rotation_euler=nrm.to_track_quat('Z','Y').to_euler()
rose(1262,790,1.25,5); rose(1424,868,.60,9)
r=np.random.default_rng(2)      # small stones and crumbs in the sand
PB=M('pebble'); PB.set(Base_Color=PB.ramp(PB.n('ObjectInfo').outputs['Random'],[(0,(.10,.075,.065)),(.5,(.30,.22,.18)),(1.,(.52,.45,.39))]),Roughness=.7,Normal=PB.bump(PB.noise(30),.5,.02))
for i in range(90):
    px,py=(r.uniform(1090,1490),r.uniform(560,950)) if i<70 else (r.uniform(20,1000),r.uniform(372,410)); x,y=U(px,py,.2); w=.018+.05*r.random()**3; n=14; a=np.linspace(0,2*pi,n,endpoint=False); b=np.linspace(-pi/2,pi/2,8); hh=float(O.sand(3,3,np.full((3,3),px),np.full((3,3),py))[1,1]) if False else 14.; grid(np.array([np.stack([x+w*math.cos(q)*np.cos(a)*r.uniform(.85,1.15),y+w*math.cos(q)*np.sin(a)*r.uniform(.7,1.1),np.full(n,.17+w*.8*math.sin(q))],-1) for q in b]),PB,'pebble',True)
# frame of the display
BL=M('glass'); BL.set(Base_Color=(.0025,.002,.002),Roughness=.07,Coat_Weight=1.); a,b=U(1172,55),U(1466,17); q=link(cube(b[0]-a[0]+.05,b[1]-a[1]+.05,.10,AG.m,.03),'bz',None,((a[0]+b[0])/2,(a[1]+b[1])/2,-.022)); attr(q.data,'cav',np.full(len(q.data.vertices),.35)); link(cube(b[0]-a[0]-.004,b[1]-a[1]-.004,.10,BL.m,.028),'gl',None,((a[0]+b[0])/2,(a[1]+b[1])/2,-.014))
# ---------------------------------------------------------------- light: low sun from the right, a cool sky from the left
area((13.5,9.5,5.2),(-.5,-1.2,.2),2.6,2.6,2300,(1.,.80,.62)); area((-12.5,7.5,9.5),(-1.,-.5,.3),6.,5.,620,(.62,.76,1.)); area((-3.,11.,9.),(-3.,1.8,.8),11,2.2,420,(.95,.95,1.)); area((cx,cy,2.4),(cx-8,cy-3.0,-.5),2.,2.,70,(1.,.46,.22),False)
sk=M('sky'); sk.nt.nodes.clear(); em=sk.n('Emission'); tc=sk.n('TexCoord'); sp=sk.n('SeparateXYZ'); sk.L(tc.outputs['Object'],sp.inputs[0]); sk.L(sk.mix(sk.rng(sp.outputs[0],-9,9),(.55,.70,1.),(1.,.72,.50)),em.inputs[0]); sk.L(sk.op('MULTIPLY',sk.rng(sk.noise(.16,det=3),.38,.66,.02,1.),1.1),em.inputs[1]); o_=sk.n('OutputMaterial'); sk.L(em.outputs[0],o_.inputs[0]); me=bpy.data.meshes.new('sky'); me.from_pydata([(-16,-14,0),(16,-14,0),(16,14,0),(-16,14,0)],[],[(0,1,2,3)]); me.materials.append(sk.m); q=put(me,'sky',None,(0,7.5,17.)); q.visible_camera=False; q.visible_diffuse=False; q.visible_shadow=False
FG=bpy.data.collections.new('fg'); [FG.objects.link(o) for o in s.objects if o.type=='MESH' and o.name.split('.')[0] in ('tube','ferrule','thread','face','well','cap','plate','ring','pt','stone')]
for at,to,sx,sy,p,col in (((-4.,8.5,9.),(-2.,.6,.4),16,3.2,1150,(.97,.96,1.)),((7.,6.,6.),(-1.,.5,.4),4.,3.,520,(1.,.78,.58))): l=area(at,to,sx,sy,p,col); l.light_linking.receiver_collection=FG
RG=bpy.data.collections.new('rg'); [RG.objects.link(o) for o in s.objects if o.type=='MESH' and o.name.split('.')[0]=='blade']; l=area((11.,3.5,7.),(5.4,-3.2,.4),2.2,2.2,620,(1.,.84,.70)); l.light_linking.receiver_collection=RG
world((.030,.038,.055),.5)
cam=bpy.data.cameras.new('c'); cam.sensor_width=36; cam.lens=36*DIST/15.; co=bpy.data.objects.new('c',cam); s.collection.objects.link(co); s.camera=co; co.location=(0,-math.sin(TILT)*DIST,math.cos(TILT)*DIST); co.rotation_euler=(TILT,0,0); cam.dof.use_dof=True; cam.dof.focus_distance=DIST-.7; cam.dof.aperture_fstop=2.6
r=s.render; r.resolution_x=1500; r.resolution_y=960; r.resolution_percentage=pct; s.cycles.max_bounces=7; s.cycles.glossy_bounces=4; s.cycles.diffuse_bounces=3; s.cycles.blur_glossy=.4; s.cycles.sample_clamp_indirect=6; s.cycles.use_adaptive_sampling=True; s.cycles.adaptive_threshold=.012; s.cycles.denoising_prefilter='ACCURATE'; s.cycles.denoising_input_passes='RGB_ALBEDO_NORMAL'; suf=''
if len(sys.argv)>8: x,y,w,h=map(float,sys.argv[5:9]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/1500; r.border_max_x=(x+w)/1500; r.border_min_y=1-(y+h)/960; r.border_max_y=1-y/960; suf=sys.argv[9] if len(sys.argv)>9 else ''
r.image_settings.color_mode='RGBA'; r.image_settings.file_format='OPEN_EXR'; r.image_settings.color_depth='16'
if mode=='pointer':
    r.film_transparent=True; [setattr(o,'hide_render',True) for o in s.objects if o.type=='MESH' and o.name.split('.')[0] not in ('pt','sky')]
    for q in range(37): POINT.rotation_euler[2]=math.radians(135-7.5*q); go(out+'/pointer%d%s.exr'%(q,suf),spp)
    sys.exit()
go(out+'/%s%s.exr'%(what,suf),spp)
