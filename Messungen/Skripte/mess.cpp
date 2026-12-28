#include "../../Source/Engine.h"
#include <xmmintrin.h>
using namespace osmia;
int main(){ _mm_setcsr(_mm_getcsr()|0x8040); const int V[17]={0,8,16,24,32,40,48,56,64,72,80,88,96,104,112,120,127}; FILE*o=fopen("osmia.f32","wb"); std::vector<float>L(48000),R(L);
 auto run=[&](Engine&e,double sec){ long n=lround(sec*48000); while(n>0){int c=std::min(n,48000L); e.render(L.data(),R.data(),c); for(int i=0;i<c;i++){fwrite(&L[i],4,1,o);fwrite(&R[i],4,1,o);} n-=c;} };
 for(int s=0;s<10;s++){ Engine e; e.p[pMaster]=-36; e.p[pPitchVar]=0; e.p[pRevMix]=0; e.p[oMode]=s==9?3:1; for(int j=0;j<5;j++)e.p[oM0+j]=macroDefault(s==9?3:1,j); e.p[env(0,eA)]=.001; e.p[env(0,eS)]=1; e.p[env(0,eR)]=.05; e.p[oSpread]=0;
  auto mod=[&](int d,float a){e.p[pSlot0]=sWheel;e.p[pSlot0+1]=d;e.p[pSlot0+2]=a;};
  if(s==0)e.p[env(0,eVel)]=1; if(s>=1&&s<=6){e.p[pType1]=1;e.p[pRes1]=s==1?0:.75;mod(dCut1,-1);} if(s==3)e.p[pLink]=lTwin; if(s==4)e.p[pLink]=lEscape; if(s==5)e.p[pLink]=lOppose; if(s==6)e.p[pLink]=lEndless;
  if(s==7){e.p[env(0,eA)]=1;e.p[env(0,eD)]=2;e.p[env(0,eS)]=.5;e.p[env(0,eR)]=2;} if(s==8)mod(dOsc0+xM0+2,1); if(s==9)mod(dOsc0+xM0,1);
  e.prepare(48000); double t=0; auto to=[&](double u){run(e,u-t);t=u;};
  if(s==0){ int n[6]={36,48,60,72,84,96}; for(int i=0;i<6;i++){to(4*i);e.noteOn(n[i],100/127.f);to(4*i+3);e.noteOff(n[i]);} int v[5]={20,50,80,110,127}; for(int i=0;i<5;i++){to(24+2*i);e.noteOn(60,v[i]/127.f);to(25.5+2*i);e.noteOff(60);} }
  else if(s==7) for(int i:{0,16}){to(i);e.noteOn(60,100/127.f);to(i+6);e.noteOff(60);}
  else if(s==9) for(int i=0;i<17;i++){to(2*i);e.wheel=V[i]/127.f;to(2*i+.03125);e.noteOn(48,100/127.f);to(2*i+1.73);e.noteOff(48);}
  else { e.noteOn(s==8?48:36,100/127.f); for(int i=0;i<17;i++){to(2*i);e.wheel=V[i]/127.f;} to(34); e.noteOff(s==8?48:36);} to(40);} fclose(o);}
