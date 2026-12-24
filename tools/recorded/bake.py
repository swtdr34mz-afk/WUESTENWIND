"""the recorded tones for the plugin: flat in pitch, tone without air, one common colour -> res/tones.raw (int16, 48 kHz) + dsp/tones.inc
decode res/notes/*.flac to wav (48 kHz mono) into NEY_REF first"""
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from breath import *
ROOT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..')
FIX=((480,0),(850,3),(1300,1.5),(2600,-7.5),(3900,-12.5),(6500,-18),(30000,-30))      # open, not dull; the hiss stays out because it is air and not here
raw=[]; at=0; rows=[]
for s in sorted(S,key=lambda s:s['k']):
    x=s['x'][:,0]; last=0*x; y=0*x
    for fc,g in FIX: c=fftconvolve(x,firwin(301,fc,fs=SR),'same') if fc<20000 else x; y+=(c-last)*10**(g/20); last=c
    y=y[200:-200]; y/=y.std(); q=np.clip(np.round(y*32767/8),-32767,32767).astype('<i2'); d=s['dev'][200:-200][::480]; d=np.clip(np.round(gau(s['dev'][200:-200],.004*SR)[::480]*200),-127,127).astype(int)
    rows.append((s['k'],at,len(q),d)); raw+=[q,np.zeros(64,'<i2')]; at+=len(q)+64; print(s['name'],s['k'],len(q)/SR,'peak',np.abs(y).max().round(2))
np.concatenate(raw).tofile(os.path.join(ROOT,'res','tones.raw'))
with open(os.path.join(ROOT,'dsp','tones.inc'),'w') as f:
    f.write('/* written by tools/recorded/bake.py: key, start, length (samples in res/tones.raw), own trembling every 10 ms in 1/2 cents */\nstruct Rec { int k, start, len, dev; };\n'); D=[]; r=[]
    for k,a,n,d in rows: r.append(f'{{{k}, {a}, {n}, {len(D)}}}'); D+=list(d)+[0]
    f.write('static const Rec RECS[] = {'+', '.join(r)+'};\nconstexpr int NRECS = %d, RAWLEN = %d;\nstatic const signed char DEV[] = {'%(len(rows),at)); f.write(','.join(map(str,D))); f.write('};\n')
