"""Takes a recorded wind note apart: pitch over time, every overtone's level over time, the air between them. Only numbers go on.
dissect.py DIR OUT.pkl   (files <midi>.wav, 48 kHz)"""
import numpy as np, glob, os, sys, pickle
from scipy.io import wavfile
from scipy.signal import savgol_filter
SR = 48000; HOP = 240; K = 40
def f0track(x, f):
    """phase of the strongest low overtones -> pitch, 5 ms steps"""
    n = len(x); t = np.arange(n) / SR; W = int(SR * max(.02, 5 / f)) | 1; h = np.hanning(W + 2)[1:-1]; h /= h.sum(); best = np.zeros(n); wt = np.zeros(n) + 1e-12
    for k in (1, 2, 3):
        z = np.convolve(x * np.exp(-2j * np.pi * f * k * t), h, 'same'); d = np.gradient(np.unwrap(np.angle(z))) * SR / 2 / np.pi / k; a = np.abs(z) ** 2 * (4 if k == 1 else 1); best += np.clip(d, -f * .08, f * .08) * a; wt += a
    d = best / wt; w = int(SR * .012) | 1; return f + np.convolve(d, np.ones(w) / w, 'same')
def harmonics(x, f0):
    ph = 2 * np.pi * np.cumsum(f0) / SR; W = int(SR * max(.022, 6 / f0.mean())) | 1; h = np.hanning(W + 2)[1:-1]; h /= h.sum(); A = []; tone = np.zeros(len(x))
    for k in range(1, K + 1):
        if f0.mean() * k > 15500: A.append(np.zeros(len(x) // HOP, complex)); continue
        z = 2 * np.convolve(x * np.exp(-1j * k * ph), h, 'same'); A.append(z[::HOP][:len(x) // HOP]); tone += np.real(z * np.exp(1j * k * ph))
    return np.array(A), x - tone, W
def third(x, lo=100, hi=15000):
    c = []; f = lo
    while f < hi: c.append(f); f *= 2 ** (1 / 3)
    return np.array(c)
def bands(r):
    n = len(r); S = np.abs(np.fft.rfft(r * np.hanning(n))) ** 2; q = np.fft.rfftfreq(n, 1 / SR); C = third(r); return C, np.array([S[(q >= c / 2 ** (1 / 6)) & (q < c * 2 ** (1 / 6))].sum() for c in C]) / (np.hanning(n) ** 2).sum() / n * 2
def one(p):
    k = int(os.path.basename(p)[:2]); x = wavfile.read(p)[1].astype(float); f = 440 * 2 ** ((k - 69) / 12); f0 = f0track(x, f); f0 = f0track(x, np.median(f0[len(x) // 4: -len(x) // 5])); A, r, W = harmonics(x, f0); return dict(key=k, x=x, f0=f0[::HOP][:A.shape[1]], A=A, r=r)
if __name__ == '__main__':
    R = [one(p) for p in sorted(glob.glob(sys.argv[1] + '/*.wav'))]; pickle.dump(R, open(sys.argv[2], 'wb'))
    for d in R:
        L = 20 * np.log10(np.abs(d['A']) + 1e-7); e = 20 * np.log10(np.sqrt((np.abs(d['A']) ** 2).sum(0)) + 1e-7); n = len(e); top = np.percentile(e, 90); s = e > top - 9; s[:20] = False; M = np.median(L[:, s] - e[s], 1)
        C, B = bands(d['r'][int(np.argmax(s)) * HOP:(n - int(np.argmax(s[::-1]))) * HOP]); c = 1200 * np.log2(d['f0'] / (440 * 2 ** ((d['key'] - 69) / 12)))
        fl = [np.std(L[j, s] - savgol_filter(L[j], min(61, n // 2 * 2 - 1), 2)[s]) for j in range(8)]; sl = [np.polyfit(e[s], L[j, s], 1)[0] for j in range(8)]
        print(d['key'], 's %.2f' % (n * HOP / SR), 'H', M[:16].round().astype(int)); print('    air/tone 1/3-oct', (10 * np.log10(B + 1e-12) - top + 3)[2:].round().astype(int)); print('    flutter', np.round(fl, 1), 'slope', np.round(sl, 1))
        print('    level 0..200ms', (e[:40:3] - top).round().astype(int), 'cents', c[4:60:5].round().astype(int), '|', np.percentile(c[s], (5, 50, 95)).round().astype(int))
