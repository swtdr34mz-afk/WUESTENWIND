"""The panel, close up: a huge dry reed with the knobs in its finger holes, three neys on cracked ground, a slice of dead olive wood as the disc of the scales, a weathered board.
   python3 heat.py OUTDIR PERCENT SAMPLES look|sand|glow|pos [x y w h]        1 unit = 100 panel units, camera high above, tilted a little"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np, common as C; from common import *
from mathutils import Matrix
from scipy.spatial import cKDTree
from scipy import ndimage as nd
out,pct,spp,what=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]; os.makedirs(out,exist_ok=True); D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'fonts','')
s=C.reset(8); s.view_settings.view_transform='Raw'; s.view_settings.look='None'; N_=lambda nt,k:nt.nodes.new('ShaderNode'+k)
TILT=math.radians(13); DIST=34.
def U(px,py,z=0.):      # the place in the world, at height z, that the camera sees at this point of the panel
    a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); ct,st_=math.cos(TILT),math.sin(TILT); d=(a,st_+b*ct,-ct+b*st_); t=(z-ct*DIST)/d[2]; return a*t,-st_*DIST+d[1]*t
rng=np.random.default_rng(4)
SUN=Vector((-.86,.50,.40)).normalized()      # low, from the upper left: every fibre throws a shadow
# ---------------------------------------------------------------- the ground: clay that burst in the heat, plates with curled edges
x0,x1,y0,y1=-8.6,8.6,-2.6,6.2; NX,NY=(2600,1330) if pct>60 and what not in('pos','ids') else (1500,768); gx=np.linspace(x0,x1,NX); gy=np.linspace(y0,y1,NY); GX,GY=np.meshgrid(gx,gy); step=gx[1]-gx[0]
def noise(sc,seed,oct=4,ax=1):
    r=np.random.default_rng(seed); o=0; a=1
    for k in range(oct): n=nd.zoom(r.normal(size=(max(4,int((y1-y0)*sc*2**k*ax)+4),int((x1-x0)*sc*2**k)+4)),1,order=0); yy=(GY-y0)*sc*2**k*ax+1; xx=(GX-x0)*sc*2**k+1; o=o+a*nd.map_coordinates(n,[yy,xx],order=2 if k<3 else 1); a*=.5
    return o
wx,wy=.10*noise(1.6,1),.10*noise(1.6,2)
def plates(cell,seed,w=1):
    r=np.random.default_rng(seed); nx,ny=int((x1-x0)/cell)+3,int((y1-y0)/cell)+3; i,j=np.meshgrid(np.arange(nx),np.arange(ny)); P=np.stack([x0-cell+(i+.5*(j%2)+r.uniform(-.38,.38,i.shape))*cell,y0-cell+(j+r.uniform(-.38,.38,i.shape))*cell],-1).reshape(-1,2)
    q=np.stack([GX+wx*w,GY+wy*w],-1).reshape(-1,2); d,k=cKDTree(P).query(q,k=2,workers=-1); a,b=P[k[:,0]],P[k[:,1]]; e=((d[:,1]**2-d[:,0]**2)/(2*np.linalg.norm(a-b,axis=1))).reshape(GX.shape); return e,k[:,0].reshape(GX.shape),a[:,0].reshape(GX.shape),a[:,1].reshape(GX.shape),r
st=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
e1,i1,cx1,cy1,r1=plates(1.15,3); e2,i2,_,_,r2=plates(.42,8,.6); tx,ty,th=(r1.uniform(-1,1,i1.max()+1)[i1] for _ in range(3))
gap1=.030+.022*noise(.9,5,2); open2=st(-.1,.9,noise(.55,6,2)); f1=st(gap1*.35,gap1+.05,e1)
Zc=-.34+.34*f1+.055*np.exp(-((e1-.075)/.07)**2)*f1*(1+.6*th)+.045*(tx*(GX-cx1)+ty*(GY-cy1))*f1+.03*th*f1-.075*(1-st(.004,.030,e2))*open2*f1+.012*noise(3.2,9,4)+.0045*noise(26,10,2)+.03*noise(.4,11,2)
CLAY=np.stack([(.56+.08*th+.05*noise(2.2,21,4)-.10*(1-f1))*k for k in (1,.70,.48)],-1)*(1-.45*np.exp(-(e1/.05)**2))[...,None]; CLAY*=(1+.10*noise(30,22,2))[...,None]
# ---------------------------------------------------------------- where the sand lies when no wind blows (the plugin moves it)
NEYS=[(-60,150,905,96,.40),(-60,318,1010,268,.50),(-60,522,1032,462,.62)]      # x,y left; x,y of the mouth end; radius
DISC=(1262,322,2.02)
def seg(a,b): a,b=np.array(a),np.array(b); v=b-a; L=np.hypot(*v); v=v/L; t=(GX-a[0])*v[0]+(GY-a[1])*v[1]; return t,-(GX-a[0])*v[1]+(GY-a[1])*v[0],L
Zs=-.035+.055*noise(.33,31,3)
for xa,ya,xb,yb,r in NEYS:
    t,c,L=seg(U(xa,ya),U(xb,yb)); inn=st(-.5,.2,t)*st(-.5,.2,L-t); lee=np.where(c<0,np.exp(-(np.abs(c)/(r*1.55))**1.6)*.80*r,np.exp(-(c/(r*1.25))**2)*.42*r); Zs=np.maximum(Zs,lee*inn*(1+.16*noise(1.1,33,2))-.02)
dx,dy=U(*DISC[:2],.34); rd=np.hypot(GX-dx,GY-dy); an=np.arctan2(GY-dy,GX-dx); Zs=np.maximum(Zs,.20*np.exp(-((rd-DISC[2])/.42)**2)*(1.1+.5*np.cos(an+.9)))
t=GY-(-1.78+.05*np.sin(GX*.9)); Zs=np.maximum(Zs,.62*np.exp(-(np.clip(t,0,9)/.55)**1.4)*(1+.10*noise(.8,35,2))); Zs+=.004*noise(14,36,2)
def ground(Z,m,col=None):
    co=np.stack([GX,GY,Z],-1).reshape(-1,3).astype('f4'); i=(np.arange(NY-1)[:,None]*NX+np.arange(NX-1)).ravel(); q=np.stack([i,i+1,i+NX+1,i+NX],1); me=bpy.data.meshes.new('g'); me.vertices.add(len(co)); me.vertices.foreach_set('co',co.ravel()); me.loops.add(q.size); me.loops.foreach_set('vertex_index',q.ravel().astype('i4')); me.polygons.add(len(q)); me.polygons.foreach_set('loop_start',np.arange(0,q.size,4,dtype='i4')); me.update(); me.polygons.foreach_set('use_smooth',np.ones(len(q),bool)); me.materials.append(m)
    if col is not None: a=me.color_attributes.new('col','FLOAT_COLOR','POINT'); a.data.foreach_set('color',np.concatenate([col.clip(0,1),np.ones(col.shape[:2]+(1,))],-1).reshape(-1).astype('f4'))
    o=bpy.data.objects.new('g',me); s.collection.objects.link(o); return o
# ---------------------------------------------------------------- dry cane. along = the axis the fibres run
def dry(name,ramp,along=0,sc=1.,split=1.,rough=.62,dust=.55,burn=.5,seed=0.,ember=False):
    m=bpy.data.materials.new(name); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new; tc=N_(nt,'TexCoord'); add=N_(nt,'VectorMath'); add.inputs[1].default_value=(seed*3.1,seed*1.7,seed*2.3); L(tc.outputs['Object'],add.inputs[0]); P=add.outputs[0]
    def tex(stretch,scale,det=6,ro=.6,dist=0.):
        mp=N_(nt,'Mapping'); k=[1.,1.,1.]; k[along]=stretch; mp.inputs['Scale'].default_value=k; L(P,mp.inputs[0]); n=N_(nt,'TexNoise'); n.inputs['Scale'].default_value=scale*sc; n.inputs['Detail'].default_value=det; n.inputs['Roughness'].default_value=ro; n.inputs['Distortion'].default_value=dist; L(mp.outputs[0],n.inputs['Vector']); return n.outputs['Fac']
    def rng_(v,a,b_,c=0.,d=1.): q=N_(nt,'MapRange'); q.inputs[1].default_value=a; q.inputs[2].default_value=b_; q.inputs[3].default_value=c; q.inputs[4].default_value=d; L(v,q.inputs[0]); return q.outputs[0]
    def mth(op,a,b_): q=N_(nt,'Math'); q.operation=op; (L(a,q.inputs[0]) if hasattr(a,'links') or not isinstance(a,(int,float)) else setattr(q.inputs[0],'default_value',a)); (L(b_,q.inputs[1]) if not isinstance(b_,(int,float)) else setattr(q.inputs[1],'default_value',b_)); return q.outputs[0]
    fib=tex(.018,16,9,.72,.15); fine=tex(.010,64,6,.75); blot=tex(.35,1.1,8,.68); blot2=tex(.20,2.7,9,.72); por=tex(.16,120,2,.5)
    # splits: where a stretched noise crosses its middle there runs a thin crack, wider in dry places
    cr=tex(.020,5.2,3,.42,.05); d=mth('ABSOLUTE',mth('SUBTRACT',cr,.5),0); wide=rng_(blot2,.42,.72,.0006,.0105*split); crack=mth('SUBTRACT',1.,rng_(mth('DIVIDE',d,wide),.55,1.25))
    cr2=tex(.030,17,3,.5,.05); d2=mth('ABSOLUTE',mth('SUBTRACT',cr2,.5),0); crack2=mth('MULTIPLY',mth('SUBTRACT',1.,rng_(d2,.0015,.009)),rng_(blot,.45,.62))
    ra=N_(nt,'ValToRGB'); E=ra.color_ramp.elements; E[0].position=.28; E[0].color=(*ramp[0],1); E[1].position=.74; E[1].color=(*ramp[-1],1)
    for k,c in enumerate(ramp[1:-1]): q=E.new(.28+.46*(k+1)/(len(ramp)-1)); q.color=(*c,1)
    L(mth('ADD',mth('MULTIPLY',fib,.62),mth('MULTIPLY',blot,.38)),ra.inputs[0]); col=ra.outputs[0]
    def mix(f,a,c,mode='MIX'): q=N_(nt,'Mix'); q.data_type='RGBA'; q.blend_type=mode; q.clamp_factor=True; L(f,q.inputs[0]) if not isinstance(f,(int,float)) else setattr(q.inputs[0],'default_value',f); L(a,q.inputs[6]); (setattr(q.inputs[7],'default_value',(*c,1)) if isinstance(c,tuple) else L(c,q.inputs[7])); return q.outputs[2]
    col=mix(mth('MULTIPLY',rng_(blot2,.52,.74),burn),col,(.050,.020,.008)); col=mix(rng_(fine,.30,.70,.0,.35),col,(.10,.045,.018),'MULTIPLY'); g=N_(nt,'NewGeometry'); z=N_(nt,'SeparateXYZ'); L(g.outputs['Normal'],z.inputs[0])
    du=mth('MULTIPLY',mth('MULTIPLY',rng_(z.outputs[2],.45,.95),rng_(tex(.5,3.4,8,.7),.46,.66)),dust); col=mix(du,col,(.62,.37,.19)); col=mix(crack,col,(.010,.004,.002)); col=mix(mth('MULTIPLY',crack2,.85),col,(.022,.009,.004)); at=N_(nt,'Attribute'); at.attribute_name='char'; ch=mth('MULTIPLY',at.outputs['Fac'],rng_(tex(.3,9,6,.7),.25,.62,.55,1.)); col=mix(ch,col,(.011,.0055,.0035)); L(col,b.inputs['Base Color'])
    h=mth('ADD',mth('MULTIPLY',fib,.42),mth('MULTIPLY',fine,.22)); h=mth('ADD',h,mth('MULTIPLY',por,.05)); h=mth('SUBTRACT',h,mth('MULTIPLY',crack,1.5)); h=mth('SUBTRACT',h,mth('MULTIPLY',crack2,.55)); bp=N_(nt,'Bump'); bp.inputs['Strength'].default_value=.95; bp.inputs['Distance'].default_value=.055/sc**.4; L(h,bp.inputs['Height']); L(bp.outputs[0],b.inputs['Normal'])
    L(rng_(mth('ADD',fib,mth('MULTIPLY',du,.5)),.3,.9,rough-.20,rough+.22),b.inputs['Roughness']); b.inputs['Specular IOR Level'].default_value=.42; return m
def charred(o,f):      # how burnt every point is
    a=o.data.color_attributes.new('char','FLOAT_COLOR','POINT') if False else o.data.attributes.new('char','FLOAT','POINT'); a.data.foreach_set('value',np.array([f(v.co) for v in o.data.vertices],'f4'))
def reed(L_,r,nodes,holes,rh,m,axis_seed,nseg=220,dl=.03,taper=.0,endcap=True):
    """a cane along +x from 0, holes (positions) on top (+z), cut for real, their edges burnt"""
    pr=[]; n=int(L_/dl); rr=random.Random(axis_seed); ph=[rr.uniform(0,6) for _ in range(6)]
    for k in range(n+1):
        t=L_*k/n; q=r*(1-taper*k/n+.010*math.sin(t*.9/r**.5+ph[0])+.005*math.sin(t*3.7+ph[1]))
        for nd_ in nodes: g=(t-nd_)/(r*.115); q+=r*.060*math.exp(-g*g)+r*.028*math.exp(-((t-nd_-r*.20)/(r*.05))**2)-r*.050*math.exp(-((t-nd_+r*.17)/(r*.075))**2)-r*.022*math.exp(-((t-nd_-r*.42)/(r*.20))**2)
        pr.append((q,t))
    bm=bmesh.new(); R=[]
    for q,t in pr: R.append([bm.verts.new((t,q*(1+.006*math.sin(3*a+ph[2])+.004*math.sin(7*a+ph[3]+t*.4))*math.sin(a),q*math.cos(a))) for a in (2*math.pi*i/nseg for i in range(nseg))])
    for p,q in zip(R,R[1:]):
        for i in range(nseg): bm.faces.new((p[i],q[i],q[(i+1)%nseg],p[(i+1)%nseg]))
    if endcap:      # the open end shows the wall and the dark inside
        p=R[-1]; prev=p
        for f,dx in ((.985,.012*r/.4),(.70,.006),(.66,-.03),(.64,-1.2)): cur=[bm.verts.new((L_+dx,v.co.y*f,v.co.z*f)) for v in p]; [bm.faces.new((prev[i],cur[i],cur[(i+1)%nseg],prev[(i+1)%nseg])) for i in range(nseg)]; prev=cur
        bm.faces.new(prev); bm.faces.new(R[0][::-1])
    me=bpy.data.meshes.new('reed'); bm.normal_update(); bm.to_mesh(me); bm.free(); me.materials.append(m)
    for p in me.polygons: p.use_smooth=True
    o=bpy.data.objects.new('reed',me); s.collection.objects.link(o); hx=np.array(holes)
    co=np.zeros(len(me.vertices)*3); me.vertices.foreach_get('co',co); co=co.reshape(-1,3); dd=np.min([np.where(co[:,2]>0,np.hypot(co[:,0]-h,co[:,1]),9) for h in holes],0); rn=random.Random(5); wob=1+.14*np.sin(np.arctan2(co[:,1],co[:,0])*3+co[:,0]*7)
    c=np.exp(-np.clip(dd-rh,0,9)/(rh*.20*wob)); 
    for nd_ in nodes: c=np.maximum(c,.62*np.exp(-((co[:,0]-nd_+r*.17)/(r*.07))**2))
    if endcap: c=np.maximum(c,.9*np.exp(-np.clip(L_-co[:,0],0,9)/(r*.16)))
    a=me.attributes.new('char','FLOAT','POINT'); a.data.foreach_set('value',c.astype('f4'))
    bm=bmesh.new()
    for h in holes: bmesh.ops.create_cone(bm,cap_ends=True,segments=72,radius1=rh*.93,radius2=rh*1.05,depth=r*1.1,matrix=Matrix.Translation((h,0,r*.92)))
    cm=bpy.data.meshes.new('cut'); bm.to_mesh(cm); bm.free(); cm.materials.append(inner); cut=bpy.data.objects.new('cut',cm); s.collection.objects.link(cut); cut.hide_render=True; cut.parent=o; bo=o.modifiers.new('b','BOOLEAN'); bo.operation='DIFFERENCE'; bo.object=cut; bo.solver='EXACT'; me.materials.append(inner); return o
inner=mat('inner',(.018,.008,.004),.8,0,.4,40,rvar=.05)
HON=[(.16,.060,.018),(.46,.215,.070),(.72,.42,.165),(.86,.60,.30)]; AMB=[(.10,.034,.010),(.33,.130,.036),(.55,.27,.085),(.70,.42,.18)]; UMB=[(.045,.015,.006),(.16,.055,.018),(.32,.125,.040),(.48,.235,.095)]
glowm=mat('glowm',(1,.5,.15),.5,rvar=0,emit=(1,.33,.045),es=22)
HL=[.40,.47,.54,.65,.72,.79]
for i,(xa,ya,xb,yb,r) in enumerate(NEYS):
    a,b=U(xa,ya),U(xb,yb); L_=math.dist(a,b); m=dry('ney%d'%i,(HON,AMB,UMB)[i],0,1.5/(r/.5)**.5,1.0,.55,.55,(.55,.6,.5)[i],i*5+1.)
    o=reed(L_,r,[L_*k for k in (.13,.31,.595,.90)],[L_*h for h in HL],r*.36,m,i+2,200,.02,.03); o.location=(a[0],a[1],r*.30); o.rotation_euler=(math.radians((-7,5,-3)[i]),0,math.atan2(b[1]-a[1],b[0]-a[0])); o.name='ney%d'%i
    if what=='glow':
        for h in HL: q=link(lathe([(r*.34,0),(r*.34,.004),(.001,.006)],glowm,40),'pit',None,(L_*h,0,r*.41)); q.parent=o; l=bpy.data.lights.new('g','POINT'); l.energy=42*r*r; l.color=(1,.36,.07); l.shadow_soft_size=r*.25; lo=bpy.data.objects.new('g',l); s.collection.objects.link(lo); lo.parent=o; lo.location=(L_*h,0,r*1.18)
# ---------------------------------------------------------------- the great reed, the knobs in its holes
NK=11; KX=lambda i:122+i*125.6; KY=784; RB=1.62; HR=.50; ZT=1.20; yb=U(0,KY,ZT)[1]; big=dry('big',HON,0,.80,1.35,.60,.42,.62,40.)
o=reed(18.4,RB,[9.2+U(KX(4)+62.8,KY,ZT)[0],1.35,17.6],[9.2+U(KX(i),KY,ZT)[0] for i in range(NK)],HR,big,77,420,.022,0,False); o.location=(-9.2,yb,-.42); o.name='big'
knobw=dry('knobw',UMB,1,2.4,.9,.50,.22,.55,71.); bone=mat('bone',(.80,.62,.40),.45,0,.15,60,rvar=.1,emit=(1,.55,.22),es=.25)
def shade(o):
    for q in [o]+list(o.children_recursive): q.visible_camera=False
def knob(par,v):
    k=.365; bm=lathe([(k*.98,-.55),(k*1.0,-.02),(k*1.0,.05),(k*.965,.095),(k*.90,.115),(k*.80,.105),(k*.5,.092),(.002,.088)],knobw,140); o=link(bm,'kn',None); a=bm.attributes.new('char','FLOAT','POINT'); co=np.zeros(len(bm.vertices)*3); bm.vertices.foreach_get('co',co); co=co.reshape(-1,3); a.data.foreach_set('value',(np.clip((np.hypot(co[:,0],co[:,1])/k-.80)/.2,0,1)*.85).astype('f4')); o.parent=par
    q=box(0,k*.60,.100,.040,k*.52,.022,bone,.008); q.parent=o; o.rotation_euler[2]=math.radians(135-270*v); return o
VAL=[.83,.28,.5,.6,.7,.5,.4,.5,.06,.28,.71]
for i in range(NK): e=bpy.data.objects.new('e',None); s.collection.objects.link(e); e.location=(*U(KX(i),KY,ZT),ZT-.075); (shade(knob(e,VAL[i])) if what!='glow' else None)
# ---------------------------------------------------------------- a slice of a dead olive tree: rings, rays, splits, bark
def slice_():
    R=DISC[2]; n=900; m=170; bm=[]; r=np.random.default_rng(12); A=np.linspace(0,2*np.pi,n,endpoint=False); edge=R*(1+.018*np.sin(3*A+1)+.012*np.sin(5*A+2)+.007*np.sin(11*A)+.004*np.sin(23*A+1)); rad=np.linspace(.40,1,m); aa,rr=np.meshgrid(A,rad); E=np.interp(aa,A,edge,period=2*np.pi); q=rr*E; z=np.zeros_like(q)+.30
    sp=[(.72,.050,.50),(2.24,.028,.70),(3.86,.070,.46),(4.45,.022,.75),(5.50,.036,.62),(1.35,.014,.80),(2.95,.016,.82),(5.0,.012,.85)]; ck=np.zeros_like(q)
    for a0,w,r0 in sp: da=np.abs((aa-a0-.03*np.sin(rr*9+a0*5)+np.pi)%(2*np.pi)-np.pi)*q; ck=np.maximum(ck,1-st(.4,1.,da/(w*np.clip((rr-r0)/(1-r0),0.001,1)**.8*1.3+1e-4)))
    z-=.26*ck; band=st(.92,1.02,q)*(1-st(1.36,1.46,q)); z+=(1-.92*band)*.006*np.sin(q*58+3*np.sin(aa*2)+2.2*np.sin(aa*3+1)); z-=.10*st(.965,1.,rr)
    v=np.stack([q*np.cos(aa),q*np.sin(aa),z],-1); low=v[-1].copy(); low[:,2]=-.5; low[:,:2]*=1.02; inn=v[0].copy(); inn[:,2]=-.1; V=np.concatenate([inn[None],v,low[None]]); M_=V.shape[0]; i=(np.arange(M_-1)[:,None]*n+np.arange(n)).ravel(); j=(np.arange(M_-1)[:,None]*n+(np.arange(n)+1)%n).ravel(); f=np.stack([i,i+n,j+n,j],1)
    me=bpy.data.meshes.new('slice'); me.from_pydata(V.reshape(-1,3).tolist(),[],f.tolist()); 
    for p in me.polygons: p.use_smooth=True
    qq=np.pad(q,((1,1),(0,0)),'edge'); k=np.pad(ck,((1,1),(0,0)),'edge'); rp=np.pad(rr,((1,1),(0,0)),'edge'); a_=np.pad(aa,((1,1),(0,0)),'edge'); wob=qq+.035*np.sin(a_*2+.5)*qq+.025*np.sin(a_*3+1)*qq+.012*np.sin(a_*7)
    ring=.5+.5*np.sin(wob*46+2.0*np.sin(wob*7)); ring2=.5+.5*np.sin(wob*131); ray=nd.gaussian_filter1d(r.normal(size=n),1.2,mode='wrap'); ray=ray/ray.std(); base=np.array([.56,.29,.105]); dark=np.array([.17,.060,.020]); w=np.clip(.62*ring**2.2+.18*ring2+.10*ray[None]-.0,0,1)[...,None]; bd=np.pad(band,((1,1),(0,0)),"edge")[...,None]; w=w*(1-.80*bd); c=base*(1-w)+dark*w; c=c*(1+.22*bd); heart=np.exp(-((qq/R-.40)/.22)**2)[...,None]; c=c*(1-.55*heart)+np.array([.10,.036,.014])*.55*heart; bark=st(.945,.975,rp)[...,None]; c=c*(1-bark)+np.array([.075,.040,.022])*bark; c=c*(1-.93*k[...,None]); c[0]=(.01,.005,.003); c=c*(1+.10*r.normal(size=c.shape[:2]))[...,None]
    a=me.color_attributes.new('col','FLOAT_COLOR','POINT'); a.data.foreach_set('color',np.concatenate([c.clip(0,1),np.ones(c.shape[:2]+(1,))],-1).reshape(-1).astype('f4')); m=bpy.data.materials.new('sl'); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; at=N_(nt,'Attribute'); at.attribute_name='col'; nt.links.new(at.outputs['Color'],b.inputs['Base Color']); b.inputs['Roughness'].default_value=.60; nz=N_(nt,'TexNoise'); nz.inputs['Scale'].default_value=42; nz.inputs['Detail'].default_value=6; tc=N_(nt,'TexCoord'); nt.links.new(tc.outputs['Object'],nz.inputs['Vector']); bp=N_(nt,'Bump'); bp.inputs['Strength'].default_value=.6; bp.inputs['Distance'].default_value=.02; nt.links.new(nz.outputs[0],bp.inputs['Height']); nt.links.new(bp.outputs[0],b.inputs['Normal']); me.materials.append(m); o=bpy.data.objects.new('slice',me); s.collection.objects.link(o); o.location=(dx,dy,.04)
    link(lathe([(.80*R/2.02,-.12),(.001,-.10)],mat('pit',(.004,.003,.003),.75,0,0,rvar=0),96),'pit',None,(dx,dy,.27))
    for k in range(24):      # sockets, a stone of resin in each
        a0=math.radians(90-15*k); q=1.62; big_=k%2==0; h=.105 if big_ else .062; x,y=dx+q*math.cos(a0),dy+q*math.sin(a0); link(lathe([(h*1.32,.0),(h*1.25,.012),(h*1.05,.004)],inner,40),'so',None,(x,y,.322)); link(lathe([(h,.0),(h*.96,h*.35),(h*.7,h*.66),(h*.3,h*.82),(.001,h*.85)],resin,40),'st',None,(x,y,.318))
resin=mat('resin',(.16,.045,.010),.10,0,.05,8,rvar=.04,coat=1); slice_()
# ---------------------------------------------------------------- the board on top
def board():
    m=dry('board',[(.13,.085,.058),(.36,.255,.175),(.58,.44,.315),(.74,.60,.45)],0,.95,1.5,.72,.6,.35,23.); z,yy=.0,U(0,36,.42)[1]; n,k=1500,60; X=np.linspace(-8.8,8.8,n); Y=np.linspace(-.46,.46,k); XX,YY=np.meshgrid(X,Y); r=np.random.default_rng(3); ed=nd.gaussian_filter1d(r.normal(size=n),9); ed=ed/ed.std()*.016; low=nd.gaussian_filter1d(r.normal(size=n),60); low=low/low.std()*.02
    YY=YY+(ed+low)*(YY<0)*(-YY/.46)**3; Z=.42-.24*np.clip((np.abs(YY)-.40)/.06,0,1)**2+.012*np.sin(XX*1.3+YY*4); V=np.stack([XX,YY,Z],-1); a=V[0].copy(); a[:,2]=-.4; V=np.concatenate([a[None],V]); f=[]; i=(np.arange(V.shape[0]-1)[:,None]*n+np.arange(n-1)).ravel(); f=np.stack([i,i+1,i+n+1,i+n],1); me=bpy.data.meshes.new('board'); me.from_pydata(V.reshape(-1,3).tolist(),[],f.tolist()); me.materials.append(m)
    for p in me.polygons: p.use_smooth=True
    a=me.attributes.new('char','FLOAT','POINT'); a.data.foreach_set('value',(np.exp(-np.clip(V[...,1]+.46,0,9)/.05)*.75).reshape(-1).astype('f4')); o=bpy.data.objects.new('board',me); s.collection.objects.link(o); o.location=(0,yy,0)
board()
# little stones, splinters of cane
for k in range(150):
    x,y=rng.uniform(-7.6,7.6),rng.uniform(-1.6,4.1); 
    if np.hypot(x-dx,y-dy)<DISC[2]+.1 or any(abs(seg(U(*n[:2]),U(*n[2:4]))[1][int((y-y0)/(y1-y0)*(NY-1)),int((x-x0)/(x1-x0)*(NX-1))])<n[4]*1.1 for n in NEYS[:0]): continue
    z=float(Zc[int((y-y0)/(y1-y0)*(NY-1)),int((x-x0)/(x1-x0)*(NX-1))]); h=.012+.045*rng.random()**3
    if k%6: q=link(lathe([(h*.5,-h*.6),(h*.95,-h*.2),(h,.1*h),(h*.7,h*.6),(.001,h*.8)],mat('peb%d'%k,(.34*rng.uniform(.4,1.4),.20*rng.uniform(.4,1.3),.11),.65,0,.3,60),12),'peb',None,(x,y,z+h*.3),tuple(rng.uniform(-.5,.5,3)*(1,1,6))); q.scale=(1,rng.uniform(.6,1),1)
    else: q=box(x,y,z+.02,rng.uniform(.12,.42),.018,.014,knobw if k%12 else big,.003,(0,rng.uniform(-.1,.1),rng.uniform(0,3)))
# ---------------------------------------------------------------- camera: high, tilted, a long lens; the back is a little out of focus
cam=bpy.data.cameras.new('c'); cam.sensor_width=36; dist=DIST; tilt=TILT; cam.lens=36*dist/15.; co=bpy.data.objects.new('c',cam); s.collection.objects.link(co); s.camera=co; co.location=(0,-math.sin(tilt)*dist,math.cos(tilt)*dist); co.rotation_euler=(tilt,0,0)
cam.dof.use_dof=what in('look','glow'); cam.dof.focus_distance=dist-.35; cam.dof.aperture_fstop=.55
r=s.render; r.resolution_x=1500; r.resolution_y=960; r.resolution_percentage=pct
if len(sys.argv)>5: x,y,w,h=map(float,sys.argv[5:9]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/1500; r.border_max_x=(x+w)/1500; r.border_min_y=1-(y+h)/960; r.border_max_y=1-y/960
def sun(e,c=(1,.52,.20)): l=bpy.data.lights.new('s','SUN'); l.energy=e; l.angle=math.radians(1.6); l.color=c; o=bpy.data.objects.new('s',l); s.collection.objects.link(o); o.rotation_euler=SUN.to_track_quat('Z','Y').to_euler()
def exr(p): r.image_settings.file_format='OPEN_EXR'; r.image_settings.color_depth='32' if 'pos' in p else '16'; go(p,spp)
if what=='look':
    cm=bpy.data.materials.new('clay'); cm.use_nodes=True; nt=cm.node_tree; b=nt.nodes['Principled BSDF']; at=N_(nt,'Attribute'); at.attribute_name='col'; nt.links.new(at.outputs['Color'],b.inputs['Base Color']); b.inputs['Roughness'].default_value=.95; b.inputs['Specular IOR Level'].default_value=.15; nz=N_(nt,'TexNoise'); nz.inputs['Scale'].default_value=55; nz.inputs['Detail'].default_value=5; bp=N_(nt,'Bump'); bp.inputs['Strength'].default_value=.5; bp.inputs['Distance'].default_value=.02; tc=N_(nt,'TexCoord'); nt.links.new(tc.outputs['Object'],nz.inputs['Vector']); nt.links.new(nz.outputs[0],bp.inputs['Height']); nt.links.new(bp.outputs[0],b.inputs['Normal'])
    ground(Zc,cm,CLAY); sun(11.5,(1,.60,.29)); world((.20,.115,.10),.62); area((6,6,7),(0,0,0),8,5,60,(1,.42,.18)); exr(out+'/look%s.exr'%(sys.argv[9] if len(sys.argv)>9 else ''))
elif what=='sand':      # the light on the sand alone (white, linear), objects throw their shadows
    w=mat('w',(.8,.8,.8),1,rvar=0); g=ground(Zs,w); black=mat('bl',(0,0,0),1,rvar=0)
    s.cycles.max_bounces=0; sun(1,(1,1,1)); world((0,0,0),0); exr(out+'/sun.exr'); [bpy.data.objects.remove(q) for q in list(s.objects) if q.type=='LIGHT']; s.cycles.max_bounces=2; world((1,1,1),1); exr(out+'/sky.exr')
elif what=='ids':      # who is where: 0 ground, 1..3 the neys, 4 everything else
    for q in s.objects: q.pass_index=4
    for i in range(3): bpy.data.objects['ney%d'%i].pass_index=i+1
    g=ground(Zc,mat('w',(.8,.8,.8),1,rvar=0)); g.pass_index=0; m=bpy.data.materials.new('id'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); oi=N_(nt,'ObjectInfo'); em=N_(nt,'Emission'); o=N_(nt,'OutputMaterial'); nt.links.new(oi.outputs['Object Index'],em.inputs[0]); nt.links.new(em.outputs[0],o.inputs[0]); s.view_layers[0].material_override=m; s.cycles.use_denoising=False; spp=1; s.cycles.pixel_filter_type='BOX'; s.cycles.filter_width=.01; world((0,0,0),0); exr(out+'/ids.exr')
elif what=='glow': ground(Zc,mat('w',(.5,.3,.18),1,rvar=0)); world((0,0,0),0); s.cycles.max_bounces=2; exr(out+'/glow.exr')
elif what=='pos':
    w=mat('w',(.8,.8,.8),1,rvar=0); g=ground(Zs,w); m=bpy.data.materials.new('pos'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); ge=N_(nt,'NewGeometry'); em=N_(nt,'Emission'); o=N_(nt,'OutputMaterial'); nt.links.new(em.outputs[0],o.inputs[0]); s.view_layers[0].material_override=m; s.cycles.use_denoising=False; spp=1; s.cycles.pixel_filter_type='BOX'; s.cycles.filter_width=.01; world((0,0,0),0)
    nt.links.new(ge.outputs['Position'],em.inputs[0]); exr(out+'/pos.exr'); nt.links.new(ge.outputs['Normal'],em.inputs[0]); exr(out+'/pos_n.exr')
    np.savez_compressed(out+'/land.npz',Zc=Zc.astype('f2'),Zs=Zs.astype('f2'),box=[x0,x1,y0,y1])
import json; json.dump(dict(kx=[KX(i) for i in range(NK)],ky=KY,disc=DISC,sun=list(SUN)),open(out+'/scene.json','w'))
