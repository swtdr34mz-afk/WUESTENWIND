"""Plays the sound core: phrases as (seconds, key, velocity[, grace key]); key 0 = a breath. Usage: demo.py builds on it."""
import ctypes as C, numpy as np, subprocess, os, random
from scipy.io import wavfile
SO = os.environ.get('NEY_SO', '/tmp/ney.so'); OUT = os.environ.get('NEY_OUT', '/tmp/ney/')
E = C.CDLL(SO); F = C.c_float; V = C.c_void_p; PF = C.POINTER(F); I = C.c_int
E.mk.restype = V; E.kill = getattr(E, 'del'); E.kill.argtypes = [V]; E.st.argtypes = [V, I, F]; E.on.argtypes = [V, I, F, F]; E.off.argtypes = [V, I]
E.lean.argtypes = [V, F]; E.rn.argtypes = [V, PF, PF, I]; E.mq.argtypes = [I, I, I, I, PF]
P = dict(inst=0, air=1, vib=2, vibhz=3, legato=4, slide=5, warm=6, life=7, inhale=8, room=9, size=10, vol=11, mono=12, expr=13, bend=14)
HIJAZ, BAYATI, RAST, SABA, NAHAWAND, KURD, AJAM, SIKAH = range(8); D = 2
def tone(key, scale, root=D, mode=1):
    c = F(); k = E.mq(key, mode, scale, root, C.byref(c)); return k, c.value
def render(ev, secs, curve=None, bend=None, scale=None, root=D, **s):
    e = E.mk()
    for k, x in s.items(): E.st(e, P[k], x)
    q = []
    for t, d, k, v in ev:
        kk, c = tone(k, scale, root) if scale is not None else (k, 0.)
        q += [(t, 1, kk, v, c), (t + d, 0, kk, 0, 0.)]
    q.sort(key=lambda a: (a[0], a[1])); N = int(secs * 48000); B = 64; out = np.zeros((N, 2)); l = (F * B)(); r = (F * B)(); j = 0
    for p in range(0, N - B, B):
        t = p / 48000
        while j < len(q) and q[j][0] <= t:
            _, o, k, v, c = q[j]; (E.on(e, k, v, c) if o else E.off(e, k)); j += 1
        if curve: E.st(e, 13, float(np.interp(t, [c[0] for c in curve], [c[1] for c in curve])))
        if bend: E.st(e, 14, float(np.interp(t, [c[0] for c in bend], [c[1] for c in bend])))
        E.rn(e, l, r, B); out[p:p + B, 0] = l; out[p:p + B, 1] = r
    E.kill(e); return out
def phrase(notes, t0=.4, seed=3):
    """a person: time gives a little, long notes swell, graces come from the finger, not from the grid"""
    rnd = random.Random(seed); ev = []; cv = [(0, .72)]; t = t0
    for i, n in enumerate(notes):
        d, k, v = n[:3]
        if not k: cv += [(t + .02, .6), (t + d - .05, .7)]; t += d; continue
        d *= 1 + rnd.uniform(-.04, .04); nx = notes[i + 1] if i + 1 < len(notes) else (0, 0, 0); a = t
        if len(n) > 3:
            for g in (n[3] if isinstance(n[3], tuple) else (n[3],)): h = rnd.uniform(.065, .095); ev.append((a, h + .015, g, v * .9)); a += h
        ev.append((a, t + d - a + (.04 if nx[1] and nx[1] != k else -.05), k, v))
        if d > 1.1: cv += [(t + .08, .66), (t + d * .45, 1.0), (t + d * .92, .60)]
        else: cv.append((t + d / 2, .84))
        t += d
    return ev, cv, t
def save(name, x, db=-3):
    os.makedirs(OUT, exist_ok=True); x = x / np.abs(x).max() * 10 ** (db / 20); w = OUT + name + '.wav'; wavfile.write(w, 48000, (x * 32767).astype('i2'))
    subprocess.run(['ffmpeg', '-y', '-v', 'quiet', '-i', w, '-b:a', '256k', OUT + name + '.mp3'])
    m = x.mean(1); S = np.abs(np.fft.rfft(m)) ** 2; f = np.fft.rfftfreq(len(m), 1 / 48000)
    print(f'{name}: {len(x)/48000:.0f} s  rms {20*np.log10(x.std()):.1f}  above 5k {10*np.log10(S[f>5000].sum()/S.sum()):.0f} dB  max step {np.abs(np.diff(m)).max():.3f}')
