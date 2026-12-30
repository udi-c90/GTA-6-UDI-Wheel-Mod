#include "TransmissionLogic.h"
#include <cassert>
#include <cstdio>
using namespace uditrans;
int main(){
 Logic l;Input i{};Config c{};c.dSlot=3;c.sSlot=4;c.pSlot=0;c.mSlot=0;i.top=6;i.reverse=true;i.current=1;i.redline=6000;i.rpm=800;i.now=1000;
 auto q=l.step(i,c);assert(q.selection==Forward&&q.low==1&&q.high==6);
 i.speed=2;i.brake=.8f;i.now=1500;q=l.step(i,c);assert(q.selection==Forward&&q.brake==.8f&&q.gas==0);
 i.speed=0;i.now=2000;q=l.step(i,c);assert(q.selection==Forward);i.now=2301;q=l.step(i,c);assert(q.selection==Reverse&&q.gear==-1&&q.gas==-.8f&&q.brake==0&&q.ownClutch);
 i.current=-1;i.speed=3;i.brake=0;i.gas=.7f;i.now=3000;q=l.step(i,c);assert(q.selection==Reverse&&q.gas==0&&q.brake==.7f);
 i.speed=0;i.now=4000;l.step(i,c);i.now=4301;q=l.step(i,c);assert(q.selection==Forward);
 c.mode=Real;i.gas=0;i.slot=0;i.current=1;i.now=5000;q=l.step(i,c);assert(q.selection==Neutral&&q.engagement==0);
 i.slot=3;i.now=5100;q=l.step(i,c);assert(q.selection==Forward);
 i.slot=-1;i.speed=5;i.now=5200;q=l.step(i,c);assert(q.selection==Neutral&&q.rejected);
 i.speed=0;i.now=5300;q=l.step(i,c);assert(q.rejected&&q.selection==Neutral);
 i.slot=0;i.now=5310;l.step(i,c);i.slot=-1;i.now=5320;q=l.step(i,c);assert(q.selection==Reverse);
 i.current=-1;i.gas=.4f;i.now=5400;q=l.step(i,c);assert(q.gas==-.4f&&q.ownClutch);
 i.gas=0;i.slot=4;i.current=2;i.rpm=5400;i.speed=10;i.now=5500;q=l.step(i,c);assert(q.selection==Sport&&q.gear==2);
 i.gas=.9f;i.now=6200;q=l.step(i,c);assert(q.gear==3);
 c.sSlot=c.dSlot;assert(!slotsOK(c));q=l.step(i,c);assert(q.rejected&&q.selection==Neutral);
 c.mode=HPattern;i.slot=0;i.speed=0;i.gas=0;i.clutch=0;i.current=1;i.rpm=800;i.now=7000;q=l.step(i,c);assert(q.selection==Neutral);
 i.slot=1;i.now=7100;q=l.step(i,c);assert(q.rejected&&q.selection==Neutral);
 i.clutch=1;i.now=7200;q=l.step(i,c);assert(q.rejected&&q.selection==Neutral);
 i.slot=0;i.now=7250;l.step(i,c);i.slot=1;i.now=7300;q=l.step(i,c);assert(q.gear==1&&q.engagement==0);
 i.clutch=.55f;i.now=7350;q=l.step(i,c);assert(q.gear==1&&q.engagement>.49f&&q.engagement<.51f);
 i.clutch=0;i.now=7400;q=l.step(i,c);assert(q.gear==1&&q.engagement==1);
 i.rpm=600;i.now=7500;q=l.step(i,c);assert(!q.stallRequest);i.now=7900;q=l.step(i,c);assert(q.stallRequest&&q.engagement==0&&l.stalled);
 l.restart();assert(!l.stalled);
 i.slot=2;i.clutch=1;i.now=8000;q=l.step(i,c);assert(q.gear==2&&q.engagement==0);
 i.slot=-1;i.speed=3;i.now=8100;q=l.step(i,c);assert(q.rejected&&q.selection==Neutral);
 i.slot=0;i.now=8150;l.step(i,c);i.current=4;i.slot=1;i.rpm=5000;i.ratios[4]=1;i.ratios[1]=3;i.now=8200;q=l.step(i,c);assert(q.rejected&&q.selection==Neutral);
 i.slot=7;i.now=8300;q=l.step(i,c);assert(q.rejected);
 i.slot=0;i.speed=0;i.clutch=0;assert(Logic::canSwap(i));i.speed=1;assert(Logic::canSwap(i));
 assert(clutchEngagement(0,.55f)==1.f&&clutchEngagement(1,.55f)==0.f&&clutchEngagement(1,.85f)==0.f);
 // Sport is progressive: relaxed shifts earlier than WOT; D remains native, N explicitly selectable.
 assert(sportUp(.15f,.55f)>.45f&&sportUp(.15f,.55f)<sportUp(1.f,.55f));
 Config test{};test.dSlot=3;test.sSlot=4;test.pSlot=0;test.mSlot=0;test.mode=Real;test.nSlot=2;assert(slotsOK(test));test.nSlot=3;assert(!slotsOK(test));test.nSlot=2;
 Logic a;Input v{};v.top=6;v.current=1;v.reverse=true;v.redline=6000;v.rpm=1500;v.slot=3;v.speed=2;v.now=1000;
 auto d=a.step(v,test);assert(d.selection==Forward&&d.high==6&&d.coastApplied&&d.gas>0&&d.gas<.09f);
 v.brake=.1f;d=a.step(v,test);assert(!d.coastApplied&&d.gas==0);
 v.brake=0;v.hand=true;d=a.step(v,test);assert(!d.coastApplied&&d.gas==0);v.hand=false;
 v.slot=2;d=a.step(v,test);assert(d.selection==Neutral&&d.gas==0&&!d.coastApplied);
 v.slot=4;v.current=1;v.speed=8;v.rpm=3400;v.gas=.12f;v.now=2000;d=a.step(v,test);assert(d.selection==Sport&&d.gear==1);
 v.now=2501;d=a.step(v,test);assert(d.gear==2);
 v.gas=1;v.rpm=4000;v.now=3002;d=a.step(v,test);assert(d.gear==2);
 v.rpm=5700;v.now=3503;d=a.step(v,test);assert(d.gear==3);
 assert(coastSignal(0,.65f)==0&&coastSignal(7,.65f)==0&&coastSignal(2,.65f)>0);
 // Mode handoff at speed with pedals pressed and mismatched lever.
 Logic live;Input h{};Config cfg{};cfg.dSlot=3;cfg.sSlot=4;cfg.pSlot=0;cfg.mSlot=0;h.top=6;h.current=5;h.reverse=true;h.redline=6000;h.rpm=3500;h.speed=35;h.gas=.5f;h.slot=3;h.now=1000;h.ratios[5]=1;h.ratios[3]=3;
 cfg.mode=Real;assert(live.step(h,cfg).selection==Forward);
 cfg.mode=HPattern;h.now+=20;auto m=live.step(h,cfg);assert(m.selection==Manual&&m.gear==5&&m.engagement==1&&!m.rejected);
 h.now+=20;m=live.step(h,cfg);assert(m.gear==5&&!m.rejected);
 h.clutch=1;h.now+=20;m=live.step(h,cfg);assert(m.rejected&&m.selection==Neutral); // no over-rev
 cfg.mode=Simple;h.current=-1;h.clutch=0;h.speed=4;h.gas=0;h.brake=.5f;h.now+=20;m=live.step(h,cfg);assert(m.selection==Reverse&&m.gas<0);
 cfg.mode=Real;h.slot=3;h.now+=20;m=live.step(h,cfg);assert(m.rejected&&m.selection==Neutral); // no moving reversal
 assert(Logic::canSwap(h));
 // P slot collision detection, no brake injection while moving, brake interlock at rest.
 Config park{};park.dSlot=3;park.sSlot=4;park.pSlot=0;park.mSlot=0;park.mode=Real;park.pSlot=1;assert(slotsOK(park));
 park.pSlot=park.dSlot;assert(!slotsOK(park));park.pSlot=1;
 Logic pl;Input pi{};pi.top=6;pi.current=4;pi.redline=6000;pi.rpm=2500;pi.reverse=true;pi.slot=1;pi.speed=20;pi.brake=.12f;pi.now=1000;
 auto pq=pl.step(pi,park);assert(pq.selection==Neutral&&pq.rejected&&pq.brake==pi.brake&&pq.gas==0);
 pi.speed=0;pi.brake=0;pi.now+=100;pq=pl.step(pi,park);assert(pq.selection==Neutral&&pq.rejected&&pq.brake==0);
 pi.slot=0;pi.now+=100;pl.step(pi,park);
 pi.slot=1;pi.now+=100;pq=pl.step(pi,park);assert(pq.selection==Parking&&pq.brake==1&&pq.gas==0&&pq.engagement==0&&pq.ownClutch);
 pi.gas=.7f;pi.now+=100;pq=pl.step(pi,park);assert(pq.selection==Parking&&pq.gas==0&&pq.brake==1&&!pq.coastApplied);
 pi.slot=3;pi.gas=0;pi.now+=100;pq=pl.step(pi,park);assert(pq.selection==Parking&&pq.brake==1);
 pi.brake=.20f;pi.now+=100;pq=pl.step(pi,park);assert(pq.selection==Forward&&pq.brake==.20f);
 pi.slot=1;pi.speed=25;pi.brake=0;pi.now+=100;pq=pl.step(pi,park);assert(pq.selection==Neutral&&pq.brake==0&&pq.rejected);
 puts("PASS Alpha16 gearbox: signed reverse, D/N/R/S/P, stationary P, brake interlock, clutch, stall, shift protection and moving mode handoff.");
}

