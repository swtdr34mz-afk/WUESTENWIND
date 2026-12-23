"""Plays the sound core: phrases as (seconds, key, velocity[, grace key]); key 0 = a breath. Usage: demo.py builds on it."""
import ctypes as C, numpy as np, subprocess, os, random
from scipy.io import wavfile
SO = os.environ.get('NEY_SO', '/tmp/ney.so'); OUT = os.environ.get('NEY_OUT', '/tmp/ney/')
E = C.CDLL(SO); F = C.c_float; V = C.c_void_p; PF = C.POINTER(F); I = C.c_int
E.mk.restype = V; E.kill = getattr(E, 'del'); E.kill.argtypes = [V]; E.st.argtypes = [V, I, F]; E.on.argtypes = [V, I, F, F]; E.off.argtypes = [V, I]
E.lean.argtypes = [V, F]; E.rn.argtypes = [V, PF, PF, I]; E.mq.argtypes = [I, I, I, I, PF]
P = dict(inst=0, air=1, vib=2, vibhz=3, legato=4, slide=5, warm=6, life=7, inhale=8, room=9, size=10, vol=11, mono=12, expr=13, bend=14, raw=15)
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
def phrase(notes, t0=.4, seed=3, ease=1.):
    """a person plays: (seconds, key, velocity[, grace key(s)[, how]]). how: p = a push of breath instead of a bound note, u = found from below, f = falls at the end.
    Time breathes with the phrase, every long note is a small story of its own (soft, opening, letting go), graces come from the finger"""
    rnd = random.Random(seed); ev = []; cv = [(0, .62)]; bd = [(0, 0)]; t = t0; ph = []; cur = []
    for n in notes:
        if n[1]: cur.append(n)
        else: ph.append((cur, n[0])); cur = []
    ph.append((cur, 0))
    for c, rest in ph:
        T = sum(n[0] for n in c); u = 0; cv.append((t - .03, .60))
        for i, n in enumerate(c):
            d, k, v = n[:3]; x = u / max(T, .1); u += d; how = n[4] if len(n) > 4 else ''; gr = n[3] if len(n) > 3 and n[3] else (); gr = gr if isinstance(gr, tuple) else (gr,)
            lean = 1 + .10 * ease * (np.cos(2 * np.pi * x) * .5) + (.12 * ease if i == len(c) - 1 else 0); d = d * lean * (1 + rnd.uniform(-.05, .05)); nx = c[i + 1] if i + 1 < len(c) else None; a = t; arc = .74 + .24 * np.sin(np.pi * min(1, .12 + x * .95))
            for g in gr: h = rnd.uniform(.055, .10); ev.append((a, h + .015, g, v * .9)); a += h
            push = nx and ('p' in (nx[4] if len(nx) > 4 else '') or nx[1] == k); e = t + d + (.04 if nx and not push else -.045 if nx else -.02); ev.append((a, e - a, k, v))
            if 'u' in how: q = rnd.uniform(.5, .9); bd += [(a - .001, 0), (a, -q), (a + .05, -q * .8), (a + rnd.uniform(.16, .24), 0)]
            if 'f' in how: bd += [(e - .28, 0), (e, -rnd.uniform(.5, .9)), (e + .25, -.9), (e + .26, 0)]
            if d > 1.0: q = rnd.uniform(.35, .6); cv += [(t + .10, arc - .16), (t + d * q, min(1, arc + .08)), (t + d * .80, arc - .04), (t + d * .97, arc - .24)]
            else: cv.append((t + d * .5, arc + rnd.uniform(-.05, .05)))
            t += d
        t += rest * (1 + rnd.uniform(-.1, .15))
    phrase.bend = sorted(bd); return ev, sorted(cv), t
def save(name, x, db=-3):
    os.makedirs(OUT, exist_ok=True); x = x / np.abs(x).max() * 10 ** (db / 20); w = OUT + name + '.wav'; wavfile.write(w, 48000, (x * 32767).astype('i2'))
    subprocess.run(['ffmpeg', '-y', '-v', 'quiet', '-i', w, '-b:a', '256k', OUT + name + '.mp3'])
    m = x.mean(1); S = np.abs(np.fft.rfft(m)) ** 2; f = np.fft.rfftfreq(len(m), 1 / 48000)
    print(f'{name}: {len(x)/48000:.0f} s  rms {20*np.log10(x.std()):.1f}  above 5k {10*np.log10(S[f>5000].sum()/S.sum()):.0f} dB  max step {np.abs(np.diff(m)).max():.3f}')
