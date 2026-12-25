"""The app icon: the SWTD mark in this plugin's own colour, the short name.  icon.py TEMPLATE.png OUT.png NAME r g b"""
import sys, numpy as np; from PIL import Image, ImageDraw, ImageFont
t,o,n=sys.argv[1:4]; c=np.array([int(v) for v in sys.argv[4:7]],float); a=np.asarray(Image.open(t).convert('RGBA')).astype(float); bg=np.array([10,12,13.]); w=((a[...,:3]-bg).max(2)/(255-bg[0])).clip(0,1)[...,None]
b=a.copy(); b[...,:3]=bg*(1-w)+c*w*1.02; b=b.clip(0,255); S=a.shape[0]; b[int(S*.665):int(S*.90),int(S*.14):int(S*.86),:3]=bg; im=Image.fromarray(b.astype('uint8')); d=ImageDraw.Draw(im); s=int(S*.17)
while True:
    f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',s); x=d.textbbox((0,0),n,font=f)
    if x[2]-x[0]<S*.74: break
    s-=2
d.text((S/2,S*.80),n,font=f,fill=tuple(int(v) for v in c)+(255,),anchor='mm'); im.save(o)
