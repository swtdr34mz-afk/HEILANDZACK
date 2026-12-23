"""Turns the renders into the plugin's pictures.   python3 assets.py RENDERDIR ../../res/gui [window|front|parts ...]"""
import sys, os, random, json; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from grade import *
src,out=sys.argv[1:3]; todo=sys.argv[3:] or ['window','front','parts']; K=2; X0,Y0,WW,HH=50,44,1400,576; os.makedirs(out,exist_ok=True)
def jpg(im,n,q=90): im.save(f'{out}/{n}.jpg',quality=q,subsampling=0)
panel=Image.open(f'{src}/panel.png').convert('RGB'); assert panel.size==(1500*K,960*K)
if 'window' in todo:      # the church with silent pipes, and with every pipe speaking: the plugin mixes the two, pipe by pipe
    night=exr(f'{src}/night.exr'); speak=exr(f'{src}/speak.exr'); assert night.shape[:2]==(HH*K,WW*K)
    m=Image.new('L',(WW*K*2,HH*K*2),0); ImageDraw.Draw(m).rounded_rectangle((4*K,4*K,(WW-2)*K*2,(HH-2)*K*2),11*K*2,fill=255); m=m.resize((WW*K,HH*K),Image.LANCZOS)
    yy=np.arange(HH*K)[:,None]/K; xx=np.arange(WW*K)[None]/K; sh=((1-.60*np.exp(-yy/12))*(1-.45*np.exp(-xx/9))*(1-.40*np.exp(-(WW-xx)/9))*(1-.35*np.exp(-(HH-yy)/8)))[...,None].astype(np.float32)
    frame=panel.crop((X0*K,Y0*K,(X0+WW)*K,(Y0+HH)*K))
    for n,a in (('night',night),('speak',night+speak)): jpg(Image.composite(Image.fromarray((film(bloom(a,K/2)*sh)*255+.5).astype('uint8')),frame,m),n,91)
if 'front' in todo:       # traces of use on the deck only, never over a part: dust and a few hair-thin scratches
    random.seed(11); wear=Image.new('L',panel.size,0); d=ImageDraw.Draw(wear); PX=lambda i:50+1400/13*(i+.5)
    free=lambda x,y: not any(abs(x-PX(i))<56 and 748<y<908 for i in range(13)) and abs(y-734)>12; n=0
    while n<150:
        x,y=random.uniform(52,1448),random.uniform(710,936)
        if not free(x,y): continue
        r=random.choice((.5,.5,.6,.8,1.1)); d.ellipse((x*K-r,y*K-r,x*K+r,y*K+r),fill=random.randint(40,120)); n+=1
    n=0
    while n<8:
        x,y=random.uniform(70,1400),random.uniform(912,934); L=random.uniform(12,46); a=random.uniform(-.2,.2)
        if free(x,y) and free(x+L,y): d.line((x*K,y*K,(x+L)*K,(y+a*L)*K),fill=random.randint(24,46),width=1); n+=1
    wear=wear.filter(ImageFilter.GaussianBlur(.6)); jpg(Image.composite(Image.new('RGB',panel.size,(196,186,172)),panel,wear.point(lambda v:int(v*.75))),'panel',91)
def sprite(im,edge=.22):  # colour and one alpha; the shadow runs out before the picture's edge
    a=np.asarray(im.convert('RGBA')).astype(float); h,w=a.shape[:2]; r=np.hypot(np.arange(w)[None]-w/2+.5,np.arange(h)[:,None]-h/2+.5)/(w/2); fade=np.clip((.99-r)/edge,0,1); al=a[...,3]
    al=np.where(al>=235,al,np.clip((al-5)*1.02,0,255)*fade); return Image.fromarray(np.where(al[...,None]>8,a[...,:3],0).astype('uint8')),Image.fromarray(al.astype('uint8'))
def used(im,i):           # every porcelain plate has a life of its own: a few hairlines, a touched spot, a speck at the rim
    R=random.Random(i*77+5); z=4; n=im.size[0]; c=n/2-13; r=56; L=Image.new('RGBA',(n*z,n*z),(70,52,36,0)); d=ImageDraw.Draw(L); p=lambda f:(lambda a,q:(c+q*np.cos(a),c+q*np.sin(a)))(R.uniform(0,6.283),r*f*R.random()**.5)
    x,y=p(.6); w=R.uniform(16,30); S=Image.new('L',(n,n),0); ImageDraw.Draw(S).ellipse((x-w,y-w*.7,x+w,y+w*.7),fill=R.randint(20,34)); S=S.filter(ImageFilter.GaussianBlur(8))
    for _ in range(R.randint(4,7)): x,y=p(.85); a=R.uniform(0,6.283); l=R.uniform(6,24); d.line((x*z,y*z,(x+l*np.cos(a))*z,(y+l*np.sin(a))*z),fill=(70,52,36,R.randint(26,58)),width=R.choice((2,3)))
    for _ in range(R.randint(2,4)): a=R.uniform(0,6.283); q=r*R.uniform(.88,.97); s=R.uniform(.6,1.3); x,y=c+q*np.cos(a),c+q*np.sin(a); d.ellipse(((x-s)*z,(y-s)*z,(x+s)*z,(y+s)*z),fill=(60,44,30,R.randint(70,130)))
    L=L.resize((n,n),Image.LANCZOS); m=Image.new('L',(n*2,n*2),0); ImageDraw.Draw(m).ellipse(((c-r)*2,(c-r)*2,(c+r)*2,(c+r)*2),fill=255); m=np.asarray(m.resize((n,n),Image.LANCZOS)).astype(float)/255
    a=np.asarray(im.convert('RGBA')).astype(float).copy(); l=np.asarray(L).astype(float); k=(l[...,3]/255*m)[...,None]; a[...,:3]=a[...,:3]*(1-k)+np.array([70,52,36])*k; k=(np.asarray(S).astype(float)/255*m)[...,None]; a[...,:3]=a[...,:3]*(1-k)+np.array([120,92,62])*k; return Image.fromarray(a.clip(0,255).astype('uint8'))
def ring(im):             # the small brass ring round the pearl mirrored single lamps and looked toothed: one even gleam instead, the light stands still while the knob turns
    a=np.asarray(im.convert('RGBA')).astype(float).copy(); n=a.shape[0]; y,x=np.mgrid[0:n,0:n].astype(float); x-=119.6; y-=119.4; r=np.hypot(x,y); t=np.arctan2(-y,x)
    g=.42+.50*np.clip(np.cos(t-2.3),0,1)**2+.22*np.clip(np.cos(t+.75),0,1)**3; prof=np.clip(1-((r-16.1)/1.9)**2,0,1)**.5; col=np.stack([255*g,205*g,128*g],2)*(.45+.55*prof[...,None]); k=np.clip(18.4-r,0,1)*np.clip(r-14.0,0,1)
    a[...,:3]=a[...,:3]*(1-k[...,None])+np.clip(col,0,255)*k[...,None]; k=np.clip(14.6-r,0,1)[...,None]; a[...,:3]=a[...,:3]*(1-k)+a[...,:3]*k*(1.07-.012*(x+y)[...,None]*.6); return Image.fromarray(np.clip(a,0,255).astype('uint8'))
if 'parts' in todo:
    F=[sprite(ring(Image.open(f'{src}/knob{k:02d}.png'))) for k in range(96)]; w=F[0][0].size[0]; s=Image.new('RGB',(12*w,8*w))
    for k,(c,_) in enumerate(F): s.paste(c,(k%12*w,k//12*w))
    jpg(s,'knobs',90); F[0][1].save(f'{out}/knobs_alpha.png')
    s=Image.new('RGBA',(5*285,2*285))
    for i in range(5):
        for on in(0,1): c,a=sprite(used(Image.open(f'{src}/stop{i}{on}.png'),i)); c.putalpha(a); s.paste(c,(i*285,on*285))
    s.save(f'{out}/stops.png')
J=json.load(open(f'{src}/prospect.json')); P=sorted(J['pipes'],key=lambda p:p['x'])
with open(f'{out}/../../src/Prospect.h','w') as f:
    f.write('/* made by tools/design/assets.py: the pipes of the picture from left to right, and the candles, in units of the window (1400 x 576) */\n#pragma once\nstruct PipeAt { int key; float x, r, mouth, top, foot; };\nstatic const PipeAt PIPES[61] = {\n')
    for p in P: f.write('    { %d, %.1ff, %.1ff, %.1ff, %.1ff, %.1ff },\n'%tuple(p[k] for k in('key','x','r','mouth','top','foot')))
    f.write('};\nstatic const float CANDLES[12][2] = { %s };\n'%', '.join('{ %.1ff, %.1ff }'%tuple(c) for c in J['candles']))
