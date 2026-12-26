# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
# Turns that choose something step at 0.12 s or more: the take runs in frames, and under 0.07 s a step counts 3 or 8.
# THE MINUTE: the same five parts as ../empty (its seeds), from an empty groove to the drop in about a minute.
# cap(): a caption; bar(n): wait for bar n; hold(pad, from, to): in bars.
#   WORK=build/video-minute python3 ../empty/seeds.py && python3 take.py && python3 film.py   (WORK for all three)
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + '/../empty')
from kit import *
os.environ.setdefault('WORK', WORK)
BPM=124; BAR=240/BPM; CAP=[]
def cap(s,title,what): CAP.append((round(s.t,3),0,title,what))
def scroll(s,n,slow=.2):
    for _ in range(10): s.st.append({'t':s.t,'ev':[4,6,0,-1]}); s.t+=.02
    s.t+=.35; m=max(0,n-5); one=1 if m else 0; k=(m-one)//3; r=m-one-3*k
    for i in range(one+k): s.st.append({'t':s.t,'ev':[4,6,0,1]}); s.t+=.06   # (times as ../empty: the take runs in frames, 0.1 s can count as 0.067)
    s.t+=.15                                             # (over 0.07 s: the next ticks count one each)
    for i in range(r): s.st.append({'t':s.t,'ev':[4,6,0,1]}); s.t+=.12
    s.t+=.2
    for i in range(min(5,n)): s.st.append({'t':s.t,'ev':[4,6,0,1]}); s.t+=slow
    return s
def build():
    global CAP; CAP.clear(); s=S(); P=[0]; X=s.x; ENT=[0]
    def bar(n):
        T=P[0]+n*BAR
        if s.t>T+1e-6: print('LATE at bar',n,round(s.t-T,2),'s')
        s.t=max(s.t,T)
    def hold(p,b0,b1):
        s.st+=[{'t':P[0]+b0*BAR-.02,'ev':[1,p,1,.8]},{'t':P[0]+b1*BAR-.03,'ev':[1,p,0,0]}]
    s.files['x']=[0]; s.w(.7); cap(s,'A new, empty groove','Push DATA on NEW EMPTY GROOVE'); s.w(.3).b('PUSH',.7); s.b('F6',.5)
    cap(s,'Synthwave at 124','F6 STYLE · KNOB 1 tempo'); s.b('PUSH',.45); s.b('F6',.4).d(9,.12).w(.15).b('PUSH',.4); s.k(0,BPM-89,.03,d=.2); s.b('HOME',.35)
    cap(s,'Drums: Boom Kit, a beat of its own','F1 ADD · F6 SOUNDS · F4 GENERATE'); s.b('F1',.6).b('PUSH',.45); s.b('PUSH',.4).b('F6',.4).k(2,10,.12,d=.2); scroll(s,1,.3); s.w(.15).b('F6',.3).b('HOME',.3)
    s.b('F4',.5); X('a0'); s.k(0,-8,.03,d=.15)
    cap(s,'And play','PLAY'); s.w(.1); P[0]=s.t; s.b('PLAY',.3)
    bar(.2); cap(s,'A minor: Am, F, C, G','GROOVE › KEY, then a knob for each chord'); s.d(-1,.2).b('PUSH',.4).d(4,.12).w(.2).b('F1',.4).k(0,3,.15,d=.15).k(1,1,d=.15); X('a1')
    s.d(1,.12).w(.2).k(1,5,.12,d=.15).k(2,2,.15,d=.15).k(3,6,.12,d=.2); X('a2')
    def track(d,n,name,snd,vol,home=0):
        if home: s.b('HOME',.35)                         # (HOME on HOME opens SCOPES: only from another page)
        # d: DATA steps from where the ADD list was left (it keeps its place): BASS 8, CHORDS 11, ARP 24, LEAD 20
        cap(s,name.capitalize()+': '+snd,'F1 ADD · F6 SOUNDS · every sound plays as you turn'); s.b('F1',.5); s.d(d,.12).w(.2); s.b('PUSH',.45)
        s.b('PUSH',.4).b('F6',.4); scroll(s,n); s.w(.2); s.b('F6',.35).b('HOME',.35)
        cap(s,name.capitalize()+': a part that fits the chords','F4 GENERATE'); s.w(.3); ENT.append((s.t-P[0])/BAR); s.b('F4',.6)
        if vol: s.k(0,vol,.04,d=.2)
    track(8,22,'BASS','Neon Bass',6,1); X('b0')
    track(16,31,'ARPEGGIO','Synthwave Arp',20); X('d0')    # (the arp before the chords: the groove moves sooner)
    track(-13,47,'CHORDS','Juno Pad',8); X('c0')
    track(9,26,'LEAD','Miami Lead',-24); X('e0')
    cap(s,'Now play it live: the build-up','F3 LIVE · PAD 10 BUILD'); s.b('F3',.4); X('f0')
    b=int((s.t-P[0])/BAR+.15)+1; hold(9,b-.2,b-.05); DROP=b+4; s.t=P[0]+(DROP-.3)*BAR; X('f7')
    s.t=P[0]+DROP*BAR; cap(s,'Five tracks. About a minute.','')
    s.t=P[0]+(DROP+3.9)*BAR; X('h4'); s.t=P[0]+(DROP+4)*BAR-.02; s.b('STOP',.3); s.w(4.5)   # (four bars of the drop, then STOP on the bar)
    s.P=P[0]; s.STOP=DROP+4; s.ENT=ENT; s.DROP=DROP; return s
if __name__=='__main__':
    s=build(); s.files.pop('x',None); s.st.sort(key=lambda e:e['t'])
    if len(sys.argv)>1: print('length',round(s.t,1),'s, play at',round(s.P,1),'entries',[round(e,2) for e in s.ENT],'drop',s.DROP); sys.exit()
    json.dump({'wasm':WORK+'/overfall-seeds.wasm','seconds':s.t,'files':s.files,'steps':s.st},open(WORK+'/take.json','w'))
    subprocess.run(['node',HERE+'/rec.mjs',WORK+'/take.json',WORK+'/take','full'],check=True)
    json.dump(dict(P=s.P,bar=BAR,cap=CAP,ev=s.st,len=s.t,stop=s.STOP,ent=s.ENT,drop=s.DROP),open(WORK+'/take_meta.json','w'))
