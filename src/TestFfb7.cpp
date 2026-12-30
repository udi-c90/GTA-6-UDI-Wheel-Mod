#define NOMINMAX
#include "FfbModel7.h"
#include <cassert>
#include <cstdio>
int main(){
    ffb::Input i{};i.mass=1500;i.loadL=i.loadR=3800;i.lock=.7f;i.speed=15;i.rollingL=i.rollingR=15;i.physical=i.steer=.10f;
    ffb::Model m;ffb::Gains g;ffb::Packet p{};p.seq=1;p.active=1;p.readerPid=10;p.gamePid=20;p.tick=1000;
    assert(m.update(i,g,.016f,p)&&p.sat<-.25f&&ffb::valid(p));
    assert(ffb::fresh(p,1120,10)&&!ffb::fresh(p,1121,10)&&!ffb::fresh(p,1100,11)&&!ffb::fresh(p,999,10));
    assert(ffb::mix(p,0,0)<-.04f);
    i.physical=i.steer=-.1f;assert(m.update(i,g,.016f,p)&&p.sat>0);
    i.speed=0;i.rollingL=i.rollingR=0;i.physical=i.steer=.5f;assert(m.update(i,g,.016f,p)&&p.sat==0&&p.park>0);
    assert(ffb::mix(p,.5f,0)<0&&ffb::mix(p,-.5f,0)>0);
    i.physical=i.steer=0;assert(m.update(i,g,.016f,p)&&ffb::mix(p,0,0)==0);
    i.speed=15;i.loadL=i.loadR=0;assert(m.update(i,g,.016f,p)&&p.sat==0&&p.damp==0&&p.park==0);
    i.loadL=-1;assert(!m.update(i,g,.016f,p));
    assert(ffb::softMinimum(0,.15f,.03f)==0&&ffb::softMinimum(.1f,.15f,.03f)>.015f);
    assert(std::abs(ffb::softMinimum(.5f,.01f,.12f))<=.01f);
    for(int k=0;k<10000;k++){p.sat=1;p.road=1;p.slip=p.engine=p.brake=p.impact=p.damp=p.park=p.master=1;p.minForce=.12f;p.rpm=5000;
        p.motorLimit=.6f;assert(std::abs(ffb::mix(p,2.f,float(k)*.008f))<=ffb::cap);}
    p.motorLimit=.15f;p.master=.8f;assert(std::abs(ffb::mix(p,2,2))<=.12001f);p.motorLimit=.61f;assert(!ffb::valid(p)&&ffb::mix(p,0,0)==0);p.motorLimit=.45f;p.master=0;assert(ffb::mix(p,2,2)==0);
    p.active=2;p.sat=.12f;assert(ffb::valid(p)&&ffb::mix(p,0,0)==.12f);
    p.invert=1;assert(ffb::mix(p,0,0)==-.12f);p.invert=0;
    p.sat=.121f;assert(!ffb::valid(p)&&ffb::mix(p,0,0)==0);
    p.active=0;assert(ffb::mix(p,1,1)==0&&!ffb::fresh(p,1050,10));
    p.active=1;p.sat=INFINITY;assert(!ffb::valid(p)&&ffb::mix(p,1,1)==0);
    HANDLE h=CreateFileW(L"build_temp\\ffb_test7.bin",GENERIC_READ|GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    assert(h!=INVALID_HANDLE_VALUE);p=ffb::Packet{};p.seq=1;p.tick=1;p.active=1;assert(ffb::write(h,p));p.seq=2;p.tick=2;p.active=0;assert(ffb::write(h,p));
    ffb::Packet q{};assert(ffb::read(h,q)&&q.seq==2&&!q.active);CloseHandle(h);
    puts("PASS Alpha8 FFB gain, centering, parking, zero and minimum compensation, nominal pulse cap, inversion, watchdog and protocol. Offline only.");
}
