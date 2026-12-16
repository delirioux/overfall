# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
# THE PERFORMANCE of "How hard can it go?": 180 BPM, F# Phrygian, bar by bar (as in ../empty/take.py).
#   sh tools/build.sh && python3 tools/video/hard/take.py && python3 tools/video/hard/film.py
# The same firmware plays the same notes each time; another wait before a GENERATE, or another firmware, writes new ones.
import os, sys; sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'empty')); from kit import *
BPM=180; BAR=240/BPM; CAP=[]
def cap(s,title,what): CAP.append((round(s.t,3),0,title,what))
def build(V):
    CAP.clear(); s=S(); P=[0]; X=s.x
    def bar(n):
        T=P[0]+n*BAR
        if s.t>T+1e-6: print('LATE at bar',n,round((s.t-T)/BAR,2),'bars')
        s.t=max(s.t,T)
    def hold(p,b0,b1): s.st+=[{'t':P[0]+b0*BAR-.02,'ev':[1,p,1,.8]},{'t':P[0]+b1*BAR-.03,'ev':[1,p,0,0]}]
    def top(s,n,slow=.3):
        for _ in range(8): s.st.append({'t':s.t,'ev':[4,6,0,-1]}); s.t+=.02
        s.t+=.35
        for i in range(n): s.st.append({'t':s.t,'ev':[4,6,0,1]}); s.t+=slow
    s.w(3.9); cap(s,'An empty groove','It is about to get ugly'); s.w(.3).b('PUSH',.7).b('F6',.6); cap(s,'Style: Oldskool','F6 STYLE'); s.b('PUSH',.4).b('F6',.35).d(7,.11).w(.2).b('PUSH',.35)
    cap(s,'Tempo: 180','KNOB 1. Yes, really'); s.k(0,BPM-89,.016).w(.45); s.b('HOME',.3)
    cap(s,'Drums: Techno Kit','F1 ADD · F6 SOUNDS'); s.b('F1',.6).b('PUSH',.4).b('PUSH',.35).b('F6',.3); top(s,5,.16); s.w(.2).b('F6',.3)
    cap(s,'Four on the floor','K6 SEQ › GENERATE · ALL BARS · BEAT: FOUR · F1'); s.b('K6',.4).d(1,.3).k(0,V['all'],.2).k(3,-2,.25).w(.2); X('a0'); s.b('F1',.6); X('a1')
    P[0]=s.t; s.b('PLAY',.2); bar(1.5); cap(s,'A longer, harder kick','K1 SOUND › KICK · DECAY, PUNCH'); s.b('K1',.35).d(1,.4); X('b0'); s.k(1,V['dec'],.05,d=.1); s.k(2,V['pun'],.05); X('b1')
    bar(4); cap(s,'Now hurt it: fuzz','K5 FX · F1 ADD · FUZZ · MIX, GAIN, LEVEL'); s.b('K5',.35).b('F1',.4).d(2,.2).b('PUSH',.35); X('b2'); s.k(0,V['fz'],.035,d=.1).k(1,V['fg'],.035,d=.1).k(2,V['ft'],.03,d=.1).k(3,V['fl'],.03); X('b3'); bar(9); s.b('HOME',.2)
    cap(s,'The darkest scale in the box: F# Phrygian','GROOVE › KEY · F1 FREE off · KNOB 2'); s.k(0,V['vd'],.02,d=.05) if V['vd'] else None; s.d(-1,.15).b('PUSH',.3).d(4,.1).b('F1',.25).k(1,6,.17); X('c0')
    cap(s,'Chords: F#m, G, F#m, Em','The G sits a half step up: pure menace'); s.d(1,.3).k(1,1,.25).k(3,6,.12).w(.3); X('c1'); s.b('HOME',.2)
    def track(d,n,name,snd,genbar,vol,mood=False):
        cap(s,name+': '+snd,'F1 ADD · F6 SOUNDS · KNOB 1 MOOD: HARD'); s.b('F1',.3).d(d,.1).w(.1).b('PUSH',.3).b('PUSH',.3).b('F6',.3)
        if mood: s.k(0,6,.12,d=.15)
        top(s,n,.2 if n<6 else .13); s.w(.15).b('F6',.25).b('HOME',.2); bar(genbar-.12); s.b('F4',.3); s.k(0,vol,.02,d=.05) if vol else None
    track(8,4,'Bass','Hard Bass Growl',20,V['vb'],True); X('d0')
    bar(21); cap(s,'Let it growl: filter and resonance','K1 SOUND › FILTER · KNOBS 1 + 2'); s.b('K1',.3); s.d(2,.15); X('d2'); s.k(0,-30,.012,d=.05).k(1,V['br'],.02,d=.05); s.k(0,V['bo'],.055); X('d3')
    bar(24.6); cap(s,'And fuzz on top','K5 FX · F1 ADD · FUZZ'); s.b('K5',.25).b('F1',.3).d(2,.15).b('PUSH',.25).k(0,V['bf'],.02); X('d4'); bar(26.6); s.b('HOME',.15)
    track(3,7,'Stabs','Hard Keys Saw',32,V['vc']); X('e0')
    bar(33); cap(s,'Chop them up: the gate','K4 ARP/GATE · F2 GATE'); s.b('K4',.4).b('F2',.5); X('e1'); bar(35); s.b('HOME',.15)
    track(9,4,'Lead','Hard Melody Sync',40,V['vl']); X('f0')
    bar(40.7); cap(s,'Drive and echoes','K5 FX · DRIVE, DELAY'); s.b('K5',.25).b('F1',.25).d(1).b('PUSH',.25).k(0,V['ld'],.02,d=.05).b('F1',.25).d(13,.085).b('PUSH',.25).k(0,24,.02,d=.1); X('f1'); s.b('HOME',.12); cap(s,'Last chance to leave','F3 LIVE · PAD 10 BUILD'); s.b('F3',.15); X('g0')
    B=52; hold(9,B-4.3,B-4.1); s.t=P[0]+(B-.4)*BAR; X('g1')
    s.t=P[0]+B*BAR; cap(s,'No mercy.',''); bar(B+.5); s.b('HOME',.25); bar(B+4); s.b('HOME',.15).b('HOME',.15); X('h0'); bar(B+6.6); s.b('HOME',.15).b('HOME',.15).b('RET',.15).b('F3',.15); X('h1')
    for p,x,y in ((12,7,7.25),(13,7.25,7.5),(14,7.5,7.75),(15,7.75,8),(6,11,12),(0,13.5,14),(13,14.5,15),(6,15,15.5),(14,15.5,15.75),(15,15.75,16),(12,18,18.5),(13,18.5,19),(14,19,19.5),(15,19.5,20)): hold(p,B+x,B+y)
    s.t=P[0]+(B+7.6)*BAR; X('h2'); s.t=P[0]+(B+20)*BAR-.03; s.b('STOP',.3); s.w(7); s.P=P[0]; s.STOP=B+20; return s
VV=dict(all=1,dec=4,pun=15,fz=45,fg=25,ft=10,fl=30,vd=-4,vb=9,br=26,bo=44,bf=40,vc=22,vl=-2,ld=30)
if __name__=='__main__':
    s=build(VV); s.st.sort(key=lambda e:e['t'])
    json.dump({'wasm':REPO+'/build/overfall.wasm','seconds':s.t,'files':s.files,'steps':s.st},open(WORK+'/hard.json','w'))
    subprocess.run(['node',HERE+'/rec.mjs',WORK+'/hard.json',WORK+'/hard','full'],check=True)
    json.dump(dict(P=s.P,bar=BAR,cap=CAP,ev=s.st,len=s.t,stop=s.STOP),open(WORK+'/hard_meta.json','w'))
