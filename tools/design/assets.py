"""The plugin's pictures from the renders of scene.py: assets.py DIR ../../res/gui     (DIR = the .exr files of all jobs in jobs.txt)
panel.jpg 200 % at rest with everything that is written, lit.jpg the same with everything alight, corona.jpg what the sun gains when somebody blows, turns.jpg every cap in 24 places of its own period (360 / FOLD degrees),
pointer.png the drop of stone in 37 places, air.jpg where sand may fly (red) and how bright it is there (green); src/Keys.h = where things are"""
import sys,os,math,re,numpy as np,cv2,OpenEXR
from PIL import Image,ImageDraw,ImageFont
D,OUT=sys.argv[1],sys.argv[2]; H_=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H_); import ornament as Q; F=H_+'/fonts/'; K=2; W,H=1500*K,960*K; S=2; k=S*K; os.makedirs(OUT,exist_ok=True)
rd=lambda f:OpenEXR.File(D+'/'+f+'.exr').channels()['RGBA'].pixels.astype('f4')
jobs=[l.split() for l in open(H_+'/jobs.txt') if l.strip()]
def join(what,w,h):      # the tiles overlap: soft seams
    A=np.zeros((h,w,3),'f4'); N=np.zeros((h,w,1),'f4')
    for name,pct,spp,wh,x,y,cw,ch in jobs:
        if wh!=what: continue
        t=rd(wh+'_'+name)[...,:3]; th,tw=t.shape[:2]; X,Y=int(x)*K,int(y)*K; r=lambda n,a,b:np.minimum(np.clip((np.arange(n)+1)/(20*K),0,1) if a else 1,np.clip((n-np.arange(n))/(20*K),0,1) if b else 1)*np.ones(n); m=(r(th,Y>0,Y+th<h-2)[:,None]*r(tw,X>0,X+tw<w-2)[None])[...,None].astype('f4')+1e-4; th,tw=min(th,h-Y),min(tw,w-X); A[Y:Y+th,X:X+tw]+=(t*m)[:th,:tw]; N[Y:Y+th,X:X+tw]+=m[:th,:tw]
    assert (N>0).all(),(what,'holes'); return A/N
src=open(H_+'/scene.py').read(); SW,HOLES,NAMES=(eval(re.search(r'\b'+n+r'=(\([^)]*\))',src)[1]) for n in ('SW','HOLES','NAMES')); KX,KY,DX,DY,DR,RR=Q.KX,Q.KY,Q.DX,Q.DY,Q.DR,Q.RR
T,DIST,PITCH,PIV,R0,ZB,FY,KS=math.radians(13),34.,math.radians(9),-7.9,.80,.80,226,1.10; ct,s_=math.cos(T),math.sin(T)
def P(x,y,h): v=(x,y+s_*DIST,h-ct*DIST); dep=v[1]*s_-v[2]*ct; return 750+100*DIST*x/dep,480-100*DIST*(v[1]*ct+v[2]*s_)/dep
def U(px,py,h=0.): a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); d=(a,s_+b*ct,-ct+b*s_); t=(h-ct*DIST)/d[2]; return a*t,-s_*DIST+d[1]*t
ss=Q.ss; LIT=np.array([1.,.235,.070],'f4'); font=lambda n,s:ImageFont.truetype(F+n+'.ttf',int(s*k)); new=lambda:Image.new('L',(W*S,H*S),0)
def put(im,x,y,t,s,sp=0,anchor='m',f='Kufam-Medium',v=255,fat=0.):
    d=ImageDraw.Draw(im); f=font(f,s); w=[d.textlength(q,font=f)+sp*k for q in t]; w[-1]-=sp*k; X=x*k-(sum(w)/2 if anchor=='m' else 0); b=f.getbbox('H'); oy=(b[1]+b[3])/2
    for q,a in zip(t,w): d.text((X,y*k-oy),q,font=f,fill=v,stroke_width=int(round(fat*k)),stroke_fill=v); X+=a
down=lambda im:cv2.resize(np.asarray(im),(W,H),interpolation=cv2.INTER_AREA).astype('f4')/255
G=lambda a,s:cv2.GaussianBlur(a,(0,0),s) if s<12 else cv2.resize(cv2.GaussianBlur(cv2.resize(a,(a.shape[1]//4,a.shape[0]//4),interpolation=cv2.INTER_AREA),(0,0),s/4),(a.shape[1],a.shape[0]),interpolation=cv2.INTER_LINEAR)
sh=lambda m,dy,dx:cv2.warpAffine(m,np.float32([[1,0,dx],[0,1,dy]]),(m.shape[1],m.shape[0]))
rg=np.random.default_rng(2); fib=Q.field((H,W),5*K,5*K,3,3).astype('f4'); yy,xx=np.mgrid[0:H,0:W].astype('f4'); xx=(xx+.5)/K; yy=(yy+.5)/K; grain=rg.normal(size=(H,W,1)).astype('f4')*.0035
aces=lambda z:np.clip((z*(2.51*z+.03))/(z*(2.43*z+.59)+.14),0,1)**(1/2.2)
def bloom(z): b=np.minimum(np.maximum(z-.6,0),4.); small=cv2.resize(b,(W//(4*K),H//(4*K)),interpolation=cv2.INTER_AREA); return cv2.resize(sum(w*cv2.GaussianBlur(small,(0,0),q) for q,w in ((2.5,.10),(8,.07),(26,.075))).astype('f4'),(W,H),interpolation=cv2.INTER_CUBIC)
def vig(z,x0=0,y0=0): h,w=z.shape[:2]; Y,X=np.mgrid[0:h,0:w].astype('f4'); ux,uy=((X+.5)/K+x0)/1500-.5,((Y+.5)/K+y0)/960-.5; return 1-.42*ss(.42,.95,np.sqrt(ux**2*1.1+uy**2*1.05)*1.35)[...,None]
grade=lambda z,x0=0,y0=0,v=True:aces(1.02*np.maximum(z*(vig(z,x0,y0) if v else 1),0)**1.08)
save=lambda im,n,q:Image.fromarray((np.clip(im,0,1)*255+.5).astype('u1')).save(OUT+'/'+n,quality=q,subsampling=0,optimize=True)
z=join('panel',W,H); raw=z.copy()
# ---- silver, laid into the tray
g=new(); tag=Image.open(H_+'/../../res/swtdr34mz-tag.png').convert('RGBA'); a=tag.split()[3]; hh=int(28*k); a=a.resize((int(a.width*hh/a.height),hh),Image.LANCZOS); g.paste(255,(int(40*k),int(22*k)),a)
for x,t in zip(SW,('SCALE','WHITE KEYS','SPLIT','MPE')): put(g,x+17,36,t,15.5,.6,'l',fat=.15)
for i,t in enumerate(NAMES): put(g,KX[i],KY[i]-88,t,17.5,1.3,fat=.25)
def inlay(z,m,col,gain=1.5,floor=.42):
    lum=G(z.max(-1),14*K); L=(floor+.9*lum/(lum+.22))[...,None]; edge=np.clip(sh(m,1.0*K,-1.*K)-m,0,1)[...,None]; z=z*(1-.75*edge); return z*(1-m[...,None])+m[...,None]*col*(1+.06*fib[...,None])*L*gain
halo=G(down(g),5*K)[...,None]; z=z*(1-np.clip(halo*1.1,0,.62)); z=inlay(z,down(g),np.array([.86,.83,.79],'f4'))
n=new(); put(n,541,37,'WÜSTENWIND',30.5,4.0,f='Kufam-Name',fat=.4); m=down(n); hl=np.clip(m-sh(m,1.*K,-.7*K),0,1); z=inlay(z,m,np.array([.93,.90,.86],'f4'),1.75,.70); z=z+hl[...,None]*np.array([.5,.45,.4],'f4')*.5+G(m,10*K)[...,None]*LIT*.10
# ---- burnt into the reed; the one that is played glows
def onpipe(px,h=R0):
    x=0.
    for _ in range(12): zz=ZB+x*math.sin(PITCH)+h*math.cos(PITCH); x+=((U(px,FY,zz)[0]-PIV)+h*math.sin(PITCH)-x*math.cos(PITCH))/math.cos(PITCH)
    y_=U(0,FY+10,1.45)[1]+x*math.sin(math.radians(.8)); zz=ZB+x*math.sin(PITCH)+h*math.cos(PITCH); return P(PIV+x*math.cos(PITCH)-h*math.sin(PITCH),y_,zz)
add=np.zeros((H,W),'f4'); white=np.zeros((H,W),'f4'); dark=np.ones((H,W,1),'f4'); a,b=onpipe(100),onpipe(900); slope=math.degrees(math.atan2(a[1]-b[1],b[0]-a[0])); WHERE=[]
for px,t in ((86,'NEY'),(190,'LOW NEY'),(322,'BASS NEY')):
    b=new(); x,y=onpipe(px); WHERE.append((x,y+4)); lay=Image.new('L',(int(190*k),int(50*k)),0); put(lay,95,25,t,20,1.8,fat=.4); lay=lay.rotate(slope,Image.BICUBIC); b.paste(lay,(int((x-95)*k),int((y-25+4)*k))); m=np.clip(down(b)*(1.08+.10*fib),0,1); hal=(G(m,2.6*K)*.9)[...,None]; z=z*(1-.97*m[...,None])*(1-hal*np.array([.42,.55,.66],'f4')); sc=np.clip(G(m,7*K)*2.6,0,1)[...,None]; dark=dark*(1-sc*np.array([.80,.88,.92],'f4')); add+=1.25*m*(.9+.15*fib)+.34*G(m,3.*K)+.22*G(m,9*K); white+=.42*m
HX=[]
for px in HOLES:      # open holes: the heat inside
    x,y=onpipe(px); y+=4; HX.append((x,y)); q=np.hypot((xx-x)/22.,(yy-y)/20.); add+=1.05*ss(1.02,.55,q)*(.35+.75*np.clip((yy-y+4)/20*.5+.5,0,1))+.20*np.exp(-np.clip(q-1,0,9)/.55)*(q>.9); white+=.42*np.exp(-(q/.52)**2)
# ---- the corona
q=np.hypot(xx-DX,yy-DY)+1e-6; an=np.arctan2(yy-DY,xx-DX); r=np.random.default_rng(12); L=np.zeros_like(an)
for f in range(1,34): L+=r.normal()*np.cos(f*an+r.uniform(0,6.3))/f**.72
L=(L-L.min())/(L.max()-L.min()); fine=np.zeros_like(an)
for f in range(40,190,3): fine+=r.normal()*np.cos(f*an+r.uniform(0,6.3))
fine/=fine.std(); e=(q-DR-1)/100; out=ss(-.030,.004,e); E=np.clip(e,0,9)
def corona(a,l,far): c=out*(1.9*np.exp(-E/.030)*(a<1.01)+.60*a*np.exp(-E/(.055+l*L**1.6))*(1+.22*fine*ss(.02,.15,e))+far*np.exp(-E/.55)); hot=np.exp(-E/.05); return c[...,None]*(np.array([1.,.84,.76],'f4')*hot[...,None]+np.array([1.,.27,.105],'f4')*(1-hot[...,None]))
z=z*(1-.94*(ss(-.06,-.01,e)*ss(.13,.05,e))[...,None])+corona(1.,.16,.12); b_=math.radians(-38); fl=np.exp(-((xx-DX-(DR+2)*math.cos(b_))**2+(yy-DY-(DR+2)*math.sin(b_))**2)/2/7.**2); z=z+fl[...,None]*np.array([1.,.92,.82],'f4')*4.2; z=z*(1-.80*ss(DR-1,DR-9,q))[...,None]
# ---- stones: dark at rest, lit from within, one colour everywhere
cut=lambda x,y,r:(slice(int(max(0,y-r)*K),int((y+r)*K)),slice(int(max(0,x-r)*K),int((x+r)*K)))
def bead(x,y,r,v):
    c=cut(x,y,60); q=np.hypot(xx[c]-x,yy[c]-y); add[c]+=v*(1.15*np.exp(-(q/(r*.9))**4)*(.5+.5*np.clip((yy[c]-y)/r*.5+.6,0,1.2))+.26*np.exp(-q/(r*1.25))); white[c]+=v*.50*np.exp(-(q/(r*.46))**2)
def off(x,y,r): c=cut(x,y,30); q=np.hypot(xx[c]-x,yy[c]-y); z[c]*=1-.62*np.exp(-(q/(r*1.05))**6)[...,None]
z=np.array(z,'f4')
for x in SW: off(x,35.5,7.6); bead(x,35.5,7.2,.95)
onring=lambda n,R=RR:(DX+R*math.sin(math.radians(15*n)),DY-R*math.cos(math.radians(15*n)))
STONE=[P(*U(*onring(n),.03),.045 if n%2==0 else .025) for n in range(24)]
for n,(x,y) in enumerate(STONE): r_=8.6 if n%2==0 else 5.; off(x,y,r_); bead(x,y,9.0 if n%2==0 else 5.4,1.3)
for i in range(11):
    ux,uy=U(KX[i],KY[i],.10)
    for j in range(21): b=math.radians(225-270*j/20); x,y=P(ux+KS*.437*math.cos(b),uy+KS*.437*math.sin(b),.09); off(x,y,3.4); bead(x,y,3.0,1.05)
still=grade(z+bloom(z))+grain; save(still,'panel.jpg',90)
l=z*dark+add[...,None]*LIT*1.45+white[...,None]*np.array([1.,.68,.50],'f4'); save(grade(l+bloom(l))+grain,'lit.jpg',89)
# ---- the sun, when somebody blows: only what is added
c=cut(DX,DY,214); base=z+bloom(z); more=corona(1.9,.34,.30)-corona(1.,.16,.12)*0; full=grade((base+np.maximum(more,0)*ss(2.14,1.55,q/100)[...,None])); d=np.clip(full-grade(base),0,1)[c]; save(d,'corona.jpg',88); print('corona',d.shape,d.max())
# ---- the caps, 24 places, each in a cell of 84 around its knob
C_=84
def cells(q):
    o=[]
    for r_,n,y0,num in ((0,'t',504,6),(6,'u',760,5)):
        im=grade(rd('turn%d_%s%d'%(q,n,q))[...,:3],50,y0); o+=[im[int((KY[r_+i]-y0-C_/2)*K):][:C_*K,int((KX[r_+i]-50-C_/2)*K):int((KX[r_+i]-50+C_/2)*K)] for i in range(num)]
    return np.hstack(o)
at_=np.vstack([cells(q) for q in range(24)]); Image.fromarray((np.clip(at_,0,1)*255+.5).astype('u1')).save(OUT+'/turns.jpg',quality=86,subsampling=2,optimize=True); print('turns',at_.shape)
# ---- the pointer: 37 places, 7.5 degrees apart, each in a cell of 84 around the axis (at the height of the stone); it glows a little by itself
ZP=.36; AX=[P(*U(KX[i],KY[i],.10),ZP) for i in range(11)]; ax=AX[2]; ce=[]
for q_ in range(37):
    p=rd('pointer%d_pt'%q_); a=np.clip(p[...,3],0,1); X,Y=(ax[0]-C_/2-346)*K,(ax[1]-C_/2-504)*K; col=p[...,:3]/np.maximum(a,1e-3)[...,None]; red=np.clip((col[...,0]-col[...,1]*2.2)*6,0,1)*a; col=col+red[...,None]*LIT*1.5; gl=(G(red.astype('f4'),1.6*K)*.55+G(red.astype('f4'),4*K)*.75)*(1-a); c=grade(col,v=False)*a[...,None]; hz=grade(gl[...,None]*LIT*1.2,v=False); A=np.maximum(a,hz.max(-1)); c=np.maximum(c,hz); ce.append(cv2.warpAffine(np.dstack([c,A]).astype('f4'),np.float32([[1,0,-X],[0,1,-Y]]),(C_*K,C_*K),flags=cv2.INTER_LINEAR))
o=np.hstack(ce); o[...,:3]/=np.maximum(o[...,3:],1e-3); Image.fromarray((np.clip(o,0,1)*255+.5).astype('u1'),'RGBA').save(OUT+'/pointer.png')
# ---- where sand may fly, and how much light there is
w,h=750,480; X,Y=np.meshgrid((np.arange(w)+.5)*2,(np.arange(h)+.5)*2); fr=np.full((h,w),.62,'f4'); sa=np.clip(Q.sand(h,w,X,Y)/8,0,1); fr=np.maximum(fr,.62+.38*cv2.GaussianBlur(sa.astype('f4'),(0,0),14)); fr*=.35+.65*ss(48,92,Y); fr*=1-.72*ss(RR+14,RR-26,np.hypot(X-DX,Y-DY))
for i in range(11): fr*=1-.45*ss(74,48,np.hypot(X-KX[i],Y-KY[i])); fr*=1-.55*ss(74,46,np.abs(X-KX[i]))*ss(24,8,np.abs(Y-KY[i]+88))
li=cv2.GaussianBlur(cv2.resize(raw.mean(-1),(w,h),interpolation=cv2.INTER_AREA),(0,0),40); li=np.clip(.30+.85*li/(li+.20),0,1); Image.fromarray((np.dstack([cv2.GaussianBlur(fr.astype('f4'),(0,0),5),li,li*0])*255).astype('u1')).save(OUT+'/air.png',optimize=True)
f=lambda v:', '.join('%.1ff'%q for q in v)
open(H_+'/../../src/Keys.h','w').write('''/* made by tools/design/assets.py: where things are on the panel */
#pragma once
static constexpr int FOLD[11] = { %s };      /* so often a cap looks the same in one turn */
static constexpr float KNOB_X[11] = { %s }, KNOB_Y[11] = { %s }, AXIS_X[11] = { %s }, AXIS_Y[11] = { %s }, SUN_X = %.1ff, SUN_Y = %.1ff, SUN_R = %.1ff, RING_R = %.1ff, STONE_X[24] = { %s }, STONE_Y[24] = { %s },
    BEAD_X[4] = { %s }, BEAD_Y = 35.5f, HOLE_X[6] = { %s }, HOLE_Y[6] = { %s }, NAME_X[3] = { %s }, NAME_Y[3] = { %s };
'''%(', '.join(map(str,Q.FOLD)),f(KX),f(KY),f(a for a,b in AX),f(b for a,b in AX),DX,DY,DR,RR,f(a for a,b in STONE),f(b for a,b in STONE),f(SW),f(a for a,b in HX),f(b for a,b in HX),f(a for a,b in WHERE),f(b for a,b in WHERE))); print(open(H_+'/../../src/Keys.h').read())
