#include "../../Source/Engine.h"
#include <xmmintrin.h>
using namespace osmia;
int main(){ _mm_setcsr(_mm_getcsr()|0x8040); const int V[17]={0,8,16,24,32,40,48,56,64,72,80,88,96,104,112,120,127}; FILE*o=fopen("osmia2.f32","wb"); std::vector<float>L(48000),R(L);
 auto run=[&](Engine&e,double sec){ long n=lround(sec*48000); while(n>0){int c=std::min(n,48000L); e.render(L.data(),R.data(),c); for(int i=0;i<c;i++){fwrite(&L[i],4,1,o);fwrite(&R[i],4,1,o);} n-=c;} };
 for(int s=1;s<10;s++){ Engine e; int md=s>=8?3:1; e.p[pMaster]=-36; e.p[pPitchVar]=0; e.p[pRevMix]=0; e.p[oMode]=md; for(int j=0;j<5;j++)e.p[oM0+j]=macroDefault(md,j); e.p[env(0,eA)]=.001; e.p[env(0,eS)]=1; e.p[env(0,eR)]=.05;
  auto mod=[&](int d,float a){e.p[pSlot0]=sWheel;e.p[pSlot0+1]=d;e.p[pSlot0+2]=a;}; int T[6]={0,1,0,1,3,5};
  if(s<=5){e.p[pType1]=T[s];} if(s<=2)mod(dCut1,-1); if(s==4||s==5)mod(dOsc0+(int)xLevel,-1); if(s==6)mod(dOsc0+(int)xM0+2,-.5); if(s==7)mod(dOsc0+(int)xM0+4,1); if(s==8)mod(dOsc0+(int)xM0,-.5); if(s==9)mod(dOsc0+(int)xM0+4,-.68);
  e.prepare(48000); int n=(s==5||s>=6)?48:36; if(s<7)e.noteOn(n,100/127.f); for(int i=0;i<17;i++){e.wheel=V[i]/127.f; if(s>=7){e.noteOn(n,100/127.f);run(e,1.7);e.noteOff(n);run(e,.3);}else run(e,2);} run(e,6);} fclose(o);}
