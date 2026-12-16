// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 delirioux
// draws into a float picture (BGR, linear light). gcc -O3 -march=native -ffast-math -shared -fPIC
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#define CL(x) ((x)<0?0:(x)>1?1:(x))
static inline float ss(float a,float b,float x){float t=CL((x-a)/(b-a));return t*t*(3-2*t);}
static uint32_t rs=1; static inline float rnd(void){rs=rs*1664525u+1013904223u;return (rs>>8)/16777216.f;}
void stars(float*b,int W,int H,int n,float dx,float dy,float zoom,float gain,uint32_t seed){rs=seed;
 for(int i=0;i<n;i++){float u=rnd(),v=rnd(),m=rnd(),c=rnd(),d=.35f+.65f*rnd(); float z=1+(zoom-1)*d, x=u*1.3f*W-dx*d,y=v*1.3f*H-dy*d; x=fmodf(x,1.3f*W);if(x<0)x+=1.3f*W;y=fmodf(y,1.3f*H);if(y<0)y+=1.3f*H; x=(x-.65f*W)*z+W*.5f;y=(y-.65f*H)*z+H*.5f;
  float L=.05f*powf(1-m*.985f,-1.25f)*gain; if(L>9)L=9; float s=.62f+.16f*fminf(L,4.f); float R=c<.25f?1.25f:c<.6f?1.f:.72f,G=c<.25f?.95f:.95f,B=c<.25f?.65f:c<.6f?1.f:1.35f; int r=s<.9f?2:4; int X=floorf(x+.5f),Y=floorf(y+.5f);
  if(X<r||Y<r||X>=W-r||Y>=H-r)continue; float k=.5f/(s*s); for(int q=-r;q<=r;q++)for(int p=-r;p<=r;p++){float ex=X+p-x,ey=Y+q-y,a=L*expf(-(ex*ex+ey*ey)*k);float*o=b+((Y+q)*W+X+p)*3;o[0]+=a*B;o[1]+=a*G;o[2]+=a*R;}}}
void glow(float*b,int W,int H,float cx,float cy,float s,float gain,float cr,float cg,float cb,float streak){
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float dx=x-cx,dy=y-cy,r2=(dx*dx+dy*dy)/(s*s); float a=gain*(6*expf(-r2*3)+.5f/(1+r2*1.2f)/(1+r2*.02f)*.5f+streak*expf(-dy*dy/(s*s)*9)/(1+dx*dx/(s*s)*.02f)); float*o=b+(y*W+x)*3;o[0]+=a*cb;o[1]+=a*cg;o[2]+=a*cr;}}
static inline void tx(const float*T,int tw,int th,float u,float v,float*o){u-=floorf(u);float x=u*tw-.5f,y=v*th-.5f;int X=floorf(x),Y=floorf(y);float a=x-X,c=y-Y;int X0=(X+tw)%tw,X1=(X+1+tw)%tw,Y0=Y<0?0:Y>=th?th-1:Y,Y1=Y+1<0?0:Y+1>=th?th-1:Y+1;
 for(int k=0;k<3;k++){float p=T[(Y0*tw+X0)*3+k]*(1-a)+T[(Y0*tw+X1)*3+k]*a,q=T[(Y1*tw+X0)*3+k]*(1-a)+T[(Y1*tw+X1)*3+k]*a;o[k]=p*(1-c)+q*c;}}
static float RD[1024];
void rings_init(void){rs=77;float v=.5f;for(int i=0;i<1024;i++){float r=i/1023.f;v+=(rnd()-.5f)*.30f;v+=(.6f-v)*.08f;v=CL(v);float e=ss(0,.04f,r)*(1-ss(.955f,1,r));float gap=1-.94f*expf(-powf((r-.66f)/.022f,2))-.5f*expf(-powf((r-.30f)/.012f,2))-.4f*expf(-powf((r-.85f)/.007f,2));RD[i]=CL(v*e*gap*(.5f+.6f*ss(0,.35f,r)));}
 for(int k=0;k<2;k++)for(int i=1;i<1023;i++)RD[i]=(RD[i-1]+2*RD[i]+RD[i+1])*.25f;}
#define RI 1.28f
#define RO 2.35f
static inline float ring(float r){float q=(r-RI)/(RO-RI);if(q<0||q>=1)return 0;q*=1023;int i=q;float f=q-i;return i>=1023?0:RD[i]*(1-f)+RD[i+1]*f;}
// kind 0 a giant, 1 an ocean world, 2 a storm world; fl: n flashes of x,y,z (on the sphere, as seen),size,power
void planet(float*b,int W,int H,const float*T,int tw,int th,int kind,float cx,float cy,float R,float lon,float roll,float tilt,const float*S,int rg,float ex,const float*fl,int nf,float amb){
 float cr=cosf(roll),sr=sinf(roll),ct=cosf(tilt),st=sinf(tilt); float M[9]={cr,sr,0,-sr*ct,cr*ct,st,sr*st,-cr*st,ct};
 #define MV(a,q) (M[3*a]*q[0]+M[3*a+1]*q[1]+M[3*a+2]*q[2])
 float U[3]={MV(0,S),MV(1,S),MV(2,S)}; float rw=(rg?RO*1.02f:1.25f)*R; int x0=fmaxf(0,cx-rw),x1=fminf(W,cx+rw),y0=fmaxf(0,cy-rw),y1=fminf(H,cy+rw);
 static const float AT[3][3]={{.30f,.55f,.85f},{1.0f,.50f,.16f},{.20f,.42f,1.0f}};
 for(int yy=y0;yy<y1;yy++)for(int xx=x0;xx<x1;xx++){float x=(xx-cx)/R,y=-(yy-cy)/R,r2=x*x+y*y,r=sqrtf(r2);float*o=b+(yy*W+xx)*3;
  float ra=0,rl=0; int front=0; if(rg){float z=-(M[3]*x+M[4]*y)/M[5];float p[3]={x,y,z};float rr=sqrtf(x*x+y*y+z*z); if(rr>RI&&rr<RO){ra=ring(rr);front=z>0;float d=p[0]*S[0]+p[1]*S[1]+p[2]*S[2];float e=sqrtf(fmaxf(0,rr*rr-d*d));rl=d<0?ss(.97f,1.04f,e):1;rl=rl*.95f+.015f;}}
  if(ra>0&&!front){float a=ra*.85f;o[0]=o[0]*(1-a)+.40f*ex*ra*rl;o[1]=o[1]*(1-a)+.52f*ex*ra*rl;o[2]=o[2]*(1-a)+.66f*ex*ra*rl;}
  float al=CL((1-r)*R+.5f);
  if(al<1&&r<1.25f){float h=kind==0?.012f:.014f;float nl=(x*S[0]+y*S[1])/r; float sl=S[2]<0?.0f:.0f; float li=ss(-.35f+sl,.75f,nl); float g=expf(-(r-1)/h)*.75f*li+expf(-(r-1)/(h*4))*.12f*li; g*=1-ss(1.08f,1.24f,r); if(r>1||al<1){g*=ex*(1-al)*1.4f;o[0]+=g*AT[kind][0];o[1]+=g*AT[kind][1];o[2]+=g*AT[kind][2];}}
  if(al>0){float z=sqrtf(fmaxf(0,1-r2));float n[3]={x,y,z},q[3]={MV(0,n),MV(1,n),MV(2,n)};float v=acosf(fmaxf(-1,fminf(1,q[1])))/(float)M_PI,u=(atan2f(q[0],q[2])+lon)/(2*(float)M_PI);float c[3];tx(T,tw,th,u,v,c);
   float nl=x*S[0]+y*S[1]+z*S[2],B,G,Rr; float li=ss(-.10f,1.f,nl)*1.15f*ss(-.12f,.2f,nl);
   if(rg&&U[1]!=0){float s=-q[1]/U[1];if(s>0){float a=q[0]+s*U[0],d=q[2]+s*U[2];li*=1-.8f*ring(sqrtf(a*a+d*d));}}
   if(kind==0){float k=CL((c[0]-.28f)*2.3f),m=CL((c[2]-.3f)*2.4f),w=c[1]; float A[3]={.16f,.34f,.62f},C[3]={.50f,.70f,.86f},D[3]={.06f,.15f,.36f};float f=ss(.2f,.8f,k*.65f+m*.35f+(w-.5f)*.5f),g=ss(.55f,.95f,m+(w-.5f)*.8f)*.75f;B=A[0]+(C[0]-A[0])*f;G=A[1]+(C[1]-A[1])*f;Rr=A[2]+(C[2]-A[2])*f;B+=(D[0]-B)*g;G+=(D[1]-G)*g;Rr+=(D[2]-Rr)*g;B*=li;G*=li;Rr*=li;}
   else {float ld=ss(.50f,.525f,c[0]),hi=ss(.53f,.68f,c[0]),cl=kind==1?ss(.47f,.68f,c[1]):ss(.36f,.62f,c[1])*.97f; float hz=(c[1]-.5f);
    if(kind==1){B=.22f*(1-ld)+ld*(.055f+.12f*hi);G=.075f*(1-ld)+ld*(.10f+.10f*hi);Rr=.016f*(1-ld)+ld*(.085f+.22f*hi);} else {B=.03f;G=.06f;Rr=.14f;}
    float hx=S[0],hy=S[1],hh=S[2]+1,hn=1/sqrtf(hx*hx+hy*hy+hh*hh),sp=powf(fmaxf(0,(x*hx+y*hy+z*hh)*hn),60)*(1-ld)*(kind==1)*.9f;B+=sp*.7f;G+=sp*.85f;Rr+=sp;
    float cw=.70f+.9f*hz; if(kind==1){B+=(cw*1.02f-B)*cl;G+=(cw-G)*cl;Rr+=(cw*.97f-Rr)*cl;} else {B+=(cw*.30f-B)*cl;G+=(cw*.46f-G)*cl;Rr+=(cw*.74f-Rr)*cl;}
    B*=li;G*=li;Rr*=li;
    float nt=1-ss(-.15f,.10f,nl); float city=ss(.60f,.80f,c[2])*(kind==1?ld*ss(.50f,.56f,c[0])*(1-ss(.60f,.68f,c[0]))*(1-cl*.85f):(1-cl)*.8f)*nt*.55f; if(city>.004f){float c2[3];tx(T,tw,th,u*7,v*7-floorf(v*7),c2);float c3[3];tx(T,tw,th,u*3+.3f,v*3-floorf(v*3),c3);city*=.12f+2.6f*ss(.56f,.74f,c2[2])*ss(.40f,.62f,c3[2]);} B+=city*.22f/ex;G+=city*.58f/ex;Rr+=city*1.f/ex;
    for(int i=0;i<nf;i++){const float*f=fl+i*5;float d=(x-f[0])*(x-f[0])+(y-f[1])*(y-f[1])+(z-f[2])*(z-f[2]);float e=f[4]*expf(-d/(f[3]*f[3]))*(.15f+1.3f*cl*(.5f+hz*3));if(e>0){B+=e*1.15f/ex;G+=e*.85f/ex;Rr+=e*.80f/ex;}}}
   float fr=powf(1-z,3.2f)*ss(-.25f,.6f,nl)*(kind==0?.35f:.9f); B+=fr*AT[kind][0];G+=fr*AT[kind][1];Rr+=fr*AT[kind][2]; B+=amb*.03f;G+=amb*.02f;Rr+=amb*.016f;
   o[0]=o[0]*(1-al)+al*B*ex;o[1]=o[1]*(1-al)+al*G*ex;o[2]=o[2]*(1-al)+al*Rr*ex;}
  if(ra>0&&front){float a=ra*.85f;o[0]=o[0]*(1-a)+.40f*ex*ra*rl;o[1]=o[1]*(1-a)+.52f*ex*ra*rl;o[2]=o[2]*(1-a)+.66f*ex*ra*rl;}
 }}
// the disk of the black hole: m 7 floats a pixel, nz a 1024 x 256 noise (angle, radius; seamless in angle)
static inline float nzs(const float*N,float u,float v){u-=floorf(u);v-=floorf(v);float x=u*1024,y=v*256;int X=x,Y=y;float a=x-X,c=y-Y;int X1=(X+1)&1023,Y1=(Y+1)&255;X&=1023;Y&=255;return (N[Y*1024+X]*(1-a)+N[Y*1024+X1]*a)*(1-c)+(N[Y1*1024+X]*(1-a)+N[Y1*1024+X1]*a)*c;}
void hole(const float*m,const float*N,int n,float t,float*e,float*tr){float per=26;
 for(int i=0;i<n;i++){const float*p=m+i*7;float*o=e+i*3;o[0]=o[1]=o[2]=0;float T=1;
  for(int k=0;k<2;k++){float r=p[k*2],ph=p[k*2+1];if(r<=0)continue;float om=1.5f*powf(r,-1.5f),v=0;for(int q=0;q<2;q++){float a=t/per+q*.5f,f=a-floorf(a),w=1-fabsf(2*f-1);float an=(ph+om*(f-.5f)*per)/(2*(float)M_PI);v+=w*(.6f*nzs(N,an+q*.37f,r*.11f+floorf(a)*.31f)+.4f*nzs(N,an*3+q*.2f,r*.43f));}
   float ed=ss(2.6f,3.3f,r)*(1-ss(7.5f,11.4f,r)),den=ed*ss(.22f,.75f,v); float be=.62f*powf(r/3,-.5f)*.75f,g=1/(1+be*sinf(ph)*.8f); float I=den*powf(r/3,-1.9f)*g*g*g*2.6f; float h=CL((9.5f-r)/7)*g;
   o[2]+=T*I*1.0f;o[1]+=T*I*(.30f+.42f*h);o[0]+=T*I*(.07f+.42f*h*h);T*=1-.8f*den;}
  tr[i]=p[4]>0?0:T;}}
void tone(const float*b,int n,uint8_t*o,float g,uint32_t seed){static uint8_t L[4096+2];static float F[4098];static int ok=0;if(!ok){for(int i=0;i<4098;i++){float x=i/4096.f;F[i]=255*powf(x,1/2.2f);}ok=1;}rs=seed*2654435761u+1;
 for(int i=0;i<n*3;i++){float x=1-expf(-b[i]*g);float q=sqrtf(x)*4096*.99999f; int k=q; float f=q-k; float a=255*powf(k/4096.f,2/2.2f);(void)a; float v=F[0]; static float G[4098];static int og=0;if(!og){for(int j=0;j<4098;j++)G[j]=255*powf(j/4096.f,2/2.2f);og=1;} v=G[k]*(1-f)+G[k+1]*f; v+=(rnd()+rnd()-1)*.9f+.5f; o[i]=v<0?0:v>255?255:(uint8_t)v;}}
