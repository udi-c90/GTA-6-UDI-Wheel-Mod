#include "VehicleKinds29.h"
#include "Recovery29.h"
#include "FirstPersonPolicy29.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace udi29;
 assert(classify(true,false,0)==Kind::Car);
 assert(classify(false,false,motoModels[0])==Kind::Moto);
 assert(classify(false,false,boatModels[0])==Kind::Boat);
 assert(classify(false,false,0)==Kind::None);
 assert(degrees(Kind::Car,900,180,540)==900&&degrees(Kind::Moto,900,180,540)==180&&degrees(Kind::Boat,900,180,540)==540);
 RecoveryGate g;g.delay(1000);assert(!g.ready(1349)&&g.ready(1350));g.reset();assert(g.ready(1001));
 FirstPersonPolicy p;assert(!p.accept(true,false,false,true,1.4f,30));assert(p.accept(true,false,true,true,3,30));assert(p.accept(true,false,false,true,1.5f,30));assert(!p.accept(true,false,false,true,5,30));p.clear();assert(!p.accept(true,false,false,true,1.5f,30));assert(!p.accept(true,true,true,true,0,30));assert(!p.accept(false,false,true,true,0,30));assert(p.accept(true,false,false,true,.2f,0));assert(!p.accept(true,false,false,true,1.f,0));
 puts("Alpha29 profile, FFB recovery and camera policy tests passed");
}
