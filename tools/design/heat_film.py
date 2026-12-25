"""The draft as a film: heat_film.py RENDERDIR OUT.mp4 SECONDS   (or OUT.png TIME for one frame). Needs heat_wind.cpp as /tmp/gui/heat.so"""
import sys,os,json,ctypes as C,numpy as np,cv2,OpenEXR,subprocess
from PIL import Image,ImageDraw,ImageFont,ImageFilter
from scipy import ndimage as nd
H_=os.path.dirname(os.path.abspath(__file__)); R,out=sys.argv[1:3]; F=H_+'/fonts/'
def ex(f):
    with OpenEXR.File(f) as q: c=q.channels(); return c['RGBA' if 'RGBA' in c else 'RGB'].pixels.astype('f4')[...,:3].copy()
base=ex(R+'/look.exr'); H,W=base.shape[:2]; pos,nor=ex(R+'/pos.exr'),ex(R+'/pos_n.exr'); sun,sky,glow=ex(R+'/sun.exr')[...,0]/.8*np.pi,ex(R+'/sky.exr')[...,0]/.8,ex(R+'/glow.exr'); sc=json.load(open(R+'/scene.json')); L=np.load(R+'/land.npz'); x0,x1,y0,y1=L['box']; Zc,Zs=L['Zc'].astype('f4'),L['Zs'].astype('f4')
gj,gi=(pos[...,1]-y0)/(y1-y0)*(Zc.shape[0]-1),(pos[...,0]-x0)/(x1-x0)*(Zc.shape[1]-1); zc=nd.map_coordinates(Zc,[gj,gi],order=1,mode='nearest'); zs=nd.map_coordinates(Zs,[gj,gi],order=1,mode='nearest')
obj=(np.abs(pos[...,2]-zs)>.03)|(pos[...,1]<y0)|(pos[...,1]>y1); obj=nd.binary_dilation(nd.binary_opening(obj,iterations=1),iterations=1)
# away from everything it can lean on, sand does not stay: there the cracks show until the wind brings some
pile=nd.gaussian_filter(np.clip((Zs+.0)/.22,0,1),3); lean=nd.map_coordinates(pile,[gj,gi],order=1,mode='nearest'); zs=zs-.21*(1-lean)
nor[obj]=(0,0,1); nor=nor/np.maximum(1e-6,np.linalg.norm(nor,axis=-1,keepdims=True))
# ---- what is burnt into the wood, and what glows
pm=nd.gaussian_filter(nd.maximum_filter(Zc,size=int(.26/((x1-x0)/Zc.shape[1]))),4); plate=nd.map_coordinates(pm,[gj,gi],order=1,mode='nearest'); GL=.30; S=3; ft=lambda n,s_: ImageFont.truetype(F+n+'.ttf',int(s_*S*W/1500)); k=S*W/1500
def layer(): im=Image.new('L',(W*S,H*S),0); return im,ImageDraw.Draw(im)
def put(d,x,y,t,f,sp=0,anchor='mm'):
    w=[d.textlength(c,font=f)+sp*k for c in t]; w[-1]-=sp*k; X=x*k-(sum(w)/2 if anchor[0]=='m' else 0 if anchor[0]=='l' else sum(w))
    for c,q in zip(t,w): d.text((X,y*k),c,font=f,fill=255,anchor='l'+anchor[1]); X+=q
burn,d=layer(); f=ft('Kufam-Name',18)
for x,t in zip(sc['kx'],('REED','SLIDE','AIR','LIFE','WOOD','VIB','RATE','WARM','ROOM','SIZE','VOLUME')): put(d,x,sc['ky']-74,t,f,1.6)
put(d,586,34,'WÜSTENWIND',ft('Kufam-Name',35),8); g=ft('Kufam-Medium',17); put(d,1262,34,'SCALE',g,1.2,'lm') if False else None
cx,cy,_=sc['disc']; sq=.974; N=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B']
for i,t in enumerate(N): a=np.radians(30*i); put(d,cx+119*np.sin(a),cy-119*np.cos(a)*sq,t,ft('Kufam-Name',19))
tag=Image.open(H_+'/../../res/swtdr34mz-tag.png').convert('RGBA'); a=tag.split()[3] if np.asarray(tag.split()[3]).min()<250 else tag.convert('L'); hh=int(30*k); a=a.resize((int(a.width*hh/a.height),hh),Image.LANCZOS); burn.paste(255,(int(40*k),int(19*k)),a); tagw=a.width/k
for x,t in ((40+tagw+30,'?'),): d.ellipse([(x-13)*k,(34-13)*k,(x+13)*k,(34+13)*k],outline=255,width=int(2*k)); put(d,x,34,t,ft('Kufam-Medium',17))
x=40+tagw+66; d.ellipse([(x-13)*k,(34-13)*k,(x+13)*k,(34+13)*k],outline=255,width=int(2*k)); d.rounded_rectangle([(x-6)*k,29*k,(x+4)*k,39*k],2*k,fill=255); d.arc([(x+1)*k,30*k,(x+8)*k,37*k],-90,90,fill=255,width=int(1.6*k))
lit,e=layer(); g=ft('Kufam-Medium',18)
for x,t in ((806,'SCALE'),(902,'WHITE KEYS'),(1062,'MPE')): put(d,x+15,34,t,ft('Kufam-Name',16),1,'lm')
def coal(dr,x,on): dr.ellipse([(x-6.5)*k,(34-6.5)*k,(x+6.5)*k,(34+6.5)*k],fill=255 if on else 60)
coal(e,806,1); coal(e,1062,1); d.ellipse([(902-6.5)*k,(27.5)*k,(902+6.5)*k,40.5*k],outline=255,width=int(1.6*k))
groove=[1160,15,1466,53]; d.rounded_rectangle([q*k for q in groove],7*k,fill=255); put(e,1300,34,'INIT',ft('Kufam-Medium',20),3); put(e,1424,34,'SAVE',ft('Kufam-Medium',13),1)
for x,s_ in ((1184,-1),(1376,1)): e.polygon([((x+7*s_)*k,34*k),((x-5*s_)*k,27*k),((x-5*s_)*k,41*k)],fill=255)
put(e,cx,cy-26,'D',ft('Kufam-Medium',30)); put(e,cx,cy+6,'HIJAZ',ft('Kufam-Medium',22),2); put(e,cx,cy+34,'SCALE ON',ft('Kufam-Medium',12.5),1.2)
dn=lambda im:np.asarray(im.resize((W,H),Image.LANCZOS)).astype('f4')/255
b=dn(burn); rg=np.random.default_rng(2); fib=nd.gaussian_filter(rg.normal(size=(H,W)),(.7,9)); fib/=fib.std(); eat=np.clip(b*(1.25+.16*fib),0,1); halo=nd.gaussian_filter(b,2.6*W/1500)*.55; mul=(1-.985*eat)[...,None]*(1-halo[...,None]*np.array([.45,.62,.75])); mul=mul.astype('f4')
l=dn(lit); l2=nd.gaussian_filter(l,4*W/1500)*.55+nd.gaussian_filter(l,13*W/1500)*.55
over=np.zeros((H,W,4),'f4'); text=l[...,None]*np.array([6.2,1.75,.30])+l2[...,None]*np.array([1.6,.22,.02])
# the stones of the scale glow: HIJAZ on D
yy,xx=np.mgrid[0:H,0:W].astype('f4'); st=np.zeros((H,W,24),'f4') if False else []
for i in range(24): a=np.radians(15*i); x,y=(cx+162*np.sin(a))*W/1500,(cy-162*np.cos(a)*sq-3.5)*W/1500; q=np.hypot(xx-x,yy-y)/(W/1500); h=10.5 if i%2==0 else 6.2; st.append((np.exp(-(q/(h*.82))**4)*1.0+.22*np.exp(-q/11)))
SC=[4,6,12,14,18,20,0]      # quarter tones from C
lib=C.CDLL('/tmp/gui/heat.so'); V=C.c_void_p; fp=C.POINTER(C.c_float); lib.mk.restype=V; P=lambda a:np.ascontiguousarray(a,'f4').ctypes.data_as(fp)
lib.init.argtypes=[V,C.c_int,C.c_int]+[fp]*10+[V,fp]; lib.step.argtypes=[V,C.c_float,C.c_float]; lib.frame.argtypes=[V,V,C.c_float,fp,fp,fp,fp,C.c_int,C.c_float]
w=lib.mk(); keep=[np.ascontiguousarray(a,'f4') for a in (pos[...,0],pos[...,1],zc,zs,nor,sun,sky,base,np.stack([(lambda g:.30*g*GL/(1+g*GL/.8)+1.5*nd.gaussian_filter(np.minimum(g*GL,2.2),6*W/1500)+.8*nd.gaussian_filter(np.minimum(g*GL,2.2),2.2*W/1500))(glow.max(-1))*k_ for k_ in (1.5,.27,.02)],-1),plate)]; o8=np.ascontiguousarray(obj,'u1'); lib.init(w,W,H,*[P(a) for a in keep],o8.ctypes.data,P(np.array(sc['sun'])))
VAL=[.83,.28,.5,.6,.7,.5,.4,.5,.06,.28,.71]; rings=np.array([[x,sc['ky']+1.0,v] for x,v in zip(sc['kx'],VAL)],'f4')
NOTES=[(1.6,3.2,4,0),(3.2,3.7,6,0),(3.7,4.2,12,0),(4.2,6.6,14,0),(8.0,8.5,18,0),(8.5,9.0,14,0),(9.0,11.6,12,0)]
gust=0.; hole=np.zeros(3,'f4'); lv=np.zeros(24); buf=np.zeros((H,W,3),'u1')
def tick(t,dt):
    global gust
    n=[q for q in NOTES if q[0]<=t<q[1]]; to=.10+.05*np.sin(t*1.3)+(.72+.18*np.sin(t*2.1)+.10*np.sin(t*5.3) if n else 0); gust+=(to-gust)*(1-np.exp(-dt/(.22 if to>gust else .75)))
    for i in range(24): a=.13 if i in SC else 0; a=.22 if i==4 else a; a=1 if n and n[0][2]==i else a; lv[i]+=(a-lv[i])*(1-np.exp(-dt/(.05 if a>lv[i] else .3)))
    hole[0]+=((.9+.2*np.sin(t*9) if n else 0)-hole[0])*(1-np.exp(-dt/(.06 if n else .35))); lib.step(w,dt,float(gust))
def shot():
    g=sum(st[i]*lv[i] for i in range(24) if lv[i]>.004); fl=.94+.06*np.sin(shot.t*7)+.03*np.sin(shot.t*17); over[...,:3]=text*fl+(g[...,None]*np.array([7.5,1.55,.16]) if not np.isscalar(g) else 0); lib.frame(w,buf.ctypes.data,float(gust),P(hole),P(over),P(mul),P(rings),len(rings),float(.95+.25*gust)); return buf
if out.endswith('.png'):
    T=float(sys.argv[3]); t=0; 
    while t<T: tick(t,1/30); t+=1/30
    shot.t=t; cv2.imwrite(out,shot()[...,::-1])
else:
    T=float(sys.argv[3]); pr=subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s',f'{W}x{H}','-r','30','-i','-','-c:v','libx264','-crf','17','-preset','medium','-pix_fmt','yuv420p','-movflags','+faststart',out],stdin=subprocess.PIPE)
    for k_ in range(60): tick(-1,1/30)
    for f_ in range(int(T*30)): t=f_/30; tick(t,1/30); shot.t=t; pr.stdin.write(shot().tobytes())
    pr.stdin.close(); pr.wait()
