# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
# THE PERFORMANCE of "A long way from home": 60 BPM, D minor, eleven tracks, bar by bar (as in ../empty/take.py).
#   sh tools/build.sh && python3 tools/video/scifi/take.py && python3 tools/video/scifi/film.py
# The same firmware plays the same notes each time; another wait before a GENERATE, or another firmware, writes new ones.
import os, sys; sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'empty')); from kit import *
BPM=60; BAR=240/BPM; CAP=[]
def cap(s,title,what): CAP.append((round(s.t,3),0,title,what))
VV=dict(dro=20,sub=2,pad=14,bra=-16,bo=40,stri=-4,arp=-8,org=-30,lead=-15,rain=10,thu=26,bell=-28)
def build(V):
    CAP.clear(); s=S(); P=[0]; X=s.x; s.ent=[]
    def bar(n):
        T=P[0]+n*BAR
        if s.t>T+1e-6: print('LATE at bar',n,round((s.t-T)/BAR,2),'bars')
        s.t=max(s.t,T)
    def top(n):
        for _ in range(10): s.st.append({'t':s.t,'ev':[4,6,0,-1]}); s.t+=.02
        s.t+=.3; m=max(0,n-4); one=1 if m else 0; k=(m-one)//3; r=m-one-3*k
        for i in range(one+k): s.st.append({'t':s.t,'ev':[4,6,0,1]}); s.t+=.055
        s.t+=.1
        for i in range(r): s.st.append({'t':s.t,'ev':[4,6,0,1]}); s.t+=.1
        if n==0: s.st+=[{'t':s.t,'ev':[4,6,0,1]},{'t':s.t+.5,'ev':[4,6,0,-1]}]; s.t+=.8
        for i in range(min(4,n)): s.st.append({'t':s.t,'ev':[4,6,0,1]}); s.t+=.3
    pos=[0]
    def add(n,name,what,g,vol,snd=None,sty=0,rev=0):
        cap(s,name,what); s.b('F1',.5); d=n-pos[0]; pos[0]=n; s.d(d,.09 if abs(d)<12 else .075).w(.2); s.b('PUSH',.4)
        if snd is not None:
            s.b('PUSH',.35).b('F6',.35)
            if sty: s.k(2,sty,.02,d=.15)
            top(snd); s.w(.3).b('F6',.3).b('HOME',.3)
        if g is not None: bar(g-.03)
        s.b('F4',.35); s.ent.append(round(s.t,2)); s.k(0,vol,.03,d=.05) if vol else None
        if rev: s.k(2,rev,.03,d=.05)
    s.w(6.0); cap(s,'An empty groove','Space is mostly that'); s.b('PUSH',.9).b('F6',.9); cap(s,'Style: Sci-Fi · 60 BPM','F6 STYLE · KNOB 1'); s.b('PUSH',.5).b('F6',.4).d(27,.08).w(.3).b('PUSH',.4).k(0,-29,.04).w(.3).b('HOME',.3)
    add(29,'A cold drone','F1 ADD · F6 SOUNDS · F4 GENERATE',None,V['dro'],5,28,20); P[0]=s.t; s.ent[0]=s.t; s.b('PLAY',.4); X('a')
    bar(.6); cap(s,'D minor, chords in ninths','GROOVE › KEY, CHORDS'); s.d(-1).b('PUSH',.5).d(4,.18).b('F1',.5).k(0,-4,.2).k(1,1).k(3,2,.3).w(.4); X('b'); s.d(1,.5).k(1,5,.16,d=.3).k(2,3,.2,d=.3).k(3,4,.2).w(.6); X('c'); s.b('HOME',.3)
    add(9,'Gravity: a sub bass','F1 ADD · F4 GENERATE',5,V['sub']); X('d')
    add(12,'Dark glass','A pad, long chords underneath',8,V['pad'],2,0,20); X('e')
    add(11,'Slow brass','CS Brass, swelling on the chords',11,V['bra'],0,-18,24); X('f')
    bar(11.7); cap(s,'Let the light in','K1 SOUND › FILTER · KNOB 1'); s.b('K1',.5).d(2,.3).k(0,-V['bo'],.03).w(.2); X('g'); s.k(0,V['bo'],.23); X('g2'); bar(15.2); s.b('HOME',.3)
    add(13,'Strings on tape','Wide and worn',17,V['stri'],None,0,20); X('h')
    add(24,'Signals, far off','An arpeggio, half lost',20,V['arp'],31,0,24); X('i')
    bar(20.5); cap(s,'Echoes from the far side','K5 FX · F1 ADD · DELAY'); s.b('K5',.5).b('F1',.5).d(13,.1).b('PUSH',.4).k(0,45,.04).k(2,20,.04); X('j'); bar(22.3); s.b('HOME',.3)
    add(14,'The organ','Quiet, but it fills the hall',24,V['org'],None,0,30); X('k')
    add(20,'A voice in the dark','Soft Lead: glides, with vibrato',27,V['lead'],1,0,26); X('l')
    bar(27.5); cap(s,'It takes years to arrive','K5 FX · F1 ADD · DELAY'); s.b('K5',.5).b('F1',.5).d(13,.1).b('PUSH',.4).k(0,34,.04).k(2,18,.04); X('m'); bar(29.2); s.b('HOME',.3)
    add(31,'Rain, on some planet','F1 ADD · RAIN',31,V['rain']); X('n')
    add(34,'A storm below','F1 ADD · ROLLING THUNDER',33,V['thu']); X('o')
    add(26,'Stars','F1 ADD · BELL MELODY',35,V['bell'],None,0,30); X('p')
    bar(36); cap(s,'',''); s.d(-7,.12).w(.2).b('K1',.4).d(2,.3).k(0,-18,.05).k(0,30,.22); X('q'); bar(39); s.b('HOME',.3).b('HOME',.3).b('HOME',.3); X('r')
    bar(42); s.b('HOME',.3).b('HOME',.3).b('RET',.3); s.d(-12,.08).w(.2); X('s'); bar(43.4); cap(s,'And let go','GROOVE › KNOB 1 MASTER'); s.k(0,-78,.24); X('t'); bar(48.6); s.b('STOP',.3); s.w(9); s.P=P[0]; s.STOP=48.6; return s
if __name__=='__main__':
    s=build(VV); s.st.sort(key=lambda e:e['t'])
    json.dump({'wasm':REPO+'/build/overfall.wasm','seconds':s.t,'files':s.files,'steps':s.st},open(WORK+'/scifi.json','w'))
    subprocess.run(['node',HERE+'/rec.mjs',WORK+'/scifi.json',WORK+'/scifi','full'],check=True)
    json.dump(dict(P=s.P,bar=BAR,cap=CAP,ev=s.st,len=s.t,stop=s.STOP,ent=s.ent),open(WORK+'/scifi_meta.json','w'))
