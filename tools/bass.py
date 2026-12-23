"""Make every bass key equally loud for the ear, in the finished church -> dsp/bass.inc
   usage: bass.py BUILD_COMMAND RENDER   (builds, measures keys 24..62 of BREATH, corrects, three rounds)"""
import subprocess, sys, os, tempfile, numpy as np
F=np.array([20,25,31.5,40,50,63,80,100,125,160,200,250,315,400,500,630,800,1000,1600,2500,4000,8000,16000])
D=np.array([113.,104,96.,88.5,82.5,77.5,73.,69.5,66.5,64,62.5,61.5,61,61,61.5,62.5,63.5,65,67,61.5,60.5,74,80])-65   # about 65 phon
def heard(x):
    X=np.abs(np.fft.rfft(x*np.hanning(len(x))))**2; f=np.fft.rfftfreq(len(x),1/48000)
    return 10*np.log10((X[1:]*10**(-np.interp(np.log(f[1:]),np.log(F),D)/10)).sum()+1e-20)
here=os.path.dirname(os.path.abspath(__file__)); inc=os.path.join(here,'..','dsp','bass.inc'); d=tempfile.mkdtemp(); db=np.zeros(40); hd=np.zeros(61); wk=np.ones(40)
def save():
    open(inc,'w').write('/* made by tools/bass.py: every bass key as loud as the others for the ear, in the finished church. dB for keys 24..63 */\nstatic const float BASS_DB[40] = {'+', '.join('%.1ff'%v for v in db)+'};\n/* the hands, keys 36..96: even, and gently softer towards the top */\nstatic const float HAND_DB[61] = {'+', '.join('%.1ff'%v for v in hd)+'};\n/* the wind in each bass key, keys 24..63 */\nstatic const float WIND_K[40] = {'+', '.join('%.3ff'%v for v in wk)+'};\n')
def measure(k,env=None):
    open(d+'/k','w').write(f'0 6 {k} .5\n'); subprocess.run([sys.argv[2],'1',d+'/k',d+'/o'],capture_output=True,env=env)
    x=np.fromfile(d+'/o',np.float32).reshape(-1,2)[96000:280000].astype(float); return 10*np.log10(sum(10**(heard(x[:,c])/10) for c in (0,1)))
def wind(k):   # the air between the overtones, ear weighted
    measure(k); x=np.fromfile(d+'/o',np.float32).reshape(-1,2)[96000:280000,0].astype(float); f0=440*2**((k-69)/12)/2; X=np.abs(np.fft.rfft(x*np.blackman(len(x))))**2; f=np.fft.rfftfreq(len(x),1/48000)
    n=(np.abs(f/f0-np.round(f/f0))>.22)&(f>100)&(f<6000); return 10*np.log10((X[n]*10**(-np.interp(np.log(f[n]),np.log(F),D)/10)).sum()/.56+1e-20)
# equal for the ear, but the lowest keys must not be pushed: below E they get gently softer (listening round 5: B flat and C far too loud)
LOW=np.interp(range(24,64),[24,33,34,36,38,40,42],[-7,-7,-6.5,-5,-3,-1.5,0])
AIR=np.interp(range(24,64),[24,36,41],[60.5,61.5,66])   # no key may blow louder than this; the softer lowest keys blow softer too
want=np.array([-3.0*max(0,k-60)/12 for k in range(36,97)])
for turn in range(4):
    save(); subprocess.run(['bash',sys.argv[1]],capture_output=True); h=np.array([measure(k,dict(os.environ,HANDS='1')) for k in range(36,97)]); q=h-want; q-=np.mean(q[12:36]); print('hands',turn,'spread %.2f'%q.std(),np.round(q[::6],1))
    if turn<3: hd=np.clip(hd-.95*q,-12,10)
for turn in range(4):
    save(); subprocess.run(['bash',sys.argv[1]],capture_output=True); h=[]
    for k in range(24,63):
        h.append(measure(k))
    h=np.array(h+[h[-1]]); ref=np.mean((h-LOW)[17:27]); h=h-LOW; print(turn,'spread',round(float(np.std(h[4:])),2),np.round(h-ref,1)[::3])
    if turn<3: db=np.clip(db-.9*(h-ref),-12,9); db+=-0.53-np.mean(db[17:27]);   # F to D: approved by ear, stays
    if turn<3: w=np.array([wind(k) for k in range(24,63)]); w=np.append(w,w[-1]); print('   wind',np.round(w[7::3],1)); wk=np.clip((wk*2.4+.167)*10**(np.minimum(AIR-w,np.where(wk<1,3,0))/20)-.167,.05,2.4)/2.4
