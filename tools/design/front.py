"""The front (1 unit = 100 panel units; 15 x 9.6): cheeks of olive wood, the window in brass, the indigo rail, the deck of smoked cedar.
   python3 front.py OUTDIR PERCENT SAMPLES panel|knob|pearl|look"""
import sys, os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
out=sys.argv[1]; pct=int(sys.argv[2]); spp=int(sys.argv[3]); what=sys.argv[4]; D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'fonts','')
s=C.reset(8); W,H=15.0,9.6
U=lambda x,y:(x/100-W/2,H/2-y/100)          # panel units -> scene
maple=wood('maple',(.050,.018,.006),(.215,.092,.026),.24,.85,1,.9); lac=mat('lac',(.010,.010,.012),.10,0,.01,3,.04,coat=1)
gren=wood('gren',(.0085,.0045,.0028),(.058,.027,.0125),.36,.28,0,.75); grenk=wood('grenk',(.010,.0045,.0022),(.060,.026,.010),.26,.6,2,1.6)
def brushed(name,col,rough,an=.75,axis='X'):
    m=mat(name,col,rough,1,.05,60,.05,stretch=(1,46,1),aniso=an); nt=m.node_tree; b=nt.nodes['Principled BSDF']; t=nt.nodes.new('ShaderNodeTangent'); t.direction_type='RADIAL'; t.axis='Y' if axis=='X' else 'X'; nt.links.new(t.outputs[0],b.inputs['Tangent']); return m
alu=brushed('alu',(.62,.62,.64),.26); chrome=mat('chrome',(.70,.425,.155),.21,1,.03,24,rvar=.09); black=mat('black',(.17,.165,.16),.30,1,rvar=.04); gap=mat('gap',(.002,.002,.003),.8)
silver=mat('silver',(.84,.73,.52),.5,.2,rvar=0,emit=(.84,.72,.50),es=.17); dim=mat('dim',(.46,.30,.12),.45,.6,rvar=0); blk=mat('blk',(.026,.025,.025),.30,0,.05,120,.06,coat=.35)
face=turned('face',(.70,.69,.68),.25); edge=turned('edge',(.86,.56,.22),.09,0); rub=mat('rub',(.010,.010,.011),.55,0,.2,120)
fonts={}
def text(t,x,y,z,size,font,m,al='CENTER',sp=1.0,ext=0,bev=0,shear=0):
    f=fonts.setdefault(font,bpy.data.fonts.load(D+font+'.ttf')); c=bpy.data.curves.new('t','FONT'); c.body=t; c.font=f; c.size=size; c.align_x=al; c.align_y='CENTER'; c.space_character=sp; c.extrude=ext; c.bevel_depth=bev; c.bevel_resolution=4; c.shear=shear
    o=bpy.data.objects.new('t',c); C.sc.collection.objects.link(o); q=U(x,y); o.location=(*q,z); c.materials.append(m); return o
def rr(x,y,w,h,r,n=10):
    ps=[]
    for cx,cy,a in ((x+w/2-r,y+h/2-r,0),(x-w/2+r,y+h/2-r,90),(x-w/2+r,y-h/2+r,180),(x+w/2-r,y-h/2+r,270)):
        for i in range(n+1): t=math.radians(a+90*i/n); ps.append((cx+r*math.cos(t),cy+r*math.sin(t)))
    return ps
def slab(outer,holes,z0,z1,m,r=.03):
    cu=bpy.data.curves.new('s','CURVE'); cu.dimensions='2D'; cu.fill_mode='BOTH'
    for ps in [outer]+holes:
        sp=cu.splines.new('POLY'); sp.points.add(len(ps)-1); sp.use_cyclic_u=True
        for p,q in zip(sp.points,ps): p.co=(q[0],q[1],0,1)
    cu.extrude=(z1-z0)/2-r; cu.bevel_depth=r; cu.bevel_resolution=4; cu.offset=-r
    o=bpy.data.objects.new('slab',cu); C.sc.collection.objects.link(o); o.location.z=(z0+z1)/2; cu.materials.append(m); return o
def prect(x,y,w,h,r): q=U(x+w/2,y+h/2); return rr(*q,w/100,h/100,r)
def screw(x,y,z,m=black):
    q=U(x,y); link(lathe([(.082,0),(.082,.02),(.066,.036)],m,40),'s',None,(*q,z)); 
    a=random.uniform(0,3)
    for k in (0,1): box(q[0],q[1],z+.034,.085,.018,.008,gap,0,(0,0,a+k*math.pi/2))
gold=mat('gold',(.95,.68,.32),.13,1,rvar=.03); pearlm=mat('pearlm',(.80,.72,.58),.16,0,rvar=.05,coat=1)
velvet=mat('velvet',(.008,.014,.052),.95,0,.35,260,sheen=.5,rvar=.03); velvet.node_tree.nodes['Principled BSDF'].inputs['Sheen Tint'].default_value=(.10,.16,.60,1)
KN=.43
def knob(x,y,v=0,par=None):
    """turned grenadilla between silver rings, like the joint of an oboe; a line of mother of pearl"""
    q=U(x,y) if par is None else (0,0); e=bpy.data.objects.new('k',None); C.sc.collection.objects.link(e); e.location=(*q,.0); k=KN
    fl=lambda t,h:(.013*max(0,math.cos(2*math.pi*t*44))**1.3 if .05<h<.13 else 0)
    link(lathe([(k*1.02,.0),(k*1.04,.03),(k*1.04,.045),(k*1.05,.055),(k*1.05,.125),(k*1.03,.145),(k*.98,.155),(k*.9,.155)],chrome,440,flute=fl),'b',None,(0,0,0),par=e)
    link(lathe([(k*.95,.15),(k*.93,.18),(k*.885,.26),(k*.875,.34),(k*.89,.40),(k*.90,.43)],grenk,128),'b',None,(0,0,0),par=e)
    link(lathe([(k*.90,.42),(k*.935,.425),(k*.95,.445),(k*.94,.470),(k*.90,.485),(k*.855,.482),(k*.845,.465)],edge,160),'e',None,(0,0,0),par=e)
    link(lathe([(k*.85,.46),(k*.80,.470),(k*.6,.482),(k*.3,.489),(.004,.491)],grenk,128),'f',None,(0,0,0),par=e)
    link(lathe([(k*.225,.480),(k*.225,.497),(k*.212,.503),(k*.200,.499),(k*.198,.488)],edge,96),'e',None,(0,0,0),par=e); link(lathe([(k*.198,.488),(k*.185,.497),(k*.10,.503),(.003,.504)],pearlm,64),'pp',None,(0,0,0),par=e)
    wh=mat('wh',(.92,.91,.86),.25,rvar=0,emit=(.92,.90,.84),es=.30,coat=.5); box(0,k*.545,.486,.042,k*.50,.014,wh,.004,par=e)
    e.rotation_euler[2]=math.radians(135-270*v); return e
# ---- the layout (panel units), shared with src/PluginEditor.cpp
YK=818; PX=lambda i:round(50+1400/12*(i+.5))
KN_=[('SLIDE',1),('AIR',2),('LIFE',3),('INHALE',4),('VIBRATO',5),('RATE',6),('WARM',7),('ROOM',8),('SIZE',9),('VOLUME',10)]
PEARLS=[(PX(0)-28,790),(PX(0)-28,846),(PX(11),818),(372,657),(1070,657)]      # SOLO, POLY, MPE, SCALE, WHITE KEYS
def ticks(x,y,n=11,m=silver):
    for k in range(n):
        a=math.radians(225-270*k/(n-1)); q=U(x,y); L=.055 if k in (0,n//2,n-1) else .032; r=KN*1.24+L/2
        box(q[0]+r*math.cos(a),q[1]+r*math.sin(a),.002,L,.013,.004,m,0,(0,0,a))
def pearl(q):
    link(lathe([(.205,0),(.205,.03),(.19,.055),(.165,.065),(.150,.055),(.146,.02)],chrome,80),'z',None,(*q,0))
    link(lathe([(.143,.0),(.140,.045),(.115,.062),(.06,.052),(.003,.046)],pearlm,64),'l',None,(*q,0))
def panel():
    for sx in (-1,1): box(sx*(W/2-.16),0,-.1,.40,H+.2,.72,maple,.09)
    x0,x1=34,1466
    slab(prect(x0,6,x1-x0,630,.10),[prect(50,44,1400,576,.13)],-.3,.20,gren,.05)
    slab(prect(43,37,1414,590,.19),[prect(51,45,1398,574,.12)],.12,.26,chrome,.03)
    slab(prect(44.5,14,1411,12,.03),[],.1,.206,chrome,.004) if False else None
    # the rail: the case's velvet, the name in gold, the maker's plate and the display
    slab(prect(x0,636,x1-x0,60,.03),[],-.2,.02,gap,.01); q=U(750,657)
    me=bpy.data.meshes.new('v'); bm=bmesh.new(); bmesh.ops.create_grid(bm,x_segments=400,y_segments=20,size=1)
    for v in bm.verts: xx,yy=v.co.x*7.14,v.co.y*.32; v.co=Vector((xx,yy+q[1]+.0,.045+.008*math.sin(xx*3.1)*math.sin(yy*9+xx)))
    bm.to_mesh(me); bm.free(); link(me,'velvet',velvet,smooth=True)
    for x,w in ((192,2.60),(1290,3.22)):
        q=U(x,657); slab(rr(*q,w,.48,.09),[rr(*q,w-.18,.32,.05)],.05,.19,chrome,.025); box(q[0],q[1],.06,w-.14,.36,.05,gap,0)
    text('Wüstenwind',752,656,.13,.60,'Yellowtail-Regular',gold,ext=.022,bev=.012)
    # the deck
    slab(prect(x0,692,x1-x0,262,.10),[],-.2,.0,gren,.03)
    a=U(47,705); b=U(1453,941)      # an inlaid line of silver, as on a jewel case
    for xx,yy,ww,hh in ((0,a[1],b[0]-a[0]-.3,.014),(0,b[1],b[0]-a[0]-.3,.014),(a[0],(a[1]+b[1])/2,.014,a[1]-b[1]-.3),(b[0],(a[1]+b[1])/2,.014,a[1]-b[1]-.3)): box(xx,yy,.002,ww,hh,.006,dim,0)
    for x,y in ((47,705),(1453,705),(47,941),(1453,941)): screw(x+(8 if x<700 else -8),y+(8 if y<800 else -8),0,edge)
    def line(xa,xb,y): a=U(xa,y); b=U(xb,y); box((a[0]+b[0])/2,a[1],.002,b[0]-a[0],.012,.004,dim,0)
    def head(tx,i,j):
        xa,xb,y=PX(i)-46,PX(j)+46,734; w=len(tx)*5.7+13; m=(xa+xb)/2; text(tx,m,y,.004,.185,'Barlow-SemiBold',silver,sp=1.35)
        if m-w-6>xa+14: (line(xa,m-w-6,y), line(m+w+6,xb,y))
    for t,i,j in (('PLAY',0,1),('BREATH',2,4),('VIBRATO',5,6),('TONE',7,7),('ROOM',8,9),('OUT',10,11)): head(t,i,j)
    for n,i in KN_: ticks(PX(i),YK); text({'VIBRATO':'DEPTH','ROOM':'MIX'}.get(n,n),PX(i),YK+78,.004,.185,'Barlow-Bold',silver,sp=1.04)
    for x,y in PEARLS: q=U(x,y); q=(q[0],q[1]); o0=len(C.sc.objects); pearl(q); 
    for o in C.sc.objects:
        if o.name[:1] in 'zl' and abs(o.location.y-U(0,657)[1])<.01: o.location.z=.05
    text('SOLO',PX(0)+2,790,.004,.185,'Barlow-Bold',silver,'LEFT',1.04); text('POLY',PX(0)+2,846,.004,.185,'Barlow-Bold',silver,'LEFT',1.04); text('MPE',PX(11),YK+78,.004,.185,'Barlow-Bold',silver,sp=1.04)
    text('SCALE',398,657,.066,.185,'Barlow-Bold',silver,'LEFT',1.06); text('WHITE KEYS',1044,657,.066,.185,'Barlow-Bold',silver,'RIGHT',1.06)
def lights():
    world((.10,.095,.09),.35); room=set(bpy.data.objects)
    area((-7,7,8),(0,0,0),5,2.4,700,(1,.94,.86)); area((8,5,5),(2,-1,0),3,6,40,(1,.92,.84)); area((-13,-3,3),(0,-2,0),3,8,300,(1,.88,.74)); area((0,-13,4),(0,-2,0),14,2,170,(1,.80,.60)); o=area((-3,-1,14),(-1,-1.5,0),10,6,300,(1,.93,.85)); o.visible_glossy=False
    # the turned caps mirror nothing but their own two lamps
    c=bpy.data.collections.new('room')
    for o in C.sc.objects:
        if o.type in('MESH','FONT','CURVE') and not any(m and m.name.split('.')[0]=='none' for m in o.data.materials): c.objects.link(o)
    for o in bpy.data.objects:
        if o.type=='LIGHT' and o not in room: o.light_linking.receiver_collection=c
    def only(names,ls):
        c=bpy.data.collections.new('x')
        for o in C.sc.objects:
            if getattr(o.data,'materials',None) and any(m and m.name.split('.')[0] in names for m in o.data.materials): c.objects.link(o)
        for l in ls:     # an empty collection would mean: everything
            if len(c.objects): l.light_linking.receiver_collection=c
            else: bpy.data.objects.remove(l)
    only(('chrome','wash','edge','gold'),(area((0,0,16),(0,0,0),16,12,85,(1,.95,.90)),area((-5,3,13),(-3,1,0),5,2,170,(1,.95,.88)),area((-6,7,11),(0,0,0),7,3,430,(1,.95,.88)),area((7,-5,10),(0,0,0),4,5,190,(1,.82,.62)),area((1,2,15),(0,0,0),9,5,90,(1,.96,.92)),area((-12,3,2.5),(0,0,0),4,8,600,(1,.93,.84)),area((12,-6,2.5),(0,0,0),4,8,200,(1,.80,.60)),area((0,-12,3),(0,0,0),14,3,170,(1,.90,.80)),area((0,13,4),(0,0,0),14,2,240,(1,.95,.90))))
    g=float(os.environ.get('CAP','1'))
    only(('none',),(area((-4.2,5.6,14),(0,0,0),1.6,1.2,190*g,(1,.95,.88)),area((4.6,-5.2,14),(0,0,0),1.2,1.4,95*g,(1,.84,.66)),area((0,0,16),(0,0,0),12,12,56*g,(1,.96,.92))))
    only(('black',),(area((-3,4,12),(0,0,0),9,5,260,(1,.94,.86)),area((9,-7,7),(4,-2,0),5,5,120,(1,.88,.74))))
    only(('gren',),(area((-6.5,-1.2,13),(-4.2,-2.4,0),5,3.2,62,(1,.93,.84)),area((3,-6,17),(2,-3,0),13,6,26,(1,.90,.80)),area((7.5,-2,13),(6,-3.4,0),3,3,14,(.80,.88,1))))
    only(('velvet','pearlm'),(area((-3,6,11),(-1,-.6,0),12,2.5,150,(1,.94,.86)),))
    only(('grenk',),(area((-3.2,4.2,14),(0,0,0),5,3,330,(1,.94,.86)),area((8,-4,9),(0,0,0),3,5,90,(1,.86,.70))))
C.sc.view_settings.exposure=.35
def camera(x,y,w,h,ppu):
    c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=max(w,h); o=bpy.data.objects.new('c',c); C.sc.collection.objects.link(o); C.sc.camera=o; o.location=(x,y,20); r=C.sc.render; r.resolution_x=round(w*ppu); r.resolution_y=round(h*ppu); r.resolution_percentage=pct
def catch():
    o=box(0,0,-.05,30,30,.1,gren,0); o.is_shadow_catcher=True; C.sc.render.film_transparent=True; C.sc.render.image_settings.color_mode='RGBA'
if what in('panel','look'):
    panel(); camera(0,0,W,H,200)
    if what=='look':
        random.seed(3)
        for n,i in KN_: knob(PX(i),YK,.5+random.uniform(-.25,.25))
    box(0,0,-1,40,40,.1,gap,0); lights(); r=C.sc.render
    if len(sys.argv)>5: x,y,w,h=map(float,sys.argv[5:9]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/1500; r.border_max_x=(x+w)/1500; r.border_min_y=1-(y+h)/960; r.border_max_y=1-y/960
    go(f'{out}/{sys.argv[9] if len(sys.argv)>9 else what}.png',spp)
elif what=='knob':
    catch(); e=knob(750,480); lights(); camera(.07,-.07,1.40,1.40,190); n=96
    for k in (range(n) if len(sys.argv)<6 else map(int,sys.argv[5:])): e.rotation_euler[2]=math.radians(135-270*k/(n-1)); go(f'{out}/knob{k:02d}.png',spp)
