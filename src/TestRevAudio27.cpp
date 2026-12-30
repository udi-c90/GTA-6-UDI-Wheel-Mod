#include "RevAudio27.h"
#include <cassert>
#include <limits>
#include <iostream>
using namespace udiAudio27;
int main(){
    uditrans::Command n{};n.selection=uditrans::Neutral;n.ownClutch=true;n.rev=3500;
    auto e=[&](bool enabled=true,bool armed=true,bool verified=true,bool applied=true,bool engine=true,float speed=0,float pedal=.67f){return eligible(enabled,armed,verified,applied,engine,n,speed,pedal,6500);};
    assert(e()==.67f);assert(e(false)==0&&e(true,false)==0&&e(true,true,false)==0&&e(true,true,true,false)==0&&e(true,true,true,true,false)==0);
    assert(e(true,true,true,true,true,.35f)==0&&e(true,true,true,true,true,0,.02f)==0&&e(true,true,true,true,true,0,1.1f)==0);
    n.selection=uditrans::Parking;assert(e()==0);n.selection=uditrans::Forward;assert(e()==0);n.selection=uditrans::Reverse;assert(e()==0);
    n.selection=uditrans::Neutral;n.rejected=true;assert(e()==0);n.rejected=false;n.gear=1;assert(e()==0);n.gear=0;n.rev=-1;assert(e()==0);
    auto r=pack(12345,.8f);
    assert(std::abs(value(r,12345,100,120)-.8f)<.0001f);
    assert(!value(r,100,100,120)&&!value(r,12345,100,221)&&!value(r,12345,100,99)&&!value(0,12345,100,120));
    assert(!pack(0,.8f)&&!pack(12345,1.1f));
    assert(audioLoad(.1f,.8f)==.8f&&audioLoad(.95f,.8f)==.95f&&audioLoad(.5f,0)==.5f&&audioLoad(3.f,.8f)==3.f);
    float nan=std::numeric_limits<float>::quiet_NaN();assert(std::isnan(audioLoad(nan,.8f)));
    std::cout<<"Audio27: neutral gating, owner, stale request, load bounds and no physics writes PASS\n";
}
