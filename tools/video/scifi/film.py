# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
# The film of scifi/take.py: a slow flight past worlds, gas, a galaxy and a black hole. The first run makes the textures
# (space.c); draw.c draws them. No flashes: the lightning in the storm world is soft and small.
# python3 film.py (all), film.py test 18 41 (bars)
import sys, json, math, subprocess, os, numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','empty')); from kit import WORK
cv2.setNumThreads(1)
J=json.load(open(WORK+'/scifi_meta.json')); P0,BAR=J['P'],J['bar']; W,H,FPS=1920,1080,30
CUT=1.0                                                   # (the first second: the emulator's start)
TP=lambda bar:P0+bar*BAR
PX=np.memmap(WORK+'/scifi.px',np.uint16,'r').reshape(-1,320,480); LED=np.memmap(WORK+'/scifi.led',np.uint8,'r').reshape(-1,376)
AU=np.fromfile(WORK+'/scifi.f32',np.float32).reshape(-1,2).mean(1)
STOPT=TP(48.6); END=STOPT+11.5; NF=int((END-CUT)*FPS)
def F(n,s): return ImageFont.truetype('/usr/share/fonts/opentype/inter/'+n+'.otf',s)
FB,FM,FS=lambda s:F('InterDisplay-Bold',s),lambda s:F('Inter-Medium',s),lambda s:F('Inter-SemiBold',s)
INK=(8,13,18); TEAL=(120,205,225); ORG=(255,150,70); FOAM=(232,244,242); DIM=(138,163,174)
def ease(x): x=min(max(x,0.),1.); return x*x*(3-2*x)
def bgr(c): return (c[2],c[1],c[0])
_tc={}
def label(txt,font,size,col):                              # a cached RGBA text picture (BGR + alpha)
    k=(txt,font,size,col)
    if k not in _tc:
        f={'B':FB,'M':FM,'S':FS}[font](size); b=f.getbbox(txt or ' '); im=Image.new('L',(b[2]+8,int(size*1.45)),0); ImageDraw.Draw(im).text((2,0),txt,font=f,fill=255); _tc[k]=np.array(im).astype(np.float32)/255
    return _tc[k]
def put(img,txt,x,y,font,size,col,a=1.0,anchor='l'):
    if a<=0.004 or not txt: return 0
    m=label(txt,font,size,col); h,w=m.shape; x=int(x-(w if anchor=='r' else w/2 if anchor=='c' else 0)); y=int(y)
    x0,y0=max(x,0),max(y,0); x1,y1=min(x+w,img.shape[1]),min(y+h,img.shape[0])
    if x1<=x0 or y1<=y0: return w
    mm=(m[y0-y:y1-y,x0-x:x1-x]*a)[...,None]; r=img[y0:y1,x0:x1]; r[:]=(r*(1-mm)+np.array(bgr(col),np.float32)*mm).astype(np.uint8); return w
# ---- the sound, per frame
def env():
    n=len(AU)//1600; X=AU[:n*1600].reshape(n,1600); rms=np.sqrt((X**2).mean(1))
    lo=cv2.GaussianBlur(AU.reshape(1,-1),(0,0),60)[0][:n*1600].reshape(n,1600); k=np.abs(lo).max(1); e=np.zeros(n); v=0
    for i in range(n): v=max(k[i],v*0.80); e[i]=v
    return rms/ (np.percentile(rms,99)+1e-6), np.clip(e/(np.percentile(k,97)+1e-6),0,1)
RMS,KICK=env()
# ---- the events: presses, knob turns
EV=J['ev']; PR=[(s['t'],s['ev'][1]) for s in EV if s.get('ev') and s['ev'][0]==3 and s['ev'][2]==1]; PD=[(s['t'],s['ev'][1],s['ev'][2]) for s in EV if s.get('ev') and s['ev'][0]==1]
EN={i:[(s['t'],s['ev'][3]) for s in EV if s.get('ev') and s['ev'][0]==4 and s['ev'][1]==i] for i in (0,1,2,3,4,5,6)}
def press(i,t): return max([1-(t-a)/0.35 for a,j in PR if j==i and 0<=t-a<0.35]+[0])
def turn(i,t):
    a=0;h=0
    for t0,v in EN[i]:
        if t0>t: break
        a+=v*(5 if i!=6 else 14)*min((t-t0)/0.06,1); h=max(h,1-(t-t0)/0.5)
    return a,max(h,0)
# ---- the panel (flat, 1640 x 880)
PW,PH=1640,880; SX,SY,SW,SH=36,34,1032,688
def rr(img,x,y,w,h,r,c,t=-1):
    c=bgr(c)
    if t>0: 
        cv2.rectangle(img,(x+r,y),(x+w-r,y+h),c,-1,cv2.LINE_AA) if 0 else None
    cv2.rectangle(img,(x+r,y),(x+w-r,y+h),c,-1); cv2.rectangle(img,(x,y+r),(x+w,y+h-r),c,-1)
    for a,b in ((x+r,y+r),(x+w-r,y+r),(x+r,y+h-r),(x+w-r,y+h-r)): cv2.circle(img,(a,b),r,c,-1,cv2.LINE_AA)
BT={}
for i in range(6): BT[i]=(SX+i*172+2,740,168,46); BT[10+i]=(SX+i*172+2,802,168,46)
RX=1104
BT.update({16:(RX+170,196,104,46),17:(RX+282,196,104,46),6:(RX+394,196,104,46),21:(RX+170,254,104,46),22:(RX+282,254,104,46),23:(RX+394,254,104,46)})
NAME={16:'RETURN',17:'HOME',6:'SHIFT',21:'REC',22:'STOP',23:'PLAY',10:'SOUND',11:'ENV',12:'LFO',13:'ARP',14:'FX',15:'SEQ'}
KN={0:(RX+62,92,42),1:(RX+186,92,42),2:(RX+310,92,42),3:(RX+434,92,42),6:(RX+76,244,60)}
PAD=[(RX+(i%4)*126,338+(i//4)*128,118,118) for i in range(16)]
def base():
    g=np.linspace(0,1,PH)[:,None,None]; im=(np.array([38,30,24])*(1-g)+np.array([22,17,13])*g)*np.ones((PH,PW,1)); im=im.astype(np.uint8)
    rr(im,SX-10,SY-10,SW+20,SH+20,12,(4,7,9))
    for b,(x,y,w,h) in BT.items(): rr(im,x,y,w,h,8,(33,48,58))
    for x,y,w,h in PAD: rr(im,x,y,w,h,12,(30,42,50))
    for k,(x,y,r) in KN.items():
        cv2.circle(im,(x,y+4),r+5,(8,7,6),-1,cv2.LINE_AA); cv2.circle(im,(x,y),r,(62,50,42),-1,cv2.LINE_AA); cv2.circle(im,(x,y),r-6,(46,37,31),-1,cv2.LINE_AA)
        put(im,'DATA' if k==6 else str(k+1),x,y+r+(6 if k!=6 else 4) if k!=6 else y+r+2,'S',15,DIM,1,'c')
    return im
BASE=base(); m=np.zeros((PH,PW,3),np.uint8); rr(m,0,0,PW-1,PH-1,30,(255,255,255)); PMASK=m[...,0].copy()
def col(v): return (v&255,(v>>8)&255,(v>>16)&255)      # 0xRRGGBB -> BGR
def panel(i,t):
    fr=BASE.copy(); p=PX[i]; s=np.empty((320,480,3),np.uint8); s[...,2]=(p>>11)<<3; s[...,1]=((p>>5)&63)<<2; s[...,0]=(p&31)<<3; s|=s>>5
    fr[SY:SY+SH,SX:SX+SW]=cv2.resize(s,(SW,SH),interpolation=cv2.INTER_CUBIC)
    L=LED[i]; U=L[:328].copy().view(np.uint32); V=L[:328].copy().view(np.float32); lab=[bytes(L[328+k*8:336+k*8]).split(b'\0')[0].decode('latin1') for k in range(6)]
    for k,(x,y,w,h) in enumerate(PAD):
        hit=max([1-(t-a)/0.4 for a,j,d in PD if j==k and d and 0<=t-a<0.4]+[0]); held=any(a<=t<b for a,b,j in HOLD if j==k); v=float(min(max(V[16+k],0),1))
        if v>0.01: c=np.array(col(int(U[k])),np.float32)*(0.25+0.75*v)+np.array([50,42,30])*(1-v)*.6; rr(fr,x,y,w,h,12,tuple(float(q) for q in c[::-1]))
        if hit or held: 
            q=1.0 if held else hit; rr(fr,x+8,y+8,w-16,h-16,8,tuple(int(a*q+b*(1-q)) for a,b in zip(FOAM,(60,70,80))))
        put(fr,str(k+1),x+12,y+8,'S',16,(200,214,218) if v>0.3 else (96,114,124))
    for b,(x,y,w,h) in BT.items():
        v=float(min(max(V[57+b],0),1)); pr=press(b,t)
        if v>0.02: rr(fr,x+12,y+h-9,w-24,4,2,col(int(U[32+b]))[::-1])
        if pr: rr(fr,x,y,w,h,8,tuple(int(a*pr+c*(1-pr)) for a,c in zip(ORG,(33,48,58))))
        n=lab[b] if b<6 else NAME[b]; put(fr,n,x+w/2,y+9,'S',18,FOAM if pr or b<6 else (178,196,204),1,'c')
    for k,(x,y,r) in KN.items():
        a,h=turn(k,t); pr=press(24,t) if k==6 else 0; h=max(h,pr)
        if h: cv2.circle(fr,(x,y),r+9,tuple(float(q*h+c*(1-h)) for q,c in zip(bgr(ORG),(30,24,19))),5,cv2.LINE_AA)
        if pr: cv2.circle(fr,(x,y),r-6,bgr(ORG),-1,cv2.LINE_AA)
        th=math.radians(a-90); c0,s0=math.cos(th),math.sin(th); cv2.line(fr,(int(x+c0*r*.45),int(y+s0*r*.45)),(int(x+c0*r*.82),int(y+s0*r*.82)),bgr(FOAM),5,cv2.LINE_AA)
    return fr
HOLD=[]
for a,j,d in PD:
    if d: HOLD.append([a,1e9,j])
    else:
        for q in HOLD:
            if q[2]==j and q[1]==1e9: q[1]=a
# ---- space
import ctypes
SP=WORK+'/space/'; ME=os.path.dirname(os.path.abspath(__file__))
if not os.path.exists(SP+'draw.so'):                      # the textures of space, once (about 0.5 GB)
    os.makedirs(SP,exist_ok=True); cc=['gcc','-O3','-march=native','-ffast-math']
    subprocess.run(cc+['-fopenmp',ME+'/space.c','-o',SP+'space','-lm'],check=True); subprocess.run([SP+'space',SP],check=True); subprocess.run(cc+['-shared','-fPIC',ME+'/draw.c','-o',SP+'draw.so','-lm'],check=True)
C=ctypes.CDLL(SP+'draw.so'); fl=ctypes.c_float; fp=lambda a:a.ctypes.data_as(ctypes.c_void_p)
ld=lambda n,h,w,c=3:np.memmap(SP+n+'.f32',np.float32,'r',shape=(h,w,c))
C.rings_init(); GIANT,OCEAN=ld('giant',2048,4096),ld('ocean',2048,4096); HOLE=ld('hole',1080,1920,7)
def neb(k,a,b,c,flip=0):                                  # two sheets of gas, colours in linear RGB
    d=np.array(ld('neb%d'%k,1440,2560)); d=d[:,::-1] if flip else d; f=lambda z:np.array(z[::-1],np.float32); dust=np.clip(1-1.1*d[...,2:],.12,1)
    return ((d[...,:1]*f(a)*dust).astype(np.float32).copy(), (d[...,1:2]*f(b)+d[...,2:]**1.5*f(c)*(d[...,:1]+d[...,1:2])).astype(np.float32).copy())
NEB=[neb(0,(.05,.26,.46),(.46,.07,.30),(.75,.55,.60)),neb(1,(.16,.10,.50),(.62,.13,.24),(.85,.6,.5)),neb(2,(.60,.20,.045),(.05,.26,.30),(1.0,.62,.30))]
g=np.array(ld('gal',1600,1600)); dm=np.clip(1-1.5*g[...,1:2],.1,1); rr_=np.hypot(*np.mgrid[-1:1:1600j,-1:1:1600j])[...,None]; w_=np.exp(-rr_*6)
GAL=((g[...,:1]*dm*(np.array([.95,.62,.48])*(1-w_)+np.array([.45,.78,1.1])*w_)*1.25+g[...,2:]*np.array([.9,.45,.95])*.8)).astype(np.float32)
def nz():                                                  # rings of gas: long in angle, fine in radius, seamless
    R=np.random.default_rng(5); o=np.zeros((256,1024),np.float32); amp=1
    for ax,ay in ((6,5),(12,12),(26,26),(60,52),(140,90)):
        q=R.random((ay,ax),np.float32); q=np.tile(q,(3,3)); q=cv2.resize(q,(3072,768),interpolation=cv2.INTER_CUBIC)[256:512,1024:2048]; o+=amp*q; amp*=.66
    o-=o.min(); return (o/o.max()).copy()
NZ=nz(); ENT=J['ent']
def held(t): return [j for a,b,j in HOLD if a<=t<b]
def B(t): return (t-P0)/BAR
def seg(b,a,c,w=1.2): return ease((b-a)/w)*(1-ease((b-c)/w))  # in at bar a, out at bar c, each over w bars
def mv(b,*k):                                              # a value over bars, eased between keys
    if b<=k[0][0]: return np.array(k[0][1:],float)
    for p,q in zip(k,k[1:]):
        if b<=q[0]: e=ease((b-p[0])/(q[0]-p[0])); return np.array(p[1:],float)*(1-e)+np.array(q[1:],float)*e
    return np.array(k[-1][1:],float)
def unit(v): v=np.array(v,np.float32); return (v/np.linalg.norm(v)).astype(np.float32)
def sheet_(buf,im,ox,oy,z,rot,g):
    c,s=math.cos(rot)*z,math.sin(rot)*z; h,w=im.shape[:2]; M=np.float32([[c,-s,W/2-(c*(w/2+ox)-s*(h/2+oy))],[s,c,H/2-(s*(w/2+ox)+c*(h/2+oy))]])
    q=cv2.warpAffine(im,M,(W,H),flags=cv2.INTER_LINEAR,borderMode=cv2.BORDER_REFLECT); cv2.scaleAdd(q,float(g),buf,buf)
def nebula(buf,k,t,g,ox,oy,vx,vy,z0,vz):
    if g<=.003: return
    z=z0+vz*t; sheet_(buf,NEB[k][0],ox+vx*t,oy+vy*t,z,.0006*t,g); sheet_(buf,NEB[k][1],ox+vx*1.5*t,oy+vy*1.5*t,z*(1.06+vz*.4*t),.0006*t,g)
def planet(buf,kind,cx,cy,R,lon,roll,tilt,sun,ring=0,ex=1.6,flash=(),amb=.4):
    T=GIANT if kind==0 else OCEAN; S=unit(sun); f=np.array(flash,np.float32).reshape(-1,5)
    C.planet(fp(buf),W,H,fp(T),4096,2048,kind,fl(cx),fl(cy),fl(R),fl(lon),fl(roll),fl(tilt),fp(S),ring,fl(ex),fp(f),len(f),fl(amb))
def glow(buf,x,y,s,g,c,st): C.glow(fp(buf),W,H,fl(x),fl(y),fl(s),fl(g),fl(c[0]),fl(c[1]),fl(c[2]),fl(st))
LV=cv2.GaussianBlur(RMS.astype(np.float32).reshape(1,-1),(0,0),18)[0]
RG=np.random.default_rng(12); FLASH=[(TP(31.2)+k*2.3+RG.random()*1.2,RG.random()*1.5-.75,RG.random()*.62+.12,.10+.12*RG.random()) for k in range(14)]
HM=np.zeros((1080,1920,3),np.float32); HT=np.zeros((1080,1920),np.float32); gy,gx=np.mgrid[0:1080,0:1920].astype(np.float32)
LX=960+HOLE[...,5]/1.02*1920; LY=540-HOLE[...,6]/1.02*1920
FE=1-np.clip((np.hypot(gx-960,(gy-540)*1.25)/675-.28)/.70,0,1); FE=(FE*FE*(3-2*FE)).astype(np.float32)
def land(i,t):
    b=B(t); lv=.82+.36*float(LV[min(i,len(LV)-1)]); buf=np.zeros((H,W,3),np.float32)
    # gas
    nebula(buf,0,t,.95*seg(b,4.5,18,4)*lv,-240,60,1.1,-.35,1.02,.0011)
    nebula(buf,1,t-TP(17),.85*seg(b,17,30,3)*lv,120,-150,-1.2,.3,1.10,.0012)
    nebula(buf,2,t-TP(29),(1.0-.5*ease((b-36)/4))*seg(b,29.5,46,3)*lv,-200,40,.9,.5,1.05,.0012)
    C.stars(fp(buf),W,H,9000,fl(t*3.2),fl(-t*1.0),fl(1+.0006*t),fl(1.0),7)
    C.stars(fp(buf),W,H,500,fl(t*7),fl(-t*2.2),fl(1+.0016*t),fl(2.2),99)
    # a galaxy
    g=seg(b,22.2,31.5,2.2)
    if g>.003:
        u=b-22; sc=(.50+.016*u); rot=-.10-.004*u*BAR; x,y=(1330-u*9,270+u*4); R=np.array([[math.cos(rot),-math.sin(rot)],[math.sin(rot),math.cos(rot)]]); Q=np.diag([1,.42]); a=-.42; R2=np.array([[math.cos(a),-math.sin(a)],[math.sin(a),math.cos(a)]]); A=R2@Q@R*sc*1.25; o=np.array([x,y])-A@np.array([800,800])
        cv2.scaleAdd(cv2.warpAffine(GAL,np.float32(np.c_[A,o]),(W,H),flags=cv2.INTER_LINEAR),float(1.5*g),buf,buf)
    # the first world: the sun comes up behind it, then it sinks away
    if b<12:
        py,R,sx=mv(b,(-6,2190,1500,0),(4.5,2150,1500,0),(12,3000,1650,0)); up=mv(b,(-3.5,-90),(1.5,20),(6,110),(11,210))[0]; ang=.50; cx=960
        X=cx+math.sin(ang)*(R+up); Y=py-math.cos(ang)*(R+up); vis=ease((up+70)/130)*(1-ease((b-8.5)/3)); glow(buf,X,Y,26,.9*vis,(1,.86,.70),.16); 
        planet(buf,1,cx,py,R,2.1+t*.0022,.35,.45,(math.sin(ang)*(.62+up*.0012),math.cos(ang)*(.62+up*.0012),-.80),0,1.5+.9*vis); glow(buf,X,Y,60,.10*vis*ease((up+20)/60),(1,.80,.60),.5)
        a=ease((b-4)/5); planet(buf,1,1735-a*60,150+a*25,24,0,0,0,(-.2,-.5,.35),0,.7) if 0 else None
    # the giant with its rings, and a moon
    if 9<b<24.5:
        x,y,R=mv(b,(9,2500,120,150),(17,1560,235,205),(24.5,700,-620,330)); sun=(-.62,.30,.60)
        planet(buf,0,x,y,R,t*.012,-.42,.30,sun,1,1.75); mx,my=x-R*3.1+(b-9)*14,y+R*1.35; planet(buf,1,mx,my,R*.13,3+t*.01,0,.2,sun,0,1.3)
    # the storm world, seen from close by
    if 29.6<b<39:
        py,R=mv(b,(29.6,2260,1060),(33.5,1330,1060),(39,2250,1300)); F=[]
        for a,x,y,s in FLASH:
            d=t-a
            if 0<d<2.6: z=math.sqrt(max(0,1-x*x-y*y)); F.append((x,y,z,s,.55*ease(d/.22)*math.exp(-d/.75)))
        planet(buf,2,820,py,R,1.0+t*.0035,.2,.5,(.80,.52,-.22),0,1.5,F)
    # the black hole
    g=seg(b,35.5,46.2,2.4)
    if g>.003:
        C.hole(fp(HOLE),fp(NZ),1920*1080,fl(t),fp(HM),fp(HT)); x,y,z=mv(b,(35.5,960,420,.62),(42.5,800,430,1.0),(47.5,960,400,.80)); ro=math.radians(-13+(b-40)*.5); c,s=math.cos(ro)*z,math.sin(ro)*z
        M=np.float32([[c,-s,x-c*960+s*540],[s,c,y-s*960-c*540]]); e=cv2.warpAffine(HM,M,(W,H),flags=cv2.INTER_AREA if 0 else cv2.INTER_LINEAR); tr=cv2.warpAffine(HT,M,(W,H),borderValue=1.)
        lx=cv2.warpAffine(LX,M,(W,H),borderValue=-1e4); ly=cv2.warpAffine(LY,M,(W,H),borderValue=-1e4); sx=c*lx-s*ly+M[0,2]; sy=s*lx+c*ly+M[1,2]; out_=lx<-5000; ff=cv2.warpAffine(FE,M,(W,H))*g
        sx=np.where(out_,gx,gx+(sx-gx)*ff); sy=np.where(out_,gy,gy+(sy-gy)*ff); buf=cv2.remap(buf,sx.astype(np.float32),sy.astype(np.float32),cv2.INTER_LINEAR,borderMode=cv2.BORDER_REFLECT); buf*=(1-g+g*tr)[...,None]; cv2.scaleAdd(e,1.5*g*lv,buf,buf)
    dark=None if g<=.003 else cv2.warpAffine((HOLE[...,4]>0).astype(np.float32),M,(W,H),flags=cv2.INTER_LINEAR)*(1-np.clip(e.max(2)*3,0,1))*g
    # light that spills, then to the screen
    q=cv2.resize(buf,(W//4,H//4),interpolation=cv2.INTER_AREA); q=np.minimum(q,4); w=cv2.GaussianBlur(q,(0,0),5)*.16+cv2.GaussianBlur(q,(0,0),24)*.10; w=cv2.resize(w,(W,H)); w=w if dark is None else w*(1-.8*dark)[...,None]; buf+=w
    o=np.empty((H,W,3),np.uint8); C.tone(fp(buf),W*H,fp(o),fl(1.25),i+1); return o
# ---- the camera: t, scale, centre on the panel, yaw, pitch, where on the screen
K=[(0,.50,.5,.5,-14,18,960,470),(P0-4,.66,.5,.5,0,3,960,440)]
def key(b,sc,yaw,pit,x=960,y=440,lx=.5): K.append((TP(b),sc,lx,.5,yaw,pit,x,y))
key(0,.66,0,2); key(1.2,.84,1,1,830,440,.42); key(4.6,.84,-1,1,830,440,.42); key(7,.60,-9,6,900,430); key(10.6,.60,8,5,860,470); key(12.4,.84,0,1,930,455,.42); key(15,.84,-1,1,930,455,.42); key(17,.58,9,6,720,520); key(20,.58,12,4,700,520); key(21.2,.74,3,2,800,500,.45); key(22.2,.74,3,2,800,500,.45); key(24.2,.56,10,5,640,520); key(27.4,.60,8,4,680,520); key(28.2,.72,2,2,760,500,.45); key(29,.72,2,2,760,500,.45); key(31.5,.60,-6,3,960,400); key(35.6,.60,6,3,960,400); key(38.4,.36,-16,6,1560,800); key(43,.36,-12,5,1560,800); key(45,.54,-4,4,960,560); key(47.6,.48,0,6,960,600); key(50.5,.2,0,30,960,620)
def cam(t):
    for a,b in zip(K,K[1:]):
        if t<=b[0]: q=ease((t-a[0])/max(b[0]-a[0],1e-6)); return [a[j]+(b[j]-a[j])*q for j in range(1,8)]
    return list(K[-1][1:])
def place(out,dev,t,i):
    sc,lx,ly,yaw,pit,X0,Y0=cam(t); yaw+=2.2*math.sin(t*.23); pit+=1.2*math.sin(t*.17+1); X0+=7*math.sin(t*.19); Y0+=8*math.sin(t*.27+2)      # (it floats)
    al=ease((t-CUT-5.0)/1.8)*(1-ease((t-STOPT+1)/3.2))
    if al<=0: return out
    cy,sy=math.cos(math.radians(yaw)),math.sin(math.radians(yaw)); cp,sp=math.cos(math.radians(pit)),math.sin(math.radians(pit)); ro=math.radians(.7*math.sin(t*.13)); cr,sr=math.cos(ro),math.sin(ro); pts=[]
    for x,y in ((0,0),(PW,0),(PW,PH),(0,PH)):
        X=(x-lx*PW)*sc; Y=(y-ly*PH)*sc; X,Y=X*cr-Y*sr,X*sr+Y*cr; Z=-X*sy; X=X*cy; Z2=Z-Y*sp; Y=Y*cp; f=2600/(2600+Z2); pts.append((X0+X*f,Y0+Y*f))
    M=cv2.getPerspectiveTransform(np.float32([[0,0],[PW,0],[PW,PH],[0,PH]]),np.float32(pts))
    d=dev
    if sc<.5: k=.5; d=cv2.resize(dev,None,fx=k,fy=k,interpolation=cv2.INTER_AREA); M=M@np.float32([[1/k,0,0],[0,1/k,0],[0,0,1]]); pm=cv2.resize(PMASK,(d.shape[1],d.shape[0]),interpolation=cv2.INTER_AREA)
    else: d=cv2.GaussianBlur(dev,(0,0),max(.01,.32/sc-.12)) if sc<.8 else dev; pm=PMASK
    w=cv2.warpPerspective(d,M,(W,H),flags=cv2.INTER_LINEAR); mk=cv2.warpPerspective(pm,M,(W,H),flags=cv2.INTER_LINEAR).astype(np.float32)[...,None]*(al/255)
    return (w*mk+out*(1-mk)).astype(np.uint8)
BAND=np.clip((np.arange(H)-840)/110,0,1)[:,None,None].astype(np.float32)*.62
CAP=J['cap']
def caption(out,t):
    if t<CUT+5.2 or t>STOPT+1: return out
    a=ease((t-CUT-5)/1.2)*(1-ease((t-STOPT)/.6)); out[840:]=(out[840:]*(1-BAND[840:]*a)+np.array([5,3,2])*BAND[840:]*a).astype(np.uint8)
    cur=[c for c in CAP if c[0]<=t]
    if not cur: return out
    c=cur[-1]; k=ease((t-c[0])/.8)*a; dx=int((1-ease((t-c[0])/1.2))*26)
    put(out,c[2],72+dx,930,'B',60,FOAM,k); put(out,c[3],76+dx,1010,'M',28,TEAL,k)
    x=1848
    for j,nm,cc in reversed(list(zip(range(11),('DRONE','SUB','GLASS','BRASS','TAPE','SIGNAL','ORGAN','LEAD','RAIN','STORM','STARS'),((110,150,255),(235,80,80),(170,120,255),(60,205,225),(170,120,255),(90,220,140),(60,205,225),(250,205,90),(110,150,255),(110,150,255),(250,205,90))))):
        on=ease((t-ENT[j])/1.5); w=label(nm,'S',19,cc).shape[1]; x-=w; put(out,nm,x,1012,'S',19,tuple(int(q*on+b*(1-on)) for q,b in zip(cc,(70,86,94))),a)
        g=4+int(on*3); cv2.rectangle(out,(x+2,1044),(x+w-6,1044+g-3),tuple(float(z*a) for z in bgr(tuple(int(q*on+b*(1-on)) for q,b in zip(cc,(50,62,70))))),-1); x-=22
    return out
def cards(out,t):
    u=t-CUT
    if u<6.0:
        a=ease((u-.5)/1.2)*(1-ease((u-4.1)/1.0)); put(out,'A long way from home',W/2,330,'B',104,FOAM,a,'c'); put(out,'One take in Overfall. Every sound made by Overfall itself.',W/2,478,'M',34,TEAL,a*ease((u-1.4)/1.0),'c')
    v=t-STOPT
    if v>1.2:
        a=ease((v-1.4)/1.6)*(1-ease((v-9.4)/1.2)); out=cv2.convertScaleAbs(out,alpha=1-.2*a)
        x=W//2; w1=label('over','B',190,FOAM).shape[1]; w2=label('fall','B',190,TEAL).shape[1]; put(out,'over',x-(w1+w2)/2+4,330,'B',190,FOAM,a); put(out,'fall',x-(w1+w2)/2+w1-6,330,'B',190,TEAL,a)
        put(out,'A live mixing groovebox for VIBE FM. Free and open source.',x,590,'M',38,FOAM,a*ease((v-1.9)/.6),'c')
        put(out,'Play it in your browser: thefirmwarehub.com/firmware/overfall',x,660,'S',34,ORG,a*ease((v-2.5)/.6),'c')
    g=ease(u/1.5)*(1-ease((t-END+1.2)/1.2)); return out if g>=.999 else cv2.convertScaleAbs(out,alpha=g)
def frame(n):
    t=CUT+n/FPS; i=min(int(round(t*FPS)),len(PX)-1)
    out=land(i,t); out=place(out,panel(i,t),t,i); return cards(caption(out,t),t)
if __name__=='__main__':
    if len(sys.argv)==1:                                   # both halves side by side, then the sound
        ps=[subprocess.Popen([sys.executable,__file__,str(q),'2']) for q in (0,1)]; assert not any([p.wait() for p in ps])
        open(WORK+'/l.txt','w').write("file s0.mp4\nfile s1.mp4\n")
        subprocess.run(['ffmpeg','-v','error','-y','-f','concat','-i',WORK+'/l.txt','-f','f32le','-ar','48000','-ac','2','-ss',str(CUT),'-i',WORK+'/scifi.f32','-map','0:v','-map','1:a','-c:v','copy','-af','volume=-1.5dB,apad','-t',str(NF/FPS),'-c:a','aac','-b:a','256k','-movflags','+faststart',WORK+'/overfall-scifi.mp4'],check=True)
    elif sys.argv[1]=='test':
        import time
        for b in sys.argv[2:]:
            t=float(b[1:]) if b[0]=='s' else TP(float(b)); t0=time.time(); f=frame(int((t-CUT)*FPS)); print(b,round(time.time()-t0,3)); cv2.imwrite(f'{WORK}/ts_{b}.jpg',f,[1,92])
    else:
        part,n=int(sys.argv[1]),int(sys.argv[2]); a,b=NF*part//n,NF*(part+1)//n; tmp=f'{WORK}/s{part}_tmp.mp4'
        p=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','bgr24','-s',f'{W}x{H}','-r',str(FPS),'-i','-','-c:v','libx264','-preset','veryfast','-crf','18','-x264-params','aq-mode=3:aq-strength=0.9','-threads','2','-pix_fmt','yuv420p',tmp],stdin=subprocess.PIPE)
        for q in range(a,b): p.stdin.write(frame(q).tobytes())
        p.stdin.close()
        if p.wait()==0: os.replace(tmp,f'{WORK}/s{part}.mp4'); print('part',part,'ok',b-a)
