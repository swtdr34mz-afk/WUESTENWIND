"""Turns the renders into the plugin's pictures.   python3 assets.py RENDERDIR ../../res/gui   (also writes src/Keys.h)"""
import sys, random, json
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy import ndimage as nd
src,out=sys.argv[1:3]; K=2; X0,Y0,WW,HH=50,44,1400,576
def jpg(im,n,q=90): im.save(f'{out}/{n}.jpg',quality=q,subsampling=0)
panel=Image.open(f'{src}/panel.png').convert('RGB'); assert panel.size==(1500*K,960*K)
# traces of use on the deck only, never over a part: dust and a few hair-thin scratches
random.seed(23); wear=Image.new('L',panel.size,0); d=ImageDraw.Draw(wear); PX=lambda i:50+1400/12*(i+.5)
free=lambda x,y: not any(abs(x-PX(i))<62 and 748<y<908 for i in range(12)) and abs(y-734)>12
n=0
while n<170:
    x,y=random.uniform(52,1448),random.uniform(710,936)
    if not free(x,y): continue
    r=random.choice((.5,.5,.6,.8,1.1)); d.ellipse((x*K-r,y*K-r,x*K+r,y*K+r),fill=random.randint(40,120)); n+=1
n=0
while n<9:
    x,y=random.uniform(70,1400),random.uniform(912,934); L=random.uniform(12,46); a=random.uniform(-.2,.2)
    if free(x,y) and free(x+L,y): d.line((x*K,y*K,(x+L)*K,(y+a*L)*K),fill=random.randint(24,46),width=1); n+=1
wear=wear.filter(ImageFilter.GaussianBlur(.6)); panel=Image.composite(Image.new('RGB',panel.size,(206,178,140)),panel,wear.point(lambda v:int(v*.75))); q=np.asarray(panel).astype(float); Y_,X_=np.mgrid[0:q.shape[0],0:q.shape[1]]
for x,y,f in ((1445,933,.50),(1445,713,.62)): q*=(1-(1-f)*np.exp(-((np.hypot(X_/K-x,Y_/K-y)/9.5)**8)))[...,None]     # two screws catch the lamp too hard
panel=Image.fromarray(q.clip(0,255).astype('uint8')); jpg(panel,'panel',91)
# the window gets the frame's corners and the frame's shadow
frame=panel.crop((X0*K,Y0*K,(X0+WW)*K,(Y0+HH)*K))
m=Image.new('L',(WW*K*2,HH*K*2),0); ImageDraw.Draw(m).rounded_rectangle((2*K*2,2*K*2,(WW-2)*K*2,(HH-2)*K*2),11*K*2,fill=255); m=m.resize((WW*K,HH*K),Image.LANCZOS)
yy=np.arange(HH*K)[:,None]/K; xx=np.arange(WW*K)[None]/K; sh=(1-.62*np.exp(-yy/12))*(1-.55*np.exp(-xx/9))*(1-.35*np.exp(-(WW-xx)/9))*(1-.30*np.exp(-(HH-yy)/8))
a=np.asarray(Image.open(f'{src}/desert_dark.png').convert('RGB')).astype(float); jpg(Image.composite(Image.fromarray((a*sh[...,None]).clip(0,255).astype('uint8')),frame,m),'desert',90)
# the light of the holes alone; the disc gets none
k=json.load(open(f'{src}/keys.json')); D=k['disc']; g=np.asarray(Image.open(f'{src}/desert_glow.png').convert('RGB')).astype(float); g=(g-3).clip(0)
g*=(1-np.exp(-((np.hypot(xx-D[0],yy-D[1])/(D[2]*1.02))**12)))[...,None]
st=lambda t:(lambda q:q*q*(3-2*q))(np.clip(t,0,1)); reach=0     # it runs out before the edge of what the plugin redraws (Desert::fit: 120 and 70 units)
for hx,hy in zip(k['holes'],k['holey']): reach=np.maximum(reach,st((xx-hx[0]+116)/70)*st((hx[5]+116-xx)/70)*st((yy-hy[2]+67)/38)*st((hy[2]+67-yy)/38))
g*=reach[...,None]
for hx,hy,r in zip(k['holes'],k['holey'],k['r']):      # the hole itself is drawn by the plugin
    for x,y in zip(hx,hy): g*=(1-.9*np.exp(-((np.hypot(xx-x,yy-y)/(r*.345))**10)))[...,None]
jpg(Image.composite(Image.fromarray(g.clip(0,255).astype('uint8')),Image.new('RGB',(WW*K,HH*K)),m),'glow',88)
v=np.asarray(Image.open(f'{src}/desert_ids.png').convert('L')).astype(float); ids=np.rint(v/51).astype(int); print('ids',np.unique(ids,return_counts=True))
Image.fromarray(np.stack([(nd.gaussian_filter((nd.binary_closing(ids==i+2,iterations=3)).astype(float),.8)*255).round().astype('uint8') for i in range(3)],2)).save(f'{out}/who.png',optimize=True)
# sprites: colour and one alpha; the shadow runs out before the picture's edge
def sprite(im,edge=.22):
    a=np.asarray(im.convert('RGBA')).astype(float); h,w=a.shape[:2]; r=np.hypot(np.arange(w)[None]-w/2+.5,np.arange(h)[:,None]-h/2+.5)/(w/2); fade=np.clip((.99-r)/edge,0,1); al=a[...,3]
    al=np.where(al>=235,al,np.clip((al-5)*1.02,0,255)*fade); return Image.fromarray(np.where(al[...,None]>8,a[...,:3],0).astype('uint8')),Image.fromarray(al.astype('uint8'))
F=[sprite(Image.open(f'{src}/knob{k:02d}.png')) for k in range(96)]; w=F[0][0].size[0]; s=Image.new('RGB',(12*w,8*w))
for q,(c,_) in enumerate(F): s.paste(c,(q%12*w,q//12*w))
jpg(s,'knobs',90); F[0][1].save(f'{out}/knobs_alpha.png')
f=lambda v:', '.join('%.1ff'%x for x in v)
open(f'{out}/../../src/Keys.h','w').write('/* made by tools/design/assets.py: where the holes, the ends and the disc are in the window */\n#pragma once\n'
 +'static constexpr float HOLE_X[3][6] = { %s };\nstatic constexpr float HOLE_Y[3][6] = { %s };\n'%tuple(', '.join('{ '+f(r)+' }' for r in k[n]) for n in ('holes','holey'))
 +'static constexpr float RAD[3] = { %s }, END_X[3] = { %s }, END_Y[3] = { %s }, DISC[6] = { %s };\n'%(f(k['r']),f(k['endx']),f(k['endy']),f(D)))
