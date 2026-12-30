#include "RealisticHandling17.h"
#include <cassert>
#include <cstdio>
using namespace udihandling;
int main(){
 Config c; std::array<float,Fields> stock{.45f,.58f,.758f,1.f,.50f,.7f},v=stock;
 int calls=0; auto get=[&](int i,float& x){x=v[i];return true;};
 auto set=[&](int i,float x){++calls;v[i]=x;return true;};
 Session s;s.capture(get);s.apply(c,0,get,set);
 assert(s.mask()==63&&s.ownedMask()==7&&calls==3);
 assert(approximately(v[BrakeForce],.405f)&&approximately(v[BrakeBias],.63f)&&approximately(v[SteeringLock],.6443f));
 s.apply(c,0,get,set);assert(calls==3); // no drift or repeated unnecessary writes
 c.brake=100;c.lock=95;c.traction=-2;c.grip=105;c.lowSpeed=90;
 s.apply(c,0,get,set);assert(approximately(v[BrakeForce],stock[BrakeForce])&&approximately(v[TractionBias],.48f));
 assert(s.restore(get,set));for(int i=0;i<Fields;++i)assert(approximately(v[i],stock[i]));
 s.capture(get);s.apply(c,0,get,set);v[BrakeBias]=.70f;
 s.apply(c,0,get,set);assert(s.conflicts==1);s.restore(get,set);assert(approximately(v[BrakeBias],.70f));
 v=stock;s.capture([&](int i,float& x){return i!=BrakeBias&&get(i,x);});
 s.apply(c,0,get,set);assert(approximately(v[BrakeBias],stock[BrakeBias])&&!(s.mask()&2));
 s.restore(get,set);
 assert(extraBias(.63f,.78f,.8f,25.f,100,true)>.049f);
 assert(extraBias(.63f,.78f,.8f,25.f,100,false)==0);
 assert(extraBias(.63f,.78f,0.f,25.f,100,true)==0);
 assert(extraBias(.63f,.78f,.8f,5.f,100,true)==0);
 assert(smoothExtra(0,.05f,.1f)<=.0121f);
 // failed write cannot cause a loop of setter retries
 v=stock;c=Config{};s.capture(get);int failures=0;
 s.apply(c,0,get,[&](int,float){++failures;return false;});
 s.apply(c,0,get,[&](int,float){++failures;return false;});assert(failures==3&&s.ownedMask()==0);
 // temporary restore failure is retried and all stock settings recovered.
 v=stock;s.capture(get);s.apply(c,0,get,set);
 assert(!s.restore(get,[](int,float){return false;}));assert(s.ownedMask()==7);
 assert(s.restore(get,set));assert(s.ownedMask()==0);
 std::puts("RealisticHandling17 tests passed");
}

