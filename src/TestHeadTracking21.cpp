#define NOMINMAX
#include "HeadTracking21.h"
#include <cassert>
#include <cstdio>
#include <limits>
int main(int argc,char**){
    using namespace udihead;
    if(argc>1){
        Reader r;
        for(int i=0;i<80;i++){r.update(true,GetTickCount64(),Config{});Sleep(20);}
        printf("OpenTrack probe: state=%d fresh=%llu yaw=%.2f pitch=%.2f roll=%.2f xyz=%.3f %.3f %.3f\n",r.state,(unsigned long long)r.frames,r.pose.yaw,r.pose.pitch,r.pose.roll,r.pose.x,r.pose.y,r.pose.z);
        int result=r.state==2?0:2;r.close();return result;
    }
    Packet p{41,640,480,.3f,-.2f,.1f,100,20,-40};
    assert(valid(p));auto a=decode(p,Config{});
    assert(std::abs(a.yaw-.3f*deg)<.001f&&std::abs(a.pitch-.2f*deg)<.001f&&std::abs(a.roll-.1f*deg)<.001f);
    assert(std::abs(a.x-.1f)<.00001f&&std::abs(a.y-.02f)<.00001f&&std::abs(a.z+.04f)<.00001f);
    Config inv{2,2,50,true,true,true,true,true,true};auto b=decode(p,inv);
    assert(std::abs(b.yaw+2*a.yaw)<.001f&&std::abs(b.pitch+2*a.pitch)<.001f&&std::abs(b.roll+2*a.roll)<.001f);
    assert(std::abs(b.x+2*a.x)<.001f&&std::abs(b.y+2*a.y)<.001f&&std::abs(b.z+2*a.z)<.001f);
    Packet bad=p;bad.x=std::numeric_limits<float>::quiet_NaN();assert(!valid(bad));assert(decode(bad,inv).x==0);
    Packet clamp=p;clamp.x=500;clamp.yaw=3.14f;assert(decode(clamp,Config{}).x==.25f&&decode(clamp,Config{}).yaw==175.f);
    Freshness f;assert(!f.accept(p,100)&&!f.live(100));assert(!f.accept(p,120));p.id++;
    assert(f.accept(p,140)&&f.live(890)&&!f.live(891));assert(!f.accept(p,1000)&&!f.live(1000));
    p.id=0;assert(f.accept(p,1050)&&f.live(1050));f.reset();assert(!f.live(1050));
    Pose q{};for(int i=0;i<60;i++)q=approach(q,a,.016f,50);assert(std::abs(q.yaw-a.yaw)<.01f);
    for(int i=0;i<100;i++)q=approach(q,{},.016f,120);assert(std::abs(q.yaw)<.001f);
    assert(approach({},a,.016f,0).yaw==a.yaw);
    printf("HeadTracking21: protocol layout, units/signs, gain/inversion, limits, smoothing and stale recovery passed\n");
}
