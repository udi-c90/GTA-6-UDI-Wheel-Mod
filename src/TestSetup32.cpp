#include "SetupLogic32.h"
#include <cassert>
#include <cstdio>
using namespace udisetup32;
int main(){
 std::vector<Axis> base{{0,1,32768},{1,2,65535},{1,3,65535},{1,4,65535}}, now=base;
 Axis wheel,gas,brake,clutch;int rest;
 now[0].value=1000;assert(pickAxis(base,now,{},-1,wheel,rest)&&wheel.device==0&&rest==32768);assert(steeringOK(1000,32768,64000));assert(steeringOK(64000,32768,1000));assert(!steeringOK(1000,32768,2000));
 now=base;now[1].value=1000;assert(pickAxis(base,now,{wheel},-1,gas,rest)&&gas.device==1&&gas.id==2&&rest==65535);assert(pedalOK(rest,gas.value));assert(!pedalOK(rest,rest));
 now=base;now[1].value=0;now[2].value=2000;assert(pickAxis(base,now,{wheel,gas},1,brake,rest)&&brake.id==3);
 now=base;now[2].value=0;now[3].value=0;assert(!pickAxis(base,now,{wheel,gas},1,clutch,rest));assert(pickAxis(base,now,{wheel,gas,brake},1,clutch,rest)&&clutch.id==4);
 Button b;assert(pickButton({},{{2,5}}, {},-1,b)&&b.device==2&&b.id==5);assert(!pickButton({},{{2,5},{2,6}}, {},2,b));assert(!pickButton({{2,5}},{{2,5}}, {},2,b));assert(!pickButton({},{{2,5}}, {{2,5}},2,b));assert(!pickButton({},{{3,5}}, {},2,b));
 puts("Alpha32: axis detection, inversions, pedal isolation, ambiguity rejection and H-shifter mapping PASS");
}
