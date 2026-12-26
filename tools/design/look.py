"""a quick look at a render: look.py IN.exr OUT.png [gain]"""
import sys,numpy as np,OpenEXR; from PIL import Image
c=OpenEXR.File(sys.argv[1]).channels(); z=c['RGBA' if 'RGBA' in c else 'RGB'].pixels[...,:3].astype('f4')*(float(sys.argv[3]) if len(sys.argv)>3 else 1.)
aces=lambda z:np.clip((z*(2.51*z+.03))/(z*(2.43*z+.59)+.14),0,1)**(1/2.2); Image.fromarray((aces(np.maximum(z,0))*255).astype('u1')).save(sys.argv[2])
