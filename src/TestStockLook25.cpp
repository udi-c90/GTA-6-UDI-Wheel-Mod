#include "StockLookMath25.h"
#include <cassert>
#include <cstdio>
using namespace stockhead25;
struct Plant {
    float pos=0,rate=0;
    float step(float cmd,float dt,float maxRate,float tau){
        float mag=std::max(0.f,(std::abs(cmd)-.06f)/.94f);
        float desired=-std::copysign(maxRate*std::pow(mag,1.3f),cmd);
        rate=smooth(rate,desired,dt,tau);
        pos+=rate*dt;
        return pos;
    }
};
struct Result {float mean=0,hold=0,overshoot=0,last=0;};
Result sweep(float dt,float maxRate,float tau,bool fast){
    Axis a;Plant p;Result r{};float total=0;int samples=0;
    for(float t=0;t<12.f;t+=dt){
        float target=t<1.f?0.f:t<2.f?(t-1.f)*25.f:t<4.f?25.f:t<5.f?25.f-(t-4.f)*50.f:t<7.f?-25.f:t<8.f?-25.f+(t-7.f)*25.f:0.f;
        float cmd=fast?a.step(target,p.pos,dt,1.f,35.f,-135.f,135.f):(-std::clamp((target-p.pos)*.032f,-.85f,.85f));
        p.step(cmd,dt,maxRate,tau);
        if(t>1.f&&t<9.f){total+=std::abs(target-p.pos);++samples;}
        if(t>3.5f&&t<4.f)r.hold=std::max(r.hold,std::abs(target-p.pos));
        if(t>2.f&&t<4.f)r.overshoot=std::max(r.overshoot,p.pos-25.f);
    }
    r.mean=total/samples;r.last=p.pos;return r;
}
int main(){
    assert(valid(3.12f,.4f)&&!valid(10.f,.4f)&&!valid(0.f,2.f));
    assert(std::abs(degrees(.5f)-28.6479f)<.01f);
    assert(jump(0,0,-161,0,.03f)&&!jump(0,0,3,-2,.03f));
    PoseFilter f;f.step(0,0,.016f,15);f.step(10,0,.016f,15);assert(f.yaw>6.f&&f.yaw<10.f);
    Axis a;assert(a.step(20,0,.033f,1,35,-135,135)<0);a.idle();assert(a.output==0&&!a.seeded);
    assert(a.step(-20,0,.033f,1,35,-135,135)>0);
    for(float hz:{30.f,60.f,120.f})for(float rate:{60.f,100.f,160.f}){
        auto old=sweep(1/hz,rate,.055f,false),next=sweep(1/hz,rate,.055f,true);
        std::printf("sim %.0f Hz rate %.0f: mean error %.2f -> %.2f, hold %.2f -> %.2f, overshoot %.2f, return %.2f\n",hz,rate,old.mean,next.mean,old.hold,next.hold,next.overshoot,next.last);
        assert(next.mean<old.mean&&next.hold<old.hold&&next.overshoot<7.f&&std::abs(next.last)<2.f);
    }
    std::puts("StockLook25: fixed radians, transition guard, smoothing, direction, faster modeled response and bounded return PASS");
}
