// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 delirioux
// textures of space. gcc -O3 -march=native -ffast-math -fopenmp
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
static inline uint32_t hh(int x,int y,int z,uint32_t s){uint32_t h=x*374761393u+y*668265263u+z*2147483647u*0+z*1274126177u+s*2246822519u;h=(h^(h>>13))*1274126177u;return h^(h>>16);}
static inline float g(int x,int y,int z,uint32_t s){return (hh(x,y,z,s)&0xffff)/65535.f;}
static inline float sm(float t){return t*t*t*(t*(t*6-15)+10);}
static float n3(float x,float y,float z,uint32_t s){int i=floorf(x),j=floorf(y),k=floorf(z);float a=sm(x-i),b=sm(y-j),c=sm(z-k);
#define L(p,q,t) ((p)+((q)-(p))*(t))
 float r0=L(L(g(i,j,k,s),g(i+1,j,k,s),a),L(g(i,j+1,k,s),g(i+1,j+1,k,s),a),b),r1=L(L(g(i,j,k+1,s),g(i+1,j,k+1,s),a),L(g(i,j+1,k+1,s),g(i+1,j+1,k+1,s),a),b);return L(r0,r1,c);}
static float fb(float x,float y,float z,int o,uint32_t s){float a=.5f,v=0,n=0;for(int i=0;i<o;i++){v+=a*n3(x,y,z,s+i);n+=a;a*=.5f;x=x*2.03f+7.1f;y=y*2.01f+3.3f;z=z*2.02f+1.7f;}return v/n;}
static void wr(const char*f,float*p,size_t n){FILE*o=fopen(f,"wb");fwrite(p,4,n,o);fclose(o);}
int main(int ac,char**av){if(ac<2||chdir(av[1]))return 1;
 // three nebulae: gas a, gas b, dust (3 channels of density)
 int W=2560,H=1440; float*p=malloc(W*H*12);
 for(int k=0;k<3;k++){uint32_t s=11+k*97;
#pragma omp parallel for schedule(dynamic,16)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){float u=x/520.f,v=y/520.f;
   float qx=fb(u,v,k*3.1f,5,s),qy=fb(u+5.2f,v+1.3f,k*3.1f,5,s+9),rx=fb(u+3.2f*qx,v+3.2f*qy,2.f,6,s+20),ry=fb(u+3.2f*qx+8.3f,v+3.2f*qy+2.8f,2.f,6,s+31);
   float a=fb(u+2.6f*rx,v+2.6f*ry,0.f,8,s+40),b=fb(u*.8f+2.f*ry+4.f,v*.8f+2.f*rx,1.f,8,s+50);
   float rg=1-fabsf(2*fb(u*1.3f+1.6f*qx,v*1.3f+1.6f*qy,4.f,8,s+60)-1);
   float big=fb(u*.45f,v*.45f,9.f,3,s+70); float m=fminf(1,fmaxf(0,(big-.36f)*3.4f));
   float*o=p+(y*W+x)*3; o[0]=powf(fmaxf(0,(a-.40f)*2.6f),1.7f)*m; o[1]=powf(fmaxf(0,(b-.42f)*2.6f),1.8f)*m; o[2]=powf(rg,5)*m;}
  char f[64];sprintf(f,"neb%d.f32",k);wr(f,p,(size_t)W*H*3);}
 // planets, equirectangular 2048 x 1024, seamless (noise on the sphere): 0 a giant with bands, 1 an ocean world (land, cloud, height)
 int PW=4096,PH=2048; float*q=malloc(PW*PH*12);
#pragma omp parallel for schedule(dynamic,16)
 for(int y=0;y<PH;y++)for(int x=0;x<PW;x++){float la=(y+.5f)/PH*M_PI,lo=x/(float)PW*2*M_PI,X=sinf(la)*cosf(lo),Y=sinf(la)*sinf(lo),Z=cosf(la);
  float w=fb(X*3,Y*3,Z*7,6,5)-.5f,t=fb(X*9+w*3,Y*9,Z*26+w*2,6,17); float*o=q+(y*PW+x)*3; o[0]=fb(.5f,.5f,Z*7.f+w*1.1f,5,33); o[1]=t; o[2]=fb(X*4,Y*4,Z*30+w*5,5,51);}
 wr("giant.f32",q,(size_t)PW*PH*3);
#pragma omp parallel for schedule(dynamic,16)
 for(int y=0;y<PH;y++)for(int x=0;x<PW;x++){float la=(y+.5f)/PH*M_PI,lo=x/(float)PW*2*M_PI,X=sinf(la)*cosf(lo),Y=sinf(la)*sinf(lo),Z=cosf(la);
  float a=fb(X*1.7f,Y*1.7f,Z*1.7f,10,71),w1=fb(X*2,Y*2,Z*3,5,81),w2=fb(X*2+4,Y*2,Z*3,5,91),c=fb(X*3.2f+2.4f*w1,Y*3.2f+2.4f*w2,Z*5+1.5f*w1,10,101); float*o=q+(y*PW+x)*3;o[0]=a;o[1]=c;o[2]=fb(X*34,Y*34,Z*34,5,111);}
 wr("ocean.f32",q,(size_t)PW*PH*3);
 // a galaxy from above, 1600 x 1600: light, dust lanes, young clusters
 int G=1600;
#pragma omp parallel for schedule(dynamic,16)
 for(int y=0;y<G;y++)for(int x=0;x<G;x++){float X=(x-G/2)/(G/2.f),Y=(y-G/2)/(G/2.f),r=sqrtf(X*X+Y*Y)+1e-4f,th=atan2f(Y,X); float n=fb(X*5,Y*5,1,6,7)-.5f;
  float ph=2*(th-2.9f*logf(r+.06f))+n*2.4f,arm=powf(.5f+.5f*cosf(ph),2.2f),du=powf(.5f+.5f*cosf(ph+1.0f),5); float f=fb(X*16,Y*16,3,6,27); float disk=expf(-r*3.2f)*(r<1?powf(1-r,.6f):0);
  float*o=p+(y*G+x)*3;o[0]=disk*(.25f+1.5f*arm*(.45f+f))*1.5f+expf(-r*r*130)*1.5f+expf(-r*13)*.9f;o[1]=du*(.4f+f)*disk*2.2f;o[2]=arm*powf(f,6)*disk*34;}
 wr("gal.f32",p,(size_t)G*G*3);
 // a black hole: light bent as around a Schwarzschild mass; where each ray meets the disk (twice at most), and if it falls in
 int BW=1920,BH=1080; float*b=malloc((size_t)BW*BH*28);
#pragma omp parallel for schedule(dynamic,8)
 for(int y=0;y<BH;y++)for(int x=0;x<BW;x++){float inc=8.f*M_PI/180,D=30; float cx=D*cosf(inc),cz=D*sinf(inc);
  float fx=-cosf(inc),fz=-sinf(inc),ux=-sinf(inc),uz=cosf(inc); float a=(x-BW/2)/(float)BW*1.02f,c=-(y-BH/2)/(float)BW*1.02f;
  float vx=fx+ux*c,vy=a,vz=fz+uz*c,n=1/sqrtf(vx*vx+vy*vy+vz*vz);vx*=n;vy*=n;vz*=n; float X=cx,Y=0,Z=cz; float hx=Y*vz-Z*vy,hy=Z*vx-X*vz,hz=X*vy-Y*vx,h2=hx*hx+hy*hy+hz*hz;
  float*o=b+((size_t)y*BW+x)*7; o[0]=o[1]=o[2]=o[3]=0;o[4]=0;o[5]=a;o[6]=c; int k=0;
  for(int i=0;i<6000;i++){float r=sqrtf(X*X+Y*Y+Z*Z); if(r<1.f){o[4]=1;break;} if(r>45)break; float dt=.02f*r; if(dt>.4f)dt=.4f; if(r<3)dt*=.5f; float r5=r*r*r*r*r,A=-1.5f*h2/r5; 
   vx+=A*X*dt;vy+=A*Y*dt;vz+=A*Z*dt; float nx=X+vx*dt,ny=Y+vy*dt,nz=Z+vz*dt;
   if(Z*nz<0&&k<2){float t=Z/(Z-nz),px=X+(nx-X)*t,py=Y+(ny-Y)*t,pr=sqrtf(px*px+py*py); if(pr>2.6f&&pr<11.5f){o[k*2]=pr;o[k*2+1]=atan2f(py,px);k++;}} X=nx;Y=ny;Z=nz;}
  if(!o[4]){float n2=1/sqrtf(vx*vx+vy*vy+vz*vz); o[5]=vy*n2; o[6]=(vx*ux+vz*uz)*n2;}}
 wr("hole.f32",b,(size_t)BW*BH*7); return 0;}
