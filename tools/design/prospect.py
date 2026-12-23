"""The window: an organ front in a church at night. 61 tin pipes, one for every key (C2..C7).
   python3 prospect.py OUTDIR PERCENT SAMPLES night|speak|ids [x y w h name]      night: moon and candles; speak: only the light of the speaking pipes"""
import sys, os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
import json
out=sys.argv[1]; pct=int(sys.argv[2]); spp=int(sys.argv[3]); what=sys.argv[4]; W,H=14.0,5.76
s=C.reset(12); S=what=='speak'
def tin(name,col,rough):
    m=mat(name,col,rough,1,.03,30,.06,stretch=(1,1,.25)); nt=m.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new     # hammered tin: soft spangles, each pipe its own shade
    o=nt.nodes.new('ShaderNodeObjectInfo'); q=nt.nodes.new('ShaderNodeMapRange'); q.inputs[3].default_value=.80; q.inputs[4].default_value=1.10; L(o.outputs['Random'],q.inputs['Value']); h=nt.nodes.new('ShaderNodeHueSaturation'); h.inputs['Color'].default_value=(*col,1); L(q.outputs[0],h.inputs['Value'])
    tc=nt.nodes.new('ShaderNodeTexCoord'); n=nt.nodes.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=5; n.inputs['Detail'].default_value=8; L(tc.outputs['Object'],n.inputs['Vector']); mx=nt.nodes.new('ShaderNodeMix'); mx.data_type='RGBA'; mx.blend_type='MULTIPLY'; mx.inputs[0].default_value=.55
    r=nt.nodes.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].position=.30; r.color_ramp.elements[0].color=(.52,.47,.42,1); r.color_ramp.elements[1].position=.58; r.color_ramp.elements[1].color=(1,1,1,1); L(n.outputs['Fac'],r.inputs['Fac']); L(h.outputs[0],mx.inputs[6]); L(r.outputs[0],mx.inputs[7]); L(mx.outputs[2],b.inputs['Base Color']); return m
TIN=tin('tin',(.70,.69,.68),.24); GOLD=mat('gold',(.98,.62,.20),.27,1,.12,22,.10); LEAF=mat('leaf',(.90,.52,.15),.33,1,.25,9,.12)
OAK=wood('oak',(.018,.0075,.003),(.075,.032,.012),.30,.5,2,.9); OAKH=wood('oakh',(.018,.0075,.003),(.075,.032,.012),.30,.5,0,.9); DARK=mat('dark',(.003,.003,.004),.8); STONE=mat('stone',(.050,.052,.060),.85,0,.4,3)
WAX=mat('wax',(.80,.66,.45),.45,0,.05,8,coat=.2,emit=(1,.42,.12),es=0 if S else .22); GLOW=mat('glowm',(0,0,0),1,0,0,emit=(1,.40,.085),es=20); FL=mat('flame',(0,0,0),1,0,0,emit=(1,.43,.11),es=0 if S else 16); BRASS=mat('brass',(.86,.56,.22),.18,1,.02)
# ---- which key stands where: C side left, C sharp side right, the lowest C in the middle
bays=[]   # name, side, centre x, keys (index by size), plan depth, foot z, cornice z, length of the longest
def dia(k): return .350*2**(-(k-36)/35.)
def side(sd):
    ks=[k for k in range(37,97) if (k%2==0)==(sd<0)]; T=lambda a: [a[3],a[1],a[0],a[2],a[4]]          # a tower: the biggest in its middle
    F=ks[13:22]; B=ks[22:30]
    return dict(outer=T(ks[0:5]), cen=ks[5:8], inner=T(ks[8:13]), a=F if sd>0 else F, b=B)
R_=side(1); L_=side(-1); P=[]     # P: key, x, y, z of the mouth's floor, length, radius
G=1.035
def row(keys,xc,flip,round_,zf,ztop,shape):
    if flip: keys=keys[::-1]
    w=[dia(k)*G for k in keys]; t=sum(w); x=xc-t/2; n=len(keys)
    for i,k in enumerate(keys):
        u=(x+w[i]/2-xc)/(t/2) if n>1 else 0; y=-(round_*math.sqrt(max(0,1-(u*.93)**2))) if round_ else 0
        foot,top=shape(u if not flip else -u,i,n); P.append((k,x+w[i]/2,y,zf,foot,top,dia(k)/2)); x+=w[i]
    return t
PIL=.10
wid=lambda ks: sum(dia(k)*G for k in ks)
cen=L_['cen'][::-1]; order=[cen[0],cen[1],cen[2]]
CK=[L_['cen'][2],L_['cen'][1],L_['cen'][0],36,R_['cen'][0],R_['cen'][1],R_['cen'][2]]
Z=dict(cen=(.62,4.72),outer=(.62,4.60),inner=(.72,3.72),a=(.86,3.98),b=(.86,3.42))
tower=lambda hf,ht: (lambda u,i,n: (hf-.20*abs(u)**1.3, ht-.34*u*u-(hf-.20*abs(u)**1.3)))
X={}
wc=row(CK,0,False,.62,*Z['cen'],tower(.88,3.72)); X['cen']=(-wc/2,wc/2)
for sd,Q in ((-1,L_),(1,R_)):
    x=wc/2+PIL
    for nm,rd,sh in (('b',0,None),('inner',.40,None),('a',0,None),('outer',.58,None)):
        w=wid(Q[nm]); xc=sd*(x+w/2); f=sd<0
        if nm=='b': shp=lambda u,i,n: (.44+.20*(.5+.5*u), 1.95-.52*(.5+.5*u)+.10*math.sin(3.14*(.5+.5*u))) ; ks=Q[nm]
        elif nm=='a': shp=lambda u,i,n: (.66-.22*(.5-.5*u), 2.62-.78*(.5-.5*u)-.10*math.sin(3.14*(.5-.5*u))); ks=Q[nm][::-1]
        elif nm=='inner': shp=tower(.66,2.62); ks=Q[nm]
        else: shp=tower(.92,3.60); ks=Q[nm]
        row(ks if sd>0 else ks,xc,f,rd,*Z[nm],shp); X[(nm,sd)]=(xc-w/2,xc+w/2); x+=w+PIL
    X[('end',sd)]=sd*x
print('half width',x)
def pipe(k,x,y,z,foot,top,r):
    """foot, mouth with gilded lips, body; the lips are pressed flat out of the round"""
    bm=bmesh.new(); n=72; lab=r*3.3; low=min(foot*.62,r*2.5); cut=r*.40; hw=lambda h: (.74*r*(1-(h/lab)**1.7) if h>=0 else .74*r*(1-(-h/low)**1.5)) if -low<h<lab else 0
    hs=[-foot,-foot+.02]+[-foot+.02+(foot-.02-low)*i/6 for i in range(1,7)]+[-low+low*i/16 for i in range(1,17)]+[cut]+[cut+(lab-cut)*i/26 for i in range(1,27)]+[lab+(top-lab)*i/5 for i in range(1,6)]
    rows=[]
    for h in hs:
        rr=r if h>=-.001 else r*(.22+.78*min(1,(h+foot)/(foot*.97))**.92); v=[]
        for i in range(n):
            a=2*math.pi*i/n; xx=rr*math.sin(a); yy=-rr*math.cos(a); w=min(hw(h),rr*.86)
            if w>0 and yy<0:
                e=(w-abs(xx))/(r*.12); fl=-math.sqrt(max(0,rr*rr-w*w))-.015*r
                if h>cut: fl+=r*.10*(1-(h-cut)/(lab-cut))      # the upper lip leans in towards the wind
                e=max(0,min(1,e+.5)); e=e*e*(3-2*e); yy=yy*(1-e)+max(yy,fl)*e
            v.append(bm.verts.new((xx,yy,h)))
        rows.append(v)
    for j,(p,q) in enumerate(zip(rows,rows[1:])):
        h=(hs[j]+hs[j+1])/2
        for i in range(n):
            a=2*math.pi*(i+.5)/n; xx=r*math.sin(a); front=math.cos(a)>0
            if front and 0<=h<=cut and abs(xx)<.70*r: continue           # the mouth is open
            f=bm.faces.new((p[i],p[(i+1)%n],q[(i+1)%n],q[i])); f.smooth=True; f.material_index=1 if front and abs(xx)<hw(h)*.97 else 0
    me=bpy.data.meshes.new('p'); bm.to_mesh(me); bm.free(); me.materials.append(TIN); me.materials.append(GOLD); o=link(me,'pipe%02d'%k,None,(x,y,z+foot),(0,0,random.uniform(-.03,.03)))
    o.pass_index=k-35
    sol=o.modifiers.new('s','SOLIDIFY'); sol.thickness=.010; sol.offset=-1
    zz=z+foot; box(x,y-r*.62,zz+.004,r*1.36,r*.5,.012,DARK,0)                         # the languid
    box(x,y+r*.1,zz+cut*1.4,r*1.5,.01,cut*4,GLOW if S else DARK,0)
    for sx in(-1,1): box(x+sx*r*.76,y-r*.80,zz+cut*.6,.014,r*.30,cut*2.1,TIN,.003)     # its ears
    if top>.6: link(lathe([(r*1.015,0),(r*1.03,.012),(r*1.03,.03),(r*1.015,.042)],TIN,64),'ring',TIN,(x,y,zz+top-.045))
    if S:
        l=bpy.data.lights.new('m','AREA'); l.shape='RECTANGLE'; l.size=r*1.3; l.size_y=cut; l.energy=2.4*(r/.2)**1.3; l.color=(1,.43,.11); q=bpy.data.objects.new('m',l); C.sc.collection.objects.link(q); q.location=(x,y-r*1.45,zz+cut*.5); q.rotation_euler=(math.radians(-90),0,0); q.visible_camera=False; q.visible_glossy=False     # shines back onto its own lips
        l=bpy.data.lights.new('u','SPOT'); l.energy=60*(r/.2)**1.2; l.spot_size=math.radians(50); l.spot_blend=1; l.shadow_soft_size=r*.5; l.color=(1,.42,.10); q=bpy.data.objects.new('u',l); C.sc.collection.objects.link(q); q.location=(x,y-r*2.6,zz-.05); q.rotation_euler=(Vector((x,y,zz+r*7))-Vector(q.location)).to_track_quat('-Z','Y').to_euler(); q.visible_camera=False
for p in P: pipe(*p)
# ---- carving: scrolls of gilded limewood
def stroke(pts,rad,m=LEAF,flat=.55):
    cu=bpy.data.curves.new('v','CURVE'); cu.dimensions='3D'; cu.bevel_depth=1; cu.bevel_resolution=3; cu.use_fill_caps=True; sp=cu.splines.new('POLY'); sp.points.add(len(pts)-1)
    for q,(x,z),r in zip(sp.points,pts,rad): q.co=(x,z,0,1); q.radius=r
    cu.materials.append(m); o=bpy.data.objects.new('v',cu); C.sc.collection.objects.link(o); return o
def leaf(px,pz,d,hand,L,wd,curl=1.7,lobes=4):
    """an acanthus leaf: a rib, a scalloped edge, the tip rolls over"""
    n=22; bm=bmesh.new(); R=[]
    for i in range(n+1):
        v=i/n; dd=d-hand*curl*v**1.6; w=wd*(math.sin(math.pi*min(1,(v*.97+.02)))**.62*(1-.45*v))*(.74+.26*abs(math.sin(math.pi*lobes*v+.25)))
        nx,nz=-math.sin(dd),math.cos(dd); h=wd*(.62+.55*math.sin(math.pi*v))
        R.append([bm.verts.new((px+nx*w*q,pz+nz*w*q,h*z)) for q,z in((-1,.05),(-.78,.42),(-.40,.30),(-.12,.62),(0,1.0),(.12,.62),(.40,.30),(.78,.42),(1,.05))])
        px+=L/n*math.cos(dd); pz+=L/n*math.sin(dd)
    for A,B in zip(R,R[1:]):
        for j in range(8): bm.faces.new((A[j],A[j+1],B[j+1],B[j]))
    me=bpy.data.meshes.new('leaf'); bm.to_mesh(me); bm.free(); bmesh_n(me); o=link(me,'leaf',LEAF,smooth=True); return o
def scroll(x,y,z,size,turn=0,hand=1,turns=1.35,leaves=6,par=None):
    """one acanthus volute: a stem that rolls up, leaves that curl off its outside"""
    e=bpy.data.objects.new('e',None); C.sc.collection.objects.link(e); e.location=(x,y,z); e.rotation_euler=(math.pi/2+random.uniform(-.05,.05),0,random.uniform(-.06,.06))
    pts=[]; rad=[]; N=52; f=[]
    for i in range(N+1):
        t=i/N; a=turn+hand*2*math.pi*turns*t; r=size*(1-.90*t**.85); pts.append((r*math.cos(a),r*math.sin(a))); rad.append(size*(.115*(1-t)**.8+.055)); f.append((a,r))
    o=stroke(pts,rad); o.parent=e; b=lathe([(size*.02,0),(size*.19,.0),(size*.19,size*.07),(size*.12,size*.17),(.001,size*.21)],LEAF,20); q=link(b,'eye',None,(pts[-1][0],pts[-1][1],0),par=e)
    for j in range(leaves):
        i=int(N*(.0+.60*j/leaves)); (px,pz),(a,r)=pts[i],f[i]; o=leaf(px,pz,a+hand*(1.05 if j%2 else .72),hand,size*(.86-.07*j)*random.uniform(.9,1.1),size*(.20-.012*j),1.8 if j%2 else 1.4); o.parent=e; o.location.z=size*.03*(j%2)
    for j in range(2): i=int(N*(.18+.26*j)); (px,pz),(a,r)=pts[i],f[i]; o=leaf(px,pz,a+math.pi-hand*.7,-hand,size*.40,size*.10,1.2,3); o.parent=e; o.location.z=size*.05      # and one or two to the inside
    return e
def veil(xa,xb,zt,topf,y):
    """hangs under the cornice, down to just above the pipes' ends: scrolls, and leaves between them"""
    n=max(2,round((xb-xa)/.27)); n+=n%2; w=(xb-xa)/n; xc=(xa+xb)/2
    for i in range(n):
        x=xa+w*(i+.5); d=max(.16,zt-topf(x)+.03); hnd=1 if x<xc else -1; sz=min(w*.60,d*.50); zz=zt+.01; row_=0
        while zz-sz*1.6>topf(x)-.05 or row_==0:
            hh=hnd*(-1)**row_; scroll(x+(w*.10*hh if row_ else 0),y-.012*(row_%2),zz-sz*.92,sz*(1 if row_==0 else .92),math.pi*.5+hh*.5,hh,1.25,6); zz-=sz*1.55; row_+=1
            if row_>4: break
    for i in range(n+1):
        x=xa+w*i; o=leaf(0,0,-math.pi/2+(.25 if x<xc else -.25),1 if x<xc else -1,min(.30,w*.95),.045,1.2,4); o.location=(x,y-.05,zt+.02); o.rotation_euler=(math.pi/2,0,0)
def moulding(xa,xb,z,y,prof,m,round_=0):
    """a cornice: a profile run along a straight or bowed line"""
    n=48 if round_ else 1; xc=(xa+xb)/2; hw=(xb-xa)/2; bm=bmesh.new(); R=[]
    for i in range(n+1):
        u=-1+2*i/n; bow=round_*math.sqrt(max(0,1-(u*.94)**2)); 
        # outward direction of the bow
        if round_: tx=hw; ty=-round_*(-(u*.94**2)/math.sqrt(max(.03,1-(u*.94)**2))); l=math.hypot(tx,ty); nx,ny=ty/l*1.0,-tx/l
        else: nx,ny=0,-1
        R.append([bm.verts.new((xc+u*hw+nx*o*(1 if round_ else 0),y-bow+ny*o,z+h)) for o,h in prof])
    for a,b in zip(R,R[1:]):
        for i in range(len(prof)-1): bm.faces.new((a[i],b[i],b[i+1],a[i+1]))
    for e in (R[0],R[-1]): bm.faces.new(e)
    me=bpy.data.meshes.new('mo'); bm.to_mesh(me); bm.free(); bmesh_n(me); return link(me,'mo',m,smooth=False)
def bmesh_n(me):
    bm=bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); bm.to_mesh(me); bm.free()
def ogee(d,h): return [(-.3,0),(d*.25,0),(d*.25,h*.12),(d*.42,h*.16),(d*.40,h*.24),(d*.52,h*.40),(d*.78,h*.55),(d*.82,h*.66),(d*1.0,h*.70),(d*1.0,h*.86),(d*.94,h*.88),(d*.94,h),(-.3,h)]
def bead(xa,xb,z,y,round_,r=.018):
    xc=(xa+xb)/2; hw=(xb-xa)/2; n=int((hw*2+round_)/(r*2.4)); me=lathe([(.001,-r),(r*.7,-r*.7),(r,0),(r*.7,r*.7),(.001,r)],LEAF,10)
    for i in range(n+1):
        a=-1+2*i/n; u=math.sin(a*math.pi/2) if round_ else a; link(me,'b',None,(xc+u*hw*1.02,y-round_*1.02*math.sqrt(max(0,1-(u*.94)**2)),z))
pt={}
for k,x,y,z,foot,top,r in P: pt[k]=(x,z+foot+top)
def topf(keys): 
    q=sorted(pt[k] for k in keys)
    def f(x):
        if x<=q[0][0]: return q[0][1]
        for a,b in zip(q,q[1:]):
            if x<=b[0]: return a[1]+(b[1]-a[1])*(x-a[0])/(b[0]-a[0])
        return q[-1][1]
    return f
def bay(nm,sd,keys,rd):
    xa,xb=X[nm] if nm=='cen' else X[(nm,sd)]; z0,z1=Z[nm]; tw=rd>0; xc=(xa+xb)/2
    moulding(xa-.03,xb+.03,z1,.02,ogee(.20 if tw else .13,.30 if tw else .20),OAKH,rd); bead(xa,xb,z1+(.045 if tw else .03),-.075 if tw else -.05,rd); moulding(xa-.02,xb+.02,z1+(.30 if tw else .20)*.70,-.005,[(.0,0),(.215 if tw else .142,.0),(.215 if tw else .142,.028),(.0,.028)],GOLD,rd)
    veil(xa+.02,xb-.02,z1+.02,topf(keys),-rd*.99-.10 if tw else -.17)
    moulding(xa-.03,xb+.03,z0-.16,.02,[(-.3,.16),(.20,.16),(.22,.13),(.20,.09),(.12,.07),(.10,.0),(-.3,0)],OAKH,rd); bead(xa,xb,z0-.055,-.115,rd,.014)
    box(xc,.45,(z0+z1)/2,xb-xa+.1,.06,z1-z0+.3,DARK,0)
    if tw:      # the corbel that carries the tower, with an open leaf
        for i in range(7):
            f=1-i*.13; moulding(xc-(xb-xa)/2*f,xc+(xb-xa)/2*f,z0-.16-.075*(i+1),.02,[(-.3,0),(.02,0),(.045,.035),(.02,.075),(-.3,.075)],OAKH,rd*f)
        for h in(-1,1): scroll(xc+h*.27,-rd*.95-.16,z0-.33,.145,math.pi/2+h*.3,h,1.35,7); scroll(xc+h*.56,-rd*.80-.13,z0-.27,.10,math.pi/2+h*.3,h,1.3,6)
        for j,(l,wd) in enumerate(((.42,.085),(.30,.06),(.30,.06))): o=leaf(0,0,-math.pi/2+(0,.55,-.55)[j],1 if j<2 else -1,l,wd,(0.0,.5,.5)[j],4); o.location=(xc,-rd*.98-.20-.02*(j==0),z0-.17); o.rotation_euler=(math.pi/2,0,0)
bay('cen',0,CK,.62)
for sd,Q in ((-1,L_),(1,R_)):
    for nm,rd in (('b',0),('inner',.40),('a',0),('outer',.58)): bay(nm,sd,Q[nm],rd)
    # gables of scrolls that lead from the low bays up to the towers
    for nm,big in (('b',.30),('a',.36)):
        xa,xb=X[(nm,sd)]; z=Z[nm][1]+.20; up=(-sd if nm=='b' else sd); xe=xb if up>0 else xa
        scroll(xe-up*big*.95,-.02,z+big*.92,big,math.pi/2+up*2.2,-up,1.5,8); scroll(xe-up*(big*2.35),-.03,z+big*.50,big*.52,math.pi/2+up*2.0,-up,1.4,7)
        if nm=='a': scroll(xe-up*(big*3.4),-.03,z+big*.30,big*.32,math.pi/2+up*2.,-up,1.3,6)
# pillars with a gilded capital
xs=[]
for sd in(-1,1):
    e=wc/2
    for nm,h in (('b',4.75),('inner',3.75),('a',3.75),('outer',4.62)):
        xs.append((sd*(e+PIL/2),{'b':4.70,'inner':3.72,'a':3.98,'outer':4.60}[nm])); a,b=X[(nm,sd)]; e+=abs(b-a)+PIL
    xs.append((sd*(e+PIL/2),4.60))
for x,h in xs:
    box(x,-.10,(h+.45)/2,PIL*.98,.26,h-.40,OAK,.018); box(x,-.245,(h+.45)/2,PIL*.36,.03,h-.75,LEAF,.012); box(x,-.12,h-.10,PIL*1.5,.34,.06,OAKH,.012); box(x,-.13,h-.17,PIL*1.3,.32,.03,GOLD,.008)
# the lower case
box(0,.02,.12,W+2,.30,1.0,OAKH,.02); box(0,-.16,.40,W+2,.06,.035,GOLD,.01)
for i in range(-4,5):
    if i%2: box(i*1.62,-.15,.06,1.0,.05,.42,OAK,.03); box(i*1.62,-.17,.06,.88,.05,.31,OAKH,.05)
# crowns: urns on the towers, the bell star in the middle
def urn(x,y,z,k):
    link(lathe([(.10*k,0),(.10*k,.03*k),(.045*k,.05*k),(.035*k,.10*k),(.09*k,.15*k),(.135*k,.22*k),(.145*k,.29*k),(.10*k,.34*k),(.075*k,.36*k),(.10*k,.38*k),(.06*k,.44*k),(.02*k,.50*k),(.001,.52*k)],LEAF,40),'u',None,(x,y,z))
for sd in(-1,1):
    a,b=X[('outer',sd)]; urn((a+b)/2,-.42,4.89,1.15); a,b=X[('inner',sd)]; urn((a+b)/2,-.28,4.02,.95)
    for h in(-1,1): a,b=X[('outer',sd)]; scroll((a+b)/2+h*.42,-.30,5.03,.17,math.pi/2,h,1.3,6); a,b=X[('inner',sd)]; scroll((a+b)/2+h*.30,-.22,4.13,.13,math.pi/2,h,1.3,5)
STAR=(0,-.60,5.34)
if what!='ids':
    bm=bmesh.new(); n=12; c=bm.verts.new((0,-.06,0)); cb=bm.verts.new((0,.03,0)); R=[bm.verts.new(((.33 if i%4==0 else .24 if i%2==0 else .085)*math.sin(math.pi*2*i/24),0,(.33 if i%4==0 else .24 if i%2==0 else .085)*math.cos(math.pi*2*i/24))) for i in range(24)]
    for i in range(24): bm.faces.new((c,R[i],R[(i+1)%24])); bm.faces.new((cb,R[(i+1)%24],R[i]))
    me=bpy.data.meshes.new('st'); bm.to_mesh(me); bm.free(); link(me,'star',GOLD,STAR); link(lathe([(.075,0),(.07,.03),(.04,.055),(.001,.06)],GOLD,32),'star',None,(STAR[0],STAR[1]-.035,STAR[2]),(math.pi/2,0,0))
for h in(-1,1): scroll(h*.52,-.48,5.17,.24,math.pi/2,h,1.4,8); scroll(h*1.0,-.36,5.06,.14,math.pi/2,h,1.3,6)
# ---- behind: the church. tall windows with old glass, the moon behind them
def glass():
    m=bpy.data.materials.new('glass'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); L=nt.links.new; o=nt.nodes.new('ShaderNodeOutputMaterial'); e=nt.nodes.new('ShaderNodeEmission'); L(e.outputs[0],o.inputs[0]); tc=nt.nodes.new('ShaderNodeTexCoord')
    v=nt.nodes.new('ShaderNodeTexVoronoi'); v.inputs['Scale'].default_value=8.5; mp=nt.nodes.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value=(1.25,1,.8); L(tc.outputs['Object'],mp.inputs[0]); L(mp.outputs[0],v.inputs['Vector']); d=nt.nodes.new('ShaderNodeTexVoronoi'); d.feature='DISTANCE_TO_EDGE'; d.inputs['Scale'].default_value=8.5; L(mp.outputs[0],d.inputs['Vector'])
    sp=nt.nodes.new('ShaderNodeSeparateColor'); L(v.outputs['Color'],sp.inputs[0]); r=nt.nodes.new('ShaderNodeValToRGB'); r.color_ramp.interpolation='CONSTANT'; E=r.color_ramp.elements; E[0].color=(.015,.08,.36,1); E[1].position=.30; E[1].color=(.03,.19,.52,1)
    for p,c in ((.52,(.06,.24,.56,1)),(.66,(.03,.03,.30,1)),(.84,(.15,.04,.28,1)),(.91,(.30,.015,.04,1)),(.95,(.50,.22,.05,1)),(.975,(.03,.26,.30,1))): q=E.new(p); q.color=c
    L(sp.outputs[0],r.inputs[0]); k=nt.nodes.new('ShaderNodeMapRange'); k.inputs[1].default_value=.018; k.inputs[2].default_value=.045; L(d.outputs['Distance'],k.inputs[0]); n=nt.nodes.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=1.1; L(tc.outputs['Object'],n.inputs[0]); n2=nt.nodes.new('ShaderNodeMapRange'); n2.inputs[1].default_value=.32; n2.inputs[2].default_value=.68; n2.inputs[3].default_value=.25; n2.inputs[4].default_value=1.7; L(n.outputs[0],n2.inputs[0]); mu=nt.nodes.new('ShaderNodeMath'); mu.operation='MULTIPLY'; L(k.outputs[0],mu.inputs[0]); L(n2.outputs[0],mu.inputs[1]); m2=nt.nodes.new('ShaderNodeMath'); m2.operation='MULTIPLY'; m2.inputs[1].default_value=0 if S else .34; L(mu.outputs[0],m2.inputs[0]); L(m2.outputs[0],e.inputs[1]); L(r.outputs[0],e.inputs[0]); return m
GL=glass()
def lancet(x,w,zb,zs,y=3.2):
    """a pointed window, two lights and a rose, in a stone wall"""
    pts=[(-w/2,zb),(w/2,zb)]; R=w*1.0
    for i in range(13): a=math.radians(60*i/12); pts.append((w/2-R+R*math.cos(a),zs+R*math.sin(a)))
    for i in range(11,-1,-1): a=math.radians(60*i/12); pts.append((-w/2+R-R*math.cos(a),zs+R*math.sin(a)))
    bm=bmesh.new(); bm.faces.new([bm.verts.new((px,0,pz)) for px,pz in pts]); me=bpy.data.meshes.new('g'); bm.to_mesh(me); bm.free(); link(me,'g',GL,(x,y,0))
    f=lambda ps,r: (lambda o: (setattr(o,'location',(x,y-.05,0)),setattr(o,'rotation_euler',(math.pi/2,0,0))))(stroke(ps+[ps[0]],[r]*(len(ps)+1),STONE))
    f(pts,.075); box(x,y-.05,(zb+zs)/2,.07,.12,zs-zb,STONE,.01)
    for i in range(1,8): box(x,y-.03,zb+(zs-zb)*i/8,w,.03,.018,DARK,0)
    c=[(w*.235*math.cos(i*math.pi/16),zs+w*.33+w*.235*math.sin(i*math.pi/16)) for i in range(32)]; f(c,.035)
    for sx in(-1,1):
        q=[(sx*w*.25+w*.25*math.cos(math.pi*i/12),zs-.18+w*.36*math.sin(math.pi*i/12)) for i in range(13)]; o=stroke(q,[.03]*13,STONE); o.location=(x,y-.05,0); o.rotation_euler=(math.pi/2,0,0)
box(0,3.6,3,40,.2,14,STONE,0)
for x in(-4.33,-1.86,1.86,4.33): lancet(x,1.36,1.0,4.75)
for x in(-6.9,-3.1,3.1,6.9,0): link(lathe([(.30,-1),(.30,7.5)],STONE,32),'col',None,(x,2.9,0)); [link(lathe([(.10,-1),(.10,7.5)],STONE,20),'col',None,(x+q,2.62,0)) for q in(-.22,.22)]
# ---- candles on the case's ledge
CAN=[]
def candle(x,z,h,k=1.0,y=-.95):
    link(lathe([(.15*k,0),(.155*k,.012),(.11*k,.022),(.035*k,.035),(.030*k,.09),(.055*k,.11),(.060*k,.125),(.02,.127)],BRASS,40),'cs',None,(x,y,z)); link(lathe([(.040*k,0),(.041*k,h*.5),(.039*k,h-.02),(.034*k,h),(.028*k,h-.012),(.01,h-.016)],WAX,28),'w',None,(x,y,z+.12)); t=z+.12+h; box(x,y,t+.005,.006,.006,.035,DARK,0); CAN.append((x,t+.05))
    link(lathe([(.001,0),(.011*k,.012),(.0175*k,.035),(.016*k,.060),(.008*k,.095),(.001,.125)],FL,20),'fl',None,(x,y,t+.012))
    if not S and what!='ids':
        l=bpy.data.lights.new('c','POINT'); l.energy=4.2*k; l.color=(1,.50,.17); l.shadow_soft_size=.05; q=bpy.data.objects.new('c',l); C.sc.collection.objects.link(q); q.location=(x,y-.02,t+.09)
random.seed(4)
for x,h,k in ((-6.55,.26,1),(-6.2,.17,.9),(-4.38,.22,1),(-4.02,.30,1),(-1.92,.25,1),(-1.6,.15,.9),(1.62,.28,1),(1.95,.18,.9),(4.05,.19,1),(4.40,.29,1),(6.2,.24,1),(6.54,.15,.9)): candle(x,.10,h,k)
box(0,-.9,.03,W+3,1.0,.14,OAKH,.03)
# ---- light
def lights():
    if S or what=='ids': world((0,0,0),0); return
    world((.05,.08,.20),.16)
    area((-5,2.2,8.5),(-1,-.6,2),5,2,300,(.35,.55,1)); area((6,2.4,8),(2,-.6,2),4,2,190,(.40,.50,1))                                       # the moon over the case
    area((-9.5,-11,1.2),(0,-.2,2.3),1.6,6,105,(1,.62,.32)); area((8,-9,2.0),(1.5,-.2,2.2),1.2,6,85,(1,.58,.30)); area((0,-13,-1.5),(0,0,2.4),10,1.2,140,(1,.66,.38))   # candles in the nave
    area((-3,-10,8.5),(0,0,2.6),6,1.4,120,(.55,.68,1))
lights()
c=bpy.data.cameras.new('c'); c.sensor_fit='HORIZONTAL'; c.sensor_width=36; D=24.; c.lens=36*D/W; o=bpy.data.objects.new('c',c); C.sc.collection.objects.link(o); C.sc.camera=o; ez=1.5; o.location=(0,-D-.3,ez); o.rotation_euler=(math.pi/2,0,0); c.shift_y=(H/2-ez)/W
r=C.sc.render; r.resolution_x=2800; r.resolution_y=1152; r.resolution_percentage=pct; C.sc.cycles.max_bounces=5; C.sc.cycles.use_light_tree=True; C.sc.cycles.sample_clamp_indirect=4
C.sc.view_settings.view_transform='Raw' if what!='x' else 'AgX'; C.sc.view_settings.look='None'; r.image_settings.file_format='OPEN_EXR'; r.image_settings.color_depth='16'
from bpy_extras.object_utils import world_to_camera_view as wv
bpy.context.view_layer.update(); V=lambda x,y,z:(lambda q:(round(q.x*1400,1),round((1-q.y)*576,1)))(wv(C.sc,o,Vector((x,y,z))))
json.dump(dict(pipes=[dict(key=k,x=V(x,y-r_,z+f)[0],r=round((V(x+r_,y,z+f)[0]-V(x-r_,y,z+f)[0])/2,1),mouth=V(x,y-r_,z+f)[1],top=V(x,y-r_,z+f+t)[1],foot=V(x,y-r_,z)[1]) for k,x,y,z,f,t,r_ in sorted(P)],candles=[V(x,-.95,z) for x,z in CAN],star=V(*STAR)),open(out+'/prospect.json','w'))
if what=='ids':
    C.sc.view_settings.view_transform='Raw'; r.image_settings.file_format='PNG'; r.image_settings.color_mode='RGB'; r.filter_size=.01; C.sc.cycles.use_denoising=False; C.sc.cycles.max_bounces=0
    for ob in C.sc.objects:
        i=ob.pass_index if ob.name.startswith('pipe') else 0; v=i*4/255.
        if hasattr(ob.data,'materials'):
            m=bpy.data.materials.get('id%d'%i)
            if not m: m=bpy.data.materials.new('id%d'%i); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); e=nt.nodes.new('ShaderNodeEmission'); e.inputs[0].default_value=(v,v,v,1); u=nt.nodes.new('ShaderNodeOutputMaterial'); nt.links.new(e.outputs[0],u.inputs[0])
            for j in range(len(ob.data.materials)): ob.data.materials[j]=m
if len(sys.argv)>5: x,y,w,h=map(float,sys.argv[5:9]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/1400; r.border_max_x=(x+w)/1400; r.border_min_y=1-(y+h)/576; r.border_max_y=1-y/576
go(f'{out}/{sys.argv[9] if len(sys.argv)>9 else what}'+('.png' if what=='ids' else '.exr'),spp)
