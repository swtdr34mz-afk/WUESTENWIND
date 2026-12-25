"""The wooden knob of heat.py alone, turning under the same sun: heat_knob.py OUT 200 SPP -> body000..011.exr (30 degrees apart: their mean is the light, what is left is the grain) and pointer.exr (at twelve)"""
import sys,os; H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H)
src=open(H+'/heat.py').read(); cut=lambda a,b: src[src.index(a):src.index(b)]
head=src[:src.index('# ---------------------------------------------------------------- the ground')]; code=head+'\n'+cut('def dry(name','def charred')
code+='\ninner=mat("inner",(.018,.008,.004),.8,0,.4,40,rvar=.05)\n'+cut('HON=[','glowm=')+cut('NK=11;','yb=U(0')+'\n'+cut('knobw=dry','VAL=[')+cut('cam=bpy.data.cameras.new','if len(sys.argv)>5')+src[src.index('def sun(e'):src.index("if what=='look':\n")]
sys.argv=[sys.argv[0],sys.argv[1],sys.argv[2],sys.argv[3],'knob']; code=code.replace("cam.dof.use_dof=what in('look','glow')","cam.dof.use_dof=False").replace('ZT=1.20; knobw','ZT=1.20; knobw')
exec(code)
e=bpy.data.objects.new('e',None); s.collection.objects.link(e); K=5; e.location=(*U(750,KY,1.20),1.20-.075); o=knob(e,.5); q=[c for c in o.children_recursive][0]
sun(11.5,(1,.60,.29)); world((.20,.115,.10),.62); r.film_transparent=True; r.image_settings.color_mode='RGBA'; w=108; r.use_border=True; r.use_crop_to_border=True; r.border_min_x=(750-w/2)/1500; r.border_max_x=(750+w/2)/1500; r.border_min_y=1-(KY+w/2)/960; r.border_max_y=1-(KY-w/2)/960
q.hide_render=True
for i in range(12): o.rotation_euler[2]=math.radians(-30*i); exr(f'{out}/body{i:03d}.exr')
o.rotation_euler[2]=0; q.hide_render=False; o.is_holdout=True; exr(out+'/pointer.exr')
