# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
# The film of a take: the screens and lights on a panel of our own over the landscape. python3 film.py (all), film.py test 20 95.5 (bars)
import sys, json, math, subprocess, os, numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont
from kit import WORK,REPO,HERE
cv2.setNumThreads(1)
J=json.load(open(WORK+'/take_meta.json')); P0,BAR=J['P'],J['bar']; W,H,FPS=1920,1080,30
CUT=1.0                                                   # (the first second: the emulator's start)
TP=lambda bar:P0+bar*BAR
PX=np.memmap(WORK+'/take.px',np.uint16,'r').reshape(-1,320,480); LED=np.memmap(WORK+'/take.led',np.uint8,'r').reshape(-1,376)
AU=np.fromfile(WORK+'/take.f32',np.float32).reshape(-1,2).mean(1)
STOPT=TP(120); END=STOPT+8.5; NF=int((END-CUT)*FPS)
def F(n,s): return ImageFont.truetype('/usr/share/fonts/opentype/inter/'+n+'.otf',s)
FB,FM,FS=lambda s:F('InterDisplay-Bold',s),lambda s:F('Inter-Medium',s),lambda s:F('Inter-SemiBold',s)
INK=(8,13,18); TEAL=(31,184,204); ORG=(255,90,31); FOAM=(232,244,242); DIM=(138,163,174)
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
# ---- the landscape: our logo as the sun, a grid that runs in time; it grows with every track
SUN=cv2.imread(REPO+'/docs/logo/github-logo.png'); HZ=700
yy,xx=np.mgrid[0:H//2,0:W//2].astype(np.float32); SKY=np.exp(-((yy*2-HZ)/260)**2)[...,None]; rng=np.random.default_rng(3)
STARS=[(int(rng.random()*W/2),int(rng.random()**1.4*HZ/2),rng.random()) for _ in range(170)]
ENT=[TP(0),TP(16),TP(32),TP(54),TP(74)]; DROP=TP(104)
def tracks(t): return sum(ease((t-e)/1.6) for e in ENT)
def held(t): return [j for a,b,j in HOLD if a<=t<b]
def land(i,t):
    sk=held(t); n=tracks(t)-(2.6 if 6 in sk else 0); n=max(n,0); k=float(KICK[min(i,len(KICK)-1)]); drop=ease((t-DROP)/.3)*(1-ease((t-STOPT+1.5)/2.0)); bu=ease((t-TP(100))/(4*BAR))*(t<DROP); live=1-ease((t-STOPT)/1.5)*.8
    im=np.zeros((H//2,W//2,3),np.float32); im[:]=(20,12,8)
    im+=SKY*np.array([118,74,14],np.float32)*(0.18+n*.13+.35*drop)*live*(.86+.22*k)
    for x,y,s in STARS:
        v=70+150*s*(0.5+0.5*math.sin(t*2+s*40)); im[y,x]+=v*(.35+.13*n)
    out=im
    R=int(112+10*n+18*drop+7*k*(n>0)); a=min(1,(.08+.17*n))*live
    fin=ease((t-DROP)/1.0)*(1-ease((t-TP(118.6))/1.5)); R=int(R*(1-fin)+(62+5*k)*fin)   # (from the drop: small, whole, above the device)
    sun=cv2.resize(SUN[70:442,70:442],(2*R,2*R),interpolation=cv2.INTER_AREA).astype(np.float32); cx,cy=W//4,int((HZ//2-int(10+23*n+16*drop))*(1-fin)+72*fin)
    sy0=max(0,cy-R); cut=min(HZ//2,cy+R)-(cy-R); yo=sy0-(cy-R)
    q=sun[yo:cut]; mm=np.zeros((2*R,2*R),np.float32); cv2.circle(mm,(R,R),R-2,1.,-1,cv2.LINE_AA); mm=mm[yo:cut,:,None]*a
    roi=out[sy0:sy0+q.shape[0],cx-R:cx+R]; roi[:]=roi*(1-mm)+q*mm*(.75+.3*k+.25*drop)
    g=np.zeros((H//2,W//2,3),np.uint8); h0=HZ//2; run=((t-P0)/BAR*4) if P0<t<STOPT else (4*120 if t>=STOPT else 0.); ga=(.25+.15*n)*live
    c=tuple(float(min(255,z*ga*(1+.5*k))) for z in (204,184,31)); co=tuple(float(min(255,z*ga*(1+.6*drop))) for z in (60,110,255))
    for j in range(1,26):
        z=j-(run%1); 
        if z<=.12: continue
        y=h0+int(105/z*1.6); beat=(j+int(run))%4==0
        if y<H//2: cv2.line(g,(0,y),(W//2,y),co if beat else c,2 if z<3 else 1,cv2.LINE_AA)
    for j in range(-22,23): cv2.line(g,(W//4+j*14,h0),(W//4+j*150,H//2+60),c,1,cv2.LINE_AA)
    fade=np.clip((np.arange(H//2)-h0)/70,0,1)[:,None,None]; out[:h0]=out[:h0]; out[h0:]=out[h0:]*.5
    out+=g*fade; gl=cv2.GaussianBlur(cv2.resize(g,(W//8,H//8),interpolation=cv2.INTER_AREA),(0,0),4); out+=cv2.resize(gl,(W//2,H//2))*1.3*fade
    if t>DROP and t<STOPT+2:                                # sparks from the drop
        spk=np.zeros_like(out)
        for q in range(130):
            h=(q*2654435761)&0xffffffff; u=(h&1023)/1023; v=(h>>10&1023)/1023; w=(h>>20&1023)/1023; age=((t-DROP)*(.12+.2*w)+v)%1 if t-DROP>1.5 else (t-DROP)*(.3+.6*w)
            if age<1: 
                x=int(W/4+(u-.5)*W*.56*(.4+age)); y=int(h0-age*330*(.5+w*.7)); 
                if 0<=x<W//2 and 0<=y<H//2: cv2.circle(spk,(x,y),1+(q%3==0),tuple(float(z*(1-age)*drop) for z in ((60,110,255) if q%2 else (210,190,60))),-1,cv2.LINE_AA)
    if t>DROP and t<STOPT+2: out+=spk
    st=[j for j in sk if j>=12]
    if st: ph=((t-P0)/BAR*4*2**(st[0]-12))%1; out*=.55+1.1*(1-ph)**2
    if bu: out*=1+.5*bu*(.5+.5*math.sin((t-P0)/BAR*(8 if t<TP(102) else 16)*2*math.pi))
    return cv2.resize(out.clip(0,255).astype(np.uint8),(W,H),interpolation=cv2.INTER_LINEAR)
# ---- the camera: t, scale, centre on the panel (0..1), yaw, pitch
K=[(0,.70,.5,.5,-16,24),(3.6,.83,.5,.5,0,3),(P0,.83,.5,.5,0,2)]
def key(b,*v): K.append((TP(b),)+v)
def zoom(b0,b1,sc=1.0):
    key(b0-.3,.84,.5,.5,-2,2); key(b0+.9,sc,.39,.5,1.5,.5); key((b0+b1)/2,sc+.02,.40,.5,-1.5,.5); key(b1-.4,sc,.39,.5,1,.5); key(b1+.7,.85,.5,.5,2,2)
zoom(1.6,8.8); zoom(17.8,24.4); zoom(33.7,47.4); zoom(55.8,67); zoom(76.1,81.4)
key(83,.88,.5,.5,0,1); key(87.5,.9,.5,.5,-3,2); key(91,.9,.5,.5,3,2); key(95,.93,.54,.5,0,0); key(97,.88,.5,.5,-2,2); key(100,.86,.5,.5,0,2); key(103.6,1.0,.54,.5,0,0)
key(104,.80,.5,.5,0,0); key(104.5,.68,.5,.5,-8,9); key(108,.70,.5,.5,10,8); key(112,.70,.5,.5,-8,7); key(113.2,.69,.5,.5,0,2); key(118.4,.69,.5,.5,0,2); key(119.4,.86,.5,.5,0,2); key(120,.84,.5,.5,0,5); key(123,.6,.5,.62,0,30)
def cam(t):
    for a,b in zip(K,K[1:]):
        if t<=b[0]: q=ease((t-a[0])/max(b[0]-a[0],1e-6)); return [a[j]+(b[j]-a[j])*q for j in range(1,6)]
    return list(K[-1][1:])
def place(out,dev,t,i):
    sc,lx,ly,yaw,pit=cam(t); kk=float(KICK[min(i,len(KICK)-1)]); dy=130*ease((t-DROP)/1.2)*(1-ease((t-TP(118.6))/1.5)); sc*=1+(.010 if t>DROP and t<STOPT else .004)*kk
    st=[j for j in held(t) if j>=12]
    if st: sc*=1+.022*(1-((t-P0)/BAR*4*2**(st[0]-12))%1)
    if abs(t-DROP-.15)<.25: sc*=1+.03*(1-abs(t-DROP-.15)/.25)
    cy,sy=math.cos(math.radians(yaw)),math.sin(math.radians(yaw)); cp,sp=math.cos(math.radians(pit)),math.sin(math.radians(pit)); pts=[]
    for x,y in ((0,0),(PW,0),(PW,PH),(0,PH)):
        X=(x-lx*PW)*sc; Y=(y-ly*PH)*sc; Z=-X*sy; X=X*cy; Z2=Z-Y*sp; Y=Y*cp; f=2600/(2600+Z2); pts.append((W/2+X*f,448+dy+Y*f))
    M=cv2.getPerspectiveTransform(np.float32([[0,0],[PW,0],[PW,PH],[0,PH]]),np.float32(pts))
    al=ease((t-CUT-3.1)/.9)*(1-ease((t-STOPT-.8)/1.4))
    if al<=0: return out
    sh=cv2.warpPerspective(PMASK,np.float32([[.25,0,0],[0,.25,10],[0,0,1]])@M,(W//4,H//4),flags=cv2.INTER_LINEAR); sh=cv2.resize(cv2.GaussianBlur(sh,(0,0),12),(W,H))
    out=cv2.convertScaleAbs(out*(1-(.75*al/255)*sh[...,None].astype(np.float32)))
    w=cv2.warpPerspective(dev,M,(W,H),flags=cv2.INTER_AREA if sc<1 else cv2.INTER_CUBIC); mk=cv2.warpPerspective(PMASK,M,(W,H),flags=cv2.INTER_LINEAR).astype(np.float32)[...,None]*(al/255)
    return (w*mk+out*(1-mk)).astype(np.uint8)
BAND=np.clip((np.arange(H)-840)/110,0,1)[:,None,None].astype(np.float32)*.93
CAP=J['cap']
def caption(out,t):
    if t<CUT+3.4 or t>STOPT+1: return out
    a=ease((t-CUT-3.3)/.5)*(1-ease((t-STOPT)/.6)); out[840:]=(out[840:]*(1-BAND[840:]*a)+np.array([14,10,6])*BAND[840:]*a).astype(np.uint8)
    cur=[c for c in CAP if c[0]<=t]
    if not cur: return out
    c=cur[-1]; k=ease((t-c[0])/.25)*a; dx=int((1-ease((t-c[0])/.35))*26)
    put(out,c[2],72+dx,930,'B',60,FOAM,k); put(out,c[3],76+dx,1010,'M',28,TEAL,k)
    x=1848
    for j,nm,cc in reversed(list(zip(range(5),('DRUMS','BASS','CHORDS','ARP','LEAD'),((255,120,50),(235,70,70),(40,200,220),(80,215,130),(250,200,70))))):
        on=ease((t-ENT[j])/.4); w=label(nm,'S',24,cc).shape[1]; x-=w; put(out,nm,x,1003,'S',24,tuple(int(q*on+b*(1-on)) for q,b in zip(cc,(70,86,94))),a)
        g=4+int(on*3); cv2.rectangle(out,(x+2,1044),(x+w-6,1044+g-3),tuple(float(z*a) for z in bgr(tuple(int(q*on+b*(1-on)) for q,b in zip(cc,(50,62,70))))),-1); x-=30
    return out
def cards(out,t):
    u=t-CUT
    if u<4.0:
        a=ease(u/.5)*(1-ease((u-3.0)/.7)); out=cv2.convertScaleAbs(out,alpha=1-.45*(1-ease((u-2.8)/.9)))
        put(out,'From an empty groove to this.',W/2,400,'B',92,FOAM,a,'c'); put(out,'One take. No cuts. Every sound made by Overfall itself.',W/2,530,'M',36,TEAL,a*ease((u-.7)/.5),'c')
    v=t-STOPT
    if v>1.2:
        a=ease((v-1.2)/1.0)*(1-ease((v-7.6)/.9)); out=cv2.convertScaleAbs(out,alpha=1-.35*a)
        x=W//2; w1=label('over','B',190,FOAM).shape[1]; w2=label('fall','B',190,TEAL).shape[1]; put(out,'over',x-(w1+w2)/2+4,330,'B',190,FOAM,a); put(out,'fall',x-(w1+w2)/2+w1-6,330,'B',190,TEAL,a)
        put(out,'A live mixing groovebox for VIBE FM. Free and open source.',x,590,'M',38,FOAM,a*ease((v-1.9)/.6),'c')
        put(out,'Play it in your browser: thefirmwarehub.com/firmware/overfall',x,660,'S',34,ORG,a*ease((v-2.5)/.6),'c')
    if t-DROP>=0 and t-DROP<.5: out=cv2.addWeighted(out,1,np.full_like(out,255),.5*(1-(t-DROP)/.5)**2,0)
    g=ease(u/.4)*(1-ease((t-END+.6)/.6)); return out if g>=.999 else cv2.convertScaleAbs(out,alpha=g)
def frame(n):
    t=CUT+n/FPS; i=min(int(round(t*FPS)),len(PX)-1)
    out=land(i,t); out=place(out,panel(i,t),t,i); return cards(caption(out,t),t)
if __name__=='__main__':
    if len(sys.argv)==1:                                   # both halves side by side, then the sound
        ps=[subprocess.Popen([sys.executable,__file__,str(k),'2']) for k in (0,1)]; assert not any([p.wait() for p in ps])
        open(WORK+'/l.txt','w').write("file q0.mp4\nfile q1.mp4\n")
        subprocess.run(['ffmpeg','-v','error','-y','-f','concat','-i',WORK+'/l.txt','-f','f32le','-ar','48000','-ac','2','-ss',str(CUT),'-i',WORK+'/take.f32','-map','0:v','-map','1:a','-c:v','copy','-af','volume=-2.2dB,apad','-t',str(END-CUT),'-c:a','aac','-b:a','256k','-movflags','+faststart',WORK+'/overfall-from-empty.mp4'],check=True)
    elif sys.argv[1]=='test':
        import time
        for b in sys.argv[2:]:
            t=float(b[1:]) if b[0]=='s' else TP(float(b)); t0=time.time(); f=frame(int((t-CUT)*FPS)); print(b,round(time.time()-t0,3)); cv2.imwrite(f'{WORK}/t_{b}.jpg',f,[1,92])
    else:
        part,n=int(sys.argv[1]),int(sys.argv[2]); a,b=NF*part//n,NF*(part+1)//n; tmp=f'{WORK}/q{part}_tmp.mp4'
        p=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','bgr24','-s',f'{W}x{H}','-r',str(FPS),'-i','-','-c:v','libx264','-preset','veryfast','-crf','20','-threads','2','-pix_fmt','yuv420p',tmp],stdin=subprocess.PIPE)
        for q in range(a,b): p.stdin.write(frame(q).tobytes())
        p.stdin.close()
        if p.wait()==0: os.replace(tmp,f'{WORK}/q{part}.mp4'); print('part',part,'ok',b-a)
