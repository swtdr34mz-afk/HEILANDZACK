#!/usr/bin/env python3
"""listening round: python3 demos.py RENDER OUTDIR"""
import sys, re, random, subprocess, numpy as np
R, O = sys.argv[1:3]; random.seed(3); N = dict(C=0, D=2, E=4, F=5, G=7, A=9, B=11)
def n(s): m = re.match(r'([A-G])([#b]?)(-?\d)', s); return N[m[1]] + {'': 0, '#': 1, 'b': -1}[m[2]] + 12 * (int(m[3]) + 1)
def voice(txt, bpm, t0=0, gap=.05, v=.5):
    t = t0; o = []
    for w in txt.split():
        if w == '|': continue
        a, d = w.split(':'); d = float(d) * 60 / bpm
        if a != 'r':
            for q in a.split('+'): o.append((max(0, t + random.uniform(-.010, .010)), max(.05, d - gap - random.uniform(0, .02)), n(q), v))
        t += d
    return o, t
def song(vs, bpm, **k):
    o = []; e = []
    for x in vs: a, t = voice(x, bpm, **k); o += a; e.append(t)
    assert max(e) - min(e) < .01, e
    return o
S = {}
# Silent Night (Gruber 1818), four parts, B flat
S['1 WARM - Stille Nacht'] = (0, song([
 'F4:1.5 G4:.5 F4:1 D4:3 | F4:1.5 G4:.5 F4:1 D4:3 | C5:2 C5:1 A4:3 | Bb4:2 Bb4:1 F4:3 | G4:2 G4:1 Bb4:1.5 A4:.5 G4:1 | F4:1.5 G4:.5 F4:1 D4:3 | G4:2 G4:1 Bb4:1.5 A4:.5 G4:1 | F4:1.5 G4:.5 F4:1 D4:3 | C5:2 C5:1 Eb5:1.5 C5:.5 A4:1 | Bb4:3 D5:3 | Bb4:1.5 F4:.5 D4:1 F4:1.5 Eb4:.5 C4:1 | Bb3:6',
 'D4:1.5 Eb4:.5 D4:1 Bb3:3 | D4:1.5 Eb4:.5 D4:1 Bb3:3 | Eb4:2 Eb4:1 Eb4:3 | D4:2 D4:1 D4:3 | Eb4:2 Eb4:1 G4:1.5 F4:.5 Eb4:1 | D4:1.5 Eb4:.5 D4:1 Bb3:3 | Eb4:2 Eb4:1 G4:1.5 F4:.5 Eb4:1 | D4:1.5 Eb4:.5 D4:1 Bb3:3 | Eb4:2 Eb4:1 F4:3 | F4:3 F4:3 | D4:1.5 D4:.5 Bb3:1 A3:3 | F3:6',
 'Bb3:3 F3:3 | Bb3:3 F3:3 | A3:3 C4:3 | Bb3:3 Bb3:3 | Bb3:3 Bb3:3 | Bb3:3 F3:3 | Bb3:3 Bb3:3 | Bb3:3 F3:3 | A3:3 C4:3 | D4:3 Bb3:3 | F3:3 F3:3 | D3:6',
 'Bb2:6 | Bb2:3 Bb1:3 | F2:3 F2:3 | Bb2:3 Bb2:3 | Eb2:3 Eb2:3 | Bb2:3 Bb2:3 | Eb2:3 Eb2:3 | Bb2:3 G2:3 | F2:3 F2:3 | Bb2:3 Bb1:3 | F2:3 F2:3 | Bb1:6'], 66))
# Es ist ein Ros entsprungen (melody 1599), own simple setting, F
S['2 CHORALE - Es ist ein Ros'] = (2, song([
 'C5:2 C5:1 C5:1 D5:1 C5:1 C5:2 A4:2 | Bb4:2 A4:1 G4:2 F4:2 E4:1 F4:2 r:1 | C5:2 C5:1 C5:1 D5:1 C5:1 C5:2 A4:2 | Bb4:2 A4:1 G4:2 F4:2 E4:1 F4:4',
 'A4:2 G4:1 F4:1 F4:1 F4:1 E4:2 D4:2 | D4:2 C4:1 D4:2 D4:2 C4:1 C4:2 r:1 | A4:2 G4:1 F4:1 F4:1 F4:1 E4:2 D4:2 | D4:2 C4:1 D4:2 D4:2 C4:1 C4:4',
 'F4:2 E4:1 C4:1 Bb3:1 A3:1 G3:2 F3:2 | F3:2 F3:1 Bb3:2 A3:2 G3:1 A3:2 r:1 | F4:2 E4:1 C4:1 Bb3:1 A3:1 G3:2 F3:2 | F3:2 F3:1 Bb3:2 A3:2 G3:1 A3:4',
 'F3:2 C3:1 A2:1 Bb2:1 F2:1 C3:2 D3:2 | Bb2:2 F2:1 G2:2 D2:2 C2:1 F2:2 r:1 | F3:2 C3:1 A2:1 Bb2:1 F2:1 C3:2 D3:2 | Bb2:2 F2:1 G2:2 D2:2 C2:1 F2:4'], 92, gap=.07))
S['3 ANGELS'] = (3, song([
 'E4:4 D4:4 | C4:4 B3:4 | F4:4 E4:4 | D4:4 E4:4 | G4:4 F4:4 | E4:4 D4:4 | C4:4 B3:4 | A3:8', 'C4:4 B3:4 | A3:4 G3:4 | C4:4 C4:4 | B3:4 C4:4 | C4:4 C4:4 | A3:4 A3:4 | A3:4 G#3:4 | E3:8',
 'A3:4 G3:4 | F3:4 E3:4 | A3:4 G3:4 | G3:4 G3:4 | E3:4 A3:4 | E3:4 F3:4 | E3:4 E3:4 | C3:8', 'A2:4 G2:4 | F2:4 E2:4 | D2:4 C2:4 | G2:4 C2:4 | C2:4 F2:4 | A2:4 D2:4 | E2:4 E2:4 | A2:8'], 72, gap=.10))
S['4 DEEP'] = (4, song([
 'D4:4 C4:4 | Bb3:4 A3:4 | G3:4 F3:4 | E3:8 | A3:4 Bb3:4 | C4:4 D4:4 | E4:4 C#4:4 | D4:8', 'A3:4 A3:4 | F3:4 F3:4 | D3:4 D3:4 | C#3:8 | F3:4 F3:4 | G3:4 A3:4 | Bb3:4 A3:4 | A3:8',
 'F3:4 E3:4 | D3:4 C3:4 | Bb2:4 A2:4 | A2:8 | D3:4 D3:4 | E3:4 F3:4 | G3:4 E3:4 | F#3:8', 'D2:4 A2:4 | Bb2:4 F2:4 | G2:4 D2:4 | A2:8 | D2:4 Bb2:4 | C2:4 F2:4 | G2:4 A2:4 | D2:8'], 66, gap=.10))
# slow, deep chords, nothing else: what was heard in the church
S['6 BREATH - tiefe Akkorde'] = (1, song([
 'G4:6 | F4:6 | E4:6 | F#4:6 | A4:6 | G4:6 | F4:6 | E4:8', 'E4:6 | D4:6 | C4:6 | D4:6 | F4:6 | E4:6 | D4:4 B3:2 | C4:8',
 'B3:6 | B3:6 | A3:6 | A3:6 | C4:6 | B3:6 | A3:4 G3:2 | G3:8', 'E2:6 | B2:6 | A2:6 | D2:6 | F2:6 | E2:6 | D2:4 G2:2 | C2:8'], 60, gap=.14))
S['7 BREATH - Stille Nacht'] = (1, S['1 WARM - Stille Nacht'][1])
# one long breath in the bass, the hands barely move: is the bass a carpet?
S['8 BREATH - Bass-Teppich'] = (1, song([
 'C4:8 | C4:8 | Bb3:8 | A3:8 | Ab3:8 | G3:8 | G3:12', 'G4:8 | F4:8 | D4:8 | C4:8 | C4:8 | C4:4 B3:4 | C4:12', 'Eb4:8 | D4:8 | G4:8 | F4:8 | Eb4:8 | D4:8 | Eb4:12', 'C2:8 | Bb2:8 | G2:8 | F2:8 | Ab2:8 | G2:8 | C2:12'], 72, gap=.12))
def toccata():
    o = []; t = .1
    def run(txt, d, last=None, octs=(0, -12), v=.9):
        nonlocal t
        w = txt.split()
        for i, a in enumerate(w):
            L = last if (last and i == len(w) - 1) else d
            for z in octs: o.append((t + random.uniform(0, .006), L * .93, n(a) + z, v))
            t += L
    run('A5 G5 A5', .075, 1.15); t += .45; run('G5 F5 E5 D5', .105); run('C#5', .3); run('D5', 1.2); t += .7
    run('A4 G4 A4', .075, 1.1); t += .4; run('E4 F4 C#4', .2); run('D4', 1.1); t += .6
    run('A3 G3 A3', .075, 1.1); t += .4; run('G3 F3 E3 D3', .11); run('C#3', .32); run('D3', 1.3); t += .3
    for i, a in enumerate(['D2', 'C#3', 'E3', 'G3', 'Bb3', 'C#4', 'E4']): o.append((t + i * .24, 4.2 - i * .24, n(a), .9))
    t += 4.25
    for a in ('D2', 'D3', 'A3', 'D4', 'F#4'): o.append((t, 3.6, n(a), .9))
    t += 4.6
    for ch, d in ((['D2', 'D3', 'A3', 'D4', 'F4', 'A4'], 1.5), (['G2', 'D3', 'Bb3', 'D4', 'G4'], 1.5), (['A1', 'E3', 'A3', 'D4', 'E4', 'A4'], 1.5), (['A1', 'E3', 'A3', 'C#4', 'E4', 'A4'], 1.5), (['D2', 'D3', 'A3', 'D4', 'F#4', 'A4', 'D5'], 5.)):
        for a in ch: o.append((t + random.uniform(0, .012), d - .05, n(a), .9))
        t += d
    return o
S['5 FULL - Toccata'] = (5, toccata())
only = sys.argv[3:]
for name, (i, ev) in S.items():
    if only and name[0] not in only: continue
    ev.sort(); nxt = {}
    for j in range(len(ev) - 1, -1, -1):   # a key must come up before it can go down again
        t, l, k, v = ev[j]; ev[j] = (t, max(.05, min(l, nxt.get(k, 1e9) - t - .07)), k, v); nxt[k] = t
    open('/tmp/s.txt', 'w').write(''.join('%f %f %d %f\n' % e for e in ev)); print(subprocess.run([R, str(i), '/tmp/s.txt', '/tmp/s.f32', '6.5'], capture_output=True, text=True).stdout.strip())
    x = np.fromfile('/tmp/s.f32', np.float32).reshape(-1, 2); raw = np.abs(x).max(); np.save('/tmp/%d.npy' % i, x)
    y0 = subprocess.run(['ffmpeg', '-f', 'f32le', '-ar', '48000', '-ac', '2', '-i', '-', '-af', 'ebur128', '-f', 'null', '-'], input=(x / raw * .5).astype(np.float32).tobytes(), capture_output=True).stderr.decode(); lu = float(y0.split('Integrated loudness:')[1].split('I:')[1].split('LUFS')[0]); x = x / raw * min(.89, .5 * 10 ** ((-18 - lu) / 20)); f = int(48000 * 1.5); x[-f:] *= np.linspace(1, 0, f)[:, None] ** 2
    out = '%s/HEILANDZACK %s.mp3' % (O, name); subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', '48000', '-ac', '2', '-i', '-', '-b:a', '256k', out], input=x.astype(np.float32).tobytes(), check=True)
    print(name, 'raw peak %.2f' % raw, 'sec %.0f' % (len(x) / 48000), subprocess.run(['ffmpeg', '-i', out, '-af', 'ebur128', '-f', 'null', '-'], capture_output=True, text=True).stderr.split('Integrated loudness:')[1].split('\n')[1].strip())
