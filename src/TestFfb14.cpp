#define NOMINMAX
#include "FfbModel7.h"
#include <cassert>
#include <cstdio>
int main(){
    ffb::Input i{};i.mass=1500;i.loadL=i.loadR=3800;i.lock=.7f;i.speed=15;i.rollingL=i.rollingR=15;i.physical=i.steer=.10f;
    ffb::Model m;ffb::Gains g;ffb::Packet p{};p.seq=1;p.active=1;p.readerPid=10;p.gamePid=20;p.tick=1000;
    assert(m.update(i,g,.016f,p)&&p.sat<-.01f&&ffb::valid(p));
    assert(ffb::fresh(p,1120,10)&&!ffb::fresh(p,1121,10)&&!ffb::fresh(p,1100,11)&&!ffb::fresh(p,999,10));
    assert(ffb::mix(p,0,0)<-.015f);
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
    p.motorLimit=.15f;p.master=.8f;assert(std::abs(ffb::mix(p,2,2))<=.12001f);p.motorLimit=1.01f;assert(!ffb::valid(p)&&ffb::mix(p,0,0)==0);p.motorLimit=.45f;p.master=0;assert(ffb::mix(p,2,2)==0);
    p.active=2;p.sat=.12f;assert(!ffb::valid(p)&&ffb::mix(p,0,0)==0);
    p.active=1;p.sat=.45f;p.master=1;p.motorLimit=1.f;assert(ffb::valid(p));
    float high=ffb::mix(p,0,0);p.motorLimit=.5f;float low=ffb::mix(p,0,0);assert(high>low&&high<=1.f);
    p.motorLimit=1.f;p.invert=1;assert(ffb::mix(p,0,0)<0);p.invert=0;
    p.active=0;assert(ffb::mix(p,1,1)==0&&!ffb::fresh(p,1050,10));
    p.active=1;p.sat=INFINITY;assert(!ffb::valid(p)&&ffb::mix(p,1,1)==0);
    HANDLE h=CreateFileW(L"build_temp\\ffb_test7.bin",GENERIC_READ|GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    assert(h!=INVALID_HANDLE_VALUE);p=ffb::Packet{};p.seq=1;p.tick=1;p.active=1;assert(ffb::write(h,p));p.seq=2;p.tick=2;p.active=0;assert(ffb::write(h,p));
    ffb::Packet q{};assert(ffb::read(h,q)&&q.seq==2&&!q.active);CloseHandle(h);
    i=ffb::Input{}; i.mass=1500; i.loadL=i.loadR=3800; i.lock=.6f; i.speed=15; i.rollingL=i.rollingR=15;
    float last=0;
    for(float a:{.05f,.1f,.25f,.5f,.75f,1.f}){
        m.reset();i.physical=i.steer=a;assert(m.update(i,g,.016f,p));
        assert(-p.sat>last);last=-p.sat;
    }
    // Straight motion with too much applied steering: front slip rises and SAT falls.
    i.motionOK=i.headingOK=true;i.forward=15;i.side=0;i.physical=i.steer=.65f;
    m.reset();for(int k=0;k<200;k++)assert(m.update(i,g,.016f,p));float unloaded=std::abs(p.sat);
    assert(m.understeer>.65f&&m.oversteer<.01f);
    ffb::Gains noLoss=g;noLoss.underGain=0;
    assert(m.update(i,noLoss,.016f,p)&&std::abs(p.sat)>unloaded*1.5f);
    // Rear axle slip and countersteer cue; reverse must never fake lateral slip.
    m.reset();i.steer=i.physical=.25f;i.side=6;
    for(int k=0;k<200;k++)assert(m.update(i,g,.016f,p));
    assert(m.oversteer>.15f&&p.counter>.10f);ffb::Gains noCounter=g;noCounter.overGain=0;assert(m.update(i,noCounter,.016f,p)&&p.counter==0&&p.counterRelief==0);
    // User's actual profile: low SAT and strong speed-dependent damping.
    ffb::Gains user=g;user.sat=.30f;user.satLow=.05f;user.satMid=.30f;user.satHigh=1.10f;user.dampLow=.05f;user.dampMid=.30f;user.dampHigh=.62f;
    user.master=.70f;user.minimum=.12f;
    i.speed=21;i.forward=16;i.side=13.0f;i.steer=i.physical=.04f;i.rollingL=i.rollingR=21;
    m.reset();for(int k=0;k<200;k++)assert(m.update(i,user,.016f,p));
    assert(p.counter>.30f&&p.counterRelief>.55f);
    // Positive alignment torque even when ordinary SAT is turned off.
    user.sat=0;assert(m.update(i,user,.016f,p)&&p.sat==0&&p.counter>.30f);
    p.active=1;p.seq=1;p.motorLimit=.85f;p.invert=0;p.road=p.engine=p.slip=p.brake=p.impact=0;
    p.counter=std::clamp(p.counter*1.5f,-.85f,.85f);p.damp=ffb::u(p.damp*1.5f);
    assert(ffb::mix(p,.50f,0)>.20f&&ffb::mix(p,0,0)<=.59501f);
    float driftOutput=ffb::mix(p,.5f,0);p.counterRelief=0;assert(driftOutput>ffb::mix(p,.5f,0));
    // Mirror drift, correctly tracked steering angle, no assist on loss of contact/telemetry.
    i.side=-13;i.steer=i.physical=-.04f;m.reset();for(int k=0;k<200;k++)assert(m.update(i,user,.016f,p));assert(p.counter<-.30f);
    i.motionToPhysical=-1;assert(m.update(i,user,.016f,p)&&p.counter>.30f);i.motionToPhysical=1;
    i.steer=i.physical=-1.f;for(int k=0;k<200;k++)assert(m.update(i,user,.016f,p));assert(std::abs(p.counter)<.01f);
    i.loadL=i.loadR=0;assert(m.update(i,user,.016f,p)&&p.counter==0&&p.counterRelief==0);
    i.loadL=i.loadR=3800;i.motionOK=false;assert(m.update(i,user,.016f,p)&&p.counter==0&&p.counterRelief==0);i.motionOK=true;
    p.counter=INFINITY;assert(!ffb::valid(p)&&ffb::mix(p,0,0)==0);p.counter=0;
    p.counterRelief=1.01f;assert(!ffb::valid(p));p.counterRelief=0;
    m.reset();i.forward=-15;assert(m.update(i,g,.016f,p)&&m.understeer==0&&m.oversteer==0&&p.counter==0&&p.counterRelief==0);
    // Simulation mode: real cornering demand, strong mid-corner response,
    // continuous alignment sign even before an artificial oversteer threshold.
    ffb::Gains sim=g;sim.simulation=true;sim.sat=.6f;sim.master=.70f;sim.curbs=.2f;sim.absGain=.4f;
    i=ffb::Input{};i.mass=1500;i.loadL=i.loadR=3800;i.lock=.7f;i.speed=12;i.forward=12;i.rollingL=i.rollingR=12;i.motionOK=i.headingOK=true;
    i.steer=i.physical=.12f;m.reset();for(int k=0;k<200;k++)assert(m.update(i,sim,.016f,p));
    assert(p.simulation==1&&p.sat<-.08f&&p.damp<.35f&&p.responseGamma==1.f);
    float normalSat=std::abs(p.sat);
    // Compare the trail at peak and beyond peak; tyre torque loses weight.
    i.steer=i.physical=1.f;m.reset();for(int k=0;k<200;k++)assert(m.update(i,sim,.016f,p));assert(m.trail<.40f&&m.understeer>.5f);
    i.steer=i.physical=.12f;i.side=2.5f;m.reset();for(int k=0;k<200;k++)assert(m.update(i,sim,.016f,p));
    assert(p.sat>0&&p.counter>0&&p.counterRelief>0);
    i.side=-2.5f;i.steer=i.physical=-.12f;m.reset();for(int k=0;k<200;k++)assert(m.update(i,sim,.016f,p));assert(p.sat<0&&p.counter<0);
    // Braking slip pulse requires brake input; surface effects bounded.
    i.side=0;i.steer=i.physical=0;i.rollingL=i.rollingR=7;i.brake=.8f;m.reset();for(int k=0;k<100;k++)assert(m.update(i,sim,.016f,p));assert(p.absVib>.1f);
    i.brake=0;assert(m.update(i,sim,.016f,p)&&p.absVib==0);
    // Virtual stop is disabled at equal ranges and opposes beyond smaller range.
    i.physical=.9f;i.steer=.9f;assert(m.update(i,sim,.016f,p)&&p.softStop==0);
    sim.effectiveRange=540;assert(m.update(i,sim,.016f,p)&&p.softStop<-.1f);
    // Detail cannot flip primary direction, and clipping is reported.
    p=ffb::Packet{};p.seq=1;p.active=1;p.simulation=1;p.master=.7f;p.motorLimit=.85f;p.responseGamma=1;p.sat=.22f;p.road=-1;p.fxGain=1;
    auto mix=ffb::mixDetailed(p,0,0,0);assert(mix.output>0&&mix.detail<0&&!mix.clipping);
    p.sat=1;p.counter=1;p.road=1;mix=ffb::mixDetailed(p,0,0,0);assert(mix.clipping&&std::abs(mix.output)<=.59501f);
    p.smoothingMs=101;assert(!ffb::valid(p)&&ffb::mix(p,0,0)==0);
    p.smoothingMs=10;p.responseGamma=INFINITY;assert(!ffb::valid(p));p.responseGamma=1;
    p.sat=p.counter=p.road=0;p.inertia=.5f;assert(ffb::mixDetailed(p,0,8,0).output<0);
    p.inertia=0;p.friction=.4f;assert(ffb::mixDetailed(p,.5f,0,0).output<0);
    printf("Simulation steady SAT example %.3f; peak trail/noise/ABS/softlock tests passed.\n",normalSat);
    HANDLE status=CreateFileW(L"build_temp\\\\status14_test.bin",GENERIC_READ|GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    assert(status!=INVALID_HANDLE_VALUE);ffb::MotorStatus sr{};sr.seq=1;sr.tick=1000;sr.readerPid=10;sr.gamePid=20;sr.limit=.60f;sr.output=.2f;sr.clipping=1;
    assert(ffb::writeStatus(status,sr));ffb::MotorStatus got{};assert(ffb::readStatus(status,got,1100,20,10)&&got.clipping==1&&got.output==.2f);
    assert(!ffb::readStatus(status,got,1181,20,10)&&!ffb::readStatus(status,got,1000,20,11));CloseHandle(status);
    puts("PASS Alpha14 independent countersteer torque, adaptive damping relief, progressive steering effort, front grip loss, rear slip counterforce, reverse fallback, FFB gain, centering, parking, zero and minimum compensation, 100% nominal ceiling, no calibration pulse, inversion, watchdog and protocol. Offline only.");
}

