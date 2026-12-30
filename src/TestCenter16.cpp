#define NOMINMAX
#include "FfbModel7.h"
#include <cassert>
#include <cstdio>
int main(){
 ffb::Gains old{};old.simulation=true;old.sat=.70f;
 ffb::Gains stable=old;stable.centerStability=.85f;stable.centerWindowDeg=40;stable.centerDamp=.45f;
 ffb::Input i{};i.mass=1700;i.loadL=i.loadR=4200;i.lock=.758f;i.motionOK=i.headingOK=true;
 i.speed=i.forward=i.rollingL=i.rollingR=30.f;i.side=.90f;i.physical=.03f;i.steer=.015f;
 ffb::Model a,b;ffb::Packet p{},q{};p.seq=q.seq=1;p.active=q.active=1;
 auto run=[&]{a.reset();b.reset();for(int k=0;k<200;k++){assert(a.update(i,old,.016f,p));assert(b.update(i,stable,.016f,q));}assert(ffb::valid(p)&&ffb::valid(q));};
 run();printf("Residual slip at 108 km/h: old SAT=%+.4f, guarded SAT=%+.4f, guard=%.3f, damping %.3f -> %.3f\\n",p.sat,q.sat,b.centerGuard,p.damp,q.damp);
 assert(p.sat>0&&q.sat<0&&b.centerGuard>.8f&&q.damp>p.damp&&q.minForce<p.minForce&&q.fxGain<p.fxGain&&q.smoothingMs<p.smoothingMs);
 i.physical=-.03f;i.steer=-.015f;i.side=-.90f;run();assert(p.sat<0&&q.sat>0);
 i.physical=0;i.steer=0;run();assert(std::abs(q.sat)<std::abs(p.sat)*.1f);
 i.speed=i.forward=i.rollingL=i.rollingR=8.f;i.physical=.03f;i.steer=.015f;i.side=.24f;run();assert(b.centerGuard==0&&p.sat==q.sat&&p.damp==q.damp);
 i.speed=i.forward=i.rollingL=i.rollingR=30.f;i.physical=.25f;i.steer=.20f;i.side=.9f;run();assert(b.centerGuard==0&&p.sat==q.sat&&p.damp==q.damp);
 i.physical=.03f;i.steer=.015f;i.forward=25.f;i.side=15.f;run();assert(b.oversteer>.30f&&b.centerGuard==0&&p.sat==q.sat&&p.counter==q.counter);
 i.forward=30.f;i.side=.9f;i.loadL=i.loadR=0;run();assert(b.centerGuard==0&&q.sat==0&&q.damp==0);
 puts("PASS Alpha16 high-speed centre guard: both directions, centre, speed fade, tire slip preservation, no contact, motor protocol.");
}
