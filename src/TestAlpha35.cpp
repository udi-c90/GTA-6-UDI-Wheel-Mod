#define NOMINMAX
#include "TransmissionLogic.h"
#include "ButtonMapper.h"
#include <cassert>
#include <cstdio>
using namespace uditrans;
int main(){
 Config c{};c.mode=Real;assert(c.pSlot==1&&c.dSlot==2&&c.sSlot==3&&c.mSlot==4&&c.rSlot==-1&&c.nSlot==0&&slotsOK(c));
 for(int slot: {1,2,3,4,-1,0,5,6,7}) {
  Logic l;Input i{};i.top=6;i.current=1;i.redline=6000;i.rpm=1200;i.reverse=true;i.slot=slot;i.now=1000;i.brake=.2f;
  auto o=l.step(i,c);int expected=slot==1?Parking:slot==2?Forward:slot==3?Sport:slot==4?Manual:slot==-1?Reverse:Neutral;
  assert(o.selection==expected&&!o.rejected);
  if(slot==2){i.shiftUp=true;i.now+=200;o=l.step(i,c);assert(o.selection==Forward&&o.low==1&&o.high==6);}
  if(slot==3){i.shiftDown=true;i.now+=200;o=l.step(i,c);assert(o.selection==Sport);}
  if(slot==4)assert(o.gear==1&&o.low==1&&o.high==1);
 }
 Config custom=c;custom.mSlot=5;assert(slotsOK(custom));custom.mSlot=custom.sSlot;assert(!slotsOK(custom));
 for(int k=0;k<udimap::Count;++k){assert(wcscmp(udimap::keys[k],L"sport_toggle")&&wcscmp(udimap::keys[k],L"manual_auto_toggle"));}
 assert(!wcscmp(udimap::keys[udimap::ShiftUp],L"paddle_shift_up")&&!wcscmp(udimap::keys[udimap::ShiftDown],L"paddle_shift_down"));
 puts("ALPHA35 PASS: exact P/D/S/M/R/N factory mapping, configurable M, unassigned H slots neutral, paddles confined to M, obsolete toggle bindings removed");
}
