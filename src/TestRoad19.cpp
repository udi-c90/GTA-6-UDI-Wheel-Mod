#include "RoadDetail19.h"
#include <cassert>
#include <cstdio>
using namespace udiroad;
int main(){
 Config c;Input i{16.f,1600.f,4000.f,4000.f,0.f,0.f,true};Model m;
 for(int k=0;k<200;++k){auto r=m.step(i,c,.02f);assert(std::abs(r.output)<.00001f);}
 float peak=0,rough=0;
 for(int k=0;k<100;++k){
  i.left=4000.f+float(k%2)*850.f;i.right=4000.f-float(k%2)*400.f;
  i.vertical=float(k%2)*.3f;auto r=m.step(i,c,.02f);
  peak=std::max(peak,std::abs(r.output));rough=std::max(rough,r.rough);assert(std::abs(r.output)<=.55001f);
 }assert(peak>.15f&&rough>.25f);
 i.left=i.right=4000.f;i.vertical=0;
 for(int k=0;k<100;++k)m.step(i,c,.02f);
 assert(std::abs(m.step(i,c,.02f).output)<.005f);
 c.enabled=false;i.legacy=.07f;assert(std::abs(m.step(i,c,.02f).output-.07f)<.00001f);
 c.enabled=true;c.road=0;i.legacy=0;assert(m.step(i,c,.02f).output==0);
 c.road=1;i.speed=0;assert(m.step(i,c,.02f).output==0);
 using namespace udiindicator;
 State s;assert(!s.next().valid);s.select(false,false,true);
 auto l=s.next(),r=s.next();assert(l.valid&&l.left&&l.on&&r.valid&&!r.left&&r.on&&!s.next().valid);
 s.select(false,false,true);l=s.next();r=s.next();assert(l.valid&&l.left&&!l.on&&r.valid&&!r.left&&!r.on&&!s.next().valid);
 s.select(true,false,false);l=s.next();assert(l.valid&&l.left&&l.on&&!s.next().valid);
 s.select(false,true,false);l=s.next();r=s.next();assert(l.valid&&l.left&&!l.on&&r.valid&&!r.left&&r.on);
 s.select(false,false,true);l=s.next();assert(l.valid&&l.left&&l.on&&!s.next().valid);
 std::puts("PASS Alpha19 road: smooth road silence, measured bump response, decay, cap, disable; indicators: separate frames, hazard toggle and left/right handoff.");
}

