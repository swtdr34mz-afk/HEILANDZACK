#!/usr/bin/env python3
"""A plain box of a church, 32 x 15 x 11 m, plaster and stone, the organ on the gallery at the back, the listener at the altar.
image sources give the first reflections (dsp/nave.inc); Barron's theory gives how much is direct, early and late."""
import numpy as np, itertools
L, W, H = 32., 15., 11.; V = L*W*H; T = 3.1; c = 343.
SRC = [(2.6, 9.6, 6.9), (2.6, 12.2, 6.9)]; MIC = [((25.5, 7.5-.32, 1.9), -1), ((25.5, 7.5+.32, 1.9), 1)]        # C side, C sharp side; two ears / microphones
A = dict(x=.90, y=.94, floor=.955, ceil=.90)      # what each surface gives back (amplitude): chairs and gallery at the ends, plaster, stone, a lighter ceiling
rows = {}
r0 = np.linalg.norm(np.subtract(SRC[0], (25.5, 7.5, 1.9)))
for s, S in enumerate(SRC):
    for m, (M, side) in enumerate(MIC):
        t = []
        for nx, ny, nz in itertools.product(range(-3, 4), range(-4, 5), range(-4, 5)):
            for ux, uy, uz in itertools.product((0, 1), repeat=3):
                p = np.array([(1-2*ux)*S[0]+2*nx*L, (1-2*uy)*S[1]+2*ny*W, (1-2*uz)*S[2]+2*nz*H]); d = p-np.array(M); r = np.linalg.norm(d); dt = (r-r0)/c
                if dt > .088: continue
                hits = abs(nx-ux)+abs(nx), abs(ny-uy)+abs(ny), abs(nz-uz), abs(nz); g = A['x']**hits[0]*A['y']**hits[1]*A['floor']**hits[2]*A['ceil']**hits[3]/r
                az = np.arctan2(d[1]*1., -d[0]); look = np.radians(55)*side; car = .5+.5*np.cos(np.arctan2(np.sin(az-look), np.cos(az-look))); g *= .25+.75*car       # a pair that opens towards the organ
                t.append((dt, g, sum(hits)))
        t.sort(); rows[s, m] = t
E0 = lambda k: sum(g*g for q in rows.values() for dt, g, o in q if (o == 0) == k)
r = r0; q = 31200*T/V*np.exp(-.04*r/T); d, e, l = 100/r**2, q*(1-np.exp(-1.11/T)), q*np.exp(-1.11/T); s = d+e+l
print('distance %.1f m, critical distance %.1f m, direct %.1f %%, early %.1f %%, late %.1f %%' % (r, .057*np.sqrt(V/T), 100*d/s, 100*e/s, 100*l/s), [len(v) for v in rows.values()])
o = ['/* made by tools/room.py: first reflections in a plain nave. time (s), strength, order */', 'struct Tap { float t, g; int o; };']
kd, ke = 1/np.sqrt(E0(True)), 1/np.sqrt(E0(False))
for (s_, m), t in rows.items():
    # strongest forty; those further out go into the late sound anyway
    keep = sorted(sorted([x for x in t if x[2]], key=lambda x: -x[1])[:34]); dr = [x for x in t if x[2] == 0]
    o.append('static const Tap NAVE_%d%d[] = {%s};' % (s_, m, ', '.join('{%.5ff, %.4ff, %d}' % (max(0, dt), g*(ke if od else kd), od) for dt, g, od in dr+keep)))
open('dsp/nave.inc', 'w').write('\n'.join(o)+'\n')
