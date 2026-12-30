#define NOMINMAX
#include "VehicleSurface30.h"
#include "Continuity30.h"
#include "TransmissionLogic.h"
#include "VehicleKinds29.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace udi30;
 assert(lease(1000,1000)==150&&lease(1000,1090)==110&&lease(1000,1199)==1&&lease(1000,1200)==0&&lease(1001,1000)==0);
 assert(restartEffect(1000,1101,false)&&!restartEffect(1000,1100,false)&&restartEffect(1000,1001,true));
 ffb::Input i{};i.speed=20;i.physical=.35f;i.steer=.7f;i.rpm=3500;i.gas=.5f;ffb::Gains g{};g.simulation=true;g.master=.7f;g.physicalRange=900;g.effectiveRange=540;
 Surface s;ffb::Packet p{};p.active=1;p.seq=1;assert(s.update(true,i,g,0,true,.016f,p)&&ffb::valid(p)&&p.sat<0&&p.damp>0&&p.counter==0);
 i.physical=-.8f;i.steer=-1;assert(s.update(true,i,g,.2f,true,.016f,p)&&p.sat>0&&p.softStop>0);
 i.physical=.3f;i.steer=1;g.effectiveRange=180;assert(s.update(false,i,g,0,true,.016f,p)&&p.softStop<0&&ffb::valid(p));
 i.mass=145;i.lock=.5f;i.loadL=i.loadR=400;i.rollingL=i.rollingR=20;i.speed=20;ffb::Model m;assert(!m.update(i,g,.016f,p));assert(m.update(i,g,.016f,p,true)&&ffb::valid(p));
 uditrans::Logic l;uditrans::Input q{};q.speed=0;q.top=6;q.current=1;q.redline=12500;q.rpm=1200;q.reverse=false;q.brake=1;q.now=1000;uditrans::Config c{};c.mode=uditrans::Simple;assert(l.step(q,c).selection==uditrans::Forward);q.now=2000;assert(l.step(q,c).selection==uditrans::Forward);
 puts("Alpha30: bounded control lease / no-reacquire timing policy / boat + motorcycle force and no-reverse transmission PASS");
}
