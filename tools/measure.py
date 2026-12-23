#!/usr/bin/env python3
"""Recorded pipes -> numbers: level, build-up and unrest of every overtone, and the wind between them.
usage: measure.py DIR_OF_RECORDINGS OUT.json   (only numbers leave this script, never sound)"""
import sys, os, json, glob, subprocess, numpy as np
SR = 44100
D = sys.argv[1]
F, G, H = 'Fokker_GrandOrgue/', 'grandorgue-demo/', 'grandorgue-organ-huber/Organ/'
SETS = dict(principal=(F+'HVPrincipal8', 8), octave=(F+'HVOktava4', 4), flute=(F+'HVDubbelflojt8', 8), prestant=(F+'customPrestant4', 4),
            gedackt=(F+'PEDGedakt8', 8), subbass=(F+'PEDSubbas16', 16), montre=(G+'Montre8', 8), bourdon=(G+'Bourdon8', 8), gamba=(G+'Gamba8', 8),
            harmonic=(G+'FlHarm8', 8), oboe=(G+'Hautbois8', 8), octavin=(G+'Octavin2', 2), trumpet=(G+'Trompette8', 8), posaune=(H+'Posaune16', 16))
TA = np.array([0, 8, 16, 26, 38, 52, 70, 95, 130, 180, 260, 400]) / 1000.
def load(p):
    r = subprocess.run(['ffmpeg', '-v', 'error', '-i', p, '-ac', '2', '-ar', str(SR), '-f', 'f32le', '-'], capture_output=True).stdout
    return np.frombuffer(r, np.float32).reshape(-1, 2).astype(float)
def f0of(x, guess):
    n = len(x); w = np.hanning(n); X = np.abs(np.fft.rfft(x * w, 4 * n)); fr = SR / (4. * n); best = (0, guess)
    for c in np.arange(-90, 91, 1.):
        f = guess * 2 ** (c / 1200); k = np.arange(1, 7); s = X[np.minimum(np.round(k * f / fr).astype(int), len(X) - 1)]; s = np.sqrt(s).sum()
        if s > best[0]: best = (s, f)
    return best[1]
def het(x, f0, K, t, per=3):
    n = int(per * SR / f0) | 1; w = np.hanning(n + 2)[1:-1]; w /= w.sum() / 2; m = (np.arange(n) - n // 2) / SR
    E = np.exp(-2j * np.pi * f0 * np.outer(m, np.arange(1, K + 1))) * w[:, None]; pad = np.pad(x, (n, n)); i = (t * SR).astype(int) + n
    return np.stack([pad[a - n // 2:a - n // 2 + n] for a in i]) @ E
out = {}
for name, (d, foot) in SETS.items():
    rows = []
    for p in sorted(glob.glob(os.path.join(D, d, '*.wav'))):
        m = int(os.path.basename(p)[:3]); x = load(p); pitch = 440 * 2 ** ((m - 69) / 12) * 8 / foot
        env = np.sqrt(np.convolve((x ** 2).sum(1), np.ones(441) / 441, 'same')); top = np.median(env[int(.5 * SR):int(1.5 * SR)]) if len(x) > 1.6 * SR else env.max()
        on = int(np.argmax(env > .02 * top)); on = max(0, on - 200); hold = np.where(env > .6 * top)[0][-1]; a, b = on + int(.7 * SR), max(on + int(1.4 * SR), min(hold - int(.1 * SR), on + int(4 * SR)))
        if b - a < SR * .5 or b > len(x): continue
        f0 = f0of(x[a:b].mean(1), pitch); K = int(min(48, 17000 // f0))
        if K < 1: continue
        ts = np.arange(a, b - 100, int(.012 * SR)) / SR; hh = [het(x[:, c], f0, K, ts) for c in (0, 1)]; ph = [np.abs(h) for h in hh]
        lev = np.sqrt((ph[0] ** 2 + ph[1] ** 2).mean(0) / 2); c = int((ph[1] ** 2).sum() > (ph[0] ** 2).sum())
        un = np.std(20 * np.log10(ph[c] + 1e-9), axis=0)
        ta = on / SR + TA; A = np.sqrt(sum(np.abs(het(x[:, q], f0, K, ta, 2.2)) ** 2 for q in (0, 1)) / 2) / (lev + 1e-9)
        # wind: what is left between the overtones, in thirds from 125 Hz
        s = x[a:b, c]; n = len(s); X = np.abs(np.fft.rfft(s * np.hanning(n))) ** 2 * (8 / 3) / n ** 2 * 2; fr = np.arange(len(X)) * SR / n; dist = np.abs(fr / f0 - np.round(fr / f0)); wind = []
        for q in range(21):
            lo, hi = 125 * 2 ** ((q - .5) / 3), 125 * 2 ** ((q + .5) / 3); u = (fr >= lo) & (fr < hi) & (dist * f0 > min(.25 * f0, 25)); wind.append(float(np.sqrt(np.median(X[u]) / .69 * (hi - lo) * n / SR)) if u.sum() > 5 else 0.)
        rows.append(dict(m=m, cents=round(float(1200 * np.log2(f0 / pitch)), 1), lev=[float('%.4g' % v) for v in lev], un=[round(float(v), 2) for v in un], att=np.round(A.T, 3).tolist(), wind=[float('%.3g' % v) for v in wind]))
    out[name] = dict(foot=foot, notes=rows)
    print(name, len(rows), flush=True)
json.dump(out, open(sys.argv[2], 'w'))
