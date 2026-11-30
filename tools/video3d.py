import numpy as np, cv2, math
from PIL import Image, ImageDraw, ImageFont
LG=Image.open('/tmp/v3d/logo.png')
LOGO_S=LG.resize((210,int(210*LG.size[1]/LG.size[0])),Image.LANCZOS)
LOGO_B=LG.resize((560,int(560*LG.size[1]/LG.size[0])),Image.LANCZOS)
FT=ImageFont.truetype('/usr/local/lib/python3.13/dist-packages/matplotlib/mpl-data/fonts/ttf/DejaVuSans-Bold.ttf',26)
TAG=[('a live groovebox for the VIBE FM',(234,242,242,255)),('  ·  ',(143,163,173,255)),('open source',(31,184,204,255)),('  ·  ',(143,163,173,255)),('by delirioux',(255,90,31,255))]
TAGW=int(sum(ImageDraw.Draw(Image.new('RGB',(1,1))).textlength(x,font=FT) for x,_ in TAG))
P=cv2.imread('/tmp/fm_panel.png'); PH,PW=P.shape[:2]
SX,SY,SW,SH=193,93,607,405                       # the screen in the panel picture
mask=np.zeros((SH,SW),np.uint8); cv2.rectangle(mask,(8,8),(SW-9,SH-9),255,-1); mask=cv2.GaussianBlur(mask,(9,9),3)/255.0
OW,OH=1280,720; FPS=20; N=1000
bg=np.zeros((OH,OW,3),np.float32)
yy,xx=np.mgrid[0:OH,0:OW]; r=np.sqrt(((xx-OW/2)/OW)**2+((yy-OH*0.45)/OH)**2)
for c,(a,b) in enumerate([(52,8),(30,10),(18,6)]): bg[...,c]=a*(1-r*1.4).clip(0,1)+b   # BGR: a deep navy glow
bg=bg.clip(0,255).astype(np.uint8)
def ease(x): x=min(max(x,0),1); return x*x*(3-2*x)
def lerp(a,b,t): return a+(b-a)*t
def cam(t):
    # yaw, pitch (deg), distance, look-at point on the panel (0..1)
    full=(0.5,0.52); scr=(0.17,0.38)                 # (the screen with A and B under it)
    if t<6:  k=ease(t/6); yaw=lerp(-38,0,k); pit=lerp(55,28,k); dist=lerp(3.4,2.35,k); look=full
    elif t<10: k=ease((t-6)/4); yaw=lerp(0,-6,k); pit=lerp(28,24,k); dist=lerp(2.35,1.35,k); look=(lerp(full[0],scr[0],k),lerp(full[1],scr[1],k))
    elif t<27: s=t-10; yaw=-6+7*math.sin(s*0.21); pit=24+3*math.sin(s*0.13+1); dist=1.35+0.04*math.sin(s*0.3); look=scr
    elif t<44:
        s0=17; y0=-6+7*math.sin(s0*0.21); p0=24+3*math.sin(s0*0.13+1); d0=1.35+0.04*math.sin(s0*0.3)
        k=ease((t-27)/2.5); s=t-27
        yaw=lerp(y0,4+5*math.sin(s*0.18),k); pit=lerp(p0,30+2*math.sin(s*0.15),k); dist=lerp(d0,2.15,k); look=(lerp(scr[0],0.5,k),lerp(scr[1],0.36,k))
    else:
        s=17; yw=4+5*math.sin(s*0.18); pt=30+2*math.sin(s*0.15); k=ease((t-44)/4)
        yaw=lerp(yw,0,k); pit=lerp(pt,36,k); dist=lerp(2.15,2.9,k); look=(0.5,lerp(0.36,0.12,k))
    return yaw,pit,dist,look
def project(pts,yaw,pit,dist,look):
    W=2.76; H=W*PH/PW
    X=(pts[:,0]/PW-look[0])*W; Y=-(pts[:,1]/PH-look[1])*H; Z=pts[:,2]*W
    cy,sy=math.cos(math.radians(yaw)),math.sin(math.radians(yaw)); cp,sp=math.cos(math.radians(pit)),math.sin(math.radians(pit))
    x=cy*X+sy*Z; z=-sy*X+cy*Z; y=Y
    y2=cp*y-sp*z; z2=sp*y+cp*z                    # the device tilted back: seen from above-front
    z2=z2+dist; f=1.25*OW/2
    return np.stack([OW/2+f*x/z2, OH/2-f*y2/z2],1).astype(np.float32)
T=0.035*PW/2.76                                  # (thickness in panel pixels: 3.5 cm)
src=np.float32([[0,0],[PW,0],[PW,PH],[0,PH]])
import json
EV=[x for x in json.load(open('/tmp/vid5.json'))['steps'] if 'ev' in x and x['ev'][0]==4]
KN={0:(944,172,58),1:(1144,172,58),2:(1344,172,58),3:(1544,172,58),4:(290,845,59),5:(581,845,59),6:(1844,207,117)}
DEG={6:12.0}
def kangle(k,t):                                   # the knob's angle at t: each detent eased in over 80 ms
    a=0.0
    for x in EV:
        if x['ev'][1]!=k or x['t']>t: continue
        a+=x['ev'][3]*DEG.get(k,10.0)*min((t-x['t'])/0.08,1.0)
    return a
KP={}
for k,(x,y,r) in KN.items():
    m=np.zeros((2*r,2*r),np.float32); cv2.circle(m,(r,r),r-3,1.0,-1); KP[k]=(P[y-r:y+r,x-r:x+r].copy(),cv2.GaussianBlur(m,(5,5),1.2)[...,None])
PADS=[(2070+c*159,69+r*159,139,138) for r in range(4) for c in range(4)]
def R(x0,y0,x1,y1): return (int(x0*1.38),int(y0*1.38),int((x1-x0)*1.38),int((y1-y0)*1.38))
BTN={0:R(150,393,212,428),1:R(221,393,283,428),2:R(292,393,354,428),3:R(364,393,426,428),4:R(435,393,497,428),5:R(507,393,569,428),
     6:R(50,450,154,505),7:R(175,450,279,505),8:R(300,450,404,505),9:R(425,450,529,505),
     10:R(600,450,704,505),11:R(750,450,854,505),12:R(900,450,1004,505),13:R(1050,450,1154,505),14:R(1200,450,1304,505),15:R(1350,450,1454,505),
     16:R(50,222,112,270),17:R(50,288,112,338),18:R(74,747,223,812),19:R(241,747,390,812),20:R(408,747,558,812),21:R(74,835,223,920),22:R(241,835,390,920),23:R(408,835,558,920)}
def leds(fr,L):
    glow=np.zeros_like(fr,dtype=np.float32)
    for k,(x,y,w,h) in enumerate(PADS):
        rgb=L['pad'][k]; lv=L['lvl'][k]
        if not rgb or lv<=0: continue
        col=np.array([rgb&255,(rgb>>8)&255,(rgb>>16)&255],np.float32)            # (BGR)
        a=min(1.0,0.35+0.9*lv)
        roi=fr[y+6:y+h-6,x+6:x+w-6].astype(np.float32); fr[y+6:y+h-6,x+6:x+w-6]=(roi*(1-a*0.8)+col*a*0.8).clip(0,255).astype(np.uint8)
        cv2.rectangle(glow,(x,y),(x+w,y+h),(col*a).tolist(),-1)
    for k,(x,y,w,h) in BTN.items():
        rgb=L['btn'][k]; lv=L['blvl'][k]
        if not rgb or lv<=0: continue
        col=np.array([rgb&255,(rgb>>8)&255,(rgb>>16)&255],np.float32); a=min(1.0,lv)
        roi=fr[y+4:y+h-4,x+4:x+w-4].astype(np.float32); fr[y+4:y+h-4,x+4:x+w-4]=(roi*(1-a*0.45)+col*a*0.45).clip(0,255).astype(np.uint8)
        cv2.rectangle(glow,(x,y),(x+w,y+h),(col*a*0.6).tolist(),-1)
    glow=cv2.GaussianBlur(glow,(0,0),22)
    return (fr.astype(np.float32)+glow*0.55).clip(0,255).astype(np.uint8)
for i in range(N):
    t=i/FPS; fr=P.copy()
    for k,(x,y,r) in KN.items():
        ang=kangle(k,t)
        if abs(ang)<0.01: continue
        patch,m=KP[k]; R=cv2.getRotationMatrix2D((r-0.5,r-0.5),-ang,1.0)
        rp=cv2.warpAffine(patch,R,(2*r,2*r),flags=cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE)
        roi=fr[y-r:y+r,x-r:x+r].astype(np.float32); fr[y-r:y+r,x-r:x+r]=(rp*m+roi*(1-m)).astype(np.uint8)
    s=cv2.imread('/tmp/vid5/v%04d.png'%i); s=cv2.resize(s,(SW,SH),interpolation=cv2.INTER_LINEAR)
    fr=leds(fr,json.load(open('/tmp/vid5/v%04d.leds.json'%i)))
    roi=fr[SY:SY+SH,SX:SX+SW].astype(np.float32); m=mask[...,None]; fr[SY:SY+SH,SX:SX+SW]=(s*m+roi*(1-m)).astype(np.uint8)
    yaw,pit,dist,look=cam(t)
    top=project(np.float32([[0,0,0],[PW,0,0],[PW,PH,0],[0,PH,0]]),yaw,pit,dist,look)
    TH=15.0/400.0                                    # 1.5 cm of a 40 cm wide VIBE FM
    bot=project(np.float32([[0,0,-TH],[PW,0,-TH],[PW,PH,-TH],[0,PH,-TH]]),yaw,pit,dist,look)
    out=bg.copy()
    sh=np.zeros((OH,OW),np.uint8); cv2.fillConvexPoly(sh,(bot+np.float32([0,26])).astype(np.int32),255); sh=cv2.GaussianBlur(sh,(0,0),28)
    out=(out*(1-0.75*sh[...,None]/255.0)).astype(np.uint8)                  # the shadow on the table
    for a,b in [(3,2),(2,1),(0,3),(1,0)]:                                    # the sides (front, right, left, back)
        poly=np.int32([top[a],top[b],bot[b],bot[a]])
        cv2.fillConvexPoly(out,poly,(44,41,38) if (a,b)==(3,2) else (30,28,27),lineType=cv2.LINE_AA)
        cv2.line(out,tuple(np.int32(top[a])),tuple(np.int32(top[b])),(70,66,62),2,cv2.LINE_AA)   # (the edge catches the light)
    Hm=cv2.getPerspectiveTransform(src,top)
    w=cv2.warpPerspective(fr,Hm,(OW,OH),flags=cv2.INTER_LINEAR)
    mk=cv2.warpPerspective(np.full((PH,PW),255,np.uint8),Hm,(OW,OH),flags=cv2.INTER_LINEAR)/255.0
    out=(w*mk[...,None]+out*(1-mk[...,None])).astype(np.uint8)
    im=Image.fromarray(cv2.cvtColor(out,cv2.COLOR_BGR2RGB)).convert('RGBA')
    ls=LOGO_S if t<44.0 else LOGO_S.copy()
    if t>=44.0: k=max(0.0,1.0-(t-44.0)/1.2); ls.putalpha(ls.getchannel('A').point(lambda v:int(v*k)))
    im.alpha_composite(ls,(28,22))                                           # the logo, all along (the big one takes over at the end)
    if t>=44.0:                                                              # the end: the logo, big, and who made it
        a=min((t-44.0)/1.2,1.0); ov=Image.new('RGBA',im.size,(0,0,0,0)); ov.alpha_composite(LOGO_B,((OW-LOGO_B.size[0])//2,40))
        d=ImageDraw.Draw(ov); x=(OW-TAGW)//2; y=40+LOGO_B.size[1]+18
        for txt,col in TAG: d.text((x,y),txt,font=FT,fill=col); x+=int(d.textlength(txt,font=FT))
        ov.putalpha(ov.getchannel('A').point(lambda v:int(v*a))); im.alpha_composite(ov)
    out=cv2.cvtColor(np.array(im.convert('RGB')),cv2.COLOR_RGB2BGR)
    cv2.imwrite('/tmp/v3d/f%04d.png'%i,out)
print('done')
