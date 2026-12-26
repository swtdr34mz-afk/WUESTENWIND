"""What is engraved and what the wind left: the star pattern of the tray (polygons in contact on the tiling 4.6.12, one twelve-star around the sun), the banks of sand, the caps of the knobs.
   All drawn here. Panel units (1500 x 960)"""
import math,numpy as np,cairocffi as cairo,cv2
from scipy import ndimage as nd
pi=math.pi; KX=[100+148*i for i in range(6)]+[100+148*i for i in range(5)]; KY=[552]*6+[808]*5; DX,DY,DR=1284,295.7,134; RR=172; A=296/4.7320508;      # every knob in the middle of a star (or of the square between two)
TH=math.radians(63)
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((np.asarray(x,'f4')-a)/(b-a),0,1))
def field(shape,sy,sx,seed,octaves=1,gain=.5):
    r=np.random.default_rng(seed); o=np.zeros(shape,'f4'); a=1.; t=0
    for k in range(octaves):
        gy,gx=max(2,int(shape[0]/sy*2**k)+3),max(2,int(shape[1]/sx*2**k)+3); g=cv2.resize(r.normal(size=(gy,gx)).astype('f4'),(shape[1],shape[0]),interpolation=cv2.INTER_CUBIC); o+=a*g; t+=a*a; a*=gain
    return o/o.std()
class Pen:
    def __init__(p,w,h,k,ox=0,oy=0): p.s=cairo.ImageSurface(cairo.FORMAT_A8,w,h); p.c=cairo.Context(p.s); p.c.scale(k,k); p.c.translate(ox,oy); p.c.set_source_rgba(1,1,1,1); p.c.set_line_cap(1); p.c.set_line_join(1)
    def get(p): p.s.flush(); return np.frombuffer(p.s.get_data(),'u1').reshape(p.s.get_height(),p.s.get_stride())[:,:p.s.get_width()].astype('f4')/255
def stars(x0=-160,y0=-160,x1=1660,y1=1120):
    """the lines of the pattern: a list of poly lines (three points each)"""
    a=A; L=a*(2*1.8660254+1); out=[]; ap={4:a/2,6:a*.8660254,12:a*1.8660254}
    def poly(cx,cy,n,rot):
        if not(x0-200<cx<x1+200 and y0-200<cy<y1+200): return
        for i in range(n):
            p=[rot+2*pi*(i+q)/n for q in (0,1)]; m=[(cx+ap[n]*math.cos(b),cy+ap[n]*math.sin(b)) for b in p]; th=TH if n!=4 else math.radians(63)
            d0=(-math.sin(p[0])*math.cos(th)-math.cos(p[0])*math.sin(th),math.cos(p[0])*math.cos(th)-math.sin(p[0])*math.sin(th)); d1=(math.sin(p[1])*math.cos(th)-math.cos(p[1])*math.sin(th),-math.cos(p[1])*math.cos(th)-math.sin(p[1])*math.sin(th))
            det=d0[0]*-d1[1]+d1[0]*d0[1]; bx,by=m[1][0]-m[0][0],m[1][1]-m[0][1]; t=(bx*-d1[1]+d1[0]*by)/det; out.append((m[0],(m[0][0]+t*d0[0],m[0][1]+t*d0[1]),m[1]))
    N=9
    for i in range(-N,N+1):
        for j in range(-N,N+1):
            cx=DX+L*(i+j*.5); cy=DY+L*j*.8660254; poly(cx,cy,12,0.)
            for k in range(3): b=k*pi/3; poly(cx+L/2*math.cos(b),cy+L/2*math.sin(b),4,b)
            for b in (pi/6,pi/2): poly(cx+L/math.sqrt(3)*math.cos(b),cy+L/math.sqrt(3)*math.sin(b),6,b)
    return out
def tray(S=3):
    """height of the metal (0 = engraved ground, 1 = the straps), the grooves, wear"""
    W,H=1500*S,960*S; P=stars(); im=[]
    for w in (9.5,6.6,1.0):
        p=Pen(W,H,S); p.c.set_line_width(w); p.c.set_line_join(0)
        for q in P: p.c.move_to(*q[0]); p.c.line_to(*q[1]); p.c.line_to(*q[2]); p.c.stroke()
        im.append(p.get())
    p=Pen(W,H,S); 
    for r_,w in ((RR+30,1.3),(RR+24,3.2),(RR-24,2.6),(RR+36,.8)): p.c.set_line_width(w); p.c.arc(DX,DY,r_,0,2*pi); p.c.stroke()
    ring=p.get(); p=Pen(W,H,S); p.c.arc(DX,DY,RR+33,0,2*pi); p.c.fill(); disc=p.get(); strap=im[0]*(1-disc); groove=np.clip(im[0]-im[1],0,1)*(1-disc); mid=im[2]*(1-disc)*.6
    # inside the ring: rays, engraved, long and short
    p=Pen(W,H,S); n=144
    for i in range(n): b=2*pi*i/n; l=(RR+17,RR-14) if i%3 else (RR+17,RR-19); p.c.set_line_width(.9 if i%3 else 1.5); p.c.move_to(DX+l[0]*math.cos(b),DY+l[0]*math.sin(b)); p.c.line_to(DX+l[1]*math.cos(b),DY+l[1]*math.sin(b)); p.c.stroke()
    rays=p.get(); return strap,np.maximum(np.maximum(groove,mid),np.maximum(ring,rays*.8)),disc
def sand(ny,nx,x,y):
    """height of the sand in panel units over the tray; below 0 there is none. Banks that run out thin, ripples across the wind"""
    n1=field((ny,nx),ny*.13,nx*.16,5,5,.55); n2=field((ny,nx),ny*.03,nx*.035,6,3); b=np.zeros((ny,nx),'f4')
    for cx,cy,sx,sy,h,a in ((430,384,560,42,27,.03),(960,120,180,26,15,-.05),(1480,96,170,46,24,0),(1530,470,190,80,36,-.35),(1330,800,260,150,40,-.12),(1500,930,300,100,40,0),(820,968,460,40,27,0),(260,982,520,34,26,0),(-20,690,70,190,26,0),(1080,560,90,60,12,-.5)):
        u,v=x-cx,y-cy; u,v=u*math.cos(a)+v*math.sin(a),-u*math.sin(a)+v*math.cos(a); b=np.maximum(b,h*np.exp(-np.abs(u/sx)**2.2-np.abs(v/sy)**1.8))
    b=b*(1+.30*n1+.08*n2)+1.6*n1-5.2; keep=np.full((ny,nx),1.,'f4')
    for kx,ky in zip(KX,KY): keep=np.minimum(keep,ss(66,96,np.hypot(x-kx,(y-ky)))); keep=np.minimum(keep,ss(6,46,np.hypot(np.maximum(np.abs(x-kx)-46,0)*.8,np.maximum(np.abs(y-ky+90)-5,0))+7*n2+5*n1))      # knobs and their names stay free, with no straight edge anywhere
    keep=np.minimum(keep,ss(RR+4,RR+60,np.hypot(x-DX,y-DY))); keep=np.minimum(keep,ss(60,92,y)); b=b*keep-9*(1-keep)
    ph=(x*.80+y*.62+13*field((ny,nx),ny*.20,nx*.13,9,3,.45)+2.*n2)/19.; f=ph%1.; rip=np.where(f<.72,f/.72,(1-f)/.28); rip=rip**1.3; return b+(3.1*rip-1.4)*ss(.5,14,b)
FOLD=(8,12,18,10,16,7,9,11,15,14,13)      # no two alike, and neither five nor six points: those are read as symbols
def cap(k,N,Mr):
    """a dome of silver, seen in polar coordinates: height, what is cut deep"""
    t=np.arange(N)/N*2*pi; r=np.linspace(.003,1,Mr); R,T=np.meshgrid(r,t,indexing='ij'); n=FOLD[k]; S=700; p=Pen(2*S,2*S,S*.98,1/.98,1/.98); c=p.c; c.set_line_join(0); m=max(2,int(round(n*(.36 if n>7 else .29)))); pts=lambda q,o=0:[(q*math.cos(2*pi*(i+o)/n),q*math.sin(2*pi*(i+o)/n)) for i in range(n)]
    for ro,w in ((.86,.040),):
        q=pts(ro); c.set_line_width(w)
        for i in range(n): c.move_to(*q[i]); c.line_to(*q[(i+m)%n]); c.stroke()
    c.set_line_width(.022); c.arc(0,0,.90,0,2*pi); c.stroke(); c.arc(0,0,.36,0,2*pi); c.stroke()
    for x_,y_ in pts(.80,.5): c.arc(x_,y_,.034,0,2*pi); c.fill()
    g=p.get(); u=(R*np.cos(T)*.98+1/.98*.98)*S; v=(R*np.sin(T)*.98+1/.98*.98)*S; g=nd.map_coordinates(g,[v,u],order=1); q=n*max(1,round(36/n)); rope=np.where((R>.915)&(R<.985),np.abs(np.sin(T*q+R*30)),0)      ; return R,T,g,rope
