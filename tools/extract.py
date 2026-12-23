"""dissect.py's numbers -> dsp/measured.inc: per note overtones, air, liveliness, and how the note begins. extract.py IN.pkl dsp/measured.inc [corr.npy]"""
import numpy as np, pickle, sys, os
from dissect import bands, SR, HOP, K
R = pickle.load(open(sys.argv[1], 'rb')); NB = 20; NS = 60; cor = np.load(sys.argv[3], allow_pickle=True).item() if len(sys.argv) > 3 and os.path.exists(sys.argv[3]) else {}
def steady(d):
    e = 20 * np.log10(np.sqrt((np.abs(d['A']) ** 2).sum(0)) + 1e-7); n = len(e); top = np.percentile(e, 85); s = e > top - 7; s[:24] = False; s[-8:] = False; return e, top, s
def groups(L): p = 10 ** (L / 10); return 10 * np.log10(np.array([p[0], p[1], p[2], p[3:6].sum(0), p[6:14].sum(0)]) + 1e-12)
def meas(d):
    e, top, s = steady(d); L = 20 * np.log10(np.abs(d['A']) + 1e-6); i = np.where(s)[0]; M = 10 * np.log10((10 ** ((L[:, s]) / 10)).mean(1)) - 10 * np.log10((10 ** (e[s] / 10)).mean()); C, B = bands(d['r'][i[0] * HOP:i[-1] * HOP]); lev = 10 * np.log10((10 ** (e[s] / 10)).mean() / 2)
    return M, 10 * np.log10(B[:NB] + 1e-12) - lev, L[:, s].std(1)
if __name__ == '__main__':
    o = open(sys.argv[2], 'w'); o.write('''/* Measured, not sampled: a real ney, note by note. lv: overtones in dB below the tone, air: third octaves from 100 Hz, dB against the tone,
   fl: how much each overtone lives (dB). START: how its notes begin, 60 steps of 5 ms: level dB, pitch cents, colour of five groups, air dB.
   From "Scale of Huzzam Makam" by ajaysm (CC BY 4.0, CompMusic) and "Ney Phrase Single Note" by yurci (CC BY 3.0, TUMATA), freesound.org. */
struct Anchor { int key; float lv[40], air[20], fl[40]; };\nstatic const Anchor NEYS[] = {\n'''); F = lambda v: ','.join(f'{x:.1f}f' for x in v)
    st = []
    for d in R:
        M, B, S = meas(d); RAW = M.copy(); c = cor.get(d['key']); 
        if c is not None: M = M + c[0]; B = B + c[1]; S = np.maximum(.3, S * c[2])
        n = np.arange(1, len(M) + 1); f0 = 440 * 2 ** ((d['key'] - 69) / 12); M = np.clip(M, RAW - 14, RAW + np.where(n > 8, 5, 14)); hi = n * f0 > 10500; j = int(np.argmax(hi)) if hi.any() else len(M)
        M[j:] = np.minimum(RAW[j:] - 1, np.median(RAW[max(0, j - 4):j]))      # up there the loop would correct into nothing: as measured
        o.write(f"{{{d['key']},{{{F(np.maximum(M, -99))}}},{{{F(np.maximum(B, -99))}}},{{{F(np.minimum(S, 9))}}}}},\n")
        e, top, s = steady(d); L = 20 * np.log10(np.abs(d['A']) + 1e-6); a = int(np.argmax(e > top - 34)); n = min(NS, len(e) - a - 10); i = np.where(s)[0]; ref = groups(L[:, s]).mean(1) - e[s].mean(); cents = 1200 * np.log2(d['f0'] / np.median(d['f0'][s])); fade = np.clip((n - 1 - np.arange(n)) / 16, 0, 1)
        sm = lambda v: np.convolve(np.pad(v, 1, 'edge'), [.25, .5, .25], 'valid'); lv = np.minimum(sm(e[a:a + n]) - top, 1.5) * fade; ce = np.clip(sm(cents[a:a + n]), -110, 110) * fade; g = np.clip(np.array([sm(v) for v in groups(L[:, a:a + n]) - e[a:a + n] - ref[:, None]]), -14, 16) * fade
        r = d['r']; ra = np.array([np.sqrt((r[max(0, (a + q) * HOP - 480):(a + q) * HOP + 480] ** 2).mean()) for q in range(n)]); air = 20 * np.log10(ra + 1e-7); air = np.clip(sm(air - np.median(20 * np.log10(np.array([np.sqrt((r[q * HOP - 480:q * HOP + 480] ** 2).mean()) for q in i[4::4]]) + 1e-7))), -30, 14) * fade
        z = lambda v: np.pad(v, (0, NS - n)); st.append((d['key'], z(lv), z(ce), [z(v) for v in g], z(air)))
    o.write(f'}};\nstatic const int NNEYS = {len(R)};\nstruct Start {{ int key; float lv[60], cents[60], col[5][60], air[60]; }};\nstatic const Start START[] = {{\n')
    for k, a, b, g, r in st: o.write(f"{{{k},{{{F(a)}}},{{{F(b)}}},{{{','.join('{' + F(v) + '}' for v in g)}}},{{{F(r)}}}}},\n")
    o.write(f'}};\nstatic const int NSTART = {len(st)};\n'); o.close()
