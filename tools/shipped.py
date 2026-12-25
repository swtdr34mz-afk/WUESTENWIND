"""Plays the plugin files as they were sent out, in a host: shipped.py PLUGIN.vst3 OUT.npy fresh|his|chromatic [window]
   window: in real time, 64 samples at a time, with the panel open - and how late the sound ever was."""
import sys, time, threading, numpy as np
from pedalboard import load_plugin
import os; path, out, how = os.path.abspath(sys.argv[1]), *sys.argv[2:4]; window = len(sys.argv) > 4; sr, block = 48000, 64
inner = os.path.join(path, 'Contents', 'x86_64-win', os.path.basename(path)); path = inner if os.path.isfile(inner) else path
p = load_plugin(path); names = p.parameters; val = lambda: {k: round(float(v.raw_value), 4) for k, v in names.items() if k in ('reed','slide','air','life','vibrato','rate','wood','warm','room','size','volume','mpe','scale','white_keys','maqam','root','instrument')}
HIS = dict(reed=.87, slide=.23, air=.57, life=.31, wood=.85, vibrato=.65, rate=.62, warm=.28, room=.35, size=.52)
if how != 'fresh':
    for k, v in HIS.items(): names[k].raw_value = v
    names['scale'].raw_value = 1.0
print(how, val(), flush=True)
line = [(.3,1.5,62),(1.7,1.95,64),(1.9,2.2,65),(2.15,2.45,67),(2.4,3.6,69),(3.7,3.9,67),(3.95,4.15,65),(4.2,5.2,62),(5.4,6.4,50),(6.3,7.4,57)] if how != 'chromatic' else [(.2 + .3 * i, .2 + .3 * i + .33, 55 + i) for i in range(24)]
ev = sorted([(a, bytes([0x90, k, 95])) for a, b, k in line] + [(b, bytes([0x80, k, 0])) for a, b, k in line], key=lambda e: e[0]); total = 8.0; n = int(total * sr / block); res = np.zeros((2, n * block), 'f4'); late = []; cost = []
def play():
    t0 = time.perf_counter(); k = 0
    for i in range(n):
        a, b = i * block / sr, (i + 1) * block / sr; m = []
        while k < len(ev) and ev[k][0] < b: m.append((ev[k][1], max(0., ev[k][0] - a))); k += 1
        if window:
            while time.perf_counter() - t0 < a: time.sleep(0)
        c = time.perf_counter(); res[:, i * block:(i + 1) * block] = p.process(m, duration=block / sr, sample_rate=sr, num_channels=2, buffer_size=block, reset=False); d = time.perf_counter()
        cost.append(d - c); late.append(d - t0 - b)
if window:
    stop = threading.Event(); w = threading.Thread(target=lambda: (time.sleep(1.5), play(), stop.set())); w.start(); p.show_editor(stop); w.join(); late = np.array(late) * 1000; cost = np.array(cost) * 1000
    print(f'   with the panel open: one block takes {np.median(cost):.2f} ms, longest {cost.max():.2f}, 99.9 % under {np.percentile(cost, 99.9):.2f}; blocks more than 5 ms late: {(late > 5).sum()} of {n}', flush=True)
else: play()
np.save(out, res); print('   peak', round(float(abs(res).max()), 3), 'settings after:', val(), flush=True)
