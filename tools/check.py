"""tuning of every scale tone (also quarter tones), overtones, noise between them, level per key"""
from play import *
def pitch(x, f):
    n = len(x); w = x * np.hanning(n); X = np.abs(np.fft.rfft(w, n * 8)); q = np.fft.rfftfreq(n * 8, 1 / 48000); m = (q > f * .94) & (q < f * 1.06); i = np.argmax(np.where(m, X, 0)); return 1200 * np.log2(q[i] / f)
if __name__ == '__main__':
    worst = 0; n = 0
    for inst, lo in ((0, 60), (1, 55), (2, 48)):
        for sc in range(8):
            for k in range(lo, lo + 30, 1 if sc < 2 else 4):
                kk, c = tone(k, sc); f = 440 * 2 ** ((kk + c / 100 - 69) / 12); x = render([(0, 2.6, k, .7)], 2.6, scale=sc, inst=inst, vib=0, life=0, room=0, inhale=0)[48000:115200].mean(1)
                e = abs(pitch(x, f)); worst = max(worst, e); n += 1
                if e > 5: print('off', inst, sc, k, round(e, 1))
    print(n, 'tones, worst', round(worst, 2), 'cents')
    for inst, keys in ((0, (60, 65, 70, 74, 79, 84, 88)), (2, (48, 55, 62, 69))):
        for k in keys:
            for v in (.35, .9):
                x = render([(0, 3, k, v)], 3, inst=inst, vib=0, room=0, inhale=0)[48000:].mean(1); f = 440 * 2 ** ((k - 69) / 12); X = np.abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2; q = np.fft.rfftfreq(len(x), 1 / 48000)
                H = np.array([X[abs(q - f * h) < f * .06].sum() for h in range(1, 9)]); tot = X.sum(); har = sum(X[abs(q - f * h) < f * .06].sum() for h in range(1, 40))
                print(inst, k, v, 'rms %.1f' % (20 * np.log10(x.std())), 'H', (10 * np.log10(H / H.max())).round().astype(int), 'air %.0f' % (10 * np.log10((tot - har) / har)))
