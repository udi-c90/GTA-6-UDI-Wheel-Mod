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
 i.slot=0;i.speed=0;i.clutch=0;assert(Logic::canSwap(i));i.speed=1;assert(!Logic::canSwap(i));
 assert(clutchEngagement(0,.55f)==1.f&&clutchEngagement(1,.55f)==0.f&&clutchEngagement(1,.85f)==0.f);
 puts("PASS Alpha10 signed reverse, Real D/N/R/S and direction lock, analog clutch bite, stall, rejected shift re-selection and mode gate (offline).");
}

