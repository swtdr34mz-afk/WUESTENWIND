"""short names for modelling with bpy (from HATSCHI)"""
import math,numpy as np,bpy
import common as C
from scipy import ndimage as nd
pi=math.pi; TILT=math.radians(13); DIST=34.; fine=False; s=None
st=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((np.asarray(x,float)-a)/(b-a),0,1))
def U(px,py,z=0.):      # the place in the world, at height z, that the camera sees at this point of the panel
    a,b=(px-750)/(100*DIST),(480-py)/(100*DIST); ct,st_=math.cos(TILT),math.sin(TILT); d=(a,st_+b*ct,-ct+b*st_); t=(z-ct*DIST)/d[2]; return a*t,-st_*DIST+d[1]*t
class M:
    def __init__(m,name): m.m=bpy.data.materials.new(name); m.m.use_nodes=True; m.nt=m.m.node_tree; m.b=m.nt.nodes['Principled BSDF']
    def n(m,k,**v):
        q=m.nt.nodes.new('ShaderNode'+k)
        for a,x in v.items(): setattr(q,a,x)
        return q
    def L(m,a,b): m.nt.links.new(a,b)
    def put(m,sock,v): (m.L(v,sock) if hasattr(v,'node') else setattr(sock,'default_value',(*v,1) if isinstance(v,tuple) and len(v)==3 and sock.type=='RGBA' else v))
    def set(m,**v):
        for a,x in v.items(): m.put(m.b.inputs[a.replace('_',' ')],x)
        return m
    def at(m,name,col=False): q=m.n('Attribute'); q.attribute_name=name; return q.outputs['Color' if col else 'Fac']
    def op(m,o,a,b=0.): q=m.n('Math',operation=o); m.put(q.inputs[0],a); m.put(q.inputs[1],b); return q.outputs[0]
    def rng(m,v,a,b,c=0.,d=1.): q=m.n('MapRange'); m.put(q.inputs[0],v); [m.put(q.inputs[i+1],x) for i,x in enumerate((a,b,c,d))]; return q.outputs[0]
    def mix(m,f,a,b,mode='MIX'): q=m.n('Mix',data_type='RGBA',blend_type=mode); m.put(q.inputs[0],f); m.put(q.inputs[6],a); m.put(q.inputs[7],b); return q.outputs[2]
    def noise(m,scale,stretch=(1,1,1),det=6,ro=.6,dist=0.,vec=None):
        mp=m.n('Mapping'); mp.inputs['Scale'].default_value=stretch; m.L(vec or m.n('TexCoord').outputs['Object'],mp.inputs[0]); q=m.n('TexNoise'); q.inputs['Scale'].default_value=scale; q.inputs['Detail'].default_value=det; q.inputs['Roughness'].default_value=ro; q.inputs['Distortion'].default_value=dist; m.L(mp.outputs[0],q.inputs['Vector']); return q.outputs['Fac']
    def bump(m,h,k=.3,d=.02,normal=None): q=m.n('Bump'); q.inputs['Strength'].default_value=k; q.inputs['Distance'].default_value=d; m.L(h,q.inputs['Height']); (m.L(normal,q.inputs['Normal']) if normal else None); return q.outputs[0]
    def ramp(m,f,cols): q=m.n('ValToRGB'); e=q.color_ramp.elements; e[0].position,e[0].color=cols[0][0],(*cols[0][1],1); e[1].position,e[1].color=cols[-1][0],(*cols[-1][1],1); [setattr(e.new(p),'color',(*c,1)) for p,c in cols[1:-1]]; m.L(f,q.inputs[0]); return q.outputs[0]
    def image(m,A,uv=('cu','cv'),inter='Linear',data=True):
        h,w=A.shape[:2]; im=bpy.data.images.new('i',w,h,float_buffer=False,is_data=data); B=np.ones((h,w,4),'f4'); B[...,:A.shape[2]]=A; im.pixels.foreach_set(B[::-1].ravel()); im.pack(); t=m.n('TexImage',image=im,extension='EXTEND',interpolation=inter); v=m.n('CombineXYZ'); m.L(m.at(uv[0]),v.inputs[0]); m.L(m.at(uv[1]),v.inputs[1]); m.L(v.outputs[0],t.inputs[0]); sp=m.n('SeparateColor'); m.L(t.outputs[0],sp.inputs[0]); return t.outputs[0],sp.outputs
def attr(me,name,v): a=me.attributes.new(name,'FLOAT','POINT'); a.data.foreach_set('value',np.asarray(v,'f4').ravel())
def grid(V,m,name,wrap=False,smooth=True,keep=None,par=None,**at):      # V: rows x columns x 3
    ny,nx=V.shape[:2]; me=bpy.data.meshes.new(name); c=np.arange(nx if wrap else nx-1); i=(np.arange(ny-1)[:,None]*nx+c).ravel(); j=(np.arange(ny-1)[:,None]*nx+(c+1)%nx).ravel(); q=np.stack([i,j,j+nx,i+nx],1)
    if keep is not None: q=q[keep.ravel()[q].all(1)]
    me.vertices.add(ny*nx); me.vertices.foreach_set('co',V.reshape(-1).astype('f4')); me.loops.add(q.size); me.loops.foreach_set('vertex_index',q.ravel().astype('i4')); me.polygons.add(len(q)); me.polygons.foreach_set('loop_start',np.arange(0,q.size,4,dtype='i4')); me.update(); me.polygons.foreach_set('use_smooth',np.full(len(q),smooth)); me.materials.append(m.m if isinstance(m,M) else m)
    for k,v in at.items(): attr(me,k,v)
    return put(me,name,par)
def put(me,name,par=None,loc=(0,0,0),rot=(0,0,0),scale=1.): o=bpy.data.objects.new(name,me); s.collection.objects.link(o); o.location=loc; o.rotation_euler=rot; o.scale=(scale,)*3; o.parent=par; return o
def bead(w,l,h,m,n=28):      # a drop, laid along y
    a=np.linspace(0,2*pi,n,endpoint=False); b=np.linspace(0,pi/2,9); rows=[np.stack([w*math.cos(q)*np.sin(a),l*math.cos(q)*np.cos(a),np.full(n,h*math.sin(q))],-1) for q in b]; o=grid(np.array(rows),m,'bead',True); me=o.data; bpy.data.objects.remove(o); return me
def torus(R,r,m,loc): a=np.linspace(0,2*pi,56,endpoint=False); b=np.linspace(0,2*pi,13); A,B=np.meshgrid(a,b); o=grid(np.stack([(R+r*np.cos(B))*np.cos(A),(R+r*np.cos(B))*np.sin(A),r*np.sin(B)],-1),m,'ring',True); o.location=loc
