#include "StraightLine18.h"
#include <cassert>
#include <cstdio>
using namespace udistraight;
int main(){
 Config c;Input i{true,30.f,0.f,.6443f,.14f,.014f,.035f,0.f};
 auto r=calculate(i,c);assert(r.reason==5&&r.target>.03f&&r.target<=i.native);
 i.yaw=-i.yaw;i.native=-i.native;auto left=calculate(i,c);assert(left.target<0&&std::abs(left.target+r.target)<.00001f);
 i.yaw=-i.yaw;i.native=-i.native;
 i.steer=.015f;auto turn=calculate(i,c);assert(turn.target>=0&&turn.target<r.target);
 i.steer=.06f;assert(calculate(i,c).target==0); // intentional turn, no counter steering
 i.steer=-.015f;assert(calculate(i,c).target>=turn.target); // driver is correcting
 i.steer=0;i.native=-.03f;assert(calculate(i,c).target==0); // sign mismatch
 i.native=0;assert(calculate(i,c).target==0); // never invent correction
 i.native=.035f;i.speed=5.f;assert(calculate(i,c).target==0);
 i.speed=30.f;i.beta=.11f;assert(calculate(i,c).target==0); // drift
 i.beta=.014f;i.brake=.30f;assert(calculate(i,c).target==0);
 i.brake=0;i.steer=.19f;assert(calculate(i,c).target==0);
 i.steer=0;i.valid=false;assert(calculate(i,c).target==0);
 i.valid=true;c.enabled=false;assert(calculate(i,c).target==0);
 c.enabled=true;c.cap=.01f;assert(calculate(i,c).target<=.01001f);
 c.cap=.06f;c.strength=.5f;assert(std::abs(calculate(i,c).target-r.target*.5f)<.00001f);
 c.strength=1;
 Filter f;auto a=f.step(i,c,.016f);assert(a.applied>0&&a.applied<a.target);
 auto b=f.step(i,c,.016f);assert(b.applied>a.applied&&b.applied<=b.target);
 i.native=-.035f;auto bad=f.step(i,c,.016f);assert(bad.applied==0);
 i.yaw=-i.yaw;auto reverse=f.step(i,c,.016f);assert(reverse.applied<0);
 i.valid=false;assert(f.step(i,c,.016f).applied==0);
 assert(command(-.02f,0)==-.02f&&command(.99f,.06f)==1.f&&command(-.99f,-.06f)==-1.f);
 std::puts("PASS Alpha18 native stability: sign, intention, speed, drift, brake, filter, cap, disable and stale data.");
}

