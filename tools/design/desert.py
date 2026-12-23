"""The window: three neys on wind-rippled sand in the last light, and a brass disc of 24 stones (1 unit = 100 panel units; 14 x 5.76, seen from above).
   python3 desert.py OUTDIR PERCENT SAMPLES dark|glow|ids [x y w h of a part, in panel units]"""
import sys, os, json; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
import numpy as np
out=sys.argv[1]; pct=int(sys.argv[2]); spp=int(sys.argv[3]); what=sys.argv[4]; D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'fonts','')
s=C.reset(6); W,H=14.0,5.76; X=lambda x:x/100-W/2; Y=lambda y:H/2-y/100
# ---- layout in panel units of the window: x of the mouth end, x of the open end, y there and there, radius. The plugin reads holes and stones from src/Keys.h
NEYS=[('NEY',52,742,96,82,.150),('LOW',22,868,232,250,.185),('BASS',-60,948,436,418,.245)]
DISC=(1186,288); R0=1.80; RS=1.40; RN=1.07; RC=.60
HOLES=[.455,.510,.565,.660,.715,.770]
# ---- sand
rng=np.random.default_rng(4); nx,ny=(1500,640) if what!='ids' and pct>40 else (700,300)
gx=np.linspace(-W/2-.4,W/2+.4,nx); gy=np.linspace(-H/2-.4,H/2+.4,ny); xx,yy=np.meshgrid(gx,gy)
def waves(k0,n,seed):
    r=np.random.default_rng(seed); z=np.zeros_like(xx)
    for _ in range(n): a=r.uniform(0,2*np.pi); k=k0*r.uniform(.5,1.6); z+=np.sin(k*(xx*np.cos(a)+yy*np.sin(a))+r.uniform(0,6.28))/n**.5
    return z
warp=.55*waves(.55,7,1)+.16*waves(2.1,9,2)+.035*waves(6,9,3); ph=(xx*1.0+yy*.34+warp)/.40; f=ph-np.floor(ph); prof=np.where(f<.70,.5-.5*np.cos(np.pi*f/.70),.5+.5*np.cos(np.pi*(f-.70)/.30))
amp=.060*(1+.35*waves(.9,6,5)).clip(.35,1.6); Z=amp*prof+.07*waves(.7,6,7)+.004*waves(16,14,8)
def dist(x0,x1,y0,y1):
    ax,ay,bx,by=X(x0),Y(y0),X(x1),Y(y1); t=((xx-ax)*(bx-ax)+(yy-ay)*(by-ay))/((bx-ax)**2+(by-ay)**2); t=t.clip(0,1); return np.hypot(xx-ax-t*(bx-ax),yy-ay-t*(by-ay)),t
for n,x0,x1,y0,y1,r in NEYS:       # the wind has laid sand against them, on the lee side a hollow
    d,t=dist(x0,x1,y0,y1); near=np.exp(-((d/(r*2.1))**2)); bank=.72*r*np.exp(-(((d-r)/(.9*r))**2))*(.75+.45*np.sin(t*23+x1)); Z=Z*(1-.75*near)+bank*(d>r*.5)-.02
dd=np.hypot(xx-X(DISC[0]),yy-Y(DISC[1])); an=np.arctan2(yy-Y(DISC[1]),xx-X(DISC[0]))
Z=np.where(dd<R0+.5,Z*np.clip((dd-R0+.2)/.7,0,1),Z)
cover=.24*np.exp(-(((dd-R0-.10)/.24)**2))*np.clip(np.cos(an+1.0)*.9+.35+.18*np.sin(an*7)+.1*np.sin(an*17),0,1)      # it lies half in the sand
Z=Z+cover-.10*(dd<R0-.16)
if what!='ids':
    me=bpy.data.meshes.new('sand'); v=np.stack([xx,yy,Z],2).reshape(-1,3); i=np.arange(nx*ny).reshape(ny,nx); q=np.stack([i[:-1,:-1],i[:-1,1:],i[1:,1:],i[1:,:-1]],2).reshape(-1,4)
    me.vertices.add(len(v)); me.vertices.foreach_set('co',v.ravel()); me.loops.add(q.size); me.loops.foreach_set('vertex_index',q.ravel()); me.polygons.add(len(q)); me.polygons.foreach_set('loop_start',np.arange(0,q.size,4)); me.polygons.foreach_set('loop_total',np.full(len(q),4)); me.update(); me.validate()
    sand=mat('sand',(.62,.315,.115),.92,0,.55,210,rvar=.04); nt=sand.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new; tc=[n for n in nt.nodes if n.type=='TEX_COORD'][0]
    a=nt.nodes.new('ShaderNodeTexNoise'); a.inputs['Scale'].default_value=340; a.inputs['Detail'].default_value=2; L(tc.outputs['Object'],a.inputs['Vector']); c=nt.nodes.new('ShaderNodeValToRGB'); c.color_ramp.elements[0].position=.30; c.color_ramp.elements[0].color=(.15,.070,.030,1); c.color_ramp.elements[1].position=.72; c.color_ramp.elements[1].color=(.80,.50,.27,1); e=c.color_ramp.elements.new(.5); e.color=(.43,.235,.105,1); L(a.outputs['Fac'],c.inputs['Fac'])
    big=nt.nodes.new('ShaderNodeTexNoise'); big.inputs['Scale'].default_value=.8; big.inputs['Detail'].default_value=4; L(tc.outputs['Object'],big.inputs['Vector']); h=nt.nodes.new('ShaderNodeHueSaturation'); mr=nt.nodes.new('ShaderNodeMapRange'); mr.inputs[1].default_value=.3; mr.inputs[2].default_value=.7; mr.inputs[3].default_value=.72; mr.inputs[4].default_value=1.18; L(big.outputs['Fac'],mr.inputs['Value']); L(mr.outputs[0],h.inputs['Value']); L(c.outputs[0],h.inputs['Color']); L(h.outputs[0],b.inputs['Base Color'])
    link(me,'sand',sand,smooth=True)
    for _ in range(70):      # a few pebbles
        x,y=rng.uniform(-6.9,6.9),rng.uniform(-2.8,2.8); iy,ix=int((y+H/2+.4)/(H+.8)*(ny-1)),int((x+W/2+.4)/(W+.8)*(nx-1))
        if dd[iy,ix]<R0+.12 or any(dist(*[n[k] for k in (1,2,3,4)])[0][iy,ix]<n[5]*1.3 for n in NEYS): continue
        r=.012+.032*rng.random()**3; o=link(lathe([(r*.5,-r*.6),(r*.95,-r*.2),(r,.1*r),(r*.7,r*.6),(.001,r*.8)],mat('peb%d'%_,(.28*rng.uniform(.5,1.5),.16*rng.uniform(.5,1.4),.085),.6,0,.3,80),12),'peb',None,(x,y,Z[iy,ix]),(rng.uniform(-.4,.4),rng.uniform(-.4,.4),rng.uniform(0,6))); o.scale=(1,rng.uniform(.6,1),1)
# ---- cane
def cane(name,a,b_,burn):
    m=wood(name,a,b_,.30,.55,2,1.7); nt=m.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new; src=b.inputs['Base Color'].links[0].from_socket; tc=[n for n in nt.nodes if n.type=='TEX_COORD'][0]
    n=nt.nodes.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=1.6; n.inputs['Detail'].default_value=8; n.inputs['Roughness'].default_value=.7; L(tc.outputs['Object'],n.inputs['Vector']); r=nt.nodes.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].position=.53; r.color_ramp.elements[0].color=(0,0,0,1); r.color_ramp.elements[1].position=.74; r.color_ramp.elements[1].color=(burn,burn,burn,1); L(n.outputs['Fac'],r.inputs['Fac'])
    mx=nt.nodes.new('ShaderNodeMix'); mx.data_type='RGBA'; L(r.outputs[0],mx.inputs['Factor']); L(src,mx.inputs[6]); mx.inputs[7].default_value=(.085,.026,.007,1); L(mx.outputs[2],b.inputs['Base Color']); return m
CA=[cane('c0',(.60,.33,.095),(.86,.58,.23),.65),cane('c1',(.44,.20,.048),(.70,.40,.13),.8),cane('c2',(.21,.075,.018),(.44,.19,.052),.9)]
inner=mat('inner',(.030,.012,.005),.7); dk=mat('dk',(.05,.018,.006),.55,rvar=.05); brass=mat('brass',(.66,.385,.125),.24,1,.06,26,rvar=.12); old=mat('old',(.40,.235,.085),.38,1,.10,22,rvar=.14)
silk=[mat('silk0',(.42,.018,.012),.55,0,.1,60,sheen=.5),mat('silk1',(.012,.10,.115),.55,0,.1,60,sheen=.5),mat('silk2',(.018,.022,.115),.55,0,.1,60,sheen=.5)]
glowm=mat('glowm',(.9,.4,.1),.5,rvar=0,emit=(1,.46,.10),es=9) if what=='glow' else mat('glowm',(.006,.003,.002),.8,rvar=0)
where=[]; allz=[]
for i,(name,x0,x1,y0,y1,r) in enumerate(NEYS):
    a,b=Vector((X(x0),Y(y0),0)),Vector((X(x1),Y(y1),0)); L_=(b-a).length; ang=math.atan2(b.y-a.y,b.x-a.x); z=r*.86; allz.append(z); e=bpy.data.objects.new('ney%d'%i,None); C.sc.collection.objects.link(e); e.location=(a.x,a.y,z); e.rotation_euler=(0,math.radians(90),0); e.rotation_mode='XYZ'
    M=lambda o:(setattr(o,'parent',e),o)[1]
    rr=random.Random(i*7+3); nodes=[L_*(k/9+rr.uniform(-.008,.008)) for k in range(1,9)]; pr=[]; n=260
    for k in range(n+1):
        t=L_*k/n; q=r*(1.045-.075*k/n+.008*math.sin(t*3.1+i)+.004*math.sin(t*11))
        for nd in nodes: d=(t-nd)/(r*.30); q+=r*.085*math.exp(-d*d)-r*.045*math.exp(-((t-nd-r*.42)/(r*.16))**2)
        pr.append((q,t))
    body=link(lathe([(r*.70,.02),(r*.72,0),(pr[0][0]*.93,-.004)]+pr+[(r*.90,L_+.006),(r*.64,L_+.004),(r*.60,L_-.02),(r*.58,L_-.03)],CA[i],128),'body',None); M(body)
    # holes: a real cut through the wall
    bm=bmesh.new()
    for h in HOLES:
        m4=__import__('mathutils').Matrix.Translation((-r,0,L_*h))@__import__('mathutils').Matrix.Rotation(math.radians(90),4,'Y'); bmesh.ops.create_cone(bm,cap_ends=True,segments=48,radius1=r*.335,radius2=r*.335,depth=r*1.35,matrix=m4)
    cm=bpy.data.meshes.new('cut'); bm.to_mesh(cm); bm.free(); cm.materials.append(dk); cut=M(link(cm,'cut',None)); cut.hide_render=True; bo=body.modifiers.new('b','BOOLEAN'); bo.operation='DIFFERENCE'; bo.object=cut; bo.solver='EXACT'; bo.material_mode='TRANSFER' if hasattr(bo,'material_mode') else None
    for h in HOLES:
        g=M(link(lathe([(r*.33,0),(r*.33,.004),(.001,.006)],glowm,40),'pit',None,(-r*.34,0,L_*h),(0,math.radians(-90),0)))
        w=M(link(lathe([(r*.335,-.02),(r*.335,.010),(r*.372,.016),(r*.405,.006),(r*.41,-.02)],dk,56),'rim',None,(-r*1.0,0,L_*h),(0,math.radians(-90),0)))
        if what=='glow': l=bpy.data.lights.new('g','POINT'); l.energy=1.5*(r/.2)**2; l.color=(1,.40,.09); l.shadow_soft_size=r*.25; o=bpy.data.objects.new('g',l); C.sc.collection.objects.link(o); M(o); o.location=(-r*1.55,0,L_*h)
        where.append((i,h))
    def wind(t,w,m,k=.012,c=None):      # wound thread, turn by turn
        th=.020+.012*r; cnt=max(3,int(w/th)); R=lambda t:min(pr,key=lambda p:abs(p[1]-t))[0]; p=[(R(t)-.01,t)]
        for j in range(cnt):
            for u in (0,.2,.5,.8): p.append((R(t+(j+u)*th)+k*(.25+math.sin(math.pi*u)*1.0),t+(j+u)*th))
        p.append((R(t+cnt*th)-.01,t+cnt*th)); M(link(lathe(p,m,72),'silk',None))
    wind(.05,.30*(r/.18),silk[i]); wind(L_*.415,.12,silk[(i+1)%3]); wind(L_-.36*(r/.18),.24*(r/.18),silk[i])
    for t in (.03,L_*.415-.035,L_*.415+.17,L_-.022): rad=min(pr,key=lambda p:abs(p[1]-t))[0]; M(link(lathe([(rad-.01,t-.022),(rad+.013,t-.020),(rad+.020,t),(rad+.013,t+.020),(rad-.01,t+.022)],brass,72),'ring',None))
    if i==2:      # carved bands on the long one
        for t in (L_*.30,L_*.86):
            rad=min(pr,key=lambda p:abs(p[1]-t))[0]
            for k in range(-7,8):
                a_=math.radians(180+k*13); M(box((rad+.001)*math.cos(a_),(rad+.001)*math.sin(a_),t,.012,.030,.13,dk,.004,(0,0,a_)))
    for o in e.children_recursive: o.pass_index=i+1
    e.rotation_euler=(0,0,0); from mathutils import Matrix
    e.matrix_world=Matrix.Translation((a.x,a.y,z))@Matrix.Rotation(ang,4,'Z')@Matrix.Rotation(math.radians(90),4,'Y')
# ---- the disc of the scales
cx,cy=X(DISC[0]),Y(DISC[1]); zt=.055; dp=[]
def dl(prof,m,n=256,ms=None): return link(lathe([(p[0],p[1]+zt)+tuple(p[2:]) for p in prof],m,n,ms),'disc',None,(cx,cy,0))
plate=turned('plate',(.38,.205,.066),.40,.80,60)
dl([(R0,-.2),(R0,.02),(R0-.02,.055),(R0-.06,.070),(R0-.11,.066),(R0-.14,.045),(R0-.155,.012),(RC+.20,.010),(RC+.19,.030),(RC+.15,.052),(RC+.09,.060),(RC+.045,.048),(RC+.02,-.02),(RC,-.05)],brass,256)
dl([(R0-.14,-.02),(R0-.15,.014),(RC+.17,.014),(RC+.1,-.02)],plate,256)
engr=mat('engr',(.012,.006,.002),.6,rvar=0); hi=mat('hi',(.96,.70,.32),.16,1,rvar=.03)
def ringl(r,w,m,h=.017): dl([(r-w/2,0),(r-w/2,h),(r+w/2,h),(r+w/2,0)],m,256)
for r,w in ((R0-.19,.010),(RS+.135,.008),(RS-.135,.008),(RN-.125,.010),(RC+.235,.010)): ringl(r,w,engr)
P=lambda r,k:(cx+r*math.sin(2*math.pi*k/24),cy+r*math.cos(2*math.pi*k/24))
def stroke(p,q,w,m,z=.016): box((p[0]+q[0])/2,(p[1]+q[1])/2,zt+z,math.hypot(q[0]-p[0],q[1]-p[1]),w,.004,m,0,(0,0,math.atan2(q[1]-p[1],q[0]-p[0])))
for k in range(96): 
    if k%4: r0=R0-.185; stroke(P(r0,k/4),P(r0-.045,k/4),.007,engr)
for k in range(12):      # a twelve-pointed star between names and glass
    for st in (4,5): stroke(P(RC+.335,2*k),P(RC+.335,2*k+2*st),.0075,engr) if False else None
    stroke(P(RN-.125,2*k),P(RC+.235,2*k+1),.010,engr); stroke(P(RN-.125,2*k),P(RC+.235,2*k-1),.010,engr); stroke(P(RN-.125,2*k+1),P(RC+.235,2*k+1),.006,engr)
stone=mat('stone',(.10,.040,.010),.08,0,rvar=.02,coat=1); fnt=bpy.data.fonts.load(D+'Barlow-Bold.ttf'); ink=mat('ink',(.012,.005,.0015),.5,rvar=0)
for k in range(24):
    p=P(RS,k); r=.088 if k%2==0 else .050
    link(lathe([(r+.034,zt+.0),(r+.032,zt+.028),(r+.016,zt+.042),(r+.004,zt+.034),(r,zt+.004)],hi,48),'set',None,(*p,0)); link(lathe([(r,zt+.004),(r*.97,zt+.026),(r*.7,zt+.048),(r*.35,zt+.058),(.001,zt+.061)],stone,40),'stone',None,(*p,0))
    if k%2==0:
        c=bpy.data.curves.new('t','FONT'); c.body=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'][k//2]; c.font=fnt; c.size=.205; c.align_x='CENTER'; c.align_y='CENTER'; c.extrude=.002; o=bpy.data.objects.new('t',c); C.sc.collection.objects.link(o); q=P(RN+.012,k); o.location=(q[0],q[1]-.0,zt+.016); c.materials.append(ink)
glass=mat('glass',(.006,.004,.003),.55,0,rvar=0); dl([(RC+.03,-.02),(RC,.022),(RC*.8,.036),(RC*.45,.046),(.001,.050)],glass,128)
for o in C.sc.objects:
    if o.pass_index==0: o['bg']=1
# ---- light
if what=='ids':
    for i in range(4):
        m=bpy.data.materials.new('id%d'%i); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); e=nt.nodes.new('ShaderNodeEmission'); v=(i+1)*.2; e.inputs[0].default_value=(v,v,v,1); u=nt.nodes.new('ShaderNodeOutputMaterial'); nt.links.new(e.outputs[0],u.inputs[0]); globals()['id%d'%i]=m
    for o in list(C.sc.objects):
        if o.type in('MESH','FONT') and not o.hide_render:
            if o.type=='FONT': bpy.data.objects.remove(o); continue
            o.data=o.data.copy(); o.data.materials.clear(); o.data.materials.append(globals()['id%d'%(o.pass_index if o.pass_index else 0)])
            for p in o.data.polygons: p.material_index=0
            for md in list(o.modifiers): o.modifiers.remove(md)
    box(0,0,-1,40,40,.1,globals()['id0'],0); C.sc.view_settings.view_transform='Raw'; C.sc.view_settings.look='None'; C.sc.cycles.use_denoising=False
else:
    if what!='glow': world((.030,.055,.17),1.25)
    if what!='glow':
        sun=bpy.data.lights.new('sun','SUN'); sun.energy=4.2; sun.angle=math.radians(3); sun.color=(1,.60,.31); o=bpy.data.objects.new('sun',sun); C.sc.collection.objects.link(o); o.rotation_euler=(Vector((0,0,0))-Vector((-6,2.6,1.75))).to_track_quat('-Z','Y').to_euler()
        area((3,-4,8),(1,0,0),10,5,170,(.42,.55,1)); area((-5,5,9),(-1,0,0),8,3,190,(1,.72,.45)); area((5.5,1.5,7),(4.9,0,0),2.6,2.0,95,(1,.82,.60))
    else: world((0,0,0),0); C.sc.view_settings.view_transform='Standard'; C.sc.view_settings.look='None'
    C.sc.view_settings.exposure=-.30 if what!='glow' else 0
c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=W; o=bpy.data.objects.new('c',c); C.sc.collection.objects.link(o); C.sc.camera=o; o.location=(0,0,20); r=C.sc.render; r.resolution_x=2800; r.resolution_y=1152; r.resolution_percentage=pct
if len(sys.argv)>5: x,y,w,h=map(float,sys.argv[5:9]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/1400; r.border_max_x=(x+w)/1400; r.border_min_y=1-(y+h)/576; r.border_max_y=1-y/576
json.dump(dict(holes=[[n[1]+(n[2]-n[1])*h for h in HOLES] for n in NEYS],holey=[[n[3]+(n[4]-n[3])*h for h in HOLES] for n in NEYS],r=[n[5]*100 for n in NEYS],endx=[n[2] for n in NEYS],endy=[n[4] for n in NEYS],disc=[*DISC,R0*100,RS*100,RN*100,RC*100]),open(out+'/keys.json','w'))
go(f'{out}/desert_{what}.png',spp)
