"""The panel as it will look, put together from the renders: stills, or frames of someone playing.
   python3 preview.py RENDERDIR OUT still NAME STOP key,key,...   |   film SCORES.json AUDIO.f32"""
import sys, os, json, math, subprocess; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from grade import *
from PIL import Image, ImageDraw, ImageFont
HERE=os.path.dirname(os.path.abspath(__file__)); D,OUT,MODE=sys.argv[1:4]; K=2 if MODE=='still' else 1; W,H=1500,960; WX,WY,WW,WH=50,44,1400,576
PX=lambda i:round(50+1400/13*(i+.5)); YK=818; STOPS=['WARM','CHORALE','ANGELS','DEEP','FULL']; AMB=(255,190,92)
def rs(a,w,h): return cv2.resize(a,(w,h),interpolation=cv2.INTER_AREA) if a.shape[1]!=w else a
night=rs(exr(D+'/night.exr'),WW*K,WH*K); speak=rs(exr(D+'/speak.exr'),WW*K,WH*K); J=json.load(open(D+'/prospect.json')); pipes=J['pipes']
xs=np.arange(WW*K)/K; od=sorted(pipes,key=lambda p:p['x']); M={}
sm=lambda e:np.clip(e,0,1)**2*(3-2*np.clip(e,0,1))
for i,p in enumerate(od):
    a=(od[i-1]['x']+od[i-1]['r']+p['x']-p['r'])/2 if i else -99; b=(p['x']+p['r']+od[i+1]['x']-od[i+1]['r'])/2 if i<60 else 9999; M[p['key']]=(sm((xs-a)/3+.5)*sm((b-xs)/3+.5)).astype(np.float32)
P={p['key']:p for p in pipes}
yy=np.arange(WH*K)[:,None]/K; xx=xs[None]; sh=((1-.60*np.exp(-yy/12))*(1-.45*np.exp(-xx/9))*(1-.40*np.exp(-(WW-xx)/9))*(1-.35*np.exp(-(WH-yy)/8)))[...,None].astype(np.float32)
mk=Image.new('L',(WW*K*2,WH*K*2),0); ImageDraw.Draw(mk).rounded_rectangle((4*K,4*K,(WW-2)*K*2,(WH-2)*K*2),11*K*2,fill=255); mk=np.asarray(mk.resize((WW*K,WH*K),Image.LANCZOS))[...,None]/255.
def halo(x,y,r): return np.exp(-((xx-x)**2+((yy-y)*1.0)**2)/(2*r*r)).astype(np.float32)
CAN=[(halo(x,y,46)) for x,y in J['candles']]
panel=Image.open(D+'/panel.png').convert('RGB').resize((W*K,H*K),Image.LANCZOS) if K==1 else Image.open(D+'/panel.png').convert('RGB')
def sprite(f,u):
    im=Image.open(f).convert('RGBA').resize((u*K,u*K),Image.LANCZOS); a=np.asarray(im).astype(float).copy(); n=a.shape[0]; q=np.arange(n)-n/2+.5; r=np.hypot(q[None],q[:,None])/(n/2); al=a[...,3]; a[...,3]=np.where(al>=235,al,np.clip((al-5)*1.02,0,255)*np.clip((.99-r)/.22,0,1)); return Image.fromarray(a.astype('uint8'))
KV={5:55,6:48,7:40,8:0,9:55,10:65,11:95,12:75}
for i,v in KV.items(): s=sprite(f'{D}/knob{v:02d}.png',140); panel.paste(s,((PX(i)+7-70)*K,(YK+7-70)*K),s)
F=lambda z:ImageFont.truetype(HERE+'/fonts/Barlow-SemiBold.ttf',int(z*K))
def plates(im,name):
    d=ImageDraw.Draw(im); t=Image.open(HERE+'/../../res/swtdr34mz-tag.png').convert('RGBA'); w=158*K; h=round(t.height*w/t.width); t=t.resize((w,h),Image.LANCZOS); im.paste(t,(77*K,round(661*K-h/2)),t)
    for x in(260,295): d.ellipse(((x-10.5)*K,650.5*K,(x+10.5)*K,671.5*K),outline=AMB,width=max(1,round(1.3*K)))
    d.text((260*K,661*K),'?',fill=AMB,font=F(16),anchor='mm'); d.rounded_rectangle((289*K,656.5*K,298*K,665.5*K),2*K,fill=AMB); d.arc((295.5*K,657.5*K,302*K,663.5*K),-90,90,fill=AMB,width=max(1,round(1.4*K)))
    d.text((1265*K,661*K),name,fill=(255,214,140),font=F(21),anchor='mm'); 
    for x,s in((1156,-1),(1424,1)): d.polygon([((x+5*s)*K,661*K),((x-4*s)*K,655*K),((x-4*s)*K,667*K)],fill=AMB)
    d.rounded_rectangle((1360*K,650*K,1404*K,672*K),4*K,outline=AMB,width=max(1,round(1.2*K))); d.text((1382*K,661*K),'SAVE',fill=AMB,font=F(12.5),anchor='mm')
SHEET=[]
for on in range(5):
    q=panel.copy()
    for i in range(5): s=sprite(f'{D}/stop{i}{int(i==on)}.png',150); q.paste(s,((PX(i)+7-75)*K,(YK+7-75)*K),s)
    plates(q,STOPS[on]); SHEET.append(q)
    if MODE=='still' and on==STOPS.index(sys.argv[5]): break
SHEET=[np.asarray(q)[...,::-1].copy() for q in SHEET]
class Motes:      # dust in the breath of a speaking pipe
    def __init__(s): s.r=np.random.default_rng(5); s.p=[]
    def step(s,w,dt):
        for k,v in w.items():
            if v>.3 and s.r.random()<dt*7*v: q=P[k]; s.p.append([q['x']+s.r.uniform(-1,1)*q['r']*1.1,q['mouth']-4,s.r.uniform(-5,5),-s.r.uniform(22,60),0,s.r.uniform(1.6,3.6),s.r.uniform(.5,1.1),s.r.uniform(0,6.28)])
        for m in s.p: m[4]+=dt; m[0]+=(m[2]+7*math.sin(m[4]*2+m[7]))*dt; m[1]+=m[3]*dt; m[3]*=1-.35*dt
        s.p=[m for m in s.p if m[4]<m[5]]
    def draw(s,a):
        for m in s.p:
            g=math.sin(math.pi*m[4]/m[5])**.8*(.7+.3*math.sin(m[4]*9+m[7])); r=m[6]*K; n=int(4*r)+2; cx,cy=m[0]*K,m[1]*K; x0,y0=int(cx)-n,int(cy)-n
            if x0<0 or y0<0 or x0+2*n+1>=a.shape[1] or y0+2*n+1>=a.shape[0]: continue
            gx=np.exp(-((np.arange(2*n+1)+x0-cx)**2)/(2*r*r)); gy=np.exp(-((np.arange(2*n+1)+y0-cy)**2)/(2*r*r)); a[y0:y0+2*n+1,x0:x0+2*n+1]+=(gy[:,None]*gx[None]*g*1.1)[...,None]*np.float32([1,.55,.2])
def frame(on,w,t,motes):
    a=night.copy(); fl=np.zeros(night.shape[:2],np.float32)
    for i,h in enumerate(CAN): fl+=h*(.16*(math.sin(t*7.3+i*1.7)*.5+math.sin(t*12.1+i*2.9)*.3+math.sin(t*3.1+i)*.4))
    a*=(1+fl)[...,None]; g=np.zeros(WW*K,np.float32)
    for k,v in w.items(): g+=M[k]*v
    if g.max()>0: a+=speak*g[None,:,None]
    motes.draw(a); im=film(bloom(a,K/2)*sh); f=SHEET[on].copy(); q=f[WY*K:(WY+WH)*K,WX*K:(WX+WW)*K]; q[:]=((im[...,::-1]*255)*mk+q*(1-mk)+.5).astype(np.uint8); return f
if __name__=='__main__':
    if MODE=='still':
        keys=[int(k) for k in sys.argv[6].split(',') if k] if len(sys.argv)>6 else []; SHEET=[None]*(len(SHEET)-1)+[SHEET[-1]]; m=Motes(); w={k:1. for k in keys}
        for _ in range(90): m.step(w,1/30.)
        cv2.imwrite(f'{OUT}/{sys.argv[4]}.png',frame(STOPS.index(sys.argv[5]),w,1.,m))
    else:
        ev=json.load(open(sys.argv[4])); T=ev['len']; m=Motes(); w={k:0. for k in P}; fps=30
        p=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','bgr24','-s',f'{W}x{H}','-r',str(fps),'-i','-','-f','f32le','-ar','48000','-ac','2','-i',sys.argv[5],'-c:v','libx264','-crf','17','-preset','veryfast','-pix_fmt','yuv420p','-c:a','aac','-b:a','256k','-shortest','-movflags','+faststart',OUT],stdin=subprocess.PIPE)
        for n in range(int(T*fps)):
            t=n/fps; on=[s for q,s in ev['stops'] if q<=t][-1]; down={k for a,l,k in ev['notes'] if a<=t<a+l}
            for k in w: w[k]+=((1. if k in down else 0.)-w[k])*(.55 if k in down else .22); w[k]=0 if w[k]<.004 else w[k]
            m.step(w,1/fps); p.stdin.write(frame(on,{k:v for k,v in w.items() if v},t,m).tobytes())
        p.stdin.close(); p.wait()
