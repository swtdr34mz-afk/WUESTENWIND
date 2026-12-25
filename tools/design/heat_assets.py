"""Turns the renders of heat.py / heat_knob.py into the plugin's pictures: heat_assets.py ONEX TWOX ../../res/gui   (also writes src/Keys.h)
   ONEX: pos, sand, glow at 100 %; TWOX: ids, look A-D at 200 %, knob/"""
import sys,os,json,math,numpy as np,cv2,OpenEXR
from PIL import Image,ImageDraw,ImageFont
from scipy import ndimage as nd
H_=os.path.dirname(os.path.abspath(__file__)); A,B,out=sys.argv[1:4]; F=H_+'/fonts/'; os.makedirs(out,exist_ok=True)
def ex(f,n=3): c=OpenEXR.File(f).channels(); return c['RGBA' if 'RGBA' in c else 'RGB'].pixels.astype('f4')[...,:n].copy()
aces=lambda z:np.clip((z*(2.51*z+.03))/(z*(2.43*z+.59)+.14),0,1)**(1/2.2); tone=lambda c:aces(.80*np.maximum(c,0)**1.16)
sc=json.load(open(B+'/scene.json')); K=2; W,H=1500*K,960*K
# ---- the still picture, four parts with soft seams
look=np.zeros((H,W,3),'f4'); ws=np.zeros((H,W,1),'f4')
for n,x,y in (('A',0,0),('B',738,0),('C',0,468),('D',738,468)):
    p=ex(f'{B}/look{n}.exr'); h,w=p.shape[:2]; x*=K; y*=K; r=lambda n,a,b:np.minimum(np.clip((np.arange(n)+.5-4)/40,0,1) if a else 1,np.clip((n-np.arange(n)-.5-4)/40,0,1) if b else 1)*np.ones(n); g=(r(h,y>0,y+h<H)[:,None]*r(w,x>0,x+w<W)[None])[...,None].astype('f4')+1e-6; look[y:y+h,x:x+w]+=p*g; ws[y:y+h,x:x+w]+=g
look/=ws
# no dark crack may run through a word: under VOLUME the wood is whole
x0,x1,y0,y1=1322*K,1434*K,694*K,722*K; w_=look[y0:y1,x0:x1]; c_=cv2.GaussianBlur(cv2.morphologyEx(w_,cv2.MORPH_CLOSE,np.ones((17*K,3),'u1')),(0,0),1.2); m_=cv2.GaussianBlur(np.pad(np.ones((y1-y0-16,x1-x0-16),'f4'),8),(0,0),4)[...,None]; look[y0:y1,x0:x1]=np.where(c_>w_*1.12,c_,w_)*m_+w_*(1-m_)
S=2; k=S*K; ft=lambda n,s: ImageFont.truetype(F+n+'.ttf',int(s*k)); burn=Image.new('L',(W*S,H*S),0); d=ImageDraw.Draw(burn)
def put(x,y,t,f,sp=0,anchor='mm'):
    w=[d.textlength(c,font=f)+sp*k for c in t]; w[-1]-=sp*k; X=x*k-(sum(w)/2 if anchor[0]=='m' else 0)
    for c,q in zip(t,w): d.text((X,y*k),c,font=f,fill=255,anchor='l'+anchor[1]); X+=q
for x,t in zip(sc['kx'],('REED','SLIDE','AIR','LIFE','WOOD','VIB','RATE','WARM','ROOM','SIZE','VOLUME')): put(x,sc['ky']-74,t,ft('Kufam-Name',18),1.6)
put(553,34,'WÜSTENWIND',ft('Kufam-Name',31),7); cx,cy,_=sc['disc']; sq=.974; NAMES=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B']
for i,t in enumerate(NAMES): a=math.radians(30*i); put(cx+119*math.sin(a),cy-119*math.cos(a)*sq,t,ft('Kufam-Name',19))
NEYS=[(-60,150,905,96,.40),(-60,318,1010,268,.50),(-60,522,1032,462,.62)]
for (xa,ya,xb,yb,_),t,x,h in zip(NEYS,('NEY','LOW NEY','BASS NEY'),(142,162,168),(21,22,24)):      # each flute says who it is, along its own slope
    im=Image.new('L',(int(230*k),int(60*k)),0); e=ImageDraw.Draw(im); f_=ft('Kufam-Name',h); w=[e.textlength(c,font=f_)+2.2*k for c in t]; X=115*k-(sum(w)-2.2*k)/2
    for c,q in zip(t,w): e.text((X,30*k),c,font=f_,fill=255,anchor='lm'); X+=q
    im=im.rotate(math.degrees(math.atan2(ya-yb,xb-xa)),Image.BICUBIC); y=ya+(yb-ya)*(x-xa)/(xb-xa)-.5*h; burn.paste(255,(int((x-115)*k),int((y-30)*k)),im)
tag=Image.open(H_+'/../../res/swtdr34mz-tag.png').convert('RGBA'); a=tag.split()[3] if np.asarray(tag.split()[3]).min()<250 else tag.convert('L'); hh=int(30*k); a=a.resize((int(a.width*hh/a.height),hh),Image.LANCZOS); burn.paste(255,(int(40*k),int(19*k)),a); print('tag ends at',40+a.width/k)
COAL=(735,831,983,1076)
for x,t in zip(COAL,('SCALE','WHITE KEYS','SPLIT','MPE')): put(x+15,34,t,ft('Kufam-Name',16),1,'lm'); d.ellipse([(x-7.5)*k,(34-7.5)*k,(x+7.5)*k,(34+7.5)*k],fill=255)
d.rounded_rectangle([q*k for q in (1160,15,1466,53)],7*k,fill=255)
b=np.asarray(burn.resize((W,H),Image.LANCZOS)).astype('f4')/255; rg=np.random.default_rng(2); fib=nd.gaussian_filter(rg.normal(size=(H,W)),(1.4,18)); fib/=fib.std(); eat=np.clip(b*(1.25+.16*fib),0,1)[...,None]; halo=(nd.gaussian_filter(b,2.6*K)*.55)[...,None]; mul=(1-.985*eat)*(1-halo*np.array([.45,.62,.75]))
yy,xx=np.mgrid[0:H,0:W].astype('f4'); ux,uy,vy=xx/W,yy/W,yy/H-.5; vig=1-.75*(lambda t:t*t*(3-2*t))(np.clip((np.sqrt((ux-.5)**2*1.15+vy**2*1.1)*1.35-.36)/(.95-.36),0,1)); hot=np.exp(-((ux-.02)**2*3.2+(uy+.02)**2*7))*.09
light=lambda c,o=0: tone((c+hot[...,None]*np.array([1,.42,.12]))*vig[...,None]+o)
base=light(look*mul); jpg=lambda im,n,q: Image.fromarray((np.clip(im,0,1)*255+.5).astype('u1')).save(f'{out}/{n}.jpg',quality=q,subsampling=0,optimize=False)
jpg(base,'panel',92)
# ---- the same picture with everything alight: the plugin fades from one to the other, hole by hole, stone by stone. Black where nothing ever glows
glow=ex(A+'/glow.exr').max(-1)*.30; g1=.30*glow/(1+glow/.8)+1.5*nd.gaussian_filter(np.minimum(glow,2.2),6)+.8*nd.gaussian_filter(np.minimum(glow,2.2),2.2); g1=cv2.resize(g1,(W,H),interpolation=cv2.INTER_CUBIC).clip(0); g1[int(.66*H):]=0
o=np.zeros((H,W),'f4')
for i in range(24):
    a=math.radians(15*i); x,y=(cx+162*math.sin(a))*K,(cy-162*math.cos(a)*sq-3.5)*K; h=10.5 if i%2==0 else 6.2; q=np.hypot(xx-x,yy-y)/K; o+=np.exp(-(q/(h*.82))**4)+.22*np.exp(-q/11)*(q<44)
for x in COAL: q=np.hypot(xx-x*K,yy-34*K)/K; o+=np.exp(-(q/6.2)**6)*.9+.16*np.exp(-q/7)*(q<26)
lit=light(look*mul+1.1*g1[...,None]*np.array([1.5,.27,.02]),o[...,None]*np.array([7.5,1.55,.16])); diff=nd.gaussian_filter(np.abs(lit-base).max(-1),3); on=np.clip(nd.maximum_filter(diff,9)*60,0,1)[...,None]; jpg(lit*on,'lit',88)
# ---- who is where
ids=np.rint(ex(B+'/ids.exr')[...,0]).astype(int); half=lambda m: cv2.resize(m.astype('f4'),(1500,960),interpolation=cv2.INTER_AREA)
Image.fromarray((np.stack([half(ids==i) for i in (1,2,3)],-1)*255).astype('u1')).save(out+'/who.png')
thing=cv2.morphologyEx((ids>0).astype('u1'),cv2.MORPH_OPEN,cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(27,27))); thing=np.maximum(thing,(ids>0)&(ids<4)); ground=1-half(thing)
# ---- the land
Y=np.arange(960)[:,None]; st=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
pos,nor=ex(A+'/pos.exr'),ex(A+'/pos_n.exr'); sun,sky=ex(A+'/sun.exr')[...,0]/.8*np.pi,ex(A+'/sky.exr')[...,0]/.8; L=np.load(A+'/land.npz'); x0,x1,y0,y1=L['box']; Zc,Zs=L['Zc'].astype('f4'),L['Zs'].astype('f4'); gj,gi=(pos[...,1]-y0)/(y1-y0)*(Zc.shape[0]-1),(pos[...,0]-x0)/(x1-x0)*(Zc.shape[1]-1); at=lambda m: nd.map_coordinates(m,[gj,gi],order=1,mode='nearest')
zc,zs=at(Zc),at(Zs); lean=at(nd.gaussian_filter(np.clip(Zs/.22,0,1),3)); zs=zs-.21*(1-lean); plate=at(nd.gaussian_filter(nd.maximum_filter(Zc,size=int(.26/((x1-x0)/Zc.shape[1]))),4)); n_=rg.normal(size=plate.shape); n_=nd.gaussian_filter(n_,(5,3)); plate=plate+(nd.gaussian_filter(plate,22)+.05*n_/n_.std()-plate)*st(572,600,Y); off=ground<.02; nor[off]=(0,0,1); nor/=np.maximum(1e-6,np.linalg.norm(nor,axis=-1,keepdims=True)); SUN=np.array(sc['sun']); dd=nor@SUN; sf=np.where(dd>.03,np.clip(sun/np.maximum(dd,.03),0,1.1),np.clip(sun/.03,0,1))
near=nd.distance_transform_edt(off,return_distances=False,return_indices=True); fill=lambda m: m[near[0],near[1]]      # under the things lies what lies beside them, so nothing bleeds at their edges
h2=lambda m: cv2.resize(fill(m).astype('f4'),(750,480),interpolation=cv2.INTER_AREA); u8=lambda m: np.clip(np.rint(m*255),0,255).astype('u1')
z16=np.clip((h2(zs)+.8)/2.0*65535,0,65535).astype('u2'); vd=cv2.resize(vig,(750,480),interpolation=cv2.INTER_AREA)
Image.fromarray(np.stack([(z16>>8).astype('u1'),(z16&255).astype('u1'),u8((h2(plate)+.8)/2.0)],-1)).save(out+'/land1.png')
Image.fromarray(np.stack([u8(h2(sf)/1.1),u8(h2(sky)/1.3),u8(vd)],-1)).save(out+'/land2.png')
Image.fromarray(np.stack([u8(h2(np.clip(nor[...,0]/nor[...,2],-1.5,1.5))/3+.5),u8(h2(np.clip(nor[...,1]/nor[...,2],-1.5,1.5))/3+.5),np.zeros((480,750),'u1')],-1)).save(out+'/land3.png')
XX=np.arange(1500)[None]; names=sum(np.exp(-(((XX-x)/78)**4+((Y-y)/22)**4)) for x,y in ((142,128),(162,295),(168,496))); ondisc=1-st(196,214,np.hypot(XX-cx,(Y-cy)/sq)); free=(1-.38*(1-ground))*(1-.45*ondisc)*(1-.6*names)*(1-st(600,694,Y))*(.0+st(70,104,Y)); b1=cv2.resize(look,(1500,960),interpolation=cv2.INTER_AREA)[...,0]; li=.22+.50*np.where(ground>.5,np.clip(sf,0,1),np.clip(b1*.8,.2,1)); li=nd.gaussian_filter(li,1)
lam=lambda n: np.maximum(.04,(n@SUN)); g2=[cv2.resize(h2(np.clip(nor[...,i]/nor[...,2],-1.5,1.5)),(1500,960),interpolation=cv2.INTER_LINEAR) for i in (0,1)]; soft=np.dstack([g2[0],g2[1],np.ones_like(g2[0])]); soft/=np.linalg.norm(soft,axis=-1,keepdims=True); fine=np.clip((lam(nor)/lam(soft))**.55,.6,1.4); fine[off]=1; Image.fromarray(u8((fine-.6)/.8)).save(out+'/fine.jpg',quality=88)
Image.fromarray(np.stack([u8((zc+.5)/.8),u8(ground),u8(free)],-1)).save(out+'/clay.png'); Image.fromarray(u8((li-.16)/.8)).save(out+'/air.jpg',quality=90)
# ---- the knob: its light stands still, its grain turns
B12=[ex(f'{B}/knob/body{i:03d}.exr',4) for i in range(12)]; n=B12[0].shape[0]; al=np.mean([b[...,3] for b in B12],0); t12=[tone(b[...,:3]/np.maximum(b[...,3:],1e-3)) for b in B12]; ys,xs=np.where((np.mean([b[...,0] for b in B12],0)>.02)); top=B12[0][...,3]>.5
y_,x_=np.mgrid[0:n,0:n].astype('f4'); best=None
for ccx in np.arange(n/2-6,n/2+6.1,.5):      # the axis: the place about which picture 0 turned by 90 degrees fits picture 3 best
    for ccy in np.arange(n/2-10,n/2+4.1,.5):
        M=cv2.getRotationMatrix2D((float(ccx),float(ccy)),-90,1); q=cv2.warpAffine(t12[0][...,0],M,(n,n)); m=np.hypot(x_-ccx,y_-ccy)<56; e=1-np.corrcoef(nd.gaussian_filter(q-nd.gaussian_filter(q,6),.7)[m],nd.gaussian_filter(t12[3][...,0]-nd.gaussian_filter(t12[3][...,0],6),.7)[m])[0,1]
        if best is None or e<best[0]: best=(e,ccx,ccy)
print('knob axis',best,'of',n); _,ax,ay=best; Lm=np.exp(np.mean([np.log(np.maximum(q,.004)) for q in t12],0)); rr=np.hypot(x_-ax,y_-ay); D=np.zeros((n,n,3))
for i in range(12): M=cv2.getRotationMatrix2D((ax,ay),30*i,1); D+=cv2.warpAffine(np.log(np.maximum(t12[i],.004)/Lm),M,(n,n),flags=cv2.INTER_CUBIC,borderMode=cv2.BORDER_REPLICATE)
sharp=np.log(np.maximum(t12[0],.004)/Lm); mean=D/12; det=np.where((rr<80)[...,None],sharp,0); det*=1-st(68,78,rr)[...,None]; print('turned mean against picture 0, corr',np.corrcoef(mean[rr<60].ravel(),sharp[rr<60].ravel())[0,1])
Image.fromarray(np.dstack([(np.clip(Lm,0,1)*255).astype('u1'),(np.clip(al,0,1)*255).astype('u1')])).save(out+'/knob.png'); Image.fromarray(np.clip(np.exp(det)*100,0,255).astype('u1')).save(out+'/grain.png')
p=ex(f'{B}/knob/pointer.exr',4); pa=p[...,3]; col=tone(p[...,:3]/np.maximum(pa[...,None],1e-3)); Image.fromarray(np.dstack([(col*255).astype('u1'),(np.clip(pa,0,1)*255).astype('u1')])).save(out+'/pointer.png')
# ---- where things are
T,DIST=math.radians(13),34.
def U(px,py,z=0.): a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); ct,s_=math.cos(T),math.sin(T); d=(a,s_+b*ct,-ct+b*s_); t=(z-ct*DIST)/d[2]; return a*t,-s_*DIST+d[1]*t
def P(x,y,z): ct,s_=math.cos(T),math.sin(T); v=(x,y+s_*DIST,z-ct*DIST); dep=v[1]*s_-v[2]*ct; return 750+100*DIST*x/dep,480-100*DIST*(v[1]*ct+v[2]*s_)/dep
HL=[.40,.47,.54,.65,.72,.79]; X=[];YY=[]
for xa,ya,xb,yb,r in NEYS:
    a,c=U(xa,ya),U(xb,yb); L_=math.dist(a,c); an=math.atan2(c[1]-a[1],c[0]-a[0]); q=[P(a[0]+L_*h*math.cos(an),a[1]+L_*h*math.sin(an),r*1.24) for h in HL]; X.append([v[0] for v in q]); YY.append([v[1] for v in q])
f1=lambda v:'{ '+', '.join('%.1ff'%x for x in v)+' }'
open(H_+'/../../src/Keys.h','w').write('/* made by tools/design/heat_assets.py: where the holes, the disc and the knobs are on the panel */\n#pragma once\nstatic constexpr float HOLE_X[3][6] = { %s };\nstatic constexpr float HOLE_Y[3][6] = { %s };\nstatic constexpr float RAD[3] = { 14.4f, 18.0f, 22.3f }, DISC[6] = { %.1ff, %.1ff, 200.0f, 162.0f, 119.0f, 80.0f }, KNOB_X[11] = %s, KNOB_Y = %.1ff, KNOB_AXIS[3] = { %.1ff, %.1ff, %.1ff };\n'%(', '.join(map(f1,X)),', '.join(map(f1,YY)),cx,cy,f1(sc['kx']),sc['ky'],ax,ay,n))
print(open(H_+'/../../src/Keys.h').read())
