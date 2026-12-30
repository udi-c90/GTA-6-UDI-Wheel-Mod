#define NOMINMAX
#include "AdaptiveDrive091.h"
#include "Ui26.h"
#include "TransmissionLogic.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace udi091;using namespace uditrans;
 Geometry geo;
 float native=60*deg;
 assert(geo.step(true,native,true,35,60,true,10,12,16,.016f)==native&&geo.source==1);
 for(int k=0;k<200;k++)geo.step(false,0,true,35,60,true,12,0,12,.016f);
 assert(geo.source==2&&std::abs(geo.lock/deg-35)<.1f);
 for(int k=0;k<200;k++)geo.step(false,0,true,35,60,true,10,12,16,.016f);
 assert(geo.source==3&&geo.lock/deg>59);
 for(int k=0;k<200;k++)geo.step(false,0,true,35,60,true,12,0,12,.016f);
 assert(geo.source==3&&geo.lock/deg>59); // a setup does not change when the car straightens
 assert(geo.step(true,42*deg,true,35,60,true,10,12,16,.016f)==42*deg&&geo.source==1);
 assert(preserveWideLock(true,true,60*deg)&&!preserveWideLock(true,true,42*deg)&&!preserveWideLock(true,false,60*deg));
 for(float sign:{-1.f,1.f}){
  float sat=.30f*sign,counter=.85f*sign,relief=.6f,fx=.45f;
  auto r=driftGuard(.9f*sign,1.f,50*deg,1.f,sat,counter,relief,fx);
  assert(r.weight>.98f&&r.after<.03f&&r.after<r.before&&relief<.6f);
  sat=.3f*sign;counter=.85f*sign;relief=.6f;fx=.45f;
  r=driftGuard(1.f*sign,1.f,50*deg,1.f,sat,counter,relief,fx);assert(r.after<0.f);
  sat=.3f*sign;counter=.85f*sign;relief=.6f;fx=.45f;
  r=driftGuard(.20f*sign,1.f,50*deg,1.f,sat,counter,relief,fx);assert(r.weight==0&&sat==.3f*sign&&counter==.85f*sign);
  sat=-.3f*sign;counter=.10f*sign;relief=.6f;fx=.45f;
  r=driftGuard(.98f*sign,1.f,50*deg,1.f,sat,counter,relief,fx);assert(r.weight==0&&sat==-.3f*sign);
  sat=.3f*sign;counter=.10f*sign;relief=.6f;fx=.45f;
  r=driftGuard(.98f*sign,0.f,4*deg,1.f,sat,counter,relief,fx);assert(r.weight==0);
 }
 Config c{};
 assert(clutchEngagement(1,.55f)==0&&clutchEngagement(0,.55f)==1);
 assert(std::abs(clutchEngagement(.55f,.55f)-.5f)<.001f);
 assert(clutchEngagement(.35f,.55f)<1&&clutchEngagement(.78f,.55f)>0);
 float previous=1;for(int k=0;k<=100;k++){float x=clutchEngagement(k*.01f,c.bite,c.clutchWidth,c.clutchCouplingCurve);assert(x<=previous+.001f);previous=x;}
 assert(!clutchShiftReady(.55f,c)&&clutchShiftReady(.95f,c));
 ClutchAssist a;float scale=1;
 for(int k=1;k<=50;k++)scale=a.update(k*16,true,.4f,1.f,1.f,1.f);
 assert(scale>.39f&&scale<.41f);
 assert(a.update(1000,true,1.f,1.f,1.f,1.f)==1.f);
 for(int k=1;k<=50;k++)scale=a.update(1000+k*16,true,.4f,.4f,.4f,1.f);
 assert(scale==1.f);
 RevGuard g;
 for(int k=1;k<=100;k++)assert(!g.update(k*16,true,1,1,0,0,.5f));
 for(int k=101;k<=150;k++)assert(!g.update(k*16,true,0,0,1,5,.5f));
 assert(!g.update(2416,true,0,0,1,0,0));
 assert(g.update(2432,true,0,0,1,0,.5f));
 assert(!g.update(2448,true,1,1,0,0,.5f));
 assert(!g.update(2464,true,0,0,1,0,.5f));
 char b[16];Command o{};o.selection=Forward;udi26::gearText(b,sizeof b,Real,true,true,o,3);assert(!strcmp(b,"D3"));
 o.selection=Sport;o.gear=5;udi26::gearText(b,sizeof b,Real,true,true,o,4);assert(!strcmp(b,"S4"));
 o.selection=Neutral;udi26::gearText(b,sizeof b,Real,true,true,o,4);assert(!strcmp(b,"N"));
 puts("v0.9.1 adaptive native/fallback geometry, drift anti-lock, progressive clutch, rev safety, measured D/S HUD PASS");
}
