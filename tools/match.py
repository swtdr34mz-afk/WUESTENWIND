"""Closed loop: our notes go through the same dissection as the real ones; what differs is corrected in the tables. match.py REAL.pkl [rounds]"""
import sys, pickle, subprocess, os, numpy as np
from play import *; import dissect; from extract import meas, steady
RE = pickle.load(open(sys.argv[1], 'rb')); H = os.path.dirname(os.path.abspath(__file__))
def life(d):
    e, top, s = steady(d); i = np.where(s)[0]; c = 1200 * np.log2(d['f0'] / np.median(d['f0'][s])); o = []
    for q in (c[i[0]:i[-1]], e[i[0]:i[-1]]):
        n = len(q); X = np.abs(np.fft.rfft(q - np.polyval(np.polyfit(np.arange(n), q, 1), np.arange(n)))) ** 2 / n ** 2 * 2; f = np.fft.rfftfreq(n, .005); o += [np.sqrt(X[(f >= a) & (f < b)].sum()) for a, b in ((0, 3), (3, 8), (8, 20), (20, 60))]
    return np.array(o)
def ours(k, seed=0, secs=3.2):
    x = render([(.02 * seed, secs, k, .7)], secs, inst=0, raw=1, vib=0, inhale=0, life=.5, warm=.5).mean(1) * 2 ** .5; f = 440 * 2 ** ((k - 69) / 12); f0 = dissect.f0track(x[int(.02 * seed * 48000):], f); y = x[int(.02 * seed * 48000):]; A, r, W = dissect.harmonics(y, f0); return dict(key=k, x=y, f0=f0[::dissect.HOP][:A.shape[1]], A=A, r=r)
if __name__ == '__main__':
    cor = np.load('/tmp/cor.npy', allow_pickle=True).item() if len(sys.argv) > 3 else {}   # third argument: go on from last time
    step = .5 if cor else .8
    for rnd in range(int(sys.argv[2]) if len(sys.argv) > 2 else 5):
        E1 = []; E2 = []; E3 = []; LR = []; LO = []
        for d in RE:
            M, B, S = meas(d); us = [meas(o) for o in (ours(d['key'], q) for q in range(3))]; m, b, s = [np.mean([u[j] for u in us], 0) for j in range(3)]
            n = int((M > -90).sum()); w = np.arange(len(M)) < n; e = np.where(w, M - m, 0); eb = B - b; E1.append(abs(e[:20][w[:20]]).mean()); E2.append(abs(eb[3:]).mean()); E3.append((S[1:12] / s[1:12]).mean())
            c = cor.setdefault(d['key'], [np.zeros(len(M)), np.zeros(len(B)), np.ones(len(M))]); c[0] += step * np.clip(e, -12, 12); c[1] += .8 * np.clip(eb, -12, 12); c[2] = np.clip(c[2] * (S / np.maximum(s, .1)) ** .7, .1, 2.5)
            LR.append(life(d)); LO.append(life(ours(d['key'], 1)))
        print(rnd, 'overtones off by %.1f dB, air %.1f dB, liveliness x%.2f' % (np.mean(E1), np.mean(E2), np.mean(E3)))
        np.save('/tmp/cor.npy', cor, allow_pickle=True); subprocess.run([sys.executable, H + '/extract.py', sys.argv[1], H + '/../dsp/measured.inc', '/tmp/cor.npy']); subprocess.run([H + '/build.sh'])
        import play; play.E = C.CDLL.__new__(C.CDLL)
        so = f'/tmp/ney{rnd}.so'; subprocess.run(['cp', '/tmp/ney.so', so]); L = C.CDLL(so); o = C.CDLL(play.SO) if False else L
        o.mk.restype = V; o.kill = getattr(o, 'del'); o.kill.argtypes = [V]; o.st.argtypes = [V, I, F]; o.on.argtypes = [V, I, F, F]; o.off.argtypes = [V, I]; o.rn.argtypes = [V, PF, PF, I]; o.mq.argtypes = [I, I, I, I, PF]; play.E = o
    print('real  cents', np.round(np.median(LR, 0)[:4], 1), 'dB', np.round(np.median(LR, 0)[4:], 2)); print('ours  cents', np.round(np.median(LO, 0)[:4], 1), 'dB', np.round(np.median(LO, 0)[4:], 2))
