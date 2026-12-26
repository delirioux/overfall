# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 delirioux
# GENERATE writes something new every time. For a take that can be played again, a copy of the firmware gets the numbers of the
# five parts in this video: the groove's, each part's, each track's FEEL. Nothing else changes; the repository stays as it is.
import shutil, subprocess, os
from kit import REPO, WORK
# ORDER: which part each GENERATE gets, in the order of the take (0 drums, 1 bass, 2 chords, 3 arp, 4 lead), e.g. ORDER=0,1,3,2,4
ORDER=', '.join(os.environ.get('ORDER','0,1,2,3,4').split(','))
D=WORK+'/seeds'; shutil.rmtree(D,ignore_errors=True)
shutil.copytree(REPO,D,ignore=shutil.ignore_patterns('build','video'),symlinks=True)
f=D+'/overfall/overfall.c'; s=open(f,encoding='utf-8').read()
def r(a,b):
    global s
    assert s.count(a)==1,a; s=s.replace(a,b)
r('static int cy_differs(',("""static int rec_n;
static const uint32_t REC_S[5] = { 0xb2dcc952u, 0x18de8beau, 0xa3b9f8d0u, 0x548be148u, 0xc70ff470u };
static const uint32_t REC_F[5][F_COUNT] = { { 0x3f13f683u, 0x3f0a9bdfu, 0x3ed20fdfu, 0x3f163a2du, 0x3f116115u, 0x3ee3c669u, 0x3ecddea0u }, { 0x3f1fce18u, 0x3f17d4cbu, 0x3e6f1b6bu, 0x3f02e67du, 0x3f11017du, 0x3f050ce2u, 0x3edaadb9u }, { 0x3f0bcee1u, 0x3f1d5339u, 0x3e9c6056u, 0x3f274872u, 0x3f2ab56au, 0x3eb1a984u, 0x3ee67b00u }, { 0x3efc073fu, 0x3f0298edu, 0x3e855d34u, 0x3f2d3546u, 0x3f1c2cfcu, 0x3edd5a5bu, 0x3ef25a1eu }, { 0x3f0031f1u, 0x3ee6c9afu, 0x3e7f5e7bu, 0x3f0fdd32u, 0x3f270314u, 0x3ef890c8u, 0x3eb89942u } };
static const int REC_O[5] = { %s };
static void rec_take(of_layer *ly) { if (rec_n >= 5) return; S.seed = 0x0588d31eu; ly->seed = REC_S[REC_O[rec_n]]; memcpy(ly->feel, REC_F[REC_O[rec_n]], sizeof ly->feel); rec_n++; }
static int cy_differs(""") % ORDER)
r("if (all) { gen_layer(li); band_fit_all(); }","if (all) { rec_take(ly); if (busy <= 10) ly->feel[F_DENSITY] = busy * 0.1f; gen_layer(li); band_fit_all(); }")
open(f,'w',encoding='utf-8').write(s)
subprocess.run(['sh','tools/build.sh','--no-check'],cwd=D,check=True); shutil.copy(D+'/build/overfall.wasm',WORK+'/overfall-seeds.wasm')
