#define NOMINMAX
#include "DeviceName34.h"
#include "Ui26.h"
#include "ButtonMapper.h"
#include <cassert>
#include <cstdio>
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"user32.lib")
using namespace uditrans;
int main(){
    udibtn::Packet p{};p.count=3;p.pid=4;p.seq=1;p.tick=100;
    GUID tx{};tx.Data1=1;GUID g29{};g29.Data1=2;GUID other{};other.Data1=3;
    p.dev[0].id=other;strcpy_s(p.dev[0].name,"Gamepad");
    p.dev[1].id=tx;strcpy_s(p.dev[1].name,"Thrustmaster TX");
    p.dev[2].id=g29;assert(udiname34::product(L"Logitech G29 Driving Force Racing Wheel",p.dev[2].name));
    char b[48]{};assert(udiname34::selected(p,101,4,g29,b)&&!strcmp(b,"Logitech G29 Driving Force Racing Wheel"));
    assert(udiname34::selected(p,101,4,tx,b)&&!strcmp(b,"Thrustmaster TX"));
    assert(!udiname34::selected(p,301,4,g29,b)&&!b[0]);assert(!udiname34::selected(p,101,9,g29,b)&&!b[0]);
    assert(!udiname34::selected(p,101,4,GUID{},b));p.dev[2].name[0]=0;assert(!udiname34::selected(p,101,4,g29,b));
    char shortName[5]{};assert(udiname34::product(L"Long device name",shortName)&&!strcmp(shortName,"Long"));
    assert(udiname34::product(L"abc\u00E9",shortName)&&!strcmp(shortName,"abc"));
    Config c{};c.mode=Real;assert(c.pSlot==1&&c.dSlot==2&&c.sSlot==3&&c.mSlot==4&&c.rSlot==-1&&c.nSlot==0&&slotsOK(c)&&freeManualSlot(c)==4);
    c.mSlot=c.dSlot;assert(!slotsOK(c));c.mSlot=4;
    Logic l;Input i{};i.top=6;i.current=3;i.redline=6000;i.rpm=2500;i.speed=15;i.slot=c.dSlot;i.now=1000;i.reverse=true;
    for(int k=1;k<=6;k++)i.ratios[k]=7.f-k;
    auto q=l.step(i,c);assert(q.selection==Forward&&q.low==1&&q.high==6);
    i.slot=c.mSlot;i.now+=200;q=l.step(i,c);assert(q.selection==Manual&&q.gear==3&&q.low==3&&q.high==3&&q.engagement==1&&!q.ownClutch);
    i.shiftUp=true;i.now+=200;q=l.step(i,c);assert(q.gear==4);
    i.current=4;i.shiftUp=false;i.now+=200;i.rpm=5800;q=l.step(i,c);assert(q.gear==4);
    i.shiftDown=true;i.now+=200;q=l.step(i,c);assert(q.gear==4&&q.rejected&&q.selection==Manual);
    i.rpm=2200;i.now+=200;q=l.step(i,c);assert(q.gear==3&&!q.rejected);
    i.current=3;i.shiftUp=true;i.shiftDown=true;i.now+=200;q=l.step(i,c);assert(q.gear==3);
    i.shiftUp=i.shiftDown=false;i.speed=0;i.now+=200;q=l.step(i,c);assert(q.gear==1);
    i.current=1;i.speed=2;i.slot=c.sSlot;i.now+=200;q=l.step(i,c);assert(q.selection==Sport);
    i.slot=c.dSlot;i.now+=200;q=l.step(i,c);assert(q.selection==Forward);
    i.slot=c.mSlot;i.current=2;i.now+=200;q=l.step(i,c);assert(q.selection==Manual&&q.gear==2);
    i.slot=c.dSlot;i.now+=200;q=l.step(i,c);assert(q.selection==Forward);
    i.slot=-1;i.current=2;i.speed=15;i.now+=200;q=l.step(i,c);assert(q.selection==Neutral&&q.rejected);
    i.slot=0;i.now+=200;l.step(i,c);i.slot=c.mSlot;i.current=-1;i.now+=200;q=l.step(i,c);assert(q.selection==Neutral&&q.rejected);
    q.selection=Manual;q.gear=4;udi26::gearText(b,sizeof b,Real,true,true,q,4);assert(!strcmp(b,"M4"));
    assert(!wcscmp(udimap::keys[udimap::ShiftUp],L"paddle_shift_up")); // replaced below with wide compare
    puts("ALPHA34 PASS: exact live device identity, name fallback, slot collision, M entry/shift/hold/overrev/stop, D/S handoff, reversal and HUD");
}


