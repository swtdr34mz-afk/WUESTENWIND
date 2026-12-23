import sys; from play import *; import play
def solo(name, notes, tail=4.2, seed=3, **k):
    ev, cv, t = phrase(notes, seed=seed); o = dict(inst=0, slide=.30, vib=.55, vibhz=4.8, air=.5, life=.5, room=.34, size=.52, warm=.55, legato=.6, inhale=.4); o.update(k)
    x = render(ev, t + tail, curve=cv, bend=play.phrase.bend, **o)
    if name: save(name, x)
    return x
hijaz = [(3.0,69,.6,0,'u'),(.28,70,.6),(.28,69,.6),(.28,67,.6),(.45,66,.6),(1.7,67,.62,69),(.22,66,.6),(.22,67,.6),(.35,66,.6),(.5,63,.58),(3.2,62,.6,63,'f'),(1.0,0,0),
 (.3,62,.55),(.3,63,.6),(.7,66,.68,0,'u'),(.24,67,.7),(.24,69,.7),(2.4,70,.8,(69,72)),(.24,69,.7),(.24,70,.7),(.24,69,.7),(.24,67,.65),(.4,66,.6),(2.0,67,.6,69,'f'),(1.0,0,0),
 (.45,69,.7),(.3,72,.75),(3.0,74,.88,75,'pu'),(.18,75,.8),(.18,74,.8),(.2,72,.75),(.2,70,.7),(1.6,69,.7,70),(.2,70,.65),(.2,69,.65),(.22,67,.6),(.26,66,.6),(.34,67,.6),(.42,66,.6),(.7,63,.58,(66,)),(4.6,62,.55,(63,62,63),'f')]
bayati = [(2.6,62,.55,0,'u'),(.45,64,.55),(.45,65,.6),(2.1,67,.65,69,'p'),(.22,65,.6),(.22,67,.6),(.22,65,.6),(.5,64,.6),(3.0,62,.55,64,'f'),(1.1,0,0),
 (.3,65,.6),(.3,67,.65),(2.0,69,.75,70,'u'),(.22,70,.7),(.22,69,.7),(.3,67,.65),(.4,65,.6),(.22,67,.62),(.22,65,.6),(2.2,64,.6,65),(.3,62,.55),(.5,60,.55,0,'p'),(2.4,62,.6,64,'f'),(1.1,0,0),
 (.35,69,.7),(.35,70,.7),(2.6,72,.82,74,'u'),(.2,74,.75),(.2,72,.75),(.2,70,.7),(.3,69,.68),(1.4,67,.65,69),(.22,69,.62),(.22,67,.6),(.3,65,.6),(1.4,64,.55,(65,64,65)),(4.6,62,.5,64,'f')]
high = [(2.4,74,.7,0,'u'),(.3,75,.7),(.3,78,.75),(2.6,79,.85,81),(.22,78,.75),(.22,79,.75),(.22,78,.75),(.4,75,.7),(2.6,74,.7,75,'f'),(1.0,0,0),(.4,79,.75),(3.0,81,.88,82,'pu'),(.2,82,.8),(.2,81,.8),(.25,79,.75),(.35,78,.7),(1.2,79,.7,81),(.3,78,.65),(.4,75,.62),(4.2,74,.6,(75,74,75),'f')]
deep = [(4.0,50,.7,0,'u'),(.6,51,.65),(.6,54,.7),(3.4,55,.75,57),(.4,54,.65),(.4,55,.65),(.7,51,.65),(4.0,50,.65,51,'f'),(1.2,0,0),(1.0,57,.75,0,'u'),(.5,58,.75),(3.0,57,.8,58),(.5,55,.7),(.5,54,.65),(1.0,51,.65),(5.2,50,.65,51,'f')]
glide = [(2.4,62,.6),(2.6,69,.72),(1.8,67,.65),(1.8,70,.75),(2.4,69,.65),(1.2,66,.6),(2.8,62,.6,0,'f'),(1.0,0,0),(1.8,69,.7),(3.4,74,.85),(1.6,72,.7),(1.6,69,.65),(1.4,67,.6),(1.4,63,.6),(4.2,62,.55,0,'f')]
def level(x): return x / np.sqrt((x ** 2).mean())
if __name__ == '__main__':
    w = sys.argv[1] if len(sys.argv) > 1 else '123456'
    if '1' in w: solo('1 Ney solo Hijaz V2', hijaz, scale=HIJAZ)
    if '2' in w: solo('2 Ney solo Bayati V2', bayati, scale=BAYATI, seed=5)
    if '3' in w: solo('3 Bass-Ney ganz tief V2', deep, scale=HIJAZ, inst=2, vib=.42, size=.6, room=.4)
    if '4' in w: solo('4 Ney gleitende Toene V2', glide, scale=HIJAZ, slide=.8, vib=.5)
    if '5' in w:   # two deep neys hold tonic and fifth, one after the other they breathe; the solo sings above
        a = solo(None, hijaz, scale=HIJAZ, room=.42, size=.6); b = solo(None, high, scale=HIJAZ, room=.42, size=.6, seed=9); g = int(48000 * 2.6); y0 = np.zeros((len(a) + len(b) - g, 2)); y0[:len(a)] += a; y0[len(a) - g:] += b
        n = len(y0); T = n / 48000; x = y0 / y0.std() * .05
        for key, per, off, g, p in ((50, 7.4, .1, .040, -.3), (57, 6.7, 1.9, .021, .35)):
            ev = []; cv = [(0, .6)]; t = off
            while t < T - 7: ev.append((t, per - .55, key, .5)); cv += [(t, .55), (t + per * .45, .95), (t + per - .7, .6)]; t += per
            y = render(ev, T, curve=cv, inst=2, vib=.12, room=.5, size=.62, warm=.7)[:n]; y = np.pad(y, ((0, n - len(y)), (0, 0))); x = x + y / y.std() * g * np.array([1 - p, 1 + p])
        save('5 Ney ueber tiefem Bordun V2', x)
    if '6' in w:   # the real one first, then ours, same notes
        out = []; D_ = os.environ.get('NEY_REF', '/home/claude/ref/ney0/')
        for k in (64, 74, 81, 84):
            r = wavfile.read(f'{D_}{k}.wav')[1].astype(float); r[-2400:] *= np.linspace(1, 0, 2400); T = len(r) / 48000; y = render([(.02, T - .10, k, .72)], T + .5, inst=0, vib=.12, inhale=0, room=.10, size=.2)
            out += [np.stack([r, r], 1) / np.sqrt((r ** 2).mean()) * .1, np.zeros((14400, 2)), level(y[:int(T * 48000)])[:1] * 0, y / np.sqrt((y[:int(T * 48000)] ** 2).mean()) * .1, np.zeros((19200, 2))]
        save('6 Vergleich erst echt dann V2', np.concatenate(out))
