"""The panel as it will look in use, from one render of scene.py: writing, values, what glows. draft.py IN.exr OUT.png [scale 1|2]"""
import sys,os,math,re,numpy as np,cv2,OpenEXR
from PIL import Image,ImageDraw,ImageFont
from scipy import ndimage as nd
H_=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H_); import ornament as Q; F=H_+'/fonts/'; K=int(sys.argv[3]) if len(sys.argv)>3 else 1; W,H=1500*K,960*K; S=4 if K==1 else 2; k=S*K
c=OpenEXR.File(sys.argv[1]).channels(); z=c['RGBA' if 'RGBA' in c else 'RGB'].pixels[...,:3].astype('f4').copy()
if z.shape[1]!=W: z=cv2.resize(z,(W,H),interpolation=cv2.INTER_CUBIC).clip(0)
src=open(H_+'/scene.py').read(); VAL,SW,HOLES,NAMES=(eval(re.search(r'\b'+n+r'=(\([^)]*\))',src)[1]) for n in ('VAL','SW','HOLES','NAMES')); KX,KY,DX,DY,DR,RR=Q.KX,Q.KY,Q.DX,Q.DY,Q.DR,Q.RR
T,DIST,PITCH,PIV,R0,ZB,FY,KS=math.radians(13),34.,math.radians(9),-7.9,.80,.80,226,1.10; ct,s_=math.cos(T),math.sin(T)
def P(x,y,h): v=(x,y+s_*DIST,h-ct*DIST); dep=v[1]*s_-v[2]*ct; return 750+100*DIST*x/dep,480-100*DIST*(v[1]*ct+v[2]*s_)/dep
def U(px,py,h=0.): a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); d=(a,s_+b*ct,-ct+b*s_); t=(h-ct*DIST)/d[2]; return a*t,-s_*DIST+d[1]*t
ss=Q.ss; LIT=np.array([1.,.235,.070]); SER='Kufam-Medium'; font=lambda n,s:ImageFont.truetype(F+n+'.ttf',int(s*k)); new=lambda:Image.new('L',(W*S,H*S),0)
def put(im,x,y,t,s,sp=0,anchor='m',f=SER,v=255,fat=0.):
    d=ImageDraw.Draw(im); f=font(f,s); w=[d.textlength(q,font=f)+sp*k for q in t]; w[-1]-=sp*k; X=x*k-(sum(w)/2 if anchor=='m' else 0); b=f.getbbox('H'); oy=(b[1]+b[3])/2
    for q,a in zip(t,w): d.text((X,y*k-oy),q,font=f,fill=v,stroke_width=int(fat*k),stroke_fill=v); X+=a
    return sum(w)/k
down=lambda im:np.asarray(im.resize((W,H),Image.LANCZOS)).astype('f4')/255
rg=np.random.default_rng(2); fib=Q.field((H,W),5*K,5*K,3,3); yy,xx=np.mgrid[0:H,0:W].astype('f4'); xx=(xx+.5)/K; yy=(yy+.5)/K
# ---- silver, laid into the tray
g=new(); tag=Image.open(H_+'/../../res/swtdr34mz-tag.png').convert('RGBA'); a=tag.split()[3]; hh=int(28*k); a=a.resize((int(a.width*hh/a.height),hh),Image.LANCZOS); g.paste(255,(int(40*k),int(22*k)),a)
for x,t in zip(SW,('SCALE','WHITE KEYS','SPLIT','MPE')): put(g,x+17,36,t,15.5,.6,'l',fat=.15)
for i,t in enumerate(NAMES): put(g,KX[i],KY[i]-88,t,17.5,1.3,fat=.25)
d=ImageDraw.Draw(g)
for x in (330,366): d.ellipse([(x-13)*k,(36-13)*k,(x+13)*k,(36+13)*k],outline=235,width=int(1.7*k))
put(g,330,36,'?',17); X,Y=366-7.6,36-6.4; q=lambda p:[((X+u*.95)*k,(Y+v*.95)*k) for u,v in p]; d.polygon(q([(1.2,3.6),(11.8,3.6),(11.8,8.4),(11,10.8),(9.6,11.9),(8,12.2),(5,12.2),(3.4,11.9),(2,10.8),(1.2,8.4)]),fill=235); d.rounded_rectangle([*q([(.4,2.2)])[0],*q([(12.6,4)])[0]],.7*k,fill=235); d.arc([*q([(9.6,4.4)])[0],*q([(15.2,8.6)])[0]],-95,95,fill=235,width=int(1.5*k))
def inlay(z,m,col,gain=1.5,floor=.42):
    lum=nd.gaussian_filter(z.max(-1),14*K); L=(floor+.9*lum/(lum+.22))[...,None]; edge=np.clip(nd.shift(m,(1.0*K,-1.*K),order=1)-m,0,1)[...,None]; z=z*(1-.75*edge); return z*(1-m[...,None])+m[...,None]*col*(1+.06*fib[...,None])*L*gain
halo=nd.gaussian_filter(down(g),5*K)[...,None]; z=z*(1-np.clip(halo*1.1,0,.62)); z=inlay(z,down(g),np.array([.86,.83,.79]))
n=new(); put(n,541,37,'WÜSTENWIND',30.5,4.0,f='Kufam-Name',fat=.4); m=down(n); hl=np.clip(m-nd.shift(m,(1.*K,-.7*K),order=1),0,1); z=inlay(z,m,np.array([.93,.90,.86]),1.75,.70); z=z+hl[...,None]*np.array([.5,.45,.4])*.5+nd.gaussian_filter(m,10*K)[...,None]*LIT*.10
# ---- burnt into the reed; the one that is played glows
def onpipe(px,h=R0):
    x=0.
    for _ in range(12): zz=ZB+x*math.sin(PITCH)+h*math.cos(PITCH); x+=((U(px,FY,zz)[0]-PIV)+h*math.sin(PITCH)-x*math.cos(PITCH))/math.cos(PITCH)
    yy_=U(0,FY+10,1.45)[1]+x*math.sin(math.radians(.8)); zz=ZB+x*math.sin(PITCH)+h*math.cos(PITCH); return P(PIV+x*math.cos(PITCH)-h*math.sin(PITCH),yy_,zz)
add=np.zeros((H,W),'f4'); white=np.zeros((H,W),'f4'); a,b=onpipe(100),onpipe(900); slope=math.degrees(math.atan2(a[1]-b[1],b[0]-a[0])); print('slope',slope,a,b)
for px,t,on in ((86,'NEY',1.),(190,'LOW NEY',0.),(322,'BASS NEY',0.)):
    b=new(); x,y=onpipe(px); lay=Image.new('L',(int(190*k),int(50*k)),0); put(lay,95,25,t,20,1.8,fat=.4); lay=lay.rotate(slope,Image.BICUBIC); b.paste(lay,(int((x-95)*k),int((y-25+4)*k))); m=np.clip(down(b)*(1.08+.10*fib),0,1); hal=(nd.gaussian_filter(m,2.6*K)*.9)[...,None]; z*=(1-.97*m[...,None])*(1-hal*np.array([.42,.55,.66])); sc_=np.clip(nd.gaussian_filter(m,7*K)*2.6,0,1)[...,None]*on; z*=1-sc_*np.array([.80,.88,.92]); add+=on*(1.25*m*(.9+.15*fib)+.34*nd.gaussian_filter(m,3.*K)+.22*nd.gaussian_filter(m,9*K)); white+=on*.42*m
for i,px in enumerate(HOLES):      # open holes: the heat inside
    x,y=onpipe(px); q=np.hypot((xx-x)/22.,(yy-y-4)/20.); on=(0,0,0,0,1,1)[i]; add+=on*(1.05*ss(1.02,.55,q)*(.35+.75*np.clip((yy-y)/20*.5+.5,0,1))+.20*np.exp(-np.clip(q-1,0,9)/.55)*(q>.9)); white+=on*.42*np.exp(-(q/.52)**2)
# ---- the corona
q=np.hypot(xx-DX,yy-DY)+1e-6; an=np.arctan2(yy-DY,xx-DX); r=np.random.default_rng(12); L=np.zeros_like(an); 
for f in range(1,34): L+=r.normal()*np.cos(f*an+r.uniform(0,6.3))/f**.72
L=(L-L.min())/(L.max()-L.min()); fine=np.zeros_like(an)
for f in range(40,190,3): fine+=r.normal()*np.cos(f*an+r.uniform(0,6.3))
fine/=fine.std(); e=(q-DR-1)/100; out=ss(-.030,.004,e); cor=out*(1.9*np.exp(-np.clip(e,0,9)/.030)+.60*np.exp(-np.clip(e,0,9)/(.055+.16*L**1.6))*(1+.22*fine*ss(.02,.15,e))+.12*np.exp(-np.clip(e,0,9)/.55)); hot=np.exp(-np.clip(e,0,9)/.05); z=z*(1-.94*(ss(-.06,-.01,e)*ss(.13,.05,e))[...,None])+cor[...,None]*(np.array([1.,.84,.76])*hot[...,None]+np.array([1.,.27,.105])*(1-hot[...,None]))
b_=math.radians(-38); fl=np.exp(-((xx-DX-(DR+2)*math.cos(b_))**2+(yy-DY-(DR+2)*math.sin(b_))**2)/2/7.**2); z+=fl[...,None]*np.array([1.,.92,.82])*4.2; z*=(1-.80*ss(DR-1,DR-9,q))[...,None]
# ---- what glows: carnelian, lit from within, one colour everywhere
def bead(x,y,r,v):
    q=np.hypot(xx-x,yy-y); s=q<r*6; add[s]+=v*(1.15*np.exp(-(q[s]/(r*.9))**4)*(.5+.5*np.clip((yy[s]-y)/r*.5+.6,0,1.2))+.26*np.exp(-q[s]/(r*1.25))); white[s]+=v*.50*np.exp(-((q[s])/(r*.46))**2)
def off(x,y,r): q=np.hypot(xx-x,yy-y); m=np.exp(-(q/(r*1.05))**6)[...,None]; z[:]=z*(1-.62*m)
for x,on in zip(SW,(1,0,1,1)): bead(x,35.5,7.2,.95) if on else off(x,35.5,7.6)
SC=[0,1,4,5,7,8,10]; ROOT=2; tones=[(ROOT+t)%12 for t in SC]; TN=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B']; onring=lambda n,R:(DX+R*math.sin(math.radians(30*n)),DY-R*math.cos(math.radians(30*n)))
for t in range(12): x,y=onring(t,RR); (bead(x,y-2,7.2 if t!=9 else 9.6,.85 if t!=9 else 1.35) if t in tones else off(x,y-2,8.5))
for i in range(11):
    ux,uy=U(KX[i],KY[i],.10)
    for j in range(21):
        b=math.radians(225-270*j/20); x,y=P(ux+KS*.437*math.cos(b),uy+KS*.437*math.sin(b),.09); on=j/20<=VAL[i]+.001; bead(x,y,3.0,1.05) if on else off(x,y,3.4)
    b=math.radians(225-270*VAL[i]); x,y=P(ux+KS*.205*math.cos(b),uy+KS*.205*math.sin(b),.36); bead(x,y,3.2,.8)
t_=new(); put(t_,1292,36.5,'INIT',22,2.4,fat=.3); put(t_,1429,36,'SAVE',14.5,1.,fat=.2); d=ImageDraw.Draw(t_); [d.polygon([((x-s*5)*k,29*k),((x-s*5)*k,43*k),((x+s*6)*k,36*k)],fill=255) for x,s in ((1194,-1),(1390,1))]
put(t_,DX,DY-8,'HIJAZ',37,3.2,fat=.5); t=down(t_); add+=1.0*t+.30*nd.gaussian_filter(t,3*K)+.42*nd.gaussian_filter(t,8*K); white+=.45*t
tx=new(); dim=new(); put(tx,DX,DY+27,'ON D',17,2.0,fat=.3)
for i,t in enumerate(TN): put(tx if i in tones else dim,*onring(i,107),t,18.5,.4,fat=.35 if i in tones else .1)
z=z+add[...,None]*LIT*1.45+white[...,None]*np.array([1.,.68,.50]); m=down(tx)[...,None]; z=z*(1-m)+m*np.array([.80,.76,.71])*1.1; m=(down(dim)*.55)[...,None]; z=z*(1-m)+m*np.array([.22,.20,.19])
# ---- the eye
b=np.minimum(np.maximum(z-.6,0),4.); small=cv2.resize(b,(W//(4*K),H//(4*K)),interpolation=cv2.INTER_AREA); bl=sum(w*cv2.GaussianBlur(small,(0,0),s_) for s_,w in ((2.5,.10),(8,.07),(26,.075))); z=z+cv2.resize(bl,(W,H),interpolation=cv2.INTER_CUBIC)
ux,uy=xx/1500-.5,yy/960-.5; vig=1-.42*ss(.42,.95,np.sqrt(ux**2*1.1+uy**2*1.05)*1.35); aces=lambda z:np.clip((z*(2.51*z+.03))/(z*(2.43*z+.59)+.14),0,1)**(1/2.2); im=aces(1.02*np.maximum(z*vig[...,None],0)**1.08)
Image.fromarray((np.clip(im+rg.normal(size=(H,W,1))*.0035,0,1)*255+.5).astype('u1')).save(sys.argv[2])
