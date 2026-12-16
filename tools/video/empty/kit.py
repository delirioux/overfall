# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
# The hands: keys, pads and knobs on a time line. WORK: where everything is kept (build/video)
import json, subprocess, sys, numpy as np, os, glob
from PIL import Image
B=dict(F1=0,F2=1,F3=2,F4=3,F5=4,F6=5,SHIFT=6,K1=10,K2=11,K3=12,K4=13,K5=14,K6=15,RET=16,HOME=17,REC=21,STOP=22,PLAY=23,PUSH=24)
class S:
    def __init__(s,files=None): s.t=0; s.st=[]; s.n=0; s.files={'power':[0],'xmas':[1],'theme':[0],**(files or {})}
    def w(s,d): s.t+=d; return s
    def b(s,n,d=.5): i=B[n]; s.st+=[{'t':s.t,'ev':[3,i,1,0]},{'t':s.t+.08,'ev':[3,i,0,0]}]; s.t+=d; return s
    def k(s,i,n,dt=.06,v=1,d=.3):
        for _ in range(abs(n)): s.st.append({'t':s.t,'ev':[4,i,0,v if n>0 else -v]}); s.t+=dt
        s.t+=d; return s
    def d(s,n,dt=.12): return s.k(6,n,dt)
    def pad(s,p,d=.4): s.st+=[{'t':s.t,'ev':[1,p,1,.8]},{'t':s.t+.1,'ev':[1,p,0,0]}]; s.t+=d; return s
    def x(s,n=None): s.n+=1; s.st.append({'t':s.t,'shot':n or '%02d'%s.n}); s.t+=.05; return s
def rgb(raw):
    p=np.frombuffer(raw,np.uint16).reshape(320,480); return np.stack([(p>>11)<<3,((p>>5)&63)<<2,(p&31)<<3],-1).astype(np.uint8)
HERE=os.path.dirname(os.path.abspath(__file__)); REPO=os.path.abspath(HERE+'/../../..'); WORK=os.environ.get('WORK',REPO+'/build/video'); os.makedirs(WORK,exist_ok=True)
