# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
# THE PERFORMANCE: from an empty groove to five tracks, bar by bar. Change the bars or the waits for another version:
# the notes stay the same (seeds.py). cap(): a caption; bar(n): wait for bar n; hold(pad, from, to): in bars.
#   python3 seeds.py && python3 take.py && python3 film.py
from kit import *
BPM=112; BAR=240/BPM; CAP=[]
def cap(s,title,what): CAP.append((round(s.t,3),0,title,what))
def scroll(s,n,slow=.5):
    for _ in range(10): s.st.append({'t':s.t,'ev':[4,6,0,-1]}); s.t+=.02
    s.t+=.5; m=max(0,n-5); one=1 if m else 0; k=(m-one)//3; r=m-one-3*k
    for i in range(one+k): s.st.append({'t':s.t,'ev':[4,6,0,1]}); s.t+=.06
    s.t+=.1
    for i in range(r): s.st.append({'t':s.t,'ev':[4,6,0,1]}); s.t+=.12
    s.t+=.3
    for i in range(min(5,n)): s.st.append({'t':s.t,'ev':[4,6,0,1]}); s.t+=slow
    return s
def build():
    global CAP; CAP.clear(); s=S(); P=[0]; X=s.x
    def bar(n):
        T=P[0]+n*BAR
        if s.t>T+1e-6: print('LATE at bar',n,round(s.t-T,2),'s')
        s.t=max(s.t,T)
    def hold(p,b0,b1):
        s.st+=[{'t':P[0]+b0*BAR-.02,'ev':[1,p,1,.8]},{'t':P[0]+b1*BAR-.03,'ev':[1,p,0,0]}]
    s.files['x']=[0]; s.w(4.4); cap(s,'A new, empty groove','Push DATA on NEW EMPTY GROOVE'); s.w(.9).b('PUSH',1.8); s.b('F6',1.6)
    cap(s,'Pick a style: Synthwave','Push DATA · F6 STYLE · turn DATA, push'); s.b('PUSH',1.0); s.b('F6',.8).d(9,.22).w(.3).b('PUSH',.9)
    cap(s,'Tempo: 112','Turn KNOB 1'); s.k(0,BPM-89,.07).w(.5); s.b('HOME',.8)
    cap(s,'Add the drums','F1 ADD · push DATA on DRUMS'); s.b('F1',1.5).b('PUSH',1.0)
    cap(s,'Pick a kit: Boom Kit','Push DATA · F6 SOUNDS · knob 3: only Synthwave'); s.b('PUSH',.9).b('F6',.8).k(2,10,.08,d=.4); scroll(s,1); s.w(.5).b('F6',.6).b('HOME',.6)
    cap(s,'Let it write a beat','F4 GENERATE'); s.w(.5).b('F4',1.0); X('a0'); s.k(0,-8,.06,d=.5)
    cap(s,'And play','PLAY'); s.w(.3); P[0]=s.t; s.b('PLAY',.5)
    bar(1.5); cap(s,'The key: A minor','GROOVE track › KEY · F1 FREE off · knobs 1 + 2'); s.d(-1,.4).b('PUSH',.7).d(4,.3).w(.4).b('F1',.8).k(0,3,.4).k(1,1).w(.6); X('a1')
    bar(5.6); cap(s,'Four chords: Am, F, C, G','CHORDS page · a knob for each chord'); s.d(1).w(.5).k(1,5,.24,d=.4).k(2,2,.35,d=.4).k(3,6,.24,d=.6); X('a2')
    def track(d,n,name,snd,genbar,vol):
        cap(s,'Add a track: '+name,'F1 ADD · turn DATA, push'); s.b('F1',.9); s.d(d,.13).w(.4); s.b('PUSH',.9)
        cap(s,'Find its sound: '+snd,'Push DATA · F6 SOUNDS · every sound plays as you turn'); s.b('PUSH',.8).b('F6',.7); scroll(s,n); s.w(.4); s.b('F6',.5).b('HOME',.5)
        bar(genbar-.6); cap(s,name.capitalize()+': a part that fits the chords','F4 GENERATE · KNOB 1 volume'); bar(genbar-.12); s.b('F4',.9); 
        if vol: s.k(0,vol,.08)
    bar(9); s.b('HOME',.6); track(8,22,'BASS','Neon Bass',16,6); X('b0')
    bar(17.7); cap(s,'Bass filter: cutoff','K1 SOUND · turn DATA to FILTER · KNOB 1'); s.b('K1',.9).d(2,.5).w(.4); X('b1'); s.k(0,-30,.06,d=.5); X('b2')
    cap(s,'Bass filter: add resonance, then open it','KNOB 2, then KNOB 1'); s.k(1,14,.09,d=.3); s.k(0,46,.13); X('b3'); s.k(1,-10,.06,d=.3); bar(24.4); s.b('HOME',.7)
    track(3,48,'CHORDS','Juno Pad',32,8); X('c0')
    bar(33.6); cap(s,'Chords filter: close it, then wide open','K1 SOUND · FILTER · KNOB 1'); s.b('K1',.8).d(2,.45).w(.3); s.k(0,-34,.05,d=.4); X('c1'); s.k(0,48,.12); X('c2')
    bar(38.6); cap(s,'Put a chorus pedal on it','K5 FX · F1 ADD · CHORUS · KNOB 1 MIX'); s.b('K5',.8).b('F1',1.0).d(3,.35).w(.3).b('PUSH',.9); X('c3'); s.k(0,45,.05,d=.4); X('c4')
    bar(42); cap(s,'Chop it up: the trance gate','K4 ARP/GATE'); s.b('K4',.8); X('g0'); s.gate(X,bar)
    bar(47.4); s.b('HOME',.4)
    track(13,31,'ARPEGGIO','Synthwave Arp',54.0,20); X('d0')
    bar(55.7); cap(s,'Arp filter: the long sweep','K1 SOUND · FILTER · KNOBS 1 + 2'); s.b('K1',.8).d(2,.45).w(.3).k(1,12,.06,d=.3); s.k(0,-36,.05,d=.4); X('d1'); s.k(0,62,.13); X('d2')
    bar(62.6); cap(s,'Echoes: a delay pedal, dotted eighths','K5 FX · F1 ADD · DELAY · KNOB 1 MIX'); s.b('K5',.8).b('F1',.8).d(13,.15).w(.3).b('PUSH',.8); X('d3'); s.k(0,32,.06,d=.5); X('d4'); bar(67); s.b('HOME',.6)
    track(-4,29,'LEAD','Miami Lead',74,-24); X('e0')
    bar(76); cap(s,'Lead pedals: drive','K5 FX · F1 ADD · DRIVE · KNOB 1 MIX'); s.b('K5',.8).b('F1',.8).d(1).w(.4).b('PUSH',.7); s.k(0,22,.06,d=.4); X('e1')
    cap(s,'Lead pedals: and a delay behind it','F1 ADD · DELAY · KNOB 1 MIX'); s.b('F1',.7).d(13,.12).w(.3).b('PUSH',.6).k(0,28,.06,d=.4); X('e2'); bar(81.4); s.b('HOME',.8)
    cap(s,'Now play it live','F3 LIVE · hold a pad, it lasts as long as you hold'); s.b('F3',.6); X('f0')
    s.t=P[0]+83.3*BAR; cap(s,'Fill: a drum roll','Hold PAD 1'); hold(0,83.5,84); s.t=P[0]+83.8*BAR; X('f1')
    s.t=P[0]+85.3*BAR; cap(s,'Fill: the toms','Hold PAD 2'); hold(1,85.5,86); s.t=P[0]+85.8*BAR; X('f2')
    s.t=P[0]+87.4*BAR; cap(s,'Drop the drums and bass, let them back in','Hold PAD 7'); hold(6,88,90); s.t=P[0]+89*BAR; X('f3')
    s.t=P[0]+91*BAR; cap(s,'Stutter: 1/4, 1/8, 1/16, 1/32','Hold PADS 13, 14, 15, 16'); hold(12,91.5,92); hold(13,93.5,94)
    for p,a,b in ((12,95,95.25),(13,95.25,95.5),(14,95.5,95.75),(15,95.75,96)): hold(p,a,b)
    s.t=P[0]+93.8*BAR; X('f4'); s.t=P[0]+95.6*BAR; X('f5')
    s.t=P[0]+97*BAR; cap(s,'Sweep: the whole band through a filter','PAD 11'); hold(10,97.8,98.1); s.t=P[0]+98.5*BAR; X('f6')
    s.t=P[0]+99.2*BAR; cap(s,'The build-up','PAD 10 BUILD'); hold(9,99.8,99.95); s.t=P[0]+103.7*BAR; X('f7')
    s.t=P[0]+104*BAR; cap(s,'Five tracks. One take.',''); bar(104.5); s.b('HOME',.5); X('h0'); bar(107); s.b('HOME',.3); s.b('HOME',.3); X('h1'); bar(110); s.b('HOME',.3); X('h2')
    bar(112); s.b('HOME',.35).b('RET',.35).b('F3',.3); s.t=P[0]+113*BAR; hold(14,113.5,114); hold(0,114.5,115) if 0 else None
    for p,a,b in ((12,115,115.25),(13,115.25,115.5),(14,115.5,115.75),(15,115.75,116)): hold(p,a,b)
    s.t=P[0]+115.4*BAR; X('h3'); s.t=P[0]+119*BAR; cap(s,'Tape stop','Hold PAD 12'); hold(11,119,120); s.t=P[0]+119.8*BAR; X('h4'); s.t=P[0]+119.95*BAR; s.b('STOP',.3); s.w(8.5)
    s.P=P[0]; s.STOP=120; return s
def gate(s,X,bar):
    s.b('F2',.6); X('g1'); bar(46.4); cap(s,'And off again','F2 GATE'); s.b('F2',.4); X('g2')
S.gate=gate
if __name__=='__main__':
    s=build(); s.files.pop('x',None); s.st.sort(key=lambda e:e['t'])
    json.dump({'wasm':WORK+'/overfall-seeds.wasm','seconds':s.t,'files':s.files,'steps':s.st},open(WORK+'/take.json','w'))
    subprocess.run(['node',HERE+'/rec.mjs',WORK+'/take.json',WORK+'/take','full'],check=True)
    json.dump(dict(P=s.P,bar=BAR,cap=CAP,ev=s.st,len=s.t,stop=s.STOP),open(WORK+'/take_meta.json','w'))
